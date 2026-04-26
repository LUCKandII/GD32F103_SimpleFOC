/*!
    \file    key.c
    \brief   按键外部中断配置源文件 - 3个按键中断输入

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

#include "key.h"

/*!
    \brief      配置3个按键为外部中断模式
    \param[in]  mode: 触发模式
                   KEY_MODE_RISING  = 上升沿触发
                   KEY_MODE_FALLING = 下降沿触发 (常用,按键按下时触发)
                   KEY_MODE_BOTH    = 双边沿触发
    \param[out] 无
    \retval     无
    \note       按键电路通常为: GPIO --- [按键] --- GND
                按键未按下时,GPIO通过上拉电阻保持高电平
                按键按下时,GPIO被接地变为低电平,产生下降沿

                本函数配置:
                - GPIO模式: 浮空输入带弱上拉
                - 实际使用时建议外部电路加去抖电容
                - 中断服务程序在gd32f10x_it.c中实现
*/
void key_config(key_mode_enum mode)
{
    /* 定义EXTI触发模式变量 */
    exti_trig_type_enum exti_trig;

    /* 使能GPIOB时钟 - 按键使用GPIOB引脚 */
    rcu_periph_clock_enable(RCU_GPIOB);

    /* 使能AFIO时钟 - 用于配置EXTI外部中断 */
    rcu_periph_clock_enable(RCU_AF);

    /* 配置KEY1/KEY2/KEY3 (PB0/PB1/PB2)为上拉输入模式
       由于按键另一端接地,按下时为低电平 */
    gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, KEY1_PIN | KEY2_PIN | KEY3_PIN);

    /* 将GPIO引脚连接到EXTI外部中断线 */
    /* GPIO_EXTI_SOURCE_GPIOx 和 GPIO_EXTI_SOURCE_PINx 宏定义在头文件中 */
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOB, GPIO_PIN_SOURCE_0);  /* KEY1 (PB0) -> EXTI0 */
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOB, GPIO_PIN_SOURCE_1);  /* KEY2 (PB1) -> EXTI1 */
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOB, GPIO_PIN_SOURCE_2);  /* KEY3 (PB2) -> EXTI2 */

    /* 配置触发模式 */
    switch(mode){
        case KEY_MODE_RISING:
            exti_trig = EXTI_TRIG_RISING;
            break;
        case KEY_MODE_FALLING:
            exti_trig = EXTI_TRIG_FALLING;
            break;
        case KEY_MODE_BOTH:
            exti_trig = EXTI_TRIG_BOTH;
            break;
        default:
            exti_trig = EXTI_TRIG_FALLING;
            break;
    }

    /* 配置EXTI0/EXTI1/EXTI2为中断模式,指定触发方式 */
    exti_init(EXTI_0, EXTI_INTERRUPT, exti_trig);
    exti_init(EXTI_1, EXTI_INTERRUPT, exti_trig);
    exti_init(EXTI_2, EXTI_INTERRUPT, exti_trig);

    /* 使能EXTI中断 */
    exti_interrupt_enable(EXTI_0);
    exti_interrupt_enable(EXTI_1);
    exti_interrupt_enable(EXTI_2);

    /* 配置EXTI中断优先级并使能
       EXTI0中断配置 */
    nvic_irq_enable(EXTI0_IRQn, 0, 0);
    /* EXTI1中断配置 */
    nvic_irq_enable(EXTI1_IRQn, 0, 0);
    /* EXTI2中断配置 */
    nvic_irq_enable(EXTI2_IRQn, 0, 0);
}

/*!
    \brief      读取指定按键的当前电平状态(轮询方式)
    \param[in]  key: 按键号 (1-3)
                   1: KEY1 (PB0)
                   2: KEY2 (PB1)
                   3: KEY3 (PB2)
    \retval     按键电平 (0=低电平, 1=高电平)
    \note       此函数为轮询方式,需要在主循环中调用
                按键未按下时返回1,按下时返回0
*/
uint8_t key_state_get(uint8_t key)
{
    switch(key){
        case 1:
            return (uint8_t)gpio_input_bit_get(KEY1_PORT, KEY1_PIN);
        case 2:
            return (uint8_t)gpio_input_bit_get(KEY2_PORT, KEY2_PIN);
        case 3:
            return (uint8_t)gpio_input_bit_get(KEY3_PORT, KEY3_PIN);
        default:
            return 0;
    }
}
