/******************************************************************************
 * 文件名: fuze_ctrl.c
 * 描述  : 30mm 电子时间引信主控逻辑实现
 ******************************************************************************/
#include "fuze_ctrl.h"
#include <stdio.h>
#include <string.h>

/* ========== 私有变量 ========== */
static CAN_HandleTypeDef *g_hcan;
static TIM_HandleTypeDef *g_htim;
static UART_HandleTypeDef *g_huart;

static volatile FuzeState_t g_state     = FUZE_STATE_IDLE;
static volatile uint16_t    g_set_ms    = 0;     /* 装定时间(ms) */
static volatile uint32_t    g_count_ms  = 0;     /* 主计时累加 */
static volatile uint32_t    g_global_ms = 0;     /* 全局自炸计时 */
static volatile uint16_t    g_pulse_ms  = 0;     /* 发火脉冲计时 */

/* 调试串口打印宏(可在 release 时关掉) */
#define DBG_PRINT(fmt, ...)  do { \
    char _buf[80]; \
    int _n = snprintf(_buf, sizeof(_buf), fmt, ##__VA_ARGS__); \
    HAL_UART_Transmit(g_huart, (uint8_t*)_buf, _n, 50); \
} while(0)

/* ========== GPIO 操作 ========== */
/* PA8 = FIRE_0  (主发火信号,送进施密特触发器前端的 RC 充电节点) */
/* PA1 = SFIRE   (自炸发火信号,直接送或门) */
static inline void FIRE0_HIGH(void)  { HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);   }
static inline void FIRE0_LOW(void)   { HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET); }
static inline void SFIRE_HIGH(void)  { HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);   }
static inline void SFIRE_LOW(void)   { HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET); }

/* ========== CAN 过滤器配置 ========== */
static void CAN_FilterConfig(void)
{
    CAN_FilterTypeDef sFilter;
    sFilter.FilterBank           = 0;
    sFilter.FilterMode           = CAN_FILTERMODE_IDMASK;
    sFilter.FilterScale          = CAN_FILTERSCALE_32BIT;
    sFilter.FilterIdHigh         = (FUZE_CAN_ID << 5);   /* 标准帧 ID 左移 5 */
    sFilter.FilterIdLow          = 0x0000;
    sFilter.FilterMaskIdHigh     = (0x7FF << 5);          /* 精确匹配 */
    sFilter.FilterMaskIdLow      = 0x0000;
    sFilter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    sFilter.FilterActivation     = ENABLE;
    sFilter.SlaveStartFilterBank = 14;
    HAL_CAN_ConfigFilter(g_hcan, &sFilter);
}

/* ========== 初始化 ========== */
void Fuze_Init(CAN_HandleTypeDef *hcan, TIM_HandleTypeDef *htim,
               UART_HandleTypeDef *huart)
{
    g_hcan  = hcan;
    g_htim  = htim;
    g_huart = huart;

    FIRE0_LOW();
    SFIRE_LOW();

    CAN_FilterConfig();
    HAL_CAN_Start(g_hcan);
    HAL_CAN_ActivateNotification(g_hcan, CAN_IT_RX_FIFO0_MSG_PENDING);

    /* 启动 1ms 周期定时器(在 CubeMX 里 TIM2 已配为 1ms 中断) */
    HAL_TIM_Base_Start_IT(g_htim);

    g_state = FUZE_STATE_IDLE;
    DBG_PRINT("\r\n[FUZE] init done, waiting for CAN...\r\n");
}

/* ========== 数据帧解析(开题报告 2.2.2) ==========
 * CAN 数据 2 字节,大端: data[0] = 高字节, data[1] = 低字节
 * bit15~13 = 指令头, bit12~0 = 目标作用时间(单位 2ms)
 */
void Fuze_CAN_RxCallback(uint8_t *data, uint8_t len)
{
    if (len < 2) return;

    uint16_t frame  = ((uint16_t)data[0] << 8) | data[1];
    uint8_t  cmd    = (frame >> 13) & 0x07;
    uint16_t t_step = frame & 0x1FFF;          /* 0~7500 步 */
    uint16_t t_ms   = t_step * 2;              /* 每步 2ms */

    DBG_PRINT("[CAN] cmd=%u, step=%u, t=%ums\r\n", cmd, t_step, t_ms);

    /* 状态机外保护:已锁死则一律忽略 */
    if (g_state == FUZE_STATE_LOCKED) return;

    switch (cmd) {
    case CMD_IDLE:
        g_state  = FUZE_STATE_IDLE;
        g_set_ms = 0;
        break;

    case CMD_ARM:
        /* 合法性校验:必须在量程内 */
        if (t_ms >= FUZE_MIN_TIME_MS && t_ms <= FUZE_MAX_TIME_MS) {
            g_set_ms = t_ms;
            g_state  = FUZE_STATE_ARMED;
            DBG_PRINT("[FUZE] ARMED, T=%ums\r\n", t_ms);
        } else {
            DBG_PRINT("[FUZE] reject: out of range\r\n");
        }
        break;

    case CMD_LOCK:
        g_state = FUZE_STATE_LOCKED;
        FIRE0_LOW(); SFIRE_LOW();
        DBG_PRINT("[FUZE] LOCKED!\r\n");
        break;

    default:
        /* 非法指令头,视为噪声丢弃 */
        DBG_PRINT("[FUZE] invalid cmd, drop\r\n");
        break;
    }
}

/* ========== 弹丸出膛触发(由隔爆机构反馈开关 / 加速度传感器调用) ========== */
void Fuze_Start(void)
{
    if (g_state == FUZE_STATE_ARMED) {
        g_count_ms  = 0;
        g_global_ms = 0;
        g_state     = FUZE_STATE_COUNTING;
        DBG_PRINT("[FUZE] LAUNCH! counting to %ums\r\n", g_set_ms);
    }
}

/* ========== 1ms 周期心跳(由 TIM2 中断回调) ========== */
void Fuze_Tick_1ms(void)
{
    /* 全局自炸计时:从计时开始就跑,不受主计时影响 */
    if (g_state == FUZE_STATE_COUNTING) {
        g_global_ms++;
        g_count_ms++;

        /* 主发火条件:计时到点 */
        if (g_count_ms >= g_set_ms) {
            FIRE0_HIGH();
            g_state    = FUZE_STATE_FIRED;
            g_pulse_ms = 0;
            DBG_PRINT("[FUZE] FIRE@%ums\r\n", g_count_ms);
            return;
        }

        /* 自炸保护:主计时跑飞或超时 */
        if (g_global_ms >= FUZE_SELFDEST_MS) {
            SFIRE_HIGH();
            g_state    = FUZE_STATE_SELFDEST;
            g_pulse_ms = 0;
            DBG_PRINT("[FUZE] SELF-DESTRUCT\r\n");
        }
    }

    /* 发火脉冲宽度控制 —— 50ms 后拉低,避免持续耗电 */
    if (g_state == FUZE_STATE_FIRED || g_state == FUZE_STATE_SELFDEST) {
        g_pulse_ms++;
        if (g_pulse_ms >= FUZE_FIRE_PULSE_MS) {
            FIRE0_LOW();
            SFIRE_LOW();
        }
    }
}

FuzeState_t Fuze_GetState(void)     { return g_state;  }
uint16_t    Fuze_GetSetTime_ms(void){ return g_set_ms; }
