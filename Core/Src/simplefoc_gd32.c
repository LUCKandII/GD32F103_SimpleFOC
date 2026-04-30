/*!
    \file    simplefoc_gd32.c
    \brief   SimpleFOC GD32F103 硬件抽象层实现

    实现 SimpleFOC hardware_api.h 和 current_sense/hardware_api.h 定义的接口
*/

#include "simplefoc_gd32.h"

/* GD32系统时钟频率（由system_gd32f10x.c提供） */
extern uint32_t SystemCoreClock;

static void gd32_gpio_config_af(uint32_t port, uint32_t pin);
static void gd32_gpio_config_adc(uint32_t port, uint32_t pin);
static uint32_t gd32_calculate_arr(uint32_t freq);
uint16_t gd32_adc_read_polling(uint32_t channel);
uint16_t gd32_adc_read_polling(uint32_t channel);

/* 静态变量 ---------------------------------------------------------------*/
static GD32DriverParams g_driver_params;
static GD32CurrentSenseParams g_current_sense_params;
static GD32InputCaptureParams g_input_capture_params;

/* 内部函数 ---------------------------------------------------------------*/

/*!
    \brief      配置GPIO为复用推挽输出
    \param[in]  port: GPIO端口基址
    \param[in]  pin: GPIO引脚号
*/
static void gd32_gpio_config_af(uint32_t port, uint32_t pin)
{
    if (port == GPIOA) {
        rcu_periph_clock_enable(RCU_GPIOA);
    } else if (port == GPIOB) {
        rcu_periph_clock_enable(RCU_GPIOB);
    } else if (port == GPIOC) {
        rcu_periph_clock_enable(RCU_GPIOC);
    }
    rcu_periph_clock_enable(RCU_AF);

    gpio_init(port, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, pin);
}

/*!
    \brief      配置GPIO为模拟输入（ADC）
    \param[in]  port: GPIO端口基址
    \param[in]  pin: GPIO引脚号
*/
static void gd32_gpio_config_adc(uint32_t port, uint32_t pin)
{
    if (port == GPIOA) {
        rcu_periph_clock_enable(RCU_GPIOA);
    } else if (port == GPIOB) {
        rcu_periph_clock_enable(RCU_GPIOB);
    }
    gpio_init(port, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, pin);
}

/*!
    \brief      计算PWM ARR值
    \param[in]  freq: PWM频率
    \retval     ARR值
*/
static uint32_t gd32_calculate_arr(uint32_t freq)
{
    return (SystemCoreClock / freq) - 1;
}

/* 公共接口实现 ------------------------------------------------------------*/

