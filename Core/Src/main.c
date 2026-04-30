/*!
    \file    main.c
    \brief   GD32F103TBU6 电机控制示例 - 位置/速度/电流三环闭环控制

    实现BLDC电机三环级联控制：
    1. 位置环（外环）：PI控制器，输入目标位置，输出目标速度
    2. 速度环（中环）：PI控制器，输入目标速度，输出目标电压
    3. 电流环（内环）：六步换相电压控制

    支持双模式切换：
    - CONTROL_MODE_TORQUE_CURRENT: 三闭环模式，PA2/PA3为ADC电流采样
    - CONTROL_MODE_VELOCITY: 双闭环模式，PA2/PA3为UART发送VBUS数据

    硬件配置：
    - TIM0: 6路互补PWM输出（25kHz）
    - TIM6: 10kHz控制循环
    - PA15/PB3: 编码器AB相输入（外部中断计数）
    - PA8/PA9/PA10: Phase A/B/C High side
    - PA7/PB0/PB1: Phase A/B/C Low side ON gate

    \version 2026-04-29, V2.1
*/

/*
    Copyright (c) 2026, GD32移植层开发
*/

#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include "main.h"
#include "systick.h"
#include "gpio.h"
#include "simplefoc_gd32.h"
#include "encoder.h"
#include "modulation.h"

/* 外部变量声明 */
extern volatile uint32_t g_delayms;

/* 编码器参数声明（encoder.h中使用） */
extern uint32_t MOTOR_POLE_PAIRS;
extern uint32_t COUNTS_PER_REV;

/*============================================================================
 * 电机参数配置
 *============================================================================*/
#define MOTOR_POLE_PAIRS      7        /* 电机极对数 */
#define ENCODER_PULSES        4096     /* 编码器每转脉冲数 */
#define COUNTS_PER_REV        (ENCODER_PULSES * 4)  /* 4倍频后计数 */

/* 目标位置（角度，0-360度） */
#define TARGET_POSITION_DEG   180.0f

/*============================================================================
 * 三环PI控制器参数
 *============================================================================*/
/* 位置环 PI参数 */
#define POS_KP                2.0f
#define POS_KI                0.0f
#define POS_LIMIT             500.0f   /* 位置环输出限幅（目标速度RPM） */

/* 速度环 PI参数 */
#define VEL_KP                0.5f
#define VEL_KI                0.01f
#define VEL_LIMIT             0.8f     /* 速度环输出限幅（电压0-1） */

/* 电流环（电压环）参数 */
#define CUR_KP                0.3f
#define CUR_KI                0.01f
#define CUR_LIMIT             0.9f     /* 电压输出限幅 */

/*============================================================================
 * 控制周期定义
 *============================================================================*/
#define POS_CONTROL_HZ       100      /* 位置环更新频率 100Hz */
#define VEL_CONTROL_HZ        1000     /* 速度环更新频率 1kHz */
#define COMMUTATION_HZ        6000     /* 换相频率 6kHz */

/*============================================================================
 * PI控制器结构体
 *============================================================================*/
typedef struct {
    float target;         /* 目标值 */
    float integral;       /* 积分累加 */
    float output_limit;   /* 输出限幅 */
    float Kp;             /* 比例增益 */
    float Ki;             /* 积分增益 */
} PI_Controller;

/*============================================================================
 * 全局变量
 *============================================================================*/
/* 编码器相关 - 使用encoder.c中的g_encoder统一接口 */

/* 电气角度 */
static volatile int32_t g_electrical_angle = 0;   /* 电气角度计数 */
static volatile uint8_t g_commutation_step = 0;    /* 当前换相步骤 */

/* 三环控制器 */
static PI_Controller g_pos_pi = {
    .target = 0.0f,
    .integral = 0.0f,
    .output_limit = POS_LIMIT,
    .Kp = POS_KP,
    .Ki = POS_KI
};

static PI_Controller g_vel_pi = {
    .target = 0.0f,
    .integral = 0.0f,
    .output_limit = VEL_LIMIT,
    .Kp = VEL_KP,
    .Ki = VEL_KI
};

static PI_Controller g_cur_pi = {
    .target = 0.0f,
    .integral = 0.0f,
    .output_limit = CUR_LIMIT,
    .Kp = CUR_KP,
    .Ki = CUR_KI
};

/* 控制输出 */
static volatile float g_target_velocity = 0.0f;    /* 速度环目标 */
static volatile float g_target_voltage = 0.0f;     /* 电压输出 */

/* 控制模式变量 - 默认三闭环模式 */
static ControlMode_TypeDef g_control_mode = CONTROL_MODE_TORQUE_CURRENT;

/*!
    \brief      获取当前控制模式
    \param[in]  无
    \param[out] 无
    \retval     当前控制模式
*/
ControlMode_TypeDef get_control_mode(void)
{
    return g_control_mode;
}

