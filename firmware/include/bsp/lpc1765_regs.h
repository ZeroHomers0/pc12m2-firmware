/* LPC1765 外设寄存器布局与访问宏。 */
#ifndef FIRMWARE_BSP_LPC1765_REGS_H
#define FIRMWARE_BSP_LPC1765_REGS_H

#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))
#define REG8(addr) (*(volatile uint8_t *)(uintptr_t)(addr))

typedef struct {
  volatile uint32_t DIR;          /* +0x00 */
  volatile uint32_t RESERVED0[4]; /* +0x04..+0x10 */
  volatile uint32_t PIN;          /* +0x14 */
  volatile uint32_t SET;          /* +0x18 */
  volatile uint32_t CLR;          /* +0x1C */
} LPC_FIO_TypeDef;

typedef struct {
  volatile uint8_t RESERVED0[0xC4];
  volatile uint32_t power_control; /* +0x0C4: PCONP */
  volatile uint8_t RESERVED1[0x78];
  volatile uint32_t external_interrupt; /* +0x140: EXTINT */
  volatile uint8_t RESERVED2[0x04];
  volatile uint32_t external_mode;     /* +0x148: EXTMODE */
  volatile uint32_t external_polarity; /* +0x14C: EXTPOLAR */
  volatile uint8_t RESERVED3[0x58];
  volatile uint32_t peripheral_clock_select0; /* +0x1A8: PCLKSEL0 */
  volatile uint32_t peripheral_clock_select1; /* +0x1AC: PCLKSEL1 */
} LPC_SCB_TypeDef;

/* 时钟/PLL 寄存器块。保留区只用于表达芯片地址布局，不对应软件对象。 */
typedef struct {
  volatile uint32_t SYSTEM_CONTROL_REGISTER; /* +0x000 */
  volatile uint8_t RESERVED0[0x7C];
  volatile uint32_t PLL0_CONTROL; /* +0x080 */
  volatile uint32_t PLL0_CONFIG;  /* +0x084 */
  volatile uint32_t PLL0_STATUS;  /* +0x088 */
  volatile uint32_t PLL0_FEED;    /* +0x08C */
  volatile uint8_t RESERVED1[0x10];
  volatile uint32_t PLL1_CONTROL; /* +0x0A0 */
  volatile uint32_t PLL1_CONFIG;  /* +0x0A4 */
  volatile uint32_t PLL1_STATUS;  /* +0x0A8 */
  volatile uint32_t PLL1_FEED;    /* +0x0AC */
  volatile uint8_t RESERVED2[0x54];
  volatile uint32_t CLOCK_CONFIGURATION;     /* +0x104 */
  volatile uint32_t USB_CLOCK_CONFIGURATION; /* +0x108 */
  volatile uint32_t CLOCK_SOURCE_SELECT;     /* +0x10C */
  volatile uint8_t RESERVED3[0x90];
  volatile uint32_t
      SYSTEM_CONTROL_AND_STATUS; /* +0x1A0：bit5=OSCEN 使能主晶振、bit6=OSCSTAT 起振完成 */
  volatile uint8_t RESERVED4[0x04];
  volatile uint32_t PERIPHERAL_CLOCK_SELECT0; /* +0x1A8 */
  volatile uint32_t PERIPHERAL_CLOCK_SELECT1; /* +0x1AC */
  volatile uint8_t RESERVED5[0x18];
  volatile uint32_t CLOCK_OUTPUT_CONFIG; /* +0x1C8：CLKOUT 时钟输出配置，写 0 关闭输出 */
} LPC_CLOCK_CONTROL_TypeDef;

typedef struct {
  volatile uint32_t PINSEL[12]; /* PINSEL0..PINSEL11 */
} LPC_PINSEL_TypeDef;

typedef struct {
  volatile uint32_t ISER[8]; /* NVIC interrupt set-enable */
} LPC_NVIC_TypeDef;

