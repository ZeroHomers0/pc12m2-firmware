/* 12864 LCD 驱动：总线时序、字库渲染、数字格式化与整屏显示。 */

#include <stdbool.h>
#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "system/system.h"
#include "bsp/gpio.h"
#include "drivers/lcd.h"
#include "app/ui_strings.h"
#include "app/language.h"

/* 12864 LCD 字符/字形资源在固定 SRAM 镜像中的地址。 */
#define LCD_ASCII_MAP_ADDRESS 0x10001546u
#define LCD_ASCII_FONT_ADDRESS 0x10001306u
#define LCD_GBK_MAP_ADDRESS 0x100011e8u
#define LCD_GBK_FONT_ADDRESS 0x10000008u

/* 背光控制线开关（P1.24）。 */
void lcd_backlight_set(int on) {
  if (on < 1) {
    FIO1->CLR = FIO1->CLR | 0x1000000;
  } else {
    FIO1->SET = FIO1->SET | 0x1000000;
  }
  return;
}

/* 按位设置 P1.0-7 数据线（DB0-7）。 */
void lcd_write_data_byte(uint32_t byte_val) {
  if ((byte_val & 0x80) == 0) {
    FIO1->CLR = FIO1->CLR | 0x8000;
  } else {
    FIO1->SET = FIO1->SET | 0x8000;
  }
  if ((byte_val & 0x40) == 0) {
    FIO1->CLR = FIO1->CLR | 0x4000;
  } else {
    FIO1->SET = FIO1->SET | 0x4000;
  }
  if ((byte_val & 0x20) == 0) {
    FIO1->CLR = FIO1->CLR | 0x400;
  } else {
    FIO1->SET = FIO1->SET | 0x400;
  }
  if ((byte_val & 0x10) == 0) {
    FIO1->CLR = FIO1->CLR | 0x200;
  } else {
    FIO1->SET = FIO1->SET | 0x200;
  }
  if ((byte_val & 8) == 0) {
    FIO1->CLR = FIO1->CLR | 0x100;
  } else {
    FIO1->SET = FIO1->SET | 0x100;
  }
  if ((byte_val & 4) == 0) {
    FIO1->CLR = FIO1->CLR | 0x10;
  } else {
    FIO1->SET = FIO1->SET | 0x10;
  }
  if ((byte_val & 2) == 0) {
    FIO1->CLR = FIO1->CLR | 2;
  } else {
    FIO1->SET = FIO1->SET | 2;
  }
  if ((byte_val & 1) == 0) {
    FIO1->CLR = FIO1->CLR | 1;
  } else {
    FIO1->SET = FIO1->SET | 1;
  }
  return;
}

/* 写显示数据（RS=1，P1.27）；invert 非 0 时按位取反发送。 */
void display_write_data(uint32_t byte_val, int invert) {
  FIO1->SET = FIO1->SET | 0x8000000;
  delay_busy_loops(1);
  if (invert == 0) {
    lcd_write_data_byte(byte_val);
  } else {
    lcd_write_data_byte(byte_val ^ 0xff);
  }
  delay_busy_loops(1);
  FIO1->SET = FIO1->SET | 0x10000000;
  delay_busy_loops(1);
  FIO1->CLR = FIO1->CLR | 0x10000000;
  delay_busy_loops(1);
  return;
}

/* 写显示命令（RS=0，P1.27）。 */
void display_write_command(uint32_t cmd) {
  FIO1->CLR = FIO1->CLR | 0x8000000;
  delay_busy_loops(1);
  lcd_write_data_byte(cmd);
  delay_busy_loops(1);
  FIO1->SET = FIO1->SET | 0x10000000;
  delay_busy_loops(1);
  FIO1->CLR = FIO1->CLR | 0x10000000;
  delay_busy_loops(1);
  return;
}

/* 清屏：上下半屏各 8 页，每页 64 字节写 0。 */
void display_clear(void) {
  uint8_t col;
  uint8_t page;
  FIO1->SET = FIO1->SET | 0x4000000;
  FIO1->CLR = FIO1->CLR | 0x2000000;
  delay_busy_loops(10);
  display_write_command(0xc0);
  for (page = 0; page < 8; page = page + 1) {
    display_write_command(page + 0xb8);
    for (col = 0; col < 0x40; col = col + 1) {
      display_write_data(0, 0);
    }
  }
  FIO1->CLR = FIO1->CLR | 0x4000000;
  FIO1->SET = FIO1->SET | 0x2000000;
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
  FIO1->DIR = FIO1->DIR | 0x8000000;
  FIO1->DIR = FIO1->DIR | 0x10000000;
  FIO1->DIR = FIO1->DIR | 0x4000000;
  FIO1->DIR = FIO1->DIR | 0x2000000;
  FIO1->DIR = FIO1->DIR | 1;
  FIO1->DIR = FIO1->DIR | 2;
  FIO1->DIR = FIO1->DIR | 0x10;
  FIO1->DIR = FIO1->DIR | 0x100;
  FIO1->DIR = FIO1->DIR | 0x200;
  FIO1->DIR = FIO1->DIR | 0x400;
  FIO1->DIR = FIO1->DIR | 0x4000;
  FIO1->DIR = FIO1->DIR | 0x8000;
  FIO1->DIR = FIO1->DIR | 0x1000000;
  FIO1->CLR = FIO1->CLR | 0x1000000;
  FIO1->CLR = FIO1->CLR | 0x8000000;
  delay_busy_loops(1);
  FIO1->CLR = FIO1->CLR | 0x10000000;
  delay_busy_loops(1);
  FIO1->SET = FIO1->SET | 0x4000000;
  FIO1->CLR = FIO1->CLR | 0x2000000;
  delay_busy_loops(1);
  display_write_command(0xc0);
  display_write_command(0x3f);
  delay_busy_loops(1);
  FIO1->CLR = FIO1->CLR | 0x4000000;
  FIO1->SET = FIO1->SET | 0x2000000;
  delay_busy_loops(1);
  display_write_command(0xc0);
  display_write_command(0x3f);
  delay_busy_loops(1);
  display_clear();
  return;
}

