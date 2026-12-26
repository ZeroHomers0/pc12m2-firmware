/* NVIC 中断使能接口。 */

#include "common/types.h"
#include "bsp/lpc1765_regs.h"
#include "bsp/nvic.h"

/* NVIC IRQ 使能：置位 ISER 指定位。irq_num 为 IRQ 号，index=irq_num>>5，bit=irq_num&0x1f。 */
void nvic_enable_irq(uint32_t irq_num) {
  NVIC->ISER[irq_num >> 5] = 1u << (irq_num & 0x1f);
}
