/* 参数系统：EEPROM 双银行加载、默认值回写与活动参数同步。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "drivers/i2c.h"
#include "app/parameters.h"

/* 上电加载双银行参数。银行 A 以 magic 'U' 校验，银行 B 以 magic 'f' 校验；
 * 校验通过时读入影子区，否则把影子区默认值整组写回并写入 magic。
 * 随后把 bank A 参数、保护参数与通讯参数从影子区拷贝到活动区。 */
void parameters_load_config(void) {
  uint8_t rd_hi;
  uint8_t rd_lo;

  rd_lo = 0;
  rd_hi = 0;
  i2c_read_reg(&rd_lo, EEPROM_REG_BANK_A_MAGIC_FIRST);
  i2c_read_reg(&rd_hi, EEPROM_REG_BANK_A_MAGIC_SECOND);
  if (((char)rd_lo == EEPROM_MAGIC_BANK_A) || ((char)rd_hi == EEPROM_MAGIC_BANK_A)) {

    i2c_read_reg(&rd_lo, EEPROM_REG_CONTROL_MODE);
    eeprom_shadow_control_mode = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_TRANSFORMER_RATIO);
    i2c_read_reg(&rd_hi, EEPROM_REG_TRANSFORMER_RATIO + 1);
    eeprom_shadow_transformer_ratio = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_CURRENT_LIMIT);
    i2c_read_reg(&rd_hi, EEPROM_REG_CURRENT_LIMIT + 1);
    eeprom_shadow_current_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_SOFT_START_TIME);
    eeprom_shadow_soft_start_time = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_VOLTAGE_LIMIT);
    i2c_read_reg(&rd_hi, EEPROM_REG_VOLTAGE_LIMIT + 1);
    eeprom_shadow_voltage_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_SOFT_STOP_TIME);
    eeprom_shadow_soft_stop_time = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PHASE_LIMIT);
    i2c_read_reg(&rd_hi, EEPROM_REG_PHASE_LIMIT + 1);
    eeprom_shadow_phase_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_MASTER_SLAVE_OFFSET);
    eeprom_shadow_master_slave_offset = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_CURRENT_RANGE);
    i2c_read_reg(&rd_hi, EEPROM_REG_CURRENT_RANGE + 1);
    eeprom_shadow_current_range = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_VOLTAGE_RANGE);
    i2c_read_reg(&rd_hi, EEPROM_REG_VOLTAGE_RANGE + 1);
    eeprom_shadow_voltage_range = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_CONTROL_METHOD);
    eeprom_shadow_control_method = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_START_MODE);
    eeprom_shadow_start_mode = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PHASE_CALIB);
    eeprom_shadow_phase_calib = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_EDIT_VALUE);
    i2c_read_reg(&rd_hi, EEPROM_REG_EDIT_VALUE + 1);
    eeprom_shadow_edit_value = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_OVERVOLTAGE_LIMIT);
    i2c_read_reg(&rd_hi, EEPROM_REG_OVERVOLTAGE_LIMIT + 1);
    eeprom_shadow_overvoltage_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_OVERVOLTAGE_TIME);
    eeprom_shadow_overvoltage_time = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_UNDERVOLTAGE_LIMIT);
    i2c_read_reg(&rd_hi, EEPROM_REG_UNDERVOLTAGE_LIMIT + 1);
    eeprom_shadow_undervoltage_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_UNDERVOLTAGE_TIME);
    eeprom_shadow_undervoltage_time = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_IF_OVERLOAD_LIMIT);
    i2c_read_reg(&rd_hi, EEPROM_REG_IF_OVERLOAD_LIMIT + 1);
    eeprom_shadow_if_overload_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_IF_OVERLOAD_TIME);
    eeprom_shadow_if_overload_time = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_CT_OVERLOAD_LIMIT);
    i2c_read_reg(&rd_hi, EEPROM_REG_CT_OVERLOAD_LIMIT + 1);
    eeprom_shadow_ct_overload_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_CT_OVERLOAD_TIME);
    eeprom_shadow_ct_overload_time = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PHASE_LOSS_ENABLE);
    eeprom_shadow_phase_loss_enable = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PHASE_BALANCE);
    eeprom_shadow_phase_balance = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PID_PROFILE);
    eeprom_shadow_pid_profile = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PROFILE1_GAIN_A);
    eeprom_shadow_profile1_gain_a = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PROFILE1_GAIN_B);
    eeprom_shadow_profile1_gain_b = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PROFILE2_GAIN_A);
    eeprom_shadow_profile2_gain_a = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PROFILE2_GAIN_B);
    eeprom_shadow_profile2_gain_b = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PROFILE3_GAIN_A);
    eeprom_shadow_profile3_gain_a = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PROFILE3_GAIN_B);
    eeprom_shadow_profile3_gain_b = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PROFILE4_GAIN_A);
    eeprom_shadow_profile4_gain_a = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_PROFILE4_GAIN_B);
    eeprom_shadow_profile4_gain_b = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_CLOSED_LOOP_THRESHOLD_UPPER);
    eeprom_shadow_closed_loop_upper = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_CLOSED_LOOP_THRESHOLD_LOWER);
    eeprom_shadow_closed_loop_lower = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_CLOSED_LOOP_GAIN_HIGH);
    eeprom_shadow_closed_loop_gain_high = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_CLOSED_LOOP_GAIN_MID);
    eeprom_shadow_closed_loop_gain_mid = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_CLOSED_LOOP_GAIN_LOW);
    eeprom_shadow_closed_loop_gain_low = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_COMMUNICATION_SLAVE_ADDRESS);
    eeprom_shadow_slave_address = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_COMMUNICATION_BAUD_INDEX);
    i2c_read_reg(&rd_hi, EEPROM_REG_COMMUNICATION_BAUD_INDEX + 1);
    eeprom_shadow_baud_index = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_COMMUNICATION_FRAME_MODE);
    eeprom_shadow_frame_mode = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_COMMUNICATION_DETECTION);
    eeprom_shadow_comm_detection = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_RUNTIME_HOURS);
    i2c_read_reg(&rd_hi, EEPROM_REG_RUNTIME_HOURS + 1);
    eeprom_shadow_runtime_hours = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_RUNTIME_MINUTES);
    i2c_read_reg(&rd_hi, EEPROM_REG_RUNTIME_MINUTES + 1);
    eeprom_shadow_runtime_minutes = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
  } else {

    i2c_write_reg((char)eeprom_shadow_control_mode, EEPROM_REG_CONTROL_MODE);
    i2c_write_reg(eeprom_shadow_transformer_ratio >> 8, EEPROM_REG_TRANSFORMER_RATIO);
    i2c_write_reg((char)eeprom_shadow_transformer_ratio, EEPROM_REG_TRANSFORMER_RATIO + 1);
    i2c_write_reg(eeprom_shadow_current_limit >> 8, EEPROM_REG_CURRENT_LIMIT);
    i2c_write_reg((char)eeprom_shadow_current_limit, EEPROM_REG_CURRENT_LIMIT + 1);
    i2c_write_reg((char)eeprom_shadow_soft_start_time, EEPROM_REG_SOFT_START_TIME);
    i2c_write_reg(eeprom_shadow_voltage_limit >> 8, EEPROM_REG_VOLTAGE_LIMIT);
    i2c_write_reg((char)eeprom_shadow_voltage_limit, EEPROM_REG_VOLTAGE_LIMIT + 1);
    i2c_write_reg((char)eeprom_shadow_soft_stop_time, EEPROM_REG_SOFT_STOP_TIME);
    i2c_write_reg(eeprom_shadow_phase_limit >> 8, EEPROM_REG_PHASE_LIMIT);
    i2c_write_reg((char)eeprom_shadow_phase_limit, EEPROM_REG_PHASE_LIMIT + 1);
    i2c_write_reg((char)eeprom_shadow_master_slave_offset, EEPROM_REG_MASTER_SLAVE_OFFSET);
    i2c_write_reg(eeprom_shadow_current_range >> 8, EEPROM_REG_CURRENT_RANGE);
    i2c_write_reg((char)eeprom_shadow_current_range, EEPROM_REG_CURRENT_RANGE + 1);
    i2c_write_reg(eeprom_shadow_voltage_range >> 8, EEPROM_REG_VOLTAGE_RANGE);
    i2c_write_reg((char)eeprom_shadow_voltage_range, EEPROM_REG_VOLTAGE_RANGE + 1);
    i2c_write_reg((char)eeprom_shadow_control_method, EEPROM_REG_CONTROL_METHOD);
    i2c_write_reg((char)eeprom_shadow_start_mode, EEPROM_REG_START_MODE);
    i2c_write_reg((char)eeprom_shadow_phase_calib, EEPROM_REG_PHASE_CALIB);
    i2c_write_reg(eeprom_shadow_edit_value >> 8, EEPROM_REG_EDIT_VALUE);
    i2c_write_reg((char)eeprom_shadow_edit_value, EEPROM_REG_EDIT_VALUE + 1);
    i2c_write_reg(eeprom_shadow_overvoltage_limit >> 8, EEPROM_REG_OVERVOLTAGE_LIMIT);
    i2c_write_reg((char)eeprom_shadow_overvoltage_limit, EEPROM_REG_OVERVOLTAGE_LIMIT + 1);
    i2c_write_reg((char)eeprom_shadow_overvoltage_time, EEPROM_REG_OVERVOLTAGE_TIME);
    i2c_write_reg(eeprom_shadow_undervoltage_limit >> 8, EEPROM_REG_UNDERVOLTAGE_LIMIT);
    i2c_write_reg((char)eeprom_shadow_undervoltage_limit, EEPROM_REG_UNDERVOLTAGE_LIMIT + 1);
    i2c_write_reg((char)eeprom_shadow_undervoltage_time, EEPROM_REG_UNDERVOLTAGE_TIME);
    i2c_write_reg(eeprom_shadow_if_overload_limit >> 8, EEPROM_REG_IF_OVERLOAD_LIMIT);
    i2c_write_reg((char)eeprom_shadow_if_overload_limit, EEPROM_REG_IF_OVERLOAD_LIMIT + 1);
    i2c_write_reg((char)eeprom_shadow_if_overload_time, EEPROM_REG_IF_OVERLOAD_TIME);
    i2c_write_reg(eeprom_shadow_ct_overload_limit >> 8, EEPROM_REG_CT_OVERLOAD_LIMIT);
    i2c_write_reg((char)eeprom_shadow_ct_overload_limit, EEPROM_REG_CT_OVERLOAD_LIMIT + 1);
    i2c_write_reg((char)eeprom_shadow_ct_overload_time, EEPROM_REG_CT_OVERLOAD_TIME);
    i2c_write_reg((char)eeprom_shadow_phase_loss_enable, EEPROM_REG_PHASE_LOSS_ENABLE);
    i2c_write_reg((char)eeprom_shadow_phase_balance, EEPROM_REG_PHASE_BALANCE);
    i2c_write_reg((char)eeprom_shadow_pid_profile, EEPROM_REG_PID_PROFILE);
    i2c_write_reg((char)eeprom_shadow_profile1_gain_a, EEPROM_REG_PROFILE1_GAIN_A);
    i2c_write_reg((char)eeprom_shadow_profile1_gain_b, EEPROM_REG_PROFILE1_GAIN_B);
    i2c_write_reg((char)eeprom_shadow_profile2_gain_a, EEPROM_REG_PROFILE2_GAIN_A);
    i2c_write_reg((char)eeprom_shadow_profile2_gain_b, EEPROM_REG_PROFILE2_GAIN_B);
    i2c_write_reg((char)eeprom_shadow_profile3_gain_a, EEPROM_REG_PROFILE3_GAIN_A);
    i2c_write_reg((char)eeprom_shadow_profile3_gain_b, EEPROM_REG_PROFILE3_GAIN_B);
    i2c_write_reg((char)eeprom_shadow_profile4_gain_a, EEPROM_REG_PROFILE4_GAIN_A);
    i2c_write_reg((char)eeprom_shadow_profile4_gain_b, EEPROM_REG_PROFILE4_GAIN_B);
    i2c_write_reg((char)eeprom_shadow_closed_loop_upper, EEPROM_REG_CLOSED_LOOP_THRESHOLD_UPPER);
    i2c_write_reg((char)eeprom_shadow_closed_loop_lower, EEPROM_REG_CLOSED_LOOP_THRESHOLD_LOWER);
    i2c_write_reg((char)eeprom_shadow_closed_loop_gain_high, EEPROM_REG_CLOSED_LOOP_GAIN_HIGH);
    i2c_write_reg((char)eeprom_shadow_closed_loop_gain_mid, EEPROM_REG_CLOSED_LOOP_GAIN_MID);
    i2c_write_reg((char)eeprom_shadow_closed_loop_gain_low, EEPROM_REG_CLOSED_LOOP_GAIN_LOW);
    i2c_write_reg((char)eeprom_shadow_slave_address, EEPROM_REG_COMMUNICATION_SLAVE_ADDRESS);
    i2c_write_reg(eeprom_shadow_baud_index >> 8, EEPROM_REG_COMMUNICATION_BAUD_INDEX);
    i2c_write_reg((char)eeprom_shadow_baud_index, EEPROM_REG_COMMUNICATION_BAUD_INDEX + 1);
    i2c_write_reg((char)eeprom_shadow_frame_mode, EEPROM_REG_COMMUNICATION_FRAME_MODE);
    i2c_write_reg((char)eeprom_shadow_comm_detection, EEPROM_REG_COMMUNICATION_DETECTION);
    i2c_write_reg(eeprom_shadow_runtime_hours >> 8, EEPROM_REG_RUNTIME_HOURS);
    i2c_write_reg((char)eeprom_shadow_runtime_hours, EEPROM_REG_RUNTIME_HOURS + 1);
    i2c_write_reg(eeprom_shadow_runtime_minutes >> 8, EEPROM_REG_RUNTIME_MINUTES);
    i2c_write_reg((char)eeprom_shadow_runtime_minutes, EEPROM_REG_RUNTIME_MINUTES + 1);
    i2c_write_reg(EEPROM_MAGIC_BANK_A, EEPROM_REG_BANK_A_MAGIC_FIRST);
    i2c_write_reg(EEPROM_MAGIC_BANK_A, EEPROM_REG_BANK_A_MAGIC_SECOND);
  }
  i2c_read_reg(&rd_lo, EEPROM_REG_BANK_B_MAGIC_FIRST);
  i2c_read_reg(&rd_hi, EEPROM_REG_BANK_B_MAGIC_SECOND);
  if (((char)rd_lo == EEPROM_MAGIC_BANK_B) || ((char)rd_hi == EEPROM_MAGIC_BANK_B)) {

    i2c_read_reg(&rd_lo, EEPROM_REG_EMERGENCY_STOP);
    eeprom_shadow_emergency_stop = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_FEEDBACK_MODE);
    eeprom_shadow_feedback_mode = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_INPUT_MODE);
    eeprom_shadow_input_mode = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_AUXILIARY_MODE);
    eeprom_shadow_auxiliary_mode = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_OUTPUT_PHASE);
    eeprom_shadow_output_phase = rd_lo;
    i2c_read_reg(&rd_lo, EEPROM_REG_REMOTE_ENABLE);
    i2c_read_reg(&rd_hi, EEPROM_REG_REMOTE_ENABLE + 1);
    eeprom_shadow_remote_enable = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_START_PHASE);
    i2c_read_reg(&rd_hi, EEPROM_REG_START_PHASE + 1);
    eeprom_shadow_start_phase = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_FREQUENCY_ADJUST);
    i2c_read_reg(&rd_hi, EEPROM_REG_FREQUENCY_ADJUST + 1);
    eeprom_shadow_frequency_adjust = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_CURRENT_CALIBRATION_A);
    i2c_read_reg(&rd_hi, EEPROM_REG_CURRENT_CALIBRATION_A + 1);
    eeprom_shadow_current_calibration_a = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_CURRENT_CALIBRATION_B);
    i2c_read_reg(&rd_hi, EEPROM_REG_CURRENT_CALIBRATION_B + 1);
    eeprom_shadow_current_calibration_b = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_CURRENT_CALIBRATION_C);
    i2c_read_reg(&rd_hi, EEPROM_REG_CURRENT_CALIBRATION_C + 1);
    eeprom_shadow_current_calibration_c = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_FIELD_CALIBRATION);
    i2c_read_reg(&rd_hi, EEPROM_REG_FIELD_CALIBRATION + 1);
    eeprom_shadow_field_calibration = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, EEPROM_REG_VOLTAGE_CALIBRATION);
    i2c_read_reg(&rd_hi, EEPROM_REG_VOLTAGE_CALIBRATION + 1);
    eeprom_shadow_voltage_calibration = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
  } else {

    i2c_write_reg((char)eeprom_shadow_emergency_stop, EEPROM_REG_EMERGENCY_STOP);
    i2c_write_reg((char)eeprom_shadow_feedback_mode, EEPROM_REG_FEEDBACK_MODE);
    i2c_write_reg((char)eeprom_shadow_input_mode, EEPROM_REG_INPUT_MODE);
    i2c_write_reg((char)eeprom_shadow_auxiliary_mode, EEPROM_REG_AUXILIARY_MODE);
    i2c_write_reg((char)eeprom_shadow_output_phase, EEPROM_REG_OUTPUT_PHASE);
    i2c_write_reg(eeprom_shadow_remote_enable >> 8, EEPROM_REG_REMOTE_ENABLE);
    i2c_write_reg((char)eeprom_shadow_remote_enable, EEPROM_REG_REMOTE_ENABLE + 1);
    i2c_write_reg(eeprom_shadow_start_phase >> 8, EEPROM_REG_START_PHASE);
    i2c_write_reg((char)eeprom_shadow_start_phase, EEPROM_REG_START_PHASE + 1);
    i2c_write_reg(eeprom_shadow_frequency_adjust >> 8, EEPROM_REG_FREQUENCY_ADJUST);
    i2c_write_reg((char)eeprom_shadow_frequency_adjust, EEPROM_REG_FREQUENCY_ADJUST + 1);
    i2c_write_reg(eeprom_shadow_current_calibration_a >> 8, EEPROM_REG_CURRENT_CALIBRATION_A);
    i2c_write_reg((char)eeprom_shadow_current_calibration_a, EEPROM_REG_CURRENT_CALIBRATION_A + 1);
    i2c_write_reg(eeprom_shadow_current_calibration_b >> 8, EEPROM_REG_CURRENT_CALIBRATION_B);
    i2c_write_reg((char)eeprom_shadow_current_calibration_b, EEPROM_REG_CURRENT_CALIBRATION_B + 1);
    i2c_write_reg(eeprom_shadow_current_calibration_c >> 8, EEPROM_REG_CURRENT_CALIBRATION_C);
    i2c_write_reg((char)eeprom_shadow_current_calibration_c, EEPROM_REG_CURRENT_CALIBRATION_C + 1);
    i2c_write_reg(eeprom_shadow_field_calibration >> 8, EEPROM_REG_FIELD_CALIBRATION);
    i2c_write_reg((char)eeprom_shadow_field_calibration, EEPROM_REG_FIELD_CALIBRATION + 1);
    i2c_write_reg(eeprom_shadow_voltage_calibration >> 8, EEPROM_REG_VOLTAGE_CALIBRATION);
    i2c_write_reg((char)eeprom_shadow_voltage_calibration, EEPROM_REG_VOLTAGE_CALIBRATION + 1);
    i2c_write_reg(EEPROM_MAGIC_BANK_B, EEPROM_REG_BANK_B_MAGIC_FIRST);
    i2c_write_reg(EEPROM_MAGIC_BANK_B, EEPROM_REG_BANK_B_MAGIC_SECOND);
  }

  parameter_control_mode = eeprom_shadow_control_mode;
  parameter_transformer_ratio = eeprom_shadow_transformer_ratio;
  parameter_current_limit = eeprom_shadow_current_limit;
  parameter_soft_start_time = eeprom_shadow_soft_start_time;
  parameter_voltage_limit = eeprom_shadow_voltage_limit;
  parameter_soft_stop_time = eeprom_shadow_soft_stop_time;
  parameter_phase_limit = eeprom_shadow_phase_limit;
  parameter_master_slave_offset = eeprom_shadow_master_slave_offset;
  parameter_current_range = eeprom_shadow_current_range;
  parameter_voltage_range = eeprom_shadow_voltage_range;
  parameter_control_method = eeprom_shadow_control_method;
  parameter_start_mode = eeprom_shadow_start_mode;
  parameter_phase_calib = eeprom_shadow_phase_calib;
  parameter_edit_value = eeprom_shadow_edit_value;
  parameter_emergency_stop = eeprom_shadow_emergency_stop;
  parameter_auxiliary_mode = eeprom_shadow_auxiliary_mode;
  parameter_output_phase = eeprom_shadow_output_phase;
  parameter_feedback_mode = eeprom_shadow_feedback_mode;
  parameter_input_mode = eeprom_shadow_input_mode;
  parameter_current_calibration_a = eeprom_shadow_current_calibration_a;
  parameter_current_calibration_b = eeprom_shadow_current_calibration_b;
  parameter_current_calibration_c = eeprom_shadow_current_calibration_c;
  parameter_field_calibration = eeprom_shadow_field_calibration;
  parameter_voltage_calibration = eeprom_shadow_voltage_calibration;
  parameter_remote_enable = eeprom_shadow_remote_enable;
  parameter_start_phase = eeprom_shadow_start_phase;
  parameter_overvoltage_limit = eeprom_shadow_overvoltage_limit;
  parameter_overvoltage_time = eeprom_shadow_overvoltage_time;
  parameter_undervoltage_limit = eeprom_shadow_undervoltage_limit;
  parameter_undervoltage_time = eeprom_shadow_undervoltage_time;
  parameter_if_overload_limit = eeprom_shadow_if_overload_limit;
  parameter_if_overload_time = eeprom_shadow_if_overload_time;
  parameter_ct_overload_limit = eeprom_shadow_ct_overload_limit;
  parameter_ct_overload_time = eeprom_shadow_ct_overload_time;
  parameter_phase_loss_enable = eeprom_shadow_phase_loss_enable;
  parameter_phase_balance = eeprom_shadow_phase_balance;
  parameter_pid_profile = eeprom_shadow_pid_profile;
  parameter_profile1_gain_a = eeprom_shadow_profile1_gain_a;
  parameter_profile1_gain_b = eeprom_shadow_profile1_gain_b;
  parameter_profile2_gain_a = eeprom_shadow_profile2_gain_a;
  parameter_profile2_gain_b = eeprom_shadow_profile2_gain_b;
  parameter_profile3_gain_a = eeprom_shadow_profile3_gain_a;
  parameter_profile3_gain_b = eeprom_shadow_profile3_gain_b;
  parameter_profile4_gain_a = eeprom_shadow_profile4_gain_a;
  parameter_profile4_gain_b = eeprom_shadow_profile4_gain_b;
  parameter_closed_loop_upper = eeprom_shadow_closed_loop_upper;
  parameter_closed_loop_gain_high = eeprom_shadow_closed_loop_gain_high;
  parameter_closed_loop_gain_mid = eeprom_shadow_closed_loop_gain_mid;
  parameter_closed_loop_gain_low = eeprom_shadow_closed_loop_gain_low;
  parameter_slave_address = eeprom_shadow_slave_address;
  parameter_baud_index = eeprom_shadow_baud_index;
  parameter_frame_mode = eeprom_shadow_frame_mode;
  parameter_comm_detection = eeprom_shadow_comm_detection;
  parameter_runtime_hours = eeprom_shadow_runtime_hours;
  parameter_runtime_minutes = eeprom_shadow_runtime_minutes;
  parameter_frequency_adjust = eeprom_shadow_frequency_adjust;

  if (parameter_pid_profile == '\x01') {
    pid_active_kp = parameter_profile1_gain_a;
    pid_active_ki = parameter_profile1_gain_b;
  }
  if (parameter_pid_profile == '\x02') {
    pid_active_kp = parameter_profile2_gain_a;
    pid_active_ki = parameter_profile2_gain_b;
  }
  if (parameter_pid_profile == '\x03') {
    pid_active_kp = parameter_profile3_gain_a;
    pid_active_ki = parameter_profile3_gain_b;
  }
  if (parameter_pid_profile == '\x04') {
    pid_active_kp = parameter_profile4_gain_a;
    pid_active_ki = parameter_profile4_gain_b;
  }
  return;
}

