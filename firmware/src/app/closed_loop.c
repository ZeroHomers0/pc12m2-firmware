/* 闭环控制：分段增益选择、PID 计算与节流重算。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "app/closed_loop.h"

/* PID 分段除数表：range < range_limit 时使用对应除数。
 * 量程区间依次为 [0,220)、[220,550)、[550,1000)、[1000,1500)、[1500,2000)、
 * [2000,2500)、[2500,3000)、[3000,4000)、[4000,5000)、[5000,6001)。 */
typedef struct {
  uint32_t range_limit;
  uint32_t divisor;
} pid_divisor_range_t;

static const pid_divisor_range_t pid_divisor_table[] = {
    {220, 8},   {550, 15},   {1000, 30},  {1500, 42},  {2000, 55},
    {2500, 80}, {3000, 100}, {4000, 120}, {5000, 150}, {OUTPUT_RANGE_MAX, 180},
};

static void apply_pid_divisor(uint32_t range) {
  uint32_t index;
  for (index = 0; index < sizeof(pid_divisor_table) / sizeof(pid_divisor_table[0]); index++) {
    if (range < pid_divisor_table[index].range_limit) {
      pid_divisor = pid_divisor_table[index].divisor;
      return;
    }
  }
}

int closed_loop_compute_pid(int setpoint, int feedback, uint32_t coef_a, uint32_t coef_b) {
  volatile uint32_t *p_pid;
  volatile uint32_t *p_pid_out;

  pid_kp = coef_a;
  pid_kd = coef_b;
  pid_ki = 3;
  pid_target = setpoint;
  pid_actual = feedback;
  pid_error_oldest = pid_error_previous;
  pid_error_previous = pid_error;
  pid_error = pid_target - pid_actual;
  p_pid = &pid_error_absolute;

  if ((int32_t)pid_actual <= (int32_t)pid_target) {
    pid_error_absolute = pid_target - pid_actual;
    if ((int32_t)parameter_closed_loop_upper <= (int32_t)*p_pid) {
      pid_selected_gain = (uint32_t)parameter_closed_loop_gain_high;
    }
    if (((int32_t)pid_error_absolute < (int32_t)parameter_closed_loop_upper) &&
        ((int32_t)parameter_closed_loop_lower < (int32_t)pid_error_absolute)) {
      pid_selected_gain = (uint32_t)parameter_closed_loop_gain_mid;
    }
    if ((int32_t)pid_error_absolute <= (int32_t)parameter_closed_loop_lower) {
      pid_selected_gain = (uint32_t)parameter_closed_loop_gain_low;
    }
  }
  p_pid = &pid_error_absolute;
  if ((int32_t)pid_target < (int32_t)pid_actual) {
    pid_error_absolute = pid_actual - pid_target;
    if ((int32_t)parameter_closed_loop_upper <= (int32_t)*p_pid) {
      pid_selected_gain = (uint32_t)parameter_closed_loop_gain_high;
    }
    if (((int32_t)pid_error_absolute < (int32_t)parameter_closed_loop_upper) &&
        ((int32_t)parameter_closed_loop_lower < (int32_t)pid_error_absolute)) {
      pid_selected_gain = (uint32_t)parameter_closed_loop_gain_mid;
    }
    if ((int32_t)pid_error_absolute <= (int32_t)parameter_closed_loop_lower) {
      pid_selected_gain = (uint32_t)parameter_closed_loop_gain_low;
    }
  }
  /* 按输入量程查表选择 PID 分段除数；量程越大除数越大，调节步进越慢。
   * 输入量程超过表尾上限时保持原有除数不变。 */
  if (parameter_control_mode == '\0') {
    apply_pid_divisor(parameter_voltage_range);
    if (pid_active == 1) {
      apply_pid_divisor(parameter_current_range);
    }
  }
  if (parameter_control_mode == '\x01') {
    apply_pid_divisor(parameter_current_range);
    if (pid_active == 1) {
      apply_pid_divisor(parameter_voltage_range);
    }
  }
  if (parameter_control_mode == '\x02') {
    pid_divisor = CLOSED_LOOP_MODE2_DIVISOR;
  }
  p_pid = &pid_gain_register;
  pid_gain_register = 1;
  p_pid_out = &pid_output_increment;
  pid_output_increment =

      (int32_t)((int32_t)pid_ki * (int32_t)pid_selected_gain * 10 *
                    ((int32_t)pid_error + (int32_t)pid_error_previous * -2 +
                     (int32_t)pid_error_oldest) +
                (int32_t)pid_kp * (int32_t)pid_selected_gain * 2 * (int32_t)pid_error +
                ((int32_t)pid_error - (int32_t)pid_error_previous) * (int32_t)pid_kd *
                    (int32_t)*p_pid * (int32_t)pid_selected_gain * 2) /
      (int32_t)pid_divisor;
  p_pid = &pid_accumulator;
  pid_accumulator = pid_accumulator + *p_pid_out;
  if ((int32_t)CLOSED_LOOP_ACCUMULATOR_MAX < (int32_t)*p_pid) {
    pid_accumulator = CLOSED_LOOP_ACCUMULATOR_MAX;
  }
  if ((int32_t)pid_accumulator < (int32_t)CLOSED_LOOP_ACCUMULATOR_MIN) {
    pid_accumulator = CLOSED_LOOP_ACCUMULATOR_MIN;
  }
  return pid_accumulator;
}

uint32_t closed_loop_compute_throttled(uint32_t setpoint, uint32_t feedback, uint32_t coef_a,
                                       uint32_t coef_b) {
  volatile uint32_t *p_recalc_cnt;
  uint32_t result;

  p_recalc_cnt = &pid_recalculate_counter;
  pid_recalculate_counter = pid_recalculate_counter + 1;
  if (*p_recalc_cnt != 0) {
    *p_recalc_cnt = 0;
    result = closed_loop_compute_pid(setpoint, feedback, coef_a, coef_b);
    pid_cached_output = result;
  }
  return pid_cached_output;
}
