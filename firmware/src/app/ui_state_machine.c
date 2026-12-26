/* 人机界面状态机：公共状态更新、主入口与页面分发。 */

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

/* 密码校验反馈延时：外层 10000 次、内层 1000 次，每完成一次外层喂狗。 */
void ui_delay_for_password_feedback(void) {
  delay_loop_outer_ticks = 0;
  for (;;) {
    delay_loop_inner_ticks = 0;
    do {
      (delay_loop_inner_ticks)++;
    } while (delay_loop_inner_ticks < UI_WATCHDOG_DELAY_INNER_FAST_TICKS);
    watchdog_feed();
    (delay_loop_outer_ticks)++;
    if (delay_loop_outer_ticks >= UI_WATCHDOG_DELAY_OUTER_LONG_TICKS)
      break;
  }
}

/* 公共入口：处理按键唤醒/背光超时、EEPROM 自动保存、故障映射与输出保护、
 * 运行时间统计及输入/采样丢失检测。 */
static void ui_state_machine_update_entry(key_code_t key_code) {
  (lcd_backlight_timeout_ticks)++;
  if (key_code > 0) {
    lcd_backlight_timeout_ticks = 0;
    lcd_backlight_set(1);
  }

  if (lcd_backlight_timeout_ticks > UI_BACKLIGHT_IDLE_TICKS) {
    lcd_backlight_timeout_ticks = 0;
    lcd_backlight_set(0);
  }

  if (input_debounce_p09() == 1) {
    if (parameter_runtime_hours != eeprom_shadow_runtime_hours) {
      eeprom_shadow_runtime_hours = parameter_runtime_hours;
      i2c_write_reg((eeprom_shadow_runtime_hours >> 8) & 0xff, EEPROM_REG_RUNTIME_HOURS);
      i2c_write_reg(eeprom_shadow_runtime_hours & 0xff, EEPROM_REG_RUNTIME_HOURS + 1);
    }
    if (parameter_runtime_minutes != eeprom_shadow_runtime_minutes) {
      eeprom_shadow_runtime_minutes = parameter_runtime_minutes;
      i2c_write_reg((eeprom_shadow_runtime_minutes >> 8) & 0xff, EEPROM_REG_RUNTIME_MINUTES);
      i2c_write_reg(eeprom_shadow_runtime_minutes & 0xff, EEPROM_REG_RUNTIME_MINUTES + 1);
    }
    if (parameter_edit_value != eeprom_shadow_edit_value) {
      eeprom_shadow_edit_value = parameter_edit_value;
      i2c_write_reg((eeprom_shadow_edit_value >> 8) & 0xff, EEPROM_REG_EDIT_VALUE);
      i2c_write_reg(eeprom_shadow_edit_value & 0xff, EEPROM_REG_EDIT_VALUE + 1);
    }
    parameters_sync_to_eeprom();
  }

  if (output_fault_flags != 0) {

    if (output_fault_flags & FAULT_PHASE_C_LOSS)
      fault_code = 1;
    if (output_fault_flags & FAULT_PHASE_B_LOSS)
      fault_code = 1;
    if (output_fault_flags & FAULT_PHASE_A_LOSS)
      fault_code = 1;
    if (output_fault_flags & FAULT_PHASE_IMBALANCE)
      fault_code = 2;
    if (output_fault_flags & FAULT_SEVERE_PHASE_IMBALANCE)
      fault_code = 3;
    if (output_fault_flags & FAULT_CURRENT_LIMIT)
      fault_code = 4;
    if (output_fault_flags & FAULT_OUTPUT_TIMEOUT)
      fault_code = 5;
    if (output_fault_flags & FAULT_OVERVOLTAGE)
      fault_code = 6;
    if (output_fault_flags & FAULT_UNDERVOLTAGE)
      fault_code = 7;
    if (output_fault_flags & FAULT_FEEDBACK_TIMEOUT)
      fault_code = 8;
    if (output_fault_flags & FAULT_EXTERNAL_INPUT)
      fault_code = 9;
    if (output_fault_flags & FAULT_EXTERNAL_RESET)
      fault_code = 0xa;
    if (output_fault_flags & FAULT_HARDWARE_RESET)
      fault_code = 0xb;
    if (output_fault_flags & FAULT_FEEDBACK_LOSS)
      fault_code = 0xc;
    if (output_fault_flags & FAULT_EMERGENCY_STOP)
      fault_code = 0xd;
    if (output_fault_flags & FAULT_STARTUP_TIMEOUT)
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
    if (runtime_tick > UI_RUNTIME_TICK_PERIOD_TICKS) {
      runtime_tick = 0;
      (runtime_current_minute)++;
      (parameter_runtime_minutes)++;
      if (runtime_current_minute >= UI_MINUTES_PER_HOUR) {
        runtime_current_minute = 0;
        (runtime_current_hour)++;
      }
      if (parameter_runtime_minutes >= UI_MINUTES_PER_HOUR) {
        parameter_runtime_minutes = 0;
        (parameter_runtime_hours)++;
      }
    }
  }

  debounce_p116_result = input_debounce_p116();
  if (output_fault_flags == 0 && debounce_p116_result == 2)
    output_fault_flags |= FAULT_EXTERNAL_RESET;
  (fault_check_cycle)++;
  if (fault_check_cycle > UI_PHASE_LOSS_CHECK_INTERVAL_TICKS) {
    fault_check_cycle = 0;
    if (eint1_flag == 0 && parameter_phase_loss_enable > 0) {
      (fault_miss_eint2)++;
      if (fault_miss_eint2 == 5) {
        fault_miss_eint2 = 0;
        output_fault_flags |= FAULT_PHASE_A_LOSS;
      }
    } else {
      fault_miss_eint2 = 0;
      output_fault_flags &= ~(uint32_t)FAULT_PHASE_A_LOSS;
    }
    if (eint2_flag == 0 && parameter_phase_loss_enable > 0) {
      (fault_miss_eint3)++;
      if (fault_miss_eint3 == 5) {
        fault_miss_eint3 = 0;
        output_fault_flags |= FAULT_PHASE_B_LOSS;
      }
    } else {
      fault_miss_eint3 = 0;
      output_fault_flags &= ~(uint32_t)FAULT_PHASE_B_LOSS;
    }
    if (eint3_flag == 0 && parameter_phase_loss_enable > 0) {
      (fault_miss_adc)++;
      if (fault_miss_adc == 5) {
        fault_miss_adc = 0;
        output_fault_flags |= FAULT_PHASE_C_LOSS;
      }
    } else {
      fault_miss_adc = 0;
      output_fault_flags &= ~(uint32_t)FAULT_PHASE_C_LOSS;
    }
    eint1_flag = 0;
    eint2_flag = 0;
    eint3_flag = 0;
  }
}

