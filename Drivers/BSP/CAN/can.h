/**
 ****************************************************************************************************
 * @file        can.h
 * @brief       CAN1 driver for STM32L432  (PA11 = CAN1_RX, PA12 = CAN1_TX, AF9)
 ****************************************************************************************************
 */

#ifndef __CAN_H
#define __CAN_H

#include "./SYSTEM/sys/sys.h"


/* CAN pin definition */
#define CAN_RX_GPIO_PORT            GPIOA
#define CAN_RX_GPIO_PIN             GPIO_PIN_11
#define CAN_RX_GPIO_AF              GPIO_AF9_CAN1
#define CAN_RX_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)

#define CAN_TX_GPIO_PORT            GPIOA
#define CAN_TX_GPIO_PIN             GPIO_PIN_12
#define CAN_TX_GPIO_AF              GPIO_AF9_CAN1
#define CAN_TX_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)

#define CAN_UX                      CAN1
#define CAN_UX_CLK_ENABLE()         do{ __HAL_RCC_CAN1_CLK_ENABLE(); }while(0)
#define CAN_UX_RX0_IRQn             CAN1_RX0_IRQn
#define CAN_UX_RX0_IRQHandler       CAN1_RX0_IRQHandler


/* CAN handle */
extern CAN_HandleTypeDef g_can_handle;


/**
 * @brief  Initialize CAN1.
 * @note   APB1 = 80 MHz on default clock. With Prescaler = 10, BS1 = 6, BS2 = 1,
 *         bit-rate = 80M / 10 / (1+6+1) = 1 Mbps.
 *         Mode example values:
 *           CAN_MODE_NORMAL          = bus mode
 *           CAN_MODE_LOOPBACK        = loopback (self-test)
 *           CAN_MODE_SILENT          = listen-only
 *           CAN_MODE_SILENT_LOOPBACK = silent loopback
 */
uint8_t can_init(uint32_t mode);

/**
 * @brief  Send a CAN message (extended ID, data frame).
 * @param  id   : 11-bit standard identifier
 * @param  msg  : data buffer
 * @param  len  : 0..8
 * @retval 0 = OK, 1 = error
 */
uint8_t can_send_msg(uint32_t id, uint8_t *msg, uint8_t len);

/**
 * @brief  Receive a CAN message (polling, FIFO0). Returns number of bytes received, 0 = none.
 */
uint8_t can_receive_msg(uint32_t *id, uint8_t *buf);


#endif
