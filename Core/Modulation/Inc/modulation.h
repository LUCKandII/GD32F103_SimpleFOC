/*!
    \file    modulation.h
    \brief   调制方式抽象层头文件 - 统一接口

    支持三种调制方式：
    - 六步换向（梯形波120°）
    - SPWM（正弦PWM调制）
    - SVPWM（空间矢量PWM调制）

    使用说明：
    1. 仅在本文件中修改 USE_MODULATION 宏选择调制方式
    2. main.c 无需修改，自动从本文件获取

    \code
    // 选择调制方式（仅修改此处）
    #define USE_MODULATION   MODULATION_TYPE_SIX_STEP  // 六步换向
    // #define USE_MODULATION   MODULATION_TYPE_SPWM    // SPWM
    // #define USE_MODULATION   MODULATION_TYPE_SVPWM   // SVPWM
    \endcode
*/

#ifndef MODULATION_H
#define MODULATION_H

#include <stdint.h>

/*============================================================================
 * 调制方式类型选择 - 修改此处的值切换调制方式
 *============================================================================*/
/*! 六步换向（梯形波120°）- 最简单的BLDC控制方式 */
#define MODULATION_TYPE_VAL_SIX_STEP     1
/*! SPWM（正弦PWM调制）- 平滑转矩，电压利用率~0.5 */
#define MODULATION_TYPE_VAL_SPWM         2
/*! SVPWM（空间矢量PWM调制）- 平滑转矩，电压利用率~0.577 */
#define MODULATION_TYPE_VAL_SVPWM        3

/*! 当前使用的调制方式 - 修改此行切换调制方式 */
#define USE_MODULATION   MODULATION_TYPE_VAL_SIX_STEP

/*============================================================================
 * 调制方式类型枚举
 *============================================================================*/
typedef enum {
    MODULATION_SIX_STEP = 0,    /*!< 六步换向（梯形波120°） */
    MODULATION_SPWM,            /*!< 正弦PWM调制 */
    MODULATION_SVPWM            /*!< 空间矢量PWM调制 */
} ModulationType;

/*============================================================================
 * 调制方式参数结构
 *============================================================================*/
typedef struct {
    ModulationType type;        /*!< 当前调制方式 */
    float voltage_limit;        /*!< 电压限制 (0.0-1.0) */
    float dc_bus_voltage;       /*!< 直流母线电压 */
} ModulationInterface;

/* 全局调制实例（由modulation.c根据USE_MODULATION宏定义） */
extern ModulationInterface g_modulation;

/*============================================================================
 * 统一接口函数
 *============================================================================*/
/*!
    \brief      初始化调制模块
*/
void modulation_init(void);

/*!
    \brief      设置三相PWM占空比
    \param[in]  phase: 相位 (0=A, 1=B, 2=C)
    \param[in]  duty: 占空比 (0.0-1.0)
*/
void modulation_set_pwm(uint8_t phase, float duty);

/*!
    \brief      设置换相步骤（六步换向用）
    \param[in]  step: 换相步骤 (0-5)
    \param[in]  voltage: 电压 (0.0-1.0)
*/
void modulation_set_step(uint8_t step, float voltage);

/*!
    \brief      设置FOC电压（SPWM/SVPWM用）
    \param[in]  Ualpha: Alpha轴电压
    \param[in]  Ubeta: Beta轴电压
    \param[in]  voltage_limit: 电压限制
*/
void modulation_foc_set(float Ualpha, float Ubeta, float voltage_limit);

#endif /* MODULATION_H */