/* 菜单扩展 16x16 宋体点阵（补/偿/面/远/同/步/瞬/解/均/选/持）。 */
static const uint8_t menu_gbk_glyphs[11][32] = {
    {0x00, 0x08, 0x08, 0x89, 0xca, 0x28, 0x98, 0x00, 0x00, 0xff, 0x20,
     0x40, 0x80, 0x00, 0x00, 0x00, 0x00, 0x02, 0x01, 0x00, 0xff, 0x01,
     0x06, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00},
    {0x00, 0x80, 0x60, 0xf8, 0x47, 0x30, 0x12, 0x94, 0x90, 0x9f, 0x90,
     0x94, 0x12, 0x50, 0x30, 0x00, 0x01, 0x00, 0x00, 0xff, 0x00, 0x44,
     0xe4, 0x54, 0x4c, 0x44, 0x44, 0x54, 0x64, 0xc4, 0x00, 0x00},
    {0x02, 0x02, 0xe2, 0x22, 0x22, 0xf2, 0x2e, 0x22, 0x22, 0xe2, 0x22,
     0x22, 0xe2, 0x02, 0x02, 0x00, 0x00, 0x00, 0xff, 0x40, 0x40, 0x7f,
     0x49, 0x49, 0x49, 0x7f, 0x40, 0x40, 0xff, 0x00, 0x00, 0x00},
    {0x40, 0x40, 0x42, 0xcc, 0x00, 0x20, 0x22, 0xe2, 0x22, 0x22, 0xe2,
     0x22, 0x22, 0x20, 0x00, 0x00, 0x00, 0x80, 0x40, 0x3f, 0x40, 0xa0,
     0x98, 0x87, 0x80, 0x80, 0x9f, 0xa0, 0xa0, 0xbc, 0x80, 0x00},
    {0x00, 0x00, 0xfe, 0x02, 0x12, 0x92, 0x92, 0x92, 0x92, 0x92, 0x92,
     0x12, 0x02, 0xfe, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x1f,
     0x08, 0x08, 0x08, 0x08, 0x1f, 0x40, 0x80, 0x7f, 0x00, 0x00},
    {0x40, 0x40, 0x40, 0x7c, 0x40, 0x40, 0x40, 0xff, 0x44, 0x44, 0x44,
     0x44, 0x44, 0x40, 0x40, 0x00, 0x80, 0x90, 0x88, 0x46, 0x40, 0x40,
     0x20, 0x2f, 0x10, 0x10, 0x08, 0x04, 0x02, 0x00, 0x00, 0x00},
    {0xfc, 0x24, 0x24, 0xfc, 0x80, 0x62, 0xaa, 0x32, 0x22, 0x26, 0x29,
     0x21, 0xb1, 0x2d, 0x60, 0x00, 0x3f, 0x11, 0x11, 0x3f, 0x88, 0x44,
     0x2b, 0x12, 0x0e, 0x00, 0x1a, 0x12, 0xff, 0x12, 0x12, 0x00},
    {0x20, 0x10, 0xec, 0x27, 0xf4, 0x2c, 0xe0, 0x00, 0x22, 0x92, 0x0e,
     0xd2, 0x22, 0x1e, 0x00, 0x00, 0x80, 0x60, 0x1f, 0x09, 0x3f, 0x89,
     0xff, 0x00, 0x0a, 0x09, 0x09, 0xff, 0x09, 0x09, 0x08, 0x00},
    {0x20, 0x20, 0x20, 0xff, 0x20, 0x20, 0x20, 0x10, 0x4c, 0x8b, 0x08,
     0x08, 0x08, 0xf8, 0x00, 0x00, 0x10, 0x30, 0x10, 0x0f, 0x08, 0x08,
     0x00, 0x10, 0x10, 0x09, 0x44, 0x82, 0x40, 0x3f, 0x00, 0x00},
    {0x40, 0x40, 0x42, 0xcc, 0x00, 0x50, 0x4e, 0xc8, 0x48, 0x7f, 0xc8,
     0x48, 0x48, 0x40, 0x00, 0x00, 0x00, 0x40, 0x20, 0x1f, 0x20, 0x50,
     0x4c, 0x43, 0x40, 0x40, 0x4f, 0x50, 0x50, 0x5c, 0x40, 0x00},
    {0x10, 0x10, 0x10, 0xff, 0x10, 0x10, 0x40, 0x48, 0x48, 0x48, 0x7f,
     0x48, 0xc8, 0x48, 0x40, 0x00, 0x04, 0x44, 0x82, 0x7f, 0x01, 0x00,
     0x02, 0x02, 0x0a, 0x12, 0x42, 0x82, 0x7f, 0x02, 0x02, 0x00},
};

