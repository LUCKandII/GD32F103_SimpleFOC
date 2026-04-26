/*!
    \file    incremental_encoder.c
    \brief   增量式ABZ编码器驱动实现

    使用TIM2编码器模式读取增量式编码器的AB相信号
*/

#include "incremental_encoder.h"
#include "gd32f10x.h"

/* 外部变量（main.c中定义） */
extern volatile int32_t g_encoder_count;

static volatile int16_t g_velocity = 0;

/*!
    \brief      初始化增量编码器
*/
void incremental_encoder_init(void)
{
    /* 使能GPIOA/GPIOB和TIM2时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_TIMER2);

    /* 配置PA15=TIM2_CH1_ETI (A相), PB3=TIM2_CH2_ETI (B相) */
    gpio_init(GPIOA, GPIO_MODE_IPD, GPIO_OSPEED_50MHZ, GPIO_PIN_15);
    gpio_init(GPIOB, GPIO_MODE_IPD, GPIO_OSPEED_50MHZ, GPIO_PIN_3);

    /* 配置TIM2为编码器模式 */
    timer_parameter_struct timer_initpara;
    timer_deinit(TIMER2);
    timer_initpara.prescaler = 0;
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection = TIMER_COUNTER_UP;
    timer_initpara.period = 0xFFFF;
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
    timer_init(TIMER2, &timer_initpara);

    /* 使能TIM2编码器模式（TI1和TI2双沿计数 = 4倍频） */
    timer_quadrature_decoder_mode_config(TIMER2, TIMER_QUAD_DECODER_MODE2,
                                          TIMER_IC_POLARITY_RISING, TIMER_IC_POLARITY_RISING);

    /* 使能TIM2 */
    timer_enable(TIMER2);
}

/*!
    \brief      获取当前计数
*/
uint32_t incremental_encoder_get_count(void)
{
    return timer_counter_read(TIMER2);
}

/*!
    \brief      获取角度(弧度)
*/
float incremental_encoder_get_angle_rad(void)
{
    /* 返回机械角度(弧度)， pole pair乘法由调用者(main.c)处理 */
    uint32_t count = incremental_encoder_get_count();
    /* 使用固定值16384 (4*4096) 作为每转计数，这个值需要与main.c中的COUNTS_PER_REV匹配 */
    return ((float)count / 16384.0f) * 2.0f * 3.1415926f;
}

/*!
    \brief      获取速度RPM
*/
int16_t incremental_encoder_get_velocity(void)
{
    return g_velocity;
}
