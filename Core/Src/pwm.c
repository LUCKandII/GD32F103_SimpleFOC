/*!
    \file    pwm.c
    \brief   PWM输出配置源文件 - 6个PWM通道(使用3个定时器)

    \version 2026-02-12, V2.7.0, firmware for GD32F10x
*/

/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#include "pwm.h"

/* PWM频率设置 - 默认为1kHz (周期1ms) */
#define DEFAULT_PWM_FREQ    1000U                    /* 1kHz */

/* PWM周期计数值 - 72MHz / 1000Hz = 72000 */
static uint32_t g_pwm_period = 72000U;

/* PWM占空比值数组 - 存储各通道当前占空比对应的计数值 */
static uint16_t g_pwm_pulse[6] = {36000, 36000, 36000, 36000, 36000, 36000};

/*!
    \brief      配置TIMER1的PWM输出 (CH0:PA8, CH1:PA9)
    \param[in]  无
    \param[out] 无
    \retval     无
    \note       TIMER1挂载在APB2时钟域,频率为72MHz
                配置为:
                - 计数模式: 边沿对齐,向上计数
                - PWM模式: PWM模式0 (有效电平为高)
                - 预分频: 0 (不分频)
                - 周期: g_pwm_period (决定PWM频率)
*/
static void timer1_pwm_config(void)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct timer_ocintpara;

    /* 使能TIMER1时钟 - TIMER1在APB2总线 */
    rcu_periph_clock_enable(RCU_TIMER1);

    /* 使能GPIOA时钟和复用功能时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_AF);

    /* 配置PA8,PA9为TIMER1_CH0,TIMER1_CH1复用推挽输出 */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_8 | GPIO_PIN_9);

    /* 复位TIMER1 */
    timer_deinit(TIMER1);

    /* 配置TIMER1基础参数:
       - 预分频值: 0 (定时器时钟 = AHB时钟 = 72MHz)
       - 计数模式: 向上计数
       - 周期: g_pwm_period (决定PWM频率)
       - 时钟分频: 不分频 */
    timer_initpara.prescaler         = 0;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = g_pwm_period;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER1, &timer_initpara);

    /* 配置TIMER1通道输出参数:
       - 输出极性: 高电平有效
       - 输出状态: 使能
       - 互补输出: 关闭
       - 空闲状态: 低 */
    timer_ocintpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.outputstate  = TIMER_CCX_ENABLE;
    timer_ocintpara.ocnpolarity = TIMER_OCN_POLARITY_HIGH;
    timer_ocintpara.outputnstate = TIMER_CCXN_DISABLE;
    timer_ocintpara.ocidlestate = TIMER_OC_IDLE_STATE_LOW;
    timer_ocintpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;

    /* 配置TIMER1_CH0和CH1输出 */
    timer_channel_output_config(TIMER1, TIMER_CH_0, &timer_ocintpara);
    timer_channel_output_config(TIMER1, TIMER_CH_1, &timer_ocintpara);

    /* 配置TIMER1_CH0 - PWM模式0,占空比初始50% */
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_0, g_pwm_pulse[0]);
    timer_channel_output_mode_config(TIMER1, TIMER_CH_0, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER1, TIMER_CH_0, TIMER_OC_SHADOW_DISABLE);

    /* 配置TIMER1_CH1 - PWM模式0,占空比初始50% */
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_1, g_pwm_pulse[1]);
    timer_channel_output_mode_config(TIMER1, TIMER_CH_1, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER1, TIMER_CH_1, TIMER_OC_SHADOW_DISABLE);

    /* 使能TIMER1自动重载预装载 */
    timer_auto_reload_shadow_enable(TIMER1);

    /* 使能TIMER1计数 */
    timer_enable(TIMER1);
}

