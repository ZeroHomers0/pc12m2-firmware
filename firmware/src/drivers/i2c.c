/* GPIO 模拟 I2C 与 AT24C02C 寄存器读写。 */

#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "drivers/i2c.h"

/* I2C GPIO 初始化：P0.10(SDA)/P0.11(SCL) 置输出（FIODIR） */
void i2c_gpio_init(void) {
  FIO0->DIR = FIO0->DIR | 0x800; /* P0.11 SCL 输出 */
  FIO0->DIR = FIO0->DIR | 0x400; /* P0.10 SDA 输出 */
  FIO0->SET = FIO0->SET | 0x800; /* SCL 初始高 */
  FIO0->SET = FIO0->SET | 0x400; /* SDA 初始高 */
  return;
}

/* 短延时（5 空循环） */
void i2c_delay_short(void) {
  volatile uint32_t i;
  for (i = 5; i != 0; i--) {
    /* 空转延时，保持 GPIO 模拟 I2C 时序。 */
  }
}

/* 延时（units × 10000 空循环；EEPROM 写周期等待用） */
void i2c_delay(uint32_t units) {
  volatile uint32_t i;
  volatile uint32_t j;

  for (i = 0; i < units; i++) {
    for (j = 0; j < 10000; j++) {
      /* EEPROM 写周期等待。 */
    }
  }
}

/* START 条件：SDA=1 → SCL=1 → SDA=0 → SCL=0 */
uint32_t i2c_start(void) {
  FIO0->DIR = FIO0->DIR | 0x400; /* SDA=1 */
  i2c_delay_short();
  FIO0->SET = FIO0->SET | 0x400;
  FIO0->SET = FIO0->SET | 0x800; /* SCL=1 */
  i2c_delay_short();
  FIO0->CLR = FIO0->CLR | 0x400; /* SDA=0 */
  i2c_delay_short();
  FIO0->CLR = FIO0->CLR | 0x800; /* SCL=0 */
  i2c_delay_short();
  return 1;
}

/* STOP 条件：SCL=1 → SDA=1 */
void i2c_stop(void) {
  FIO0->DIR = FIO0->DIR | 0x400; /* SDA=1 */
  i2c_delay_short();
  FIO0->CLR = FIO0->CLR | 0x400; /* SDA=0 */
  FIO0->SET = FIO0->SET | 0x800; /* SCL=1 */
  i2c_delay_short();
  FIO0->SET = FIO0->SET | 0x400; /* SDA=1 */
  i2c_delay_short();
  return;
}

/* 发送 1 字节（MSB 先）并读取 ACK：
 * 返回 1 表示无应答（SDA 被拉高），返回 0 表示从机应答。
 * 读取 FIO0PIN bit10 判断 SDA 电平。 */
uint32_t i2c_write_byte(uint32_t byte_value) {
  uint32_t data;
  uint32_t i;
  uint32_t ack_status;

  data = byte_value;
  FIO0->DIR = FIO0->DIR | 0x400; /* SDA=1 */
  i2c_delay_short();
  for (i = 0; i < 8; i = i + 1) {
    if ((data & 0x80) != 0) {
      FIO0->SET = FIO0->SET | 0x400; /* 位=1 → SDA=1 */
    } else {
      FIO0->CLR = FIO0->CLR | 0x400; /* 位=0 → SDA=0 */
    }
    FIO0->SET = FIO0->SET | 0x800; /* SCL=1 */
    i2c_delay_short();
    FIO0->CLR = FIO0->CLR | 0x800; /* SCL=0 */
    i2c_delay_short();
    data = (data << 1) & 0xFF; /* 下一位 */
  }
  FIO0->DIR = FIO0->DIR & 0xfffffbff; /* SDA 方向输入（读 ACK） */
  FIO0->SET = FIO0->SET | 0x400;      /* 释放 SDA */
  i2c_delay_short();
  FIO0->SET = FIO0->SET | 0x800; /* SCL=1 */
  i2c_delay_short();
  ack_status = (FIO0->PIN & 0x400) != 0; /* 读 FIO0PIN bit10 */
  FIO0->CLR = FIO0->CLR | 0x800;         /* SCL=0 */
  i2c_delay_short();
  FIO0->DIR = FIO0->DIR | 0x400; /* SDA 方向输出 */
  return ack_status;
}

/* 接收 1 字节（MSB 先）并发送 NACK；SDA 引脚为高时对应数据位为 1。 */
uint32_t i2c_read_byte(void) {
  uint32_t data;
  uint32_t i;

  FIO0->DIR = FIO0->DIR & 0xfffffbff; /* SDA 输入 */
  FIO0->SET = FIO0->SET | 0x400;      /* 释放 SDA */
  i2c_delay_short();
  data = 0;
  for (i = 0; i < 8; i = i + 1) {
    i2c_delay_short();
    FIO0->CLR = FIO0->CLR | 0x800; /* SCL=0 */
    i2c_delay_short();
    FIO0->SET = FIO0->SET | 0x800; /* SCL=1 */
    i2c_delay_short();
    data = (data << 1) & 0xFF;      /* 移位累加 */
    if ((FIO0->PIN & 0x400) != 0) { /* 读 SDA 引脚 */
      data = data + 1;              /* 位=1 */
    }
    i2c_delay_short();
  }
  i2c_delay_short();
  FIO0->CLR = FIO0->CLR | 0x800; /* SCL=0 */
  i2c_delay_short();
  FIO0->DIR = FIO0->DIR | 0x400; /* SDA 输出（NACK） */
  i2c_delay_short();
  return data;
}

/* 写芯片寄存器：[0xA6][reg][val] + STOP + 写周期等待 */
void i2c_write_reg(uint32_t data, uint32_t reg_addr) {
  uint8_t ack_status;

  i2c_start();
  ack_status = i2c_write_byte(0xa6); /* 器件地址写（0x53<<1） */
  i2c_ack_status = ack_status;
  ack_status = i2c_write_byte(reg_addr); /* 寄存器号 */
  i2c_ack_status = ack_status;
  ack_status = i2c_write_byte(data); /* 数据 */
  i2c_ack_status = ack_status;
  i2c_stop();
  i2c_delay(5); /* EEPROM 写周期 */
  return;
}

/* 读芯片寄存器：[0xA6][reg] → restart → [0xA7] 读 1 字节 → STOP */
void i2c_read_reg(uint8_t *out_buf, uint32_t reg_addr) {
  uint8_t ack_status;

  i2c_start();
  ack_status = i2c_write_byte(0xa6); /* 器件地址写 */
  i2c_ack_status = ack_status;
  ack_status = i2c_write_byte(reg_addr); /* 寄存器号 */
  i2c_ack_status = ack_status;
  i2c_start();                       /* 重复 START */
  ack_status = i2c_write_byte(0xa7); /* 器件地址读 */
  i2c_ack_status = ack_status;
  ack_status = i2c_read_byte(); /* 读取应答状态。 */
  *out_buf = ack_status;        /* 读 1 字节 */
  i2c_stop();
  i2c_delay(2);
  return;
}
