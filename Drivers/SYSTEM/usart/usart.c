/**
 ****************************************************************************************************
 * @file        usart.c
 * @brief       Serial port (USART2) implementation for STM32L432 with printf support.
 ****************************************************************************************************
 */

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"


#if SYS_SUPPORT_OS
#include "os.h"
#endif

/******************************************************************************************/
/* printf retarget. STM32L4 USART data register is TDR/RDR (NOT DR), and TXE flag is in ISR */

#if 1

#if (__ARMCC_VERSION >= 6010050)            /* AC6 compiler */
__asm(".global __use_no_semihosting\n\t");
__asm(".global __ARM_use_no_argv \n\t");
#else
#pragma import(__use_no_semihosting)

struct __FILE
{
    int handle;
};
#endif

int _ttywrch(int ch)
{
    ch = ch;
    return ch;
}

void _sys_exit(int x)
{
    x = x;
}

char *_sys_command_string(char *cmd, int len)
{
    return NULL;
}

FILE __stdout;

/* fputc retarget for printf -> USART */
int fputc(int ch, FILE *f)
{
    while ((USART_UX->ISR & UART_FLAG_TXE) == 0);  /* wait until TX register empty */
    USART_UX->TDR = (uint8_t)ch;
    return ch;
}
#endif
/******************************************************************************************/

#if USART_EN_RX

uint8_t  g_usart_rx_buf[USART_REC_LEN];
uint16_t g_usart_rx_sta = 0;
uint8_t  g_rx_buffer[RXBUFFERSIZE];

UART_HandleTypeDef g_uart_handle;

/**
 * @brief   Init USART2 at the given baud rate
 */
void usart_init(uint32_t baudrate)
{
    g_uart_handle.Instance          = USART_UX;
    g_uart_handle.Init.BaudRate     = baudrate;
    g_uart_handle.Init.WordLength   = UART_WORDLENGTH_8B;
    g_uart_handle.Init.StopBits     = UART_STOPBITS_1;
    g_uart_handle.Init.Parity       = UART_PARITY_NONE;
    g_uart_handle.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    g_uart_handle.Init.Mode         = UART_MODE_TX_RX;
    g_uart_handle.Init.OverSampling = UART_OVERSAMPLING_16;
    g_uart_handle.Init.OneBitSampling           = UART_ONE_BIT_SAMPLE_DISABLE;
    g_uart_handle.AdvancedInit.AdvFeatureInit   = UART_ADVFEATURE_NO_INIT;
    HAL_UART_Init(&g_uart_handle);

    HAL_UART_Receive_IT(&g_uart_handle, (uint8_t *)g_rx_buffer, RXBUFFERSIZE);
}

/**
 * @brief   UART low-level init (called by HAL_UART_Init)
 */
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef gpio_init_struct;

    if (huart->Instance == USART_UX)
    {
        USART_TX_GPIO_CLK_ENABLE();
        USART_RX_GPIO_CLK_ENABLE();
        USART_UX_CLK_ENABLE();

        gpio_init_struct.Pin       = USART_TX_GPIO_PIN;
        gpio_init_struct.Mode      = GPIO_MODE_AF_PP;
        gpio_init_struct.Pull      = GPIO_PULLUP;
        gpio_init_struct.Speed     = GPIO_SPEED_FREQ_HIGH;
        gpio_init_struct.Alternate = USART_TX_GPIO_AF;
        HAL_GPIO_Init(USART_TX_GPIO_PORT, &gpio_init_struct);

        gpio_init_struct.Pin       = USART_RX_GPIO_PIN;
        gpio_init_struct.Alternate = USART_RX_GPIO_AF;
        HAL_GPIO_Init(USART_RX_GPIO_PORT, &gpio_init_struct);

#if USART_EN_RX
        HAL_NVIC_SetPriority(USART_UX_IRQn, 3, 3);
        HAL_NVIC_EnableIRQ(USART_UX_IRQn);
#endif
    }
}

/**
 * @brief   Receive complete callback. Builds line buffer terminated by \r\n.
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART_UX)
    {
        if ((g_usart_rx_sta & 0x8000) == 0)
        {
            if (g_usart_rx_sta & 0x4000)
            {
                if (g_rx_buffer[0] != 0x0a)
                {
                    g_usart_rx_sta = 0;
                }
                else
                {
                    g_usart_rx_sta |= 0x8000;
                }
            }
            else
            {
                if (g_rx_buffer[0] == 0x0d)
                {
                    g_usart_rx_sta |= 0x4000;
                }
                else
                {
                    g_usart_rx_buf[g_usart_rx_sta & 0x3FFF] = g_rx_buffer[0];
                    g_usart_rx_sta++;
                    if (g_usart_rx_sta > (USART_REC_LEN - 1))
                    {
                        g_usart_rx_sta = 0;
                    }
                }
            }
        }
        HAL_UART_Receive_IT(&g_uart_handle, (uint8_t *)g_rx_buffer, RXBUFFERSIZE);
    }
}

/**
 * @brief   USART2 ISR
 */
void USART_UX_IRQHandler(void)
{
#if SYS_SUPPORT_OS
    OSIntEnter();
#endif

    HAL_UART_IRQHandler(&g_uart_handle);

#if SYS_SUPPORT_OS
    OSIntExit();
#endif
}

#endif