/*!
    \brief      配置TIMER2的PWM输出 (CH0:PA0, CH1:PA1)
    \param[in]  无
    \param[out] 无
    \retval     无
    \note       TIMER2挂载在APB1总线,频率为72MHz(APB1分频为1时)
*/
static void timer2_pwm_config(void)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct timer_ocintpara;

    /* 使能TIMER2时钟 - TIMER2在APB1总线 */
    rcu_periph_clock_enable(RCU_TIMER2);

    /* 配置PA0,PA1为TIMER2_CH0,TIMER2_CH1复用推挽输出 */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_0 | GPIO_PIN_1);

    /* 复位TIMER2 */
    timer_deinit(TIMER2);

    /* 配置TIMER2基础参数 */
    timer_initpara.prescaler         = 0;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period           = g_pwm_period;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER2, &timer_initpara);

    /* 配置TIMER2通道输出参数 */
    timer_ocintpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.outputstate  = TIMER_CCX_ENABLE;
    timer_ocintpara.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    timer_ocintpara.outputnstate = TIMER_CCXN_DISABLE;
    timer_ocintpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    timer_ocintpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;

    /* 配置TIMER2_CH0和CH1输出 */
    timer_channel_output_config(TIMER2, TIMER_CH_0, &timer_ocintpara);
    timer_channel_output_config(TIMER2, TIMER_CH_1, &timer_ocintpara);

    /* 配置TIMER2_CH0 - PWM模式0,占空比50% */
    timer_channel_output_pulse_value_config(TIMER2, TIMER_CH_0, g_pwm_pulse[2]);
    timer_channel_output_mode_config(TIMER2, TIMER_CH_0, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER2, TIMER_CH_0, TIMER_OC_SHADOW_DISABLE);

    /* 配置TIMER2_CH1 - PWM模式0,占空比50% */
    timer_channel_output_pulse_value_config(TIMER2, TIMER_CH_1, g_pwm_pulse[3]);
    timer_channel_output_mode_config(TIMER2, TIMER_CH_1, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER2, TIMER_CH_1, TIMER_OC_SHADOW_DISABLE);

    /* 使能TIMER2自动重载预装载 */
    timer_auto_reload_shadow_enable(TIMER2);

    /* 使能TIMER2计数 */
    timer_enable(TIMER2);
}

/*!
    \brief      配置TIMER3的PWM输出 (CH0:PA6, CH1:PA7)
    \param[in]  无
    \param[out] 无
    \retval     无
    \note       TIMER3挂载在APB1总线,频率为72MHz(APB1分频为1时)
*/
static void timer3_pwm_config(void)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct timer_ocintpara;

    /* 使能TIMER3时钟 - TIMER3在APB1总线 */
    rcu_periph_clock_enable(RCU_TIMER3);

    /* 配置PA6,PA7为TIMER3_CH0,TIMER3_CH1复用推挽输出 */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6 | GPIO_PIN_7);

    /* 复位TIMER3 */
    timer_deinit(TIMER3);

    /* 配置TIMER3基础参数 */
    timer_initpara.prescaler         = 0;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period           = g_pwm_period;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER3, &timer_initpara);

    /* 配置TIMER3通道输出参数 */
    timer_ocintpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.outputstate  = TIMER_CCX_ENABLE;
    timer_ocintpara.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    timer_ocintpara.outputnstate = TIMER_CCXN_DISABLE;
    timer_ocintpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    timer_ocintpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;

    /* 配置TIMER3_CH0和CH1输出 */
    timer_channel_output_config(TIMER3, TIMER_CH_0, &timer_ocintpara);
    timer_channel_output_config(TIMER3, TIMER_CH_1, &timer_ocintpara);

    /* 配置TIMER3_CH0 - PWM模式0,占空比50% */
    timer_channel_output_pulse_value_config(TIMER3, TIMER_CH_0, g_pwm_pulse[4]);
    timer_channel_output_mode_config(TIMER3, TIMER_CH_0, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER3, TIMER_CH_0, TIMER_OC_SHADOW_DISABLE);

    /* 配置TIMER3_CH1 - PWM模式0,占空比50% */
    timer_channel_output_pulse_value_config(TIMER3, TIMER_CH_1, g_pwm_pulse[5]);
    timer_channel_output_mode_config(TIMER3, TIMER_CH_1, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER3, TIMER_CH_1, TIMER_OC_SHADOW_DISABLE);

    /* 使能TIMER3自动重载预装载 */
    timer_auto_reload_shadow_enable(TIMER3);

    /* 使能TIMER3计数 */
    timer_enable(TIMER3);
}

/*!
    \brief      初始化所有6个PWM通道
    \param[in]  无
    \param[out] 无
    \retval     无
    \note       调用3个定时器的PWM配置函数
                初始化后所有PWM通道输出1kHz、50%占空比的方波
*/
void pwm_config(void)
{
    /* 配置TIMER1 (PA8, PA9) */
    timer1_pwm_config();

    /* 配置TIMER2 (PA0, PA1) */
    timer2_pwm_config();

    /* 配置TIMER3 (PA6, PA7) */
    timer3_pwm_config();
}

