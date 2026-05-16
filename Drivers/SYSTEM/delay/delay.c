/**
 ****************************************************************************************************
 * @file        delay.c
 * @brief       SysTick-based delay implementation for STM32L432
 ****************************************************************************************************
 */

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"


static uint32_t g_fac_us = 0;       /* us tick factor (sysclk in MHz) */

/**
 * @brief   Initialize delay
 * @param   sysclk : system clock in MHz (80 for STM32L432 default)
 */
void delay_init(uint16_t sysclk)
{
    /* HAL_Init has already configured SysTick to AHB/HCLK = sysclk MHz, 1ms reload.
     * We just record the per-us tick factor.
     */
    g_fac_us = sysclk;
}

/**
 * @brief   Microsecond delay using SysTick free-running counter
 */
void delay_us(uint32_t nus)
{
    uint32_t ticks;
    uint32_t told, tnow, tcnt = 0;
    uint32_t reload = SysTick->LOAD;

    ticks = nus * g_fac_us;
    told  = SysTick->VAL;
    while (1)
    {
        tnow = SysTick->VAL;
        if (tnow != told)
        {
            if (tnow < told)
            {
                tcnt += told - tnow;
            }
            else
            {
                tcnt += reload - tnow + told;
            }
            told = tnow;
            if (tcnt >= ticks)
            {
                break;
            }
        }
    }
}

/**
 * @brief   Millisecond delay (built on us delay)
 */
void delay_ms(uint16_t nms)
{
    uint16_t i;
    for (i = 0; i < nms; i++)
    {
        delay_us(1000);
    }
}

/**
 * @brief   Override HAL_Delay so HAL drivers use our blocking delay
 */
void HAL_Delay(uint32_t Delay)
{
    delay_ms((uint16_t)Delay);
}
