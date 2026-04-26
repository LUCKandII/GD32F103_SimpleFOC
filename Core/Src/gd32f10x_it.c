/*!
    \file    gd32f10x_it.c
    \brief   GD32F10x 中断服务程序文件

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

#include "gd32f10x_it.h"
#include "systick.h"

/*!
    \brief      NMI异常处理函数
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void NMI_Handler(void)
{
    /* 如果发生NMI异常,进入无限循环 */
    while(1){
    }
}

/*!
    \brief      HardFault异常处理函数
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void HardFault_Handler(void)
{
    /* 如果发生Hard Fault异常,进入无限循环 */
    while(1) {
    }
}

/*!
    \brief      MemManage异常处理函数
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void MemManage_Handler(void)
{
    /* 如果发生Memory Manage异常,进入无限循环 */
    while(1) {
    }
}

/*!
    \brief      BusFault异常处理函数
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void BusFault_Handler(void)
{
    /* 如果发生Bus Fault异常,进入无限循环 */
    while(1) {
    }
}

/*!
    \brief      UsageFault异常处理函数
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void UsageFault_Handler(void)
{
    /* 如果发生Usage Fault异常,进入无限循环 */
    while(1) {
    }
}

/*!
    \brief      SVC异常处理函数
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void SVC_Handler(void)
{
    /* 如果发生SVC异常,进入无限循环 */
    while(1){
    }
}

/*!
    \brief      DebugMon异常处理函数
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void DebugMon_Handler(void)
{
    /* 如果发生DebugMon异常,进入无限循环 */
    while(1){
    }
}

/*!
    \brief      PendSV异常处理函数
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void PendSV_Handler(void)
{
    /* 如果发生PendSV异常,进入无限循环 */
    while(1){
    }
}

/*!
    \brief      Systick中断处理函数
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void SysTick_Handler(void)
{
    /* 调用systick递减函数实现延时 */
    delay_decrement();
}

/*!
    \brief      EXTI Line0 中断处理函数 (按键1)
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void EXTI0_IRQHandler(void)
{
    /* 检查EXTI0中断标志 */
    if(RESET != exti_interrupt_flag_get(EXTI_0)){
        /* 用户可以在此添加按键1按下时的处理代码 */
        /* 例如: 切换LED状态、启动/停止PWM等 */

        /* 清除EXTI0中断标志 */
        exti_interrupt_flag_clear(EXTI_0);
    }
}

/*!
    \brief      EXTI Line1 中断处理函数 (按键2)
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void EXTI1_IRQHandler(void)
{
    /* 检查EXTI1中断标志 */
    if(RESET != exti_interrupt_flag_get(EXTI_1)){
        /* 用户可以在此添加按键2按下时的处理代码 */

        /* 清除EXTI1中断标志 */
        exti_interrupt_flag_clear(EXTI_1);
    }
}

/*!
    \brief      EXTI Line2 中断处理函数 (按键3)
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void EXTI2_IRQHandler(void)
{
    /* 检查EXTI2中断标志 */
    if(RESET != exti_interrupt_flag_get(EXTI_2)){
        /* 用户可以在此添加按键3按下时的处理代码 */

        /* 清除EXTI2中断标志 */
        exti_interrupt_flag_clear(EXTI_2);
    }
}
