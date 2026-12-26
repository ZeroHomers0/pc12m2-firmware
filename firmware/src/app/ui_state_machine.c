/* 人机界面状态机：页面路由、菜单编辑、运行/停机控制与显示刷新。 */

#include "common/types.h"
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

/* 密码校验失败的延时反馈（外层 10000 次、内层 1000 次），每次外层循环喂狗。 */
static void ui_delay_for_password_feedback(void) {
  delay_loop_outer_ticks = 0;
  for (;;) {
    delay_loop_inner_ticks = 0;
    do {
      (delay_loop_inner_ticks)++;
    } while (delay_loop_inner_ticks < 0x3e8);
    watchdog_feed();
    (delay_loop_outer_ticks)++;
    if (delay_loop_outer_ticks >= 0x2710)
      break;
  }
}

/* 绘制基本参数页单项值/选项；item0 同时驱动 P1.20/P1.21 状态灯。 */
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

/* 重绘基本参数页 4 项，并高亮当前项。 */
static void ui_draw_basic_parameter_page(uint32_t it) {
  uint32_t page = it >> 2;
  uint32_t k;
  for (k = 0; k < 4; k++)
    ui_draw_basic_parameter_item((page << 2) + k, k, ((page << 2) + k) == it ? 1 : 0);
}

/* 绘制保护参数单项值及单位；0 值时显示关闭文本。 */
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

/* 重绘保护参数当前页（10 项分 4/4/2 三页）。 */
static void ui_draw_protection_parameter_page(uint32_t it) {
  uint32_t page = it >> 2;
  uint32_t start = page << 2;
  uint32_t n = (page < 2) ? 4 : 2;
  uint32_t k;
  for (k = 0; k < n; k++)
    ui_draw_protection_parameter_value(start + k, k, (start + k) == it ? 1 : 0);
}

/* 绘制通信参数项：本机地址、波特率、校验位与通信校验开关。 */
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

/* 重绘通信参数页 4 项并高亮当前项。 */
static void ui_draw_communication_parameter_page(uint32_t it) {
  uint32_t k;
  for (k = 0; k < 4; k++)
    ui_draw_communication_parameter_value(k, (k == it) ? 1 : 0);
}

/* UI 状态机主入口：先处理背光超时、EEPROM 自动保存、故障映射与输出保护、
 * 运行时间统计及输入/采样丢失检测，再按 ui_screen_id 分发到当前页面。 */
