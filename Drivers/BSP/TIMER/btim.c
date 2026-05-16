/**
 ****************************************************************************************************
 * @file        btim.c
 * @brief       TIM2 driver implementation for STM32L432.
 ****************************************************************************************************
 */

#include "./BSP/TIMER/btim.h"
#include "./BSP/LED/led.h"


TIM_HandleTypeDef g_tim2_handle;


/**
 * @brief  Init TIM2 with periodic interrupt
 */
void btim_tim2_int_init(uint32_t arr, uint16_t psc)
{
    g_tim2_handle.Instance               = BTIM_TIMX;
    g_tim2_handle.Init.Prescaler         = psc;
    g_tim2_handle.Init.CounterMode       = TIM_COUNTERMODE_UP;
    g_tim2_handle.Init.Period            = arr;
    g_tim2_handle.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    g_tim2_handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    HAL_TIM_Base_Init(&g_tim2_handle);
    HAL_TIM_Base_Start_IT(&g_tim2_handle);
}

/**
 * @brief  Timer base low-level init (called by HAL_TIM_Base_Init)
 */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == BTIM_TIMX)
    {
        BTIM_TIMX_CLK_ENABLE();
        HAL_NVIC_SetPriority(BTIM_TIMX_IRQn, 1, 3);
        HAL_NVIC_EnableIRQ(BTIM_TIMX_IRQn);
    }
}

/**
 * @brief  Period elapsed callback. Toggles LED every period as a demo.
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == BTIM_TIMX)
    {
        LED0_TOGGLE();
    }
}

/**
 * @brief  TIM2 ISR
 */
void BTIM_TIMX_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&g_tim2_handle);
}
