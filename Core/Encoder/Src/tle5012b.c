/*!
    \file    tle5012b.c
    \brief   TLE5012B磁编传感器驱动实现

    通过SPI接口读取TLE5012B的角度数据
*/

#include "tle5012b.h"
#include "gd32f10x.h"

/* SPI片选GPIO定义 */
#define TLE5012B_CS_PORT  GPIOA
#define TLE5012B_CS_PIN   GPIO_PIN_4

/*!
    \brief      初始化SPI0
*/
static void spi0_init(void)
{
    /* 使能GPIOA和SPI0时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_SPI0);
    rcu_periph_clock_enable(RCU_AF);

    /* 配置PA4=CS(推挽输出), PA5=SCK, PA6=MISO */
    gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, TLE5012B_CS_PIN);
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_5 | GPIO_PIN_6);

    /* 配置SPI0: Mode 3, 8-bit, 半双工 */
    spi_parameter_struct spi_initpara;
    spi_struct_para_init(&spi_initpara);
    spi_initpara.trans_mode = SPI_TRANSMODE_BDTRANSMIT;
    spi_initpara.device_mode = SPI_MASTER;
    spi_initpara.frame_size = SPI_FRAMESIZE_8BIT;
    spi_initpara.nss = SPI_NSS_SOFT;
    spi_initpara.endian = SPI_ENDIAN_MSB;
    spi_initpara.clock_polarity_phase = SPI_CK_PL_HIGH_PH_2EDGE;  /* Mode 3 */
    spi_initpara.prescale = SPI_PSC_8;  /* 72MHz/8 = 9MHz */
    spi_init(SPI0, &spi_initpara);
    spi_enable(SPI0);

    /* CS默认高 */
    gpio_bit_set(TLE5012B_CS_PORT, TLE5012B_CS_PIN);
}

/*!
    \brief      读取TLE5012B寄存器
    \param[in]  reg: 寄存器地址
    \retval     寄存器值
*/
static uint16_t read_register(uint16_t reg)
{
    uint8_t rx_buf[4] = {0};

    /* CS低 */
    gpio_bit_reset(TLE5012B_CS_PORT, TLE5012B_CS_PIN);

    /* 发送2字节地址 */
    uint16_t cmd = TLE5012B_READ_CMD | reg;
    spi_i2s_data_transmit(SPI0, (uint8_t)(cmd >> 8));
    while (spi_i2s_flag_get(SPI0, SPI_FLAG_TBE) == RESET);
    while (spi_i2s_flag_get(SPI0, SPI_FLAG_RBNE) == RESET);
    (void)spi_i2s_data_receive(SPI0);

    spi_i2s_data_transmit(SPI0, (uint8_t)(cmd & 0xFF));
    while (spi_i2s_flag_get(SPI0, SPI_FLAG_TBE) == RESET);
    while (spi_i2s_flag_get(SPI0, SPI_FLAG_RBNE) == RESET);
    (void)spi_i2s_data_receive(SPI0);

    /* 接收4字节(2状态+2数据) */
    for (int i = 0; i < 4; i++) {
        spi_i2s_data_transmit(SPI0, 0x00);
        while (spi_i2s_flag_get(SPI0, SPI_FLAG_TBE) == RESET);
        while (spi_i2s_flag_get(SPI0, SPI_FLAG_RBNE) == RESET);
        rx_buf[i] = (uint8_t)spi_i2s_data_receive(SPI0);
    }

    /* CS高 */
    gpio_bit_set(TLE5012B_CS_PORT, TLE5012B_CS_PIN);

    return ((uint16_t)rx_buf[2] << 8) | rx_buf[3];
}

/*!
    \brief      初始化TLE5012B
*/
void tle5012b_init(void)
{
    spi0_init();

    /* 等待传感器稳定 */
    for(volatile int i = 0; i < 10000; i++);
}

/*!
    \brief      读取原始角度值
*/
uint16_t tle5012b_read_angle(void)
{
    return read_register(TLE5012B_ANGLE_REG) & 0x7FFF;  /* 15位有效 */
}

/*!
    \brief      获取角度(弧度)
*/
float tle5012b_get_angle_rad(void)
{
    return ((float)tle5012b_read_angle() / (float)TLE5012B_RESOLUTION) * 2.0f * 3.1415926f;
}
