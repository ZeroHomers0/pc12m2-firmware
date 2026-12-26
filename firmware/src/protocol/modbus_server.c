/* Modbus RTU 从站帧解析、CRC 校验与功能码分发。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "drivers/uart3.h"
#include "protocol/crc16.h"
#include "protocol/modbus.h"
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

static void reload_active_pid_gains(void) {
  uint8_t sel = parameter_pid_profile;

  if (sel == 1) {
    pid_active_kp = parameter_profile1_gain_a;
    pid_active_ki = parameter_profile1_gain_b;
  }
  if (sel == 2) {
    pid_active_kp = parameter_profile2_gain_a;
    pid_active_ki = parameter_profile2_gain_b;
  }
  if (sel == 3) {
    pid_active_kp = parameter_profile3_gain_a;
    pid_active_ki = parameter_profile3_gain_b;
  }
  if (sel == 4) {
    pid_active_kp = parameter_profile4_gain_a;
    pid_active_ki = parameter_profile4_gain_b;
  }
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
  if (frame[1] != 0x03 && frame[1] != 0x06 && frame[1] != 0x10) {
    modbus_send_exception((uint8_t)(frame[1] + 0x80), 0x01);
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
    modbus_send_exception((uint8_t)(frame[1] + 0x80), 0x04);
    return;
  }

  /* 功能码 0x06：写单个保持寄存器（值范围与参数同步在寄存器映射内处理）。 */
  if (frame[1] == 0x06) {
    uint8_t e_hi, e_lo;

    if (frame[2] != 0x10) {
      goto bad_address;
    }
    switch (frame[3]) {
    case 0x01:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 3) {
        goto bad_value;
      }
      parameter_control_mode = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_control_mode;
      break;
    case 0x02:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 6001 || v <= 9) {
        goto bad_value;
      }
      parameter_voltage_range = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_voltage_range >> 8);
      e_lo = (uint8_t)parameter_voltage_range;
      break;
    case 0x03:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 6001 || v <= 9) {
        goto bad_value;
      }
      parameter_current_range = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_current_range >> 8);
      e_lo = (uint8_t)parameter_current_range;
      break;
    case 0x04:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 6001 || v <= 9) {
        goto bad_value;
      }
      parameter_transformer_ratio = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_transformer_ratio >> 8);
      e_lo = (uint8_t)parameter_transformer_ratio;
      break;
    case 0x05:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 6001 || v <= 9) {
        goto bad_value;
      }
      parameter_voltage_limit = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_voltage_limit >> 8);
      e_lo = (uint8_t)parameter_voltage_limit;
      break;
    case 0x06:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 6001 || v <= 9) {
        goto bad_value;
      }
      parameter_current_limit = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_current_limit >> 8);
      e_lo = (uint8_t)parameter_current_limit;
      break;
    case 0x07:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 201) {
        goto bad_value;
      }
      parameter_soft_start_time = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_soft_start_time;
      break;
    case 0x08:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 201) {
        goto bad_value;
      }
      parameter_soft_stop_time = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_soft_stop_time;
      break;
    case 0x09:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 181) {
        goto bad_value;
      }
      parameter_phase_limit = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_phase_limit >> 8);
      e_lo = (uint8_t)parameter_phase_limit;
      break;
    case 0x0a:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 161 || v <= 39) {
        goto bad_value;
      }
      parameter_master_slave_offset = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_master_slave_offset;
      break;
    case 0x0b:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 3) {
        goto bad_value;
      }
      parameter_control_method = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_control_method;
      break;
    case 0x0c:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 2) {
        goto bad_value;
      }
      parameter_start_mode = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_start_mode;
      break;
    case 0x0d:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 6001) {
        goto bad_value;
      }
      parameter_overvoltage_limit = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_overvoltage_limit >> 8);
      e_lo = (uint8_t)parameter_overvoltage_limit;
      break;
    case 0x0e:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 201) {
        goto bad_value;
      }
      parameter_overvoltage_time = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_overvoltage_time;
      break;
    case 0x0f:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 6001) {
        goto bad_value;
      }
      parameter_undervoltage_limit = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_undervoltage_limit >> 8);
      e_lo = (uint8_t)parameter_undervoltage_limit;
      break;
    case 0x10:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 201) {
        goto bad_value;
      }
      parameter_undervoltage_time = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_undervoltage_time;
      break;
    case 0x11:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 6001) {
        goto bad_value;
      }
      parameter_if_overload_limit = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_if_overload_limit >> 8);
      e_lo = (uint8_t)parameter_if_overload_limit;
      break;
    case 0x12:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 201) {
        goto bad_value;
      }
      parameter_if_overload_time = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_if_overload_time;
      break;
    case 0x13:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 6001) {
        goto bad_value;
      }
      parameter_ct_overload_limit = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_ct_overload_limit >> 8);
      e_lo = (uint8_t)parameter_ct_overload_limit;
      break;
    case 0x14:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 201) {
        goto bad_value;
      }
      parameter_ct_overload_time = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_ct_overload_time;
      break;
    case 0x15:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 2) {
        goto bad_value;
      }
      parameter_phase_loss_enable = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_phase_loss_enable;
      break;
    case 0x16:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 61) {
        goto bad_value;
      }
      parameter_phase_balance = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_phase_balance;
      break;
    case 0x17:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v == 0 || v >= 5) {
        goto bad_value;
      }
      parameter_pid_profile = (uint8_t)v;
      reload_active_pid_gains();
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_pid_profile;
      break;
    case 0x18:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v == 0 || v >= 129) {
        goto bad_value;
      }
      parameter_profile4_gain_a = (uint8_t)v;
      reload_active_pid_gains();
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_profile4_gain_a;
      break;
    case 0x19:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v == 0 || v >= 129) {
        goto bad_value;
      }
      parameter_profile4_gain_b = (uint8_t)v;
      reload_active_pid_gains();
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_profile4_gain_b;
      break;
    case 0x1a:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 200 || v <= 1) {
        goto bad_value;
      }
      parameter_phase_calib = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_phase_calib;
      break;
    case 0x1b:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 4501 || v <= 3499) {
        goto bad_value;
      }
      parameter_current_calibration_a = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_current_calibration_a >> 8);
      e_lo = (uint8_t)parameter_current_calibration_a;
      break;
    case 0x1c:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 4501 || v <= 3499) {
        goto bad_value;
      }
      parameter_current_calibration_b = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_current_calibration_b >> 8);
      e_lo = (uint8_t)parameter_current_calibration_b;
      break;
    case 0x1d:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 4501 || v <= 3499) {
        goto bad_value;
      }
      parameter_current_calibration_c = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_current_calibration_c >> 8);
      e_lo = (uint8_t)parameter_current_calibration_c;
      break;
    case 0x21:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v != 0) {
        goto bad_value;
      }
      runtime_current_minute = 0;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = 0;
      break;
    case 0x22:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v != 0) {
        goto bad_value;
      }
      runtime_current_hour = 0;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = 0;
      break;
    case 0x23:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v != 0) {
        goto bad_value;
      }
      parameter_runtime_minutes = 0;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = 0;
      break;
    case 0x24:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v != 0) {
        goto bad_value;
      }
      parameter_runtime_hours = 0;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = 0;
      break;
    case 0x25:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v != 0) {
        goto bad_value;
      }
      output_fault_flags = 0;
      tx[0] = parameter_slave_address;
      tx[1] = 0x06;
      tx[2] = 0x10;
      tx[3] = 0x25;
      tx[4] = 0;
      tx[5] = 0;
      crc = crc16_compute((uint8_t *)tx, 6);
      tx[6] = (uint8_t)crc;
      tx[7] = (uint8_t)(crc >> 8);
      uart3_tx_byte(8);
      for (;;) {
      }

    case 0x26:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v != 0) {
        goto bad_value;
      }
      tx[0] = parameter_slave_address;
      tx[1] = 0x06;
      tx[2] = 0x10;
      tx[3] = 0x26;
      tx[4] = 0;
      tx[5] = 0;
      crc = crc16_compute((uint8_t *)tx, 6);
      tx[6] = (uint8_t)crc;
      tx[7] = (uint8_t)(crc >> 8);
      uart3_tx_byte(8);
      i2c_write_reg(0, 5);
      i2c_write_reg(0, 6);
      for (;;) {
      }

    case 0x27:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 2) {
        goto bad_value;
      }
      run_enable_flag = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)run_enable_flag;
      break;
    case 0x28:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v > 1000) {
        goto bad_value;
      }
      control_source_value = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)control_source_value >> 8);
      e_lo = (uint8_t)control_source_value;
      break;
    case 0x2f:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v == 0 || v >= 248) {
        goto bad_value;
      }
      parameter_slave_address = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_slave_address;
      break;
    case 0x30:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 8) {
        goto bad_value;
      }
      parameter_baud_index = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_baud_index >> 8);
      e_lo = (uint8_t)parameter_baud_index;
      break;
    case 0x31:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 4) {
        goto bad_value;
      }
      parameter_frame_mode = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_frame_mode;
      break;
    case 0x32:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 2) {
        goto bad_value;
      }
      parameter_comm_detection = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_comm_detection;
      break;
    case 0x33:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 4501 || v <= 3499) {
        goto bad_value;
      }
      parameter_current_calibration_a = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_current_calibration_a >> 8);
      e_lo = (uint8_t)parameter_current_calibration_a;
      break;
    case 0x34:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 4501 || v <= 3499) {
        goto bad_value;
      }
      parameter_current_calibration_b = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_current_calibration_b >> 8);
      e_lo = (uint8_t)parameter_current_calibration_b;
      break;
    case 0x35:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 4501 || v <= 3499) {
        goto bad_value;
      }
      parameter_current_calibration_c = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_current_calibration_c >> 8);
      e_lo = (uint8_t)parameter_current_calibration_c;
      break;
    case 0x36:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 4501 || v <= 3499) {
        goto bad_value;
      }
      parameter_field_calibration = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_field_calibration >> 8);
      e_lo = (uint8_t)parameter_field_calibration;
      break;
    case 0x37:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 4501 || v <= 3499) {
        goto bad_value;
      }
      parameter_voltage_calibration = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_voltage_calibration >> 8);
      e_lo = (uint8_t)parameter_voltage_calibration;
      break;
    case 0x38:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 3) {
        goto bad_value;
      }
      parameter_emergency_stop = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_emergency_stop;
      break;
    case 0x39:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 3) {
        goto bad_value;
      }
      parameter_auxiliary_mode = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_auxiliary_mode;
      break;
    case 0x3a:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 2) {
        goto bad_value;
      }
      parameter_feedback_mode = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_feedback_mode;
      break;
    case 0x3b:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 2) {
        goto bad_value;
      }
      parameter_input_mode = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_input_mode;
      break;
    case 0x3c:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 2) {
        goto bad_value;
      }
      parameter_output_phase = (uint8_t)v;
      parameters_sync_to_eeprom();
      e_hi = 0;
      e_lo = (uint8_t)parameter_output_phase;
      break;
    case 0x3d:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 101) {
        goto bad_value;
      }
      parameter_remote_enable = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_remote_enable >> 8);
      e_lo = (uint8_t)parameter_remote_enable;
      break;
    case 0x3e:
      v = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
      modbus_value_cache = v;
      if (v >= 181) {
        goto bad_value;
      }
      parameter_start_phase = v;
      parameters_sync_to_eeprom();
      e_hi = (uint8_t)((uint16_t)parameter_start_phase >> 8);
      e_lo = (uint8_t)parameter_start_phase;
      break;
    default:
      goto bad_address;
    }

    tx[0] = parameter_slave_address;
    tx[1] = 0x06;
    tx[2] = 0x10;
    tx[3] = frame[3];
    tx[4] = e_hi;
    tx[5] = e_lo;
    crc = crc16_compute((uint8_t *)tx, 6);
    tx[6] = (uint8_t)crc;
    tx[7] = (uint8_t)(crc >> 8);
    uart3_tx_byte(8);
    return;
  }

  /* 功能码 0x10：写多个保持寄存器。 */
  if (frame[1] == 0x10) {
    if (frame[2] != 0x10) {
      modbus_send_exception(0x90, 0x02);
      return;
    }
    reg = (uint32_t)frame[3];
    modbus_start_register = reg;
    modbus_register_index = reg - 1;
    if (reg == 0 || reg > 0x3e) {
      modbus_send_exception(0x90, 0x02);
      return;
    }
    cnt = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
    modbus_frame_count = cnt;
    if (cnt == 0 || cnt > 0x3e) {
      modbus_send_exception(0x90, 0x03);
      return;
    }
    modbus_byte_count = (uint32_t)frame[6];
    if (frame[6] != (uint8_t)(cnt << 1)) {
      modbus_send_exception(0x90, 0x03);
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
    tx[1] = 0x10;
    tx[2] = 0x10;
    tx[3] = (uint8_t)reg;
    tx[4] = (uint8_t)(cnt >> 8);
    tx[5] = (uint8_t)(cnt & 0xff);
    crc = crc16_compute((uint8_t *)tx, 6);
    tx[6] = (uint8_t)crc;
    tx[7] = (uint8_t)(crc >> 8);
    uart3_tx_byte(8);
    return;
  }

  if (frame[1] != 0x03) {
    FIO1->CLR = FIO1->CLR | 0x20000000;
    comm_state = 0;
    UART3->IER = UART3->IER | 1;
    return;
  }
  if (frame[2] != 0x10) {
    modbus_send_exception(0x83, 0x02);
    return;
  }
  reg = (uint32_t)frame[3];
  modbus_start_register = reg;
  modbus_register_index = reg - 1;
  if (reg == 0 || reg > 0x3f) {
    modbus_send_exception(0x83, 0x02);
    return;
  }
  cnt = ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
  modbus_register_count = cnt;
  modbus_byte_count = cnt << 1;
  modbus_frame_count = modbus_register_index + cnt;
  if (cnt == 0 || modbus_frame_count > 0x3f) {
    modbus_send_exception(0x83, 0x03);
    return;
  }
  tx[0] = parameter_slave_address;
  tx[1] = 0x03;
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
  modbus_send_exception(0x86, 0x02);
  return;

bad_value:
  modbus_send_exception(0x86, 0x03);
  return;
}
