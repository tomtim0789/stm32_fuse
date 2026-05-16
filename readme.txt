L432_CODE  -  STM32L432 Keil5 HAL project template
====================================================

Folder layout (mirrors the existing "学习-点亮led" template):

L432_CODE/
├─ Drivers/
│   ├─ BSP/                              Board-support drivers (user-level)
│   │   ├─ LED/        led.c/h           LED on PA15
│   │   ├─ CAN/        can.c/h           CAN1 on PA11/PA12 (AF9), 1 Mbps default
│   │   └─ TIMER/      btim.c/h          TIM2 periodic interrupt
│   │
│   ├─ CMSIS/                            Cortex-M / device headers
│   │   ├─ Device/ST/STM32L4xx/
│   │   │   ├─ Include/   stm32l4xx.h, stm32l432xx.h, system_stm32l4xx.h
│   │   │   └─ Source/Templates/
│   │   │       ├─ system_stm32l4xx.c
│   │   │       └─ arm/startup_stm32l432xx.s
│   │   └─ Include/    cmsis_*.h, core_cm4.h, mpu_armv7.h
│   │
│   ├─ STM32L4xx_HAL_Driver/             ST HAL driver subset for L432
│   │   ├─ Inc/  (HAL + Legacy headers)
│   │   └─ Src/  (HAL .c files: gpio, dma, rcc, pwr, flash, cortex,
│   │             exti, uart, tim, can ...)
│   │
│   └─ SYSTEM/                           ALIENTEK-style low-level utilities
│       ├─ sys/        sys.c/h           clock setup, NVIC helpers
│       ├─ delay/      delay.c/h         delay_us / delay_ms (SysTick)
│       └─ usart/      usart.c/h         USART2 init + printf retarget
│
├─ Middlewares/                          (empty placeholder)
├─ Output/                               (Keil build output goes here)
├─ Projects/
│   └─ MDK-ARM/                          (place .uvprojx / .uvoptx here)
└─ User/
    ├─ main.c                            demo: blink + UART + CAN loopback
    ├─ stm32l4xx_it.c/h                  Cortex-M4 exception handlers
    └─ stm32l4xx_hal_conf.h              HAL module-enable list

Default pin assignment
----------------------
LED       PA15                 GPIO output
USART2    PA2 / PA3            AF7   (printf, 115200 baud)
CAN1      PA11 / PA12          AF9   (RX / TX, 1 Mbps)
TIM2      internal             general-purpose timer, 32-bit, on APB1

Default clock tree
------------------
    MSI 4 MHz  ->  PLL (M=1, N=40, R=2)  ->  SYSCLK 80 MHz
    AHB = APB1 = APB2 = 80 MHz

Creating the Keil project
-------------------------
1. Open Keil uVision and create a new project under  Projects/MDK-ARM/
   targeting STM32L432KBUx (or your concrete part number).
2. Add source groups and reference these files:
     User      :  User/main.c, User/stm32l4xx_it.c
     SYSTEM    :  Drivers/SYSTEM/sys/sys.c
                  Drivers/SYSTEM/delay/delay.c
                  Drivers/SYSTEM/usart/usart.c
     BSP       :  Drivers/BSP/LED/led.c
                  Drivers/BSP/CAN/can.c
                  Drivers/BSP/TIMER/btim.c
     HAL       :  every .c file under Drivers/STM32L4xx_HAL_Driver/Src
     CMSIS     :  Drivers/CMSIS/Device/ST/STM32L4xx/Source/Templates/
                  system_stm32l4xx.c
     Startup   :  Drivers/CMSIS/Device/ST/STM32L4xx/Source/Templates/
                  arm/startup_stm32l432xx.s
3. C/C++ -> Define:
        USE_HAL_DRIVER, STM32L432xx
4. C/C++ -> Include Paths (relative to the .uvprojx file):
        ../../User
        ../../Drivers
        ../../Drivers/SYSTEM
        ../../Drivers/BSP
        ../../Drivers/CMSIS/Include
        ../../Drivers/CMSIS/Device/ST/STM32L4xx/Include
        ../../Drivers/STM32L4xx_HAL_Driver/Inc
   (the SYSTEM and BSP files use prefix-style includes such as
    "./SYSTEM/sys/sys.h", so adding ../../Drivers is required)
5. Output / Listing folders -> point to ../../Output/
