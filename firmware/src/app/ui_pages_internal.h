/* 人机界面页面处理函数与共享辅助接口（模块内部使用）。 */
#ifndef FIRMWARE_APP_UI_PAGES_INTERNAL_H
#define FIRMWARE_APP_UI_PAGES_INTERNAL_H

#include "common/types.h"

/* 界面页面时间节拍、超时、闪烁与参数编辑上限。 */
enum {
  UI_BACKLIGHT_IDLE_TICKS = 10000,
  UI_IDLE_TIMEOUT_TICKS = 0x1388,
  UI_LONG_IDLE_TIMEOUT_TICKS = 0x3a98,
  UI_VERY_LONG_IDLE_TIMEOUT_TICKS = 0xc350,
  UI_IDLE_REFRESH_TICKS = 0x15e,
  UI_CALIBRATION_TIMEOUT_TICKS = 0x3c,
  UI_CALIBRATION_REFRESH_TICKS = 0x1f4,
  UI_BLINK_START_TICKS = 0xfa,
  UI_BLINK_ON_TICKS = 0xfb,
  UI_BLINK_PERIOD_TICKS = 0x1f4,
  UI_STATUS_REFRESH_TICKS = 0xfa,
  UI_WATCHDOG_DELAY_INNER_FAST_TICKS = 0x3e8,
  UI_WATCHDOG_DELAY_INNER_SLOW_TICKS = 0x7d0,
  UI_WATCHDOG_DELAY_OUTER_SHORT_TICKS = 0xbb8,
  UI_WATCHDOG_DELAY_OUTER_LONG_TICKS = 0x2710,
  UI_MINUTES_PER_HOUR = 60,
  UI_RUNTIME_TICK_PERIOD_TICKS = 0x7530,
  UI_PHASE_LOSS_CHECK_INTERVAL_TICKS = 0x64,
  UI_PARAMETER_RANGE_MAX = 0x1770,
  UI_PARAMETER_TIME_MAX = 0xc8,
  UI_MASTER_SLAVE_OFFSET_MIN = 0x28,
  UI_MASTER_SLAVE_OFFSET_MAX = 0xa0,
  UI_PHASE_BALANCE_MAX = 0x3c,
  UI_CLOSED_LOOP_UPPER_MAX = 0xfa,
  UI_PID_GAIN_MAX = 0x80,
  UI_PHASE_CALIB_MIN = 2,
  UI_PHASE_CALIB_MAX = 0xc7,
  UI_CALIBRATION_MIN = 0xdac,
  UI_CALIBRATION_MAX = 0x1194,
  UI_FREQUENCY_ADJUST_MIN = 0x45,
  UI_FREQUENCY_ADJUST_MAX = 0x2b0,
  UI_SLAVE_ADDRESS_MAX = 0xf6,
  UI_REFERENCE_VALUE_MAX = 0x3e8
};

void ui_delay_for_password_feedback(void);
void ui_draw_protection_parameter_page(uint32_t item_index);
void ui_page_authentication(key_code_t key_code);
void ui_page_basic_parameter_edit(key_code_t key_code);
void ui_page_basic_parameters(key_code_t key_code);
void ui_page_calibration_active(key_code_t key_code);
void ui_page_calibration_menu(key_code_t key_code);
void ui_page_calibration_result(key_code_t key_code);
void ui_page_communication(key_code_t key_code);
void ui_page_language(key_code_t key_code);
void ui_page_main(key_code_t key_code);
void ui_page_manual_balance(key_code_t key_code);
void ui_page_phase_calibration(key_code_t key_code);
void ui_page_pid(key_code_t key_code);
void ui_page_protection(key_code_t key_code);
void ui_page_runtime_clear(key_code_t key_code);
void ui_page_runtime_hours(key_code_t key_code);
void ui_page_runtime_query(key_code_t key_code);
void ui_page_status_monitor(key_code_t key_code);
void ui_page_version(key_code_t key_code);

#endif /* FIRMWARE_APP_UI_PAGES_INTERNAL_H */