/*!
    \brief      配置TIMER0 6路互补PWM
    \param[in]  pwm_frequency: PWM频率（Hz）
    \param[in]  dead_zone: 死区时间比例 [0, 1]
    \param[in]  pins: 6个PWM引脚
    \retval     驱动器参数指针或失败标志
*/
void* _configure6PWM(long pwm_frequency, float dead_zone,
                    const int pinA_h, const int pinA_l,
                    const int pinB_h, const int pinB_l,
                    const int pinC_h, const int pinC_l)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct timer_ocintpara;
    timer_break_parameter_struct timer_breakpara;

    /* 使能定时器和GPIO时钟 */
    rcu_periph_clock_enable(RCU_TIMER0);
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_AF);

    /* 配置PWM输出引脚 - TIMER0 高级定时器
       High side: PA8 (CH0), PA9 (CH1), PA10 (CH2)
       Low side ON gates: PA7 (CH0_ON), PB0 (CH1_ON), PB1 (CH2_ON) */
    gd32_gpio_config_af(GPIOA, PWM_PH_A_HIGH);  /* PA8 - TIMER0_CH0 */
    gd32_gpio_config_af(GPIOA, PWM_PH_A_LOW);   /* PA7 - TIMER0_CH0_ON */
    gd32_gpio_config_af(GPIOA, PWM_PH_B_HIGH);  /* PA9 - TIMER0_CH1 */
    gd32_gpio_config_af(GPIOB, PWM_PH_B_LOW);   /* PB0 - TIMER0_CH1_ON */
    gd32_gpio_config_af(GPIOA, PWM_PH_C_HIGH);  /* PA10 - TIMER0_CH2 */
    gd32_gpio_config_af(GPIOB, PWM_PH_C_LOW);   /* PB1 - TIMER0_CH2_ON */

    /* 复位TIMER0 */
    timer_deinit(TIMER0);

    /* 配置TIMER0基础参数 */
    timer_initpara.prescaler         = 0;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = gd32_calculate_arr(pwm_frequency);
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER0, &timer_initpara);

    /* 配置通道输出参数 - 互补PWM模式 */
    timer_ocintpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.outputstate  = TIMER_CCX_ENABLE;
    timer_ocintpara.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    timer_ocintpara.outputnstate = TIMER_CCXN_ENABLE;
    timer_ocintpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    timer_ocintpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;

    /* 配置三个通道 */
    timer_channel_output_config(TIMER0, TIMER_CH_0, &timer_ocintpara);
    timer_channel_output_config(TIMER0, TIMER_CH_1, &timer_ocintpara);
    timer_channel_output_config(TIMER0, TIMER_CH_2, &timer_ocintpara);

    /* 配置各通道PWM模式和脉冲值 */
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, 0);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_0, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_0, TIMER_OC_SHADOW_DISABLE);

    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_1, 0);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_1, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_1, TIMER_OC_SHADOW_DISABLE);

    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, 0);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_2, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_2, TIMER_OC_SHADOW_DISABLE);

    /* 配置死区和断路功能 */
    timer_break_struct_para_init(&timer_breakpara);
    timer_breakpara.deadtime = (uint16_t)(dead_zone * 255);
    timer_breakpara.breakpolarity = TIMER_BREAK_POLARITY_LOW;
    timer_breakpara.outputautostate = TIMER_OUTAUTO_ENABLE;
    timer_breakpara.breakstate = TIMER_BREAK_ENABLE;
    timer_break_config(TIMER0, &timer_breakpara);

    /* 使能主输出 */
    timer_primary_output_config(TIMER0, ENABLE);

    /* 使能自动重载 */
    timer_auto_reload_shadow_enable(TIMER0);

    /* 保存参数 */
    g_driver_params.timer_periph = TIMER0;
    g_driver_params.pwm_frequency = pwm_frequency;
    g_driver_params.dead_zone = dead_zone;
    g_driver_params.period = timer_initpara.period;
    g_driver_params.num_channels = 6;

    /* 使能定时器 */
    timer_enable(TIMER0);

    return &g_driver_params;
}

/*!
    \brief      写入6路PWM占空比
    \param[in]  dc_a/b/c: 三相占空比 [0, 1]
    \param[in]  phase_state: 相状态数组
    \param[in]  params: 驱动器参数
*/
void _writeDutyCycle6PWM(float dc_a, float dc_b, float dc_c,
                          PhaseState *phase_state, void* params)
{
    GD32DriverParams* p = (GD32DriverParams*)params;
    uint16_t period = p->period;

    /* 计算各相脉冲值 */
    uint16_t pulse_a = (uint16_t)(dc_a * period);
    uint16_t pulse_b = (uint16_t)(dc_b * period);
    uint16_t pulse_c = (uint16_t)(dc_c * period);

    /* Phase A */
    if (phase_state[0] == PHASE_HI || phase_state[0] == PHASE_ON) {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, pulse_a);
    } else if (phase_state[0] == PHASE_LO) {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, 0);
    }

    /* Phase B */
    if (phase_state[1] == PHASE_HI || phase_state[1] == PHASE_ON) {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_1, pulse_b);
    } else if (phase_state[1] == PHASE_LO) {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_1, 0);
    }

    /* Phase C */
    if (phase_state[2] == PHASE_HI || phase_state[2] == PHASE_ON) {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, pulse_c);
    } else if (phase_state[2] == PHASE_LO) {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, 0);
    }
}

