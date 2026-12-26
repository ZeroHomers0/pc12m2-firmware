/* 人机界面保护参数、通信参数与相位校准页面。 */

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

static void ui_draw_protection_parameter_value(uint32_t it, uint32_t row, uint32_t attr) {
  volatile uint32_t *w_b8 = &parameter_overvoltage_limit;
  volatile uint8_t *b_bc = &parameter_overvoltage_time;
  volatile uint32_t *w_c0 = &parameter_undervoltage_limit;
  volatile uint8_t *b_c4 = &parameter_undervoltage_time;
  volatile uint32_t *w_c8 = &parameter_if_overload_limit;
  volatile uint8_t *b_cc = &parameter_if_overload_time;
  volatile uint32_t *w_d0 = &parameter_ct_overload_limit;
  volatile uint8_t *b_d4 = &parameter_ct_overload_time;
  volatile uint8_t *b_d5 = &parameter_phase_loss_enable;
  volatile uint8_t *b_d6 = &parameter_phase_balance;
  switch (it) {
  case 0:
    if (*w_b8) {
      display_draw_uint4(*w_b8, row, 0xb, attr);
      display_draw_string(UI_STR_UNIT_VOLT, row, 0xf, 0);
    } else
      display_draw_string(UI_STR_OPTION_DISABLED, row, 0xb, attr);
    break;
  case 1:
    display_draw_uint4(*b_bc, row, 0xb, attr);
    break;
  case 2:
    if (*w_c0) {
      display_draw_uint4(*w_c0, row, 0xb, attr);
      display_draw_string(UI_STR_UNIT_VOLT, row, 0xf, 0);
    } else
      display_draw_string(UI_STR_OPTION_DISABLED, row, 0xb, attr);
    break;
  case 3:
    display_draw_uint4(*b_c4, row, 0xb, attr);
    break;
  case 4:
    if (*w_c8) {
      display_draw_uint4(*w_c8, row, 0xb, attr);
      display_draw_string(UI_STR_UNIT_AMPERE, row, 0xf, 0);
    } else
      display_draw_string(UI_STR_OPTION_DISABLED, row, 0xb, attr);
    break;
  case 5:
    display_draw_uint4(*b_cc, row, 0xb, attr);
    break;
  case 6:
    if (*w_d0) {
      display_draw_uint4(*w_d0, row, 0xb, attr);
      display_draw_string(UI_STR_UNIT_AMPERE, row, 0xf, 0);
    } else
      display_draw_string(UI_STR_OPTION_DISABLED, row, 0xb, attr);
    break;
  case 7:
    display_draw_uint4(*b_d4, row, 0xb, attr);
    break;
  case 8:
    if (*b_d5)
      display_draw_string(UI_STR_OPTION_ENABLED, row, 0xb, attr);
    else
      display_draw_string(UI_STR_OPTION_DISABLED, row, 0xb, attr);
    break;
  case 9:
    if (*b_d6 >= 0xa) {
      display_draw_uint4(*b_d6, row, 0xb, attr);
      display_draw_string(UI_STR_UNIT_DEGREE, row, 0xf, 0);
    } else
      display_draw_string(UI_STR_OPTION_DISABLED, row, 0xb, attr);
    break;
  }
}

void ui_draw_protection_parameter_page(uint32_t it) {
  uint32_t page = it >> 2;
  uint32_t start = page << 2;
  uint32_t n = (page < 2) ? 4 : 2;
  uint32_t k;
  for (k = 0; k < n; k++)
    ui_draw_protection_parameter_value(start + k, k, (start + k) == it ? 1 : 0);
}

static void ui_draw_communication_parameter_value(uint32_t it, uint32_t attr) {
  switch (it) {
  case 0:
    display_draw_uint5(parameter_slave_address, 0, 0xb, attr);
    break;
  case 1:
    display_draw_uint6(modbus_baud_rate_table[parameter_baud_index], 1, 0xa, attr);
    break;
  case 2:
    if (parameter_frame_mode == 0)
      display_draw_string(UI_STR_PARITY_EVEN, 2, 0xa, attr);
    else if (parameter_frame_mode == 1)
      display_draw_string(UI_STR_PARITY_ODD, 2, 0xa, attr);
    else if (parameter_frame_mode == 2)
      display_draw_string(UI_STR_PARITY_NONE, 2, 0xa, attr);
    else if (parameter_frame_mode == 3)
      display_draw_string(UI_STR_PARITY_STOP, 2, 0xa, attr);
    break;
  case 3:
    if (parameter_comm_detection == 0)
      display_draw_string(UI_STR_OPTION_DISABLED, 3, 0xb, attr);
    else if (parameter_comm_detection == 1)
      display_draw_string(UI_STR_OPTION_ENABLED, 3, 0xb, attr);
    break;
  }
}