/*!
    \brief      设置控制模式
    \param[in]  mode: 目标控制模式
    \param[out] 无
    \retval     无
    \note       运行时切换控制模式
                CONTROL_MODE_TORQUE_CURRENT: 三闭环，启用ADC电流采样
                CONTROL_MODE_VELOCITY: 双闭环，启用UART发送VBUS
*/
void set_control_mode(ControlMode_TypeDef mode)
{
    g_control_mode = mode;
}

/*============================================================================
 * 函数声明
 *============================================================================*/
static uint32_t millis(void);
static void pi_init(PI_Controller *pi, float Kp, float Ki, float limit);
static float pi_update(PI_Controller *pi, float measured, float dt);
static int32_t get_electrical_angle(void);
static int16_t get_mechanical_velocity(void);
static void set_phase_voltage(uint8_t step, float voltage);

/*============================================================================
 * 获取当前时间（毫秒）
 *============================================================================*/
static uint32_t millis(void)
{
    return g_delayms;
}

/*============================================================================
 * PI控制器初始化
 *============================================================================*/
static void pi_init(PI_Controller *pi, float Kp, float Ki, float limit)
{
    pi->Kp = Kp;
    pi->Ki = Ki;
    pi->output_limit = limit;
    pi->integral = 0.0f;
}

/*============================================================================
 * PI控制器更新
 *============================================================================*/
static float pi_update(PI_Controller *pi, float measured, float dt)
{
    float error = pi->target - measured;

    /* 积分项 */
    pi->integral += error * pi->Ki * dt;

    /* 积分限幅 */
    if (pi->integral > pi->output_limit) {
        pi->integral = pi->output_limit;
    } else if (pi->integral < -pi->output_limit) {
        pi->integral = -pi->output_limit;
    }

    /* PI输出 */
    float output = pi->Kp * error + pi->integral;

    /* 输出限幅 */
    if (output > pi->output_limit) {
        output = pi->output_limit;
    } else if (output < -pi->output_limit) {
        output = -pi->output_limit;
    }

    return output;
}

/*============================================================================
 * 获取电气角度（基于编码器计数和极对数）
 *============================================================================*/
static int32_t get_electrical_angle(void)
{
    uint32_t mech_angle = g_encoder.get_count();
    int32_t elec_angle = (int32_t)((uint32_t)mech_angle * (uint32_t)MOTOR_POLE_PAIRS) % g_encoder.counts_per_rev;
    return elec_angle;
}

/*============================================================================
 * 获取机械速度（RPM）
 *============================================================================*/
static int16_t get_mechanical_velocity(void)
{
    return (int16_t)g_encoder.get_velocity();
}

/*============================================================================
 * 设置三相电压（基于换相步骤或FOC）
 *============================================================================*/
static void set_phase_voltage(uint8_t step, float voltage)
{
#if USE_MODULATION == MODULATION_TYPE_VAL_SIX_STEP
    /* 六步换向模式：使用换相步骤 */
    modulation_set_step(step, voltage);
#else
    /* SPWM/SVPWM模式：此函数不使用，由modulation_foc_set()处理 */
    (void)step;
    (void)voltage;
#endif
}

/*============================================================================
 * TIM6中断处理 - 10kHz控制循环
 *============================================================================*/
