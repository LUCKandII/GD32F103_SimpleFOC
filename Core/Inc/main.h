/*!
    \file    main.h
    \brief   主程序头文件 - GD32F103TBU6 模板工程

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

#ifndef MAIN_H
#define MAIN_H

#include "gd32f10x.h"
#include "key.h"

/* 系统时钟频率声明 - 在system_gd32f10x.c中定义 */
extern uint32_t SystemCoreClock;

/* 外设配置函数声明 */
extern void systick_config(void);
extern void gpio_config(void);
extern void adc_config(void);
extern void pwm_config(void);
extern void key_config(key_mode_enum mode);

/* 延时函数声明 */
extern void delay_1ms(uint32_t count);

/* LED指示灯控制宏定义 - 用于状态显示 */
#define LED_RUN()         gpio_toggle_level(0)   /* PB9闪烁,表示系统运行 */

/* 控制模式枚举定义 */
typedef enum {
    CONTROL_MODE_TORQUE_CURRENT = 0,  /*!< 三闭环：位置-速度-电流(ADC采样) */
    CONTROL_MODE_VELOCITY = 1         /*!< 双闭环：位置-速度(UART发送VBUS) */
} ControlMode_TypeDef;

/* 控制模式相关函数声明 */
extern ControlMode_TypeDef get_control_mode(void);
extern void set_control_mode(ControlMode_TypeDef mode);

/* UART VBUS发送函数声明 */
extern void gd32_uart_vbus_send(float vbus_voltage);
extern float gd32_adc_read_vbus(void);

/* 主函数声明 */
int main(void);

#endif /* MAIN_H */