static const unsigned char ext_char8_x[0x10] = {
    0x08, 0x30, 0xC0, 0x00, 0xC0, 0x30, 0x08, 0x00, 0x20, 0x18, 0x06, 0x01, 0x06, 0x18, 0x20, 0x00,
};

/* 英文界面补充 8x8 字形（/、G、J、K、L、Q、Y）；O 复用数字 0，X 使用扩展点阵。 */
static const unsigned char ext_char8_map[] = "/GJKLQY";
static const unsigned char ext_char8_font[][0x10] = {
    {0x00, 0x00, 0x00, 0x80, 0x60, 0x10, 0x08, 0x00, 0x00, 0x0c, 0x03, 0x00, 0x00, 0x00, 0x00,
     0x00},
    {0xf0, 0x18, 0x08, 0x08, 0x18, 0x10, 0x00, 0x00, 0x1f, 0x30, 0x20, 0x21, 0x31, 0x1f, 0x00,
     0x00},
    {0x00, 0x08, 0x08, 0xf8, 0x08, 0x08, 0x00, 0x00, 0x18, 0x20, 0x20, 0x1f, 0x00, 0x00, 0x00,
     0x00},
    {0xf8, 0xc0, 0x20, 0x30, 0x18, 0x08, 0x00, 0x00, 0x3f, 0x20, 0x01, 0x02, 0x2c, 0x30, 0x20,
     0x00},
    {0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0x20, 0x20, 0x20, 0x20, 0x30, 0x00,
     0x00},
    {0xf0, 0x18, 0x08, 0x08, 0x18, 0xf0, 0x00, 0x00, 0x1f, 0x30, 0x20, 0x24, 0x18, 0x3f, 0x20,
     0x00},
    {0x08, 0x18, 0x60, 0x80, 0x68, 0x18, 0x08, 0x00, 0x00, 0x00, 0x20, 0x3f, 0x20, 0x00, 0x00,
     0x00},
};

/* 语言选择页新增汉字：语、言、择、文（选已在主菜单字形表中）。 */
static const uint16_t language_gbk_codes[] = {0xd3ef, 0xd1d4, 0xd4f1, 0xcec4};
static const uint8_t language_gbk_glyphs[][0x20] = {
    {0x42, 0xcc, 0x00, 0x00, 0x82, 0x92, 0x92, 0xf2, 0x9e, 0x92, 0x92,
     0xf2, 0x82, 0x80, 0x00, 0x00, 0x00, 0x7f, 0x20, 0x10, 0x00, 0xfc,
     0x44, 0x44, 0x44, 0x44, 0x44, 0xfc, 0x00, 0x00, 0x00, 0x00},
    {0x04, 0x24, 0x24, 0x24, 0x24, 0x25, 0x26, 0x24, 0x24, 0x24, 0x24,
     0x24, 0x04, 0x04, 0x00, 0x00, 0x00, 0xf9, 0x49, 0x49, 0x49, 0x49,
     0x49, 0x49, 0x49, 0x49, 0x49, 0xf9, 0x00, 0x00, 0x00, 0x00},
    {0x10, 0xff, 0x10, 0x00, 0x82, 0x86, 0x4a, 0x52, 0xa2, 0x52, 0x4a,
     0x86, 0x80, 0x80, 0x00, 0x00, 0x82, 0x7f, 0x01, 0x00, 0x10, 0x12,
     0x12, 0x12, 0xff, 0x12, 0x12, 0x12, 0x10, 0x00, 0x00, 0x00},
    {0x08, 0x08, 0x38, 0xc8, 0x08, 0x09, 0x0e, 0x08, 0x08, 0xc8, 0x38,
     0x08, 0x08, 0x08, 0x00, 0x00, 0x80, 0x40, 0x40, 0x20, 0x11, 0x0a,
     0x04, 0x0a, 0x11, 0x20, 0x40, 0x40, 0x80, 0x80, 0x00, 0x00},
};

/* α 与紧凑下标 min/max 的扩展 8x8 点阵。 */
static const uint8_t menu_ascii_codes[] = {0x6d, 0x69, 0x6e, 0x61, 0x78, 0x80,
                                           0x81, 0x82, 0x83, 0x84, 0x85};
