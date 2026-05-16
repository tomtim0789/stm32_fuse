/**
 ****************************************************************************************************
 * @file        led.h
 * @brief       LED driver for STM32L432  (default LED on PA15)
 ****************************************************************************************************
 */

#ifndef __LED_H
#define __LED_H

#include "./SYSTEM/sys/sys.h"


/* LED pin definition */
#define LED0_GPIO_PORT              GPIOA
#define LED0_GPIO_PIN               GPIO_PIN_15
#define LED0_GPIO_CLK_ENABLE()      do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)

/* LED control macros */
#define LED0(x)     do{ x ?                                                                            \
                        HAL_GPIO_WritePin(LED0_GPIO_PORT, LED0_GPIO_PIN, GPIO_PIN_SET) :               \
                        HAL_GPIO_WritePin(LED0_GPIO_PORT, LED0_GPIO_PIN, GPIO_PIN_RESET);              \
                    }while(0)

#define LED0_TOGGLE()   do{ HAL_GPIO_TogglePin(LED0_GPIO_PORT, LED0_GPIO_PIN); }while(0)


void led_init(void);


#endif
