/* 联锁/错误屏频率微调与 EEPROM 同步。 */

#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "drivers/i2c.h"
#include "app/parameters.h"
#include "drivers/lcd.h"
#include "app/ui_strings.h"
#include "app/input.h"
#include "app/frequency_adjust.h"

/* 产生输入采样节拍时，如果频率微调活动值与 EEPROM 影子值不同，
 * 先更新影子值并把 16 位新值按高字节/低字节写入 EEPROM 0xC9/0xCA。 */
static void frequency_adjust_sync_eeprom(void) {
  if (input_debounce_p09() == 1 && parameter_frequency_adjust != eeprom_shadow_frequency_adjust) {
    eeprom_shadow_frequency_adjust = parameter_frequency_adjust;
    i2c_write_reg((uint16_t)eeprom_shadow_frequency_adjust >> 8, EEPROM_REG_FREQUENCY_ADJUST);
    i2c_write_reg((char)eeprom_shadow_frequency_adjust, EEPROM_REG_FREQUENCY_ADJUST + 1);
  }
}

/* 联锁屏按键处理：上下键调整频率偏移并刷新显示，启停键切运行配置并更新文字。 */
void frequency_adjust_process(int key_code) {
  frequency_adjust_sync_eeprom();
  if (key_code == 2 || key_code == 0x16) {
    parameter_frequency_adjust = parameter_frequency_adjust + 1;
    if (0x2b0 < parameter_frequency_adjust) {
      parameter_frequency_adjust = 0x2b0;
    }
    display_draw_offset(parameter_frequency_adjust, 2, 7, 1);
  }
  if (key_code == 3 || key_code == 0x21) {
    if (parameter_frequency_adjust < 0x45) {
      parameter_frequency_adjust = 0x45;
    }
    parameter_frequency_adjust = parameter_frequency_adjust - 1;
    display_draw_offset(parameter_frequency_adjust, 2, 7, 1);
  }
  if (key_code == 5) {
    run_config_flag = 1;
    display_draw_string(UI_STR_STATUS_OUTPUT_DISABLED, 3, 0xb, 0);
  }
  if (key_code == 6) {
    run_config_flag = 0;
    display_draw_string(UI_STR_FREQUENCY_STOPPED, 3, 0xb, 0);
  }
  return;
}