static const uint8_t menu_ascii_glyphs[11][16] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7c, 0x08, 0x7c, 0x08, 0x7c, 0x00, 0x00,
     0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x50, 0x74, 0x40, 0x00, 0x00, 0x00,
     0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x78, 0x08, 0x08, 0x08, 0x70, 0x00, 0x00,
     0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x54, 0x54, 0x54, 0x78, 0x00, 0x00,
     0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x48, 0x30, 0x00, 0x30, 0x48, 0x00, 0x00,
     0x00},
    {0xe0, 0xf8, 0xfc, 0x1e, 0x03, 0x01, 0x01, 0x02, 0x07, 0x1f, 0x7f, 0x70, 0xc0, 0x80, 0x80,
     0xc0},
    {0x06, 0x38, 0xf0, 0xfe, 0x7e, 0x02, 0x00, 0x00, 0x70, 0x3e, 0x1f, 0x3f, 0xe0, 0xc0, 0x60,
     0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7c, 0x08, 0x7c, 0x08, 0x7c, 0x00, 0x50,
     0x74},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x78, 0x08, 0x08, 0x08, 0x70,
     0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7c, 0x08, 0x7c, 0x08, 0x7c, 0x20, 0x54,
     0x54},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x54, 0x78, 0x48, 0x30, 0x00, 0x30, 0x48,
     0x00},
};

/* 绘制 8x8 半角字符/ASCII 字模；支持扩展 X 与紧凑下标字形。 */
void display_draw_char8(uint32_t ch, char row, uint32_t col, uint32_t invert) {
  uint32_t bit_i;
  uint32_t tbl_idx;
  uint32_t gbase;
  tbl_idx = 0;
  if (ch == 0x4f) {
    tbl_idx = 0;
    gbase = LCD_ASCII_FONT_ADDRESS;
  } else if (ch == 0x58) {
    tbl_idx = 0;
    gbase = (uint32_t)ext_char8_x;
  } else if (ch == 0x6d || ch == 0x69 || ch == 0x6e || ch == 0x61 || ch == 0x78 ||
             (ch >= 0x80 && ch <= 0x85)) {
    while (menu_ascii_codes[tbl_idx] != ch)
      tbl_idx++;
    gbase = (uint32_t)menu_ascii_glyphs;
  } else {
    for (tbl_idx = 0; tbl_idx < sizeof(ext_char8_map) - 1U; ++tbl_idx) {
      if (ext_char8_map[tbl_idx] == ch) {
        gbase = (uint32_t)ext_char8_font;
        goto glyph8_found;
      }
    }
    tbl_idx = 0;
    while (true) {
      if (0x23 < tbl_idx) {
        return;
      }
      if (*(volatile uint8_t *)(LCD_ASCII_MAP_ADDRESS + tbl_idx) == ch)
        break;
      tbl_idx = tbl_idx + 1 & 0xff;
    }
    gbase = LCD_ASCII_FONT_ADDRESS;
  }
glyph8_found:
  if ((int)col < 8) {
    FIO1->CLR = FIO1->CLR | 0x4000000;
    FIO1->SET = FIO1->SET | 0x2000000;
  } else {
    FIO1->SET = FIO1->SET | 0x4000000;
    FIO1->CLR = FIO1->CLR | 0x2000000;
    col = col - 8 & 0xff;
  }
  delay_busy_loops(10);
  display_write_command(0xc0);
  display_write_command(row * '\x02' + -0x48);
  for (bit_i = 0; bit_i < 8; bit_i = bit_i + 1 & 0xff) {
    display_write_command(col * 8 + 0x40 + bit_i & 0xff);
    display_write_data(*(volatile uint8_t *)(gbase + tbl_idx * 0x10 + bit_i), invert);
  }
  display_write_command(row * '\x02' + -0x47);
  for (bit_i = 0; bit_i < 8; bit_i = bit_i + 1 & 0xff) {
    display_write_command(col * 8 + 0x40 + bit_i & 0xff);
    display_write_data(*(volatile uint8_t *)(gbase + tbl_idx * 0x10 + bit_i + 8), invert);
  }
  return;
}

static void display_draw_char16_odd(uint32_t gbase, uint32_t tbl_idx, char row, int col,
                                    uint32_t invert) {
  uint32_t page;
  uint32_t bit_i;
  uint32_t pixel_col;
  uint32_t chip;
  uint32_t active_chip;
  for (page = 0; page < 2; ++page) {
    active_chip = 2;
    for (bit_i = 0; bit_i < 0x10; ++bit_i) {
      pixel_col = ((uint32_t)col * 8U) + bit_i;
      chip = (pixel_col < 0x40U) ? 0U : 1U;
      if (chip != active_chip) {
        if (chip == 0U) {
          FIO1->CLR = FIO1->CLR | 0x4000000;
          FIO1->SET = FIO1->SET | 0x2000000;
        } else {
          FIO1->SET = FIO1->SET | 0x4000000;
          FIO1->CLR = FIO1->CLR | 0x2000000;
        }
        delay_busy_loops(10);
        display_write_command(0xc0);
        display_write_command(row * 2 + -0x48 + page);
        active_chip = chip;
      }
      display_write_command((pixel_col & 0x3fU) + 0x40U);
      display_write_data(*(volatile uint8_t *)(gbase + tbl_idx * 0x20U + page * 0x10U + bit_i),
                         invert);
    }
  }
}

