/******************************************************************************
 * 文件名: main.c
 * 描述  : 30mm 电子时间引信主程序
 * 平台  : STM32L432KBU6
 * 时钟  : HSI16 + PLL → SYSCLK = 80MHz, PCLK1 = 40MHz, PCLK2 = 80MHz
 * 外设  :
 *   CAN1  : PA11(RX)/PA12(TX), 500kbps, RX FIFO0 中断
 *   USART1: PA9(TX)/PA10(RX),  115200-8N1, 调试打印
 *   TIM2  : 1ms 周期中断,主计时心跳
 *   IWDG  : LSI 32kHz, ~4s 看门狗
 *   GPIO  : PA8 = FIRE_0(主发火), PA1 = SFIRE(自炸)
 *   EXTI  : PB0 = 隔爆机构反馈开关(上升沿触发出膛)
 ******************************************************************************/
#include "stm32l4xx_hal.h"
#include "fuze_ctrl.h"
#include <stdio.h>

/* ========== 全局句柄 ========== */
CAN_HandleTypeDef  hcan1;
UART_HandleTypeDef huart1;
TIM_HandleTypeDef  htim2;
IWDG_HandleTypeDef hiwdg;

/* ========== 函数声明 ========== */
static void SystemClock_Config(void);
static void GPIO_Init(void);
static void CAN1_Init(void);
static void USART1_Init(void);
static void TIM2_Init(void);
static void IWDG_Init(void);
static void Error_Handler(void);

///* ========== printf 重定向到 USART1(用 fputc) ========== */
//#ifdef __GNUC__
//  #define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
//#else
//  #define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
//#endif
//PUTCHAR_PROTOTYPE
//{
//    HAL_UART_Transmit(&huart1, (uint8_t*)&ch, 1, 10);
//    return ch;
//}

/* ============================================================
 *   main
 * ============================================================ */
int main(void)
{
    HAL_Init();
    SystemClock_Config();

    GPIO_Init();
    USART1_Init();
    CAN1_Init();
    TIM2_Init();
    IWDG_Init();

    /* 引信主逻辑初始化 */
    Fuze_Init(&hcan1, &htim2, &huart1);

    printf("\r\n========================================\r\n");
    printf("  30mm Electronic Time Fuze\r\n");
    printf("  SYSCLK=%lu Hz\r\n", HAL_RCC_GetSysClockFreq());
    printf("========================================\r\n");

    while (1) {
        HAL_IWDG_Refresh(&hiwdg);    /* 喂狗 */
	printf("HELLO");
        /* 未装定时进入 Sleep 省电,任何中断唤醒 */
        if (Fuze_GetState() == FUZE_STATE_IDLE) {
            HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
        }
    }
}

/* ============================================================
 *   系统时钟: HSI16 → PLL → 80MHz
 * ============================================================ */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    /* 调电压稳压器到 Range1(80MHz 需要) */
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

    /* 打开 HSI16 + LSI(看门狗用) */
    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_LSI;
    osc.HSIState            = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.LSIState            = RCC_LSI_ON;
    osc.PLL.PLLState        = RCC_PLL_ON;
    osc.PLL.PLLSource       = RCC_PLLSOURCE_HSI;   /* 16 MHz */
    osc.PLL.PLLM            = 1;                   /* 16/1 = 16 */
    osc.PLL.PLLN            = 10;                  /* 16*10 = 160 */
    osc.PLL.PLLP            = RCC_PLLP_DIV7;
    osc.PLL.PLLQ            = RCC_PLLQ_DIV2;
    osc.PLL.PLLR            = RCC_PLLR_DIV2;       /* 160/2 = 80 MHz */
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

    clk.ClockType      = RCC_CLOCKTYPE_HCLK   | RCC_CLOCKTYPE_SYSCLK
                       | RCC_CLOCKTYPE_PCLK1  | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;          /* HCLK  = 80 MHz */
    clk.APB1CLKDivider = RCC_HCLK_DIV2;            /* PCLK1 = 40 MHz (CAN, TIM2) */
    clk.APB2CLKDivider = RCC_HCLK_DIV1;            /* PCLK2 = 80 MHz (USART1) */
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_4) != HAL_OK) Error_Handler();
}

/* ============================================================
 *   GPIO 初始化
 *   PA8 = FIRE_0   推挽输出, 默认低
 *   PA1 = SFIRE    推挽输出, 默认低
 *   PB0 = LAUNCH_FB(隔爆滑块到位反馈), EXTI 上升沿触发
 * ============================================================ */
