/* 参数系统：EEPROM 双银行加载、默认值回写与活动参数同步。 */

#include "common/types.h"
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
  i2c_read_reg(&rd_lo, 5);
  i2c_read_reg(&rd_hi, 6);
  if (((char)rd_lo == 'U') || ((char)rd_hi == 'U')) {

    i2c_read_reg(&rd_lo, 0xa);
    eeprom_shadow_control_mode = rd_lo;
    i2c_read_reg(&rd_lo, 0xb);
    i2c_read_reg(&rd_hi, 0xc);
    eeprom_shadow_transformer_ratio = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0xd);
    i2c_read_reg(&rd_hi, 0xe);
    eeprom_shadow_current_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0xf);
    eeprom_shadow_soft_start_time = rd_lo;
    i2c_read_reg(&rd_lo, 0x10);
    i2c_read_reg(&rd_hi, 0x11);
    eeprom_shadow_voltage_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x12);
    eeprom_shadow_soft_stop_time = rd_lo;
    i2c_read_reg(&rd_lo, 0x13);
    i2c_read_reg(&rd_hi, 0x14);
    eeprom_shadow_phase_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x15);
    eeprom_shadow_master_slave_offset = rd_lo;
    i2c_read_reg(&rd_lo, 0x16);
    i2c_read_reg(&rd_hi, 0x17);
    eeprom_shadow_current_range = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x18);
    i2c_read_reg(&rd_hi, 0x19);
    eeprom_shadow_voltage_range = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x1a);
    eeprom_shadow_control_method = rd_lo;
    i2c_read_reg(&rd_lo, 0x1b);
    eeprom_shadow_start_mode = rd_lo;
    i2c_read_reg(&rd_lo, 0x1c);
    eeprom_shadow_phase_calib = rd_lo;
    i2c_read_reg(&rd_lo, 0x1d);
    i2c_read_reg(&rd_hi, 0x1e);
    eeprom_shadow_edit_value = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x32);
    i2c_read_reg(&rd_hi, 0x33);
    eeprom_shadow_overvoltage_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x34);
    eeprom_shadow_overvoltage_time = rd_lo;
    i2c_read_reg(&rd_lo, 0x35);
    i2c_read_reg(&rd_hi, 0x36);
    eeprom_shadow_undervoltage_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x37);
    eeprom_shadow_undervoltage_time = rd_lo;
    i2c_read_reg(&rd_lo, 0x38);
    i2c_read_reg(&rd_hi, 0x39);
    eeprom_shadow_if_overload_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x3a);
    eeprom_shadow_if_overload_time = rd_lo;
    i2c_read_reg(&rd_lo, 0x3b);
    i2c_read_reg(&rd_hi, 0x3c);
    eeprom_shadow_ct_overload_limit = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x3d);
    eeprom_shadow_ct_overload_time = rd_lo;
    i2c_read_reg(&rd_lo, 0x3e);
    eeprom_shadow_phase_loss_enable = rd_lo;
    i2c_read_reg(&rd_lo, 0x3f);
    eeprom_shadow_phase_balance = rd_lo;
    i2c_read_reg(&rd_lo, 0x5a);
    eeprom_shadow_pid_profile = rd_lo;
    i2c_read_reg(&rd_lo, 0x5b);
    eeprom_shadow_profile1_gain_a = rd_lo;
    i2c_read_reg(&rd_lo, 0x5c);
    eeprom_shadow_profile1_gain_b = rd_lo;
    i2c_read_reg(&rd_lo, 0x5d);
    eeprom_shadow_profile2_gain_a = rd_lo;
    i2c_read_reg(&rd_lo, 0x5e);
    eeprom_shadow_profile2_gain_b = rd_lo;
    i2c_read_reg(&rd_lo, 0x5f);
    eeprom_shadow_profile3_gain_a = rd_lo;
    i2c_read_reg(&rd_lo, 0x60);
    eeprom_shadow_profile3_gain_b = rd_lo;
    i2c_read_reg(&rd_lo, 0x61);
    eeprom_shadow_profile4_gain_a = rd_lo;
    i2c_read_reg(&rd_lo, 0x62);
    eeprom_shadow_profile4_gain_b = rd_lo;
    i2c_read_reg(&rd_lo, 0x6e);
    eeprom_shadow_closed_loop_upper = rd_lo;
    i2c_read_reg(&rd_lo, 0x6f);
    eeprom_shadow_closed_loop_lower = rd_lo;
    i2c_read_reg(&rd_lo, 0x70);
    eeprom_shadow_closed_loop_gain_high = rd_lo;
    i2c_read_reg(&rd_lo, 0x71);
    eeprom_shadow_closed_loop_gain_mid = rd_lo;
    i2c_read_reg(&rd_lo, 0x72);
    eeprom_shadow_closed_loop_gain_low = rd_lo;
    i2c_read_reg(&rd_lo, 0x64);
    eeprom_shadow_slave_address = rd_lo;
    i2c_read_reg(&rd_lo, 0x65);
    i2c_read_reg(&rd_hi, 0x66);
    eeprom_shadow_baud_index = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x67);
    eeprom_shadow_frame_mode = rd_lo;
    i2c_read_reg(&rd_lo, 0x68);
    eeprom_shadow_comm_detection = rd_lo;
    i2c_read_reg(&rd_lo, 0x97);
    i2c_read_reg(&rd_hi, 0x98);
    eeprom_shadow_runtime_hours = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x99);
    i2c_read_reg(&rd_hi, 0x9a);
    eeprom_shadow_runtime_minutes = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
  } else {

    i2c_write_reg((char)eeprom_shadow_control_mode, 0xa);
    i2c_write_reg(eeprom_shadow_transformer_ratio >> 8, 0xb);
    i2c_write_reg((char)eeprom_shadow_transformer_ratio, 0xc);
    i2c_write_reg(eeprom_shadow_current_limit >> 8, 0xd);
    i2c_write_reg((char)eeprom_shadow_current_limit, 0xe);
    i2c_write_reg((char)eeprom_shadow_soft_start_time, 0xf);
    i2c_write_reg(eeprom_shadow_voltage_limit >> 8, 0x10);
    i2c_write_reg((char)eeprom_shadow_voltage_limit, 0x11);
    i2c_write_reg((char)eeprom_shadow_soft_stop_time, 0x12);
    i2c_write_reg(eeprom_shadow_phase_limit >> 8, 0x13);
    i2c_write_reg((char)eeprom_shadow_phase_limit, 0x14);
    i2c_write_reg((char)eeprom_shadow_master_slave_offset, 0x15);
    i2c_write_reg(eeprom_shadow_current_range >> 8, 0x16);
    i2c_write_reg((char)eeprom_shadow_current_range, 0x17);
    i2c_write_reg(eeprom_shadow_voltage_range >> 8, 0x18);
    i2c_write_reg((char)eeprom_shadow_voltage_range, 0x19);
    i2c_write_reg((char)eeprom_shadow_control_method, 0x1a);
    i2c_write_reg((char)eeprom_shadow_start_mode, 0x1b);
    i2c_write_reg((char)eeprom_shadow_phase_calib, 0x1c);
    i2c_write_reg(eeprom_shadow_edit_value >> 8, 0x1d);
    i2c_write_reg((char)eeprom_shadow_edit_value, 0x1e);
    i2c_write_reg(eeprom_shadow_overvoltage_limit >> 8, 0x32);
    i2c_write_reg((char)eeprom_shadow_overvoltage_limit, 0x33);
    i2c_write_reg((char)eeprom_shadow_overvoltage_time, 0x34);
    i2c_write_reg(eeprom_shadow_undervoltage_limit >> 8, 0x35);
    i2c_write_reg((char)eeprom_shadow_undervoltage_limit, 0x36);
    i2c_write_reg((char)eeprom_shadow_undervoltage_time, 0x37);
    i2c_write_reg(eeprom_shadow_if_overload_limit >> 8, 0x38);
    i2c_write_reg((char)eeprom_shadow_if_overload_limit, 0x39);
    i2c_write_reg((char)eeprom_shadow_if_overload_time, 0x3a);
    i2c_write_reg(eeprom_shadow_ct_overload_limit >> 8, 0x3b);
    i2c_write_reg((char)eeprom_shadow_ct_overload_limit, 0x3c);
    i2c_write_reg((char)eeprom_shadow_ct_overload_time, 0x3d);
    i2c_write_reg((char)eeprom_shadow_phase_loss_enable, 0x3e);
    i2c_write_reg((char)eeprom_shadow_phase_balance, 0x3f);
    i2c_write_reg((char)eeprom_shadow_pid_profile, 0x5a);
    i2c_write_reg((char)eeprom_shadow_profile1_gain_a, 0x5b);
    i2c_write_reg((char)eeprom_shadow_profile1_gain_b, 0x5c);
    i2c_write_reg((char)eeprom_shadow_profile2_gain_a, 0x5d);
    i2c_write_reg((char)eeprom_shadow_profile2_gain_b, 0x5e);
    i2c_write_reg((char)eeprom_shadow_profile3_gain_a, 0x5f);
    i2c_write_reg((char)eeprom_shadow_profile3_gain_b, 0x60);
    i2c_write_reg((char)eeprom_shadow_profile4_gain_a, 0x61);
    i2c_write_reg((char)eeprom_shadow_profile4_gain_b, 0x62);
    i2c_write_reg((char)eeprom_shadow_closed_loop_upper, 0x6e);
    i2c_write_reg((char)eeprom_shadow_closed_loop_lower, 0x6f);
    i2c_write_reg((char)eeprom_shadow_closed_loop_gain_high, 0x70);
    i2c_write_reg((char)eeprom_shadow_closed_loop_gain_mid, 0x71);
    i2c_write_reg((char)eeprom_shadow_closed_loop_gain_low, 0x72);
    i2c_write_reg((char)eeprom_shadow_slave_address, 0x64);
    i2c_write_reg(eeprom_shadow_baud_index >> 8, 0x65);
    i2c_write_reg((char)eeprom_shadow_baud_index, 0x66);
    i2c_write_reg((char)eeprom_shadow_frame_mode, 0x67);
    i2c_write_reg((char)eeprom_shadow_comm_detection, 0x68);
    i2c_write_reg(eeprom_shadow_runtime_hours >> 8, 0x97);
    i2c_write_reg((char)eeprom_shadow_runtime_hours, 0x98);
    i2c_write_reg(eeprom_shadow_runtime_minutes >> 8, 0x99);
    i2c_write_reg((char)eeprom_shadow_runtime_minutes, 0x9a);
    i2c_write_reg(0x55, 5);
    i2c_write_reg(0x55, 6);
  }
  i2c_read_reg(&rd_lo, 7);
  i2c_read_reg(&rd_hi, 8);
  if (((char)rd_lo == 'f') || ((char)rd_hi == 'f')) {

    i2c_read_reg(&rd_lo, 0x1f);
    eeprom_shadow_emergency_stop = rd_lo;
    i2c_read_reg(&rd_lo, 0x20);
    eeprom_shadow_feedback_mode = rd_lo;
    i2c_read_reg(&rd_lo, 0x21);
    eeprom_shadow_input_mode = rd_lo;
    i2c_read_reg(&rd_lo, 0x22);
    eeprom_shadow_auxiliary_mode = rd_lo;
    i2c_read_reg(&rd_lo, 0x23);
    eeprom_shadow_output_phase = rd_lo;
    i2c_read_reg(&rd_lo, 0x24);
    i2c_read_reg(&rd_hi, 0x25);
    eeprom_shadow_remote_enable = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0x26);
    i2c_read_reg(&rd_hi, 0x27);
    eeprom_shadow_start_phase = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0xc9);
    i2c_read_reg(&rd_hi, 0xca);
    eeprom_shadow_frequency_adjust = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0xcb);
    i2c_read_reg(&rd_hi, 0xcc);
    eeprom_shadow_current_calibration_a = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0xcd);
    i2c_read_reg(&rd_hi, 0xce);
    eeprom_shadow_current_calibration_b = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0xcf);
    i2c_read_reg(&rd_hi, 0xd0);
    eeprom_shadow_current_calibration_c = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0xd1);
    i2c_read_reg(&rd_hi, 0xd2);
    eeprom_shadow_field_calibration = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
    i2c_read_reg(&rd_lo, 0xd3);
    i2c_read_reg(&rd_hi, 0xd4);
    eeprom_shadow_voltage_calibration = (rd_hi & 0xff) + (rd_lo & 0xff) * 0x100;
  } else {

    i2c_write_reg((char)eeprom_shadow_emergency_stop, 0x1f);
    i2c_write_reg((char)eeprom_shadow_feedback_mode, 0x20);
    i2c_write_reg((char)eeprom_shadow_input_mode, 0x21);
    i2c_write_reg((char)eeprom_shadow_auxiliary_mode, 0x22);
    i2c_write_reg((char)eeprom_shadow_output_phase, 0x23);
    i2c_write_reg(eeprom_shadow_remote_enable >> 8, 0x24);
    i2c_write_reg((char)eeprom_shadow_remote_enable, 0x25);
    i2c_write_reg(eeprom_shadow_start_phase >> 8, 0x26);
    i2c_write_reg((char)eeprom_shadow_start_phase, 0x27);
    i2c_write_reg(eeprom_shadow_frequency_adjust >> 8, 0xc9);
    i2c_write_reg((char)eeprom_shadow_frequency_adjust, 0xca);
    i2c_write_reg(eeprom_shadow_current_calibration_a >> 8, 0xcb);
    i2c_write_reg((char)eeprom_shadow_current_calibration_a, 0xcc);
    i2c_write_reg(eeprom_shadow_current_calibration_b >> 8, 0xcd);
    i2c_write_reg((char)eeprom_shadow_current_calibration_b, 0xce);
    i2c_write_reg(eeprom_shadow_current_calibration_c >> 8, 0xcf);
    i2c_write_reg((char)eeprom_shadow_current_calibration_c, 0xd0);
    i2c_write_reg(eeprom_shadow_field_calibration >> 8, 0xd1);
    i2c_write_reg((char)eeprom_shadow_field_calibration, 0xd2);
    i2c_write_reg(eeprom_shadow_voltage_calibration >> 8, 0xd3);
    i2c_write_reg((char)eeprom_shadow_voltage_calibration, 0xd4);
    i2c_write_reg(0x66, 7);
    i2c_write_reg(0x66, 8);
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
    {&parameter_control_mode, &eeprom_shadow_control_mode, 0x0A, PARAMETER_STORAGE_BYTE},
    {&parameter_transformer_ratio, &eeprom_shadow_transformer_ratio, 0x0B, PARAMETER_STORAGE_WORD},
    {&parameter_current_limit, &eeprom_shadow_current_limit, 0x0D, PARAMETER_STORAGE_WORD},
    {&parameter_soft_start_time, &eeprom_shadow_soft_start_time, 0x0F, PARAMETER_STORAGE_BYTE},
    {&parameter_voltage_limit, &eeprom_shadow_voltage_limit, 0x10, PARAMETER_STORAGE_WORD},
    {&parameter_soft_stop_time, &eeprom_shadow_soft_stop_time, 0x12, PARAMETER_STORAGE_BYTE},
    {&parameter_phase_limit, &eeprom_shadow_phase_limit, 0x13, PARAMETER_STORAGE_WORD},
    {&parameter_master_slave_offset, &eeprom_shadow_master_slave_offset, 0x15,
     PARAMETER_STORAGE_BYTE},
    {&parameter_current_range, &eeprom_shadow_current_range, 0x16, PARAMETER_STORAGE_WORD},
    {&parameter_voltage_range, &eeprom_shadow_voltage_range, 0x18, PARAMETER_STORAGE_WORD},
    {&parameter_control_method, &eeprom_shadow_control_method, 0x1A, PARAMETER_STORAGE_BYTE},
    {&parameter_start_mode, &eeprom_shadow_start_mode, 0x1B, PARAMETER_STORAGE_BYTE},
    {&parameter_phase_calib, &eeprom_shadow_phase_calib, 0x1C, PARAMETER_STORAGE_BYTE},
    {&parameter_edit_value, &eeprom_shadow_edit_value, 0x1D, PARAMETER_STORAGE_WORD},
    {&parameter_emergency_stop, &eeprom_shadow_emergency_stop, 0x1F, PARAMETER_STORAGE_BYTE},
    {&parameter_feedback_mode, &eeprom_shadow_feedback_mode, 0x20, PARAMETER_STORAGE_BYTE},
    {&parameter_input_mode, &eeprom_shadow_input_mode, 0x21, PARAMETER_STORAGE_BYTE},
    {&parameter_auxiliary_mode, &eeprom_shadow_auxiliary_mode, 0x22, PARAMETER_STORAGE_BYTE},
    {&parameter_output_phase, &eeprom_shadow_output_phase, 0x23, PARAMETER_STORAGE_BYTE},
    {&parameter_remote_enable, &eeprom_shadow_remote_enable, 0x24, PARAMETER_STORAGE_WORD},
    {&parameter_start_phase, &eeprom_shadow_start_phase, 0x26, PARAMETER_STORAGE_WORD},
    {&parameter_overvoltage_limit, &eeprom_shadow_overvoltage_limit, 0x32, PARAMETER_STORAGE_WORD},
    {&parameter_overvoltage_time, &eeprom_shadow_overvoltage_time, 0x34, PARAMETER_STORAGE_BYTE},
    {&parameter_undervoltage_limit, &eeprom_shadow_undervoltage_limit, 0x35,
     PARAMETER_STORAGE_WORD},
    {&parameter_undervoltage_time, &eeprom_shadow_undervoltage_time, 0x37, PARAMETER_STORAGE_BYTE},
    {&parameter_if_overload_limit, &eeprom_shadow_if_overload_limit, 0x38, PARAMETER_STORAGE_WORD},
    {&parameter_if_overload_time, &eeprom_shadow_if_overload_time, 0x3A, PARAMETER_STORAGE_BYTE},
    {&parameter_ct_overload_limit, &eeprom_shadow_ct_overload_limit, 0x3B, PARAMETER_STORAGE_WORD},
    {&parameter_ct_overload_time, &eeprom_shadow_ct_overload_time, 0x3D, PARAMETER_STORAGE_BYTE},
    {&parameter_phase_loss_enable, &eeprom_shadow_phase_loss_enable, 0x3E, PARAMETER_STORAGE_BYTE},
    {&parameter_phase_balance, &eeprom_shadow_phase_balance, 0x3F, PARAMETER_STORAGE_BYTE},
    {&parameter_pid_profile, &eeprom_shadow_pid_profile, 0x5A, PARAMETER_STORAGE_BYTE},
    {&parameter_profile1_gain_a, &eeprom_shadow_profile1_gain_a, 0x5B, PARAMETER_STORAGE_BYTE},
    {&parameter_profile1_gain_b, &eeprom_shadow_profile1_gain_b, 0x5C, PARAMETER_STORAGE_BYTE},
    {&parameter_profile2_gain_a, &eeprom_shadow_profile2_gain_a, 0x5D, PARAMETER_STORAGE_BYTE},
    {&parameter_profile2_gain_b, &eeprom_shadow_profile2_gain_b, 0x5E, PARAMETER_STORAGE_BYTE},
    {&parameter_profile3_gain_a, &eeprom_shadow_profile3_gain_a, 0x5F, PARAMETER_STORAGE_BYTE},
    {&parameter_profile3_gain_b, &eeprom_shadow_profile3_gain_b, 0x60, PARAMETER_STORAGE_BYTE},
    {&parameter_profile4_gain_a, &eeprom_shadow_profile4_gain_a, 0x61, PARAMETER_STORAGE_BYTE},
    {&parameter_profile4_gain_b, &eeprom_shadow_profile4_gain_b, 0x62, PARAMETER_STORAGE_BYTE},
    {&parameter_closed_loop_upper, &eeprom_shadow_closed_loop_upper, 0x6E, PARAMETER_STORAGE_BYTE},
    {&parameter_closed_loop_lower, &eeprom_shadow_closed_loop_lower, 0x6F, PARAMETER_STORAGE_BYTE},
    {&parameter_closed_loop_gain_high, &eeprom_shadow_closed_loop_gain_high, 0x70,
     PARAMETER_STORAGE_BYTE},
    {&parameter_closed_loop_gain_mid, &eeprom_shadow_closed_loop_gain_mid, 0x71,
     PARAMETER_STORAGE_BYTE},
    {&parameter_closed_loop_gain_low, &eeprom_shadow_closed_loop_gain_low, 0x72,
     PARAMETER_STORAGE_BYTE},
    {&parameter_slave_address, &eeprom_shadow_slave_address, 0x64, PARAMETER_STORAGE_BYTE},
    {&parameter_baud_index, &eeprom_shadow_baud_index, 0x65, PARAMETER_STORAGE_WORD},
    {&parameter_frame_mode, &eeprom_shadow_frame_mode, 0x67, PARAMETER_STORAGE_BYTE},
    {&parameter_comm_detection, &eeprom_shadow_comm_detection, 0x68, PARAMETER_STORAGE_BYTE},
    {&parameter_runtime_hours, &eeprom_shadow_runtime_hours, 0x97, PARAMETER_STORAGE_WORD},
    {&parameter_runtime_minutes, &eeprom_shadow_runtime_minutes, 0x99, PARAMETER_STORAGE_WORD},
    {&parameter_frequency_adjust, &eeprom_shadow_frequency_adjust, 0xC9, PARAMETER_STORAGE_WORD},
    {&parameter_current_calibration_a, &eeprom_shadow_current_calibration_a, 0xCB,
     PARAMETER_STORAGE_WORD},
    {&parameter_current_calibration_b, &eeprom_shadow_current_calibration_b, 0xCD,
     PARAMETER_STORAGE_WORD},
    {&parameter_current_calibration_c, &eeprom_shadow_current_calibration_c, 0xCF,
     PARAMETER_STORAGE_WORD},
    {&parameter_field_calibration, &eeprom_shadow_field_calibration, 0xD1, PARAMETER_STORAGE_WORD},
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
