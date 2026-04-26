/*!
    \file    modulation.c
    \brief   调制方式抽象层实现

    根据USE_MODULATION宏选择编译对应的调制方式实现
*/

#include "modulation.h"
#include "gd32f10x.h"
#include <math.h>

/* 数学常数 */
#ifndef M_PI
#define M_PI 3.1415926f
#endif
#define SQRT3_2         0.8660254f   /* sqrt(3)/2 */
#define TWO_PI          6.2831853f   /* 2*PI */

/*============================================================================
 * 相状态枚举（与main.c中的PhaseState兼容）
 *============================================================================*/
typedef enum {
    MOD_PHASE_OFF = 0,   /*!< 高阻态 */
    MOD_PHASE_HI  = 1,   /*!< PWM输出 */
    MOD_PHASE_LO  = 2    /*!< 低侧打开 */
} ModPhaseState;

/*============================================================================
 * 六步换相表（120°梯形波）- 与main.c中的g_commutation_table兼容
 *============================================================================*/
static const ModPhaseState g_six_step_table[6][3] = {
    {MOD_PHASE_HI,  MOD_PHASE_LO, MOD_PHASE_OFF},  /* Step 0: AH-BL-COFF */
    {MOD_PHASE_OFF, MOD_PHASE_HI,  MOD_PHASE_LO},  /* Step 1: AOFF-BH-CL */
    {MOD_PHASE_LO,  MOD_PHASE_OFF, MOD_PHASE_HI},  /* Step 2: AL-BOFF-CH */
    {MOD_PHASE_HI,  MOD_PHASE_OFF, MOD_PHASE_LO},  /* Step 3: AH-BOFF-CL */
    {MOD_PHASE_LO,  MOD_PHASE_HI,  MOD_PHASE_OFF},  /* Step 4: AL-BH-COFF */
    {MOD_PHASE_OFF, MOD_PHASE_LO,  MOD_PHASE_HI}   /* Step 5: AOFF-BL-CH */
};

/*============================================================================
 * GD32 PWM硬件接口（来自simplefoc_gd32.c）
 *============================================================================*/
extern void gd32_set_pwm_duty(uint8_t phase, float duty);

/*============================================================================
 * 根据USE_MODULATION宏选择调制实现
 *============================================================================*/
#if USE_MODULATION == MODULATION_TYPE_VAL_SIX_STEP

/*!
    \brief      设置三相PWM占空比（六步换向模式下不使用）
*/
void modulation_set_pwm(uint8_t phase, float duty)
{
    (void)phase;
    (void)duty;
}

/*!
    \brief      设置换相步骤（六步换向实现）
*/
void modulation_set_step(uint8_t step, float voltage)
{
    if (step >= 6) return;

    ModPhaseState state_a = g_six_step_table[step][0];
    ModPhaseState state_b = g_six_step_table[step][1];
    ModPhaseState state_c = g_six_step_table[step][2];

    /* Phase A */
    if (state_a == MOD_PHASE_HI) {
        gd32_set_pwm_duty(0, voltage);
    } else if (state_a == MOD_PHASE_LO) {
        gd32_set_pwm_duty(0, 1.0f);
    } else {
        gd32_set_pwm_duty(0, 0.0f);
    }

    /* Phase B */
    if (state_b == MOD_PHASE_HI) {
        gd32_set_pwm_duty(1, voltage);
    } else if (state_b == MOD_PHASE_LO) {
        gd32_set_pwm_duty(1, 1.0f);
    } else {
        gd32_set_pwm_duty(1, 0.0f);
    }

    /* Phase C */
    if (state_c == MOD_PHASE_HI) {
        gd32_set_pwm_duty(2, voltage);
    } else if (state_c == MOD_PHASE_LO) {
        gd32_set_pwm_duty(2, 1.0f);
    } else {
        gd32_set_pwm_duty(2, 0.0f);
    }
}

/*!
    \brief      FOC电压设置（六步换向模式下不使用）
*/
void modulation_foc_set(float Ualpha, float Ubeta, float voltage_limit)
{
    (void)Ualpha;
    (void)Ubeta;
    (void)voltage_limit;
}

#elif USE_MODULATION == MODULATION_TYPE_VAL_SPWM

/*!
    \brief      设置三相PWM占空比（SPWM模式）
*/
void modulation_set_pwm(uint8_t phase, float duty)
{
    gd32_set_pwm_duty(phase, duty);
}

