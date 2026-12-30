/* UART3 收发与 Modbus RTU 接口。 */
#ifndef FIRMWARE_DRIVERS_UART3_H
#define FIRMWARE_DRIVERS_UART3_H

#include <stdint.h>

void uart3_init(uint16_t fallback_divisor);
void uart3_tx_byte(uint8_t frame_length);
void uart3_rx_timeout_monitor(void);
void UART3_IRQHandler(void);

#endif /* FIRMWARE_DRIVERS_UART3_H */