typedef struct {
  union {
    volatile uint8_t RBR; /* +0x00, read */
    volatile uint8_t THR; /* +0x00, write */
    volatile uint8_t DLL; /* +0x00, DLAB=1 */
  };
  volatile uint8_t RESERVED0[3];
  union {
    volatile uint32_t IER; /* +0x04, word access is intentional */
    volatile uint8_t DLM;  /* +0x04, DLAB=1 */
  };
  union {
    volatile uint8_t IIR; /* +0x08, read */
    volatile uint8_t FCR; /* +0x08, write */
  };
  volatile uint8_t RESERVED1[3];
  volatile uint8_t LCR; /* +0x0C */
  volatile uint8_t RESERVED2[3];
  volatile uint8_t MCR; /* +0x10 */
  volatile uint8_t RESERVED3[3];
  volatile uint8_t LSR; /* +0x14 */
  volatile uint8_t RESERVED4[3];
  volatile uint8_t MSR; /* +0x18 */
  volatile uint8_t RESERVED5[3];
  volatile uint8_t SCR; /* +0x1C */
  volatile uint8_t RESERVED6[3];
} LPC_UART_TypeDef;

typedef struct {
  volatile uint32_t CR;    /* +0x00 */
  volatile uint32_t GDR;   /* +0x04 */
  volatile uint32_t GSR;   /* +0x08 */
  volatile uint32_t STAT;  /* +0x0C */
  volatile uint32_t DR[8]; /* +0x10..+0x2C */
} LPC_ADC_TypeDef;

#define FIO_BASE 0x2009C000UL
#define FIO0 ((LPC_FIO_TypeDef *)(uintptr_t)(FIO_BASE + 0x00))
#define FIO1 ((LPC_FIO_TypeDef *)(uintptr_t)(FIO_BASE + 0x20))
#define FIO2 ((LPC_FIO_TypeDef *)(uintptr_t)(FIO_BASE + 0x40))
#define FIO3 ((LPC_FIO_TypeDef *)(uintptr_t)(FIO_BASE + 0x60))
#define FIO4 ((LPC_FIO_TypeDef *)(uintptr_t)(FIO_BASE + 0x80))

static inline void fio_set(LPC_FIO_TypeDef *port, uint32_t mask) {
  port->SET = port->SET | mask;
}

static inline void fio_clear(LPC_FIO_TypeDef *port, uint32_t mask) {
  port->CLR = port->CLR | mask;
}

static inline void fio_set_direction(LPC_FIO_TypeDef *port, uint32_t mask) {
  port->DIR = port->DIR | mask;
}

static inline void fio_clear_direction(LPC_FIO_TypeDef *port, uint32_t mask) {
  port->DIR = port->DIR & ~mask;
}

#define FIO0SET REG32(FIO_BASE + 0x18)
#define FIO0CLR REG32(FIO_BASE + 0x1C)
#define FIO0DIR REG32(FIO_BASE + 0x00)
#define FIO1SET REG32(FIO_BASE + 0x38)
#define FIO1CLR REG32(FIO_BASE + 0x3C)
#define FIO1DIR REG32(FIO_BASE + 0x20)
#define FIO2DIR REG32(FIO_BASE + 0x40)
#define FIO2PIN REG32(FIO_BASE + 0x54)
#define FIO2SET REG32(FIO_BASE + 0x58)
#define FIO2CLR REG32(FIO_BASE + 0x5C)
#define FIO3DIR REG32(FIO_BASE + 0x60)
#define FIO4DIR REG32(FIO_BASE + 0x80)

typedef struct {
  volatile uint32_t IR;  /* +0x00 中断寄存器 */
  volatile uint32_t TCR; /* +0x04 计数控制 */
  volatile uint32_t TC;  /* +0x08 定时器计数器 */
  volatile uint32_t PR;  /* +0x0C 预分频寄存器 */
  volatile uint32_t PC;  /* +0x10 预分频计数器 */
  volatile uint32_t MCR; /* +0x14 匹配控制 */
  volatile uint32_t MR0; /* +0x18 */
  volatile uint32_t MR1; /* +0x1C */
  volatile uint32_t MR2; /* +0x20 */
  volatile uint32_t MR3; /* +0x24 */
} LPC_TIM_TypeDef;

