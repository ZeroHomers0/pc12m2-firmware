/* 人机界面 PID 设置、认证输入与语言选择页面。 */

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

/* 界面语言选择页面处理。 */
void ui_page_language(key_code_t key_code) {
  volatile uint8_t *m2 = &ui_item_index;
  volatile uint32_t *to = &ui_menu_timeout_ticks;

  if (key_code == 2 || key_code == 3) {
    *m2 = (*m2 == UI_LANGUAGE_CHINESE) ? UI_LANGUAGE_ENGLISH : UI_LANGUAGE_CHINESE;
    *to = 0;
    display_draw_string(UI_TEXT_LANGUAGE_ZH, 1, 0, *m2 == UI_LANGUAGE_CHINESE);
    display_draw_string(UI_TEXT_LANGUAGE_EN, 2, 0, *m2 == UI_LANGUAGE_ENGLISH);
  }
  if (key_code == 1)
    ui_language_save(*m2);
  if (key_code == 1 || key_code == 4) {
    ui_screen_id = 2;
    *m2 = 9;
    display_clear();
    display_draw_string(UI_STR_MENU_MANUAL_CURRENT_BALANCE, 0, 0, 0);
    display_draw_string(UI_TEXT_MENU_LANGUAGE, 1, 0, 1);
    display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 2, 0, 0);
    display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 3, 0, 0);
    return;
  }
  if (++(*to) >= UI_IDLE_TIMEOUT_TICKS) {
    *to = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
  return;
}

