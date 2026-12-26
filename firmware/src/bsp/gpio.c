/* 板级 GPIO：引脚方向/电平初始化、输入读取及继电器/指示灯/外设引脚控制。 */

#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "bsp/board_pins.h"
#include "bsp/lpc1765_regs.h"
#include "bsp/gpio.h"

/* 输入引脚方向配置（置输入模式）。
 * 编码器六路信号、RUN/STOP、P1.16/P1.17、P0.6、P0.2/P0.3 配置为输入。 */
void input_gpio_init(void) {
  FIO1->DIR = FIO1->DIR & ~INPUT_ENCODER_A_FIO1_MASK; /* 编码器相位 A */
  FIO1->DIR = FIO1->DIR & ~INPUT_ENCODER_B_FIO1_MASK; /* 编码器相位 B */
  FIO0->DIR = FIO0->DIR & ~INPUT_ENCODER_A_FIO0_MASK; /* 编码器相位 C */
  FIO0->DIR = FIO0->DIR & ~INPUT_ENCODER_B_FIO0_MASK; /* 编码器相位 D */
  FIO3->DIR = FIO3->DIR & ~INPUT_ENCODER_A_FIO3_MASK; /* 编码器相位 E */
  FIO3->DIR = FIO3->DIR & ~INPUT_ENCODER_B_FIO3_MASK; /* 编码器相位 F */
  FIO0->DIR = FIO0->DIR & ~INPUT_STOP_FIO0_MASK;      /* STOP 输入 */
  FIO0->DIR = FIO0->DIR & ~INPUT_RUN_FIO0_MASK;       /* RUN 输入 */
  FIO1->DIR = FIO1->DIR & ~INPUT_P116_FIO1_MASK;      /* P1.16 输入 */
  FIO1->DIR = FIO1->DIR & ~INPUT_P117_FIO1_MASK;      /* P1.17 输入 */
  FIO0->DIR = FIO0->DIR & ~INPUT_P06_FIO0_MASK;       /* P0.6 输入 */
  FIO0->DIR = FIO0->DIR & ~INPUT_P02_FIO0_MASK;       /* P0.2 输入 */
  FIO0->DIR = FIO0->DIR & ~INPUT_P03_FIO0_MASK;       /* P0.3 输入 */
  return;
}

/* 引脚功能/方向配置（PINSEL 未使能的复用脚作为 GPIO 输出/输入）。
 * 配置 P0/P1/P2/P4 的继电器、状态灯、触发与采样外设引脚方向及默认电平。 */
void board_pins_configure(void) {
  fio_set_direction(FIO0, 0x100000);   /* P0.20 */
  fio_set_direction(FIO0, 0x200000);   /* P0.21 */
  fio_set_direction(FIO0, 0x400000);   /* P0.22 */
  fio_clear(FIO0, 0x100000);           /* P0.20 */
  fio_clear(FIO0, 0x200000);           /* P0.21 */
  fio_clear(FIO0, 0x400000);           /* P0.22 */
  fio_set_direction(FIO0, 0x20000);    /* P0.17 */
  fio_set_direction(FIO0, 0x40000);    /* P0.18 */
  fio_set_direction(FIO0, 0x80000);    /* P0.19 */
  fio_set_direction(FIO2, 0x200);      /* P2.9 */
  fio_set_direction(FIO0, 0x10000);    /* P0.16 */
  fio_set_direction(FIO0, 0x8000);     /* P0.15 */
  fio_set_direction(FIO2, 0x100);      /* P2.8 */
  fio_set_direction(FIO2, 0x80);       /* P2.7 */
  fio_set_direction(FIO2, 0x40);       /* P2.6 */
  fio_set_direction(FIO2, 0x20);       /* P2.5 */
  fio_set_direction(FIO0, 0x100);      /* P0.8 */
  fio_set_direction(FIO0, 0x80);       /* P0.7 */
  fio_set(FIO0, 0x20000);              /* P0.17 */
  fio_set(FIO0, 0x40000);              /* P0.18 */
  fio_set(FIO0, 0x80000);              /* P0.19 */
  fio_set(FIO2, 0x200);                /* P2.9 */
  fio_set(FIO0, 0x10000);              /* P0.16 */
  fio_set(FIO0, 0x8000);               /* P0.15 */
  fio_set(FIO2, 0x100);                /* P2.8 */
  fio_set(FIO2, 0x80);                 /* P2.7 */
  fio_set(FIO2, 0x40);                 /* P2.6 */
  fio_set(FIO2, 0x20);                 /* P2.5 */
  fio_set(FIO0, 0x100);                /* P0.8 */
  fio_set(FIO0, 0x80);                 /* P0.7 */
  fio_set_direction(FIO1, 0x100000);   /* P1.20 */
  fio_set_direction(FIO1, 0x200000);   /* P1.21 */
  fio_set_direction(FIO1, 0x400000);   /* P1.22 */
  fio_set_direction(FIO1, 0x800000);   /* P1.23 */
  fio_clear(FIO1, 0x100000);           /* P1.20 */
  fio_clear(FIO1, 0x200000);           /* P1.21 */
  fio_clear(FIO1, 0x400000);           /* P1.22 */
  fio_clear(FIO1, 0x800000);           /* P1.23 */
  fio_set_direction(FIO4, 0x10000000); /* P4.28 */
  fio_set_direction(FIO4, 0x20000000); /* P4.29 */
  fio_set_direction(FIO0, 0x10);       /* P0.4 */
  fio_set_direction(FIO0, 0x20);       /* P0.5 */
  fio_set_direction(FIO2, 0x1);        /* P2.0 */
  fio_clear(FIO4, 0x10000000);         /* P4.28 */
  fio_clear(FIO4, 0x20000000);         /* P4.29 */
  fio_clear(FIO0, 0x10);               /* P0.4 */
  fio_clear(FIO0, 0x20);               /* P0.5 */
  fio_clear(FIO2, 0x1);                /* P2.0 */
  return;
}