static void GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* 默认输出低,确保发火脚上电瞬间不误触发 */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8 | GPIO_PIN_1, GPIO_PIN_RESET);

    GPIO_InitTypeDef g = {0};

    /* PA8 FIRE_0 / PA1 SFIRE */
    g.Pin   = GPIO_PIN_8 | GPIO_PIN_1;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_PULLDOWN;             /* 下拉,防止悬空误动作 */
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &g);

    /* PB0 隔爆机构反馈开关,上升沿外部中断 */
    g.Pin  = GPIO_PIN_0;
    g.Mode = GPIO_MODE_IT_RISING;
    g.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(GPIOB, &g);

    HAL_NVIC_SetPriority(EXTI0_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

/* ============================================================
 *   USART1: PA9(TX) / PA10(RX), 115200-8N1
 * ============================================================ */
static void USART1_Init(void)
{
    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef g = {0};
    g.Pin       = GPIO_PIN_9 | GPIO_PIN_10;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_PULLUP;
    g.Speed     = GPIO_SPEED_FREQ_HIGH;
    g.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &g);

    huart1.Instance                    = USART1;
    huart1.Init.BaudRate               = 115200;
    huart1.Init.WordLength             = UART_WORDLENGTH_8B;
    huart1.Init.StopBits               = UART_STOPBITS_1;
    huart1.Init.Parity                 = UART_PARITY_NONE;
    huart1.Init.Mode                   = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling           = UART_OVERSAMPLING_16;
    huart1.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
    huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    if (HAL_UART_Init(&huart1) != HAL_OK) Error_Handler();
}

/* ============================================================
 *   CAN1: PA11(RX) / PA12(TX), 500 kbps
 *   时序: PCLK1=40MHz, Prescaler=5, BS1=13TQ, BS2=2TQ, SJW=1TQ
 *         比特率 = 40MHz / (5 * (1+13+2)) = 500 kbps
 *         采样点 = (1+13)/(1+13+2) = 87.5%(标准推荐)
 * ============================================================ */
static void CAN1_Init(void)
{
    __HAL_RCC_CAN1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef g = {0};
    g.Pin       = GPIO_PIN_11 | GPIO_PIN_12;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_NOPULL;
    g.Speed     = GPIO_SPEED_FREQ_HIGH;
    g.Alternate = GPIO_AF9_CAN1;
    HAL_GPIO_Init(GPIOA, &g);

    hcan1.Instance                  = CAN1;
    hcan1.Init.Prescaler            = 5;
    hcan1.Init.Mode                 = CAN_MODE_NORMAL;
    hcan1.Init.SyncJumpWidth        = CAN_SJW_1TQ;
    hcan1.Init.TimeSeg1             = CAN_BS1_13TQ;
    hcan1.Init.TimeSeg2             = CAN_BS2_2TQ;
    hcan1.Init.TimeTriggeredMode    = DISABLE;
    hcan1.Init.AutoBusOff           = ENABLE;     /* 总线关闭自动恢复 */
    hcan1.Init.AutoWakeUp           = ENABLE;     /* 收到帧自动唤醒 */
    hcan1.Init.AutoRetransmission   = ENABLE;
    hcan1.Init.ReceiveFifoLocked    = DISABLE;
    hcan1.Init.TransmitFifoPriority = DISABLE;
    if (HAL_CAN_Init(&hcan1) != HAL_OK) Error_Handler();

    /* 注意: Filter / Start / 中断使能 都在 Fuze_Init() 里做 */
    HAL_NVIC_SetPriority(CAN1_RX0_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(CAN1_RX0_IRQn);
}

/* ============================================================
 *   TIM2: 1ms 周期中断
 *   PCLK1=40MHz, APB1 timer clk = 40*2 = 80MHz
 *   Prescaler = 80-1  → 1MHz
 *   Period    = 1000-1 → 1kHz = 1ms 中断
 * ============================================================ */
static void TIM2_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    htim2.Instance               = TIM2;
    htim2.Init.Prescaler         = 80 - 1;
    htim2.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim2.Init.Period            = 1000 - 1;
    htim2.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim2) != HAL_OK) Error_Handler();

    HAL_NVIC_SetPriority(TIM2_IRQn, 0, 0);   /* 计时最高优先级 */
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    /* 注意: HAL_TIM_Base_Start_IT() 在 Fuze_Init() 里调用 */
}

/* ============================================================
 *   IWDG: LSI=32kHz, Prescaler=32, Reload=4095
 *   超时 = 4095 * 32 / 32000 ≈ 4.1s
 * ============================================================ */
static void IWDG_Init(void)
{
    hiwdg.Instance       = IWDG;
    hiwdg.Init.Prescaler = IWDG_PRESCALER_32;
    hiwdg.Init.Window    = IWDG_WINDOW_DISABLE;
    hiwdg.Init.Reload    = 4095;
    if (HAL_IWDG_Init(&hiwdg) != HAL_OK) Error_Handler();
}

/* ============================================================
 *   错误处理
 * ============================================================ */
static void Error_Handler(void)
{
    __disable_irq();
    while (1) { /* 卡死,等看门狗复位 */ }
}

/* ============================================================
 *   HAL 回调函数
 * ============================================================ */

/* CAN RX FIFO0 收到报文 */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    CAN_RxHeaderTypeDef rxh;
    uint8_t rxd[8];

    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxh, rxd) == HAL_OK) {
        if (rxh.StdId == FUZE_CAN_ID) {
            Fuze_CAN_RxCallback(rxd, rxh.DLC);
        }
    }
}

/* TIM2 周期中断 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2) {
        Fuze_Tick_1ms();
    }
}

/* PB0 上升沿: 隔爆滑块到位,弹丸出膛,启动主计时 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_0) {
        Fuze_Start();
    }
}
