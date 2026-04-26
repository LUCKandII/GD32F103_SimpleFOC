/*!
    \file    pwm.h
    \brief   PWM输出配置头文件 - 6个PWM通道(使用3个定时器)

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

#ifndef PWM_H
#define PWM_H

#include "gd32f10x.h"

/* PWM通道定义:
   使用3个定时器各提供2个PWM通道,共6个PWM输出

   TIMER1 (APB2, 72MHz):
   - PWM_CH0: PA8  (TIMER1_CH0)
   - PWM_CH1: PA9  (TIMER1_CH1)

   TIMER2 (APB1, 36MHz):
   - PWM_CH2: PA0  (TIMER2_CH0)
   - PWM_CH3: PA1  (TIMER2_CH1)

   TIMER3 (APB1, 36MHz):
   - PWM_CH4: PA6  (TIMER3_CH0)
   - PWM_CH5: PA7  (TIMER3_CH1) */

/* PWM通道号枚举 */
typedef enum {
    PWM_CH0 = 0,   /*!< TIMER1_CH0 -> PA8 */
    PWM_CH1 = 1,   /*!< TIMER1_CH1 -> PA9 */
    PWM_CH2 = 2,   /*!< TIMER2_CH0 -> PA0 */
    PWM_CH3 = 3,   /*!< TIMER2_CH1 -> PA1 */
    PWM_CH4 = 4,   /*!< TIMER3_CH0 -> PA6 */
    PWM_CH5 = 5    /*!< TIMER3_CH1 -> PA7 */
} pwm_channel_enum;

/* PWM配置函数 - 初始化6个PWM通道
   - 使用TIMER1、TIMER2、TIMER3各2个通道
   - PWM频率: 1kHz (周期1ms)
   - 默认占空比: 50% */
void pwm_config(void);

/* PWM占空比设置函数
   \param[in] channel: PWM通道号 (0-5),使用pwm_channel_enum
   \param[in] duty_cycle: 占空比 (0-100),表示百分比
   \retval   无 */
void pwm_set_duty_cycle(pwm_channel_enum channel, uint16_t duty_cycle);

/* PWM频率设置函数 - 设置所有PWM通道的频率
   \param[in] freq_hz: 频率,单位Hz
   \retval   无
   \note     此函数会同时改变所有6个PWM通道的频率 */
void pwm_set_frequency(uint32_t freq_hz);

#endif /* PWM_H */
