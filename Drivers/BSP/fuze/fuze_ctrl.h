/******************************************************************************
 * file name: fuze_ctrl.h
 * discription  : 30mm electronic fuze ctrl head file
 * platform  : STM32L432 HAL
 ******************************************************************************/
#ifndef __FUZE_CTRL_H
#define __FUZE_CTRL_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

/* ========== 定义常量 ========== */
#define FUZE_CAN_ID           0x123U      /* 装定数据帧 ID */
#define FUZE_TIME_TICK_MS     1U          /* TIM2 中断周期 1ms */
#define FUZE_MIN_TIME_MS      20U         /* 最小作用时间 0.020s */
#define FUZE_MAX_TIME_MS      15000U      /* 最大作用时间 15.000s */
#define FUZE_SELFDEST_MS      10000U      /* 自炸时间 10s( 9~12s ) */
#define FUZE_FIRE_PULSE_MS    50U         /* 发火脉冲宽度 50ms */

/* 指令头真值 */
#define CMD_IDLE              0x00U       /* 000: 空闲/复位 */
#define CMD_ARM               0x05U       /* 101: 有效装定 */
#define CMD_LOCK              0x07U       /* 111: 保险锁定 */

/* ========== 引信状态机 ========== */
typedef enum {
    FUZE_STATE_IDLE = 0,    //待机
    FUZE_STATE_ARMED,       //已经装定
    FUZE_STATE_COUNTING,    //出膛
    FUZE_STATE_FIRED,    		//已发火   
    FUZE_STATE_SELFDEST,    //自炸
    FUZE_STATE_LOCKED       //永久锁死
} FuzeState_t;

/* ========== 接口定义 ========== */
void Fuze_Init(CAN_HandleTypeDef *hcan, TIM_HandleTypeDef *htim,
               UART_HandleTypeDef *huart);
void Fuze_Start(void);                    /* 弹丸出膛后调用 */
void Fuze_Tick_1ms(void);                 /* TIM2 中断里调用 */
void Fuze_CAN_RxCallback(uint8_t *data, uint8_t len);  /* CAN 中断里调用 */
FuzeState_t Fuze_GetState(void);
uint16_t Fuze_GetSetTime_ms(void);

#endif
