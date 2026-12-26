/* 12864 LCD 字库资源声明（模块内部使用）。 */
#ifndef FIRMWARE_DRIVERS_LCD_RESOURCES_H
#define FIRMWARE_DRIVERS_LCD_RESOURCES_H

#include <stdint.h>

extern const uint8_t menu_gbk_glyphs[11][32];
extern const unsigned char ext_char8_x[0x10];
extern const unsigned char ext_char8_map[7];
extern const unsigned char ext_char8_font[][0x10];
extern const uint16_t language_gbk_codes[4];
extern const uint8_t language_gbk_glyphs[][0x20];
extern const uint8_t menu_ascii_codes[];
extern const uint8_t menu_ascii_glyphs[11][16];

#endif /* FIRMWARE_DRIVERS_LCD_RESOURCES_H */
