/* 人机界面主运行与密码/标定入口页面。 */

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

/* 主运行界面处理。 */
void ui_page_main(key_code_t key_code) {
  if (key_code == 0x17 && run_config_flag == 0) {
    ui_screen_id = 0xc;
    ui_item_index = 0;
    ui_menu_timeout_ticks = 0;
    display_clear();
    display_draw_string(UI_STR_MAIN_RUNTIME_LABEL_1, 0, 0, 0);
    display_draw_string(UI_STR_MAIN_RUNTIME_LABEL_2, 1, 0, 0);
    display_draw_string(UI_STR_MAIN_RUNTIME_LABEL_3, 2, 0, 0);
    display_draw_string(UI_STR_MAIN_RUNTIME_LABEL_2, 3, 0, 0);
    display_draw_uint5(runtime_current_hour, 1, 3, 0);
    display_draw_uint2(runtime_current_minute, 1, 0xa, 0);
    display_draw_uint5(parameter_runtime_hours, 3, 3, 0);
    display_draw_uint2(parameter_runtime_minutes, 3, 0xa, 0);
    return;
  }

  if (key_code == 1 && run_config_flag == 0) {
    ui_screen_id = 0xa;
    ui_item_index = 0;
    ui_menu_timeout_ticks = 0;
    ui_password_timeout_ticks = UI_CALIBRATION_TIMEOUT_TICKS;
    ui_refresh_counter = 0;
    display_clear();
    display_draw_string(UI_STR_MAIN_CALIBRATION_LABEL, 1, 0, 0);
    display_draw_string(UI_STR_MAIN_CALIBRATION_VALUE, 3, 7, 0);
    return;
  }

  if (key_code == 0xe) {
    ui_screen_id = 0x62;
    ui_item_index = 0;
    ui_menu_timeout_ticks = 0;
    ui_password_timeout_ticks = UI_CALIBRATION_TIMEOUT_TICKS;
    ui_refresh_counter = 0;
    display_clear();
    display_draw_string(UI_STR_MAIN_RESET_LABEL, 0, 0, 0);
    display_draw_string(UI_STR_MAIN_RESTART_LABEL, 1, 0, 0);
    display_draw_string(UI_STR_MAIN_CALIBRATION_VALUE, 3, 7, 0);
    return;
  }

  if (key_code == 4 && run_config_flag == 0 && output_fault_flags != 0) {
    ui_screen_id = 0x14;
    ui_item_index = 0;
    ui_menu_timeout_ticks = 0;
    ui_redraw_ticks = UI_BLINK_PERIOD_TICKS;
    display_clear();
    return;
  }

  (ui_refresh_counter)++;
  if (ui_refresh_counter >= UI_IDLE_REFRESH_TICKS) {
    ui_refresh_counter = 0;
    if (parameter_control_method == 0)
      display_draw_fixed_1dec(control_source_value, 0, 9, 0);
    if (parameter_control_method == 1)
      display_draw_fixed_1dec(adc_reference_output, 0, 9, 0);
    if (parameter_control_method == 2)
      display_draw_fixed_1dec(parameter_edit_value, 0, 9, 0);
    display_draw_uint4(adc_voltage_output, 1, 9, 0);
    display_draw_uint4(adc_field_output, 2, 9, 0);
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

  return;
}

/* 初始（校准）密码输入页面处理。 */
void ui_page_calibration_menu(key_code_t key_code) {
  volatile uint32_t *t2 = &ui_password_timeout_ticks;
  volatile uint32_t *idle = &ui_refresh_counter;

  if (key_code == 1) {
    ui_item_index = 0;
    while (ui_item_index < 6) {
      if (password_input_buffer[ui_item_index] == password_part_a[ui_item_index]) {
        password_input_buffer[ui_item_index] = 0;
        (ui_item_index)++;
      } else {
        display_clear();
        display_draw_string(UI_STR_PASSWORD_ERROR, 1, 4, 0);
        ui_delay_for_password_feedback();
        ui_screen_id = 1;
        display_show_main_screen();
        return;
      }
    }
    ui_screen_id = 2;
    ui_item_index = 0;
    display_show_static_screen();
    return;
  }
  if (key_code == 4) {
    ui_screen_id = 1;
    display_show_main_screen();
    return;
  }
  if (key_code > 0) {
    if (ui_item_index < 6) {
      password_input_buffer[ui_item_index] = (uint8_t)key_code;
      display_draw_char8(0x2a, 1, (uint8_t)(ui_item_index + 7), 0);
      (ui_item_index)++;
    }
    return;
  }

  (*idle)++;
  if (*idle >= UI_CALIBRATION_REFRESH_TICKS) {
    *idle = 0;
    (*t2)--;
    display_draw_number3((uint8_t)(*t2), 3, 6, 0);
    if (*t2 == 0) {
      ui_screen_id = 1;
      display_show_main_screen();
      return;
    }
  }
  return;
}

/* 二级（校准）密码输入页面处理。 */
void ui_page_calibration_active(key_code_t key_code) {
  volatile uint32_t *t2 = &ui_password_timeout_ticks;
  volatile uint32_t *idle = &ui_refresh_counter;

  if (key_code == 1) {
    ui_item_index = 0;
    while (ui_item_index < 6) {
      if (password_input_buffer[ui_item_index] == password_part_c[ui_item_index]) {
        password_input_buffer[ui_item_index] = 0;
        (ui_item_index)++;
      } else {
        display_clear();
        display_draw_string(UI_STR_PASSWORD_ERROR, 1, 4, 0);
        ui_delay_for_password_feedback();
        ui_screen_id = 1;
        display_show_main_screen();
        return;
      }
    }
    ui_screen_id = 0x63;
    ui_item_index = 0;
    display_clear();
    display_show_calibration_screen();
    return;
  }
  if (key_code == 4) {
    ui_screen_id = 1;
    display_show_main_screen();
    return;
  }
  if (key_code > 0) {
    if (ui_item_index < 6) {
      password_input_buffer[ui_item_index] = (uint8_t)key_code;
      display_draw_char8(0x2a, 1, (uint8_t)(ui_item_index + 7), 0);
      (ui_item_index)++;
    }
    return;
  }

  (*idle)++;
  if (*idle >= UI_CALIBRATION_REFRESH_TICKS) {
    *idle = 0;
    (*t2)--;
    display_draw_number3((uint8_t)(*t2), 3, 6, 0);
    if (*t2 == 0) {
      ui_screen_id = 1;
      display_show_main_screen();
      return;
    }
  }
  return;
}

/* 标定参数设置页面处理。 */
void ui_page_calibration_result(key_code_t key_code) {
  volatile uint8_t *m25 = &ui_item_index;
  volatile uint8_t *m26 = &ui_edit_mode;
  volatile uint32_t *w44 = &ui_menu_timeout_ticks;
  volatile uint32_t *w58 = &ui_redraw_ticks;

  if (key_code == 1) {
    *w44 = 0;
    (*m26)++;
    if (*m26 > 1)
      *m26 = 0;
    if (*m26 == 0)
      *w58 = UI_BLINK_START_TICKS;
    if (*m26 == 1)
      *w58 = UI_BLINK_PERIOD_TICKS;
  }

  if (key_code == 4) {
    *w44 = 0;
    parameters_sync_to_eeprom();
    ui_screen_id = 1;
    display_show_main_screen();
  }

  if (key_code == 2 || key_code == 3) {
    if (*m26 == 0) {
      *w44 = 0;
      if (key_code == 3) {
        (*m25)++;
        if (*m25 > 0xa)
          *m25 = 0xa;
      }
      if (key_code == 2) {
        if (*m25 > 0)
          (*m25)--;
      }
      if (*m25 < 4) {
        display_draw_string(UI_STR_CALIBRATION_PAGE_TITLE, 0, 0, 0);
        display_draw_string(UI_STR_CALIBRATION_PAGE_LINE_2, 1, 0, 0);
        display_draw_string(UI_STR_CALIBRATION_PAGE_LINE_3, 2, 0, 0);
        display_draw_string(UI_STR_CALIBRATION_PAGE_LINE_4, 3, 0, 0);
      }
      if (*m25 >= 4 && *m25 < 8) {
        display_draw_string(UI_STR_CALIBRATION_RESULT_TITLE_1, 0, 0, 0);
        display_draw_string(UI_STR_CALIBRATION_RESULT_TITLE_2, 1, 0, 0);
        display_draw_string(UI_STR_CALIBRATION_RESULT_TITLE_3, 2, 0, 0);
        display_draw_string(UI_STR_CALIBRATION_RESULT_TITLE_4, 3, 0, 0);
      }
      if (*m25 >= 8 && *m25 < 0xc) {
        display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_1, 0, 0, 0);
        display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_2, 1, 0, 0);
        display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_3, 2, 0, 0);
        display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 3, 0, 0);
      }
      *w58 = UI_BLINK_START_TICKS;
    }
  }

  if (key_code == 2 || key_code == 0x16 || key_code == 3 || key_code == 0x21) {
    if (*m26 == 1) {
      if (key_code == 2 || key_code == 0x16) {
        *w44 = 0;
        if (*m25 == 0) {
          (parameter_current_calibration_a)++;
          if (parameter_current_calibration_a > UI_CALIBRATION_MAX)
            parameter_current_calibration_a = UI_CALIBRATION_MAX;
        }
        if (*m25 == 1) {
          (parameter_current_calibration_b)++;
          if (parameter_current_calibration_b > UI_CALIBRATION_MAX)
            parameter_current_calibration_b = UI_CALIBRATION_MAX;
        }
        if (*m25 == 2) {
          (parameter_current_calibration_c)++;
          if (parameter_current_calibration_c > UI_CALIBRATION_MAX)
            parameter_current_calibration_c = UI_CALIBRATION_MAX;
        }
        if (*m25 == 3) {
          (parameter_field_calibration)++;
          if (parameter_field_calibration > UI_CALIBRATION_MAX)
            parameter_field_calibration = UI_CALIBRATION_MAX;
        }
        if (*m25 == 4) {
          (parameter_voltage_calibration)++;
          if (parameter_voltage_calibration > UI_CALIBRATION_MAX)
            parameter_voltage_calibration = UI_CALIBRATION_MAX;
        }
        if (*m25 == 5) {
          (parameter_emergency_stop)++;
          if (parameter_emergency_stop > 2)
            parameter_emergency_stop = 2;
        }
        if (*m25 == 6) {
          (parameter_auxiliary_mode)++;
          if (parameter_auxiliary_mode > 2)
            parameter_auxiliary_mode = 2;
        }
        if (*m25 == 7) {
          (parameter_feedback_mode)++;
          if (parameter_feedback_mode > 1)
            parameter_feedback_mode = 1;
        }
        if (*m25 == 8) {
          (parameter_input_mode)++;
          if (parameter_input_mode > 1)
            parameter_input_mode = 1;
        }
        if (*m25 == 9) {
          (parameter_output_phase)++;
          if (parameter_output_phase > 1)
            parameter_output_phase = 1;
        }
        if (*m25 == 0xa) {
          (parameter_start_phase)++;
          if (parameter_start_phase > OUTPUT_ANGLE_FULL_DEG)
            parameter_start_phase = OUTPUT_ANGLE_FULL_DEG;
        }
      }
      if (key_code == 3 || key_code == 0x21) {
        *w44 = 0;
        if (*m25 == 0) {
          if (parameter_current_calibration_a > UI_CALIBRATION_MIN)
            (parameter_current_calibration_a)--;
        }
        if (*m25 == 1) {
          if (parameter_current_calibration_b > UI_CALIBRATION_MIN)
            (parameter_current_calibration_b)--;
        }
        if (*m25 == 2) {
          if (parameter_current_calibration_c > UI_CALIBRATION_MIN)
            (parameter_current_calibration_c)--;
        }
        if (*m25 == 3) {
          if (parameter_field_calibration > UI_CALIBRATION_MIN)
            (parameter_field_calibration)--;
        }
        if (*m25 == 4) {
          if (parameter_voltage_calibration > UI_CALIBRATION_MIN)
            (parameter_voltage_calibration)--;
        }
        if (*m25 == 5) {
          if (parameter_emergency_stop > 0)
            (parameter_emergency_stop)--;
        }
        if (*m25 == 6) {
          if (parameter_auxiliary_mode > 0)
            (parameter_auxiliary_mode)--;
        }
        if (*m25 == 7) {
          if (parameter_feedback_mode > 0)
            (parameter_feedback_mode)--;
        }
        if (*m25 == 8) {
          if (parameter_input_mode > 0)
            (parameter_input_mode)--;
        }
        if (*m25 == 9) {
          if (parameter_output_phase > 0)
            (parameter_output_phase)--;
        }
        if (*m25 == 0xa) {
          if (parameter_start_phase > 0)
            (parameter_start_phase)--;
        }
      }
      *w58 = UI_BLINK_START_TICKS;
    }
  }

  (*w58)++;

  if (*w58 == UI_BLINK_ON_TICKS) {
    if (*m25 < 4) {
      display_draw_uint4(parameter_current_calibration_a, 0, 0xb, (*m25 == 0) ? 1 : 0);
      display_draw_uint4(parameter_current_calibration_b, 1, 0xb, (*m25 == 1) ? 1 : 0);
      display_draw_uint4(parameter_current_calibration_c, 2, 0xb, (*m25 == 2) ? 1 : 0);
      display_draw_uint4(parameter_field_calibration, 3, 0xb, (*m25 == 3) ? 1 : 0);
    } else if (*m25 >= 4 && *m25 < 8) {

      display_draw_uint4(parameter_voltage_calibration, 0, 0xb, (*m25 == 4) ? 1 : 0);

      if (parameter_emergency_stop == 0)
        display_draw_string(UI_STR_EMERGENCY_STOP_OFF, 1, 0xb, (*m25 == 5) ? 1 : 0);
      else if (parameter_emergency_stop == 1)
        display_draw_string(UI_STR_EMERGENCY_STOP_ON, 1, 0xb, (*m25 == 5) ? 1 : 0);
      else if (parameter_emergency_stop == 2)
        display_draw_string(UI_STR_EMERGENCY_STOP_AUTO, 1, 0xb, (*m25 == 5) ? 1 : 0);

      if (parameter_auxiliary_mode == 0)
        display_draw_string(UI_STR_AUXILIARY_MODE_OFF, 2, 0xb, (*m25 == 6) ? 1 : 0);
      else if (parameter_auxiliary_mode == 1)
        display_draw_string(UI_STR_EMERGENCY_STOP_ON, 2, 0xb, (*m25 == 6) ? 1 : 0);
      else if (parameter_auxiliary_mode == 2)
        display_draw_string(UI_STR_EMERGENCY_STOP_AUTO, 2, 0xb, (*m25 == 6) ? 1 : 0);

      if (parameter_feedback_mode == 0)
        display_draw_string(UI_STR_OPTION_DISABLED, 3, 0xb, (*m25 == 7) ? 1 : 0);
      else
        display_draw_string(UI_STR_FEEDBACK_ON, 3, 0xb, (*m25 == 7) ? 1 : 0);
    } else if (*m25 >= 8 && *m25 < 0xc) {

      if (parameter_input_mode == 0)
        display_draw_string(UI_STR_INPUT_MODE_ANALOG, 0, 0xb, (*m25 == 8) ? 1 : 0);
      else
        display_draw_string(UI_STR_INPUT_MODE_DIGITAL, 0, 0xb, (*m25 == 8) ? 1 : 0);

      if (parameter_output_phase == 0)
        display_draw_string(UI_STR_OUTPUT_PHASE_A, 1, 0xb, (*m25 == 9) ? 1 : 0);
      else
        display_draw_string(UI_STR_OUTPUT_PHASE_B, 1, 0xb, (*m25 == 9) ? 1 : 0);

      display_draw_number3(parameter_start_phase_byte, 2, 0xb, (*m25 == 0xa) ? 1 : 0);
    }
  }

  if (*w58 > UI_BLINK_PERIOD_TICKS) {
    *w58 = 0;
    if (*m26 == 0)
      return;
    if (*m25 == 0)
      display_draw_string(UI_STR_CALIBRATION_RESULT_SHARED, 0, 0xb, 0);
    if (*m25 == 1)
      display_draw_string(UI_STR_CALIBRATION_RESULT_SHARED, 1, 0xb, 0);
    if (*m25 == 2)
      display_draw_string(UI_STR_CALIBRATION_RESULT_SHARED, 2, 0xb, 0);
    if (*m25 == 3)
      display_draw_string(UI_STR_CALIBRATION_RESULT_SHARED, 3, 0xb, 0);
    if (*m25 == 4)
      display_draw_string(UI_STR_CALIBRATION_RESULT_SHARED, 0, 0xb, 0);
    if (*m25 == 5)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 1, 0xb, 0);
    if (*m25 == 6)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 2, 0xb, 0);
    if (*m25 == 7)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 3, 0xb, 0);
    if (*m25 == 8)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
    if (*m25 == 9)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 1, 0xb, 0);
    if (*m25 == 0xa)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL_ALT, 2, 0xb, 0);
  }

  (*w44)++;
  if (*w44 >= UI_IDLE_TIMEOUT_TICKS) {
    *w44 = 0;
    parameters_sync_to_eeprom();
    ui_screen_id = 1;
    display_show_main_screen();
    return;
  }
  return;
}
