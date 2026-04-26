/*!
    \file    startup_gd32f10x_gcc.s
    \brief   startup file for GNU GCC assembler
             GCC-compatible startup file for GD32F10x Medium Density devices
*/

.syntax unified
.cpu cortex-m3
.fpu softvfp
.thumb

/* Exported symbols */
.global Reset_Handler

/* Stack and Heap sizes */
Stack_Size = 0x400;
Heap_Size = 0x200;

.section .stack
.align 3
.equ Stack_Top, . + Stack_Size
.skip Stack_Size

/* Vector table =========================================================*/
.section .isr_vector
.align 2
.type g_pfnVectors, %object

g_pfnVectors:
    .word   Stack_Top              /* Top of Stack */
    .word   Reset_Handler          /* Reset Handler */
    .word   NMI_Handler            /* NMI Handler */
    .word   HardFault_Handler      /* Hard Fault Handler */
    .word   MemManage_Handler      /* MPU Fault Handler */
    .word   BusFault_Handler       /* Bus Fault Handler */
    .word   UsageFault_Handler     /* Usage Fault Handler */
    .word   0                      /* Reserved */
    .word   0                      /* Reserved */
    .word   0                      /* Reserved */
    .word   0                      /* Reserved */
    .word   SVC_Handler            /* SVCall Handler */
    .word   DebugMon_Handler       /* Debug Monitor Handler */
    .word   0                      /* Reserved */
    .word   PendSV_Handler         /* PendSV Handler */
    .word   SysTick_Handler        /* SysTick Handler */

    /* External Interrupts */
    .word   WWDGT_IRQHandler
    .word   LVD_IRQHandler
    .word   TAMPER_IRQHandler
    .word   RTC_IRQHandler
    .word   FMC_IRQHandler
    .word   RCU_IRQHandler
    .word   EXTI0_IRQHandler
    .word   EXTI1_IRQHandler
    .word   EXTI2_IRQHandler
    .word   EXTI3_IRQHandler
    .word   EXTI4_IRQHandler
    .word   DMA0_Channel0_IRQHandler
    .word   DMA0_Channel1_IRQHandler
    .word   DMA0_Channel2_IRQHandler
    .word   DMA0_Channel3_IRQHandler
    .word   DMA0_Channel4_IRQHandler
    .word   DMA0_Channel5_IRQHandler
    .word   DMA0_Channel6_IRQHandler
    .word   ADC0_1_IRQHandler
    .word   USBD_HP_CAN0_TX_IRQHandler
    .word   USBD_LP_CAN0_RX0_IRQHandler
    .word   CAN0_RX1_IRQHandler
    .word   CAN0_EWMC_IRQHandler
    .word   EXTI5_9_IRQHandler
    .word   TIMER0_BRK_IRQHandler
    .word   TIMER0_UP_IRQHandler
    .word   TIMER0_TRG_CMT_IRQHandler
    .word   TIMER0_Channel_IRQHandler
    .word   TIMER1_IRQHandler
    .word   TIMER2_IRQHandler
    .word   TIMER3_IRQHandler
    .word   I2C0_EV_IRQHandler
    .word   I2C0_ER_IRQHandler
    .word   I2C1_EV_IRQHandler
    .word   I2C1_ER_IRQHandler
    .word   SPI0_IRQHandler
    .word   SPI1_IRQHandler
    .word   USART0_IRQHandler
    .word   USART1_IRQHandler
    .word   USART2_IRQHandler
    .word   EXTI10_15_IRQHandler
    .word   RTC_Alarm_IRQHandler
    .word   USBD_WKUP_IRQHandler
    .word   0
    .word   0
    .word   0
    .word   0
    .word   0
    .word   EXMC_IRQHandler

.size g_pfnVectors, .-g_pfnVectors

/* Reset handler =========================================================*/
.section .text
.type Reset_Handler, %function
.align 2

Reset_Handler:
    .fnstart
    .cantunwind

