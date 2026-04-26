/*!
    \file    time_utils.h
    \brief   SimpleFOC time utilities - standalone version for GD32
*/

#ifndef TIME_UTILS_H
#define TIME_UTILS_H

#include <stdint.h>

/**
 * Function implementing delay() function in milliseconds
 * - blocking function
 * - hardware specific

 * @param ms number of milliseconds to wait
 */
void _delay(unsigned long ms);

/**
 * Function implementing timestamp getting function in microseconds
 * hardware specific
 */
unsigned long _micros();

#endif