/*!
    \brief      设置单相PWM占空比（简化接口）
    \param[in]  phase: 相号 (0=A, 1=B, 2=C)
    \param[in]  duty_cycle: 占空比 [0, 1]
*/
void gd32_set_pwm_duty(uint8_t phase, float duty_cycle)
{
    uint16_t pulse = (uint16_t)(duty_cycle * g_driver_params.period);
    uint16_t channel;

    switch (phase) {
        case 0: channel = TIMER_CH_0; break;
        case 1: channel = TIMER_CH_1; break;
        case 2: channel = TIMER_CH_2; break;
        default: return;
    }

    timer_channel_output_pulse_value_config(TIMER0, channel, pulse);
}

/*!
    \brief      设置PWM频率
    \param[in]  freq_hz: 频率（Hz）
*/
void gd32_set_pwm_frequency(uint32_t freq_hz)
{
    uint16_t new_period = gd32_calculate_arr(freq_hz);

    timer_disable(TIMER0);
    timer_autoreload_value_config(TIMER0, new_period);
    g_driver_params.period = new_period;
    timer_enable(TIMER0);
}

/*!
    \brief      获取TIMER1周期值（ARR）
    \retval     ARR值
*/
uint16_t gd32_get_timer_period(void)
{
    return g_driver_params.period;
}

/*!
    \brief      ADC基础初始化（双闭环模式使用）
    \brief      仅初始化PA1用于VBUS采样
*/
void gd32_adc_basic_init(void)
{
    /* 使能ADC1时钟 */
    rcu_periph_clock_enable(RCU_ADC1);
    rcu_periph_clock_enable(RCU_GPIOA);

    /* 配置ADC时钟：APB2/8 = 9MHz @ 72MHz */
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV8);

    /* 配置PA1为模拟输入（VBUS） */
    gd32_gpio_config_adc(GPIOA, GPIO_PIN_1);  /* PA1 - 母线电压V_BUS */

    /* ADC复位 */
    adc_deinit(ADC1);

    /* ADC配置 */
    adc_mode_config(ADC_MODE_FREE);          /* 独立模式 */
    adc_data_alignment_config(ADC1, ADC_DATAALIGN_RIGHT);  /* 右对齐 */
    adc_channel_length_config(ADC1, ADC_REGULAR_CHANNEL, 1U);  /* 规则组1个通道 */

    /* 禁用外部触发 */
    adc_external_trigger_config(ADC1, ADC_REGULAR_CHANNEL, ADC0_1_2_EXTTRIG_REGULAR_NONE);

    /* 使能ADC */
    adc_enable(ADC1);
    delay_1ms(1U);

    /* ADC校准 */
    adc_calibration_enable(ADC1);
}

/*!
    \brief      ADC完整初始化（三闭环模式使用）
    \brief      初始化PA1-6全部ADC通道用于电流和电压采样
*/
void gd32_adc_full_init(void)
{
    /* 使能ADC1时钟 */
    rcu_periph_clock_enable(RCU_ADC1);
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);

    /* 配置ADC时钟：APB2/8 = 9MHz @ 72MHz */
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV8);

    /* 配置ADC引脚为模拟输入 - 按readme-claude.md分配
       PA2: I_A (low-side current)
       PA3: I_B (low-side current)
       PA4: V_A (phase voltage)
       PA5: V_B (phase voltage)
       PA6: V_C (phase voltage)
       PA1: VBUS (bus voltage) */
    gd32_gpio_config_adc(GPIOA, GPIO_PIN_2);  /* PA2 - 电流采样I_A */
    gd32_gpio_config_adc(GPIOA, GPIO_PIN_3);  /* PA3 - 电流采样I_B */
    gd32_gpio_config_adc(GPIOA, GPIO_PIN_4);  /* PA4 - 相电压V_A */
    gd32_gpio_config_adc(GPIOA, GPIO_PIN_5);  /* PA5 - 相电压V_B */
    gd32_gpio_config_adc(GPIOA, GPIO_PIN_6);  /* PA6 - 相电压V_C */
    gd32_gpio_config_adc(GPIOA, GPIO_PIN_1);  /* PA1 - 母线电压V_BUS */

    /* ADC复位 */
    adc_deinit(ADC1);

    /* ADC配置 */
    adc_mode_config(ADC_MODE_FREE);          /* 独立模式 */
    adc_data_alignment_config(ADC1, ADC_DATAALIGN_RIGHT);  /* 右对齐 */
    adc_channel_length_config(ADC1, ADC_REGULAR_CHANNEL, 1U);  /* 规则组1个通道 */

    /* 禁用外部触发 */
    adc_external_trigger_config(ADC1, ADC_REGULAR_CHANNEL, ADC0_1_2_EXTTRIG_REGULAR_NONE);

    /* 使能ADC */
    adc_enable(ADC1);
    delay_1ms(1U);

    /* ADC校准 */
    adc_calibration_enable(ADC1);
}

