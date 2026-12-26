/* 启动稳定延时与忙等延时。 */

#include "common/types.h"
#include "system/system.h"

/* 长延时（6000×1000 空循环，用于等待电源稳定） */
void delay_startup_settle(void) {
  volatile uint32_t i;
  volatile uint32_t j;

  for (i = 0; i < 6000; i++) {
    for (j = 0; j < 1000; j++) {
      /* 空转延时循环；volatile 防止优化器删除循环。 */
    }
  }
}

/* 简单延时（loops×50 空循环） */
void delay_busy_loops(int loops) {
  int remaining_loops = loops * 50;

  while (remaining_loops != 0) {
    /* 内存屏障：保留软件延时循环，避免编译器优化改变循环计数时序。 */
    __asm volatile("" ::: "memory");
    remaining_loops--;
  }
}