static void display_draw_char16_at(uint32_t gb_hi, uint32_t gb_lo, char row, int col,
                                   uint32_t invert, bool exact_column) {
  uint32_t col2;
  uint32_t gbase = LCD_GBK_FONT_ADDRESS;
  uint32_t bit_i;
  uint32_t tbl_idx;
  tbl_idx = 0;
  col2 = (col - (col >> 0x1f) & 0x1ffU) >> 1;
  static const uint16_t menu_gbk_codes[] = {0xb2b9, 0xb3a5, 0xc3e6, 0xd4b6, 0xcdac, 0xb2bd,
                                            0xcbb2, 0xbde2, 0xbef9, 0xd1a1, 0xb3d6};
  uint32_t code = (gb_hi << 8) | gb_lo;
  uint32_t ext_index;
  for (ext_index = 0; ext_index < 11; ext_index++) {
    if (menu_gbk_codes[ext_index] == code)
      break;
  }
  if (ext_index < 11) {
    tbl_idx = ext_index;
    gbase = (uint32_t)menu_gbk_glyphs;
  } else {
    for (ext_index = 0; ext_index < sizeof(language_gbk_codes) / sizeof(language_gbk_codes[0]);
         ext_index++) {
      if (language_gbk_codes[ext_index] == code)
        break;
    }
    if (ext_index < sizeof(language_gbk_codes) / sizeof(language_gbk_codes[0])) {
      tbl_idx = ext_index;
      gbase = (uint32_t)language_gbk_glyphs;
    } else
      while (true) {
        if (0x8e < tbl_idx) {
          return;
        }
        if ((*(volatile uint8_t *)(LCD_GBK_MAP_ADDRESS + tbl_idx * 2) == gb_hi) &&
            (*(volatile uint8_t *)(LCD_GBK_MAP_ADDRESS + tbl_idx * 2 + 1) == gb_lo))
          break;
        tbl_idx = tbl_idx + 1 & 0xff;
      }
  }
  if (exact_column && (col & 1) != 0) {
    display_draw_char16_odd(gbase, tbl_idx, row, col, invert);
    return;
  }
  if (col2 < 4) {
    FIO1->CLR = FIO1->CLR | 0x4000000;
    FIO1->SET = FIO1->SET | 0x2000000;
  } else {
    FIO1->SET = FIO1->SET | 0x4000000;
    FIO1->CLR = FIO1->CLR | 0x2000000;
    col2 = col2 - 4 & 0xff;
  }
  delay_busy_loops(10);
  display_write_command(0xc0);
  display_write_command(row * '\x02' + -0x48);
  for (bit_i = 0; bit_i < 0x10; bit_i = bit_i + 1 & 0xff) {
    display_write_command(col2 * 0x10 + 0x40 + bit_i & 0xff);
    display_write_data(*(volatile uint8_t *)(gbase + tbl_idx * 0x20 + bit_i), invert);
  }
  display_write_command(row * '\x02' + -0x47);
  for (bit_i = 0; bit_i < 0x10; bit_i = bit_i + 1 & 0xff) {
    display_write_command(col2 * 0x10 + 0x40 + bit_i & 0xff);
    display_write_data(*(volatile uint8_t *)(gbase + tbl_idx * 0x20 + bit_i + 0x10), invert);
  }
  return;
}

/* 绘制 16x16 全角 GBK 汉字。 */
void display_draw_char16(uint32_t gb_hi, uint32_t gb_lo, char row, int col, uint32_t invert) {
  display_draw_char16_at(gb_hi, gb_lo, row, col, invert, false);
}

