/* 人机界面基本参数列表、绘制辅助与编辑页面。 */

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

static void ui_draw_basic_parameter_item(uint32_t it, uint32_t row, uint32_t attr) {
  volatile uint8_t *b2c = &parameter_control_mode;
  volatile uint8_t *b44 = &parameter_soft_start_time;
  volatile uint8_t *b45 = &parameter_soft_stop_time;
  volatile uint8_t *b48 = &parameter_phase_limit_byte;
  volatile uint8_t *b4c = &parameter_master_slave_offset;
  volatile uint8_t *b4d = &parameter_control_method;
  volatile uint8_t *b4e = &parameter_start_mode;
  volatile uint8_t *b4f = &parameter_emergency_stop;
  volatile uint8_t *b51 = &parameter_feedback_mode;
  volatile uint8_t *b52 = &parameter_input_mode;
  volatile uint8_t *b58 = &parameter_start_phase_byte;
  volatile uint32_t *w30 = &parameter_current_range;
  volatile uint32_t *w34 = &parameter_voltage_range;
  volatile uint32_t *w38 = &parameter_transformer_ratio;
  volatile uint32_t *w3c = &parameter_current_limit;
  volatile uint32_t *w40 = &parameter_voltage_limit;
  switch (it) {
  case 0:
    if (*b2c == 0) {
      display_draw_string(UI_STR_CONTROL_MODE_OPTION_1, row, 0xb, attr);
      bsp_gpio_p1_20_set(1);
      bsp_gpio_p1_21_set(0);
    } else if (*b2c == 1) {
      display_draw_string(UI_STR_CONTROL_MODE_OPTION_2, row, 0xb, attr);
      bsp_gpio_p1_20_set(0);
      bsp_gpio_p1_21_set(1);
    } else if (*b2c == 2) {
      display_draw_string(UI_STR_CONTROL_MODE_OPTION_3, row, 0xb, attr);
      bsp_gpio_p1_20_set(0);
      bsp_gpio_p1_21_set(0);
    }
    break;
  case 1:
    display_draw_uint4(*w34, row, 0xb, attr);
    break;
  case 2:
    display_draw_uint4(*w30, row, 0xb, attr);
    break;
  case 3:
    display_draw_uint4(*w38, row, 0xb, attr);
    break;
  case 4:
    if (*w34 >= *w40) {
      display_draw_uint4(*w40, row, 0xb, attr);
      display_draw_string(UI_STR_UNIT_VOLT, row, 0xf, 0);
    } else
      display_draw_string(UI_STR_OPTION_DISABLED, row, 0xb, attr);
    break;
  case 5:
    if (*w30 >= *w3c) {
      display_draw_uint4(*w3c, row, 0xb, attr);
      display_draw_string(UI_STR_UNIT_AMPERE, row, 0xf, 0);
    } else
      display_draw_string(UI_STR_OPTION_DISABLED, row, 0xb, attr);
    break;
  case 6:
    display_draw_uint4(*b44, row, 0xb, attr);
    break;
  case 7:
    display_draw_uint4(*b45, row, 0xb, attr);
    break;
  case 8:
    display_draw_number3(*b48, row, 0xb, attr);
    break;
  case 9:
    display_draw_signed_angle(*b4c, row, 0xb, attr);
    break;
  case 10:
    if (*b4d == 0)
      display_draw_string((int)UI_STR_START_MODE_OPTION_1, row, 0xb, attr);
    else if (*b4d == 1)
      display_draw_string((int)UI_STR_START_MODE_OPTION_2, row, 0xb, attr);
    else if (*b4d == 2)
      display_draw_string((int)UI_STR_START_MODE_OPTION_3, row, 0xb, attr);
    break;
  case 11:
    if (*b4e == 0)
      display_draw_string((int)UI_STR_START_MODE_OPTION_4, row, 0xb, attr);
    else
      display_draw_string((int)UI_STR_START_MODE_OPTION_5, row, 0xb, attr);
    break;
  case 12:
    if (*b4f == 0)
      display_draw_string(UI_STR_EMERGENCY_STOP_OFF, row, 0xb, attr);
    else if (*b4f == 1)
      display_draw_string(UI_STR_EMERGENCY_STOP_ON, row, 0xb, attr);
    else if (*b4f == 2)
      display_draw_string(UI_STR_EMERGENCY_STOP_AUTO, row, 0xb, attr);
    break;
  case 13:
    if (*b51 == 0)
      display_draw_string(UI_STR_OPTION_DISABLED, row, 0xb, attr);
    else
      display_draw_string(UI_STR_FEEDBACK_ON, row, 0xb, attr);
    break;
  case 14:
    if (*b52 == 0)
      display_draw_string(UI_STR_INPUT_MODE_ANALOG, row, 0xb, attr);
    else
      display_draw_string(UI_STR_INPUT_MODE_DIGITAL, row, 0xb, attr);
    break;
  case 15:
    display_draw_number3(*b58, row, 0xb, attr);
    break;
  }
}

