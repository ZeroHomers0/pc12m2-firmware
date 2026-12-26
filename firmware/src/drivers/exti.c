/* EINT1/EINT2/EINT3 外部中断初始化。 */

#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "bsp/nvic.h"
#include "drivers/exti.h"

/* EINT1 初始化：P2.11 复用为 EINT1，边沿触发、下降沿、清挂起，NVIC IRQ19 使能。 */
void eint1_init(void) {
  SYSTEM_CONTROL->external_interrupt = SYSTEM_CONTROL->external_interrupt | 2;
  PIN_SELECT->PINSEL[4] = PIN_SELECT->PINSEL[4] | 0x400000;
  PIN_SELECT->PINSEL[4] = PIN_SELECT->PINSEL[4] & 0xff7fffff;
  SYSTEM_CONTROL->external_mode = SYSTEM_CONTROL->external_mode | 2;
  SYSTEM_CONTROL->external_polarity = SYSTEM_CONTROL->external_polarity & 0xfffffffd;
  SYSTEM_CONTROL->external_interrupt = SYSTEM_CONTROL->external_interrupt | 2;
  nvic_enable_irq(0x13);
  return;
}

/* EINT2 初始化：P2.12 复用为 EINT2，边沿触发、下降沿，NVIC IRQ20 使能。 */
void eint2_init(void) {
  PIN_SELECT->PINSEL[4] = PIN_SELECT->PINSEL[4] | 0x1000000;
  PIN_SELECT->PINSEL[4] = PIN_SELECT->PINSEL[4] & 0xfdffffff;
  SYSTEM_CONTROL->external_mode = SYSTEM_CONTROL->external_mode | 4;
  SYSTEM_CONTROL->external_polarity = SYSTEM_CONTROL->external_polarity & 0xfffffffb;
  nvic_enable_irq(0x14);
  return;
}

/* EINT3 初始化：P2.13 复用为 EINT3，边沿触发、下降沿，NVIC IRQ21 使能。 */
void eint3_init(void) {
  PIN_SELECT->PINSEL[4] = PIN_SELECT->PINSEL[4] | 0x4000000;
  PIN_SELECT->PINSEL[4] = PIN_SELECT->PINSEL[4] & 0xf7ffffff;
  SYSTEM_CONTROL->external_mode = SYSTEM_CONTROL->external_mode | 8;
  SYSTEM_CONTROL->external_polarity = SYSTEM_CONTROL->external_polarity & 0xfffffff7;
  nvic_enable_irq(0x15);
  return;
}
