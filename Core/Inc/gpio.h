/*!
    \file    gpio.h
    \brief   GPIO输出配置头文件 - 5个GPIO通道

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

#ifndef GPIO_H
#define GPIO_H

#include "gd32f10x.h"

/* GPIO端口和引脚定义 */
/* GPIO端口选择:
   - GPIOA: 复用功能I/O
   - GPIOB: 通用I/O
   - GPIOC: 通用I/O
   - GPIOD: 通用I/O (部分型号) */

/* 5个GPIO输出通道定义:
   - GPIO_CH0: PA0  (也可用作TIMER0_CH0, TIMER1_CH0, ADC0_IN0)
   - GPIO_CH1: PA1  (也可用作TIMER0_CH1, TIMER1_CH1, ADC0_IN1)
   - GPIO_CH2: PA2  (也可用作TIMER0_CH2, TIMER1_CH2, ADC0_IN2)
   - GPIO_CH3: PA3  (也可用作TIMER0_CH3, TIMER1_CH3, ADC0_IN3)
   - GPIO_CH4: PA4  (也可用作SPI0_NSS, ADC0_IN4) */

#define GPIO_CH0_PORT     GPIOA
#define GPIO_CH0_PIN      GPIO_PIN_0

#define GPIO_CH1_PORT     GPIOA
#define GPIO_CH1_PIN      GPIO_PIN_1

#define GPIO_CH2_PORT     GPIOA
#define GPIO_CH2_PIN      GPIO_PIN_2

#define GPIO_CH3_PORT     GPIOA
#define GPIO_CH3_PIN      GPIO_PIN_3

#define GPIO_CH4_PORT     GPIOA
#define GPIO_CH4_PIN      GPIO_PIN_4

/* GPIO引脚号定义数组 - 方便遍历操作 */
#define GPIO_PINS         {GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_2, GPIO_PIN_3, GPIO_PIN_4}
#define GPIO_PORT_CH0     GPIOA
#define GPIO_PORT_CH1     GPIOA
#define GPIO_PORT_CH2     GPIOA
#define GPIO_PORT_CH3     GPIOA
#define GPIO_PORT_CH4     GPIOA

/* GPIO初始化函数 - 初始化5个GPIO通道为推挽输出模式
   - 模式: 推挽输出
   - 速度: 50MHz
   - 默认状态: 低电平 */
void gpio_config(void);

/* GPIO输出控制函数 - 设置指定通道输出电平
   \param[in] channel: GPIO通道号 (0-4)
   \param[in] level: 输出电平 (0=低, 1=高) */
void gpio_set_level(uint8_t channel, uint8_t level);

/* GPIO电平翻转函数 - 翻转指定通道输出电平
   \param[in] channel: GPIO通道号 (0-4) */
void gpio_toggle_level(uint8_t channel);

#endif /* GPIO_H */
