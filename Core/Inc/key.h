/*!
    \file    key.h
    \brief   按键外部中断配置头文件 - 3个按键中断输入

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

#ifndef KEY_H
#define KEY_H

#include "gd32f10x.h"

/* 按键引脚定义:
   使用3个GPIO引脚配置为外部中断模式:

   按键1 (KEY1):
   - GPIO: PB0
   - EXTI Line: EXTI_0
   - 中断向量: EXTI0_IRQn

   按键2 (KEY2):
   - GPIO: PB1
   - EXTI Line: EXTI_1
   - 中断向量: EXTI1_IRQn

   按键3 (KEY3):
   - GPIO: PB2
   - EXTI Line: EXTI_2
   - 中断向量: EXTI2_IRQn

   注意: 按键按下时通常为低电平(接地),需要配置上拉电阻 */

/* 按键端口和引脚定义 */
#define KEY1_PORT          GPIOB
#define KEY1_PIN           GPIO_PIN_0

#define KEY2_PORT          GPIOB
#define KEY2_PIN           GPIO_PIN_1

#define KEY3_PORT          GPIOB
#define KEY3_PIN           GPIO_PIN_2

/* 按键中断模式定义 */
typedef enum {
    KEY_MODE_RISING = 0,    /*!< 上升沿触发 */
    KEY_MODE_FALLING = 1,   /*!< 下降沿触发 */
    KEY_MODE_BOTH = 2       /*!< 双边沿触发 */
} key_mode_enum;

/* 按键初始化函数 - 初始化3个按键为外部中断模式
   \param[in] mode: 触发模式,上升沿/下降沿/双边沿
   \note 默认使用上拉输入,按键按下时产生下降沿 */
void key_config(key_mode_enum mode);

/* 按键状态读取函数 - 读取指定按键的当前电平状态
   \param[in] key: 按键号 (1-3)
   \retval    按键电平状态 (0=低电平, 1=高电平)
   \note     此函数为轮询方式读取,非中断方式 */
uint8_t key_state_get(uint8_t key);

/* 按键电平读取宏 - 读取指定按键的引脚状态
   \param[in] key_port: 按键端口 (GPIOB)
   \param[in] key_pin: 按键引脚 (GPIO_PIN_0/1/2)
   \retval    引脚电平状态 */
#define KEY_STATE(port, pin)    gpio_input_bit_get((port), (pin))

#endif /* KEY_H */
