/**
 ****************************************************************************************************
 * @file        btim.h
 * @brief       Basic timer (TIM2) driver for STM32L432.
 ****************************************************************************************************
 */

#ifndef __BTIM_H
#define __BTIM_H

#include "./SYSTEM/sys/sys.h"


/* TIM2 definition (32-bit general-purpose timer on APB1) */
#define BTIM_TIMX                   TIM2
#define BTIM_TIMX_IRQn              TIM2_IRQn
#define BTIM_TIMX_IRQHandler        TIM2_IRQHandler
#define BTIM_TIMX_CLK_ENABLE()      do{ __HAL_RCC_TIM2_CLK_ENABLE(); }while(0)


extern TIM_HandleTypeDef g_tim2_handle;


/**
 * @brief  Initialize TIM2 in interrupt mode.
 * @param  arr  : auto-reload value (period - 1)
 * @param  psc  : prescaler (counter clock = TIMxCLK / (psc + 1))
 * @note   On default 80 MHz clock, TIM2 input clock = 80 MHz.
 *         Setting psc = 8000 - 1 and arr = 5000 - 1 gives a 500 ms period.
 */
void btim_tim2_int_init(uint32_t arr, uint16_t psc);


#endif