/* EEPROM 参数描述表：活动地址、影子地址、EEPROM 起始寄存器与存储宽度。 */
static const eeprom_parameter_desc_t eeprom_parameter_table[] = {
    {&parameter_control_mode, &eeprom_shadow_control_mode, EEPROM_REG_CONTROL_MODE,
     PARAMETER_STORAGE_BYTE},
    {&parameter_transformer_ratio, &eeprom_shadow_transformer_ratio, EEPROM_REG_TRANSFORMER_RATIO,
     PARAMETER_STORAGE_WORD},
    {&parameter_current_limit, &eeprom_shadow_current_limit, EEPROM_REG_CURRENT_LIMIT,
     PARAMETER_STORAGE_WORD},
    {&parameter_soft_start_time, &eeprom_shadow_soft_start_time, EEPROM_REG_SOFT_START_TIME,
     PARAMETER_STORAGE_BYTE},
    {&parameter_voltage_limit, &eeprom_shadow_voltage_limit, EEPROM_REG_VOLTAGE_LIMIT,
     PARAMETER_STORAGE_WORD},
    {&parameter_soft_stop_time, &eeprom_shadow_soft_stop_time, EEPROM_REG_SOFT_STOP_TIME,
     PARAMETER_STORAGE_BYTE},
    {&parameter_phase_limit, &eeprom_shadow_phase_limit, EEPROM_REG_PHASE_LIMIT,
     PARAMETER_STORAGE_WORD},
    {&parameter_master_slave_offset, &eeprom_shadow_master_slave_offset, 0x15,
     PARAMETER_STORAGE_BYTE},
    {&parameter_current_range, &eeprom_shadow_current_range, EEPROM_REG_CURRENT_RANGE,
     PARAMETER_STORAGE_WORD},
    {&parameter_voltage_range, &eeprom_shadow_voltage_range, EEPROM_REG_VOLTAGE_RANGE,
     PARAMETER_STORAGE_WORD},
    {&parameter_control_method, &eeprom_shadow_control_method, EEPROM_REG_CONTROL_METHOD,
     PARAMETER_STORAGE_BYTE},
    {&parameter_start_mode, &eeprom_shadow_start_mode, EEPROM_REG_START_MODE,
     PARAMETER_STORAGE_BYTE},
    {&parameter_phase_calib, &eeprom_shadow_phase_calib, EEPROM_REG_PHASE_CALIB,
     PARAMETER_STORAGE_BYTE},
    {&parameter_edit_value, &eeprom_shadow_edit_value, EEPROM_REG_EDIT_VALUE,
     PARAMETER_STORAGE_WORD},
    {&parameter_emergency_stop, &eeprom_shadow_emergency_stop, EEPROM_REG_EMERGENCY_STOP,
     PARAMETER_STORAGE_BYTE},
    {&parameter_feedback_mode, &eeprom_shadow_feedback_mode, EEPROM_REG_FEEDBACK_MODE,
     PARAMETER_STORAGE_BYTE},
    {&parameter_input_mode, &eeprom_shadow_input_mode, EEPROM_REG_INPUT_MODE,
     PARAMETER_STORAGE_BYTE},
    {&parameter_auxiliary_mode, &eeprom_shadow_auxiliary_mode, EEPROM_REG_AUXILIARY_MODE,
     PARAMETER_STORAGE_BYTE},
    {&parameter_output_phase, &eeprom_shadow_output_phase, EEPROM_REG_OUTPUT_PHASE,
     PARAMETER_STORAGE_BYTE},
    {&parameter_remote_enable, &eeprom_shadow_remote_enable, EEPROM_REG_REMOTE_ENABLE,
     PARAMETER_STORAGE_WORD},
    {&parameter_start_phase, &eeprom_shadow_start_phase, EEPROM_REG_START_PHASE,
     PARAMETER_STORAGE_WORD},
    {&parameter_overvoltage_limit, &eeprom_shadow_overvoltage_limit, EEPROM_REG_OVERVOLTAGE_LIMIT,
     PARAMETER_STORAGE_WORD},
    {&parameter_overvoltage_time, &eeprom_shadow_overvoltage_time, EEPROM_REG_OVERVOLTAGE_TIME,
     PARAMETER_STORAGE_BYTE},
    {&parameter_undervoltage_limit, &eeprom_shadow_undervoltage_limit, 0x35,
     PARAMETER_STORAGE_WORD},
    {&parameter_undervoltage_time, &eeprom_shadow_undervoltage_time, EEPROM_REG_UNDERVOLTAGE_TIME,
     PARAMETER_STORAGE_BYTE},
    {&parameter_if_overload_limit, &eeprom_shadow_if_overload_limit, EEPROM_REG_IF_OVERLOAD_LIMIT,
     PARAMETER_STORAGE_WORD},
    {&parameter_if_overload_time, &eeprom_shadow_if_overload_time, EEPROM_REG_IF_OVERLOAD_TIME,
     PARAMETER_STORAGE_BYTE},
    {&parameter_ct_overload_limit, &eeprom_shadow_ct_overload_limit, EEPROM_REG_CT_OVERLOAD_LIMIT,
     PARAMETER_STORAGE_WORD},
    {&parameter_ct_overload_time, &eeprom_shadow_ct_overload_time, EEPROM_REG_CT_OVERLOAD_TIME,
     PARAMETER_STORAGE_BYTE},
    {&parameter_phase_loss_enable, &eeprom_shadow_phase_loss_enable, EEPROM_REG_PHASE_LOSS_ENABLE,
     PARAMETER_STORAGE_BYTE},
    {&parameter_phase_balance, &eeprom_shadow_phase_balance, EEPROM_REG_PHASE_BALANCE,
     PARAMETER_STORAGE_BYTE},
    {&parameter_pid_profile, &eeprom_shadow_pid_profile, EEPROM_REG_PID_PROFILE,
     PARAMETER_STORAGE_BYTE},
    {&parameter_profile1_gain_a, &eeprom_shadow_profile1_gain_a, EEPROM_REG_PROFILE1_GAIN_A,
     PARAMETER_STORAGE_BYTE},
    {&parameter_profile1_gain_b, &eeprom_shadow_profile1_gain_b, EEPROM_REG_PROFILE1_GAIN_B,
     PARAMETER_STORAGE_BYTE},
    {&parameter_profile2_gain_a, &eeprom_shadow_profile2_gain_a, EEPROM_REG_PROFILE2_GAIN_A,
     PARAMETER_STORAGE_BYTE},
    {&parameter_profile2_gain_b, &eeprom_shadow_profile2_gain_b, EEPROM_REG_PROFILE2_GAIN_B,
     PARAMETER_STORAGE_BYTE},
    {&parameter_profile3_gain_a, &eeprom_shadow_profile3_gain_a, EEPROM_REG_PROFILE3_GAIN_A,
     PARAMETER_STORAGE_BYTE},
    {&parameter_profile3_gain_b, &eeprom_shadow_profile3_gain_b, EEPROM_REG_PROFILE3_GAIN_B,
     PARAMETER_STORAGE_BYTE},
    {&parameter_profile4_gain_a, &eeprom_shadow_profile4_gain_a, EEPROM_REG_PROFILE4_GAIN_A,
     PARAMETER_STORAGE_BYTE},
    {&parameter_profile4_gain_b, &eeprom_shadow_profile4_gain_b, EEPROM_REG_PROFILE4_GAIN_B,
     PARAMETER_STORAGE_BYTE},
    {&parameter_closed_loop_upper, &eeprom_shadow_closed_loop_upper,
     EEPROM_REG_CLOSED_LOOP_THRESHOLD_UPPER, PARAMETER_STORAGE_BYTE},
    {&parameter_closed_loop_lower, &eeprom_shadow_closed_loop_lower,
     EEPROM_REG_CLOSED_LOOP_THRESHOLD_LOWER, PARAMETER_STORAGE_BYTE},
    {&parameter_closed_loop_gain_high, &eeprom_shadow_closed_loop_gain_high, 0x70,
     PARAMETER_STORAGE_BYTE},
    {&parameter_closed_loop_gain_mid, &eeprom_shadow_closed_loop_gain_mid, 0x71,
     PARAMETER_STORAGE_BYTE},
    {&parameter_closed_loop_gain_low, &eeprom_shadow_closed_loop_gain_low, 0x72,
     PARAMETER_STORAGE_BYTE},
    {&parameter_slave_address, &eeprom_shadow_slave_address, EEPROM_REG_COMMUNICATION_SLAVE_ADDRESS,
     PARAMETER_STORAGE_BYTE},
    {&parameter_baud_index, &eeprom_shadow_baud_index, EEPROM_REG_COMMUNICATION_BAUD_INDEX,
     PARAMETER_STORAGE_WORD},
    {&parameter_frame_mode, &eeprom_shadow_frame_mode, EEPROM_REG_COMMUNICATION_FRAME_MODE,
     PARAMETER_STORAGE_BYTE},
    {&parameter_comm_detection, &eeprom_shadow_comm_detection, EEPROM_REG_COMMUNICATION_DETECTION,
     PARAMETER_STORAGE_BYTE},
    {&parameter_runtime_hours, &eeprom_shadow_runtime_hours, EEPROM_REG_RUNTIME_HOURS,
     PARAMETER_STORAGE_WORD},
    {&parameter_runtime_minutes, &eeprom_shadow_runtime_minutes, EEPROM_REG_RUNTIME_MINUTES,
     PARAMETER_STORAGE_WORD},
    {&parameter_frequency_adjust, &eeprom_shadow_frequency_adjust, EEPROM_REG_FREQUENCY_ADJUST,
     PARAMETER_STORAGE_WORD},
    {&parameter_current_calibration_a, &eeprom_shadow_current_calibration_a, 0xCB,
     PARAMETER_STORAGE_WORD},
    {&parameter_current_calibration_b, &eeprom_shadow_current_calibration_b, 0xCD,
     PARAMETER_STORAGE_WORD},
    {&parameter_current_calibration_c, &eeprom_shadow_current_calibration_c, 0xCF,
     PARAMETER_STORAGE_WORD},
    {&parameter_field_calibration, &eeprom_shadow_field_calibration, EEPROM_REG_FIELD_CALIBRATION,
     PARAMETER_STORAGE_WORD},
    {&parameter_voltage_calibration, &eeprom_shadow_voltage_calibration, 0xD3,
     PARAMETER_STORAGE_WORD},
};

