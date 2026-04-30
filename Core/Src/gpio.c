/*!
    \file    gpio.c
    \brief   GPIO输出配置源文件 - 5个GPIO通道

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

#include "gpio.h"
#include "gd32f10x.h"

/* GPIO引脚定义 - 对应PB9, PA1-PA3和PB5
   注意: GPIO_CH0从PA0迁移到PB9（PA0用于DShot输入）
         GPIO_CH4从PA4迁移到PB5，避免与SPI0_NSS冲突 */
static uint32_t gpio_pin_map[5] = {
    GPIO_PIN_9,   /* 通道0: PB9 (LED指示灯) */
    GPIO_PIN_1,   /* 通道1: PA1 */
    GPIO_PIN_2,   /* 通道2: PA2 */
    GPIO_PIN_3,   /* 通道3: PA3 */
    GPIO_PIN_5    /* 通道4: PB5 (原PA4，用于避免SPI冲突) */
};

/*!
    \brief      初始化5个GPIO通道为推挽输出模式
    \param[in]  无
    \param[out] 无
    \retval     无
    \note       配置PB9, PA1-PA3和PB5为推挽输出:
                - 模式: 推挽输出 (GPIO_MODE_OUT_PP)
                - 速度: 50MHz (GPIO_OSPEED_50MHZ)
                - 初始电平: 低电平
*/
void gpio_config(void)
{
    /* 使能GPIOA和GPIOB时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);

    /* 配置PB9 (LED指示灯) 为推挽输出模式,50MHz */
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);

    /* 配置PA1-PA3为推挽输出模式,50MHz */
    gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_1);
    gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
    gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_3);

    /* 配置PB5为推挽输出模式(原PA4，用于避免SPI0_NSS冲突) */
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_5);

    /* 设置默认输出电平为低 */
    gpio_bit_reset(GPIOB, GPIO_PIN_9 | GPIO_PIN_5);
    gpio_bit_reset(GPIOA, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3);
}

/*!
    \brief      设置指定GPIO通道的输出电平
    \param[in]  channel: GPIO通道号 (0-4)
                   0 -> PA0
                   1 -> PA1
                   2 -> PA2
                   3 -> PA3
                   4 -> PB5
    \param[in]  level: 输出电平
                   0 -> 低电平
                   非0 -> 高电平
    \param[out] 无
    \retval     无
*/
void gpio_set_level(uint8_t channel, uint8_t level)
{
    /* 参数有效性检查 */
    if(channel > 4){
        return;
    }

    /* 根据通道号选择端口: GPIO_CH0在GPIOB(CH0=PB9), 其他在GPIOA */
    uint32_t port = (channel == 0 || channel == 4) ? GPIOB : GPIOA;

    /* 根据电平值设置或复位对应引脚 */
    if(level == 0){
        gpio_bit_reset(port, gpio_pin_map[channel]);
    }else{
        gpio_bit_set(port, gpio_pin_map[channel]);
    }
}

/*!
    \brief      翻转指定GPIO通道的输出电平
    \param[in]  channel: GPIO通道号 (0-4)
    \param[out] 无
    \retval     无
    \note       GD32库没有gpio_bit_toggle函数,需要手动实现翻转
*/
void gpio_toggle_level(uint8_t channel)
{
    uint32_t pin;
    uint32_t port;

    /* 参数有效性检查 */
    if(channel > 4){
        return;
    }

    /* 根据通道号选择端口: GPIO_CH0在GPIOB(CH0=PB9), 其他在GPIOA */
    port = (channel == 0 || channel == 4) ? GPIOB : GPIOA;
    pin = gpio_pin_map[channel];

    /* 读取当前引脚状态并翻转 */
    if(GPIO_BOP(port) & pin){
        /* 引脚当前为高,设置为低 */
        gpio_bit_reset(port, pin);
    }else{
        /* 引脚当前为低,设置为高 */
        gpio_bit_set(port, pin);
    }
}

/*!
    \brief      配置PA2/PA3为USART2_TX/RX（双闭环模式）
    \param[in]  无
    \param[out] 无
    \retval     无
    \note       双闭环模式下,PA2作为USART2_TX,PA3作为USART2_RX
                用于通过串口发送母线电压数据
*/
void gpio_config_uart(void)
{
    /* 使能GPIOA和USART2时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART2);

    /* 配置PA2为USART2_TX（复用推挽输出） */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);

    /* 配置PA3为USART2_RX（浮空输入） */
    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_3);
}
