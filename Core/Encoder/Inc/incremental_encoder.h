/*!
    \file    incremental_encoder.h
    \brief   增量式ABZ编码器驱动头文件

    使用TIM2编码器模式读取增量式编码器的AB相信号

    接线：
    - A相 → PA15 (TIM2_CH1_ETI)
    - B相 → PB3 (TIM2_CH2_ETI)
    - Z相 → PB4 (可选，索引信号)
    - 3.3V → 3.3V
    - GND  → GND
*/

#ifndef INCREMENTAL_ENCODER_H
#define INCREMENTAL_ENCODER_H

#include <stdint.h>

/*!
    \brief      初始化增量编码器
    \param[in]  无
    \retval     无
    \note       使用TIM2编码器模式，4倍频计数
*/
void incremental_encoder_init(void);

/*!
    \brief      获取当前计数
    \retval     计数器值 (0-65535，溢出后循环)
*/
uint32_t incremental_encoder_get_count(void);

/*!
    \brief      获取角度(弧度)
    \retval     角度值 (0-2π)
    \note       需要外部定义 COUNTS_PER_REV 宏
*/
float incremental_encoder_get_angle_rad(void);

/*!
    \brief      获取速度RPM
    \retval     速度值 (RPM)
*/
int16_t incremental_encoder_get_velocity(void);

#endif /* INCREMENTAL_ENCODER_H */
