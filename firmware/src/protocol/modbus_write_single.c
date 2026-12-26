/* Modbus 单寄存器写处理：参数地址校验与写入分发。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "protocol/modbus.h"
#include "app/parameters.h"
#include "modbus_server_internal.h"

/* Modbus 单寄存器写入的有效值范围（均为闭区间端点）。 */
enum {
  MODBUS_CONTROL_MODE_MAX = 2,
  MODBUS_PARAMETER_RANGE_MIN = 10,
  MODBUS_PARAMETER_RANGE_MAX = 6000,
  MODBUS_TIME_MAX = 200,
  MODBUS_ANGLE_MAX = 180,
  MODBUS_MASTER_SLAVE_OFFSET_MIN = 40,
  MODBUS_MASTER_SLAVE_OFFSET_MAX = 160,
  MODBUS_CONTROL_METHOD_MAX = 2,
  MODBUS_START_MODE_MAX = 1,
  MODBUS_PHASE_LOSS_ENABLE_MAX = 1,
  MODBUS_PHASE_BALANCE_MAX = 60,
  MODBUS_PID_PROFILE_MIN = 1,
  MODBUS_PID_PROFILE_MAX = 4,
  MODBUS_PID_GAIN_MIN = 1,
  MODBUS_PID_GAIN_MAX = 128,
  MODBUS_PHASE_CALIB_MIN = 2,
  MODBUS_PHASE_CALIB_MAX = 199,
  MODBUS_CALIBRATION_MIN = 3500,
  MODBUS_CALIBRATION_MAX = 4500,
  MODBUS_FREQUENCY_REFERENCE_MAX = 1000,
  MODBUS_SLAVE_ADDRESS_MIN = 1,
  MODBUS_SLAVE_ADDRESS_MAX = 247,
  MODBUS_BAUD_INDEX_MAX = 7,
  MODBUS_FRAME_MODE_MAX = 3,
  MODBUS_COMMUNICATION_DETECTION_MAX = 1,
  MODBUS_EMERGENCY_STOP_MAX = 2,
  MODBUS_AUXILIARY_MODE_MAX = 2,
  MODBUS_FEEDBACK_MODE_MAX = 1,
  MODBUS_INPUT_MODE_MAX = 1,
  MODBUS_OUTPUT_PHASE_MAX = 1,
  MODBUS_REMOTE_ENABLE_MAX = 100,
  MODBUS_RUN_STOP_STATE_MAX = 1
};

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