static void ui_draw_basic_parameter_page(uint32_t it) {
  uint32_t page = it >> 2;
  uint32_t k;
  for (k = 0; k < 4; k++)
    ui_draw_basic_parameter_item((page << 2) + k, k, ((page << 2) + k) == it ? 1 : 0);
}

/* 基本参数列表页面处理。 */
void ui_page_basic_parameters(key_code_t key_code) {
  volatile uint8_t *menu = &ui_screen_id;
  volatile uint8_t *m2 = &ui_item_index;
  volatile uint32_t *to = &ui_menu_timeout_ticks;

  if (key_code == 4) {
    *to = 0;
    *menu = 1;
    display_show_main_screen();
    return;
  }

  if (key_code == 2 || key_code == 3) {
    *to = 0;
    if (key_code == 3) {
      (*m2)++;
      if (*m2 > 9)
        *m2 = 9;
    }
    if (key_code == 2) {
      if (*m2 > 0)
        (*m2)--;
    }
    if (*m2 < 4) {
      display_draw_string(UI_STR_BASIC_LABEL_01, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_02, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_03, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_04, 3, 0, 0);
    }
    if (*m2 >= 4 && *m2 < 8) {
      display_draw_string(UI_STR_BASIC_LABEL_05, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_06, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_07, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_08, 3, 0, 0);
    }
    if (*m2 >= 8 && *m2 < 0xc) {
      display_draw_string(UI_STR_MENU_MANUAL_CURRENT_BALANCE, 0, 0, 0);
      display_draw_string(UI_TEXT_MENU_LANGUAGE, 1, 0, 0);
      display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 2, 0, 0);
      display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 3, 0, 0);
    }

    if (*m2 == 0)
      display_draw_string(UI_STR_BASIC_LABEL_01, 0, 0, 1);
    if (*m2 == 1)
      display_draw_string(UI_STR_BASIC_LABEL_02, 1, 0, 1);
    if (*m2 == 2)
      display_draw_string(UI_STR_BASIC_LABEL_03, 2, 0, 1);
    if (*m2 == 3)
      display_draw_string(UI_STR_BASIC_LABEL_04, 3, 0, 1);
    if (*m2 == 4)
      display_draw_string(UI_STR_BASIC_LABEL_05, 0, 0, 1);
    if (*m2 == 5)
      display_draw_string(UI_STR_BASIC_LABEL_06, 1, 0, 1);
    if (*m2 == 6)
      display_draw_string(UI_STR_BASIC_LABEL_07, 2, 0, 1);
    if (*m2 == 7)
      display_draw_string(UI_STR_BASIC_LABEL_08, 3, 0, 1);
    if (*m2 == 8)
      display_draw_string(UI_STR_MENU_MANUAL_CURRENT_BALANCE, 0, 0, 1);
    if (*m2 == 9)
      display_draw_string(UI_TEXT_MENU_LANGUAGE, 1, 0, 1);
  }

  if (key_code == 1) {
    *to = 0;
    ui_edit_mode = 0;
    if (*m2 == 0) {
      *menu = 3;
      *m2 = 0;
      display_draw_string(UI_STR_BASIC_LABEL_10, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_11, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_12, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_13, 3, 0, 0);
      if (parameter_control_mode == 0) {
        display_draw_string(UI_STR_CONTROL_MODE_OPTION_1, 0, 0xb, 1);
        bsp_gpio_p1_20_set(1);
        bsp_gpio_p1_21_set(0);
      }
      if (parameter_control_mode == 1) {
        display_draw_string(UI_STR_CONTROL_MODE_OPTION_2, 0, 0xb, 1);
        bsp_gpio_p1_20_set(0);
        bsp_gpio_p1_21_set(1);
      }
      if (parameter_control_mode == 2) {
        display_draw_string(UI_STR_CONTROL_MODE_OPTION_3, 0, 0xb, 1);
        bsp_gpio_p1_20_set(0);
        bsp_gpio_p1_21_set(0);
      }
      display_draw_uint4(parameter_voltage_range, 1, 0xb, 0);
      display_draw_uint4(parameter_current_range, 2, 0xb, 0);
      display_draw_uint4(parameter_transformer_ratio, 3, 0xb, 0);
      ui_redraw_ticks = UI_BLINK_START_TICKS;
    }
    if (*m2 == 1) {
      *menu = 4;
      *m2 = 0;
      display_draw_string(UI_STR_BASIC_RESULT_01, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_RESULT_02, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_RESULT_03, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_RESULT_04, 3, 0, 0);
      if (ui_language_get() == UI_LANGUAGE_ENGLISH) {
        ui_draw_protection_parameter_page(0);
      } else {
        display_draw_uint4(parameter_overvoltage_limit, 0, 0xb, 1);
        display_draw_uint4(parameter_overvoltage_time, 1, 0xb, 0);
        display_draw_uint4(parameter_undervoltage_limit, 2, 0xb, 0);
        display_draw_uint4(parameter_undervoltage_time, 3, 0xb, 0);
      }
      ui_redraw_ticks = UI_BLINK_START_TICKS;
    }
    if (*m2 == 2) {
      *menu = 5;
      *m2 = 0;
      display_draw_string(UI_STR_COMMUNICATION_LABEL_01, 0, 0, 0);
      display_draw_string(UI_STR_COMMUNICATION_LABEL_02, 1, 0, 0);
      display_draw_string(UI_STR_COMMUNICATION_LABEL_03, 2, 0, 0);
      display_draw_string(UI_STR_COMMUNICATION_LABEL_04, 3, 0, 0);
      display_draw_uint5(parameter_slave_address, 0, 0xb, 1);
      display_draw_uint6(modbus_baud_rate_table[parameter_baud_index], 1, 0xa, 0);
      if (parameter_frame_mode == 0)
        display_draw_string(UI_STR_PARITY_EVEN, 2, 0xa, 0);
      if (parameter_frame_mode == 1)
        display_draw_string(UI_STR_PARITY_ODD, 2, 0xa, 0);
      if (parameter_frame_mode == 2)
        display_draw_string(UI_STR_PARITY_NONE, 2, 0xa, 0);
      if (parameter_comm_detection == 0)
        display_draw_string(UI_STR_OPTION_DISABLED, 3, 0xb, 0);
      else if (parameter_comm_detection == 1)
        display_draw_string(UI_STR_OPTION_ENABLED, 3, 0xb, 0);
      ui_redraw_ticks = UI_BLINK_START_TICKS;
    }
    if (*m2 == 3) {
      *menu = 6;
      *m2 = 0;
      delay_loop_outer_ticks = 0;
      display_clear();
      display_draw_string(UI_STR_MAIN_CALIBRATION_LABEL, 1, 0, 0);
    }
    if (*m2 == 4) {
      *menu = 7;
      *m2 = 0;
      display_draw_string(UI_STR_BASIC_PID_GROUP_LABEL_01, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_PID_GROUP_LABEL_02, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_PID_GROUP_LABEL_03, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_PID_GROUP_LABEL_04, 3, 0, 0);
      if (parameter_pid_profile == 1) {
        display_draw_string(UI_STR_PID_PROFILE_1, 0, 0xb, 1);
        display_draw_uint4(parameter_profile1_gain_a, 1, 0xb, 0);
        display_draw_uint4(parameter_profile1_gain_b, 2, 0xb, 0);
      }
      if (parameter_pid_profile == 2) {
        display_draw_string(UI_STR_PID_PROFILE_2, 0, 0xb, 1);
        display_draw_uint4(parameter_profile2_gain_a, 1, 0xb, 0);
        display_draw_uint4(parameter_profile1_gain_b, 2, 0xb, 0);
      }
      if (parameter_pid_profile == 3) {
        display_draw_string(UI_STR_PID_PROFILE_3, 0, 0xb, 1);
        display_draw_uint4(parameter_profile3_gain_a, 1, 0xb, 0);
        display_draw_uint4(parameter_profile3_gain_b, 2, 0xb, 0);
      }
      if (parameter_pid_profile == 4) {
        display_draw_string(UI_STR_PID_PROFILE_4, 0, 0xb, 1);
        display_draw_uint4(parameter_profile4_gain_a, 1, 0xb, 0);
        display_draw_uint4(parameter_profile4_gain_b, 2, 0xb, 0);
      }
      ui_redraw_ticks = UI_BLINK_START_TICKS;
    }
    if (*m2 == 5) {
      *menu = 8;
      *m2 = 0;
      display_clear();
      display_draw_string(UI_STR_PHASE_CALIBRATION_LABEL_1, 0, 4, 0);
      display_draw_string(UI_STR_PHASE_CALIBRATION_LABEL_2, 1, 2, 0);
      display_draw_string(UI_STR_PHASE_CALIBRATION_LABEL_3, 2, 2, 0);
      display_draw_offset(parameter_frequency_adjust, 2, 7, 1);
      display_draw_string(UI_STR_PHASE_CALIBRATION_LABEL_4, 3, 0, 0);
    }
    if (*m2 == 6) {
      *menu = 0xb;
      *m2 = 0;
      delay_loop_outer_ticks = 0;
      display_clear();
      display_draw_string(UI_STR_MAIN_RUNTIME_LABEL_1, 0, 0, 0);
      display_draw_string(UI_STR_MAIN_RUNTIME_LABEL_2, 1, 0, 0);
      display_draw_string(UI_STR_MAIN_RUNTIME_LABEL_3, 2, 0, 0);
      display_draw_string(UI_STR_MAIN_RUNTIME_LABEL_2, 3, 0, 0);
      display_draw_uint5(runtime_current_hour, 1, 3, 0);
      display_draw_uint2(runtime_current_minute, 1, 0xa, 0);
      display_draw_uint5(parameter_runtime_hours, 3, 3, 0);
      display_draw_uint2(parameter_runtime_minutes, 3, 0xa, 0);
    }
    if (*m2 == 7) {
      *menu = 9;
      *m2 = 0;
      display_clear();
      display_draw_string(UI_STR_PRODUCT_MODEL, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_MANUAL_BALANCE_LABEL_2, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_MANUAL_BALANCE_LABEL_3, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_MANUAL_BALANCE_LABEL_4, 3, 0, 0);
    }
    if (*m2 == 8) {
      *menu = 0x5a;
      *m2 = 0;
      display_clear();
      display_draw_string(UI_STR_PARAMETER_SETTING_TITLE, 0, 4, 0);
      display_draw_string(UI_STR_PHASE_CALIBRATION_LABEL_2, 1, 2, 0);
      display_draw_string(UI_STR_PHASE_CALIBRATION_LABEL_3, 2, 2, 0);
      display_draw_signed_angle(parameter_phase_calib, 2, 7, 1);
      display_draw_string(UI_STR_PHASE_CALIBRATION_LABEL_4, 3, 0, 0);
    }
    if (*m2 == 9) {
      *menu = 0x0d;
      *m2 = ui_language_get();
      display_clear();
      display_draw_string(UI_TEXT_LANGUAGE_TITLE, 0, 0, 0);
      display_draw_string(UI_TEXT_LANGUAGE_ZH, 1, 0, *m2 == UI_LANGUAGE_CHINESE);
      display_draw_string(UI_TEXT_LANGUAGE_EN, 2, 0, *m2 == UI_LANGUAGE_ENGLISH);
    }
  }

  (*to)++;
  if (*to >= UI_IDLE_TIMEOUT_TICKS) {
    *to = 0;
    *menu = 1;
    display_show_main_screen();
  }
  return;
}

