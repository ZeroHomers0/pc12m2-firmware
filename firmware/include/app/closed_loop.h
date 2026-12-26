/* 闭环 PID 计算接口。 */
#ifndef FIRMWARE_APP_CLOSED_LOOP_H
#define FIRMWARE_APP_CLOSED_LOOP_H

#include <stdint.h>

int closed_loop_compute_pid(int setpoint, int feedback, uint32_t coefficient_a,
                            uint32_t coefficient_b);
uint32_t closed_loop_compute_throttled(uint32_t setpoint, uint32_t feedback, uint32_t coefficient_a,
                                       uint32_t coefficient_b);

#endif /* FIRMWARE_APP_CLOSED_LOOP_H */
