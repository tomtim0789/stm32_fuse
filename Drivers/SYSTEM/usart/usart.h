/**
 ****************************************************************************************************
 * @file        usart.h
 * @brief       Serial port (USART2 on STM32L432, PA2/PA3) with printf support
 ****************************************************************************************************
 */

#ifndef __USART_H
#define __USART_H

#include "stdio.h"
#include "./SYSTEM/sys/sys.h"


/******************************************************************************************/
/* USART pin definition.
 * Default: USART2_TX = PA2 (AF7), USART2_RX = PA3 (AF7)
 */
#define USART_TX_GPIO_PORT                  GPIOA
#define USART_TX_GPIO_PIN                   GPIO_PIN_2
#define USART_TX_GPIO_AF                    GPIO_AF7_USART2
#define USART_TX_GPIO_CLK_ENABLE()          do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)

#define USART_RX_GPIO_PORT                  GPIOA
#define USART_RX_GPIO_PIN                   GPIO_PIN_3
#define USART_RX_GPIO_AF                    GPIO_AF7_USART2
#define USART_RX_GPIO_CLK_ENABLE()          do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)

#define USART_UX                            USART2
#define USART_UX_IRQn                       USART2_IRQn
#define USART_UX_IRQHandler                 USART2_IRQHandler
#define USART_UX_CLK_ENABLE()               do{ __HAL_RCC_USART2_CLK_ENABLE(); }while(0)
/******************************************************************************************/

#define USART_REC_LEN               200         /* max receive buffer (bytes) */
#define USART_EN_RX                 1           /* 1 = enable RX */
#define RXBUFFERSIZE                1           /* HAL receive chunk size */

extern UART_HandleTypeDef g_uart_handle;        /* HAL UART handle */

extern uint8_t  g_usart_rx_buf[USART_REC_LEN];  /* receive line buffer */
extern uint16_t g_usart_rx_sta;                 /* receive status:
                                                 *   bit15      : line completed
                                                 *   bit14      : got 0x0d
                                                 *   bit[13:0]  : current count
                                                 */
extern uint8_t  g_rx_buffer[RXBUFFERSIZE];      /* HAL temporary RX byte */

void usart_init(uint32_t baudrate);

#endif
