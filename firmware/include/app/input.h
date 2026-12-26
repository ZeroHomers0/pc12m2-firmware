/* 面板输入扫描、消抖和联锁检查接口。 */
#ifndef FIRMWARE_APP_INPUT_H
#define FIRMWARE_APP_INPUT_H

#include "common/types.h"

uint8_t input_scan(void);
uint8_t input_scan_run_stop(void);
uint32_t input_debounce_p09(void);
uint32_t input_debounce_p116(void);
uint32_t input_debounce_p117(void);
uint32_t input_debounce_p06(void);
uint32_t input_check_interlock(void);

#endif /* FIRMWARE_APP_INPUT_H */
