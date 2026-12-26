/* TIMER1/TIMER2 初始化。 */

#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "bsp/nvic.h"
#include "drivers/timer.h"

/* TIMER1 初始化：TCR 复位、PR=0x18 预分频、MR0=999、匹配中断+复位，NVIC IRQ2 使能。 */
void timer1_init(void) {
  TIMER1->TCR = 2;
  TIMER1->PR = 0x18;
  TIMER1->MR0 = 999;
  TIMER1->IR = 0xff;
  TIMER1->MCR = 3;
  nvic_enable_irq(2);
  return;
}

/* TIMER2 初始化：使能 TMR2 电源（PCONP bit22），配置与 TIMER1 相同，NVIC IRQ3 使能。 */
void timer2_init(void) {
  SYSTEM_CONTROL->power_control = SYSTEM_CONTROL->power_control | 0x400000;
  TIMER2->TCR = 2;
  TIMER2->PR = 0x18;
  TIMER2->MR0 = 999;
  TIMER2->IR = 0xff;
  TIMER2->MCR = 3;
  nvic_enable_irq(3);
  return;
}
