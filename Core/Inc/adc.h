/*!
    \file    adc.h
    \brief   ADC配置头文件 - 6个ADC通道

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

#ifndef ADC_H
#define ADC_H

#include "gd32f10x.h"

/* ADC通道定义:
   GD32F103的ADC0有16个外部通道,对应16个GPIO引脚
   本工程使用以下6个通道(对应ADC0的CH0-CH5):

   ADC_CH0 -> PA0 (复用功能: TIMER0_CH0, TIMER1_CH0, WKUP)
   ADC_CH1 -> PA1 (复用功能: TIMER0_CH1, TIMER1_CH1)
   ADC_CH2 -> PA2 (复用功能: TIMER0_CH2, TIMER1_CH2, USART2_TX)
   ADC_CH3 -> PA3 (复用功能: TIMER0_CH3, TIMER1_CH3, USART2_RX)
   ADC_CH4 -> PA4 (复用功能: SPI0_NSS, DAC0_OUT)
   ADC_CH5 -> PA5 (复用功能: SPI0_SCK, DAC1_OUT) */

#define ADC_CH0    ADC_CHANNEL_0   /*!< ADC通道0,对应PA0 */
#define ADC_CH1    ADC_CHANNEL_1   /*!< ADC通道1,对应PA1 */
#define ADC_CH2    ADC_CHANNEL_2   /*!< ADC通道2,对应PA2 */
#define ADC_CH3    ADC_CHANNEL_3   /*!< ADC通道3,对应PA3 */
#define ADC_CH4    ADC_CHANNEL_4   /*!< ADC通道4,对应PA4 */
#define ADC_CH5    ADC_CHANNEL_5   /*!< ADC通道5,对应PA5 */

/* ADC配置函数 - 初始化6个ADC通道
   - ADC0的CH0-CH5 (PA0-PA5)
   - 软件触发转换
   - 轮询方式读取 */
void adc_config(void);

/* ADC单通道采样函数 - 对指定通道进行一次ADC采样
   \param[in] channel: ADC通道号 (0-5),使用ADC_CH0-ADC_CH5宏
   \retval    ADC转换结果 (12位,0-4095) */
uint16_t adc_single_channel_get(uint8_t channel);

/* ADC多通道采样函数 - 连续读取所有6个ADC通道的值
   \param[out] adc_values: 存储ADC值的数组指针,至少6个元素
   \retval    无 */
void adc_multi_channels_get(uint16_t* adc_values);

#endif /* ADC_H */
