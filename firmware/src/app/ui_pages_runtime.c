/* 人机界面运行时间、版本、手动均流与故障监视页面。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "bsp/gpio.h"
#include "drivers/lcd.h"
#include "drivers/i2c.h"
#include "system/system.h"
#include "app/input.h"
#include "app/parameters.h"
#include "app/output_stage.h"
#include "app/language.h"
#include "app/ui_strings.h"
#include "app/ui_state_machine.h"
#include "ui_pages_internal.h"

/* 运行时间设置页面处理。 */
void ui_page_runtime_hours(key_code_t key_code) {
  volatile uint8_t *m2 = &ui_item_index;
  volatile uint32_t *tout = &ui_menu_timeout_ticks;
  volatile uint8_t *pwd_buf = password_input_buffer;

  if (key_code == 1) {

    *m2 = 0;
    while (*m2 < 6) {
      if (pwd_buf[*m2] == password_part_b[*m2]) {
        pwd_buf[*m2] = 0;
        (*m2)++;
      } else {

        display_clear();
        display_draw_string(UI_STR_PASSWORD_ERROR, 1, 4, 0);
        ui_delay_for_password_feedback();
        ui_screen_id = 2;
        *m2 = 3;
        display_clear();
        display_draw_string(UI_STR_STATIC_PAGE_TITLE, 0, 0, 0);
        display_draw_string(UI_STR_STATIC_PAGE_LINE_2, 1, 0, 0);
        display_draw_string(UI_STR_STATIC_PAGE_LINE_3, 2, 0, 0);
        display_draw_string(UI_STR_STATIC_PAGE_LINE_4, 3, 0, 1);
        return;
      }
    }

    display_clear();
    display_draw_string(UI_STR_RUNTIME_HOURS_LABEL_1, 1, 0, 0);
    ui_delay_for_password_feedback();
    display_draw_string(UI_STR_RUNTIME_HOURS_LABEL_2, 1, 0, 0);
    ui_delay_for_password_feedback();
    display_draw_string(UI_STR_RUNTIME_HOURS_LABEL_3, 1, 0, 0);
    ui_delay_for_password_feedback();
    ui_language_save(UI_LANGUAGE_CHINESE);
    i2c_write_reg(0, EEPROM_REG_BANK_A_MAGIC_FIRST);
    i2c_write_reg(0, EEPROM_REG_BANK_A_MAGIC_SECOND);
    for (;;) {
    }
  } else if (key_code == 0xe) {

    *m2 = 0;
    while (*m2 < 6) {
      if (pwd_buf[*m2] == password_part_c[*m2]) {
        pwd_buf[*m2] = 0;
        (*m2)++;
      } else {
        display_clear();
        display_draw_string(UI_STR_PASSWORD_ERROR, 1, 4, 0);
        ui_delay_for_password_feedback();
        ui_screen_id = 2;
        *m2 = 3;
        display_clear();
        display_draw_string(UI_STR_STATIC_PAGE_TITLE, 0, 0, 0);
        display_draw_string(UI_STR_STATIC_PAGE_LINE_2, 1, 0, 0);
        display_draw_string(UI_STR_STATIC_PAGE_LINE_3, 2, 0, 0);
        display_draw_string(UI_STR_STATIC_PAGE_LINE_4, 3, 0, 1);
        return;
      }
    }

    display_clear();
    display_draw_string(UI_STR_RUNTIME_HOURS_LABEL_4, 1, 0, 0);
    ui_delay_for_password_feedback();
    display_draw_string(UI_STR_RUNTIME_HOURS_LABEL_2, 1, 0, 0);
    ui_delay_for_password_feedback();
    display_draw_string(UI_STR_RUNTIME_HOURS_LABEL_3, 1, 0, 0);
    ui_delay_for_password_feedback();
    ui_language_save(UI_LANGUAGE_CHINESE);
    i2c_write_reg(0, EEPROM_REG_BANK_A_MAGIC_FIRST);
    i2c_write_reg(0, EEPROM_REG_BANK_A_MAGIC_SECOND);
    i2c_write_reg(0, EEPROM_REG_BANK_B_MAGIC_FIRST);
    i2c_write_reg(0, EEPROM_REG_BANK_B_MAGIC_SECOND);
    for (;;) {
    }
  } else if (key_code == 4) {
    *tout = 0;
    ui_screen_id = 2;
    *m2 = 3;
    parameters_sync_to_eeprom();
    display_clear();
    display_draw_string(UI_STR_STATIC_PAGE_TITLE, 0, 0, 0);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_2, 1, 0, 0);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_3, 2, 0, 0);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_4, 3, 0, 1);
    return;
  } else if (key_code > 0) {

    if (*m2 < 6) {
      pwd_buf[*m2] = (uint8_t)key_code;
      display_draw_char8(0x2a, 1, (uint8_t)(*m2 + 7), 0);
      (*m2)++;
    }
    return;
  }

  (*tout)++;
  if (*tout >= UI_IDLE_TIMEOUT_TICKS) {
    *tout = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
  return;
}

