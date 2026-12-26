/* Modbus RTU 从站帧解析、CRC 校验与功能码分发。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "drivers/uart3.h"
#include "protocol/crc16.h"
#include "protocol/modbus.h"
#include "modbus_server_internal.h"
#include "app/parameters.h"
#include "drivers/i2c.h"

/* 发送 Modbus 异常应答：[从站地址, 功能码|0x80, 异常码, CRC 低, CRC 高]。 */
static void modbus_send_exception(uint8_t func, uint8_t code) {
  uint16_t crc;
  uint8_t *tx = (uint8_t *)modbus_tx_buffer;

  tx[0] = parameter_slave_address;
  tx[1] = func;
  tx[2] = code;
  crc = crc16_compute((uint8_t *)tx, 3);
  tx[3] = (uint8_t)crc;
  tx[4] = (uint8_t)(crc >> 8);
  uart3_tx_byte(5);
}

void modbus_process_frame(void) {
  uint8_t *const frame = (uint8_t *)modbus_rx_buffer;
  uint8_t *const tx = (uint8_t *)modbus_tx_buffer;
  uint16_t crc;
  uint32_t v;
  uint32_t reg, cnt;
  uint32_t i;
  uint16_t len;

  /* 帧状态机门控：状态 1 表示正在接收，状态 5 才表示完整帧。 */
  if (comm_state == 1) {
    comm_scan_timer = 0;
    return;
  }
  if (comm_state != 5) {
    return;
  }
  comm_quiet_timer = 0;
  comm_scan_timer = 0;

  /* 仅响应与本机地址匹配的帧。 */
  if (frame[0] != parameter_slave_address) {
    FIO1->CLR = FIO1->CLR | 0x20000000;
    comm_state = 0;
    UART3->IER = UART3->IER | 1;
    return;
  }

  /* 仅支持读保持寄存器 0x03、写单寄存器 0x06 与写多寄存器 0x10。 */
  if (frame[1] != MODBUS_FUNCTION_READ_HOLDING_REGISTERS &&
      frame[1] != MODBUS_FUNCTION_WRITE_SINGLE_REGISTER &&
      frame[1] != MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS) {
    modbus_send_exception((uint8_t)(frame[1] + MODBUS_FUNCTION_EXCEPTION_FLAG),
                          MODBUS_EXCEPTION_ILLEGAL_FUNCTION);
    return;
  }

  /* 校验帧尾 CRC16（低字节在前）。 */
  len = (uint16_t)comm_tx_len;
  crc = crc16_compute((uint8_t *)frame, len - 2);
  modbus_crc_word = crc;
  modbus_crc_buffer[len - 1] = (uint8_t)(crc >> 8);
  modbus_crc_buffer[len - 2] = (uint8_t)crc;
  if (modbus_crc_buffer[len - 1] != frame[len - 1] ||
      modbus_crc_buffer[len - 2] != frame[len - 2]) {
    modbus_send_exception((uint8_t)(frame[1] + MODBUS_FUNCTION_EXCEPTION_FLAG),
                          MODBUS_EXCEPTION_SLAVE_DEVICE_FAILURE);
    return;
  }

  /* 功能码 0x06：写单个保持寄存器（地址校验、值范围与参数同步在单写模块处理）。 */
  if (frame[1] == MODBUS_FUNCTION_WRITE_SINGLE_REGISTER) {
    modbus_single_write_result_t write_result;

    if (frame[2] != MODBUS_REGISTER_ADDRESS_HIGH_BYTE) {
      goto bad_address;
    }
    if (!((frame[3] >= MODBUS_REG_CONTROL_MODE &&
           frame[3] <= MODBUS_REG_CURRENT_CALIBRATION_C_ALIAS) ||
          (frame[3] >= MODBUS_REG_RUNTIME_CURRENT_MINUTE &&
           frame[3] <= MODBUS_REG_OUTPUT_REFERENCE) ||
          (frame[3] >= MODBUS_REG_SLAVE_ADDRESS && frame[3] <= MODBUS_REG_START_PHASE))) {
      goto bad_address;
    }
    v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
    modbus_value_cache = v;
    write_result = modbus_execute_single_write(frame[3], v);
    if (write_result == MODBUS_SINGLE_WRITE_INVALID_ADDRESS) {
      goto bad_address;
    }
    if (write_result == MODBUS_SINGLE_WRITE_INVALID_VALUE) {
      goto bad_value;
    }

    tx[0] = parameter_slave_address;
    tx[1] = MODBUS_FUNCTION_WRITE_SINGLE_REGISTER;
    tx[2] = MODBUS_REGISTER_ADDRESS_HIGH_BYTE;
    tx[3] = frame[3];
    tx[4] = (uint8_t)(v >> 8);
    tx[5] = (uint8_t)(v & 0xff);
    crc = crc16_compute((uint8_t *)tx, 6);
    tx[6] = (uint8_t)crc;
    tx[7] = (uint8_t)(crc >> 8);
    uart3_tx_byte(8);
    if (frame[3] == MODBUS_REG_CONFIG_MAGIC_CLEAR) {
      i2c_write_reg(0, EEPROM_REG_BANK_A_MAGIC_FIRST);
      i2c_write_reg(0, EEPROM_REG_BANK_A_MAGIC_SECOND);
    }
    if (frame[3] == MODBUS_REG_OUTPUT_FAULT_FLAGS || frame[3] == MODBUS_REG_CONFIG_MAGIC_CLEAR) {
      for (;;) {
      }
    }
    return;
  }

  /* 功能码 0x10：写多个保持寄存器。 */
  if (frame[1] == MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS) {
    if (frame[2] != MODBUS_REGISTER_ADDRESS_HIGH_BYTE) {
      modbus_send_exception(MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS_EXCEPTION,
                            MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS);
      return;
    }
    reg = (uint32_t)frame[3];
    modbus_start_register = reg;
    modbus_register_index = reg - 1;
    if (reg == 0 || reg > MODBUS_REG_START_PHASE) {
      modbus_send_exception(MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS_EXCEPTION,
                            MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS);
      return;
    }
    cnt = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
    modbus_frame_count = cnt;
    if (cnt == 0 || cnt > MODBUS_WRITE_REGISTER_COUNT) {
      modbus_send_exception(MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS_EXCEPTION,
                            MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE);
      return;
    }
    modbus_byte_count = (uint32_t)frame[6];
    if (frame[6] != (uint8_t)(cnt << 1)) {
      modbus_send_exception(MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS_EXCEPTION,
                            MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE);
      return;
    }
    modbus_loop_index = 0;
    while (modbus_loop_index < modbus_frame_count) {
      i = modbus_loop_index;
      v = ((uint32_t)frame[7 + i * 2] << 8) | (uint32_t)frame[8 + i * 2];
      modbus_value_slot = v;
      modbus_write_registers(&modbus_value_slot, modbus_register_index);
      modbus_loop_index = i + 1;
      modbus_register_index = modbus_register_index + 1;
    }

    tx[0] = parameter_slave_address;
    tx[1] = MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS;
    tx[2] = MODBUS_REGISTER_ADDRESS_HIGH_BYTE;
    tx[3] = (uint8_t)reg;
    tx[4] = (uint8_t)(cnt >> 8);
    tx[5] = (uint8_t)(cnt & 0xff);
    crc = crc16_compute((uint8_t *)tx, 6);
    tx[6] = (uint8_t)crc;
    tx[7] = (uint8_t)(crc >> 8);
    uart3_tx_byte(8);
    return;
  }

  if (frame[1] != MODBUS_FUNCTION_READ_HOLDING_REGISTERS) {
    FIO1->CLR = FIO1->CLR | 0x20000000;
    comm_state = 0;
    UART3->IER = UART3->IER | 1;
    return;
  }
  if (frame[2] != MODBUS_REGISTER_ADDRESS_HIGH_BYTE) {
    modbus_send_exception(MODBUS_FUNCTION_READ_HOLDING_REGISTERS_EXCEPTION,
                          MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS);
    return;
  }
  reg = (uint32_t)frame[3];
  modbus_start_register = reg;
  modbus_register_index = reg - 1;
  if (reg == 0 || reg > MODBUS_REG_OUTPUT_DIVISOR) {
    modbus_send_exception(MODBUS_FUNCTION_READ_HOLDING_REGISTERS_EXCEPTION,
                          MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS);
    return;
  }
  cnt = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
  modbus_register_count = cnt;
  modbus_byte_count = cnt << 1;
  modbus_frame_count = modbus_register_index + cnt;
  if (cnt == 0 || modbus_frame_count > MODBUS_READ_REGISTER_COUNT) {
    modbus_send_exception(MODBUS_FUNCTION_READ_HOLDING_REGISTERS_EXCEPTION,
                          MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE);
    return;
  }
  tx[0] = parameter_slave_address;
  tx[1] = MODBUS_FUNCTION_READ_HOLDING_REGISTERS;
  tx[2] = (uint8_t)modbus_byte_count;
  modbus_byte_count = modbus_byte_count + 3;
  modbus_loop_index = 0;
  while (modbus_loop_index < modbus_byte_count) {
    modbus_read_register(&modbus_value_slot, modbus_register_index);
    v = (uint32_t)modbus_value_slot_half;
    tx[modbus_loop_index + 3] = (uint8_t)(v >> 8);
    tx[modbus_loop_index + 4] = (uint8_t)v;
    modbus_loop_index = modbus_loop_index + 2;
    modbus_register_index = modbus_register_index + 1;
  }
  crc = crc16_compute((uint8_t *)tx, (uint16_t)modbus_byte_count);
  tx[modbus_byte_count] = (uint8_t)crc;
  tx[modbus_byte_count + 1] = (uint8_t)(crc >> 8);
  uart3_tx_byte((uint8_t)(modbus_byte_count + 2));
  return;

bad_address:
  modbus_send_exception(MODBUS_FUNCTION_WRITE_SINGLE_REGISTER_EXCEPTION,
                        MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS);
  return;

bad_value:
  modbus_send_exception(MODBUS_FUNCTION_WRITE_SINGLE_REGISTER_EXCEPTION,
                        MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE);
  return;
}