/*  Copy the data section initializers from flash to SRAM */
    movs r1, #0
    b LoopCopyDataInit

CopyDataInit:
    ldr r3, =_sidata
    ldr r3, [r3, r1]
    str r3, [r0, r1]
    adds r1, r1, #4

LoopCopyDataInit:
    ldr r0, =_sdata
    ldr r3, =_edata
    adds r2, r0, r1
    cmp r2, r3
    bcc CopyDataInit
    ldr r2, =_sbss
    b LoopFillZerobss

FillZerobss:
    movs r3, #0
    str r3, [r2]
    adds r2, r2, #4

LoopFillZerobss:
    ldr r3, =_ebss
    cmp r2, r3
    bcc FillZerobss

    bl  SystemInit
    bl main

LoopForever:
    b LoopForever

    .fnend
.size Reset_Handler, .-Reset_Handler

/* Exception handlers =====================================================*/
.section .text.Default_Handler
.type Default_Handler, %function
.align 2

Default_Handler:
    .fnstart
    .cantunwind
LoopDefaultHandler:
    b LoopDefaultHandler
    .fnend
.size Default_Handler, .-Default_Handler

.macro WeakHandler name
.section .text.\name
.type \name, %function
.align 2
\name :
    .fnstart
    .cantunwind
    b Default_Handler
    .fnend
.size \name, .-\name
.endm

/* IRQ handlers */
WeakHandler NMI_Handler
WeakHandler HardFault_Handler
WeakHandler MemManage_Handler
WeakHandler BusFault_Handler
WeakHandler UsageFault_Handler
WeakHandler SVC_Handler
WeakHandler DebugMon_Handler
WeakHandler PendSV_Handler
WeakHandler SysTick_Handler
WeakHandler WWDGT_IRQHandler
WeakHandler LVD_IRQHandler
WeakHandler TAMPER_IRQHandler
WeakHandler RTC_IRQHandler
WeakHandler FMC_IRQHandler
WeakHandler RCU_IRQHandler
WeakHandler EXTI0_IRQHandler
WeakHandler EXTI1_IRQHandler
WeakHandler EXTI2_IRQHandler
WeakHandler EXTI3_IRQHandler
WeakHandler EXTI4_IRQHandler
WeakHandler DMA0_Channel0_IRQHandler
WeakHandler DMA0_Channel1_IRQHandler
WeakHandler DMA0_Channel2_IRQHandler
WeakHandler DMA0_Channel3_IRQHandler
WeakHandler DMA0_Channel4_IRQHandler
WeakHandler DMA0_Channel5_IRQHandler
WeakHandler DMA0_Channel6_IRQHandler
WeakHandler ADC0_1_IRQHandler
WeakHandler USBD_HP_CAN0_TX_IRQHandler
WeakHandler USBD_LP_CAN0_RX0_IRQHandler
WeakHandler CAN0_RX1_IRQHandler
WeakHandler CAN0_EWMC_IRQHandler
WeakHandler EXTI5_9_IRQHandler
WeakHandler TIMER0_BRK_IRQHandler
WeakHandler TIMER0_UP_IRQHandler
WeakHandler TIMER0_TRG_CMT_IRQHandler
WeakHandler TIMER0_Channel_IRQHandler
WeakHandler TIMER1_IRQHandler
WeakHandler TIMER2_IRQHandler
WeakHandler TIMER3_IRQHandler
WeakHandler I2C0_EV_IRQHandler
WeakHandler I2C0_ER_IRQHandler
WeakHandler I2C1_EV_IRQHandler
WeakHandler I2C1_ER_IRQHandler
WeakHandler SPI0_IRQHandler
WeakHandler SPI1_IRQHandler
WeakHandler USART0_IRQHandler
WeakHandler USART1_IRQHandler
WeakHandler USART2_IRQHandler
WeakHandler EXTI10_15_IRQHandler
WeakHandler RTC_Alarm_IRQHandler
WeakHandler USBD_WKUP_IRQHandler
WeakHandler EXMC_IRQHandler

.end