/* 运行时间查询页面处理。 */
void ui_page_runtime_query(key_code_t key_code) {
  if (key_code == 4) {
    ui_menu_timeout_ticks = 0;
    ui_screen_id = 2;
    ui_item_index = 6;
    parameters_sync_to_eeprom();
    display_clear();
    display_draw_string(UI_STR_BASIC_LABEL_05, 0, 0, 0);
    display_draw_string(UI_STR_BASIC_LABEL_06, 1, 0, 0);
    display_draw_string(UI_STR_BASIC_LABEL_07, 2, 0, 1);
    display_draw_string(UI_STR_BASIC_LABEL_08, 3, 0, 0);
    return;
  }

  if (key_code == 0x17) {
    runtime_current_hour = 0;
    runtime_current_minute = 0;
    parameter_runtime_hours = 0;
    parameter_runtime_minutes = 0;
    display_draw_uint5(runtime_current_hour, 1, 3, 0);
    display_draw_uint2(runtime_current_minute, 1, 0xa, 0);
    display_draw_uint5(parameter_runtime_hours, 3, 3, 0);
    display_draw_uint2(parameter_runtime_minutes, 3, 0xa, 0);
  }
  (ui_menu_timeout_ticks)++;
  if (ui_menu_timeout_ticks >= UI_IDLE_TIMEOUT_TICKS) {
    ui_menu_timeout_ticks = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
  return;
}

/* 版本显示页面处理。 */
void ui_page_version(key_code_t key_code) {
  if (key_code == 4) {
    ui_menu_timeout_ticks = 0;
    ui_screen_id = 2;
    ui_item_index = 7;
    parameters_sync_to_eeprom();
    display_clear();
    display_draw_string(UI_STR_BASIC_LABEL_05, 0, 0, 0);
    display_draw_string(UI_STR_BASIC_LABEL_06, 1, 0, 0);
    display_draw_string(UI_STR_BASIC_LABEL_07, 2, 0, 0);
    display_draw_string(UI_STR_BASIC_LABEL_08, 3, 0, 1);
    return;
  }
  (ui_menu_timeout_ticks)++;
  if (ui_menu_timeout_ticks >= UI_LONG_IDLE_TIMEOUT_TICKS) {
    ui_menu_timeout_ticks = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
  return;
}

/* 手动均流页面处理。 */
void ui_page_manual_balance(key_code_t key_code) {
  volatile uint8_t *bal_ang = &parameter_phase_calib;
  volatile uint8_t *bal_eep = &eeprom_shadow_phase_calib;
  volatile uint8_t *stat_l = &ui_status_mode;
  volatile uint32_t *timeout = &ui_menu_timeout_ticks;
  volatile uint8_t *scr_set = &output_enable_state;

  *scr_set = 1;
  if (key_code == 2 || key_code == 0x16) {
    *timeout = 0;
    (*bal_ang)++;
    if (*bal_ang > UI_PHASE_CALIB_MAX)
      *bal_ang = UI_PHASE_CALIB_MAX;
    display_draw_signed_angle(*bal_ang, 2, 7, 1);
  }
  if (key_code == 3 || key_code == 0x21) {
    *timeout = 0;
    if (*bal_ang < UI_PHASE_CALIB_MIN)
      *bal_ang = UI_PHASE_CALIB_MIN;
    (*bal_ang)--;
    display_draw_signed_angle(*bal_ang, 2, 7, 1);
  }

  if (output_fault_flags != 0) {
    display_draw_string(UI_STR_STATUS_FAULT, 3, 0xa, 0);
  } else {
    if (run_config_flag == 0) {
      if (*stat_l != 1) {
        *stat_l = 1;
        display_draw_string(UI_STR_STATUS_RUNNING, 3, 0xa, 0);
      }
    }
    if (run_config_flag == 1) {
      if (*stat_l != 2) {
        *stat_l = 2;
        display_draw_string(UI_STR_STATUS_OUTPUT_DISABLED, 3, 0xa, 0);
      }
    }
  }

  if (key_code == 5) {
    run_config_flag = 1;
    *timeout = 0;
  }
  if (key_code == 6) {
    run_config_flag = 0;
    *timeout = 0;
  }
  output_run_stop_preset();

  if (key_code == 4) {
    *timeout = 0;
    ui_screen_id = 2;
    ui_item_index = 8;
    display_clear();
    display_draw_string(UI_STR_MENU_MANUAL_CURRENT_BALANCE, 0, 0, 1);
    display_draw_string(UI_TEXT_MENU_LANGUAGE, 1, 0, 0);
    display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 2, 0, 0);
    display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 3, 0, 0);
    if (*bal_ang != *bal_eep) {
      *bal_eep = *bal_ang;
      i2c_write_reg(*bal_eep, EEPROM_REG_PHASE_CALIB);
    }
    run_config_flag = 0;
    output_run_stop_preset();
    *scr_set = 0;
    return;
  }

  (*timeout)++;
  if (*timeout >= UI_LONG_IDLE_TIMEOUT_TICKS) {
    *timeout = 0;
    run_config_flag = 0;
    ui_screen_id = 1;
    display_show_main_screen();
    *scr_set = 0;
  }
  return;
}

