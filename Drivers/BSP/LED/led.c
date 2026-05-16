/**
 ****************************************************************************************************
 * @file        led.c
 * @brief       LED driver for STM32L432 (PA15)
 ****************************************************************************************************
 */

#include "./BSP/LED/led.h"


/**
 * @brief   Initialize LED GPIO
 */
void led_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;

    LED0_GPIO_CLK_ENABLE();

    gpio_init_struct.Pin   = LED0_GPIO_PIN;
    gpio_init_struct.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio_init_struct.Pull  = GPIO_NOPULL;
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED0_GPIO_PORT, &gpio_init_struct);

    LED0(1);   /* default: off (active-low assumption -> set high) */
}
