/* Modbus CRC16 查表计算。 */

#include <stdint.h>
#include "common/types.h"
#include "protocol/crc16.h"

extern const uint8_t crc16_low_result_table[256];
extern const uint8_t crc16_high_result_table[256];

/* Modbus CRC16（查表法，初值 0xFFFF，低字节先发送）：
 * 每处理一个字节，用 (data ^ crc_lo) 查表更新低/高字节；
 * 循环处理全部 length 个字节，返回值高字节在前的 16 位 CRC。 */
uint16_t crc16_compute(uint8_t *data, uint16_t len) {
  uint8_t tbl_idx;
  uint8_t crc_lo;
  uint8_t crc_hi;

  crc_hi = 0xff;
  crc_lo = 0xff;
  while (len != 0) {
    tbl_idx = *data ^ crc_lo;
    crc_lo = crc16_low_result_table[tbl_idx] ^ crc_hi;
    crc_hi = crc16_high_result_table[tbl_idx];
    data = data + 1;
    len = (uint16_t)(uint8_t)(len - 1); /* uxtb 字节减；len>=256 处回绕语义保持一致 */
  }
  return crc_lo | crc_hi << 8;
}
