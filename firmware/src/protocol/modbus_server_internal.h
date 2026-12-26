/* Modbus 服务端内部接口：单寄存器写处理。 */
#ifndef FIRMWARE_PROTOCOL_MODBUS_SERVER_INTERNAL_H
#define FIRMWARE_PROTOCOL_MODBUS_SERVER_INTERNAL_H

#include <stdint.h>

typedef enum {
  MODBUS_SINGLE_WRITE_OK = 0,
  MODBUS_SINGLE_WRITE_INVALID_ADDRESS = 1,
  MODBUS_SINGLE_WRITE_INVALID_VALUE = 2
} modbus_single_write_result_t;

modbus_single_write_result_t modbus_execute_single_write(uint8_t register_address,
                                                         uint32_t write_value);

#endif /* FIRMWARE_PROTOCOL_MODBUS_SERVER_INTERNAL_H */