/* PID 参数设置页面处理。 */
void ui_page_pid(key_code_t key_code) {
  volatile uint8_t *m2 = &ui_item_index;
  volatile uint8_t *m3 = &ui_edit_mode;
  volatile uint8_t *pm = &parameter_pid_profile;
  volatile uint8_t *pBuf = &pid_active_kp;
  volatile uint8_t *iBuf = &pid_active_ki;
  volatile uint8_t *p1 = &parameter_profile1_gain_a;
  volatile uint8_t *i1 = &parameter_profile1_gain_b;
  volatile uint8_t *p2 = &parameter_profile2_gain_a;
  volatile uint8_t *i2 = &parameter_profile2_gain_b;
  volatile uint8_t *p3 = &parameter_profile3_gain_a;
  volatile uint8_t *i3 = &parameter_profile3_gain_b;
  volatile uint8_t *p4 = &parameter_profile4_gain_a;
  volatile uint8_t *i4 = &parameter_profile4_gain_b;
  volatile uint8_t *g1 = &parameter_closed_loop_upper;
  volatile uint8_t *g2 = &parameter_closed_loop_lower;
  volatile uint8_t *g3 = &parameter_closed_loop_gain_high;
  volatile uint8_t *g4 = &parameter_closed_loop_gain_mid;
  volatile uint8_t *g5 = &parameter_closed_loop_gain_low;
  volatile uint32_t *tm = &ui_menu_timeout_ticks;
  volatile uint32_t *tm3 = &ui_redraw_ticks;

  if (key_code == 1) {
    *tm = 0;
    (*m3)++;
    if (*m3 > 1)
      *m3 = 0;
    if (*m3 == 0)
      *tm3 = UI_BLINK_START_TICKS;
    if (*m3 == 1)
      *tm3 = UI_BLINK_PERIOD_TICKS;
  }

  else if (key_code == 4) {
    *tm = 0;
    ui_screen_id = 2;
    *m2 = 4;
    parameters_sync_to_eeprom();
    display_clear();
    display_draw_string(UI_STR_BASIC_LABEL_05, 0, 0, 1);
    display_draw_string(UI_STR_BASIC_LABEL_06, 1, 0, 0);
    display_draw_string(UI_STR_BASIC_LABEL_07, 2, 0, 0);
    display_draw_string(UI_STR_BASIC_LABEL_08, 3, 0, 0);
    if (*pm == 1) {
      *pBuf = *p1;
      *iBuf = *i1;
    }
    if (*pm == 2) {
      *pBuf = *p2;
      *iBuf = *i2;
    }
    if (*pm == 3) {
      *pBuf = *p3;
      *iBuf = *i3;
    }
    if (*pm == 4) {
      *pBuf = *p4;
      *iBuf = *i4;
    }
  }

  if ((key_code == 2 || key_code == 3) && *m3 == 0 && *pm == 4) {
    *tm = 0;
    if (key_code == 3) {
      (*m2)++;
      if (*m2 > 8)
        *m2 = 8;
    }
    if (key_code == 2) {
      if (*m2 > 0)
        (*m2)--;
    }

    if (*m2 < 4) {
      display_draw_string(UI_STR_BASIC_PID_GROUP_LABEL_01, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_PID_GROUP_LABEL_02, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_PID_GROUP_LABEL_03, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_PID_GROUP_LABEL_04, 3, 0, 0);
    }
    if (*m2 >= 4 && *m2 < 8) {
      display_draw_string(UI_STR_PID_PAGE_LABEL_01, 0, 0, 0);
      display_draw_string(UI_STR_PID_PAGE_LABEL_02, 1, 0, 0);
      display_draw_string(UI_STR_PID_PAGE_LABEL_03, 2, 0, 0);
      display_draw_string(UI_STR_PID_PAGE_LABEL_04, 3, 0, 0);
    }
    if (*m2 >= 8 && *m2 < 0xc) {
      display_draw_string(UI_STR_PID_PAGE_SHARED, 0, 0, 0);
      display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 1, 0, 0);
      display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 2, 0, 0);
      display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 3, 0, 0);
    }
    *tm3 = UI_BLINK_START_TICKS;
  }

  if ((key_code == 2 || key_code == 0x16 || key_code == 3 || key_code == 0x21) && *m3 == 1) {
    if (key_code == 3 || key_code == 0x21) {

      *tm = 0;
      if (*m2 == 0) {
        (*pm)++;
        if (*pm >= 4)
          *pm = 4;
      }
      if (*m2 == 1 && *pm == 4) {
        if (*p4 > 1)
          (*p4)--;
      }
      if (*m2 == 2 && *pm == 4) {
        if (*i4 > 1)
          (*i4)--;
      }
      if (*m2 == 4) {
        if (*g1 > 1)
          (*g1)--;
      }
      if (*m2 == 5) {
        if (*g2 > 1)
          (*g2)--;
      }
      if (*m2 == 6) {
        if (*g3 > 1)
          (*g3)--;
      }
      if (*m2 == 7) {
        if (*g4 > 1)
          (*g4)--;
      }
      if (*m2 == 8) {
        if (*g5 > 1)
          (*g5)--;
      }
    } else {

      *tm = 0;
      if (*m2 == 0) {
        if (*pm > 1)
          (*pm)--;
      }
      if (*m2 == 1 && *pm == 4) {
        (*p4)++;
        if (*p4 >= UI_PID_GAIN_MAX)
          *p4 = UI_PID_GAIN_MAX;
      }
      if (*m2 == 2 && *pm == 4) {
        (*i4)++;
        if (*i4 >= UI_PID_GAIN_MAX)
          *i4 = UI_PID_GAIN_MAX;
      }
      if (*m2 == 4) {
        (*g1)++;
        if (*g1 >= UI_CLOSED_LOOP_UPPER_MAX)
          *g1 = UI_BLINK_START_TICKS;
      }
      if (*m2 == 5) {
        (*g2)++;
        if (*g2 > *g1)
          *g2 = *g1;
      }
      if (*m2 == 6) {
        (*g3)++;
        if (*g3 >= UI_CLOSED_LOOP_UPPER_MAX)
          *g3 = UI_BLINK_START_TICKS;
      }
      if (*m2 == 7) {
        (*g4)++;
        if (*g4 > *g3)
          *g4 = *g3;
      }
      if (*m2 == 8) {
        (*g5)++;
        if (*g5 > *g4)
          *g5 = *g4;
      }
    }
    *tm3 = UI_BLINK_START_TICKS;
  }

  (*tm3)++;
  if (*tm3 == UI_BLINK_ON_TICKS) {
    if (*m2 < 4) {

      if (*m2 == 0) {
        if (*pm == 1)
          display_draw_string(UI_STR_PID_PROFILE_1, 0, 0xb, 1);
        if (*pm == 2)
          display_draw_string(UI_STR_PID_PROFILE_2, 0, 0xb, 1);
        if (*pm == 3)
          display_draw_string(UI_STR_PID_PROFILE_3, 0, 0xb, 1);
        if (*pm == 4)
          display_draw_string(UI_STR_PID_PROFILE_4, 0, 0xb, 1);
      } else {
        if (*pm == 1)
          display_draw_string(UI_STR_PID_PROFILE_1, 0, 0xb, 0);
        if (*pm == 2)
          display_draw_string(UI_STR_PID_PROFILE_2, 0, 0xb, 0);
        if (*pm == 3)
          display_draw_string(UI_STR_PID_PROFILE_3, 0, 0xb, 0);
        if (*pm == 4)
          display_draw_string(UI_STR_PID_PROFILE_4, 0, 0xb, 0);
      }

      if (*m2 == 1) {
        if (*pm == 1)
          display_draw_uint4(*p1, 1, 0xb, 1);
        if (*pm == 2)
          display_draw_uint4(*p2, 1, 0xb, 1);
        if (*pm == 3)
          display_draw_uint4(*p3, 1, 0xb, 1);
        if (*pm == 4)
          display_draw_uint4(*p4, 1, 0xb, 1);
      } else {
        if (*pm == 1)
          display_draw_uint4(*p1, 1, 0xb, 0);
        if (*pm == 2)
          display_draw_uint4(*p2, 1, 0xb, 0);
        if (*pm == 3)
          display_draw_uint4(*p3, 1, 0xb, 0);
        if (*pm == 4)
          display_draw_uint4(*p4, 1, 0xb, 0);
      }

      if (*m2 == 2) {
        if (*pm == 1)
          display_draw_uint4(*i1, 2, 0xb, 1);
        if (*pm == 2)
          display_draw_uint4(*i2, 2, 0xb, 1);
        if (*pm == 3)
          display_draw_uint4(*i3, 2, 0xb, 1);
        if (*pm == 4)
          display_draw_uint4(*i4, 2, 0xb, 1);
      } else {
        if (*pm == 1)
          display_draw_uint4(*i1, 2, 0xb, 0);
        if (*pm == 2)
          display_draw_uint4(*i2, 2, 0xb, 0);
        if (*pm == 3)
          display_draw_uint4(*i3, 2, 0xb, 0);
        if (*pm == 4)
          display_draw_uint4(*i4, 2, 0xb, 0);
      }
    } else if (*m2 >= 4 && *m2 < 8) {

      if (*m2 == 4)
        display_draw_uint4(*g1, 0, 0xb, 1);
      else
        display_draw_uint4(*g1, 0, 0xb, 0);
      if (*m2 == 5)
        display_draw_uint4(*g2, 1, 0xb, 1);
      else
        display_draw_uint4(*g2, 1, 0xb, 0);
      if (*m2 == 6)
        display_draw_uint4(*g3, 2, 0xb, 1);
      else
        display_draw_uint4(*g3, 2, 0xb, 0);
      if (*m2 == 7)
        display_draw_uint4(*g4, 3, 0xb, 1);
      else
        display_draw_uint4(*g4, 3, 0xb, 0);
    } else if (*m2 >= 8 && *m2 < 0xc) {

      if (*m2 == 8)
        display_draw_uint4(*g5, 0, 0xb, 1);
      else
        display_draw_uint4(*g5, 0, 0xb, 0);
    }
  }

  if (*tm3 > UI_BLINK_PERIOD_TICKS) {
    *tm3 = 0;
    if (*m3 == 0)
      return;

    if (*m2 == 0)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
    if (*m2 == 1)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 1, 0xb, 0);
    if (*m2 == 2)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 2, 0xb, 0);
    if (*m2 == 3)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 3, 0xb, 0);
    if (*m2 == 4)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
    if (*m2 == 5)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 1, 0xb, 0);
    if (*m2 == 6)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 2, 0xb, 0);
    if (*m2 == 7)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 3, 0xb, 0);
    if (*m2 == 8)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
  }

  (*tm)++;
  if (*tm >= UI_VERY_LONG_IDLE_TIMEOUT_TICKS) {
    *tm = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
  return;
}