/* 基本参数编辑页面处理。 */
void ui_page_basic_parameter_edit(key_code_t key_code) {
  volatile uint8_t *b2c = &parameter_control_mode;
  volatile uint8_t *b44 = &parameter_soft_start_time;
  volatile uint8_t *b45 = &parameter_soft_stop_time;
  volatile uint8_t *b4c = &parameter_master_slave_offset;
  volatile uint8_t *b4d = &parameter_control_method;
  volatile uint8_t *b4e = &parameter_start_mode;
  volatile uint8_t *b4f = &parameter_emergency_stop;
  volatile uint8_t *b51 = &parameter_feedback_mode;
  volatile uint8_t *b52 = &parameter_input_mode;
  volatile uint32_t *w30 = &parameter_current_range;
  volatile uint32_t *w34 = &parameter_voltage_range;
  volatile uint32_t *w38 = &parameter_transformer_ratio;
  volatile uint32_t *w3c = &parameter_current_limit;
  volatile uint32_t *w40 = &parameter_voltage_limit;
  volatile uint32_t *w48 = &parameter_phase_limit;
  volatile uint32_t *w58 = &parameter_start_phase;
  uint32_t it = ui_item_index;

  if (key_code == 1) {
    ui_menu_timeout_ticks = 0;
    (ui_edit_mode)++;
    if (ui_edit_mode > 1)
      ui_edit_mode = 0;

    ui_redraw_ticks = (ui_edit_mode == 0) ? UI_BLINK_START_TICKS : UI_BLINK_PERIOD_TICKS;
  }

  else if (key_code == 4) {
    ui_menu_timeout_ticks = 0;
    ui_screen_id = 2;
    ui_item_index = 0;
    parameters_sync_to_eeprom();
    display_clear();
    display_draw_string(UI_STR_STATIC_PAGE_TITLE, 0, 0, 1);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_2, 1, 0, 0);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_3, 2, 0, 0);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_4, 3, 0, 0);
  }

  else if ((key_code == 2 || key_code == 3) && ui_edit_mode == 0) {
    ui_menu_timeout_ticks = 0;
    if (key_code == 3) {
      (ui_item_index)++;
      if (ui_item_index > 0xf)
        ui_item_index = 0xf;
    } else {
      if (ui_item_index > 0)
        (ui_item_index)--;
    }
    it = ui_item_index;
    switch (it >> 2) {
    case 0:
      display_draw_string(UI_STR_BASIC_LABEL_10, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_11, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_12, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_LABEL_13, 3, 0, 0);
      break;
    case 1:
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_01, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_02, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_03, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_04, 3, 0, 0);
      break;
    case 2:
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_05, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_06, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_07, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_08, 3, 0, 0);
      break;
    case 3:
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_09, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_10, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_11, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_12, 3, 0, 0);
      break;
    }
    ui_redraw_ticks = UI_BLINK_START_TICKS;
  }

  else if ((key_code == 2 || key_code == 0x16 || key_code == 3 || key_code == 0x21) &&
           ui_edit_mode == 1) {
    ui_menu_timeout_ticks = 0;
    it = ui_item_index;
    if (it == 0) {
      if (key_code == 3 || key_code == 0x21) {
        if (*b2c == 0)
          *b2c = 3;
        (*b2c)--;
      } else {
        (*b2c)++;
        if (*b2c > 2)
          *b2c = 0;
      }
    } else if (it >= 1 && it <= 5) {
      if (key_code == 2) {
        if (it == 1) {
          (*w34)++;
          if (*w34 > UI_PARAMETER_RANGE_MAX)
            *w34 = UI_PARAMETER_RANGE_MAX;
        } else if (it == 2) {
          (*w30)++;
          if (*w30 > UI_PARAMETER_RANGE_MAX)
            *w30 = UI_PARAMETER_RANGE_MAX;
        } else if (it == 3) {
          (*w38)++;
          if (*w38 > UI_PARAMETER_RANGE_MAX)
            *w38 = UI_PARAMETER_RANGE_MAX;
        } else if (it == 4) {
          (*w40)++;
          if (*w40 > *w34 + 1)
            *w40 = *w34 + 1;
        } else {
          (*w3c)++;
          if (*w3c > *w30 + 1)
            *w3c = *w30 + 1;
        }
      } else if (key_code == 0x16) {
        if (it == 1) {
          *w34 += 5;
          if (*w34 > UI_PARAMETER_RANGE_MAX)
            *w34 = UI_PARAMETER_RANGE_MAX;
        } else if (it == 2) {
          *w30 += 5;
          if (*w30 > UI_PARAMETER_RANGE_MAX)
            *w30 = UI_PARAMETER_RANGE_MAX;
        } else if (it == 3) {
          *w38 += 5;
          if (*w38 > UI_PARAMETER_RANGE_MAX)
            *w38 = UI_PARAMETER_RANGE_MAX;
        } else if (it == 4) {
          *w40 += 5;
          if (*w40 > *w34 + 1)
            *w40 = *w34 + 1;
        } else {
          *w3c += 5;
          if (*w3c > *w30 + 1)
            *w3c = *w30 + 1;
        }
      } else if (key_code == 3) {
        if (it == 1) {
          if (*w34 > 0xa)
            (*w34)--;
        } else if (it == 2) {
          if (*w30 > 0xa)
            (*w30)--;
        } else if (it == 3) {
          if (*w38 > 0xa)
            (*w38)--;
        } else if (it == 4) {
          if (*w40 > 0xa)
            (*w40)--;
        } else {
          if (*w3c > 0xa)
            (*w3c)--;
        }
      } else {
        if (it == 1) {
          if (*w34 < 0x10)
            *w34 = 0xf;
          *w34 -= 5;
        } else if (it == 2) {
          if (*w30 < 0x10)
            *w30 = 0xf;
          *w30 -= 5;
        } else if (it == 3) {
          if (*w38 < 0x10)
            *w38 = 0xf;
          *w38 -= 5;
        } else if (it == 4) {
          if (*w40 < 0x10)
            *w40 = 0xf;
          *w40 -= 5;
        } else {
          if (*w3c < 0x10)
            *w3c = 0xf;
          *w3c -= 5;
        }
      }
    } else {
      if (key_code == 3 || key_code == 0x21) {
        switch (it) {
        case 6:
          if (*b44 > 0)
            (*b44)--;
          break;
        case 7:
          if (*b45 > 0)
            (*b45)--;
          break;
        case 8:
          if (*w48 != 0)
            (*w48)--;
          break;
        case 9:
          if (*b4c > UI_MASTER_SLAVE_OFFSET_MIN)
            (*b4c)--;
          break;
        case 10:
          if (*b4d > 0)
            (*b4d)--;
          break;
        case 11:
          if (*b4e > 0)
            (*b4e)--;
          break;
        case 12:
          if (*b4f > 0)
            (*b4f)--;
          break;
        case 13:
          if (*b51 > 0)
            (*b51)--;
          break;
        case 14:
          if (*b52 > 0)
            (*b52)--;
          break;
        case 15:
          if (*w58 != 0)
            (*w58)--;
          break;
        }
      } else {
        switch (it) {
        case 6:
          (*b44)++;
          if (*b44 > UI_PARAMETER_TIME_MAX)
            *b44 = UI_PARAMETER_TIME_MAX;
          break;
        case 7:
          (*b45)++;
          if (*b45 > UI_PARAMETER_TIME_MAX)
            *b45 = UI_PARAMETER_TIME_MAX;
          break;
        case 8:
          (*w48)++;
          if (*w48 > OUTPUT_ANGLE_FULL_DEG)
            *w48 = OUTPUT_ANGLE_FULL_DEG;
          break;
        case 9:
          (*b4c)++;
          if (*b4c > UI_MASTER_SLAVE_OFFSET_MAX)
            *b4c = UI_MASTER_SLAVE_OFFSET_MAX;
          break;
        case 10:
          (*b4d)++;
          if (*b4d > 2)
            *b4d = 2;
          break;
        case 11:
          (*b4e)++;
          if (*b4e > 1)
            *b4e = 1;
          break;
        case 12:
          (*b4f)++;
          if (*b4f > 2)
            *b4f = 2;
          break;
        case 13:
          (*b51)++;
          if (*b51 > 1)
            *b51 = 1;
          break;
        case 14:
          (*b52)++;
          if (*b52 > 1)
            *b52 = 1;
          break;
        case 15:
          (*w58)++;
          if (*w58 > OUTPUT_ANGLE_FULL_DEG)
            *w58 = OUTPUT_ANGLE_FULL_DEG;
          break;
        }
      }
    }
    ui_redraw_ticks = UI_BLINK_START_TICKS;
  }

  (ui_redraw_ticks)++;
  if (ui_redraw_ticks == UI_BLINK_ON_TICKS)
    ui_draw_basic_parameter_page(ui_item_index);

  if (ui_redraw_ticks > UI_BLINK_PERIOD_TICKS) {
    ui_redraw_ticks = 0;
    if (ui_edit_mode == 0)
      return;

    switch (ui_item_index) {
    case 0:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
      break;
    case 1:
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_13, 1, 0xb, 0);
      break;
    case 2:
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_13, 2, 0xb, 0);
      break;
    case 3:
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_13, 3, 0xb, 0);
      break;
    case 4:
      if (*w34 >= *w40) {
        display_draw_string(UI_STR_BASIC_EDIT_LABEL_13, 0, 0xb, 0);
      } else {
        display_draw_string(UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
      }
      break;
    case 5:
      if (*w30 >= *w3c) {
        display_draw_string(UI_STR_BASIC_EDIT_LABEL_13, 1, 0xb, 0);
      } else {
        display_draw_string(UI_STR_BASIC_SHARED_LABEL, 1, 0xb, 0);
      }
      break;
    case 6:
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_13, 2, 0xb, 0);
      break;
    case 7:
      display_draw_string(UI_STR_BASIC_EDIT_LABEL_13, 3, 0xb, 0);
      break;
    case 8:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL_ALT, 0, 0xb, 0);
      break;
    case 9:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL_ALT, 1, 0xb, 0);
      break;
    case 10:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 2, 0xb, 0);
      break;
    case 11:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 3, 0xb, 0);
      break;
    case 12:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
      break;
    case 13:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 1, 0xb, 0);
      break;
    case 14:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 2, 0xb, 0);
      break;
    case 15:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL_ALT, 3, 0xb, 0);
      break;
    }
  }

  (ui_menu_timeout_ticks)++;
  if (*b2c < 2 && *b44 == 0)
    *b44 = 1;
  if (ui_menu_timeout_ticks >= UI_IDLE_TIMEOUT_TICKS) {
    ui_menu_timeout_ticks = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
  return;
}