#define TIMER0 ((LPC_TIM_TypeDef *)0x40004000UL)
#define TIMER1 ((LPC_TIM_TypeDef *)0x40008000UL)
#define TIMER2 ((LPC_TIM_TypeDef *)0x40090000UL)

#define TMR_IR TIMER0->IR
#define TMR_TCR TIMER0->TCR
#define TMR_MCR TIMER0->MCR
#define TMR_MR0 TIMER0->MR0

#define SYSTEM_CONTROL ((LPC_SCB_TypeDef *)(uintptr_t)0x400FC000UL)
#define CLOCK_CONTROL ((LPC_CLOCK_CONTROL_TypeDef *)(uintptr_t)0x400FC000UL)
#define PIN_SELECT ((LPC_PINSEL_TypeDef *)(uintptr_t)0x4002C000UL)
#define NVIC ((LPC_NVIC_TypeDef *)(uintptr_t)0xE000E100UL)

#define WDT_BASE 0x40000000UL
#define WDMOD REG8(WDT_BASE + 0x00)
#define WDTC REG32(WDT_BASE + 0x04)
#define WDFEED REG8(WDT_BASE + 0x08)
#define WDTV REG32(WDT_BASE + 0x0C)

#define UART3_BASE 0x4009C000UL
#define UART3 ((LPC_UART_TypeDef *)(uintptr_t)UART3_BASE)
#define U3RBR REG8(UART3_BASE + 0x00)
#define U3THR REG8(UART3_BASE + 0x00)
#define U3DLL REG8(UART3_BASE + 0x00)
#define U3DLM REG8(UART3_BASE + 0x04)
#define U3IER REG32(UART3_BASE + 0x04) /* 中断使能寄存器，UART3 初始化时按 32 位读改写 */
#define U3IIR REG8(UART3_BASE + 0x08) /* 中断标识寄存器（只读，8 位访问） */
#define U3FCR REG8(UART3_BASE + 0x08) /* FIFO 控制寄存器（只写，8 位访问） */
#define U3LCR REG8(UART3_BASE + 0x0C)
#define U3LSR REG8(UART3_BASE + 0x14)

static inline uint32_t uart3_read_iir_word(void) {
  return REG32(UART3_BASE + 0x08);
}

#define ADC0_BASE 0x40034000UL
#define ADC0 ((LPC_ADC_TypeDef *)(uintptr_t)ADC0_BASE)
#define AD0CR REG32(ADC0_BASE + 0x00)
#define AD0GDR REG32(ADC0_BASE + 0x04)

#define SCB_BASE 0x400FC000UL
#define PCONP REG32(SCB_BASE + 0xC4)
#define EXTINT REG32(SCB_BASE + 0x140)
#define EXTMODE REG32(SCB_BASE + 0x148)
#define EXTPOLAR REG32(SCB_BASE + 0x14C)
#define PCLKSEL0 REG32(SCB_BASE + 0x1A8)
#define PCLKSEL1 REG32(SCB_BASE + 0x1AC)

#define PINSEL_BASE 0x4002C000UL
#define PINSEL0 REG32(PINSEL_BASE + 0x00)
#define PINSEL1 REG32(PINSEL_BASE + 0x04)
#define PINSEL2 REG32(PINSEL_BASE + 0x08)
#define PINSEL3 REG32(PINSEL_BASE + 0x0C)
#define PINSEL4 REG32(PINSEL_BASE + 0x10)

#define NVIC_ISER0 REG32(0xE000E100UL)

#endif /* FIRMWARE_BSP_LPC1765_REGS_H */
