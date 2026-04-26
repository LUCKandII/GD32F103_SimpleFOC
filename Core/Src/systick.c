/*!
    \file    systick.c
    \brief   systick定时器配置源文件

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

#include "gd32f10x.h"
#include "systick.h"

/* 延时计数变量 */
volatile uint32_t g_delayms = 0;

/*!
    \brief      配置systick定时器,配置为1ms中断一次
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void systick_config(void)
{
    /* 配置Systick为1ms中断一次
       SystemCoreClock是系统时钟频率(72MHz)
       除以1000得到1ms的计数值 */
    if (SysTick_Config(SystemCoreClock / 1000U)){
        /* 如果配置失败,进入无限循环 */
        while (1){
        }
    }

    /* 设置Systick中断优先级为最高(0x00) */
    NVIC_SetPriority(SysTick_IRQn, 0x00U);
}

/*!
    \brief      延时指定毫秒数
    \param[in]  count: 延时毫秒数
    \param[out] 无
    \retval     无
    \note       此函数会阻塞CPU,直到延时完成
*/
void delay_1ms(uint32_t count)
{
    g_delayms = count;

    /* 等待延时计数递减到0 */
    while(0U != g_delayms){
    }
}

/*!
    \brief      Systick中断中调用的递减函数
    \param[in]  无
    \param[out] 无
    \retval     无
    \note       此函数由SysTick_IRQHandler中断调用,每1ms调用一次
*/
void delay_decrement(void)
{
    if (0U != g_delayms){
        g_delayms--;
    }
}
