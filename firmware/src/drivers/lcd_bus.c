/* 12864 LCD 总线时序、背光与初始化。 */

#include <stdbool.h>
#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "system/system.h"
#include "bsp/gpio.h"
#include "bsp/board_pins.h"
#include "drivers/lcd.h"

/* 背光控制线开关（P1.24）。 */
void lcd_backlight_set(int on) {
  if (on < 1) {
    FIO1->CLR = FIO1->CLR | LCD_FIO1_BACKLIGHT_MASK;
  } else {
    FIO1->SET = FIO1->SET | LCD_FIO1_BACKLIGHT_MASK;
  }
  return;
}

/* 按位设置 P1.0-7 数据线（DB0-7）。 */
void lcd_write_data_byte(uint32_t byte_val) {
  if ((byte_val & 0x80) == 0) {
    FIO1->CLR = FIO1->CLR | LCD_FIO1_DATA_DB7_MASK;
  } else {
    FIO1->SET = FIO1->SET | LCD_FIO1_DATA_DB7_MASK;
  }
  if ((byte_val & 0x40) == 0) {
    FIO1->CLR = FIO1->CLR | LCD_FIO1_DATA_DB6_MASK;
  } else {
    FIO1->SET = FIO1->SET | LCD_FIO1_DATA_DB6_MASK;
  }
  if ((byte_val & 0x20) == 0) {
    FIO1->CLR = FIO1->CLR | LCD_FIO1_DATA_DB5_MASK;
  } else {
    FIO1->SET = FIO1->SET | LCD_FIO1_DATA_DB5_MASK;
  }
  if ((byte_val & 0x10) == 0) {
    FIO1->CLR = FIO1->CLR | LCD_FIO1_DATA_DB4_MASK;
  } else {
    FIO1->SET = FIO1->SET | LCD_FIO1_DATA_DB4_MASK;
  }
  if ((byte_val & 8) == 0) {
    FIO1->CLR = FIO1->CLR | LCD_FIO1_DATA_DB3_MASK;
  } else {
    FIO1->SET = FIO1->SET | LCD_FIO1_DATA_DB3_MASK;
  }
  if ((byte_val & 4) == 0) {
    FIO1->CLR = FIO1->CLR | LCD_FIO1_DATA_DB2_MASK;
  } else {
    FIO1->SET = FIO1->SET | LCD_FIO1_DATA_DB2_MASK;
  }
  if ((byte_val & 2) == 0) {
    FIO1->CLR = FIO1->CLR | LCD_FIO1_DATA_DB1_MASK;
  } else {
    FIO1->SET = FIO1->SET | LCD_FIO1_DATA_DB1_MASK;
  }
  if ((byte_val & 1) == 0) {
    FIO1->CLR = FIO1->CLR | LCD_FIO1_DATA_DB0_MASK;
  } else {
    FIO1->SET = FIO1->SET | LCD_FIO1_DATA_DB0_MASK;
  }
  return;
}

/* 写显示数据（RS=1，P1.27）；invert 非 0 时按位取反发送。 */
void display_write_data(uint32_t byte_val, int invert) {
  FIO1->SET = FIO1->SET | LCD_FIO1_RS_MASK;
  delay_busy_loops(1);
  if (invert == 0) {
    lcd_write_data_byte(byte_val);
  } else {
    lcd_write_data_byte(byte_val ^ 0xff);
  }
  delay_busy_loops(1);
  FIO1->SET = FIO1->SET | LCD_FIO1_EN_MASK;
  delay_busy_loops(1);
  FIO1->CLR = FIO1->CLR | LCD_FIO1_EN_MASK;
  delay_busy_loops(1);
  return;
}

/* 写显示命令（RS=0，P1.27）。 */
void display_write_command(uint32_t cmd) {
  FIO1->CLR = FIO1->CLR | LCD_FIO1_RS_MASK;
  delay_busy_loops(1);
  lcd_write_data_byte(cmd);
  delay_busy_loops(1);
  FIO1->SET = FIO1->SET | LCD_FIO1_EN_MASK;
  delay_busy_loops(1);
  FIO1->CLR = FIO1->CLR | LCD_FIO1_EN_MASK;
  delay_busy_loops(1);
  return;
}

/* 清屏：上下半屏各 8 页，每页 64 字节写 0。 */
void display_clear(void) {
  uint8_t col;
  uint8_t page;
  FIO1->SET = FIO1->SET | LCD_FIO1_CS1_MASK;
  FIO1->CLR = FIO1->CLR | LCD_FIO1_CS2_MASK;
  delay_busy_loops(10);
  display_write_command(0xc0);
  for (page = 0; page < 8; page = page + 1) {
    display_write_command(page + 0xb8);
    for (col = 0; col < 0x40; col = col + 1) {
      display_write_data(0, 0);
    }
  }
  FIO1->CLR = FIO1->CLR | LCD_FIO1_CS1_MASK;
  FIO1->SET = FIO1->SET | LCD_FIO1_CS2_MASK;
  delay_busy_loops(10);
  display_write_command(0xc0);
  for (page = 0; page < 8; page = page + 1) {
    display_write_command(page + 0xb8);
    for (col = 0; col < 0x40; col = col + 1) {
      display_write_data(0, 0);
    }
  }
  return;
}

/* LCD GPIO 初始化：配置 P1 数据/控制引脚并执行上电初始化序列。 */
void lcd_gpio_init(void) {
  FIO1->DIR = FIO1->DIR | LCD_FIO1_RS_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_EN_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_CS1_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_CS2_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_DATA_DB0_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_DATA_DB1_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_DATA_DB2_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_DATA_DB3_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_DATA_DB4_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_DATA_DB5_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_DATA_DB6_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_DATA_DB7_MASK;
  FIO1->DIR = FIO1->DIR | LCD_FIO1_BACKLIGHT_MASK;
  FIO1->CLR = FIO1->CLR | LCD_FIO1_BACKLIGHT_MASK;
  FIO1->CLR = FIO1->CLR | LCD_FIO1_RS_MASK;
  delay_busy_loops(1);
  FIO1->CLR = FIO1->CLR | LCD_FIO1_EN_MASK;
  delay_busy_loops(1);
  FIO1->SET = FIO1->SET | LCD_FIO1_CS1_MASK;
  FIO1->CLR = FIO1->CLR | LCD_FIO1_CS2_MASK;
  delay_busy_loops(1);
  display_write_command(0xc0);
  display_write_command(0x3f);
  delay_busy_loops(1);
  FIO1->CLR = FIO1->CLR | LCD_FIO1_CS1_MASK;
  FIO1->SET = FIO1->SET | LCD_FIO1_CS2_MASK;
  delay_busy_loops(1);
  display_write_command(0xc0);
  display_write_command(0x3f);
  delay_busy_loops(1);
  display_clear();
  return;
}