static void ui_draw_communication_parameter_page(uint32_t it) {
  uint32_t k;
  for (k = 0; k < 4; k++)
    ui_draw_communication_parameter_value(k, (k == it) ? 1 : 0);
}

/* 保护参数页面处理。 */
void ui_page_protection(key_code_t key_code) {
  volatile uint8_t *m25 = &ui_item_index;
  volatile uint8_t *m26 = &ui_edit_mode;
  volatile uint32_t *t44 = &ui_menu_timeout_ticks;
  volatile uint32_t *t58 = &ui_redraw_ticks;
  volatile uint32_t *w_b8 = &parameter_overvoltage_limit;
  volatile uint8_t *b_bc = &parameter_overvoltage_time;
  volatile uint32_t *w_c0 = &parameter_undervoltage_limit;
  volatile uint8_t *b_c4 = &parameter_undervoltage_time;
  volatile uint32_t *w_c8 = &parameter_if_overload_limit;
  volatile uint8_t *b_cc = &parameter_if_overload_time;
  volatile uint32_t *w_d0 = &parameter_ct_overload_limit;
  volatile uint8_t *b_d4 = &parameter_ct_overload_time;
  volatile uint8_t *b_d5 = &parameter_phase_loss_enable;
  volatile uint8_t *b_d6 = &parameter_phase_balance;
  volatile uint32_t *w30 = &parameter_current_range;
  volatile uint32_t *w34 = &parameter_voltage_range;
  volatile uint32_t *w38 = &parameter_transformer_ratio;

  if (key_code == 1) {
    *t44 = 0;
    (*m26)++;
    if (*m26 > 1)
      *m26 = 0;
    *t58 = (*m26 == 0) ? UI_BLINK_START_TICKS : UI_BLINK_PERIOD_TICKS;
  }

  else if (key_code == 4) {
    *t44 = 0;
    ui_screen_id = 2;
    *m25 = 1;
    parameters_sync_to_eeprom();
    display_clear();
    display_draw_string(UI_STR_STATIC_PAGE_TITLE, 0, 0, 0);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_2, 1, 0, 1);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_3, 2, 0, 0);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_4, 3, 0, 0);
  }

  else if ((key_code == 2 || key_code == 3) && *m26 == 0) {
    *t44 = 0;
    if (key_code == 3) {
      (*m25)++;
      if (*m25 > 9)
        *m25 = 9;
    } else {
      if (*m25 > 0)
        (*m25)--;
    }

    if (*m25 < 4) {
      display_draw_string(UI_STR_BASIC_RESULT_01, 0, 0, 0);
      display_draw_string(UI_STR_BASIC_RESULT_02, 1, 0, 0);
      display_draw_string(UI_STR_BASIC_RESULT_03, 2, 0, 0);
      display_draw_string(UI_STR_BASIC_RESULT_04, 3, 0, 0);
    } else if (*m25 < 8) {
      display_draw_string(UI_STR_PROTECTION_LABEL_01, 0, 0, 0);
      display_draw_string(UI_STR_PROTECTION_LABEL_02, 1, 0, 0);
      display_draw_string(UI_STR_PROTECTION_LABEL_03, 2, 0, 0);
      display_draw_string(UI_STR_PROTECTION_LABEL_04, 3, 0, 0);
    } else if (*m25 < 0xc) {
      display_draw_string(UI_STR_PROTECTION_LABEL_05, 0, 0, 0);
      display_draw_string(UI_STR_PROTECTION_LABEL_06, 1, 0, 0);
      display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 2, 0, 0);
      display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 3, 0, 0);
    }
    *t58 = UI_BLINK_START_TICKS;
  }

  else if ((key_code == 2 || key_code == 0x16 || key_code == 3 || key_code == 0x21) && *m26 == 1) {
    uint32_t it = *m25;
    *t44 = 0;
    if (key_code == 2 || key_code == 0x16) {

      if (it == 1) {
        (*b_bc)++;
        if (*b_bc > UI_PARAMETER_TIME_MAX)
          *b_bc = UI_PARAMETER_TIME_MAX;
      } else if (it == 3) {
        (*b_c4)++;
        if (*b_c4 > UI_PARAMETER_TIME_MAX)
          *b_c4 = UI_PARAMETER_TIME_MAX;
      } else if (it == 5) {
        (*b_cc)++;
        if (*b_cc > UI_PARAMETER_TIME_MAX)
          *b_cc = UI_PARAMETER_TIME_MAX;
      } else if (it == 7) {
        (*b_d4)++;
        if (*b_d4 > UI_PARAMETER_TIME_MAX)
          *b_d4 = UI_PARAMETER_TIME_MAX;
      } else if (it == 8) {
        (*b_d5)++;
        if (*b_d5 > 1)
          *b_d5 = 1;
      } else if (it == 9) {
        (*b_d6)++;
        if (*b_d6 > UI_PHASE_BALANCE_MAX)
          *b_d6 = UI_PHASE_BALANCE_MAX;
      }

      if (it == 0) {
        *w_b8 += (key_code == 0x16) ? 5 : 1;
        if (*w_b8 > *w34)
          *w_b8 = *w34;
      } else if (it == 2) {
        *w_c0 += (key_code == 0x16) ? 5 : 1;
        if (*w_c0 > *w34)
          *w_c0 = *w34;
      } else if (it == 4) {
        *w_c8 += (key_code == 0x16) ? 5 : 1;
        if (*w_c8 > *w30)
          *w_c8 = *w30;
      } else if (it == 6) {
        *w_d0 += (key_code == 0x16) ? 5 : 1;
        if (*w_d0 > *w38)
          *w_d0 = *w38;
      }
    } else {

      if (it == 1) {
        uint8_t v = *b_bc;
        if (v)
          *b_bc = v - 1;
      } else if (it == 3) {
        uint8_t v = *b_c4;
        if (v)
          *b_c4 = v - 1;
      } else if (it == 5) {
        uint8_t v = *b_cc;
        if (v)
          *b_cc = v - 1;
      } else if (it == 7) {
        uint8_t v = *b_d4;
        if (v)
          *b_d4 = v - 1;
      } else if (it == 8) {
        uint8_t v = *b_d5;
        if (v)
          *b_d5 = v - 1;
      } else if (it == 9) {
        uint8_t v = *b_d6;
        if (v > 0x9)
          *b_d6 = v - 1;
      }

      if (it == 0) {
        uint32_t v = *w_b8;
        if (key_code == 0x21) {
          uint32_t w = (v < 6) ? 5 : v;
          *w_b8 = w - 5;
        } else if (v)
          *w_b8 = v - 1;
      } else if (it == 2) {
        uint32_t v = *w_c0;
        if (key_code == 0x21) {
          uint32_t w = (v < 6) ? 5 : v;
          *w_c0 = w - 5;
        } else if (v)
          *w_c0 = v - 1;
      } else if (it == 4) {
        uint32_t v = *w_c8;
        if (key_code == 0x21) {
          uint32_t w = (v < 6) ? 5 : v;
          *w_c8 = w - 5;
        } else if (v)
          *w_c8 = v - 1;
      } else if (it == 6) {
        uint32_t v = *w_d0;
        if (key_code == 0x21) {
          uint32_t w = (v < 6) ? 5 : v;
          *w_d0 = w - 5;
        } else if (v)
          *w_d0 = v - 1;
      }
    }
    *t58 = UI_BLINK_START_TICKS;
  }

  (*t58)++;
  if (*t58 == UI_BLINK_ON_TICKS)
    ui_draw_protection_parameter_page(*m25);

  if (*t58 > UI_BLINK_PERIOD_TICKS) {
    *t58 = 0;
    if (*m26 == 0)
      return;
    switch (*m25) {
    case 0:
      display_draw_string(
          (*w_b8 != 0) ? UI_STR_CALIBRATION_RESULT_SHARED : UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
      break;
    case 1:
      display_draw_string(UI_STR_PROTECTION_SHARED_LABEL, 1, 0xb, 0);
      break;
    case 2:
      display_draw_string(
          (*w_c0 != 0) ? UI_STR_CALIBRATION_RESULT_SHARED : UI_STR_BASIC_SHARED_LABEL, 2, 0xb, 0);
      break;
    case 3:
      display_draw_string(UI_STR_PROTECTION_SHARED_LABEL, 3, 0xb, 0);
      break;
    case 4:
      display_draw_string(
          (*w_c8 != 0) ? UI_STR_CALIBRATION_RESULT_SHARED : UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
      break;
    case 5:
      display_draw_string(UI_STR_PROTECTION_SHARED_LABEL, 1, 0xb, 0);
      break;
    case 6:
      display_draw_string(
          (*w_d0 != 0) ? UI_STR_CALIBRATION_RESULT_SHARED : UI_STR_BASIC_SHARED_LABEL, 2, 0xb, 0);
      break;
    case 7:
      display_draw_string(UI_STR_PROTECTION_SHARED_LABEL, 3, 0xb, 0);
      break;
    case 8:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
      break;
    case 9:
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 1, 0xb, 0);
      break;
    }
  }
  (*t44)++;
  if (*t44 >= UI_IDLE_TIMEOUT_TICKS) {
    *t44 = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
  return;
}

/* 通信参数页面处理。 */
void ui_page_communication(key_code_t key_code) {
  volatile uint8_t *m2 = &ui_item_index;
  volatile uint8_t *menu3 = &ui_edit_mode;
  volatile uint32_t *tout = &ui_menu_timeout_ticks;
  volatile uint32_t *t3 = &ui_redraw_ticks;

  if (key_code == 1) {
    *tout = 0;
    (*menu3)++;
    if (*menu3 > 1)
      *menu3 = 0;
    *t3 = (*menu3 == 0) ? UI_BLINK_START_TICKS : UI_BLINK_PERIOD_TICKS;
  }

  else if (key_code == 4) {
    *tout = 0;
    ui_screen_id = 2;
    *m2 = 2;
    parameters_sync_to_eeprom();
    display_clear();
    display_draw_string(UI_STR_STATIC_PAGE_TITLE, 0, 0, 0);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_2, 1, 0, 0);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_3, 2, 0, 1);
    display_draw_string(UI_STR_STATIC_PAGE_LINE_4, 3, 0, 0);
  }

  else if ((key_code == 2 || key_code == 3) && *menu3 == 0) {
    *tout = 0;
    if (key_code == 3) {
      (*m2)++;
      if (*m2 > 3)
        *m2 = 3;
    }
    if (key_code == 2) {
      if (*m2 > 0)
        (*m2)--;
    }
    if (*m2 < 4) {
      display_draw_string(UI_STR_COMMUNICATION_LABEL_01, 0, 0, 0);
      display_draw_string(UI_STR_COMMUNICATION_LABEL_02, 1, 0, 0);
      display_draw_string(UI_STR_COMMUNICATION_LABEL_03, 2, 0, 0);
      display_draw_string(UI_STR_COMMUNICATION_LABEL_04, 3, 0, 0);
    }
    *t3 = UI_BLINK_START_TICKS;
  }

  else if ((key_code == 2 || key_code == 0x16 || key_code == 3 || key_code == 0x21) &&
           *menu3 == 1) {
    if (key_code == 2 || key_code == 0x16) {
      *tout = 0;
      if (*m2 == 0) {
        if (parameter_slave_address >= UI_SLAVE_ADDRESS_MAX)
          parameter_slave_address = UI_SLAVE_ADDRESS_MAX;
        (parameter_slave_address)++;
      }
      if (*m2 == 1) {
        if (parameter_baud_index >= 7)
          parameter_baud_index = 6;
        (parameter_baud_index)++;
      }
      if (*m2 == 2) {
        (parameter_frame_mode)++;
        if (parameter_frame_mode > 3)
          parameter_frame_mode = 3;
      }
      if (*m2 == 3)
        parameter_comm_detection = 1;
    }
    if (key_code == 3 || key_code == 0x21) {
      *tout = 0;
      if (*m2 == 0) {
        if (parameter_slave_address > 1)
          (parameter_slave_address)--;
      }
      if (*m2 == 1) {
        if (parameter_baud_index != 0)
          (parameter_baud_index)--;
      }
      if (*m2 == 2) {
        if (parameter_frame_mode > 0)
          (parameter_frame_mode)--;
      }
      if (*m2 == 3)
        parameter_comm_detection = 0;
    }
    *t3 = UI_BLINK_START_TICKS;
  }

  (*t3)++;
  if (*t3 == UI_BLINK_ON_TICKS) {
    if (*m2 < 4)
      ui_draw_communication_parameter_page(*m2);
  }

  if (*t3 > UI_BLINK_PERIOD_TICKS) {
    *t3 = 0;
    if (*menu3 == 0)
      return;
    if (*m2 == 0 || *m2 == 4)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 0, 0xb, 0);
    if (*m2 == 1 || *m2 == 5)
      display_draw_string(UI_STR_RUNTIME_HOURS_SHARED, 1, 0xa, 0);
    if (*m2 == 2 || *m2 == 6)
      display_draw_string(UI_STR_RUNTIME_HOURS_SHARED, 2, 0xa, 0);
    if (*m2 == 3 || *m2 == 7)
      display_draw_string(UI_STR_BASIC_SHARED_LABEL, 3, 0xb, 0);
  }
  (*tout)++;
  if (*tout >= UI_IDLE_TIMEOUT_TICKS) {
    *tout = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
  return;
}