/*!
    \brief      读取ADC值（轮询方式）
    \param[in]  channel: ADC通道号
    \retval     ADC值
*/
uint16_t gd32_adc_read_polling(uint32_t channel)
{
    /* 配置规则通道 */
    adc_regular_channel_config(ADC1, 0, channel, 0);

    /* 启动ADC转换 */
    adc_software_trigger_enable(ADC1, ADC_REGULAR_CHANNEL);

    /* 等待转换完成 */
    while (!adc_flag_get(ADC1, ADC_FLAG_EOC));

    /* 读取结果 */
    uint16_t value = adc_regular_data_read(ADC1);

    /* 清除标志 */
    adc_flag_clear(ADC1, ADC_FLAG_EOC);

    return value;
}

/*!
    \brief      配置低边电流采样ADC
    \param[in]  driver_params: 驱动器参数
    \param[in]  pinA/B/C: ADC引脚
    \retval     电流采样参数指针或失败标志
*/
void* _configureADCLowSide(const void *driver_params,
                           const int pinA, const int pinB, const int pinC)
{
    /* 初始化ADC */
    gd32_adc_full_init();

    /* 保存参数 */
    g_current_sense_params.pins[0] = pinA;
    g_current_sense_params.pins[1] = pinB;
    g_current_sense_params.pins[2] = pinC;
    g_current_sense_params.adc_voltage_conv = GD32_ADC_VOLTAGE / GD32_ADC_RESOLUTION;
    g_current_sense_params.adc_periph = ADC1;

    return &g_current_sense_params;
}

/*!
    \brief      配置相电压采样ADC
    \param[in]  driver_params: 驱动器参数
    \param[in]  pinA/B/C: ADC引脚
    \retval     电流采样参数指针或失败标志
*/
void* _configureADCInline(const void *driver_params,
                         const int pinA, const int pinB, const int pinC)
{
    /* 初始化ADC */
    gd32_adc_full_init();

    /* 保存参数 */
    g_current_sense_params.pins[0] = pinA;
    g_current_sense_params.pins[1] = pinB;
    g_current_sense_params.pins[2] = pinC;
    g_current_sense_params.adc_voltage_conv = GD32_ADC_VOLTAGE / GD32_ADC_RESOLUTION;
    g_current_sense_params.adc_periph = ADC1;

    return &g_current_sense_params;
}

/*!
    \brief      读取ADC电压值（内联采样）
    \param[in]  pinA: ADC引脚
    \param[in]  cs_params: 电流采样参数
    \retval     电压值（伏特）
*/
float _readADCVoltageInline(const int pinA, const void* cs_params)
{
    GD32CurrentSenseParams* p = (GD32CurrentSenseParams*)cs_params;
    uint32_t channel = (uint32_t)pinA;

    uint16_t adc_value = gd32_adc_read_polling(channel);

    return (float)adc_value * p->adc_voltage_conv;
}

/*!
    \brief      读取ADC电压值（低侧采样）
    \param[in]  pinA: ADC引脚
    \param[in]  cs_params: 电流采样参数
    \retval     电压值（伏特）
*/
float _readADCVoltageLowSide(const int pinA, const void* cs_params)
{
    GD32CurrentSenseParams* p = (GD32CurrentSenseParams*)cs_params;
    uint32_t channel = (uint32_t)pinA;

    uint16_t adc_value = gd32_adc_read_polling(channel);

    return (float)adc_value * p->adc_voltage_conv;
}

/*!
    \brief      启动3路ADC转换（低侧）
*/
void _startADC3PinConversionLowSide(void)
{
    /* 启动软件触发转换 */
    adc_software_trigger_enable(ADC1, ADC_REGULAR_CHANNEL);
}

