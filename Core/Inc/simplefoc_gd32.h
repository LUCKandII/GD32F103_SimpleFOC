/*!
    \file    simplefoc_gd32.h
    \brief   SimpleFOC GD32F103 硬件抽象层头文件

    实现 SimpleFOC hardware_api.h 和 current_sense/hardware_api.h 定义的接口
*/

#ifndef SIMPLEFOC_GD32_H
#define SIMPLEFOC_GD32_H

#include "gd32f10x.h"
#include "foc_utils.h"
#include "time_utils.h"
#include "systick.h"

/* GD32硬件参数定义 */
#define GD32_ADC_RESOLUTION    4096        /* 12位ADC */
#define GD32_ADC_VOLTAGE      3.3f        /* ADC参考电压 */
#define GD32_MAX_PWM_FREQ     50000U      /* 最大PWM频率 */

/* 定时器角色定义（按README） */
#define TIMER_MAIN_PWM        TIMER1      /* 6路互补PWM + 死区 */
#define TIMER_COMMUTATION      TIMER14     /* 六步换相时序 */
#define TIMER_CONTROL_LOOP     TIMER6      /* 10kHz主循环 */
#define TIMER_UTILITY         TIMER2      /* 微秒延时 */
#define TIMER_INTERVAL        TIMER17     /* 毫秒间隔 */
#define TIMER_INPUT_CAPTURE    TIMER3      /* DShot + DMA */

/* GD32 PWM引脚定义 */
#define PWM_PH_A_HIGH         GPIO_PIN_8   /* PA8: TIMER1_CH1 */
#define PWM_PH_A_LOW          GPIO_PIN_13  /* PB13: TIMER1_CH1N */
#define PWM_PH_B_HIGH         GPIO_PIN_9   /* PA9: TIMER1_CH2 */
#define PWM_PH_B_LOW          GPIO_PIN_14  /* PB14: TIMER1_CH2N */
#define PWM_PH_C_HIGH         GPIO_PIN_10  /* PA10: TIMER1_CH3 */
#define PWM_PH_C_LOW          GPIO_PIN_15  /* PB15: TIMER1_CH3N */

/* ADC通道定义 */
#define ADC_PH_A_CURRENT      ADC_CHANNEL_1  /* PA1: ADC1_IN1 */
#define ADC_PH_B_CURRENT      ADC_CHANNEL_2  /* PA2: ADC1_IN2 */
#define ADC_PH_C_CURRENT      ADC_CHANNEL_3  /* PA3: ADC1_IN3 */
#define ADC_PH_A_VOLTAGE      ADC_CHANNEL_4  /* PA4: ADC1_IN4 */
#define ADC_PH_B_VOLTAGE      ADC_CHANNEL_5  /* PA5: ADC1_IN5 */
#define ADC_PH_C_VOLTAGE      ADC_CHANNEL_6  /* PA6: ADC1_IN6 */
#define ADC_VBUS              ADC_CHANNEL_7  /* PA7: ADC1_IN7 */
#define ADC_TEMP              ADC_CHANNEL_8  /* PB0: ADC1_IN8 */

/* GD32驱动器参数结构体 */
typedef struct GD32DriverParams {
    uint32_t timer_periph;          /* 定时器基址 */
    uint32_t pwm_frequency;         /* PWM频率 */
    float dead_zone;                /* 死区时间 */
    uint16_t period;                /* ARR自动重装载值 */
    uint8_t num_channels;           /* 通道数 */
    int pins[6];                    /* 引脚数组 */
} GD32DriverParams;

/* GD32电流采样参数结构体 */
typedef struct GD32CurrentSenseParams {
    int pins[3];                    /* ADC引脚 */
    float adc_voltage_conv;         /* ADC电压转换系数 */
    uint32_t adc_periph;           /* ADC外设 */
    uint8_t channel_mask;           /* ADC通道掩码 */
} GD32CurrentSenseParams;

/* GD32输入捕获参数结构体 */
typedef struct GD32InputCaptureParams {
    uint32_t timer_periph;         /* 定时器基址 */
    uint16_t capture_value;         /* 捕获值 */
    uint8_t capture_channel;        /* 捕获通道 */
} GD32InputCaptureParams;

/* ADC采样结果结构体（FOC用） */
typedef struct GD32ADCSamples {
    uint16_t phase_a_current;      /* PA1 - I_A */
    uint16_t phase_b_current;      /* PA2 - I_B */
    uint16_t phase_c_current;      /* PA3 - I_C */
    uint16_t phase_a_voltage;      /* PA4 - V_A */
    uint16_t phase_b_voltage;      /* PA5 - V_B */
    uint16_t phase_c_voltage;      /* PA6 - V_C */
    uint16_t vbus;                /* PA7 - V_BUS */
    uint16_t temperature;         /* PB0 - Temp */
} GD32ADCSamples;

/* 函数声明 --------------------------------------------------------------*/

/* PWM配置函数 - 实现 hardware_api.h */
void* _configure6PWM(long pwm_frequency, float dead_zone,
                     const int pinA_h, const int pinA_l,
                     const int pinB_h, const int pinB_l,
                     const int pinC_h, const int pinC_l);

void _writeDutyCycle6PWM(float dc_a, float dc_b, float dc_c,
                         PhaseState *phase_state, void* params);

/* 占空比配置函数（简化版，用于调试） */
void gd32_set_pwm_duty(uint8_t phase, float duty_cycle);
void gd32_set_pwm_frequency(uint32_t freq_hz);
uint16_t gd32_get_timer_period(void);

/* ADC配置函数 - 实现 current_sense/hardware_api.h */
void* _configureADCInline(const void *driver_params,
                          const int pinA, const int pinB, const int pinC);

void* _configureADCLowSide(const void *driver_params,
                           const int pinA, const int pinB, const int pinC);

float _readADCVoltageInline(const int pinA, const void* cs_params);
float _readADCVoltageLowSide(const int pinA, const void* cs_params);

void _startADC3PinConversionLowSide(void);
void* _driverSyncLowSide(void* driver_params, void* cs_params);

/* 输入捕获配置函数 */
void* _configureInputCapture(const int pinA);
uint16_t gd32_get_input_capture(void);

/* 系统初始化函数 */
void gd32_hardware_init(void);

/* 微秒延时函数 */
void gd32_delay_microseconds(uint32_t us);

/* 定时器使能/禁用 */
void gd32_enable_pwm(void);
void gd32_disable_pwm(void);

/* 主控制循环定时器配置（TIM6 - 10kHz） */
void gd32_control_loop_init(void);

/* 输入捕获定时器配置（TIM3 - DShot + DMA） */
void gd32_input_capture_init(void);

/* ADC同步采样（TIM1_TRGO触发） */
void gd32_adc_sync_init(void);

/* 读取所有ADC采样值 */
void gd32_adc_read_all(GD32ADCSamples* samples);

/* 比较器/ BEMF检测配置 */
void gd32_comp_init(void);

/* 六步换相功能 */
void gd32_set_commutation_interval(uint32_t interval);
void gd32_commutation_step(uint8_t step);
void gd32_advance_commutation(void);
uint8_t gd32_get_commutation_step(void);
void gd32_bemf_commutation(uint8_t bemf_a, uint8_t bemf_b, uint8_t bemf_c);

#endif /* SIMPLEFOC_GD32_H */
