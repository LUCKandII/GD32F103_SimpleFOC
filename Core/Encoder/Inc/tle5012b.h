/*!
    \file    tle5012b.h
    \brief   TLE5012B磁编传感器驱动头文件

    TLE5012B是一款15位磁阻式角度传感器，通过SPI接口输出绝对角度值

    接线：
    - SCK  → PA5 (SPI0_SCK)
    - DATA → PA6 (SPI0_MISO)
    - nCS  → PA4 (软件控制)
    - 3.3V → 3.3V
    - GND  → GND
*/

#ifndef TLE5012B_H
#define TLE5012B_H

#include <stdint.h>

/* TLE5012B 寄存器地址 */
#define TLE5012B_ANGLE_REG   0x0020  /* 角度寄存器 */
#define TLE5012B_SPEED_REG   0x0030  /* 速度寄存器 */
#define TLE5012B_READ_CMD    0x8000  /* 读命令前缀 */

/* TLE5012B 分辨率 */
#define TLE5012B_RESOLUTION  32768  /* 15位 = 0-32767 */

/*!
    \brief      初始化TLE5012B
    \param[in]  无
    \retval     无
*/
void tle5012b_init(void);

/*!
    \brief      读取原始角度值
    \retval     角度值 (0-32767)
*/
uint16_t tle5012b_read_angle(void);

/*!
    \brief      获取角度(弧度)
    \retval     角度值 (0-2π)
*/
float tle5012b_get_angle_rad(void);

#endif /* TLE5012B_H */
