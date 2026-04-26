/*!
    \file    encoder.c
    \brief   编码器抽象层实现

    根据USE_ENCODER宏选择编译对应的编码器驱动
*/

#include "encoder.h"

/* 根据USE_ENCODER宏选择编译对应驱动 */
#if USE_ENCODER == ENCODER_TYPE_VAL_TLE5012B

#include "tle5012b.h"

static uint32_t encoder_get_count(void) { return tle5012b_read_angle(); }
static float encoder_get_angle(void) { return tle5012b_get_angle_rad(); }
static int32_t encoder_get_vel(void) { return 0; }

EncoderInterface g_encoder = {
    .type = ENCODER_TYPE_TLE5012B,
    .counts_per_rev = 32768,
    .init = tle5012b_init,
    .get_count = encoder_get_count,
    .get_angle_rad = encoder_get_angle,
    .get_velocity = encoder_get_vel,
};

#elif USE_ENCODER == ENCODER_TYPE_VAL_INCREMENTAL

#include "incremental_encoder.h"

EncoderInterface g_encoder = {
    .type = ENCODER_TYPE_INCREMENTAL,
    .counts_per_rev = 0,  /* 由main.c中的COUNTS_PER_REV定义 */
    .init = incremental_encoder_init,
    .get_count = (uint32_t (*)(void))incremental_encoder_get_count,
    .get_angle_rad = (float (*)(void))incremental_encoder_get_angle_rad,
    .get_velocity = (int32_t (*)(void))incremental_encoder_get_velocity,
};

#else

EncoderInterface g_encoder = {
    .type = ENCODER_TYPE_NONE,
    .counts_per_rev = 0,
    .init = NULL,
    .get_count = NULL,
    .get_angle_rad = NULL,
    .get_velocity = NULL,
};

#endif
