/* 12864 LCD 显示与字符/数字渲染接口。 */
#ifndef FIRMWARE_DRIVERS_LCD_H
#define FIRMWARE_DRIVERS_LCD_H

#include <stdint.h>

void lcd_backlight_set(int enabled);
void lcd_gpio_init(void);
void lcd_write_data_byte(uint32_t byte_value);
void display_write_data(uint32_t byte_value, int invert);
void display_write_command(uint32_t command);
void display_clear(void);
void display_draw_char8(uint32_t character, char row, uint32_t column, uint32_t invert);
void display_draw_char16(uint32_t gb_hi, uint32_t gb_lo, char row, int column, uint32_t invert);
void display_draw_string(int string_address, uint32_t row, uint32_t column, uint32_t invert);
void display_draw_digit(uint32_t digit, uint32_t row, uint32_t column, uint32_t invert);
void display_draw_number3(int value, uint32_t row, int column, uint32_t invert);
void display_draw_uint6(uint32_t value, uint32_t row, int column, uint32_t invert);
void display_draw_uint2(uint32_t value, uint32_t row, int column, uint32_t invert);
void display_draw_uint4(uint32_t value, uint32_t row, int column, uint32_t invert);
void display_draw_uint5(uint32_t value, uint32_t row, int column, uint32_t invert);
void display_draw_signed_angle(int angle, uint32_t row, int column, uint32_t invert);
void display_draw_offset(uint32_t offset, uint32_t row, int column, uint32_t invert);
void display_draw_fixed_1dec(uint32_t value, uint32_t row, int column, uint32_t invert);
void display_draw_decimal1(uint32_t value, uint32_t row, int column, uint32_t invert);
void display_show_main_screen(void);
void display_show_static_screen(void);
void display_show_calibration_screen(void);

#endif /* FIRMWARE_DRIVERS_LCD_H */