/* 相位校准页面处理。 */
void ui_page_phase_calibration(key_code_t key_code) {
  volatile uint8_t *run_flag = &run_config_flag;
  volatile uint8_t *status8 = &ui_status_mode;
  volatile uint8_t *scr_set = &output_enable_state;

  *scr_set = 1;

  if (key_code == 3 || key_code == 0x21) {
    ui_menu_timeout_ticks = 0;
    (parameter_frequency_adjust)++;
    if (parameter_frequency_adjust > UI_FREQUENCY_ADJUST_MAX)
      parameter_frequency_adjust = UI_FREQUENCY_ADJUST_MAX;
    display_draw_offset(parameter_frequency_adjust, 2, 7, 1);
  }
  if (key_code == 2 || key_code == 0x16) {
    ui_menu_timeout_ticks = 0;
    if (parameter_frequency_adjust < UI_FREQUENCY_ADJUST_MIN)
      parameter_frequency_adjust = UI_FREQUENCY_ADJUST_MIN;
    (parameter_frequency_adjust)--;
    display_draw_offset(parameter_frequency_adjust, 2, 7, 1);
  }

  if (output_fault_flags != 0) {
    *status8 = 0;
    display_draw_string(UI_STR_STATUS_FAULT, 3, 0xa, 0);
  } else {
    if (*run_flag == 0 && *status8 != 1) {
      *status8 = 1;
      display_draw_string(UI_STR_STATUS_RUNNING, 3, 0xa, 0);
    }
    if (*run_flag == 1 && *status8 != 2) {
      *status8 = 2;
      display_draw_string(UI_STR_STATUS_OUTPUT_DISABLED, 3, 0xa, 0);
    }
  }
  if (key_code == 5) {
    *run_flag = 1;
    ui_menu_timeout_ticks = 0;
  }
  if (key_code == 6) {
    *run_flag = 0;
    ui_menu_timeout_ticks = 0;
    board_outputs_set_safe();
  }
  output_run_stop_preset();
  if (key_code == 4) {
    ui_menu_timeout_ticks = 0;
    ui_screen_id = 2;
    ui_item_index = 5;
    display_clear();
    display_draw_string(UI_STR_BASIC_LABEL_05, 0, 0, 0);
    display_draw_string(UI_STR_BASIC_LABEL_06, 1, 0, 1);
    display_draw_string(UI_STR_BASIC_LABEL_07, 2, 0, 0);
    display_draw_string(UI_STR_BASIC_LABEL_08, 3, 0, 0);
    if (parameter_frequency_adjust != eeprom_shadow_frequency_adjust) {

      eeprom_shadow_frequency_adjust = parameter_frequency_adjust;
      i2c_write_reg((uint16_t)eeprom_shadow_frequency_adjust >> 8, EEPROM_REG_FREQUENCY_ADJUST);
      i2c_write_reg((uint8_t)eeprom_shadow_frequency_adjust, EEPROM_REG_FREQUENCY_ADJUST + 1);
    }
    board_outputs_set_safe();
    *run_flag = 0;
    output_run_stop_preset();
    *scr_set = 0;
    *status8 = 0;
    return;
  }

  (ui_menu_timeout_ticks)++;
  if (ui_menu_timeout_ticks >= UI_LONG_IDLE_TIMEOUT_TICKS) {
    ui_menu_timeout_ticks = 0;
    *run_flag = 0;
    board_outputs_set_safe();
    ui_screen_id = 1;
    display_show_main_screen();
    *scr_set = 0;
    *status8 = 0;
  }
  return;
}
