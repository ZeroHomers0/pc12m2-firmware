/* 固件公共基础类型与领域枚举。 */
#ifndef FIRMWARE_COMMON_TYPES_H
#define FIRMWARE_COMMON_TYPES_H

#include <stdint.h>

typedef enum {
  KEY_NONE = 0x00,
  KEY_CONFIRM = 0x01,
  KEY_DOWN = 0x02,
  KEY_UP = 0x03,
  KEY_BACK = 0x04,
  KEY_START = 0x05,
  KEY_STOP = 0x06,
  KEY_SLOW_UP = 0x0B,
  KEY_INITIAL_PARAMETER_PASSWORD = 0x0E,
  KEY_COMBINED_SLOW_DOWN = KEY_INITIAL_PARAMETER_PASSWORD,
  KEY_FAST_UP = 0x16,
  KEY_CLEAR_STATISTICS = 0x17,
  KEY_SLOW_DOWN = KEY_CLEAR_STATISTICS,
  KEY_FAST_DOWN = 0x21
} key_code_t;

typedef enum {
  UI_SCREEN_MAIN_MENU = 1,
  UI_SCREEN_BASIC_PARAMETERS = 2,
  UI_SCREEN_BASIC_PARAMETER_EDIT = 3,
  UI_SCREEN_PROTECTION_PARAMETERS = 4,
  UI_SCREEN_COMMUNICATION_PARAMETERS = 5,
  UI_SCREEN_RUNTIME_HOURS = 6,
  UI_SCREEN_PID_PARAMETERS = 7,
  UI_SCREEN_PHASE_CALIBRATION = 8,
  UI_SCREEN_VERSION = 9,
  UI_SCREEN_CALIBRATION_MENU = 0x0A,
  UI_SCREEN_RUNTIME_QUERY = 0x0B,
  UI_SCREEN_RUNTIME_CLEAR = 0x0C,
  UI_SCREEN_LANGUAGE = 0x0D,
  UI_SCREEN_STATUS_MONITOR = 0x14,
  UI_SCREEN_AUTHENTICATION = 0x1E,
  UI_SCREEN_CALIBRATION_ACTIVE = 0x62,
  UI_SCREEN_CALIBRATION_RESULT = 0x63,
  UI_SCREEN_MANUAL_BALANCE = 0x5A
} ui_screen_id_t;

/* 控制方式：恒压（CV）、恒流（CC）、开环（OPEN）。 */
typedef enum {
  CONTROL_MODE_VOLTAGE = 0,
  CONTROL_MODE_CURRENT = 1,
  CONTROL_MODE_OPEN_LOOP = 2
} control_mode_t;

typedef enum { START_MODE_JOG = 0, START_MODE_LATCHED = 1 } start_mode_t;

typedef enum { FEEDBACK_DISABLED = 0, FEEDBACK_ENABLED = 1 } feedback_mode_t;

typedef enum {
  COMM_PARITY_EVEN = 0,
  COMM_PARITY_ODD = 1,
  COMM_PARITY_NONE = 2,
  COMM_PARITY_STOP = 3
} parity_setting_t;

typedef enum {
  RUN_STATE_STOPPED = 0,
  RUN_STATE_STARTING = 1,
  RUN_STATE_RUNNING = 4,
  RUN_STATE_STABLE = 5
} run_state_t;

typedef enum {
  OUTPUT_STATE_IDLE = 0,
  OUTPUT_STATE_STARTING = 1,
  OUTPUT_STATE_ACTIVE = 4,
  OUTPUT_STATE_STABLE = 5
} output_state_t;

typedef enum {
  PARAMETER_SYNC_IDLE = 0,
  PARAMETER_SYNC_PENDING = 1,
  PARAMETER_SYNC_RETRYING = 2
} parameter_sync_state_t;

typedef enum {
  FAULT_PHASE_A_LOSS = 1u << 0,
  FAULT_PHASE_B_LOSS = 1u << 1,
  FAULT_PHASE_C_LOSS = 1u << 2,
  FAULT_PHASE_IMBALANCE = 1u << 3,
  FAULT_OVERVOLTAGE = 1u << 4,
  FAULT_UNDERVOLTAGE = 1u << 5,
  FAULT_CURRENT_LIMIT = 1u << 6,
  FAULT_EXTERNAL_INPUT = 1u << 7,
  FAULT_FEEDBACK_TIMEOUT = 1u << 8,
  FAULT_SEVERE_PHASE_IMBALANCE = 1u << 9,
  FAULT_OUTPUT_TIMEOUT = 1u << 10,
  FAULT_FEEDBACK_LOSS = 1u << 11,
  FAULT_STARTUP_TIMEOUT = 1u << 12,
  FAULT_EMERGENCY_STOP = 1u << 13,
  FAULT_EXTERNAL_RESET = 1u << 14,
  FAULT_HARDWARE_RESET = 1u << 15
} fault_flags_t;

typedef enum {
  MODBUS_READ_HOLDING_REGISTERS = 0x03,
  MODBUS_WRITE_SINGLE_REGISTER = 0x06,
  MODBUS_WRITE_MULTIPLE_REGISTERS = 0x10
} modbus_function_code_t;

typedef enum {
  REGISTER_READ_ONLY = 1u << 0,
  REGISTER_WRITE_ONLY = 1u << 1,
  REGISTER_READ_WRITE = REGISTER_READ_ONLY | REGISTER_WRITE_ONLY
} modbus_register_access_t;

typedef enum { PARAMETER_STORAGE_BYTE = 1, PARAMETER_STORAGE_WORD = 4 } parameter_storage_width_t;

typedef struct {
  volatile void *live_address;
  volatile void *shadow_address;
  uint8_t eeprom_register;
  parameter_storage_width_t storage_width;
} eeprom_parameter_desc_t;

typedef struct {
  volatile void *address;
  parameter_storage_width_t storage_width;
} modbus_register_desc_t;

/* 端子扫描事件（独立于面板按键事件码 5/6）。 */
typedef enum {
  TERMINAL_EVENT_NONE = 0,
  TERMINAL_EVENT_START = 7,
  TERMINAL_EVENT_STOP = 8
} terminal_event_t;

#endif /* FIRMWARE_COMMON_TYPES_H */
