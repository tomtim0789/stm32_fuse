SYSTEM folder for STM32L432
===========================

sys/    : system clock initialization, NVIC vector relocation, low-power helpers.
delay/  : SysTick-based delay_us / delay_ms.
usart/  : USART2 (PA2/PA3) configuration with printf retarget and IT-based RX.

Default clock tree:
    MSI 4 MHz -> PLL (M=1, N=40, R=2) -> SYSCLK 80 MHz
    AHB = APB1 = APB2 = 80 MHz
