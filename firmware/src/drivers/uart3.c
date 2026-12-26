/* UART3 驱动与 Modbus RTU 收发时序。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "drivers/uart3.h"

/* UART3 初始化：RS-485 方向引脚、PCONP 上电、PINSEL 复用、波特率分频、
 * 帧格式（由 parameter_frame_mode 选择）、FIFO 清空与中断使能。 */
void uart3_init(void) {
  uint32_t baud_index;
  uint32_t baud_rate;
  uint32_t factor;
  uint16_t divisor;
  uint8_t frame_mode;

  FIO1->DIR = FIO1->DIR | 0x20000000; /* P1.29 RS-485 方向输出 */
  FIO1->CLR = FIO1->CLR | 0x20000000; /* P1.29 默认接收空闲 */
  SYSTEM_CONTROL->power_control = SYSTEM_CONTROL->power_control | 0x2000000; /* PCONP UART3 */
  PIN_SELECT->PINSEL[0] = PIN_SELECT->PINSEL[0] | 2;                         /* P0.0 UART3 TXD */
  PIN_SELECT->PINSEL[0] = PIN_SELECT->PINSEL[0] | 8;                         /* P0.1 UART3 RXD */

  /* DLAB=1 时按帧格式设置 LCR。 */
  frame_mode = parameter_frame_mode;
  if (frame_mode == 0) {
    UART3->LCR = 0x87;
  }
  if (frame_mode == 1) {
    UART3->LCR = 0x8b;
  }
  if (frame_mode == 2) {
    UART3->LCR = 0x9b;
  }
  if (frame_mode == 3) {
    UART3->LCR = 0x83;
  }

  /* 波特率分频：divisor = PCLK(1500000) / (baud × factor / 1000)。 */
  baud_index = parameter_baud_index;
  factor = UART3_BAUD_FACTOR_0;
  if (baud_index < 3) {
    factor = UART3_BAUD_FACTOR_0;
  }
  if (baud_index == 3) {
    factor = UART3_BAUD_FACTOR_3;
  }
  if (baud_index == 4) {
    factor = UART3_BAUD_FACTOR_4;
  }
  if (baud_index == 5) {
    factor = UART3_BAUD_FACTOR_5;
  }
  if (baud_index == 6) {
    factor = UART3_BAUD_FACTOR_6;
  }
  if (baud_index == 7) {
    factor = UART3_BAUD_FACTOR_7;
  }
  baud_rate = modbus_baud_rate_table[baud_index];
  divisor = (uint16_t)(1500000UL / ((uint32_t)(baud_rate * factor) / 1000));
  UART3->DLM = (uint8_t)(divisor >> 8);
  UART3->DLL = (uint8_t)divisor;

  /* 清 DLAB 并恢复帧格式。 */
  frame_mode = parameter_frame_mode;
  if (frame_mode == 0) {
    UART3->LCR = 0x07;
  }
  if (frame_mode == 1) {
    UART3->LCR = 0x0b;
  }
  if (frame_mode == 2) {
    UART3->LCR = 0x1b;
  }
  if (frame_mode == 3) {
    UART3->LCR = 0x03;
  }
  UART3->FCR = 0x07;           /* FIFO 使能并清空 */
  NVIC_ISER0 = 0x100;          /* 使能 UART3 IRQ8 */
  UART3->IER = UART3->IER | 1; /* RBR 接收中断 */
  UART3->IER = UART3->IER | 2; /* THRE 发送中断 */
  return;
}

/* 发送一帧：切换 RS-485 为发送方向，设置发送状态并等待 THRE 后写入首字节。 */
void uart3_tx_byte(uint8_t frame_length) {
  FIO1->SET = FIO1->SET | 0x20000000; /* P1.29 RS-485 发送方向 */
  comm_state = 6;
  comm_tx_param = 0;
  comm_tx_data = frame_length;
  while ((UART3->LSR & 0x20) == 0) {
    /* 等待发送保持寄存器空 */
  }
  UART3->THR = modbus_tx_buffer[0];
  return;
}

/* 接收超时与发送完成监控（主循环每拍调用）：
 * 帧接收静默超时置故障标志、通信扫描超时重初始化 UART3、发送计数到达后切回接收。 */
void uart3_rx_timeout_monitor(void) {
  if (parameter_comm_detection != 0) {
    comm_quiet_timer = comm_quiet_timer + 1;
    if (comm_quiet_timer > 0x7530) {
      comm_quiet_timer = 0;
      output_fault_flags = output_fault_flags | FAULT_HARDWARE_RESET;
    }
  }
  comm_scan_timer = comm_scan_timer + 1;
  if (comm_scan_timer > 0x12c) {
    comm_scan_timer = 0;
    uart3_init();
  }
  if (comm_state == 1) {
    comm_tx_count = comm_tx_count + 1;
    if (comm_tx_count > 0xa) {
      comm_tx_count = 0;
      comm_state = 5;
      UART3->IER = UART3->IER & ~1;
    }
  }
  return;
}

/* UART3 接收组帧子例程：逐字节从 RBR 读入 Modbus 接收缓冲区。 */
static void uart3_receive_frame(void) {
  if (comm_state == 0) {
    comm_tx_len = 0;
    comm_state = 1;
  }
  if (comm_state == 1) {
    comm_tx_count = 0;
    modbus_rx_buffer[comm_tx_len] = UART3->RBR;
    comm_tx_len = comm_tx_len + 1;
  }
  return;
}

/* UART3 中断：按 IIR 原因分派接收组帧或发送字节续传。 */
void UART3_IRQHandler(void) {
  uint32_t interrupt_cause;

  interrupt_cause = uart3_read_iir_word() & 0xe;
  if (interrupt_cause == 4) {
    uart3_receive_frame();
  }
  if (interrupt_cause == 2) {
    comm_tx_param = comm_tx_param + 1;
    if (comm_tx_param < comm_tx_data) {
      UART3->THR = modbus_tx_buffer[comm_tx_param];
    } else {
      FIO1->CLR = FIO1->CLR | 0x20000000; /* 发送完成，切回接收方向 */
      comm_state = 0;
      UART3->IER = UART3->IER | 1;
    }
  }
  return;
}
