/* NVIC 中断使能接口。 */
#ifndef FIRMWARE_BSP_NVIC_H
#define FIRMWARE_BSP_NVIC_H

#include <stdint.h>

void nvic_enable_irq(uint32_t irq_number);

#endif /* FIRMWARE_BSP_NVIC_H */
