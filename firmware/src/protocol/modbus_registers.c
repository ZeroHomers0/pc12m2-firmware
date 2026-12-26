/* Modbus 保持寄存器读写描述表实现。 */

#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "protocol/modbus.h"

uint32_t modbus_read_register(volatile uint32_t *out_val, uint32_t reg_addr) {
  uint8_t sel;
  uint8_t idx;

  modbus_register_index = reg_addr & 0xfff;

  sel = parameter_pid_profile;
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
  idx = (uint8_t)modbus_register_index;
  if (idx >= 0x3f) {
    return 0;
  }
  switch (idx) {
  case 0x00:
    *out_val = (uint32_t)parameter_control_mode;
    break;
  case 0x01:
    *out_val = parameter_voltage_range;
    break;
  case 0x02:
    *out_val = parameter_current_range;
    break;
  case 0x03:
    *out_val = parameter_transformer_ratio;
    break;
  case 0x04:
    *out_val = parameter_voltage_limit;
    break;
  case 0x05:
    *out_val = parameter_current_limit;
    break;
  case 0x06:
    *out_val = (uint32_t)parameter_soft_start_time;
    break;
  case 0x07:
    *out_val = (uint32_t)parameter_soft_stop_time;
    break;
  case 0x08:
    *out_val = parameter_phase_limit;
    break;
  case 0x09:
    *out_val = (uint32_t)parameter_master_slave_offset;
    break;
  case 0x0a:
    *out_val = (uint32_t)parameter_control_method;
    break;
  case 0x0b:
    *out_val = (uint32_t)parameter_start_mode;
    break;
  case 0x0c:
    *out_val = parameter_overvoltage_limit;
    break;
  case 0x0d:
    *out_val = (uint32_t)parameter_overvoltage_time;
    break;
  case 0x0e:
    *out_val = parameter_undervoltage_limit;
    break;
  case 0x0f:
    *out_val = (uint32_t)parameter_undervoltage_time;
    break;
  case 0x10:
    *out_val = parameter_if_overload_limit;
    break;
  case 0x11:
    *out_val = (uint32_t)parameter_if_overload_time;
    break;
  case 0x12:
    *out_val = parameter_ct_overload_limit;
    break;
  case 0x13:
    *out_val = (uint32_t)parameter_ct_overload_time;
    break;
  case 0x14:
    *out_val = (uint32_t)parameter_phase_loss_enable;
    break;
  case 0x15:
    *out_val = (uint32_t)parameter_phase_balance;
    break;
  case 0x16:
    *out_val = (uint32_t)parameter_pid_profile;
    break;
  case 0x17:
    *out_val = (uint32_t)pid_active_kp;
    break;
  case 0x18:
    *out_val = (uint32_t)pid_active_ki;
    break;
  case 0x19:
    *out_val = (uint32_t)parameter_phase_calib;
    break;
  case 0x1a:
  case 0x1b:
  case 0x1c:
  case 0x1d:
  case 0x1e:
  case 0x1f:
    *out_val = 0;
    break;
  case 0x20:
    *out_val = runtime_current_minute;
    break;
  case 0x21:
    *out_val = runtime_current_hour;
    break;
  case 0x22:
    *out_val = parameter_runtime_minutes;
    break;
  case 0x23:
    *out_val = parameter_runtime_hours;
    break;
  case 0x24:
  case 0x25:
    *out_val = 0;
    break;
  case 0x26:
    *out_val = (uint32_t)run_enable_flag;
    break;
  case 0x27:
    *out_val = adc_reference_output;
    break;
  case 0x28:
    *out_val = adc_output_current_a;
    break;
  case 0x29:
    *out_val = adc_output_current_b;
    break;
  case 0x2a:
    *out_val = adc_output_current_c;
    break;
  case 0x2b:
    *out_val = adc_field_output;
    break;
  case 0x2c:
    *out_val = adc_voltage_output;
    break;
  case 0x2d:
    *out_val = fault_code;
    break;
  case 0x2e:
    *out_val = (uint32_t)parameter_slave_address;
    break;
  case 0x2f:
    *out_val = parameter_baud_index;
    break;
  case 0x30:
    *out_val = (uint32_t)parameter_frame_mode;
    break;
  case 0x31:
    *out_val = (uint32_t)parameter_comm_detection;
    break;
  case 0x32:
    *out_val = parameter_current_calibration_a;
    break;
  case 0x33:
    *out_val = parameter_current_calibration_b;
    break;
  case 0x34:
    *out_val = parameter_current_calibration_c;
    break;
  case 0x35:
    *out_val = parameter_field_calibration;
    break;
  case 0x36:
    *out_val = parameter_voltage_calibration;
    break;
  case 0x37:
    *out_val = (uint32_t)parameter_emergency_stop;
    break;
  case 0x38:
    *out_val = (uint32_t)parameter_auxiliary_mode;
    break;
  case 0x39:
    *out_val = (uint32_t)parameter_feedback_mode;
    break;
  case 0x3a:
    *out_val = (uint32_t)parameter_input_mode;
    break;
  case 0x3b:
    *out_val = (uint32_t)parameter_output_phase;
    break;
  case 0x3c:
    *out_val = parameter_remote_enable;
    break;
  case 0x3d:
    *out_val = parameter_start_phase;
    break;
  case 0x3e:
    *out_val = output_divisor;
    break;
  default:
    break;
  }
  return 0;
}

