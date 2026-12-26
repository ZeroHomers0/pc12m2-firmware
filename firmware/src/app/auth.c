/* 认证服务：1-Wire 挑战-应答、超时与重试计数。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "app/auth.h"

/* 设置认证超时计数值（返回值保留原接口的末次写入值）。 */
uint32_t auth_set_timeout(void) {
  auth_timeout_counter = 50000;
  return 50000;
}

/* 1-Wire 认证挑战一帧：逐位串出 24 位挑战、串回 16 位应答并与期望值比对。
 * 时任：P2.1 数据输出、P2.2 数据输入、P2.3 时钟、P2.4 复位/使能。
 * 挑战字节为用户参数组合；应答匹配时 auth_pass_flag=0（通过），否则为 1。 */
uint32_t auth_challenge(void) {
  uint32_t challenge_byte;
  uint32_t bit_index;
  volatile uint32_t delay_counter;
  uint32_t response_bits;
  uint32_t expected_high;
  uint32_t expected_low;

  expected_high = 0;
  expected_low = 0;
  challenge_byte = 0;
  response_bits = 0;
  FIO2->CLR = FIO2->CLR | 0x10; /* P2.4 复位线拉低 */
  for (bit_index = 0; bit_index < 0x18; bit_index = bit_index + 1) {
    if (bit_index == 0) {
      challenge_byte = parameter_current_range + (uint32_t)parameter_soft_start_time +
                       (uint32_t)parameter_soft_stop_time +
                       (uint32_t)parameter_master_slave_offset + 0x31;
      expected_high =
          ((challenge_byte ^ 0xc2) + (challenge_byte | 0x1b) + (challenge_byte & 0xb2)) & 0xff;
    }
    if (bit_index == 8) {
      challenge_byte = (uint32_t)(uint8_t)parameter_current_limit +
                       (uint32_t)parameter_master_slave_offset + parameter_phase_limit + 0xc;
      expected_low =
          ((challenge_byte ^ 0x3f) + (challenge_byte | 0xa9) + (challenge_byte & 0xbc)) & 0xff;
    }
    if (bit_index == 0x10) {
      challenge_byte = AUTH_CHALLENGE_CONSTANT;
    }
    FIO2->CLR = FIO2->CLR | 2; /* P2.1 数据线拉低 */
    if ((challenge_byte & 0x80) != 0) {
      FIO2->SET = FIO2->SET | 2; /* 挑战位=1 → P2.1 拉高 */
    }
    challenge_byte = challenge_byte << 1;
    for (delay_counter = 0; delay_counter < 2000; delay_counter++) {
    }
    FIO2->CLR = FIO2->CLR | 8; /* P2.3 时钟拉低 */
    for (delay_counter = 0; delay_counter < 1000; delay_counter++) {
    }
    if (bit_index < 8) {
      (void)FIO2->PIN;
    }
    if ((7 < bit_index) && (response_bits = response_bits * 2, (FIO2->PIN & 4) != 0)) {
      response_bits = response_bits + 1; /* bit8 起读 P2.2 输入 */
    }
    for (delay_counter = 0; delay_counter < 1000; delay_counter++) {
    }
    FIO2->SET = FIO2->SET | 8; /* P2.3 时钟拉高 */
  }
  FIO2->SET = FIO2->SET | 0x10; /* P2.4 复位线释放 */
  if ((expected_high == response_bits >> 8) && ((response_bits & 0xff) == expected_low)) {
    auth_pass_flag = 0; /* 应答匹配 → 通过（0=通过） */
  } else {
    auth_pass_flag = 1; /* 应答不匹配 → 失败 */
  }
  return challenge_byte;
}

/* 开机认证循环：至多 5 次挑战；通过后将计数置 10 退出，全部失败时计数到 5 退出。 */
uint32_t auth_verify_loop(void) {
  auth_retry_count = 0;
  while (auth_retry_count < 5) {
    auth_set_timeout();
    auth_challenge();
    if (auth_pass_flag == 0) {
      auth_retry_count = 10;
    }
    auth_retry_count = auth_retry_count + 1;
  }
  return auth_retry_count;
}