void ui_state_machine_process(int key) {

  (lcd_backlight_timeout_ticks)++;
  if (key > 0) {
    lcd_backlight_timeout_ticks = 0;
    lcd_backlight_set(1);
  }

  if (lcd_backlight_timeout_ticks > 10000u) {
    lcd_backlight_timeout_ticks = 0;
    lcd_backlight_set(0);
  }

  if (input_debounce_p09() == 1) {
    if (parameter_runtime_hours != eeprom_shadow_runtime_hours) {
      eeprom_shadow_runtime_hours = parameter_runtime_hours;
      i2c_write_reg((eeprom_shadow_runtime_hours >> 8) & 0xff, 0x97);
      i2c_write_reg(eeprom_shadow_runtime_hours & 0xff, 0x98);
    }
    if (parameter_runtime_minutes != eeprom_shadow_runtime_minutes) {
      eeprom_shadow_runtime_minutes = parameter_runtime_minutes;
      i2c_write_reg((eeprom_shadow_runtime_minutes >> 8) & 0xff, 0x99);
      i2c_write_reg(eeprom_shadow_runtime_minutes & 0xff, 0x9a);
    }
    if (parameter_edit_value != eeprom_shadow_edit_value) {
      eeprom_shadow_edit_value = parameter_edit_value;
      i2c_write_reg((eeprom_shadow_edit_value >> 8) & 0xff, 0x1d);
      i2c_write_reg(eeprom_shadow_edit_value & 0xff, 0x1e);
    }
    parameters_sync_to_eeprom();
  }

  if (output_fault_flags != 0) {

    if (output_fault_flags & 0x4)
      fault_code = 1;
    if (output_fault_flags & 0x2)
      fault_code = 1;
    if (output_fault_flags & 0x1)
      fault_code = 1;
    if (output_fault_flags & 0x8)
      fault_code = 2;
    if (output_fault_flags & 0x200)
      fault_code = 3;
    if (output_fault_flags & 0x40)
      fault_code = 4;
    if (output_fault_flags & 0x400)
      fault_code = 5;
    if (output_fault_flags & 0x10)
      fault_code = 6;
    if (output_fault_flags & 0x20)
      fault_code = 7;
    if (output_fault_flags & 0x100)
      fault_code = 8;
    if (output_fault_flags & 0x80)
      fault_code = 9;
    if (output_fault_flags & 0x4000)
      fault_code = 0xa;
    if (output_fault_flags & 0x8000)
      fault_code = 0xb;
    if (output_fault_flags & 0x800)
      fault_code = 0xc;
    if (output_fault_flags & 0x2000)
      fault_code = 0xd;
    if (output_fault_flags & 0x1000)
      fault_code = 0xe;
    bsp_gpio_p0_22_set(0);
    bsp_gpio_p1_22_set(0);
    bsp_gpio_p0_21_set(1);
    bsp_gpio_p1_23_set(1);
    run_enable_flag = 0;
    stop_active = 1;
    run_active = 0;
    run_config_flag = 0;
    output_setpoint = 0;
    trigger_step = 0;
    trigger_accum = 0;
    trigger_angle = 0;
    output_state = 0;
    board_outputs_set_safe();
  } else {
    bsp_gpio_p0_21_set(0);
    bsp_gpio_p1_23_set(0);
    fault_code = 0;
  }

  if (run_config_flag > 0) {
    bsp_gpio_p0_22_set(1);
    bsp_gpio_p1_22_set(1);
    (runtime_tick)++;
    if (runtime_tick > 0x7530) {
      runtime_tick = 0;
      (runtime_current_minute)++;
      (parameter_runtime_minutes)++;
      if (runtime_current_minute >= 0x3c) {
        runtime_current_minute = 0;
        (runtime_current_hour)++;
      }
      if (parameter_runtime_minutes >= 0x3c) {
        parameter_runtime_minutes = 0;
        (parameter_runtime_hours)++;
      }
    }
  }

  debounce_p116_result = input_debounce_p116();
  if (output_fault_flags == 0 && debounce_p116_result == 2)
    output_fault_flags |= 0x4000;
  (fault_check_cycle)++;
  if (fault_check_cycle > 0x64) {
    fault_check_cycle = 0;
    if (eint1_flag == 0 && parameter_phase_loss_enable > 0) {
      (fault_miss_eint2)++;
      if (fault_miss_eint2 == 5) {
        fault_miss_eint2 = 0;
        output_fault_flags |= 0x1;
      }
    } else {
      fault_miss_eint2 = 0;
      output_fault_flags &= ~0x1;
    }
    if (eint2_flag == 0 && parameter_phase_loss_enable > 0) {
      (fault_miss_eint3)++;
      if (fault_miss_eint3 == 5) {
        fault_miss_eint3 = 0;
        output_fault_flags |= 0x2;
      }
    } else {
      fault_miss_eint3 = 0;
      output_fault_flags &= ~0x2;
    }
    if (eint3_flag == 0 && parameter_phase_loss_enable > 0) {
      (fault_miss_adc)++;
      if (fault_miss_adc == 5) {
        fault_miss_adc = 0;
        output_fault_flags |= 0x4;
      }
    } else {
      fault_miss_adc = 0;
      output_fault_flags &= ~0x4;
    }
    eint1_flag = 0;
    eint2_flag = 0;
    eint3_flag = 0;
  }

  /* 主运行界面：运行时间/累计时间查询、初始与二级密码入口、主循环启停与给定计算。 */
  if (ui_screen_id == 1) {

    if (key == 0x17 && run_config_flag == 0) {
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

    if (key == 1 && run_config_flag == 0) {
      ui_screen_id = 0xa;
      ui_item_index = 0;
      ui_menu_timeout_ticks = 0;
      ui_password_timeout_ticks = 0x3c;
      ui_refresh_counter = 0;
      display_clear();
      display_draw_string(UI_STR_MAIN_CALIBRATION_LABEL, 1, 0, 0);
      display_draw_string(UI_STR_MAIN_CALIBRATION_VALUE, 3, 7, 0);
      return;
    }

    if (key == 0xe) {
      ui_screen_id = 0x62;
      ui_item_index = 0;
      ui_menu_timeout_ticks = 0;
      ui_password_timeout_ticks = 0x3c;
      ui_refresh_counter = 0;
      display_clear();
      display_draw_string(UI_STR_MAIN_RESET_LABEL, 0, 0, 0);
      display_draw_string(UI_STR_MAIN_RESTART_LABEL, 1, 0, 0);
      display_draw_string(UI_STR_MAIN_CALIBRATION_VALUE, 3, 7, 0);
      return;
    }

    if (key == 4 && run_config_flag == 0 && output_fault_flags != 0) {
      ui_screen_id = 0x14;
      ui_item_index = 0;
      ui_menu_timeout_ticks = 0;
      ui_redraw_ticks = 0x1f4;
      display_clear();
      return;
    }

    (ui_refresh_counter)++;
    if (ui_refresh_counter >= 0x15e) {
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
        } while (delay_loop_inner_ticks < 0x7d0);
        watchdog_feed();
        (delay_loop_outer_ticks)++;
      } while (delay_loop_outer_ticks < 0xbb8);
      display_draw_string(UI_STR_RESTARTING, 3, 0xa, 0);
      delay_loop_outer_ticks = 0;
      do {
        delay_loop_inner_ticks = 0;
        do {
          (delay_loop_inner_ticks)++;
        } while (delay_loop_inner_ticks < 0x7d0);
        watchdog_feed();
        (delay_loop_outer_ticks)++;
      } while (delay_loop_outer_ticks < 0xbb8);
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
      if (key == 5 || input_terminal_event == TERMINAL_EVENT_START) {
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
      if (key == 6 || input_terminal_event == TERMINAL_EVENT_STOP) {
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

      if (key == 2 || key == 0x16) {
        (parameter_edit_value)++;
        if (parameter_edit_value >= 0x3e8)
          parameter_edit_value = 0x3e8;
        if (parameter_edit_value <= 0xa)
          parameter_edit_value = 0xa;
        display_draw_fixed_1dec(parameter_edit_value, 0, 9, 0);
      }
      if (key == 3 || key == 0x21) {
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

  /* 初始参数密码屏：逐位输入 6 位密码，匹配后进入基本参数主菜单。 */
  if (ui_screen_id == 0xa) {
    volatile uint32_t *t2 = &ui_password_timeout_ticks;
    volatile uint32_t *idle = &ui_refresh_counter;

    if (key == 1) {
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
    if (key == 4) {
      ui_screen_id = 1;
      display_show_main_screen();
      return;
    }
    if (key > 0) {
      if (ui_item_index < 6) {
        password_input_buffer[ui_item_index] = (uint8_t)key;
        display_draw_char8(0x2a, 1, (uint8_t)(ui_item_index + 7), 0);
        (ui_item_index)++;
      }
      return;
    }

    (*idle)++;
    if (*idle >= 0x1f4) {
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

  /* 二级（校准）密码屏：校验第二组密码后进入标定设置屏。 */
  if (ui_screen_id == 0x62) {
    volatile uint32_t *t2 = &ui_password_timeout_ticks;
    volatile uint32_t *idle = &ui_refresh_counter;

    if (key == 1) {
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
    if (key == 4) {
      ui_screen_id = 1;
      display_show_main_screen();
      return;
    }
    if (key > 0) {
      if (ui_item_index < 6) {
        password_input_buffer[ui_item_index] = (uint8_t)key;
        display_draw_char8(0x2a, 1, (uint8_t)(ui_item_index + 7), 0);
        (ui_item_index)++;
      }
      return;
    }

    (*idle)++;
    if (*idle >= 0x1f4) {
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

  /* 标定设置屏：查看/编辑 11 个校准与保护相关参数项。 */
  if (ui_screen_id == 0x63) {
    volatile uint8_t *m25 = &ui_item_index;
    volatile uint8_t *m26 = &ui_edit_mode;
    volatile uint32_t *w44 = &ui_menu_timeout_ticks;
    volatile uint32_t *w58 = &ui_redraw_ticks;

    if (key == 1) {
      *w44 = 0;
      (*m26)++;
      if (*m26 > 1)
        *m26 = 0;
      if (*m26 == 0)
        *w58 = 0xfa;
      if (*m26 == 1)
        *w58 = 0x1f4;
    }

    if (key == 4) {
      *w44 = 0;
      parameters_sync_to_eeprom();
      ui_screen_id = 1;
      display_show_main_screen();
    }

    if (key == 2 || key == 3) {
      if (*m26 == 0) {
        *w44 = 0;
        if (key == 3) {
          (*m25)++;
          if (*m25 > 0xa)
            *m25 = 0xa;
        }
        if (key == 2) {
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
        *w58 = 0xfa;
      }
    }

    if (key == 2 || key == 0x16 || key == 3 || key == 0x21) {
      if (*m26 == 1) {
        if (key == 2 || key == 0x16) {
          *w44 = 0;
          if (*m25 == 0) {
            (parameter_current_calibration_a)++;
            if (parameter_current_calibration_a > 0x1194)
              parameter_current_calibration_a = 0x1194;
          }
          if (*m25 == 1) {
            (parameter_current_calibration_b)++;
            if (parameter_current_calibration_b > 0x1194)
              parameter_current_calibration_b = 0x1194;
          }
          if (*m25 == 2) {
            (parameter_current_calibration_c)++;
            if (parameter_current_calibration_c > 0x1194)
              parameter_current_calibration_c = 0x1194;
          }
          if (*m25 == 3) {
            (parameter_field_calibration)++;
            if (parameter_field_calibration > 0x1194)
              parameter_field_calibration = 0x1194;
          }
          if (*m25 == 4) {
            (parameter_voltage_calibration)++;
            if (parameter_voltage_calibration > 0x1194)
              parameter_voltage_calibration = 0x1194;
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
            if (parameter_start_phase > 0xb4)
              parameter_start_phase = 0xb4;
          }
        }
        if (key == 3 || key == 0x21) {
          *w44 = 0;
          if (*m25 == 0) {
            if (parameter_current_calibration_a > 0xdac)
              (parameter_current_calibration_a)--;
          }
          if (*m25 == 1) {
            if (parameter_current_calibration_b > 0xdac)
              (parameter_current_calibration_b)--;
          }
          if (*m25 == 2) {
            if (parameter_current_calibration_c > 0xdac)
              (parameter_current_calibration_c)--;
          }
          if (*m25 == 3) {
            if (parameter_field_calibration > 0xdac)
              (parameter_field_calibration)--;
          }
          if (*m25 == 4) {
            if (parameter_voltage_calibration > 0xdac)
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
        *w58 = 0xfa;
      }
    }

    (*w58)++;

    if (*w58 == 0xfb) {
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

    if (*w58 > 0x1f4) {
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
    if (*w44 >= 0x1388) {
      *w44 = 0;
      parameters_sync_to_eeprom();
      ui_screen_id = 1;
      display_show_main_screen();
      return;
    }
    return;
  }

  /* 主菜单：10 个菜单项选择与进入（含语言选择项）。 */
  if (ui_screen_id == 2) {
    volatile uint8_t *menu = &ui_screen_id;
    volatile uint8_t *m2 = &ui_item_index;
    volatile uint32_t *to = &ui_menu_timeout_ticks;

    if (key == 4) {
      *to = 0;
      *menu = 1;
      display_show_main_screen();
      return;
    }

    if (key == 2 || key == 3) {
      *to = 0;
      if (key == 3) {
        (*m2)++;
        if (*m2 > 9)
          *m2 = 9;
      }
      if (key == 2) {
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

    if (key == 1) {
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
        ui_redraw_ticks = 0xfa;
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
        ui_redraw_ticks = 0xfa;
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
        ui_redraw_ticks = 0xfa;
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
        ui_redraw_ticks = 0xfa;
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
    if (*to >= 0x1388) {
      *to = 0;
      *menu = 1;
      display_show_main_screen();
    }
    return;
  }

  /* 语言选择屏：切换中文/English，SET 保存并返回主菜单。 */
  if (ui_screen_id == 0x0d) {
    volatile uint8_t *m2 = &ui_item_index;
    volatile uint32_t *to = &ui_menu_timeout_ticks;

    if (key == 2 || key == 3) {
      *m2 = (*m2 == UI_LANGUAGE_CHINESE) ? UI_LANGUAGE_ENGLISH : UI_LANGUAGE_CHINESE;
      *to = 0;
      display_draw_string(UI_TEXT_LANGUAGE_ZH, 1, 0, *m2 == UI_LANGUAGE_CHINESE);
      display_draw_string(UI_TEXT_LANGUAGE_EN, 2, 0, *m2 == UI_LANGUAGE_ENGLISH);
    }
    if (key == 1)
      ui_language_save(*m2);
    if (key == 1 || key == 4) {
      ui_screen_id = 2;
      *m2 = 9;
      display_clear();
      display_draw_string(UI_STR_MENU_MANUAL_CURRENT_BALANCE, 0, 0, 0);
      display_draw_string(UI_TEXT_MENU_LANGUAGE, 1, 0, 1);
      display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 2, 0, 0);
      display_draw_string(UI_STR_CALIBRATION_RESULT_VALUE_4, 3, 0, 0);
      return;
    }
    if (++(*to) >= 0x1388) {
      *to = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
    return;
  }

  /* 基本参数屏：16 项参数分 4 页导航、编辑与保存。 */
  if (ui_screen_id == 3) {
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

    if (key == 1) {
      ui_menu_timeout_ticks = 0;
      (ui_edit_mode)++;
      if (ui_edit_mode > 1)
        ui_edit_mode = 0;

      ui_redraw_ticks = (ui_edit_mode == 0) ? 0xfa : 0x1f4;
    }

    else if (key == 4) {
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

    else if ((key == 2 || key == 3) && ui_edit_mode == 0) {
      ui_menu_timeout_ticks = 0;
      if (key == 3) {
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
      ui_redraw_ticks = 0xfa;
    }

    else if ((key == 2 || key == 0x16 || key == 3 || key == 0x21) && ui_edit_mode == 1) {
      ui_menu_timeout_ticks = 0;
      it = ui_item_index;
      if (it == 0) {
        if (key == 3 || key == 0x21) {
          if (*b2c == 0)
            *b2c = 3;
          (*b2c)--;
        } else {
          (*b2c)++;
          if (*b2c > 2)
            *b2c = 0;
        }
      } else if (it >= 1 && it <= 5) {
        if (key == 2) {
          if (it == 1) {
            (*w34)++;
            if (*w34 > 0x1770)
              *w34 = 0x1770;
          } else if (it == 2) {
            (*w30)++;
            if (*w30 > 0x1770)
              *w30 = 0x1770;
          } else if (it == 3) {
            (*w38)++;
            if (*w38 > 0x1770)
              *w38 = 0x1770;
          } else if (it == 4) {
            (*w40)++;
            if (*w40 > *w34 + 1)
              *w40 = *w34 + 1;
          } else {
            (*w3c)++;
            if (*w3c > *w30 + 1)
              *w3c = *w30 + 1;
          }
        } else if (key == 0x16) {
          if (it == 1) {
            *w34 += 5;
            if (*w34 > 0x1770)
              *w34 = 0x1770;
          } else if (it == 2) {
            *w30 += 5;
            if (*w30 > 0x1770)
              *w30 = 0x1770;
          } else if (it == 3) {
            *w38 += 5;
            if (*w38 > 0x1770)
              *w38 = 0x1770;
          } else if (it == 4) {
            *w40 += 5;
            if (*w40 > *w34 + 1)
              *w40 = *w34 + 1;
          } else {
            *w3c += 5;
            if (*w3c > *w30 + 1)
              *w3c = *w30 + 1;
          }
        } else if (key == 3) {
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
        if (key == 3 || key == 0x21) {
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
            if (*b4c > 0x28)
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
            if (*b44 > 0xc8)
              *b44 = 0xc8;
            break;
          case 7:
            (*b45)++;
            if (*b45 > 0xc8)
              *b45 = 0xc8;
            break;
          case 8:
            (*w48)++;
            if (*w48 > 0xb4)
              *w48 = 0xb4;
            break;
          case 9:
            (*b4c)++;
            if (*b4c > 0xa0)
              *b4c = 0xa0;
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
            if (*w58 > 0xb4)
              *w58 = 0xb4;
            break;
          }
        }
      }
      ui_redraw_ticks = 0xfa;
    }

    (ui_redraw_ticks)++;
    if (ui_redraw_ticks == 0xfb)
      ui_draw_basic_parameter_page(ui_item_index);

    if (ui_redraw_ticks > 0x1f4) {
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
    if (ui_menu_timeout_ticks >= 0x1388) {
      ui_menu_timeout_ticks = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
    return;
  }

  /* 保护参数屏：10 项保护阈值/时间参数分页编辑与保存。 */
  if (ui_screen_id == 4) {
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

    if (key == 1) {
      *t44 = 0;
      (*m26)++;
      if (*m26 > 1)
        *m26 = 0;
      *t58 = (*m26 == 0) ? 0xfa : 0x1f4;
    }

    else if (key == 4) {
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

    else if ((key == 2 || key == 3) && *m26 == 0) {
      *t44 = 0;
      if (key == 3) {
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
      *t58 = 0xfa;
    }

    else if ((key == 2 || key == 0x16 || key == 3 || key == 0x21) && *m26 == 1) {
      uint32_t it = *m25;
      *t44 = 0;
      if (key == 2 || key == 0x16) {

        if (it == 1) {
          (*b_bc)++;
          if (*b_bc > 0xc8)
            *b_bc = 0xc8;
        } else if (it == 3) {
          (*b_c4)++;
          if (*b_c4 > 0xc8)
            *b_c4 = 0xc8;
        } else if (it == 5) {
          (*b_cc)++;
          if (*b_cc > 0xc8)
            *b_cc = 0xc8;
        } else if (it == 7) {
          (*b_d4)++;
          if (*b_d4 > 0xc8)
            *b_d4 = 0xc8;
        } else if (it == 8) {
          (*b_d5)++;
          if (*b_d5 > 1)
            *b_d5 = 1;
        } else if (it == 9) {
          (*b_d6)++;
          if (*b_d6 > 0x3c)
            *b_d6 = 0x3c;
        }

        if (it == 0) {
          *w_b8 += (key == 0x16) ? 5 : 1;
          if (*w_b8 > *w34)
            *w_b8 = *w34;
        } else if (it == 2) {
          *w_c0 += (key == 0x16) ? 5 : 1;
          if (*w_c0 > *w34)
            *w_c0 = *w34;
        } else if (it == 4) {
          *w_c8 += (key == 0x16) ? 5 : 1;
          if (*w_c8 > *w30)
            *w_c8 = *w30;
        } else if (it == 6) {
          *w_d0 += (key == 0x16) ? 5 : 1;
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
          if (key == 0x21) {
            uint32_t w = (v < 6) ? 5 : v;
            *w_b8 = w - 5;
          } else if (v)
            *w_b8 = v - 1;
        } else if (it == 2) {
          uint32_t v = *w_c0;
          if (key == 0x21) {
            uint32_t w = (v < 6) ? 5 : v;
            *w_c0 = w - 5;
          } else if (v)
            *w_c0 = v - 1;
        } else if (it == 4) {
          uint32_t v = *w_c8;
          if (key == 0x21) {
            uint32_t w = (v < 6) ? 5 : v;
            *w_c8 = w - 5;
          } else if (v)
            *w_c8 = v - 1;
        } else if (it == 6) {
          uint32_t v = *w_d0;
          if (key == 0x21) {
            uint32_t w = (v < 6) ? 5 : v;
            *w_d0 = w - 5;
          } else if (v)
            *w_d0 = v - 1;
        }
      }
      *t58 = 0xfa;
    }

    (*t58)++;
    if (*t58 == 0xfb)
      ui_draw_protection_parameter_page(*m25);

    if (*t58 > 0x1f4) {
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
    if (*t44 >= 0x1388) {
      *t44 = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
    return;
  }

  /* 通信参数屏：地址、波特率、校验位、通信检测设置。 */
  if (ui_screen_id == 5) {
    volatile uint8_t *m2 = &ui_item_index;
    volatile uint8_t *menu3 = &ui_edit_mode;
    volatile uint32_t *tout = &ui_menu_timeout_ticks;
    volatile uint32_t *t3 = &ui_redraw_ticks;

    if (key == 1) {
      *tout = 0;
      (*menu3)++;
      if (*menu3 > 1)
        *menu3 = 0;
      *t3 = (*menu3 == 0) ? 0xfa : 0x1f4;
    }

    else if (key == 4) {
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

    else if ((key == 2 || key == 3) && *menu3 == 0) {
      *tout = 0;
      if (key == 3) {
        (*m2)++;
        if (*m2 > 3)
          *m2 = 3;
      }
      if (key == 2) {
        if (*m2 > 0)
          (*m2)--;
      }
      if (*m2 < 4) {
        display_draw_string(UI_STR_COMMUNICATION_LABEL_01, 0, 0, 0);
        display_draw_string(UI_STR_COMMUNICATION_LABEL_02, 1, 0, 0);
        display_draw_string(UI_STR_COMMUNICATION_LABEL_03, 2, 0, 0);
        display_draw_string(UI_STR_COMMUNICATION_LABEL_04, 3, 0, 0);
      }
      *t3 = 0xfa;
    }

    else if ((key == 2 || key == 0x16 || key == 3 || key == 0x21) && *menu3 == 1) {
      if (key == 2 || key == 0x16) {
        *tout = 0;
        if (*m2 == 0) {
          if (parameter_slave_address >= 0xf6)
            parameter_slave_address = 0xf6;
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
      if (key == 3 || key == 0x21) {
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
      *t3 = 0xfa;
    }

    (*t3)++;
    if (*t3 == 0xfb) {
      if (*m2 < 4)
        ui_draw_communication_parameter_page(*m2);
    }

    if (*t3 > 0x1f4) {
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
    if (*tout >= 0x1388) {
      *tout = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
    return;
  }

  /* 通信/校准密码输入屏。 */
  if (ui_screen_id == 6) {
    volatile uint8_t *m2 = &ui_item_index;
    volatile uint32_t *tout = &ui_menu_timeout_ticks;
    volatile uint8_t *pwd_buf = password_input_buffer;

    if (key == 1) {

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
      i2c_write_reg(0, 5);
      i2c_write_reg(0, 6);
      for (;;) {
      }
    } else if (key == 0xe) {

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
      i2c_write_reg(0, 5);
      i2c_write_reg(0, 6);
      i2c_write_reg(0, 7);
      i2c_write_reg(0, 8);
      for (;;) {
      }
    } else if (key == 4) {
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
    } else if (key > 0) {

      if (*m2 < 6) {
        pwd_buf[*m2] = (uint8_t)key;
        display_draw_char8(0x2a, 1, (uint8_t)(*m2 + 7), 0);
        (*m2)++;
      }
      return;
    }

    (*tout)++;
    if (*tout >= 0x1388) {
      *tout = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
    return;
  }

  /* PID 参数屏：PID 模式与 4 组 P/I 参数编辑。 */
  if (ui_screen_id == 7) {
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

    if (key == 1) {
      *tm = 0;
      (*m3)++;
      if (*m3 > 1)
        *m3 = 0;
      if (*m3 == 0)
        *tm3 = 0xfa;
      if (*m3 == 1)
        *tm3 = 0x1f4;
    }

    else if (key == 4) {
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

    if ((key == 2 || key == 3) && *m3 == 0 && *pm == 4) {
      *tm = 0;
      if (key == 3) {
        (*m2)++;
        if (*m2 > 8)
          *m2 = 8;
      }
      if (key == 2) {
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
      *tm3 = 0xfa;
    }

    if ((key == 2 || key == 0x16 || key == 3 || key == 0x21) && *m3 == 1) {
      if (key == 3 || key == 0x21) {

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
          if (*p4 >= 0x80)
            *p4 = 0x80;
        }
        if (*m2 == 2 && *pm == 4) {
          (*i4)++;
          if (*i4 >= 0x80)
            *i4 = 0x80;
        }
        if (*m2 == 4) {
          (*g1)++;
          if (*g1 >= 0xfa)
            *g1 = 0xfa;
        }
        if (*m2 == 5) {
          (*g2)++;
          if (*g2 > *g1)
            *g2 = *g1;
        }
        if (*m2 == 6) {
          (*g3)++;
          if (*g3 >= 0xfa)
            *g3 = 0xfa;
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
      *tm3 = 0xfa;
    }

    (*tm3)++;
    if (*tm3 == 0xfb) {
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

    if (*tm3 > 0x1f4) {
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
    if (*tm >= 0xc350) {
      *tm = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
    return;
  }

  /* 同步校准屏：频率偏移调整与启停状态切换。 */
  if (ui_screen_id == 8) {
    volatile uint8_t *run_flag = &run_config_flag;
    volatile uint8_t *status8 = &ui_status_mode;
    volatile uint8_t *scr_set = &output_enable_state;

    *scr_set = 1;

    if (key == 3 || key == 0x21) {
      ui_menu_timeout_ticks = 0;
      (parameter_frequency_adjust)++;
      if (parameter_frequency_adjust > 0x2b0)
        parameter_frequency_adjust = 0x2b0;
      display_draw_offset(parameter_frequency_adjust, 2, 7, 1);
    }
    if (key == 2 || key == 0x16) {
      ui_menu_timeout_ticks = 0;
      if (parameter_frequency_adjust < 0x45)
        parameter_frequency_adjust = 0x45;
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
    if (key == 5) {
      *run_flag = 1;
      ui_menu_timeout_ticks = 0;
    }
    if (key == 6) {
      *run_flag = 0;
      ui_menu_timeout_ticks = 0;
      board_outputs_set_safe();
    }
    output_run_stop_preset();
    if (key == 4) {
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
        i2c_write_reg((uint16_t)eeprom_shadow_frequency_adjust >> 8, 0xc9);
        i2c_write_reg((uint8_t)eeprom_shadow_frequency_adjust, 0xca);
      }
      board_outputs_set_safe();
      *run_flag = 0;
      output_run_stop_preset();
      *scr_set = 0;
      *status8 = 0;
      return;
    }

    (ui_menu_timeout_ticks)++;
    if (ui_menu_timeout_ticks >= 0x3a98) {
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

  /* 运行时间查询屏：显示本次/累计运行时间，支持统计清零。 */
  if (ui_screen_id == 0xb) {
    if (key == 4) {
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

    if (key == 0x17) {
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
    if (ui_menu_timeout_ticks >= 0x1388) {
      ui_menu_timeout_ticks = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
    return;
  }

  /* 产品版本信息屏：显示型号、版本、厂商、电话等产品信息。 */
  if (ui_screen_id == 9) {
    if (key == 4) {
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
    if (ui_menu_timeout_ticks >= 0x3a98) {
      ui_menu_timeout_ticks = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
    return;
  }

  /* 手动均流/相角平衡屏：调整平衡角并保存到 EEPROM。 */
  if (ui_screen_id == 0x5a) {
    volatile uint8_t *bal_ang = &parameter_phase_calib;
    volatile uint8_t *bal_eep = &eeprom_shadow_phase_calib;
    volatile uint8_t *stat_l = &ui_status_mode;
    volatile uint32_t *timeout = &ui_menu_timeout_ticks;
    volatile uint8_t *scr_set = &output_enable_state;

    *scr_set = 1;
    if (key == 2 || key == 0x16) {
      *timeout = 0;
      (*bal_ang)++;
      if (*bal_ang > 0xc7)
        *bal_ang = 0xc7;
      display_draw_signed_angle(*bal_ang, 2, 7, 1);
    }
    if (key == 3 || key == 0x21) {
      *timeout = 0;
      if (*bal_ang < 2)
        *bal_ang = 2;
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

    if (key == 5) {
      run_config_flag = 1;
      *timeout = 0;
    }
    if (key == 6) {
      run_config_flag = 0;
      *timeout = 0;
    }
    output_run_stop_preset();

    if (key == 4) {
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
        i2c_write_reg(*bal_eep, 0x1c);
      }
      run_config_flag = 0;
      output_run_stop_preset();
      *scr_set = 0;
      return;
    }

    (*timeout)++;
    if (*timeout >= 0x3a98) {
      *timeout = 0;
      run_config_flag = 0;
      ui_screen_id = 1;
      display_show_main_screen();
      *scr_set = 0;
    }
    return;
  }

  /* 运行时间清零确认屏。 */
  if (ui_screen_id == 0xc) {
    volatile uint32_t *timeout = &ui_menu_timeout_ticks;

    if (key == 4) {
      ui_screen_id = 1;
      display_show_main_screen();
      return;
    }
    if (key == 0x17) {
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
    if (*timeout >= 0x1388) {
      *timeout = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
    return;
  }

  /* 故障状态显示屏：显示当前故障代码与说明。 */
  if (ui_screen_id == 0x14) {
    volatile uint32_t *timeout3 = &ui_redraw_ticks;
    volatile uint32_t *timeout = &ui_menu_timeout_ticks;

    if (key == 4) {
      ui_screen_id = 1;
      display_show_main_screen();
      return;
    }
    (*timeout3)++;
    if (*timeout3 > 0xfa) {
      *timeout3 = 0;
      display_draw_string(UI_STR_STATUS_MONITOR_TITLE, 0, 4, 0);
      if (output_fault_flags == 0) {
        display_draw_string(UI_STR_STATUS_MONITOR_LABEL, 2, 0, 0);
        return;
      }

      if (output_fault_flags & 0x4)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_1, 2, 0, 0);
      if (output_fault_flags & 0x2)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_1, 2, 0, 0);
      if (output_fault_flags & 0x1)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_1, 2, 0, 0);
      if (output_fault_flags & 0x8)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_2, 2, 0, 0);
      if (output_fault_flags & 0x10)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_3, 2, 0, 0);
      if (output_fault_flags & 0x20)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_4, 2, 0, 0);
      if (output_fault_flags & 0x40)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_5, 2, 0, 0);
      if (output_fault_flags & 0x80)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_6, 2, 0, 0);
      if (output_fault_flags & 0x100)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_7, 2, 0, 0);
      if (output_fault_flags & 0x200)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_8, 2, 0, 0);
      if (output_fault_flags & 0x400)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_9, 2, 0, 0);
      if (output_fault_flags & 0x800)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_10, 2, 0, 0);
      if (output_fault_flags & 0x1000)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_11, 2, 0, 0);
      if (output_fault_flags & 0x4000)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_12, 2, 0, 0);
      if (output_fault_flags & 0x8000)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_13, 2, 0, 0);
      if (output_fault_flags & 0x2000)
        display_draw_string(UI_STR_STATUS_MONITOR_FAULT_14, 2, 0, 0);
    }

    (*timeout)++;
    if (*timeout >= 0x1388) {
      *timeout = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
    return;
  }

  /* 认证输入屏：输入认证码并校验。 */
  if (ui_screen_id == 0x1e) {
    volatile uint32_t *t2 = &ui_password_timeout_ticks;

    if (key == 4) {
      ui_screen_id = 1;
      display_show_main_screen();
      ui_menu_timeout_ticks = 0;
      return;
    }

    if (key == 1 && run_config_flag == 0) {
      display_clear();
      ui_screen_id = 0xa;
      ui_item_index = 0;
      ui_menu_timeout_ticks = 0;
      *t2 = 0x3c;
      ui_refresh_counter = 0;
      display_draw_string(UI_STR_MAIN_CALIBRATION_LABEL, 1, 0, 0);
      display_draw_string(UI_STR_MAIN_CALIBRATION_VALUE, 3, 7, 0);
      return;
    }

    (ui_refresh_counter)++;
    if (ui_refresh_counter >= 0x15e) {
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
        } while (delay_loop_inner_ticks < 0x7d0);
        watchdog_feed();
        (delay_loop_outer_ticks)++;
      } while (delay_loop_outer_ticks < 0xbb8);
      display_draw_string(UI_STR_RESTARTING, 3, 0xa, 0);
      delay_loop_outer_ticks = 0;
      do {
        delay_loop_inner_ticks = 0;
        do {
          (delay_loop_inner_ticks)++;
        } while (delay_loop_inner_ticks < 0x7d0);
        watchdog_feed();
        (delay_loop_outer_ticks)++;
      } while (delay_loop_outer_ticks < 0xbb8);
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
      if (key == 5 || input_terminal_event == TERMINAL_EVENT_START) {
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
      if (key == 6 || input_terminal_event == TERMINAL_EVENT_STOP) {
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
      if (key == 2 || key == 0x16) {
        (parameter_edit_value)++;
        if (parameter_edit_value >= 0x3e8)
          parameter_edit_value = 0x3e8;
        if (parameter_edit_value <= 0xa)
          parameter_edit_value = 0xa;
        display_draw_fixed_1dec(parameter_edit_value, 0, 9, 0);
      }
      if (key == 3 || key == 0x21) {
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
  }

  (ui_menu_timeout_ticks)++;
  if (ui_menu_timeout_ticks >= 0x1388) {
    ui_menu_timeout_ticks = 0;
    ui_screen_id = 1;
    display_show_main_screen();
  }
}