extern uint32_t ui_string_resolve(uint32_t addr);
/* 绘制字符串：通过 ui_string_resolve 将显示地址映射到当前语言文本，再逐字符渲染。 */
void display_draw_string(int str_addr, uint32_t row, uint32_t col, uint32_t invert) {
  uint32_t i;

  bool exact_column = (uint32_t)str_addr == UI_TEXT_MENU_LANGUAGE;

  str_addr = (int)ui_string_resolve((uint32_t)str_addr);
  for (i = 0; (i < 0x10 && (*(volatile char *)(str_addr + i) != '\0')); i = i + 1 & 0xff) {

    if (*(volatile uint8_t *)(str_addr + i) == 0xa6 &&
        *(volatile uint8_t *)(str_addr + i + 1) == 0xc1) {
      display_draw_char8(0x80, row, col, invert);
      display_draw_char8(0x81, row, col + 1, invert);
      col = col + 2;
      i = i + 1;

      if (*(volatile uint8_t *)(str_addr + i + 1) == 'm' &&
          ((*(volatile uint8_t *)(str_addr + i + 2) == 'i' &&
            *(volatile uint8_t *)(str_addr + i + 3) == 'n') ||
           (*(volatile uint8_t *)(str_addr + i + 2) == 'a' &&
            *(volatile uint8_t *)(str_addr + i + 3) == 'x'))) {
        uint32_t base = *(volatile uint8_t *)(str_addr + i + 2) == 'i' ? 0x82 : 0x84;
        display_draw_char8(base, row, col, invert);
        display_draw_char8(base + 1, row, col + 1, invert);
        col = col + 2;
        i = i + 3;
      }
    } else if (*(volatile uint8_t *)(str_addr + i) < 0xa1) {
      display_draw_char8(*(volatile uint8_t *)(str_addr + i), row, col, invert);
      col = col + 1;
    } else {
      display_draw_char16_at(*(volatile uint8_t *)(str_addr + i),
                             *(volatile uint8_t *)(str_addr + i + 1), row, col, invert,
                             exact_column);
      col = col + 2;
      i = i + 1 & 0xff;
    }
    col = col & 0xff;
  }
  return;
}

/* 绘制单个数字 0..9。 */
void display_draw_digit(uint32_t digit, uint32_t row, uint32_t col, uint32_t invert) {
  switch (digit) {
  case 0:
    display_draw_char8(0x30, row, col, invert);
    break;
  case 1:
    display_draw_char8(0x31, row, col, invert);
    break;
  case 2:
    display_draw_char8(0x32, row, col, invert);
    break;
  case 3:
    display_draw_char8(0x33, row, col, invert);
    break;
  case 4:
    display_draw_char8(0x34, row, col, invert);
    break;
  case 5:
    display_draw_char8(0x35, row, col, invert);
    break;
  case 6:
    display_draw_char8(0x36, row, col, invert);
    break;
  case 7:
    display_draw_char8(0x37, row, col, invert);
    break;
  case 8:
    display_draw_char8(0x38, row, col, invert);
    break;
  case 9:
    display_draw_char8(0x39, row, col, invert);
  }
  return;
}

/* 绘制 3 位十进制数（高位不足补空格）。 */
void display_draw_number3(int val, uint32_t row, int col, uint32_t invert) {
  if (val < 100) {
    display_draw_char8(0x20, row, col, invert);
  } else {
    display_draw_digit(val / 100 & 0xff, row, col, invert);
  }
  if (val < 10) {
    display_draw_char8(0x20, row, col + 1U & 0xff, invert);
  } else {
    display_draw_digit((val / 10) % 10 & 0xff, row, col + 1U & 0xff, invert);
  }
  display_draw_digit(val % 10 & 0xff, row, col + 2U & 0xff, invert);
  if (col == 0xb && ui_language_get() == UI_LANGUAGE_ENGLISH) {
    display_draw_char8(0x20, row, 0xe, invert);
  }
  return;
}

/* 绘制 4 位无符号十进制数。 */
void display_draw_uint4(uint32_t val, uint32_t row, int col, uint32_t invert) {
  if (val < 1000) {
    display_draw_char8(0x20, row, col, invert);
  } else {
    display_draw_digit(val / 1000 & 0xff, row, col, invert);
  }
  if (val < 100) {
    display_draw_char8(0x20, row, col + 1U & 0xff, invert);
  } else {
    display_draw_digit((val / 100) % 10, row, col + 1U & 0xff, invert);
  }
  if (val < 10) {
    display_draw_char8(0x20, row, col + 2U & 0xff, invert);
  } else {
    display_draw_digit((val / 10) % 10, row, col + 2U & 0xff, invert);
  }
  display_draw_digit(val % 10, row, col + 3U & 0xff, invert);
  return;
}

/* 绘制 5 位无符号十进制数。 */
void display_draw_uint5(uint32_t val, uint32_t row, int col, uint32_t invert) {
  if (val < 10000) {
    display_draw_char8(0x20, row, col, invert);
  } else {
    display_draw_digit(val / 10000 & 0xff, row, col, invert);
  }
  if (val < 1000) {
    display_draw_char8(0x20, row, col + 1U & 0xff, invert);
  } else {
    display_draw_digit((val / 1000) % 10, row, col + 1U & 0xff, invert);
  }
  if (val < 100) {
    display_draw_char8(0x20, row, col + 2U & 0xff, invert);
  } else {
    display_draw_digit((val / 100) % 10, row, col + 2U & 0xff, invert);
  }
  if (val < 10) {
    display_draw_char8(0x20, row, col + 3U & 0xff, invert);
  } else {
    display_draw_digit((val / 10) % 10, row, col + 3U & 0xff, invert);
  }
  display_draw_digit(val % 10, row, col + 4U & 0xff, invert);
  return;
}

