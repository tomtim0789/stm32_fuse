/**
 ****************************************************************************************************
 * @file        sys.c
 * @brief       System initialization (clock / interrupt / GPIO) for STM32L432
 ****************************************************************************************************
 */

#include "./SYSTEM/sys/sys.h"


/**
 * @brief  Set NVIC vector table offset
 */
void sys_nvic_set_vector_table(uint32_t baseaddr, uint32_t offset)
{
    SCB->VTOR = baseaddr | (offset & (uint32_t)0xFFFFFE00);
}

/**
 * @brief  Execute WFI (wait for interrupt) -> low-power state
 */
void sys_wfi_set(void)
{
    __ASM volatile("wfi");
}

/**
 * @brief  Disable all interrupts (except NMI / fault)
 */
void sys_intx_disable(void)
{
    __ASM volatile("cpsid i");
}

/**
 * @brief  Enable all interrupts
 */
void sys_intx_enable(void)
{
    __ASM volatile("cpsie i");
}

/**
 * @brief  Set main stack pointer
 */
void sys_msr_msp(uint32_t addr)
{
    __set_MSP(addr);
}

/**
 * @brief  Enter standby low-power mode
 */
void sys_standby(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWR_EnterSTANDBYMode();
}

/**
 * @brief  Software reset
 */
void sys_soft_reset(void)
{
    NVIC_SystemReset();
}

/**
 * @brief       Configure system clock for STM32L432
 * @note        Default: MSI 4 MHz -> PLL -> SYSCLK 80 MHz
 *              SYSCLK = ((MSI / pllm) * plln) / pllr
 *              Example for 80 MHz: pllm=1, plln=40, pllr=2 with MSI=4MHz
 * @param       plln : PLL multiplier (8 ~ 86)
 * @param       pllm : PLL input divider (1 ~ 8)
 * @param       pllr : PLL R divider (2, 4, 6, 8)
 * @retval      0 = OK, 1 = error
 */
uint8_t sys_stm32_clock_init(uint32_t plln, uint32_t pllm, uint32_t pllr)
{
    HAL_StatusTypeDef ret = HAL_OK;
    RCC_OscInitTypeDef rcc_osc_init = {0};
    RCC_ClkInitTypeDef rcc_clk_init = {0};

    /* Configure regulator output for high-frequency operation */
    HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

    /* MSI is the source of the PLL */
    rcc_osc_init.OscillatorType = RCC_OSCILLATORTYPE_MSI;
    rcc_osc_init.MSIState = RCC_MSI_ON;
    rcc_osc_init.MSICalibrationValue = 0;
    rcc_osc_init.MSIClockRange = RCC_MSIRANGE_6;            /* 4 MHz */
    rcc_osc_init.PLL.PLLState = RCC_PLL_ON;
    rcc_osc_init.PLL.PLLSource = RCC_PLLSOURCE_MSI;
    rcc_osc_init.PLL.PLLM = pllm;
    rcc_osc_init.PLL.PLLN = plln;
    rcc_osc_init.PLL.PLLR = pllr;
    rcc_osc_init.PLL.PLLP = RCC_PLLP_DIV7;
    rcc_osc_init.PLL.PLLQ = RCC_PLLQ_DIV2;
    ret = HAL_RCC_OscConfig(&rcc_osc_init);
    if (ret != HAL_OK) return 1;

    /* Use PLL as SYSCLK source, AHB/APB1/APB2 not divided -> 80 MHz */
    rcc_clk_init.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                              RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);
    rcc_clk_init.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    rcc_clk_init.AHBCLKDivider = RCC_SYSCLK_DIV1;
    rcc_clk_init.APB1CLKDivider = RCC_HCLK_DIV1;
    rcc_clk_init.APB2CLKDivider = RCC_HCLK_DIV1;
    ret = HAL_RCC_ClockConfig(&rcc_clk_init, FLASH_LATENCY_4); /* 80 MHz needs 4 WS */
    if (ret != HAL_OK) return 1;

    return 0;
}
