/* Modbus RTU 寄存器读写与帧处理接口。 */
#ifndef FIRMWARE_PROTOCOL_MODBUS_H
#define FIRMWARE_PROTOCOL_MODBUS_H

#include <stdint.h>

uint32_t modbus_read_register(volatile uint32_t *out_value, uint32_t register_address);
uint32_t modbus_write_registers(volatile uint32_t *source_value, uint32_t register_address);
void modbus_process_frame(void);

#endif /* FIRMWARE_PROTOCOL_MODBUS_H */