/* 绘制 6 位无符号十进制数。 */
void display_draw_uint6(uint32_t val, uint32_t row, int col, uint32_t invert) {
  if (0x186A0u - 1 < val) {
    display_draw_digit(val / 0x186A0u & 0xff, row, col, invert);
  } else {
    display_draw_char8(0x20, row, col, invert);
  }
  if (val < 10000) {
    display_draw_char8(0x20, row, col + 1U & 0xff, invert);
  } else {
    display_draw_digit((val / 10000) % 10, row, col + 1U & 0xff, invert);
  }
  if (val < 1000) {
    display_draw_char8(0x20, row, col + 2U & 0xff, invert);
  } else {
    display_draw_digit((val / 1000) % 10, row, col + 2U & 0xff, invert);
  }
  if (val < 100) {
    display_draw_char8(0x20, row, col + 3U & 0xff, invert);
  } else {
    display_draw_digit((val / 100) % 10, row, col + 3U & 0xff, invert);
  }
  if (val < 10) {
    display_draw_char8(0x20, row, col + 4U & 0xff, invert);
  } else {
    display_draw_digit((val / 10) % 10, row, col + 4U & 0xff, invert);
  }
  display_draw_digit(val % 10, row, col + 5U & 0xff, invert);
  return;
}

/* 绘制带符号角度（中心 100，范围 ±99）。 */
void display_draw_signed_angle(int angle, uint32_t row, int col, uint32_t invert) {
  uint32_t mag;

  if (angle < 100) {
    display_draw_char8(0x2d, row, col, invert);
    mag = 100U - angle & 0xff;
    if (mag < 10) {
      display_draw_char8(0x20, row, col + 1U & 0xff, invert);
    } else {
      display_draw_digit((mag / 10) % 10, row, col + 1U & 0xff, invert);
    }
    display_draw_digit(mag % 10, row, col + 2U & 0xff, invert);
  } else {
    mag = angle - 100U & 0xff;
    if (mag == 0) {
      display_draw_char8(0x20, row, col, invert);
    } else {
      display_draw_char8(0x2b, row, col, invert);
    }
    if (mag < 10) {
      display_draw_char8(0x20, row, col + 1U & 0xff, invert);
    } else {
      display_draw_digit((mag / 10) % 10, row, col + 1U & 0xff, invert);
    }
    display_draw_digit(mag % 10, row, col + 2U & 0xff, invert);
  }
  if (col == 0xb && ui_language_get() == UI_LANGUAGE_ENGLISH) {
    display_draw_char8(0x20, row, 0xe, invert);
  }
  return;
}

/* 绘制带符号偏移量（中心 0x148=328）。 */
void display_draw_offset(uint32_t offset, uint32_t row, int col, uint32_t invert) {
  if (offset < 0x148) {
    display_draw_char8(0x2b, row, col, invert);
    offset = 0x148 - offset;
    if (offset < 100) {
      display_draw_char8(0x20, row, col + 1U & 0xff, invert);
    } else {
      display_draw_digit(offset / 100 & 0xff, row, col + 1U & 0xff, invert);
    }
    if (offset < 10) {
      display_draw_char8(0x20, row, col + 2U & 0xff, invert);
    } else {
      display_draw_digit((offset / 10) % 10, row, col + 2U & 0xff, invert);
    }
    display_draw_digit(offset % 10, row, col + 3U & 0xff, invert);
  } else {
    offset = offset - 0x148;
    if (offset == 0) {
      display_draw_char8(0x20, row, col, invert);
    } else {
      display_draw_char8(0x2d, row, col, invert);
    }
    if (offset < 100) {
      display_draw_char8(0x20, row, col + 1U & 0xff, invert);
    } else {
      display_draw_digit(offset / 100 & 0xff, row, col + 1U & 0xff, invert);
    }
    if (offset < 10) {
      display_draw_char8(0x20, row, col + 2U & 0xff, invert);
    } else {
      display_draw_digit((offset / 10) % 10, row, col + 2U & 0xff, invert);
    }
    display_draw_digit(offset % 10, row, col + 3U & 0xff, invert);
  }
  return;
}

/* 绘制 2 位十进制数。 */
void display_draw_uint2(uint32_t val, uint32_t row, int col, uint32_t invert) {
  if (val < 10) {
    display_draw_char8(0x20, row, col, invert);
  } else {
    display_draw_digit(val / 10 & 0xff, row, col, invert);
  }
  display_draw_digit(val % 10, row, col + 1U & 0xff, invert);
  return;
}

/* 绘制 4 位整数 + 1 位小数。 */
void display_draw_fixed_1dec(uint32_t val, uint32_t row, int col, uint32_t invert) {
  if (val < 1000) {
    display_draw_char8(0x20, row, col, invert);
  } else {
    display_draw_digit(val / 1000 & 0xff, row, col, invert);
  }
  if (val < 100) {
    display_draw_char8(0x20, row, col + 1U & 0xff, invert);
  } else {
    display_draw_digit((val / 100) % 10, row, col + 1U & 0xff, invert);
  }
  display_draw_digit((val / 10) % 10, row, col + 2U & 0xff, invert);
  display_draw_char8(0x2e, row, col + 3U & 0xff, invert);
  display_draw_digit(val % 10, row, col + 4U & 0xff, invert);
  return;
}