/*!
    \brief      同步驱动器和ADC（低侧）
    \param[in]  driver_params: 驱动器参数
    \param[in]  cs_params: 电流采样参数
    \retval     电流采样参数指针
*/
void* _driverSyncLowSide(void* driver_params, void* cs_params)
{
    /* GD32: TIM1_TRGO 可以触发ADC注入转换
       可在此配置ADC注入触发源 */

    return cs_params;
}

/*!
    \brief      配置输入捕获（TIM2_CH0 - PA0）用于DShot输入
    \param[in]  pinA: 引脚号
    \retval     输入捕获参数指针
*/
void* _configureInputCapture(const int pinA)
{
    timer_parameter_struct timer_initpara;
    timer_ic_parameter_struct timer_icintpara;

    /* 使能TIM2和GPIOA时钟 */
    rcu_periph_clock_enable(RCU_TIMER2);
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_AF);

    /* 配置PA0为TIM2_CH0复用输入（DShot信号） */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_0);

    /* 复位TIM2 */
    timer_deinit(TIMER2);

    /* 配置TIM2基础参数 */
    timer_initpara.prescaler         = 0;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = 0xFFFF;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER2, &timer_initpara);

    /* 配置输入捕获参数 */
    timer_icintpara.icpolarity  = TIMER_IC_POLARITY_RISING;
    timer_icintpara.icselection = TIMER_IC_SELECTION_DIRECTTI;
    timer_icintpara.icprescaler = TIMER_IC_PSC_DIV1;
    timer_icintpara.icfilter    = 0;

    /* 配置CH0用于DShot捕获 */
    timer_input_capture_config(TIMER2, TIMER_CH_0, &timer_icintpara);

    /* 使能TIM2 */
    timer_enable(TIMER2);

    g_input_capture_params.timer_periph = TIMER2;
    g_input_capture_params.capture_channel = TIMER_CH_0;

    return &g_input_capture_params;
}

/*!
    \brief      获取输入捕获值
    \retval     捕获值
*/
uint16_t gd32_get_input_capture(void)
{
    return (uint16_t)TIMER_CH0CV(TIMER2);
}

/*!
    \brief      使能PWM输出
*/
void gd32_enable_pwm(void)
{
    timer_enable(TIMER0);
}

/*!
    \brief      禁用PWM输出
*/
void gd32_disable_pwm(void)
{
    timer_disable(TIMER0);
}

/*!
    \brief      微秒延时
    \param[in]  us: 微秒数
*/
void gd32_delay_microseconds(uint32_t us)
{
    uint32_t start = timer_counter_read(TIMER2);
    uint32_t ticks = us * (SystemCoreClock / 1000000U);

    while ((timer_counter_read(TIMER2) - start) < ticks) {
        /* 等待 */
    }
}

/*!
    \brief      硬件初始化
*/
void gd32_hardware_init(void)
{
    /* 配置默认6路PWM - TIMER0
       High side: PA8, PA9, PA10
       Low side ON gates: PA7, PB0, PB1 */
    _configure6PWM(25000, 0.05f,
                   (int)GPIO_PIN_8, (int)GPIO_PIN_7,    /* A: PA8, PA7 */
                   (int)GPIO_PIN_9, (int)GPIO_PIN_0,    /* B: PA9, PB0 */
                   (int)GPIO_PIN_10, (int)GPIO_PIN_1);  /* C: PA10, PB1 */
}

/*!
    \brief      配置TIM6作为主控制循环定时器（10kHz）
    \retval     无
    \note       TIM6用于10kHz主控制循环中断
               ARR = 7200 @ 72MHz -> 10kHz
*/
void gd32_control_loop_init(void)
{
    timer_parameter_struct timer_initpara;

    /* 使能TIM6时钟（APB1） */
    rcu_periph_clock_enable(RCU_TIMER6);

    /* 复位TIM6 */
    timer_deinit(TIMER6);

    /* 配置TIM6基础参数
       72MHz / 7200 = 10kHz */
    timer_initpara.prescaler         = 0;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = 7200 - 1;  /* 10kHz */
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER6, &timer_initpara);

    /* 使能TIM6更新中断 */
    timer_interrupt_enable(TIMER6, TIMER_INT_UP);

    /* 使能TIM6 */
    timer_enable(TIMER6);
}

