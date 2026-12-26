/* Modbus CRC16 计算接口。 */
#ifndef FIRMWARE_PROTOCOL_CRC16_H
#define FIRMWARE_PROTOCOL_CRC16_H

#include <stdint.h>

uint16_t crc16_compute(uint8_t *data, uint16_t length);

#endif /* FIRMWARE_PROTOCOL_CRC16_H */
