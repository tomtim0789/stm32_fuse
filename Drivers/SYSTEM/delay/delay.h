/**
 ****************************************************************************************************
 * @file        delay.h
 * @brief       SysTick-based delay (us / ms) for STM32L432
 ****************************************************************************************************
 */

#ifndef __DELAY_H
#define __DELAY_H

#include "./SYSTEM/sys/sys.h"


void delay_init(uint16_t sysclk);       /* init delay base, sysclk in MHz */
void delay_ms(uint16_t nms);            /* ms delay */
void delay_us(uint32_t nus);            /* us delay */

#if (!SYS_SUPPORT_OS)
    void HAL_Delay(uint32_t Delay);     /* override HAL_Delay so HAL uses our delay */
#endif

#endif