/*!
    \brief      配置TIM3作为DShot输入捕获（带DMA）
    \param[in]  无
    \retval     无
    \note       PA4作为DShot输入，TIM3_CH2
               使用DMA接收脉冲宽度
*/
void gd32_input_capture_init(void)
{
    timer_parameter_struct timer_initpara;
    timer_ic_parameter_struct timer_icintpara;

    /* 使能TIM3和GPIOA时钟 */
    rcu_periph_clock_enable(RCU_TIMER3);
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_AF);

    /* 配置PA4为TIM3_CH2复用输入（DSHOT） */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_4);

    /* 复位TIM3 */
    timer_deinit(TIMER3);

    /* 配置TIM3基础参数 */
    timer_initpara.prescaler         = 0;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = 0xFFFF;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER3, &timer_initpara);

    /* 配置输入捕获参数 */
    timer_icintpara.icpolarity  = TIMER_IC_POLARITY_RISING;
    timer_icintpara.icselection = TIMER_IC_SELECTION_DIRECTTI;
    timer_icintpara.icprescaler = TIMER_IC_PSC_DIV1;
    timer_icintpara.icfilter    = 0;

    /* 配置CH2用于DShot捕获 */
    timer_input_capture_config(TIMER3, TIMER_CH_2, &timer_icintpara);

    /* 使能TIM3 */
    timer_enable(TIMER3);
}

/*!
    \brief      配置ADC同步采样（TIM0_TRGO触发插入转换）
    \retval     无
    \note       TIM0的TRGO信号触发ADC1插入转换
               用于FOC电流采样同步
*/
void gd32_adc_sync_init(void)
{
    /* 配置插入通道长度（3个通道用于电流采样） */
    adc_channel_length_config(ADC1, ADC_INSERTED_CHANNEL, 3U);

    /* 配置插入通道序列 - 按readme-claude.md分配
       插入通道0: PA2 (I_A) - ADC_CHANNEL_2
       插入通道1: PA3 (I_B) - ADC_CHANNEL_3
       插入通道2: PA4 (V_A) - ADC_CHANNEL_4 (或用于过流检测) */
    adc_inserted_channel_config(ADC1, 0, ADC_CHANNEL_2, 0);
    adc_inserted_channel_config(ADC1, 1, ADC_CHANNEL_3, 0);
    adc_inserted_channel_config(ADC1, 2, ADC_CHANNEL_4, 0);

    /* 配置插入组外部触发源为TIM0_TRGO */
    adc_external_trigger_config(ADC1, ADC_INSERTED_CHANNEL, ADC0_1_EXTTRIG_INSERTED_T0_TRGO);

    /* 使能ADC */
    adc_enable(ADC1);
    delay_1ms(1U);

    /* ADC校准 */
    adc_calibration_enable(ADC1);
}

/*!
    \brief      读取所有ADC采样值（插入组）
    \param[out] samples: 采样结果结构体指针
    \retval     无
*/
void gd32_adc_read_all(GD32ADCSamples* samples)
{
    /* 读取插入组数据（12位ADC，右对齐） */
    samples->phase_a_current = adc_inserted_data_read(ADC1, 0);
    samples->phase_b_current = adc_inserted_data_read(ADC1, 1);
    samples->phase_c_current = adc_inserted_data_read(ADC1, 2);
}

/*!
    \brief      配置比较器/BEMF检测（TIM3通道）
    \retval     无
    \note       配置PB7/PB8/PB9作为TIM3输入用于BEMF检测
               PB7=TIMER3_CH0, PB8=TIMER3_CH1, PB9=TIMER3_CH2
*/
void gd32_comp_init(void)
{
    /* 使能SYSCFG和GPIOB时钟 */
    rcu_periph_clock_enable(RCU_CFG0);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_AF);

    /* 配置PB7/PB8/PB9为TIM3复用功能输入（BEMF检测） */
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_7);   /* TIM3_CH0 */
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_8);   /* TIM3_CH1 */
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);   /* TIM3_CH2 */
}

