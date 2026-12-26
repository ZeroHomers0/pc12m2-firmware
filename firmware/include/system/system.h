/* 系统时钟、看门狗、系统节拍和延时接口。 */
#ifndef FIRMWARE_SYSTEM_SYSTEM_H
#define FIRMWARE_SYSTEM_SYSTEM_H

#include <stdint.h>

void SystemInit(void);
void WDT_IRQHandler(void);
void watchdog_init(uint32_t timeout_count);
void watchdog_feed(void);
void timer0_init(void);
void TIMER0_IRQHandler(void);
void delay_busy_loops(int loops);
void delay_startup_settle(void);

#endif /* FIRMWARE_SYSTEM_SYSTEM_H */
