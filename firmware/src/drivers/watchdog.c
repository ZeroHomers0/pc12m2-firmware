/* 看门狗初始化、喂狗与超时中断。 */

#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "system/system.h"

/* 看门狗超时 ISR：清超时标志 + 计数 +1（超时监控用） */
void WDT_IRQHandler(void) {
  WDMOD = WDMOD & 0xfb;
  watchdog_timeout_count = watchdog_timeout_count + 1;
  return;
}

/* 看门狗初始化（timeout_cnt=超时计数值，main 中传 200） */
void watchdog_init(uint32_t timeout_cnt) {
  watchdog_timeout_count = 0;
  NVIC_ISER0 = 1;                        /* 使能 WDT IRQ（IRQ0） */
  WDTC = (timeout_cnt & 0x1ffff) << 0xd; /* WDTC：看门狗定时值 */
  WDMOD = 3;                             /* WDEN+WDRESET */
  WDFEED = 0xAA;                         /* 喂狗序列第 1 字节 */
  WDFEED = 0x55;                         /* 喂狗序列第 2 字节 */
  return;
}

/* 喂狗（WDFEED 序列 0xAA → 0x55） */
void watchdog_feed(void) {
  WDFEED = 0xAA;
  WDFEED = 0x55;
  return;
}