/* 六步换相相关变量 ---------------------------------------------------*/
/* 120度梯形波换相表
   表索引表示换相步骤，值表示各相状态
   格式: {A相状态, B相状态, C相状态}
   PHASE_HI = 高侧导通, PHASE_LO = 低侧导通, PHASE_OFF = 高阻态 */
static const PhaseState commutation_table_120[6][3] = {
    {PHASE_HI, PHASE_LO, PHASE_OFF},  /* Step 0: AH-BL */
    {PHASE_OFF, PHASE_HI, PHASE_LO},  /* Step 1: BH-CL */
    {PHASE_LO, PHASE_OFF, PHASE_HI},  /* Step 2: AL-CH */
    {PHASE_HI, PHASE_OFF, PHASE_LO}, /* Step 3: AH-CL */
    {PHASE_LO, PHASE_HI, PHASE_OFF}, /* Step 4: BL-BH */
    {PHASE_OFF, PHASE_LO, PHASE_HI}  /* Step 5: CL-AH */
};

/* 当前换相步骤 */
static uint8_t g_commutation_step = 0;

/*!
    \brief      设置换相间隔（基于TIM6中断的软件定时）
    \param[in]  interval: 换相间隔（TIM6中断次数）
    \retval     无
    \note       换相频率由电机极对数和转速决定
               间隔 = 60s / (RPM × 极对数 × 6) × 10kHz(TIM6频率)
*/
static uint32_t g_commutation_interval = 7200;  /* 默认10kHz/6 ≈ 1.67kHz换相 */

void gd32_set_commutation_interval(uint32_t interval)
{
    g_commutation_interval = interval;
}

/*!
    \brief      执行一步换相
    \param[in]  step: 换相步骤 (0-5)
    \retval     无
    \note       根据换相表设置三相PWM状态
*/
void gd32_commutation_step(uint8_t step)
{
    PhaseState states[3];

    /* 限制步骤在有效范围内 */
    step = step % 6;
    g_commutation_step = step;

    /* 获取换相状态 */
    states[0] = commutation_table_120[step][0];  /* A相 */
    states[1] = commutation_table_120[step][1];  /* B相 */
    states[2] = commutation_table_120[step][2];  /* C相 */

    /* 设置三相状态（使用50%占空比作为初始值，实际由电机控制算法决定） */
    /* 对于六步换相，高侧开启时占空比决定电机电压，低侧开启时全开 */
    if (states[0] == PHASE_HI) {
        gd32_set_pwm_duty(0, 0.5f);
    } else if (states[0] == PHASE_LO) {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, g_driver_params.period);
    } else {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, 0);
    }

    if (states[1] == PHASE_HI) {
        gd32_set_pwm_duty(1, 0.5f);
    } else if (states[1] == PHASE_LO) {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_1, g_driver_params.period);
    } else {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_1, 0);
    }

    if (states[2] == PHASE_HI) {
        gd32_set_pwm_duty(2, 0.5f);
    } else if (states[2] == PHASE_LO) {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, g_driver_params.period);
    } else {
        timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, 0);
    }
}

/*!
    \brief      前进换相一步
    \retval     无
    \note       按顺序执行下一步换相
*/
void gd32_advance_commutation(void)
{
    g_commutation_step++;
    g_commutation_step = g_commutation_step % 6;
    gd32_commutation_step(g_commutation_step);
}

/*!
    \brief      获取当前换相步骤
    \retval     当前步骤 (0-5)
*/
uint8_t gd32_get_commutation_step(void)
{
    return g_commutation_step;
}

