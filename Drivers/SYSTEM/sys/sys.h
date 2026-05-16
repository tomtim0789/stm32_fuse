/**
 ****************************************************************************************************
 * @file        sys.h
 * @brief       System initialization (clock / interrupt / GPIO) for STM32L432
 ****************************************************************************************************
 */

#ifndef __SYS_H
#define __SYS_H

#include "stm32l4xx.h"


/**
 * SYS_SUPPORT_OS:  0 = no OS, 1 = OS (UCOS)
 */
#define SYS_SUPPORT_OS          0


/* ---------------- Function prototypes ---------------- */

void sys_nvic_set_vector_table(uint32_t baseaddr, uint32_t offset);    /* set vector table offset */
void sys_standby(void);                                                /* enter standby mode */
void sys_soft_reset(void);                                             /* software reset */
uint8_t sys_stm32_clock_init(uint32_t plln, uint32_t pllm, uint32_t pllr);  /* configure system clock */

/* assembly-related helpers */
void sys_wfi_set(void);                                                /* execute WFI */
void sys_intx_disable(void);                                           /* disable all interrupts */
void sys_intx_enable(void);                                            /* enable all interrupts */
void sys_msr_msp(uint32_t addr);                                       /* set main stack pointer */

#endif