/* 绘制 2 位整数 + 1 位小数。 */
void display_draw_decimal1(uint32_t val, uint32_t row, int col, uint32_t invert) {
  if (val < 100) {
    display_draw_char8(0x20, row, col, invert);
  } else {
    display_draw_digit(val / 100 & 0xff, row, col, invert);
  }
  display_draw_digit((val / 10) % 10, row, col + 1U & 0xff, invert);
  display_draw_char8(0x2e, row, col + 2U & 0xff, invert);
  display_draw_digit(val % 10, row, col + 3U & 0xff, invert);
  return;
}

/* 主运行界面：显示输入/输出电压电流、状态文字与控制方式。 */
void display_show_main_screen(void) {
  volatile uint8_t *sel = &parameter_control_method;
  volatile uint32_t *p3 = &parameter_edit_value;

  display_draw_string((int)UI_STR_SPLASH_LINE_1, 0, 0, 0);
  display_draw_string((int)UI_STR_SPLASH_LINE_2, 1, 0, 0);
  display_draw_string((int)UI_STR_SPLASH_LINE_3, 2, 0, 0);
  display_draw_string((int)UI_STR_SPLASH_LINE_4, 3, 0, 0);
  if (*sel == '\0') {
    display_draw_fixed_1dec(control_source_value, 0, 9, 0);
  }
  if (*sel == '\x01') {
    display_draw_fixed_1dec(adc_reference_output, 0, 9, 0);
  }
  if (*sel == '\x02') {
    display_draw_fixed_1dec(*p3, 0, 9, 0);
  }
  display_draw_uint4(adc_voltage_output, 1, 9, 0);
  display_draw_uint4(adc_field_output, 2, 9, 0);
  if (output_fault_flags != 0) {
    display_draw_string(UI_STR_STATUS_FAULT, 3, 10, 0);
  } else {
    if (run_config_flag == '\0') {
      display_draw_string(UI_STR_STATUS_RUNNING, 3, 10, 0);
    }
    if (run_config_flag == '\x01') {
      display_draw_string(UI_STR_STATUS_OUTPUT_DISABLED, 3, 10, 0);
    }
  }
  if (parameter_control_mode == '\0') {
    display_draw_string(UI_STR_CONTROL_MODE_VOLTAGE, 3, 0, 0);
  }
  if (parameter_control_mode == '\x01') {
    display_draw_string(UI_STR_CONTROL_MODE_CURRENT, 3, 0, 0);
  }
  if (parameter_control_mode == '\x02') {
    display_draw_string(UI_STR_CONTROL_MODE_MANUAL, 3, 0, 0);
  }
  return;
}

/* 静态主菜单界面。 */
void display_show_static_screen(void) {
  display_clear();
  display_draw_string(UI_STR_STATIC_PAGE_TITLE, 0, 0, 1);
  display_draw_string(UI_STR_STATIC_PAGE_LINE_2, 1, 0, 0);
  display_draw_string(UI_STR_STATIC_PAGE_LINE_3, 2, 0, 0);
  display_draw_string(UI_STR_STATIC_PAGE_LINE_4, 3, 0, 0);
  return;
}

/* 校准参数屏：显示 4 项标定值并高亮当前光标行。 */
void display_show_calibration_screen(void) {
  volatile uint8_t *cur = &ui_item_index;
  volatile uint32_t *v1 = &parameter_current_calibration_a;
  volatile uint32_t *v2 = &parameter_current_calibration_b;
  volatile uint32_t *v3 = &parameter_current_calibration_c;
  volatile uint32_t *v4 = &parameter_field_calibration;

  display_draw_string(UI_STR_CALIBRATION_PAGE_TITLE, 0, 0, 0);
  display_draw_string(UI_STR_CALIBRATION_PAGE_LINE_2, 1, 0, 0);
  display_draw_string(UI_STR_CALIBRATION_PAGE_LINE_3, 2, 0, 0);
  display_draw_string(UI_STR_CALIBRATION_PAGE_LINE_4, 3, 0, 0);
  if (*cur == '\0') {
    display_draw_uint4(*v1, 0, 0xb, 1);
  } else {
    display_draw_uint4(*v1, 0, 0xb, 0);
  }
  if (*cur == '\x01') {
    display_draw_uint4(*v2, 1, 0xb, 1);
  } else {
    display_draw_uint4(*v2, 1, 0xb, 0);
  }
  if (*cur == '\x02') {
    display_draw_uint4(*v3, 2, 0xb, 1);
  } else {
    display_draw_uint4(*v3, 2, 0xb, 0);
  }
  if (*cur == '\x03') {
    display_draw_uint4(*v4, 3, 0xb, 1);
  } else {
    display_draw_uint4(*v4, 3, 0xb, 0);
  }
  return;
}