uint32_t modbus_write_registers(volatile uint32_t *src_val, uint32_t reg_idx) {
  volatile uint32_t *reg_ofs;

  reg_ofs = &modbus_register_index;
  modbus_register_index = reg_idx & 0xfff;
  if ((uint8_t)*reg_ofs >= 0x3e) {
    return 0;
  }
  switch ((uint8_t)*reg_ofs) {
  case 0x00:
    parameter_control_mode = (uint8_t)*src_val;
    break;
  case 0x01:
    parameter_voltage_range = *src_val;
    break;
  case 0x02:
    parameter_current_range = *src_val;
    break;
  case 0x03:
    parameter_transformer_ratio = *src_val;
    break;
  case 0x04:
    parameter_voltage_limit = *src_val;
    break;
  case 0x05:
    parameter_current_limit = *src_val;
    break;
  case 0x06:
    parameter_soft_start_time = (uint8_t)*src_val;
    break;
  case 0x07:
    parameter_soft_stop_time = (uint8_t)*src_val;
    break;
  case 0x08:
    parameter_phase_limit = *src_val;
    break;
  case 0x09:
    parameter_master_slave_offset = (uint8_t)*src_val;
    break;
  case 0x0a:
    parameter_control_method = (uint8_t)*src_val;
    break;
  case 0x0b:
    parameter_start_mode = (uint8_t)*src_val;
    break;
  case 0x0c:
    parameter_overvoltage_limit = *src_val;
    break;
  case 0x0d:
    parameter_overvoltage_time = (uint8_t)*src_val;
    break;
  case 0x0e:
    parameter_undervoltage_limit = *src_val;
    break;
  case 0x0f:
    parameter_undervoltage_time = (uint8_t)*src_val;
    break;
  case 0x10:
    parameter_if_overload_limit = *src_val;
    break;
  case 0x11:
    parameter_if_overload_time = (uint8_t)*src_val;
    break;
  case 0x12:
    parameter_ct_overload_limit = *src_val;
    break;
  case 0x13:
    parameter_ct_overload_time = (uint8_t)*src_val;
    break;
  case 0x14:
    parameter_phase_loss_enable = (uint8_t)*src_val;
    break;
  case 0x15:
    parameter_phase_balance = (uint8_t)*src_val;
    break;
  case 0x16:
    parameter_pid_profile = (uint8_t)*src_val;
    break;
  case 0x17:
    parameter_profile4_gain_a = (uint8_t)*src_val;
    break;
  case 0x18:
    parameter_profile4_gain_b = (uint8_t)*src_val;
    break;
  case 0x19:
    parameter_phase_calib = (uint8_t)*src_val;
    break;
  case 0x1a:
  case 0x1b:
  case 0x1c:
  case 0x1d:
  case 0x1e:
  case 0x1f:
  case 0x24:
  case 0x25:
  case 0x28:
  case 0x29:
  case 0x2a:
  case 0x2b:
  case 0x2c:
  case 0x2d:
    modbus_scratch = *src_val;
    break;
  case 0x20:
    runtime_current_minute = *src_val;
    break;
  case 0x21:
    runtime_current_hour = *src_val;
    break;
  case 0x22:
    parameter_runtime_minutes = *src_val;
    break;
  case 0x23:
    parameter_runtime_hours = *src_val;
    break;
  case 0x26:
    run_enable_flag = (uint8_t)*src_val;
    break;
  case 0x27:
    adc_reference_output = *src_val;
    break;
  case 0x2e:
    parameter_slave_address = (uint8_t)*src_val;
    break;
  case 0x2f:
    parameter_baud_index = *src_val;
    break;
  case 0x30:
    parameter_frame_mode = (uint8_t)*src_val;
    break;
  case 0x31:
    parameter_comm_detection = (uint8_t)*src_val;
    break;
  case 0x32:
    parameter_current_calibration_a = *src_val;
    break;
  case 0x33:
    parameter_current_calibration_b = *src_val;
    break;
  case 0x34:
    parameter_current_calibration_c = *src_val;
    break;
  case 0x35:
    parameter_field_calibration = *src_val;
    break;
  case 0x36:
    parameter_voltage_calibration = *src_val;
    break;
  case 0x37:
    parameter_emergency_stop = (uint8_t)*src_val;
    break;
  case 0x38:
    parameter_auxiliary_mode = (uint8_t)*src_val;
    break;
  case 0x39:
    parameter_feedback_mode = (uint8_t)*src_val;
    break;
  case 0x3a:
    parameter_input_mode = (uint8_t)*src_val;
    break;
  case 0x3b:
    parameter_output_phase = (uint8_t)*src_val;
    break;
  case 0x3c:
    parameter_remote_enable = *src_val;
    break;
  case 0x3d:
    parameter_start_phase = *src_val;
    break;
  default:
    break;
  }
  return 0;
}