static void ui_state_machine_dispatch_pages(key_code_t key_code);

/* 界面状态机主入口：更新公共状态后按当前页面编号分发事件。 */
void ui_state_machine_process(key_code_t key_code) {
  ui_state_machine_update_entry(key_code);
  ui_state_machine_dispatch_pages(key_code);
}

/* 根据当前页面编号分发到对应页面处理函数。 */
static void ui_state_machine_dispatch_pages(key_code_t key_code) {
  switch (ui_screen_id) {
  case UI_SCREEN_MAIN_MENU:
    ui_page_main(key_code);
    return;
  case UI_SCREEN_CALIBRATION_MENU:
    ui_page_calibration_menu(key_code);
    return;
  case UI_SCREEN_CALIBRATION_ACTIVE:
    ui_page_calibration_active(key_code);
    return;
  case UI_SCREEN_CALIBRATION_RESULT:
    ui_page_calibration_result(key_code);
    return;
  case UI_SCREEN_BASIC_PARAMETERS:
    ui_page_basic_parameters(key_code);
    return;
  case UI_SCREEN_BASIC_PARAMETER_EDIT:
    ui_page_basic_parameter_edit(key_code);
    return;
  case UI_SCREEN_PROTECTION_PARAMETERS:
    ui_page_protection(key_code);
    return;
  case UI_SCREEN_COMMUNICATION_PARAMETERS:
    ui_page_communication(key_code);
    return;
  case UI_SCREEN_PHASE_CALIBRATION:
    ui_page_phase_calibration(key_code);
    return;
  case UI_SCREEN_RUNTIME_QUERY:
    ui_page_runtime_query(key_code);
    return;
  case UI_SCREEN_VERSION:
    ui_page_version(key_code);
    return;
  case UI_SCREEN_MANUAL_BALANCE:
    ui_page_manual_balance(key_code);
    return;
  case UI_SCREEN_RUNTIME_CLEAR:
    ui_page_runtime_clear(key_code);
    return;
  case UI_SCREEN_STATUS_MONITOR:
    ui_page_status_monitor(key_code);
    return;
  case UI_SCREEN_RUNTIME_HOURS:
    ui_page_runtime_hours(key_code);
    return;
  case UI_SCREEN_PID_PARAMETERS:
    ui_page_pid(key_code);
    return;
  case UI_SCREEN_AUTHENTICATION:
    ui_page_authentication(key_code);
    return;
  case UI_SCREEN_LANGUAGE:
    ui_page_language(key_code);
    return;
  default:
    (ui_menu_timeout_ticks)++;
    if (ui_menu_timeout_ticks >= UI_IDLE_TIMEOUT_TICKS) {
      ui_menu_timeout_ticks = 0;
      ui_screen_id = 1;
      display_show_main_screen();
    }
  }
}