/* 按参数存储宽度从指定地址读取当前值。 */
static uint32_t eeprom_parameter_read(volatile void *address,
                                      parameter_storage_width_t storage_width) {
  if (storage_width == PARAMETER_STORAGE_BYTE) {
    return *(volatile uint8_t *)address;
  }
  return *(volatile uint32_t *)address;
}

/* 按参数存储宽度向指定地址写入值。 */
static void eeprom_parameter_write(volatile void *address, parameter_storage_width_t storage_width,
                                   uint32_t value) {
  if (storage_width == PARAMETER_STORAGE_BYTE) {
    *(volatile uint8_t *)address = (uint8_t)value;
  } else {
    *(volatile uint32_t *)address = value;
  }
}

/* 比较参数活动值与 EEPROM 镜像，不同则更新镜像并按字节写回 EEPROM。 */
static void eeprom_sync_parameter(const eeprom_parameter_desc_t *descriptor) {
  uint32_t live_value = eeprom_parameter_read(descriptor->live_address, descriptor->storage_width);
  uint32_t shadow_value =
      eeprom_parameter_read(descriptor->shadow_address, descriptor->storage_width);

  if (live_value == shadow_value) {
    return;
  }
  eeprom_parameter_write(descriptor->shadow_address, descriptor->storage_width, live_value);
  if (descriptor->storage_width == PARAMETER_STORAGE_WORD) {
    i2c_write_reg(live_value >> 8, descriptor->eeprom_register);
    i2c_write_reg(live_value & 0xFF, descriptor->eeprom_register + 1);
  } else {
    i2c_write_reg(live_value, descriptor->eeprom_register);
  }
}

/* 遍历参数描述表，把变化的活动参数同步到 EEPROM。 */
void parameters_sync_to_eeprom(void) {
  uint32_t descriptor_index;
  uint32_t descriptor_count = sizeof(eeprom_parameter_table) / sizeof(eeprom_parameter_table[0]);

  for (descriptor_index = 0; descriptor_index < descriptor_count; descriptor_index++) {
    eeprom_sync_parameter(&eeprom_parameter_table[descriptor_index]);
  }
}