void TIM6_IRQHandler(void)
{
    static uint16_t commutation_timer = 0;
    static uint16_t vel_timer = 0;
    static uint16_t pos_timer = 0;
    static uint16_t uart_timer = 0;

    static float dt_vel = 1.0f / VEL_CONTROL_HZ;
    static float dt_pos = 1.0f / POS_CONTROL_HZ;

    /* 清除更新中断标志 */
    timer_interrupt_flag_clear(TIMER6, TIMER_INT_UP);

    /*============================================================================
     * 10kHz / 6 = 约1.67kHz 换相/FOC控制 - 仅在三闭环模式启用
     *============================================================================*/
    if (g_control_mode == CONTROL_MODE_TORQUE_CURRENT) {
        commutation_timer++;
        if (commutation_timer >= (10000 / COMMUTATION_HZ)) {
            commutation_timer = 0;

#if USE_MODULATION == MODULATION_TYPE_VAL_SIX_STEP
            /* 六步换向模式 */
            int32_t elec_angle = get_electrical_angle();
            uint8_t target_step = (uint8_t)((elec_angle * 6) / COUNTS_PER_REV);
            target_step = target_step % 6;
            set_phase_voltage(target_step, g_target_voltage);

#else
            /* SPWM/SVPWM模式 - 简化FOC（仅Uq控制） */
            int32_t elec_angle = get_electrical_angle();
            float angle_el = (float)elec_angle * (2.0f * 3.1415926f) / (float)COUNTS_PER_REV;

            /* Uq = 目标电压，Ud = 0（简化FOC） */
            float Uq = g_target_voltage;
            float Ualpha = Uq * cosf(angle_el);
            float Ubeta = Uq * sinf(angle_el);

            modulation_foc_set(Ualpha, Ubeta, g_modulation.voltage_limit);
#endif
        }
    }

    /*============================================================================
     * 10kHz / 10 = 1kHz 速度环控制 - 双闭环和三闭环都启用
     *============================================================================*/
    vel_timer++;
    if (vel_timer >= (10000 / VEL_CONTROL_HZ)) {
        vel_timer = 0;

        /* 读取当前机械速度 */
        int16_t current_vel = get_mechanical_velocity();

        /* 速度环PI控制器 */
        g_target_voltage = pi_update(&g_vel_pi, (float)current_vel, dt_vel);
    }

    /*============================================================================
     * 10kHz / 100 = 100Hz 位置环控制 - 双闭环和三闭环都启用
     *============================================================================*/
    pos_timer++;
    if (pos_timer >= (10000 / POS_CONTROL_HZ)) {
        pos_timer = 0;

        /* 读取当前位置（转换为度数） */
        uint32_t mech_angle_counts = g_encoder.get_count();
        float current_position_deg = (float)mech_angle_counts * 360.0f / (float)g_encoder.counts_per_rev;

        /* 位置环PI控制器，输出目标速度 */
        g_target_velocity = pi_update(&g_pos_pi, current_position_deg, dt_pos);

        /* 将位置环输出作为速度环目标 */
        g_vel_pi.target = g_target_velocity;
    }

    /*============================================================================
     * UART VBUS发送 - 仅在双闭环模式，每100ms发送一次
     *============================================================================*/
    if (g_control_mode == CONTROL_MODE_VELOCITY) {
        uart_timer++;
        if (uart_timer >= 1000) {  /* 10kHz / 1000 = 10Hz (100ms) */
            uart_timer = 0;
            float vbus = gd32_adc_read_vbus();
            gd32_uart_vbus_send(vbus);
        }
    }
}

/*============================================================================
 * 主函数 - 位置/速度/电流三环闭环控制
 *============================================================================*/
int main(void)
{
    /* 配置Systick定时器 */
    systick_config();

    /* 配置基础GPIO（LED等） */
    gpio_config();

    /* 根据控制模式配置ADC/UART
       - 三闭环模式(CONTROL_MODE_TORQUE_CURRENT): PA2/PA3作为ADC电流采样
       - 双闭环模式(CONTROL_MODE_VELOCITY): PA2/PA3作为UART_TX/RX */
    if (get_control_mode() == CONTROL_MODE_VELOCITY) {
        /* 双闭环模式：配置PA2/PA3为UART，然后初始化基础ADC（仅VBUS） */
        gpio_config_uart();
        gd32_uart_init(115200);
        gd32_adc_basic_init();  /* 仅初始化PA1用于VBUS采样 */
    } else {
        /* 三闭环模式：初始化完整ADC（PA1-6全部通道） */
        gd32_adc_full_init();
    }

    /* 初始化编码器（根据USE_ENCODER宏自动选择） */
    g_encoder.init();

    /* 初始化GD32硬件抽象层 */
    gd32_hardware_init();

    /* 配置TIM6为主控制循环（10kHz） */
    gd32_control_loop_init();

    /* 初始化三环PI控制器 */
    pi_init(&g_pos_pi, POS_KP, POS_KI, POS_LIMIT);
    pi_init(&g_vel_pi, VEL_KP, VEL_KI, VEL_LIMIT);
    pi_init(&g_cur_pi, CUR_KP, CUR_KI, CUR_LIMIT);

    /* 设置目标位置 */
    g_pos_pi.target = TARGET_POSITION_DEG;
    g_vel_pi.target = 0.0f;

#if USE_MODULATION == MODULATION_TYPE_VAL_SIX_STEP
    /* 初始化换相，从Step 0开始（六步换向模式） */
    g_commutation_step = 0;
    set_phase_voltage(g_commutation_step, 0.3f);
#endif

    /* 等待电机启动 */
    delay_1ms(2000);

    /* 主循环 - 可在此调整目标位置 */
    while(1) {
        /* PB9翻转指示运行状态 */
        gpio_toggle_level(0);

        /* 每5秒切换目标位置（演示用） */
        static uint32_t toggle_time = 0;
        static uint8_t toggle_state = 0;

        if (millis() - toggle_time > 5000) {
            toggle_time = millis();
            toggle_state = !toggle_state;
            g_pos_pi.target = toggle_state ? 360.0f : 0.0f;
        }

        delay_1ms(100);
    }
}