/* 校验单寄存器写请求并写入对应参数。 */
modbus_single_write_result_t modbus_execute_single_write(uint8_t register_address,
                                                         uint32_t write_value) {
  switch (register_address) {
  case MODBUS_REG_CONTROL_MODE:
    if (write_value > MODBUS_CONTROL_MODE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_control_mode = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_VOLTAGE_RANGE:
    if (write_value < MODBUS_PARAMETER_RANGE_MIN || write_value > MODBUS_PARAMETER_RANGE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_voltage_range = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CURRENT_RANGE:
    if (write_value < MODBUS_PARAMETER_RANGE_MIN || write_value > MODBUS_PARAMETER_RANGE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_current_range = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_TRANSFORMER_RATIO:
    if (write_value < MODBUS_PARAMETER_RANGE_MIN || write_value > MODBUS_PARAMETER_RANGE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_transformer_ratio = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_VOLTAGE_LIMIT:
    if (write_value < MODBUS_PARAMETER_RANGE_MIN || write_value > MODBUS_PARAMETER_RANGE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_voltage_limit = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CURRENT_LIMIT:
    if (write_value < MODBUS_PARAMETER_RANGE_MIN || write_value > MODBUS_PARAMETER_RANGE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_current_limit = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_SOFT_START_TIME:
    if (write_value > MODBUS_TIME_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_soft_start_time = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_SOFT_STOP_TIME:
    if (write_value > MODBUS_TIME_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_soft_stop_time = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_PHASE_LIMIT:
    if (write_value > MODBUS_ANGLE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_phase_limit = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_MASTER_SLAVE_OFFSET:
    if (write_value < MODBUS_MASTER_SLAVE_OFFSET_MIN ||
        write_value > MODBUS_MASTER_SLAVE_OFFSET_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_master_slave_offset = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CONTROL_METHOD:
    if (write_value > MODBUS_CONTROL_METHOD_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_control_method = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_START_MODE:
    if (write_value > MODBUS_START_MODE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_start_mode = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_OVERVOLTAGE_LIMIT:
    if (write_value > MODBUS_PARAMETER_RANGE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_overvoltage_limit = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_OVERVOLTAGE_TIME:
    if (write_value > MODBUS_TIME_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_overvoltage_time = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_UNDERVOLTAGE_LIMIT:
    if (write_value > MODBUS_PARAMETER_RANGE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_undervoltage_limit = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_UNDERVOLTAGE_TIME:
    if (write_value > MODBUS_TIME_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_undervoltage_time = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_IF_OVERLOAD_LIMIT:
    if (write_value > MODBUS_PARAMETER_RANGE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_if_overload_limit = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_IF_OVERLOAD_TIME:
    if (write_value > MODBUS_TIME_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_if_overload_time = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CT_OVERLOAD_LIMIT:
    if (write_value > MODBUS_PARAMETER_RANGE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_ct_overload_limit = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CT_OVERLOAD_TIME:
    if (write_value > MODBUS_TIME_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_ct_overload_time = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_PHASE_LOSS_ENABLE:
    if (write_value > MODBUS_PHASE_LOSS_ENABLE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_phase_loss_enable = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_PHASE_BALANCE:
    if (write_value > MODBUS_PHASE_BALANCE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_phase_balance = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_PID_PROFILE:
    if (write_value < MODBUS_PID_PROFILE_MIN || write_value > MODBUS_PID_PROFILE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_pid_profile = (uint8_t)write_value;
    reload_active_pid_gains();
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_PID_PROFILE4_GAIN_A:
    if (write_value < MODBUS_PID_GAIN_MIN || write_value > MODBUS_PID_GAIN_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_profile4_gain_a = (uint8_t)write_value;
    reload_active_pid_gains();
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_PID_PROFILE4_GAIN_B:
    if (write_value < MODBUS_PID_GAIN_MIN || write_value > MODBUS_PID_GAIN_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_profile4_gain_b = (uint8_t)write_value;
    reload_active_pid_gains();
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_PHASE_CALIB:
    if (write_value < MODBUS_PHASE_CALIB_MIN || write_value > MODBUS_PHASE_CALIB_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_phase_calib = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CURRENT_CALIBRATION_A_ALIAS:
    if (write_value < MODBUS_CALIBRATION_MIN || write_value > MODBUS_CALIBRATION_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_current_calibration_a = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CURRENT_CALIBRATION_B_ALIAS:
    if (write_value < MODBUS_CALIBRATION_MIN || write_value > MODBUS_CALIBRATION_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_current_calibration_b = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CURRENT_CALIBRATION_C_ALIAS:
    if (write_value < MODBUS_CALIBRATION_MIN || write_value > MODBUS_CALIBRATION_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_current_calibration_c = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_RUNTIME_CURRENT_MINUTE:
    if (write_value != 0) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    runtime_current_minute = 0;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_RUNTIME_CURRENT_HOUR:
    if (write_value != 0) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    runtime_current_hour = 0;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_RUNTIME_TOTAL_MINUTE:
    if (write_value != 0) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_runtime_minutes = 0;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_RUNTIME_TOTAL_HOUR:
    if (write_value != 0) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_runtime_hours = 0;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_OUTPUT_FAULT_FLAGS:
    if (write_value != 0) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    output_fault_flags = 0;
    break;

  case MODBUS_REG_CONFIG_MAGIC_CLEAR:
    if (write_value != 0) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    break;

  case MODBUS_REG_RUN_STOP_STATE:
    if (write_value > MODBUS_RUN_STOP_STATE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    run_enable_flag = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_OUTPUT_REFERENCE:
    if (write_value > MODBUS_FREQUENCY_REFERENCE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    control_source_value = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_SLAVE_ADDRESS:
    if (write_value < MODBUS_SLAVE_ADDRESS_MIN || write_value > MODBUS_SLAVE_ADDRESS_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_slave_address = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_BAUD_INDEX:
    if (write_value > MODBUS_BAUD_INDEX_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_baud_index = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_FRAME_MODE:
    if (write_value > MODBUS_FRAME_MODE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_frame_mode = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_COMMUNICATION_DETECTION:
    if (write_value > MODBUS_COMMUNICATION_DETECTION_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_comm_detection = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CURRENT_CALIBRATION_A:
    if (write_value < MODBUS_CALIBRATION_MIN || write_value > MODBUS_CALIBRATION_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_current_calibration_a = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CURRENT_CALIBRATION_B:
    if (write_value < MODBUS_CALIBRATION_MIN || write_value > MODBUS_CALIBRATION_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_current_calibration_b = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_CURRENT_CALIBRATION_C:
    if (write_value < MODBUS_CALIBRATION_MIN || write_value > MODBUS_CALIBRATION_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_current_calibration_c = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_FIELD_CALIBRATION:
    if (write_value < MODBUS_CALIBRATION_MIN || write_value > MODBUS_CALIBRATION_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_field_calibration = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_VOLTAGE_CALIBRATION:
    if (write_value < MODBUS_CALIBRATION_MIN || write_value > MODBUS_CALIBRATION_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_voltage_calibration = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_EMERGENCY_STOP:
    if (write_value > MODBUS_EMERGENCY_STOP_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_emergency_stop = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_AUXILIARY_MODE:
    if (write_value > MODBUS_AUXILIARY_MODE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_auxiliary_mode = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_FEEDBACK_MODE:
    if (write_value > MODBUS_FEEDBACK_MODE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_feedback_mode = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_INPUT_MODE:
    if (write_value > MODBUS_INPUT_MODE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_input_mode = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_OUTPUT_PHASE:
    if (write_value > MODBUS_OUTPUT_PHASE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_output_phase = (uint8_t)write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_REMOTE_ENABLE:
    if (write_value > MODBUS_REMOTE_ENABLE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_remote_enable = write_value;
    parameters_sync_to_eeprom();
    break;

  case MODBUS_REG_START_PHASE:
    if (write_value > MODBUS_ANGLE_MAX) {
      return MODBUS_SINGLE_WRITE_INVALID_VALUE;
    }
    parameter_start_phase = write_value;
    parameters_sync_to_eeprom();
    break;

  default:
    return MODBUS_SINGLE_WRITE_INVALID_ADDRESS;
  }
  return MODBUS_SINGLE_WRITE_OK;
}
