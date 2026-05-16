/**
  ******************************************************************************
  * @file    stm32l4xx_it.c
  * @brief   Cortex-M4 exception handlers for STM32L432.
  *          Peripheral ISRs (USART2, CAN1_RX0, TIM2) are placed in their own
  *          BSP/SYSTEM driver files.
  ******************************************************************************
  */

#include "stm32l4xx_it.h"
#include "./SYSTEM/sys/sys.h"

extern CAN_HandleTypeDef  hcan1;
extern TIM_HandleTypeDef  htim2;
extern UART_HandleTypeDef huart1;

/******************************************************************************/
/*           Cortex-M4 Processor Exceptions Handlers                          */
/******************************************************************************/

void NMI_Handler(void)
{
}

void HardFault_Handler(void)
{
    while (1)
    {
    }
}

void MemManage_Handler(void)
{
    while (1)
    {
    }
}

void BusFault_Handler(void)
{
    while (1)
    {
    }
}

void UsageFault_Handler(void)
{
    while (1)
    {
    }
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
    HAL_IncTick();
}

/* --- 外设中断 --- */
void CAN1_RX0_IRQHandler(void)  { HAL_CAN_IRQHandler(&hcan1); }
void TIM2_IRQHandler(void)      { HAL_TIM_IRQHandler(&htim2); }
void USART1_IRQHandler(void)    { HAL_UART_IRQHandler(&huart1); }
void EXTI0_IRQHandler(void)     { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0); }
