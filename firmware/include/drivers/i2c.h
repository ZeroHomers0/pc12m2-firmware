/* GPIO 模拟 I2C 与 AT24C02C 寄存器读写接口。 */
#ifndef FIRMWARE_DRIVERS_I2C_H
#define FIRMWARE_DRIVERS_I2C_H

#include <stdint.h>

void i2c_gpio_init(void);
void i2c_delay_short(void);
void i2c_delay(uint32_t units);
uint32_t i2c_start(void);
void i2c_stop(void);
uint32_t i2c_write_byte(uint32_t byte_value);
uint32_t i2c_read_byte(void);
void i2c_write_reg(uint32_t data, uint32_t register_address);
void i2c_read_reg(uint8_t *out_buffer, uint32_t register_address);

#endif /* FIRMWARE_DRIVERS_I2C_H */
