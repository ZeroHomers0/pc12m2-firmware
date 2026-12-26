/* 闭环控制：分段增益选择、PID 计算与节流重算。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "app/closed_loop.h"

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
  if (parameter_control_mode == '\0') {

    if (parameter_voltage_range < 0xdc) {
      pid_divisor = 8;
    }
    if ((0xdb < parameter_voltage_range) && (parameter_voltage_range < 0x226)) {
      pid_divisor = 0xf;
    }
    if ((0x225 < parameter_voltage_range) && (parameter_voltage_range < 1000)) {
      pid_divisor = 0x1e;
    }
    if ((999 < parameter_voltage_range) && (parameter_voltage_range < 0x5dc)) {
      pid_divisor = 0x2a;
    }
    if ((0x5db < parameter_voltage_range) && (parameter_voltage_range < 2000)) {
      pid_divisor = 0x37;
    }
    if ((1999 < parameter_voltage_range) && (parameter_voltage_range < 0x9c4)) {
      pid_divisor = 0x50;
    }
    if ((0x9c3 < parameter_voltage_range) && (parameter_voltage_range < 3000)) {
      pid_divisor = 100;
    }
    if ((2999 < parameter_voltage_range) && (parameter_voltage_range < 4000)) {
      pid_divisor = 0x78;
    }
    if ((3999 < parameter_voltage_range) && (parameter_voltage_range < 5000)) {
      pid_divisor = 0x96;
    }
    if ((4999 < parameter_voltage_range) && (parameter_voltage_range < OUTPUT_RANGE_MAX)) {
      pid_divisor = 0xb4;
    }
    if (pid_active == 1) {

      if (parameter_current_range < 0xdc) {
        pid_divisor = 8;
      }
      if ((0xdb < parameter_current_range) && (parameter_current_range < 0x226)) {
        pid_divisor = 0xf;
      }
      if ((0x225 < parameter_current_range) && (parameter_current_range < 1000)) {
        pid_divisor = 0x1e;
      }
      if ((999 < parameter_current_range) && (parameter_current_range < 0x5dc)) {
        pid_divisor = 0x2a;
      }
      if ((0x5db < parameter_current_range) && (parameter_current_range < 2000)) {
        pid_divisor = 0x37;
      }
      if ((1999 < parameter_current_range) && (parameter_current_range < 0x9c4)) {
        pid_divisor = 0x50;
      }
      if ((0x9c3 < parameter_current_range) && (parameter_current_range < 3000)) {
        pid_divisor = 100;
      }
      if ((2999 < parameter_current_range) && (parameter_current_range < 4000)) {
        pid_divisor = 0x78;
      }
      if ((3999 < parameter_current_range) && (parameter_current_range < 5000)) {
        pid_divisor = 0x96;
      }
      if ((4999 < parameter_current_range) && (parameter_current_range < OUTPUT_RANGE_MAX)) {
        pid_divisor = 0xb4;
      }
    }
  }
  if (parameter_control_mode == '\x01') {

    if (parameter_current_range < 0xdc) {
      pid_divisor = 8;
    }
    if ((0xdb < parameter_current_range) && (parameter_current_range < 0x226)) {
      pid_divisor = 0xf;
    }
    if ((0x225 < parameter_current_range) && (parameter_current_range < 1000)) {
      pid_divisor = 0x1e;
    }
    if ((999 < parameter_current_range) && (parameter_current_range < 0x5dc)) {
      pid_divisor = 0x2a;
    }
    if ((0x5db < parameter_current_range) && (parameter_current_range < 2000)) {
      pid_divisor = 0x37;
    }
    if ((1999 < parameter_current_range) && (parameter_current_range < 0x9c4)) {
      pid_divisor = 0x50;
    }
    if ((0x9c3 < parameter_current_range) && (parameter_current_range < 3000)) {
      pid_divisor = 100;
    }
    if ((2999 < parameter_current_range) && (parameter_current_range < 4000)) {
      pid_divisor = 0x78;
    }
    if ((3999 < parameter_current_range) && (parameter_current_range < 5000)) {
      pid_divisor = 0x96;
    }
    if ((4999 < parameter_current_range) && (parameter_current_range < OUTPUT_RANGE_MAX)) {
      pid_divisor = 0xb4;
    }
    if (pid_active == 1) {
      if (parameter_voltage_range < 0xdc) {
        pid_divisor = 8;
      }
      if ((0xdb < parameter_voltage_range) && (parameter_voltage_range < 0x226)) {
        pid_divisor = 0xf;
      }
      if ((0x225 < parameter_voltage_range) && (parameter_voltage_range < 1000)) {
        pid_divisor = 0x1e;
      }
      if ((999 < parameter_voltage_range) && (parameter_voltage_range < 0x5dc)) {
        pid_divisor = 0x2a;
      }
      if ((0x5db < parameter_voltage_range) && (parameter_voltage_range < 2000)) {
        pid_divisor = 0x37;
      }
      if ((1999 < parameter_voltage_range) && (parameter_voltage_range < 0x9c4)) {
        pid_divisor = 0x50;
      }
      if ((0x9c3 < parameter_voltage_range) && (parameter_voltage_range < 3000)) {
        pid_divisor = 100;
      }
      if ((2999 < parameter_voltage_range) && (parameter_voltage_range < 4000)) {
        pid_divisor = 0x78;
      }
      if ((3999 < parameter_voltage_range) && (parameter_voltage_range < 5000)) {
        pid_divisor = 0x96;
      }
      if ((4999 < parameter_voltage_range) && (parameter_voltage_range < OUTPUT_RANGE_MAX)) {
        pid_divisor = 0xb4;
      }
    }
  }
  if (parameter_control_mode == '\x02') {
    pid_divisor = 0x46;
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
  if ((int32_t)0x116520u < (int32_t)*p_pid) {
    pid_accumulator = 0x116520u;
  }
  if ((int32_t)pid_accumulator < (int32_t)0x5CC60u) {
    pid_accumulator = 0x5CC60u;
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
