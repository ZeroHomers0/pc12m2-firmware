/* Modbus 保持寄存器读写描述表实现。 */

#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "protocol/modbus.h"

/* 读写分派表下标 = 协议寄存器地址（MODBUS_REG_*）减 1；
 * 例如协议地址 0x01（CONTROL_MODE）对应下标 0x00。 */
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
  if (idx >= MODBUS_READ_REGISTER_COUNT) {
    return 0;
  }
  switch (idx) {
  case MODBUS_REG_CONTROL_MODE - 1:
    *out_val = (uint32_t)parameter_control_mode;
    break;
  case MODBUS_REG_VOLTAGE_RANGE - 1:
    *out_val = parameter_voltage_range;
    break;
  case MODBUS_REG_CURRENT_RANGE - 1:
    *out_val = parameter_current_range;
    break;
  case MODBUS_REG_TRANSFORMER_RATIO - 1:
    *out_val = parameter_transformer_ratio;
    break;
  case MODBUS_REG_VOLTAGE_LIMIT - 1:
    *out_val = parameter_voltage_limit;
    break;
  case MODBUS_REG_CURRENT_LIMIT - 1:
    *out_val = parameter_current_limit;
    break;
  case MODBUS_REG_SOFT_START_TIME - 1:
    *out_val = (uint32_t)parameter_soft_start_time;
    break;
  case MODBUS_REG_SOFT_STOP_TIME - 1:
    *out_val = (uint32_t)parameter_soft_stop_time;
    break;
  case MODBUS_REG_PHASE_LIMIT - 1:
    *out_val = parameter_phase_limit;
    break;
  case MODBUS_REG_MASTER_SLAVE_OFFSET - 1:
    *out_val = (uint32_t)parameter_master_slave_offset;
    break;
  case MODBUS_REG_CONTROL_METHOD - 1:
    *out_val = (uint32_t)parameter_control_method;
    break;
  case MODBUS_REG_START_MODE - 1:
    *out_val = (uint32_t)parameter_start_mode;
    break;
  case MODBUS_REG_OVERVOLTAGE_LIMIT - 1:
    *out_val = parameter_overvoltage_limit;
    break;
  case MODBUS_REG_OVERVOLTAGE_TIME - 1:
    *out_val = (uint32_t)parameter_overvoltage_time;
    break;
  case MODBUS_REG_UNDERVOLTAGE_LIMIT - 1:
    *out_val = parameter_undervoltage_limit;
    break;
  case MODBUS_REG_UNDERVOLTAGE_TIME - 1:
    *out_val = (uint32_t)parameter_undervoltage_time;
    break;
  case MODBUS_REG_IF_OVERLOAD_LIMIT - 1:
    *out_val = parameter_if_overload_limit;
    break;
  case MODBUS_REG_IF_OVERLOAD_TIME - 1:
    *out_val = (uint32_t)parameter_if_overload_time;
    break;
  case MODBUS_REG_CT_OVERLOAD_LIMIT - 1:
    *out_val = parameter_ct_overload_limit;
    break;
  case MODBUS_REG_CT_OVERLOAD_TIME - 1:
    *out_val = (uint32_t)parameter_ct_overload_time;
    break;
  case MODBUS_REG_PHASE_LOSS_ENABLE - 1:
    *out_val = (uint32_t)parameter_phase_loss_enable;
    break;
  case MODBUS_REG_PHASE_BALANCE - 1:
    *out_val = (uint32_t)parameter_phase_balance;
    break;
  case MODBUS_REG_PID_PROFILE - 1:
    *out_val = (uint32_t)parameter_pid_profile;
    break;
  case MODBUS_REG_PID_PROFILE4_GAIN_A - 1:
    *out_val = (uint32_t)pid_active_kp;
    break;
  case MODBUS_REG_PID_PROFILE4_GAIN_B - 1:
    *out_val = (uint32_t)pid_active_ki;
    break;
  case MODBUS_REG_PHASE_CALIB - 1:
    *out_val = (uint32_t)parameter_phase_calib;
    break;
  case MODBUS_REG_CURRENT_CALIBRATION_A_ALIAS - 1:
  case MODBUS_REG_CURRENT_CALIBRATION_B_ALIAS - 1:
  case MODBUS_REG_CURRENT_CALIBRATION_C_ALIAS - 1:
  case MODBUS_REG_RESERVED_1E - 1:
  case MODBUS_REG_RESERVED_1F - 1:
  case MODBUS_REG_RESERVED_20 - 1:
    *out_val = 0;
    break;
  case MODBUS_REG_RUNTIME_CURRENT_MINUTE - 1:
    *out_val = runtime_current_minute;
    break;
  case MODBUS_REG_RUNTIME_CURRENT_HOUR - 1:
    *out_val = runtime_current_hour;
    break;
  case MODBUS_REG_RUNTIME_TOTAL_MINUTE - 1:
    *out_val = parameter_runtime_minutes;
    break;
  case MODBUS_REG_RUNTIME_TOTAL_HOUR - 1:
    *out_val = parameter_runtime_hours;
    break;
  case MODBUS_REG_OUTPUT_FAULT_FLAGS - 1:
  case MODBUS_REG_CONFIG_MAGIC_CLEAR - 1:
    *out_val = 0;
    break;
  case MODBUS_REG_RUN_STOP_STATE - 1:
    *out_val = (uint32_t)run_enable_flag;
    break;
  case MODBUS_REG_OUTPUT_REFERENCE - 1:
    *out_val = adc_reference_output;
    break;
  case MODBUS_REG_OUTPUT_CURRENT_A - 1:
    *out_val = adc_output_current_a;
    break;
  case MODBUS_REG_OUTPUT_CURRENT_B - 1:
    *out_val = adc_output_current_b;
    break;
  case MODBUS_REG_OUTPUT_CURRENT_C - 1:
    *out_val = adc_output_current_c;
    break;
  case MODBUS_REG_FIELD_OUTPUT - 1:
    *out_val = adc_field_output;
    break;
  case MODBUS_REG_VOLTAGE_OUTPUT - 1:
    *out_val = adc_voltage_output;
    break;
  case MODBUS_REG_AUXILIARY_VALUE - 1:
    *out_val = fault_code;
    break;
  case MODBUS_REG_SLAVE_ADDRESS - 1:
    *out_val = (uint32_t)parameter_slave_address;
    break;
  case MODBUS_REG_BAUD_INDEX - 1:
    *out_val = parameter_baud_index;
    break;
  case MODBUS_REG_FRAME_MODE - 1:
    *out_val = (uint32_t)parameter_frame_mode;
    break;
  case MODBUS_REG_COMMUNICATION_DETECTION - 1:
    *out_val = (uint32_t)parameter_comm_detection;
    break;
  case MODBUS_REG_CURRENT_CALIBRATION_A - 1:
    *out_val = parameter_current_calibration_a;
    break;
  case MODBUS_REG_CURRENT_CALIBRATION_B - 1:
    *out_val = parameter_current_calibration_b;
    break;
  case MODBUS_REG_CURRENT_CALIBRATION_C - 1:
    *out_val = parameter_current_calibration_c;
    break;
  case MODBUS_REG_FIELD_CALIBRATION - 1:
    *out_val = parameter_field_calibration;
    break;
  case MODBUS_REG_VOLTAGE_CALIBRATION - 1:
    *out_val = parameter_voltage_calibration;
    break;
  case MODBUS_REG_EMERGENCY_STOP - 1:
    *out_val = (uint32_t)parameter_emergency_stop;
    break;
  case MODBUS_REG_AUXILIARY_MODE - 1:
    *out_val = (uint32_t)parameter_auxiliary_mode;
    break;
  case MODBUS_REG_FEEDBACK_MODE - 1:
    *out_val = (uint32_t)parameter_feedback_mode;
    break;
  case MODBUS_REG_INPUT_MODE - 1:
    *out_val = (uint32_t)parameter_input_mode;
    break;
  case MODBUS_REG_OUTPUT_PHASE - 1:
    *out_val = (uint32_t)parameter_output_phase;
    break;
  case MODBUS_REG_REMOTE_ENABLE - 1:
    *out_val = parameter_remote_enable;
    break;
  case MODBUS_REG_START_PHASE - 1:
    *out_val = parameter_start_phase;
    break;
  case MODBUS_REG_OUTPUT_DIVISOR - 1:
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
  if ((uint8_t)*reg_ofs >= MODBUS_WRITE_REGISTER_COUNT) {
    return 0;
  }
  switch ((uint8_t)*reg_ofs) {
  case MODBUS_REG_CONTROL_MODE - 1:
    parameter_control_mode = (uint8_t)*src_val;
    break;
  case MODBUS_REG_VOLTAGE_RANGE - 1:
    parameter_voltage_range = *src_val;
    break;
  case MODBUS_REG_CURRENT_RANGE - 1:
    parameter_current_range = *src_val;
    break;
  case MODBUS_REG_TRANSFORMER_RATIO - 1:
    parameter_transformer_ratio = *src_val;
    break;
  case MODBUS_REG_VOLTAGE_LIMIT - 1:
    parameter_voltage_limit = *src_val;
    break;
  case MODBUS_REG_CURRENT_LIMIT - 1:
    parameter_current_limit = *src_val;
    break;
  case MODBUS_REG_SOFT_START_TIME - 1:
    parameter_soft_start_time = (uint8_t)*src_val;
    break;
  case MODBUS_REG_SOFT_STOP_TIME - 1:
    parameter_soft_stop_time = (uint8_t)*src_val;
    break;
  case MODBUS_REG_PHASE_LIMIT - 1:
    parameter_phase_limit = *src_val;
    break;
  case MODBUS_REG_MASTER_SLAVE_OFFSET - 1:
    parameter_master_slave_offset = (uint8_t)*src_val;
    break;
  case MODBUS_REG_CONTROL_METHOD - 1:
    parameter_control_method = (uint8_t)*src_val;
    break;
  case MODBUS_REG_START_MODE - 1:
    parameter_start_mode = (uint8_t)*src_val;
    break;
  case MODBUS_REG_OVERVOLTAGE_LIMIT - 1:
    parameter_overvoltage_limit = *src_val;
    break;
  case MODBUS_REG_OVERVOLTAGE_TIME - 1:
    parameter_overvoltage_time = (uint8_t)*src_val;
    break;
  case MODBUS_REG_UNDERVOLTAGE_LIMIT - 1:
    parameter_undervoltage_limit = *src_val;
    break;
  case MODBUS_REG_UNDERVOLTAGE_TIME - 1:
    parameter_undervoltage_time = (uint8_t)*src_val;
    break;
  case MODBUS_REG_IF_OVERLOAD_LIMIT - 1:
    parameter_if_overload_limit = *src_val;
    break;
  case MODBUS_REG_IF_OVERLOAD_TIME - 1:
    parameter_if_overload_time = (uint8_t)*src_val;
    break;
  case MODBUS_REG_CT_OVERLOAD_LIMIT - 1:
    parameter_ct_overload_limit = *src_val;
    break;
  case MODBUS_REG_CT_OVERLOAD_TIME - 1:
    parameter_ct_overload_time = (uint8_t)*src_val;
    break;
  case MODBUS_REG_PHASE_LOSS_ENABLE - 1:
    parameter_phase_loss_enable = (uint8_t)*src_val;
    break;
  case MODBUS_REG_PHASE_BALANCE - 1:
    parameter_phase_balance = (uint8_t)*src_val;
    break;
  case MODBUS_REG_PID_PROFILE - 1:
    parameter_pid_profile = (uint8_t)*src_val;
    break;
  case MODBUS_REG_PID_PROFILE4_GAIN_A - 1:
    parameter_profile4_gain_a = (uint8_t)*src_val;
    break;
  case MODBUS_REG_PID_PROFILE4_GAIN_B - 1:
    parameter_profile4_gain_b = (uint8_t)*src_val;
    break;
  case MODBUS_REG_PHASE_CALIB - 1:
    parameter_phase_calib = (uint8_t)*src_val;
    break;
  case MODBUS_REG_CURRENT_CALIBRATION_A_ALIAS - 1:
  case MODBUS_REG_CURRENT_CALIBRATION_B_ALIAS - 1:
  case MODBUS_REG_CURRENT_CALIBRATION_C_ALIAS - 1:
  case MODBUS_REG_RESERVED_1E - 1:
  case MODBUS_REG_RESERVED_1F - 1:
  case MODBUS_REG_RESERVED_20 - 1:
  case MODBUS_REG_OUTPUT_FAULT_FLAGS - 1:
  case MODBUS_REG_CONFIG_MAGIC_CLEAR - 1:
  case MODBUS_REG_OUTPUT_CURRENT_A - 1:
  case MODBUS_REG_OUTPUT_CURRENT_B - 1:
  case MODBUS_REG_OUTPUT_CURRENT_C - 1:
  case MODBUS_REG_FIELD_OUTPUT - 1:
  case MODBUS_REG_VOLTAGE_OUTPUT - 1:
  case MODBUS_REG_AUXILIARY_VALUE - 1:
    modbus_scratch = *src_val;
    break;
  case MODBUS_REG_RUNTIME_CURRENT_MINUTE - 1:
    runtime_current_minute = *src_val;
    break;
  case MODBUS_REG_RUNTIME_CURRENT_HOUR - 1:
    runtime_current_hour = *src_val;
    break;
  case MODBUS_REG_RUNTIME_TOTAL_MINUTE - 1:
    parameter_runtime_minutes = *src_val;
    break;
  case MODBUS_REG_RUNTIME_TOTAL_HOUR - 1:
    parameter_runtime_hours = *src_val;
    break;
  case MODBUS_REG_RUN_STOP_STATE - 1:
    run_enable_flag = (uint8_t)*src_val;
    break;
  case MODBUS_REG_OUTPUT_REFERENCE - 1:
    adc_reference_output = *src_val;
    break;
  case MODBUS_REG_SLAVE_ADDRESS - 1:
    parameter_slave_address = (uint8_t)*src_val;
    break;
  case MODBUS_REG_BAUD_INDEX - 1:
    parameter_baud_index = *src_val;
    break;
  case MODBUS_REG_FRAME_MODE - 1:
    parameter_frame_mode = (uint8_t)*src_val;
    break;
  case MODBUS_REG_COMMUNICATION_DETECTION - 1:
    parameter_comm_detection = (uint8_t)*src_val;
    break;
  case MODBUS_REG_CURRENT_CALIBRATION_A - 1:
    parameter_current_calibration_a = *src_val;
    break;
  case MODBUS_REG_CURRENT_CALIBRATION_B - 1:
    parameter_current_calibration_b = *src_val;
    break;
  case MODBUS_REG_CURRENT_CALIBRATION_C - 1:
    parameter_current_calibration_c = *src_val;
    break;
  case MODBUS_REG_FIELD_CALIBRATION - 1:
    parameter_field_calibration = *src_val;
    break;
  case MODBUS_REG_VOLTAGE_CALIBRATION - 1:
    parameter_voltage_calibration = *src_val;
    break;
  case MODBUS_REG_EMERGENCY_STOP - 1:
    parameter_emergency_stop = (uint8_t)*src_val;
    break;
  case MODBUS_REG_AUXILIARY_MODE - 1:
    parameter_auxiliary_mode = (uint8_t)*src_val;
    break;
  case MODBUS_REG_FEEDBACK_MODE - 1:
    parameter_feedback_mode = (uint8_t)*src_val;
    break;
  case MODBUS_REG_INPUT_MODE - 1:
    parameter_input_mode = (uint8_t)*src_val;
    break;
  case MODBUS_REG_OUTPUT_PHASE - 1:
    parameter_output_phase = (uint8_t)*src_val;
    break;
  case MODBUS_REG_REMOTE_ENABLE - 1:
    parameter_remote_enable = *src_val;
    break;
  case MODBUS_REG_START_PHASE - 1:
    parameter_start_phase = *src_val;
    break;
  default:
    break;
  }
  return 0;
}
