/* 固件入口、启动初始化序列与主循环。 */

#include <stdbool.h>
#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "system/system.h"
#include "bsp/gpio.h"
#include "drivers/lcd.h"
#include "drivers/i2c.h"
#include "drivers/adc.h"
#include "drivers/uart3.h"
#include "drivers/timer.h"
#include "drivers/exti.h"
#include "protocol/modbus.h"
#include "app/input.h"
#include "app/parameters.h"
#include "app/ui_state_machine.h"
#include "app/ui_strings.h"
#include "app/output_stage.h"
#include "app/auth.h"
#include "app/frequency_adjust.h"
#include "app/language.h"

/* 主循环每拍调用前的保留钩子，当前为空操作。 */
static void startup_idle_hook(void) {
  return;
}

/* 系统入口。初始化顺序：
 * SystemInit → board_pins_configure → lcd_gpio_init → delay_startup_settle →
 * timer0_init → input_gpio_init → i2c_gpio_init → adc_init → parameters_load_config →
 * ui_language_load → board_pins_configure → gpio2_init → timer1_init/timer2_init →
 * eint1_init/eint2_init/eint3_init → uart3_init → delay_startup_settle →
 * display_show_main_screen → auth_verify_loop → watchdog_init(200) → 主循环。
 * 认证永久放行属于已授权定制：auth_pass_flag=0（通过）后进入主循环；
 * 安全联锁输入有效时显示联锁提示并循环执行频率调节/停机预设。 */
void main(void) {
  int interlock_state;

  SystemInit();
  board_pins_configure();
  lcd_gpio_init();
  delay_startup_settle();
  timer0_init();
  input_gpio_init();
  i2c_gpio_init();
  adc_init();
  parameters_load_config();
  ui_language_load();
  board_pins_configure();
  gpio2_init();
  timer1_init();
  timer2_init();
  eint1_init();
  eint2_init();
  eint3_init();
  uart3_init(0x15);
  delay_startup_settle();
  display_show_main_screen();
  auth_verify_loop();
  watchdog_init(200);

  /* 认证永久放行（授权定制）：忽略挑战/重试结果，0=通过。 */
  auth_pass_flag = 0;
  if (auth_pass_flag != 0) {
    /* 认证失败：锁机屏（认证已永久放行，正常不可达） */
    display_clear();
    display_draw_string(UI_STR_AUTH_LOCK_LINE_1, 0, 4, 0);
    display_draw_string(UI_STR_CPU_ERROR, 2, 4, 0);
    for (;;) {
      watchdog_feed();
    }
  }

  interlock_state = input_check_interlock();
  if (interlock_state > 0) {
    /* 安全联锁触发（P0.2/P0.3）：显示联锁错误屏 + 降频 + 停机预设 */
    display_clear();
    display_draw_string(UI_STR_INTERLOCK_TITLE, 0, 4, 0);
    display_draw_string(UI_STR_INTERLOCK_LINE_2, 1, 2, 0);
    display_draw_string(UI_STR_INTERLOCK_LINE_3, 2, 2, 0);
    display_draw_offset(parameter_frequency_adjust, 2, 7, 1);
    display_draw_string(UI_STR_INTERLOCK_LINE_4, 3, 0, 0);
    for (;;) {
      if (system_tick_ready == 1) {
        system_tick_ready = 0;
        system_input_code = input_scan();
        frequency_adjust_process(system_input_code);
        output_run_stop_preset();
        watchdog_feed();
      }
    }
  }

  /* 主循环（正常运行态） */
  for (;;) {
    if (system_tick_ready == 1) {
      system_tick_ready = 0;
      startup_idle_hook();
      adc0_scan_channels();
      system_input_code = input_scan();
      adc0_scan_channels();
      ui_state_machine_process(system_input_code);
      output_stage();
      watchdog_feed();
      uart3_rx_timeout_monitor();
      modbus_process_frame();
    }
  }
}
