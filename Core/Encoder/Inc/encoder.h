/*!
    \file    encoder.h
    \brief   编码器抽象层头文件 - 统一接口

    提供统一的编码器接口，支持多种编码器类型：
    - TLE5012B SPI磁编（默认）
    - 增量式ABZ编码器（已禁用，因与TLE5012B SPI引脚冲突）

    使用说明：
    1. 仅在本文件中修改 USE_ENCODER 宏选择编码器类型
    2. main.c 无需定义 USE_ENCODER，自动从本文件获取

    \note 增量编码器已禁用：PA15/PB3被SPI0(TLE5012B)占用

    \code
    // 选择编码器类型（仅修改此处）
    #define USE_ENCODER  ENCODER_TYPE_TLE5012B     // TLE5012B SPI磁编
    // #define USE_ENCODER  ENCODER_TYPE_INCREMENTAL  // 增量式ABZ编码器（已禁用）
    \endcode
*/

#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>

/*============================================================================
 * 编码器类型选择 - 修改此处的值切换编码器
 *============================================================================*/
/*! TLE5012B SPI磁编 - 通过SPI读取绝对角度值，分辨率15bit (0-32767) */
#define ENCODER_TYPE_VAL_TLE5012B     1
/*! 增量式ABZ编码器 - 已禁用（PA15/PB3与SPI0冲突） */
#define ENCODER_TYPE_VAL_INCREMENTAL  2

/*! 当前使用的编码器类型 - 修改此行切换编码器 */
#define USE_ENCODER  ENCODER_TYPE_VAL_TLE5012B

/*============================================================================
 * 编码器类型枚举
 *============================================================================*/
typedef enum {
    ENCODER_TYPE_NONE = 0,              /*!< 无编码器 */
    ENCODER_TYPE_TLE5012B,             /*!< TLE5012B SPI磁编 */
    ENCODER_TYPE_INCREMENTAL           /*!< 增量式ABZ编码器 */
} EncoderType;

/*============================================================================
 * 编码器统一接口
 *============================================================================*/
typedef struct {
    EncoderType type;             /*!< 编码器类型 */
    uint32_t counts_per_rev;     /*!< 每转计数 */
    void (*init)(void);          /*!< 初始化函数 */
    uint32_t (*get_count)(void); /*!< 获取计数 */
    float (*get_angle_rad)(void);/*!< 获取角度(弧度) */
    int32_t (*get_velocity)(void);/*!< 获取速度RPM */
} EncoderInterface;

/* 全局编码器实例（由encoder.c根据USE_ENCODER宏定义） */
extern EncoderInterface g_encoder;

/*============================================================================
 * 编码器参数（与main.c共享）
 *============================================================================*/
/*! 电机极对数（由main.c定义） */
extern uint32_t MOTOR_POLE_PAIRS;

/*! 编码器每转计数（由main.c定义）
    - TLE5012B: 32768 (15bit)
    - 增量编码器: ENCODER_PULSES * 4 (4倍频)
*/
extern uint32_t COUNTS_PER_REV;

#endif /* ENCODER_H */
