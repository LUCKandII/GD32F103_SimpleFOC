/*!
    \file    adc.c
    \brief   ADC配置源文件 - 6个ADC通道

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

#include "adc.h"
#include "systick.h"

/*!
    \brief      配置ADC外设和GPIO - 6个ADC通道
    \param[in]  无
    \param[out] 无
    \retval     无
    \note       配置ADC0的CH0-CH5 (PA0-PA5)为模拟输入模式
                ADC时钟配置为APB2时钟的8分频 (9MHz @ 72MHz APB2)
                ADC分辨率为12位
*/
void adc_config(void)
{
    /* 使能GPIOA时钟 - ADC通道使用GPIOA引脚 */
    rcu_periph_clock_enable(RCU_GPIOA);

    /* 使能ADC0时钟 */
    rcu_periph_clock_enable(RCU_ADC0);

    /* 配置ADC时钟 - APB2时钟8分频
       ADC时钟源为PCLK2 (72MHz),分频后为9MHz
       ADC最高时钟频率建议不超过14MHz */
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV8);

    /* 配置GPIO为模拟输入模式
       注意: ADC通道对应引脚需要配置为模拟输入模式(GPIO_MODE_AIN)
       PA0-PA5 复用功能为ADC0_CH0-CH5 */
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ,
              GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 |
              GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5);

    /* 配置ADC模式 - 独立模式(ADC_MODE_FREE)
       多个ADC独立工作,互不干扰 */
    adc_mode_config(ADC_MODE_FREE);

    /* 配置ADC数据对齐 - 右对齐(数据寄存器高4位填0)
       12位ADC转换结果存储在低12位 */
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);

    /* 配置ADC规则通道长度 - 1个通道
       本配置用于软件触发模式 */
    adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL, 1U);

    /* 配置ADC软件触发源 - 无外部触发,纯软件触发
       ADC0_1_2_EXTTRIG_REGULAR_NONE表示使用软件触发 */
    adc_external_trigger_source_config(ADC0, ADC_REGULAR_CHANNEL,
                                       ADC0_1_2_EXTTRIG_REGULAR_NONE);

    /* 使能ADC0规则通道外部触发 */
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, ENABLE);

    /* 使能ADC0 */
    adc_enable(ADC0);

    /* 等待ADC稳定 (至少1ms) */
    delay_1ms(1U);

    /* 校准ADC0 - 进行校准可以提高ADC精度
       校准过程会自动校准内部电路,消除偏移误差 */
    adc_calibration_enable(ADC0);
}

/*!
    \brief      获取单个ADC通道的转换值
    \param[in]  channel: ADC通道号 (0-5),使用ADC_CHANNEL_0-ADC_CHANNEL_5
    \retval     ADC转换结果 (12位,范围0-4095)
    \note       此函数使用软件触发方式进行单次转换
                转换结果为二进制格式,需要根据Vref进行换算
                公式: Voltage = ADC_Value * Vref / 4095
*/
uint16_t adc_single_channel_get(uint8_t channel)
{
    /* 配置ADC规则通道:
       - ADC0
       - 规则通道序号0(仅用于本次转换)
       - 通道号由参数指定
       - 采样时间: 7.5个ADC时钟周期 (最快配置) */
    adc_regular_channel_config(ADC0, 0U, channel, ADC_SAMPLETIME_7POINT5);

    /* 使能ADC软件触发 - 启动本次转换 */
    adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);

    /* 等待转换完成 - 检测EOC(转换结束)标志 */
    while(!adc_flag_get(ADC0, ADC_FLAG_EOC)){
    }

    /* 清除转换结束标志 */
    adc_flag_clear(ADC0, ADC_FLAG_EOC);

    /* 读取ADC转换结果并返回 */
    return (uint16_t)adc_regular_data_read(ADC0);
}

/*!
    \brief      获取多个ADC通道的转换值
    \param[out] adc_values: 指向存储结果的数组指针,至少6个元素
    \param[out] 无
    \retval     无
    \note       依次读取CH0-CH5共6个通道的ADC值
                采样时间采用7.5个ADC时钟周期
*/
void adc_multi_channels_get(uint16_t* adc_values)
{
    uint8_t i;

    /* 依次读取6个ADC通道 */
    for(i = 0; i < 6; i++){
        adc_values[i] = adc_single_channel_get(i);
    }
}
