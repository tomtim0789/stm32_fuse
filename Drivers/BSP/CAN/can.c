/**
 ****************************************************************************************************
 * @file        can.c
 * @brief       CAN1 driver for STM32L432 (PA11 RX / PA12 TX, AF9). 1 Mbps default.
 ****************************************************************************************************
 */

#include "./BSP/CAN/can.h"


CAN_HandleTypeDef g_can_handle;


/**
 * @brief  Initialize CAN1
 */
uint8_t can_init(uint32_t mode)
{
    CAN_FilterTypeDef can_filter = {0};

    g_can_handle.Instance                  = CAN_UX;
    g_can_handle.Init.Mode                 = mode;
    g_can_handle.Init.Prescaler            = 10;                    /* 80M / 10 = 8 MHz */
    g_can_handle.Init.SyncJumpWidth        = CAN_SJW_1TQ;
    g_can_handle.Init.TimeSeg1             = CAN_BS1_6TQ;
    g_can_handle.Init.TimeSeg2             = CAN_BS2_1TQ;           /* 8 MHz / (1+6+1) = 1 Mbps */
    g_can_handle.Init.TimeTriggeredMode    = DISABLE;
    g_can_handle.Init.AutoBusOff           = DISABLE;
    g_can_handle.Init.AutoWakeUp           = DISABLE;
    g_can_handle.Init.AutoRetransmission   = ENABLE;
    g_can_handle.Init.ReceiveFifoLocked    = DISABLE;
    g_can_handle.Init.TransmitFifoPriority = DISABLE;

    if (HAL_CAN_Init(&g_can_handle) != HAL_OK) return 1;

    /* Receive filter: accept all into FIFO0 */
    can_filter.FilterBank           = 0;
    can_filter.FilterMode           = CAN_FILTERMODE_IDMASK;
    can_filter.FilterScale          = CAN_FILTERSCALE_32BIT;
    can_filter.FilterIdHigh         = 0x0000;
    can_filter.FilterIdLow          = 0x0000;
    can_filter.FilterMaskIdHigh     = 0x0000;
    can_filter.FilterMaskIdLow      = 0x0000;
    can_filter.FilterFIFOAssignment = CAN_RX_FIFO0;
    can_filter.FilterActivation     = ENABLE;
    can_filter.SlaveStartFilterBank = 14;

    if (HAL_CAN_ConfigFilter(&g_can_handle, &can_filter) != HAL_OK) return 2;

    if (HAL_CAN_Start(&g_can_handle) != HAL_OK) return 3;

    /* Enable RX FIFO0 message-pending interrupt */
    HAL_CAN_ActivateNotification(&g_can_handle, CAN_IT_RX_FIFO0_MSG_PENDING);

    return 0;
}

/**
 * @brief  CAN low-level init (called by HAL_CAN_Init)
 */
void HAL_CAN_MspInit(CAN_HandleTypeDef *hcan)
{
    GPIO_InitTypeDef gpio_init_struct;

    if (hcan->Instance == CAN_UX)
    {
        CAN_RX_GPIO_CLK_ENABLE();
        CAN_TX_GPIO_CLK_ENABLE();
        CAN_UX_CLK_ENABLE();

        gpio_init_struct.Pin       = CAN_RX_GPIO_PIN;
        gpio_init_struct.Mode      = GPIO_MODE_AF_PP;
        gpio_init_struct.Pull      = GPIO_PULLUP;
        gpio_init_struct.Speed     = GPIO_SPEED_FREQ_HIGH;
        gpio_init_struct.Alternate = CAN_RX_GPIO_AF;
        HAL_GPIO_Init(CAN_RX_GPIO_PORT, &gpio_init_struct);

        gpio_init_struct.Pin       = CAN_TX_GPIO_PIN;
        gpio_init_struct.Alternate = CAN_TX_GPIO_AF;
        HAL_GPIO_Init(CAN_TX_GPIO_PORT, &gpio_init_struct);

        HAL_NVIC_SetPriority(CAN_UX_RX0_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(CAN_UX_RX0_IRQn);
    }
}

/**
 * @brief  Send a standard data frame (polling)
 */
uint8_t can_send_msg(uint32_t id, uint8_t *msg, uint8_t len)
{
    CAN_TxHeaderTypeDef tx_header;
    uint32_t tx_mailbox = 0;
    uint16_t timeout = 0xFFFF;

    tx_header.StdId              = id;
    tx_header.ExtId              = 0;
    tx_header.IDE                = CAN_ID_STD;
    tx_header.RTR                = CAN_RTR_DATA;
    tx_header.DLC                = len;
    tx_header.TransmitGlobalTime = DISABLE;

    if (HAL_CAN_AddTxMessage(&g_can_handle, &tx_header, msg, &tx_mailbox) != HAL_OK)
    {
        return 1;
    }

    /* Wait until at least one mailbox is free again -> message sent */
    while (HAL_CAN_GetTxMailboxesFreeLevel(&g_can_handle) != 3)
    {
        if (--timeout == 0) return 1;
    }
    return 0;
}

/**
 * @brief  Polling receive from FIFO0. Returns DLC, 0 if nothing.
 */
uint8_t can_receive_msg(uint32_t *id, uint8_t *buf)
{
    CAN_RxHeaderTypeDef rx_header;

    if (HAL_CAN_GetRxFifoFillLevel(&g_can_handle, CAN_RX_FIFO0) == 0) return 0;

    if (HAL_CAN_GetRxMessage(&g_can_handle, CAN_RX_FIFO0, &rx_header, buf) != HAL_OK)
    {
        return 0;
    }
    if (id) *id = (rx_header.IDE == CAN_ID_STD) ? rx_header.StdId : rx_header.ExtId;
    return rx_header.DLC;
}

/**
 * @brief  CAN1 RX FIFO0 ISR
 */
void CAN_UX_RX0_IRQHandler(void)
{
    HAL_CAN_IRQHandler(&g_can_handle);
}