/* 认证输入及运行控制页面处理。 */
void ui_page_authentication(key_code_t key_code) {
  volatile uint32_t *t2 = &ui_password_timeout_ticks;

  if (key_code == 4) {
    ui_screen_id = 1;
    display_show_main_screen();
    ui_menu_timeout_ticks = 0;
    return;
  }

  if (key_code == 1 && run_config_flag == 0) {
    display_clear();
    ui_screen_id = 0xa;
    ui_item_index = 0;
    ui_menu_timeout_ticks = 0;
    *t2 = UI_CALIBRATION_TIMEOUT_TICKS;
    ui_refresh_counter = 0;
    display_draw_string(UI_STR_MAIN_CALIBRATION_LABEL, 1, 0, 0);
    display_draw_string(UI_STR_MAIN_CALIBRATION_VALUE, 3, 7, 0);
    return;
  }

  (ui_refresh_counter)++;
  if (ui_refresh_counter >= UI_IDLE_REFRESH_TICKS) {
    ui_refresh_counter = 0;
    display_draw_uint4(adc_output_current_a, 0, 9, 0);
    display_draw_uint4(adc_output_current_b, 1, 9, 0);
    display_draw_uint4(adc_output_current_c, 2, 9, 0);
    if (output_fault_flags != 0) {
      ui_status_mode = 0;
      display_draw_string(UI_STR_STATUS_FAULT, 3, 0xa, 0);
    } else if (run_config_flag == 0 && ui_status_mode != 1) {
      ui_status_mode = 1;
      display_draw_string(UI_STR_STATUS_RUNNING, 3, 0xa, 0);
    }
    if (parameter_control_mode == 0) {
      if (ui_mode_line_state != 1) {
        ui_mode_line_state = 1;
        bsp_gpio_p1_20_set(1);
        bsp_gpio_p1_21_set(0);
        display_draw_string(UI_STR_CONTROL_MODE_VOLTAGE, 3, 0, 0);
      }
    }
    if (parameter_control_mode == 1) {
      if (ui_mode_line_state != 2) {
        ui_mode_line_state = 2;
        bsp_gpio_p1_20_set(0);
        bsp_gpio_p1_21_set(1);
        display_draw_string(UI_STR_CONTROL_MODE_CURRENT, 3, 0, 0);
      }
    }
    if (parameter_control_mode == 2) {
      if (ui_mode_line_state != 3) {
        ui_mode_line_state = 3;
        bsp_gpio_p1_20_set(0);
        bsp_gpio_p1_21_set(0);
        display_draw_string(UI_STR_CONTROL_MODE_MANUAL, 3, 0, 0);
      }
    }
  }

  debounce_p117_result = input_debounce_p117();
  if (output_fault_flags != 0 && debounce_p117_result == 2 && parameter_auxiliary_mode == 0) {
    output_fault_flags = 0;
    run_config_flag = 0;
    stop_active = 1;
    run_active = 0;
    display_draw_string(UI_STR_RESETTING, 3, 0xa, 0);
    delay_loop_outer_ticks = 0;
    do {
      delay_loop_inner_ticks = 0;
      do {
        (delay_loop_inner_ticks)++;
      } while (delay_loop_inner_ticks < UI_WATCHDOG_DELAY_INNER_SLOW_TICKS);
      watchdog_feed();
      (delay_loop_outer_ticks)++;
    } while (delay_loop_outer_ticks < UI_WATCHDOG_DELAY_OUTER_SHORT_TICKS);
    display_draw_string(UI_STR_RESTARTING, 3, 0xa, 0);
    delay_loop_outer_ticks = 0;
    do {
      delay_loop_inner_ticks = 0;
      do {
        (delay_loop_inner_ticks)++;
      } while (delay_loop_inner_ticks < UI_WATCHDOG_DELAY_INNER_SLOW_TICKS);
      watchdog_feed();
      (delay_loop_outer_ticks)++;
    } while (delay_loop_outer_ticks < UI_WATCHDOG_DELAY_OUTER_SHORT_TICKS);
    for (;;) {
    }
  }
  if (parameter_auxiliary_mode == 1) {
    if (debounce_p117_result != 2 && ui_mode_line_state != 1) {
      ui_mode_line_state_2 = 1;
      parameter_control_mode = 0;
      bsp_gpio_p1_20_set(1);
      bsp_gpio_p1_21_set(0);
      display_draw_string(UI_STR_CONTROL_MODE_VOLTAGE, 3, 0, 0);
    }
    if (debounce_p117_result == 2 && ui_mode_line_state != 2) {
      ui_mode_line_state_2 = 2;
      parameter_control_mode = 1;
      bsp_gpio_p1_20_set(0);
      bsp_gpio_p1_21_set(1);
      display_draw_string(UI_STR_CONTROL_MODE_CURRENT, 3, 0, 0);
    }
  }
  if (parameter_auxiliary_mode == 2) {
    if (debounce_p117_result != 2)
      reset_action_latch = 0;
    if (debounce_p117_result == 2)
      reset_action_latch = 1;
  }

  debounce_p117_result = input_debounce_p06();
  if (output_fault_flags == 0 && debounce_p117_result == 2 && parameter_emergency_stop == 0) {
    run_request = 1;
    run_config_flag = 0;
    stop_active = 1;
    run_active = 0;
    if (stop_message_shown == 0) {
      display_draw_string(UI_STR_STATUS_RUNNING, 3, 0xa, 0);
      stop_message_shown = 1;
    }
    return;
  }
  if (parameter_emergency_stop == 1) {
    if (debounce_p117_result != 2 && ui_mode_line_state != 1) {
      ui_mode_line_state_2 = 1;
      parameter_control_mode = 0;
      bsp_gpio_p1_20_set(1);
      bsp_gpio_p1_21_set(0);
      display_draw_string(UI_STR_CONTROL_MODE_VOLTAGE, 3, 0, 0);
    }
    if (debounce_p117_result == 2 && ui_mode_line_state != 2) {
      ui_mode_line_state_2 = 2;
      parameter_control_mode = 1;
      bsp_gpio_p1_20_set(0);
      bsp_gpio_p1_21_set(1);
      display_draw_string(UI_STR_CONTROL_MODE_CURRENT, 3, 0, 0);
    }
  }
  if (parameter_emergency_stop == 2) {
    if (debounce_p117_result != 2)
      reset_action_latch = 0;
    if (debounce_p117_result == 2)
      reset_action_latch = 1;
  }
  if (parameter_auxiliary_mode != 2 && parameter_emergency_stop != 2)
    reset_action_latch = 0;

  input_terminal_event = input_scan_run_stop();

  if (output_fault_flags == 0 && run_active == 0 && run_enable_flag == 1 &&
      parameter_control_method == 0) {
    run_active = 1;
    stop_active = 0;
    run_request = 0;
    run_config_flag = 1;
    stop_message_shown = 0;
    runtime_tick = 0;
    runtime_current_minute = 0;
    runtime_current_hour = 0;
    display_draw_string(UI_STR_STATUS_OUTPUT_DISABLED, 3, 0xa, 0);
  }

  if (output_fault_flags == 0 && stop_active == 0 && run_enable_flag == 0 &&
      parameter_control_method == 0) {
    stop_active = 1;
    run_active = 0;
    run_config_flag = 0;
    display_draw_string(UI_STR_STATUS_RUNNING, 3, 0xa, 0);
  }
  if (run_config_flag == 0 && parameter_control_method != 0)
    run_enable_flag = 0;

  if (output_fault_flags == 0 && run_active == 0) {
    if (key_code == 5 || input_terminal_event == TERMINAL_EVENT_START) {
      if (parameter_start_mode == 0 ||
          (input_terminal_event == TERMINAL_EVENT_START && parameter_start_mode == 1 &&
           parameter_control_method != 0)) {
        run_enable_flag = 1;
        run_active = 1;
        stop_active = 0;
        run_request = 0;
        run_config_flag = 1;
        stop_message_shown = 0;
        runtime_tick = 0;
        runtime_current_minute = 0;
        runtime_current_hour = 0;
        display_draw_string(UI_STR_STATUS_OUTPUT_DISABLED, 3, 0xa, 0);
      }
    }
  }

  if (output_fault_flags == 0 && stop_active == 0) {
    if (key_code == 6 || input_terminal_event == TERMINAL_EVENT_STOP) {
      if (parameter_start_mode == 0 ||
          (input_terminal_event == TERMINAL_EVENT_STOP && parameter_start_mode == 1 &&
           parameter_control_method != 0)) {
        run_enable_flag = 0;
        stop_active = 1;
        run_active = 0;
        run_config_flag = 0;
        display_draw_string(UI_STR_STATUS_RUNNING, 3, 0xa, 0);
      }
    }
  }

  if (parameter_control_method == 0) {
    adc_reference_output = control_source_value;
    if (parameter_control_mode == 0)
      calculated_amplitude = (control_source_value * parameter_voltage_range) / 1000;
    if (parameter_control_mode == 1)
      calculated_amplitude = (control_source_value * parameter_current_range) / 1000;
    output_amplitude_value = calculated_amplitude;
    adc_gain_b_output = calculated_amplitude;
  }
  if (parameter_control_method == 1)
    output_amplitude_value = adc_gain_b_output;
  if (parameter_control_method == 2) {
    if (key_code == 2 || key_code == 0x16) {
      (parameter_edit_value)++;
      if (parameter_edit_value >= UI_REFERENCE_VALUE_MAX)
        parameter_edit_value = UI_REFERENCE_VALUE_MAX;
      if (parameter_edit_value <= 0xa)
        parameter_edit_value = 0xa;
      display_draw_fixed_1dec(parameter_edit_value, 0, 9, 0);
    }
    if (key_code == 3 || key_code == 0x21) {
      if (parameter_edit_value <= 0xa)
        parameter_edit_value = 1;
      (parameter_edit_value)--;
      display_draw_fixed_1dec(parameter_edit_value, 0, 9, 0);
    }
    adc_reference_output = parameter_edit_value;
    if (parameter_control_mode == 0)
      manual_amplitude_scaled = (parameter_edit_value * parameter_voltage_range) / 1000;
    if (parameter_control_mode == 1)
      manual_amplitude_scaled = (parameter_edit_value * parameter_current_range) / 1000;
    output_amplitude_value = manual_amplitude_scaled;
    adc_gain_b_output = manual_amplitude_scaled;
  }
  (ui_menu_timeout_ticks)++;
  if (ui_menu_timeout_ticks >= UI_IDLE_TIMEOUT_TICKS) {
    ui_menu_timeout_ticks = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
}