/*!
    \brief      设置指定PWM通道的占空比
    \param[in]  channel: PWM通道号 (0-5)
                   0: TIMER1_CH0 (PA8)
                   1: TIMER1_CH1 (PA9)
                   2: TIMER2_CH0 (PA0)
                   3: TIMER2_CH1 (PA1)
                   4: TIMER3_CH0 (PA6)
                   5: TIMER3_CH1 (PA7)
    \param[in]  duty_cycle: 占空比 (0-100),表示百分比
                   0  = 0%占空比 (输出低电平)
                   50 = 50%占空比
                   100 = 100%占空比 (输出高电平)
    \param[out] 无
    \retval     无
    \note       占空比 = pulse / period * 100%
                占空比为0时输出一直为低
                占空比为100时输出一直为高
*/
void pwm_set_duty_cycle(pwm_channel_enum channel, uint16_t duty_cycle)
{
    uint32_t timer_periph;
    uint16_t channelx;
    uint32_t pulse;

    /* 参数有效性检查 */
    if(channel > PWM_CH5){
        return;
    }

    /* 限制占空比范围 */
    if(duty_cycle > 100){
        duty_cycle = 100;
    }

    /* 计算新的脉冲计数值
       pulse = period * duty_cycle / 100 */
    pulse = (g_pwm_period * duty_cycle) / 100;
    g_pwm_pulse[channel] = (uint16_t)pulse;

    /* 根据通道号选择对应的定时器和通道 */
    switch(channel){
        case PWM_CH0:
            timer_periph = TIMER1;
            channelx = TIMER_CH_0;
            break;
        case PWM_CH1:
            timer_periph = TIMER1;
            channelx = TIMER_CH_1;
            break;
        case PWM_CH2:
            timer_periph = TIMER2;
            channelx = TIMER_CH_0;
            break;
        case PWM_CH3:
            timer_periph = TIMER2;
            channelx = TIMER_CH_1;
            break;
        case PWM_CH4:
            timer_periph = TIMER3;
            channelx = TIMER_CH_0;
            break;
        case PWM_CH5:
            timer_periph = TIMER3;
            channelx = TIMER_CH_1;
            break;
        default:
            return;
    }

    /* 更新定时器通道的脉冲值 */
    timer_channel_output_pulse_value_config(timer_periph, channelx, (uint16_t)pulse);
}

/*!
    \brief      设置所有PWM通道的频率
    \param[in]  freq_hz: PWM频率,单位Hz
                   例如: 1000 = 1kHz (周期1ms)
                        100 = 100Hz (周期10ms)
    \param[out] 无
    \retval     无
    \note       此函数会重新计算所有通道的周期和占空比
                占空比保持当前设置的值不变
                频率设置范围受定时器位宽限制:
                - TIMER计数器为16位,最大计数值65535
                - 最小频率 = 72MHz / 65535 ≈ 1.1kHz
                - 最大频率受APB时钟限制
*/
void pwm_set_frequency(uint32_t freq_hz)
{
    uint8_t i;
    uint32_t new_period;

    /* 参数有效性检查 - 频率不能太低 */
    if(freq_hz == 0){
        freq_hz = 1;
    }

    /* 计算新的周期计数值
       period = timer_clock / freq_hz
       以72MHz时钟为例: period = 72000000 / freq_hz */
    new_period = SystemCoreClock / freq_hz;

    /* 限制period在16位范围内 */
    if(new_period > 65535){
        new_period = 65535;
    }

    /* 更新周期值和各通道占空比 */
    g_pwm_period = new_period;

    /* 重新计算各通道的占空比计数值 */
    for(i = 0; i < 6; i++){
        g_pwm_pulse[i] = (uint16_t)((g_pwm_period * g_pwm_pulse[i]) / g_pwm_period);
    }

    /* 重新配置各定时器的周期和占空比
       注意: 需要先禁用计数器,修改后再启用 */
    timer_disable(TIMER1);
    timer_autoreload_value_config(TIMER1, g_pwm_period);
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_0, g_pwm_pulse[0]);
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_1, g_pwm_pulse[1]);
    timer_enable(TIMER1);

    timer_disable(TIMER2);
    timer_autoreload_value_config(TIMER2, g_pwm_period);
    timer_channel_output_pulse_value_config(TIMER2, TIMER_CH_0, g_pwm_pulse[2]);
    timer_channel_output_pulse_value_config(TIMER2, TIMER_CH_1, g_pwm_pulse[3]);
    timer_enable(TIMER2);

    timer_disable(TIMER3);
    timer_autoreload_value_config(TIMER3, g_pwm_period);
    timer_channel_output_pulse_value_config(TIMER3, TIMER_CH_0, g_pwm_pulse[4]);
    timer_channel_output_pulse_value_config(TIMER3, TIMER_CH_1, g_pwm_pulse[5]);
    timer_enable(TIMER3);
}