/*!
    \brief      基于BEMF检测的换相（简化版）
    \param[in]  bemf_a/b/c: 三相BEMF状态 (0或1)
    \retval     无
    \note       根据BEMF过零检测结果确定转子位置并换相
               这是无传感器BLDC启动的简化实现
*/
void gd32_bemf_commutation(uint8_t bemf_a, uint8_t bemf_b, uint8_t bemf_c)
{
    /* 简化的BEMF换相逻辑
       根据三相BEMF状态确定换相步骤 */

    /* 检测哪一相当前正在换相（高阻抗） */
    if (bemf_a == 0 && bemf_b == 1 && bemf_c == 0) {
        /* A相悬空，B相通正，C相通负 -> 换相到下一步 */
        gd32_advance_commutation();
    } else if (bemf_a == 0 && bemf_b == 0 && bemf_c == 1) {
        /* A相悬空，B相通负，C相通正 -> 换相到下一步 */
        gd32_advance_commutation();
    } else if (bemf_a == 1 && bemf_b == 0 && bemf_c == 0) {
        /* A相通正，B相悬空，C相通负 -> 换相到下一步 */
        gd32_advance_commutation();
    } else if (bemf_a == 0 && bemf_b == 0 && bemf_c == 1) {
        /* A相通负，B相悬空，C相通正 -> 换相到下一步 */
        gd32_advance_commutation();
    } else if (bemf_a == 1 && bemf_b == 0 && bemf_c == 0) {
        /* A相通正，B相通负，C相悬空 -> 换相到下一步 */
        gd32_advance_commutation();
    } else if (bemf_a == 0 && bemf_b == 1 && bemf_c == 0) {
        /* A相通负，B相通正，C相悬空 -> 换相到下一步 */
        gd32_advance_commutation();
    }
    /* 否则保持当前状态 */
}

/*!
    \brief      初始化USART2用于VBUS数据发送
    \param[in]  baudrate: 波特率（如115200）
    \param[out] 无
    \retval     无
    \note       双闭环模式下调用，用于通过USART2发送母线电压数据
*/
void gd32_uart_init(uint32_t baudrate)
{
    /* 使能USART2时钟 */
    rcu_periph_clock_enable(RCU_USART2);

    /* 配置USART2参数 */
    usart_deinit(USART2);
    usart_baudrate_set(USART2, baudrate);
    usart_word_length_set(USART2, USART_WL_8BIT);
    usart_stop_bit_set(USART2, USART_STB_1BIT);
    usart_parity_config(USART2, USART_PM_NONE);
    usart_receive_config(USART2, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART2, USART_TRANSMIT_ENABLE);
    usart_enable(USART2);
}

/*!
    \brief      通过USART2发送VBUS电压数据
    \param[in]  vbus_voltage: 母线电压值（伏特）
    \param[out] 无
    \retval     无
    \note       发送格式: "VBUS:12.34V\r\n"
*/
void gd32_uart_vbus_send(float vbus_voltage)
{
    /* 手动格式化VBUS数据为字符串 - 避免使用snprintf减小代码大小 */
    char buffer[16];
    uint16_t vbus_int = (uint16_t)vbus_voltage;
    uint16_t vbus_frac = (uint16_t)((vbus_voltage - (float)vbus_int) * 100.0f);

    /* 构建字符串: "VBUS:XX.XXV\r\n" */
    buffer[0] = 'V';
    buffer[1] = 'B';
    buffer[2] = 'U';
    buffer[3] = 'S';
    buffer[4] = ':';
    buffer[5] = '0' + (char)(vbus_int / 10);
    buffer[6] = '0' + (char)(vbus_int % 10);
    buffer[7] = '.';
    buffer[8] = '0' + (char)(vbus_frac / 10);
    buffer[9] = '0' + (char)(vbus_frac % 10);
    buffer[10] = 'V';
    buffer[11] = '\r';
    buffer[12] = '\n';
    buffer[13] = '\0';

    const char *p = buffer;
    while (*p) {
        usart_data_transmit(USART2, (uint8_t)*p++);
        while (USART_STAT_TBE == (USART_STAT(USART2) & USART_STAT_TBE)) {
            /* 等待发送完成 */
        }
    }
}

/*!
    \brief      读取母线电压ADC值
    \param[in]  无
    \param[out] 无
    \retval     母线电压值（伏特）
    \note       通过ADC1_CHANNEL_1 (PA1) 读取母线电压
*/
float gd32_adc_read_vbus(void)
{
    uint16_t adc_value = gd32_adc_read_polling(ADC_CHANNEL_1); /* PA1 */
    return (float)adc_value * g_current_sense_params.adc_voltage_conv;
}