/*!
    \brief      设置换相步骤（SPWM模式下不使用）
*/
void modulation_set_step(uint8_t step, float voltage)
{
    (void)step;
    (void)voltage;
}

/*!
    \brief      设置FOC电压（SPWM正弦调制实现）

    使用Clarke逆变换将Ualpha/Ubeta转换为三相电压
    中心化处理：每相电压加上 voltage_limit/2 使其位于0-voltage_limit范围内
*/
void modulation_foc_set(float Ualpha, float Ubeta, float voltage_limit)
{
    /* Clarke逆变换 */
    float Ua = Ualpha;
    float Ub = -0.5f * Ualpha + SQRT3_2 * Ubeta;
    float Uc = -0.5f * Ualpha - SQRT3_2 * Ubeta;

    /* 中心化处理 - SPWM特征：固定偏置到voltage_limit/2 */
    float center = voltage_limit / 2.0f;
    Ua = Ua + center;
    Ub = Ub + center;
    Uc = Uc + center;

    /* 限幅 */
    if (Ua > voltage_limit) Ua = voltage_limit;
    if (Ua < 0.0f) Ua = 0.0f;
    if (Ub > voltage_limit) Ub = voltage_limit;
    if (Ub < 0.0f) Ub = 0.0f;
    if (Uc > voltage_limit) Uc = voltage_limit;
    if (Uc < 0.0f) Uc = 0.0f;

    gd32_set_pwm_duty(0, Ua);
    gd32_set_pwm_duty(1, Ub);
    gd32_set_pwm_duty(2, Uc);
}

#elif USE_MODULATION == MODULATION_TYPE_VAL_SVPWM

/*!
    \brief      设置三相PWM占空比（SVPWM模式）
*/
void modulation_set_pwm(uint8_t phase, float duty)
{
    gd32_set_pwm_duty(phase, duty);
}

/*!
    \brief      设置换相步骤（SVPWM模式下不使用）
*/
void modulation_set_step(uint8_t step, float voltage)
{
    (void)step;
    (void)voltage;
}

/*!
    \brief      设置FOC电压（SVPWM空间矢量调制实现）

    使用Clarke逆变换将Ualpha/Ubeta转换为三相电压
    中点钳位：动态计算电压中心，比SPWM的固定偏置更高效
    电压利用率比SPWM高约15%
*/
void modulation_foc_set(float Ualpha, float Ubeta, float voltage_limit)
{
    /* Clarke逆变换 */
    float Ua = Ualpha;
    float Ub = -0.5f * Ualpha + SQRT3_2 * Ubeta;
    float Uc = -0.5f * Ualpha - SQRT3_2 * Ubeta;

    /* SVPWM中点钳位 - 与SPWM的区别：动态计算电压中心 */
    float Umin = Ua;
    if (Ub < Umin) Umin = Ub;
    if (Uc < Umin) Umin = Uc;

    float Umax = Ua;
    if (Ub > Umax) Umax = Ub;
    if (Uc > Umax) Umax = Uc;

    float center = (Umax + Umin) / 2.0f;
    Ua = Ua - center;
    Ub = Ub - center;
    Uc = Uc - center;

    /* 限幅 */
    if (Ua > voltage_limit) Ua = voltage_limit;
    if (Ua < 0.0f) Ua = 0.0f;
    if (Ub > voltage_limit) Ub = voltage_limit;
    if (Ub < 0.0f) Ub = 0.0f;
    if (Uc > voltage_limit) Uc = voltage_limit;
    if (Uc < 0.0f) Uc = 0.0f;

    gd32_set_pwm_duty(0, Ua);
    gd32_set_pwm_duty(1, Ub);
    gd32_set_pwm_duty(2, Uc);
}

#else

/*!
    \brief      默认实现（无调制）
*/
void modulation_set_pwm(uint8_t phase, float duty)
{
    (void)phase;
    (void)duty;
}

void modulation_set_step(uint8_t step, float voltage)
{
    (void)step;
    (void)voltage;
}

void modulation_foc_set(float Ualpha, float Ubeta, float voltage_limit)
{
    (void)Ualpha;
    (void)Ubeta;
    (void)voltage_limit;
}

#endif

/*!
    \brief      初始化调制模块
*/
void modulation_init(void)
{
    /* 目前为空，后续可扩展PWM初始化等 */
}

/* 全局调制实例 */
ModulationInterface g_modulation = {
    .type = (ModulationType)(USE_MODULATION - 1),
    .voltage_limit = 0.8f,
    .dc_bus_voltage = 12.0f,
};
