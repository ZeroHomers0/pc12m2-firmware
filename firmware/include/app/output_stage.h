/* 输出级、保护与运行停机预设接口。 */
#ifndef FIRMWARE_APP_OUTPUT_STAGE_H
#define FIRMWARE_APP_OUTPUT_STAGE_H

#include "common/types.h"

void output_stage(void);
void output_run_stop_preset(void);
void EINT1_IRQHandler(void);
void EINT2_IRQHandler(void);
void EINT3_IRQHandler(void);
void TIMER1_IRQHandler(void);
void TIMER2_IRQHandler(void);

#endif /* FIRMWARE_APP_OUTPUT_STAGE_H */