/* 输出使能（关断时所有触发/使能线复位） */
void board_outputs_set_safe(void) {
  fio_set(FIO0, 0x20000);
  fio_set(FIO0, 0x40000);
  fio_set(FIO0, 0x80000);
  fio_set(FIO2, 0x200);
  fio_set(FIO0, 0x10000);
  fio_set(FIO0, 0x8000);
  fio_set(FIO2, 0x100);
  fio_set(FIO2, 0x80);
  fio_set(FIO2, 0x40);
  fio_set(FIO2, 0x20);
  fio_set(FIO0, 0x100);
  fio_set(FIO0, 0x80);
  return;
}

/* GPIO2（1-Wire 认证总线）引脚方向/初值初始化。
 * FIO2DIR：P2.4/P2.3/P2.1 置输出，P2.2 清位 2 改为输入；
 * FIO2SET：P2.4/P2.3/P2.1 初值拉高。 */
void gpio2_init(void) {
  fio_set_direction(FIO2, 0x10);   /* P2.4=输出 */
  fio_set_direction(FIO2, 0x08);   /* P2.3=输出 */
  fio_set_direction(FIO2, 0x02);   /* P2.1=输出 */
  fio_clear_direction(FIO2, 0x04); /* P2.2=输入（双向） */
  fio_set(FIO2, 0x10);             /* P2.4=高 */
  fio_set(FIO2, 0x08);             /* P2.3=高 */
  fio_set(FIO2, 0x02);             /* P2.1=高 */
}

/* 通用 GPIO 置位/清零辅助函数（读改写 SET/CLR 寄存器）。 */
static void __attribute__((noinline)) gpio_output_set(LPC_FIO_TypeDef *port, uint32_t mask) {
  port->SET = port->SET | mask;
}

static void __attribute__((noinline)) gpio_output_clear(LPC_FIO_TypeDef *port, uint32_t mask) {
  port->CLR = port->CLR | mask;
}

/* P1.22 电平控制（触发/运行指示 LED）：level>=1 置位，否则清零 */
void bsp_gpio_p1_22_set(int level) {
  if (level >= 1) {
    gpio_output_set(FIO1, 0x400000);
    return;
  }
  gpio_output_clear(FIO1, 0x400000);
}

/* P0.22 电平控制（运行继电器 RLY1）：level>=1 置位，否则清零 */
void bsp_gpio_p0_22_set(int level) {
  if (level >= 1) {
    gpio_output_set(FIO0, 0x400000);
    return;
  }
  gpio_output_clear(FIO0, 0x400000);
}

/* P0.21 报警继电器 RLY2 输出：level>=1 置位，否则清零 */
void bsp_gpio_p0_21_set(int level) {
  if (level >= 1) {
    gpio_output_set(FIO0, 0x200000);
    return;
  }
  gpio_output_clear(FIO0, 0x200000);
}

/* P1.20 状态灯控制输出：level>=1 置位，否则清零 */
void bsp_gpio_p1_20_set(int level) {
  if (level >= 1) {
    gpio_output_set(FIO1, 0x100000);
    return;
  }
  gpio_output_clear(FIO1, 0x100000);
}

/* P1.21 状态灯控制输出：level>=1 置位，否则清零 */
void bsp_gpio_p1_21_set(int level) {
  if (level >= 1) {
    gpio_output_set(FIO1, 0x200000);
    return;
  }
  gpio_output_clear(FIO1, 0x200000);
}

/* P1.23 状态灯控制输出：level>=1 置位，否则清零 */
void bsp_gpio_p1_23_set(int level) {
  if (level >= 1) {
    gpio_output_set(FIO1, 0x800000);
    return;
  }
  gpio_output_clear(FIO1, 0x800000);
}