/* 运行时间清零页面处理。 */
void ui_page_runtime_clear(key_code_t key_code) {
  volatile uint32_t *timeout = &ui_menu_timeout_ticks;

  if (key_code == 4) {
    ui_screen_id = 1;
    display_show_main_screen();
    return;
  }
  if (key_code == 0x17) {
    runtime_current_hour = 0;
    runtime_current_minute = 0;
    parameter_runtime_hours = 0;
    parameter_runtime_minutes = 0;
    display_draw_uint5(runtime_current_hour, 1, 3, 0);
    display_draw_uint2(runtime_current_minute, 1, 0xa, 0);
    display_draw_uint5(parameter_runtime_hours, 3, 3, 0);
    display_draw_uint2(parameter_runtime_minutes, 3, 0xa, 0);
  }

  (*timeout)++;
  if (*timeout >= UI_IDLE_TIMEOUT_TICKS) {
    *timeout = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
  return;
}

/* 故障状态监视页面处理。 */
void ui_page_status_monitor(key_code_t key_code) {
  volatile uint32_t *timeout3 = &ui_redraw_ticks;
  volatile uint32_t *timeout = &ui_menu_timeout_ticks;

  if (key_code == 4) {
    ui_screen_id = 1;
    display_show_main_screen();
    return;
  }
  (*timeout3)++;
  if (*timeout3 > UI_STATUS_REFRESH_TICKS) {
    *timeout3 = 0;
    display_draw_string(UI_STR_STATUS_MONITOR_TITLE, 0, 4, 0);
    if (output_fault_flags == 0) {
      display_draw_string(UI_STR_STATUS_MONITOR_LABEL, 2, 0, 0);
      return;
    }

    if (output_fault_flags & FAULT_PHASE_C_LOSS)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_1, 2, 0, 0);
    if (output_fault_flags & FAULT_PHASE_B_LOSS)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_1, 2, 0, 0);
    if (output_fault_flags & FAULT_PHASE_A_LOSS)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_1, 2, 0, 0);
    if (output_fault_flags & FAULT_PHASE_IMBALANCE)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_2, 2, 0, 0);
    if (output_fault_flags & FAULT_OVERVOLTAGE)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_3, 2, 0, 0);
    if (output_fault_flags & FAULT_UNDERVOLTAGE)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_4, 2, 0, 0);
    if (output_fault_flags & FAULT_CURRENT_LIMIT)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_5, 2, 0, 0);
    if (output_fault_flags & FAULT_EXTERNAL_INPUT)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_6, 2, 0, 0);
    if (output_fault_flags & FAULT_FEEDBACK_TIMEOUT)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_7, 2, 0, 0);
    if (output_fault_flags & FAULT_SEVERE_PHASE_IMBALANCE)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_8, 2, 0, 0);
    if (output_fault_flags & FAULT_OUTPUT_TIMEOUT)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_9, 2, 0, 0);
    if (output_fault_flags & FAULT_FEEDBACK_LOSS)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_10, 2, 0, 0);
    if (output_fault_flags & FAULT_STARTUP_TIMEOUT)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_11, 2, 0, 0);
    if (output_fault_flags & FAULT_EXTERNAL_RESET)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_12, 2, 0, 0);
    if (output_fault_flags & FAULT_HARDWARE_RESET)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_13, 2, 0, 0);
    if (output_fault_flags & FAULT_EMERGENCY_STOP)
      display_draw_string(UI_STR_STATUS_MONITOR_FAULT_14, 2, 0, 0);
  }

  (*timeout)++;
  if (*timeout >= UI_IDLE_TIMEOUT_TICKS) {
    *timeout = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
  return;
}
