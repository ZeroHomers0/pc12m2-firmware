/* 输出级：SCR 触发角计算、保护、软起停与中断处理。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "bsp/gpio.h"
#include "app/closed_loop.h"
#include "app/output_stage.h"
#include "app/output_internal.h"

/* 输出级内部控制常量。 */
enum {
  OUTPUT_RAMP_DIVISOR_SPAN = 15,       /* 量程到斜坡除数的换算跨度 */
  OUTPUT_ALARM_TIMER_LIMIT = 1500,     /* 报警标志判定计数阈值 */
  OUTPUT_RAMP_TARGET_SCALE_X100 = 760, /* 电流差到斜坡目标的比例（×100） */
  OUTPUT_RAMP_TARGET_OFFSET = 3805,    /* 斜坡目标基础偏移量 */
  OUTPUT_SOFT_START_TIMER_MAX = 6000,  /* 软起动斜坡计时上限 */
  OUTPUT_FEEDBACK_LOSS_TICKS = 100,    /* 反馈丢失判定计数阈值 */
  OUTPUT_RAMP_PRESET_INDEX = 250       /* 启停预设斜坡表索引 */
};

/* Cortex-M3 UDIV 除零返回 0；参数为 0 时按 0 处理，避免运行期异常。 */
static inline uint32_t udiv_safe(uint32_t n, uint32_t d) {
  return d ? n / d : 0;
}

/* 输出级主处理：按节拍执行触发角计算、保护判定、软起动/软停止斜坡、
 * PID 闭环动作与安全关断，并写入输出控制状态。 */
void output_stage(void) {

  /* 输出使能字为 1 时本拍跳过（按字访问以保持硬件访问宽度）。 */
  if (output_enable_state_word == 1) {
    return;
  }
  /* 每 10 个调用节拍执行一次完整输出级处理。 */
  startup_count += 1;
  if (startup_count < 10) {
    return;
  }
  startup_count = 0;
  /* 软起/软停角度由相角参数换算（0xB4 对应 180°）。 */
  soft_start_angle = OUTPUT_ANGLE_FULL_DEG - parameter_start_phase;
  if (soft_start_angle == 0) {
    soft_start_angle = 1;
  }
  soft_stop_angle = OUTPUT_ANGLE_FULL_DEG - parameter_phase_limit;

  /* 停机状态下刷新控制模式对应的增益上限与模式 2 比例。 */
  if (run_config_flag == 0) {
    alarm_flag = 0;
    if (parameter_control_mode == 0) {
      output_gain_limit = parameter_current_range / OUTPUT_RAMP_DIVISOR_SPAN;
    }
    /* 控制方式 1：电流闭环路径。 */
    if (parameter_control_mode == 1) {
      output_gain_limit = parameter_voltage_range / OUTPUT_RAMP_DIVISOR_SPAN;
    }
    /* 控制方式 2：开环固定比例路径。 */
    if (parameter_control_mode == 2) {
      mode2_scale = udiv_safe(parameter_current_limit * 1000, parameter_current_range);
      output_gain_limit = parameter_current_range / OUTPUT_RAMP_DIVISOR_SPAN;
    }
  }

  /* 运行状态且给定有效时执行保护检测与闭环动作。 */
  if (run_config_flag == 1 && adc_reference_output >= 10) {

    output_check_overvoltage();
    output_check_undervoltage();
    output_check_phase_imbalance();

    alarm_timer += 1;
    if (alarm_timer > OUTPUT_ALARM_TIMER_LIMIT) {
      alarm_timer = 0;
      alarm_flag = 1;
    }

    /* 控制方式 0：电压闭环路径。 */
    if (parameter_control_mode == 0) {

      output_target_aux = output_amplitude_value;
      pid_active = 0;
      if (output_state == 0) {
        output_state = 4;
        output_setpoint = 0;
        pid_accumulator = output_setpoint;
        pid_error = 0;
        pid_error_previous = 0;
        pid_watchdog = 0;
        startup_state = 0;
        startup_timer = OUTPUT_SOFT_START_INITIAL;
      }

      if (output_state == 4) {
        output_target_aux = adc_reference_output;
        trigger_step =
            udiv_safe((OUTPUT_TRIGGER_PERIOD - soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100) /
                          OUTPUT_FREQUENCY_DIVISOR,
                      parameter_soft_start_time);
        trigger_accum += trigger_step;
        if (ramp_phase == 0) {
          trigger_angle = soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100 + trigger_accum;
          ramp_state = 1;
        }
        if (ramp_phase == 1) {
          trigger_angle = trigger_accum;
          ramp_state = 0;
        }
        output_setpoint = trigger_angle * 100;
        pid_cached_output = output_setpoint;
        pid_accumulator = output_setpoint;
        pid_error = 0;
        pid_error_previous = 0;

        if (output_target_aux * OUTPUT_RAMP_TARGET_SCALE_X100 / 100 + OUTPUT_RAMP_TARGET_OFFSET <
            trigger_angle) {
          output_state = 5;
        }

        if (adc_field_output >= parameter_current_limit &&
            parameter_current_range >= parameter_current_limit) {
          output_state = 5;
        }

        if (adc_gain_b_output < adc_voltage_output_scaled) {
          output_state = 5;
        }
      }

      if (output_state == 5) {
        ramp_state = 0;

        if (adc_field_output >= parameter_current_limit &&
            adc_voltage_output < output_amplitude_value) {
          pid_state = 1;
          output_frequency = 0;
        } else {
          output_frequency += 1;
          if (output_frequency > OUTPUT_STABILITY_THRESHOLD) {
            output_frequency = 0;
            pid_state = 2;
            adc_voltage_output_scaled = adc_voltage_output_scaled;
            startup_state = 0;
          }
        }

        if (output_amplitude_value >= startup_timer) {
          pid_feedback = 0;
        } else {
          pid_feedback += 1;
          if (pid_feedback > 10) {
            pid_feedback = 0;
            pid_state = 0;
            adc_voltage_output_scaled = adc_voltage_output_scaled;
            startup_state = 0;
          }
        }

        if (output_amplitude_value >= startup_timer &&
            parameter_current_range >= parameter_current_limit && pid_state == 2) {
          output_amplitude_value = startup_timer;
          startup_timer += 1;
          if (startup_timer > OUTPUT_SOFT_START_TIMER_MAX) {
            startup_timer = OUTPUT_SOFT_START_TIMER_MAX;
          }
          adc_voltage_output_scaled = adc_voltage_output_scaled;
          startup_state = 0;
        }

        if (parameter_current_range >= parameter_current_limit && pid_state == 1 &&
            parameter_voltage_range < parameter_current_range) {
          pid_active = 1;
          if (startup_state != 1) {
            startup_state = 1;
            startup_timer = adc_voltage_output_scaled;
          }
          if (startup_timer < 2) {
            startup_timer = 1;
          }
          output_amplitude_value = parameter_current_limit;
          adc_voltage_output_scaled = adc_field_output_scaled;
        }
        if (output_amplitude_value >= adc_voltage_output_scaled &&
            parameter_current_range >= parameter_current_limit && pid_state == 1 &&
            parameter_voltage_range >= parameter_current_range) {
          pid_active = 1;
          if (startup_state != 1) {
            startup_state = 1;
            startup_timer = adc_voltage_output_scaled;
          }
          if (startup_timer < 2) {
            startup_timer = 1;
          }
          output_amplitude_value = parameter_current_limit;
          adc_voltage_output_scaled = adc_field_output_scaled;
        }
        if (adc_voltage_output < 2 && parameter_current_range >= parameter_current_limit &&
            pid_state == 1) {
          pid_active = 1;
          if (startup_state != 1) {
            startup_state = 1;
            startup_timer = adc_voltage_output_scaled;
          }
          if (startup_timer < 2) {
            startup_timer = 1;
          }
          output_amplitude_value = parameter_current_limit;
          adc_voltage_output_scaled = adc_field_output_scaled;
        }

        if (adc_voltage_output_raw < 5 && alarm_flag == 1 && parameter_feedback_mode == 1) {
          pid_watchdog += 1;
          if (pid_watchdog > OUTPUT_FEEDBACK_LOSS_TICKS) {
            output_fault_flags |= FAULT_FEEDBACK_LOSS;
          }
        } else {
          pid_watchdog = 0;
        }

        output_setpoint = closed_loop_compute_throttled(
            output_amplitude_value, adc_voltage_output_scaled, pid_active_kp, pid_active_ki);
      }

      if (soft_stop_angle * OUTPUT_ANGLE_SCALE_X100 < output_setpoint && reset_action_latch == 0) {
        output_setpoint = soft_stop_angle * OUTPUT_ANGLE_SCALE_X100;
      }
      if (soft_start_angle * OUTPUT_ANGLE_SCALE_X100 >= output_setpoint &&
          reset_action_latch == 0) {
        output_setpoint = soft_start_angle * OUTPUT_ANGLE_SCALE_X100;
      }
    }

    if (parameter_control_mode == 1) {
      output_target_aux = output_amplitude_value;
      pid_active = 0;
      if (output_state == 0) {
        output_state = 4;
        output_setpoint = 0;
        pid_accumulator = output_setpoint;
        pid_error = 0;
        pid_error_previous = 0;
        pid_watchdog = 0;
        startup_state = 0;
        startup_timer = OUTPUT_SOFT_START_INITIAL;
      }

      if (output_state == 4) {
        output_target_aux = adc_reference_output;
        trigger_step =
            udiv_safe((OUTPUT_TRIGGER_PERIOD - soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100) /
                          OUTPUT_FREQUENCY_DIVISOR,
                      parameter_soft_start_time);
        trigger_accum += trigger_step;
        if (ramp_phase == 0) {
          trigger_angle = soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100 + trigger_accum;
          ramp_state = 1;
        }
        if (ramp_phase == 1) {
          trigger_angle = trigger_accum;
          ramp_state = 0;
        }
        output_setpoint = trigger_angle * 100;
        pid_cached_output = output_setpoint;
        pid_accumulator = output_setpoint;
        pid_error = 0;
        pid_error_previous = 0;

        if (output_target_aux * OUTPUT_RAMP_TARGET_SCALE_X100 / 100 + OUTPUT_RAMP_TARGET_OFFSET <
            trigger_angle) {
          output_state = 5;
        }

        if (adc_voltage_output >= parameter_voltage_limit &&
            parameter_voltage_range >= parameter_voltage_limit) {
          output_state = 5;
        }

        if (adc_gain_b_output < adc_field_output_scaled) {
          output_state = 5;
        }
      }

      if (output_state == 5) {
        ramp_state = 0;

        if (adc_voltage_output >= parameter_voltage_limit &&
            adc_field_output < output_amplitude_value) {
          pid_state = 1;
          output_frequency = 0;
        } else {
          output_frequency += 1;
          if (output_frequency > OUTPUT_STABILITY_THRESHOLD) {
            output_frequency = 0;
            pid_state = 2;
            adc_field_output_scaled = adc_field_output_scaled;
            startup_state = 0;
          }
        }

        if (output_amplitude_value >= startup_timer) {
          pid_feedback = 0;
        } else {
          pid_feedback += 1;
          if (pid_feedback > 10) {
            pid_feedback = 0;
            pid_state = 0;
            adc_field_output_scaled = adc_field_output_scaled;
            startup_state = 0;
          }
        }

        if (output_amplitude_value >= startup_timer &&
            parameter_voltage_range >= parameter_voltage_limit && pid_state == 2) {
          output_amplitude_value = startup_timer;
          startup_timer += 1;
          if (startup_timer > OUTPUT_SOFT_START_TIMER_MAX) {
            startup_timer = OUTPUT_SOFT_START_TIMER_MAX;
          }
          adc_field_output_scaled = adc_field_output_scaled;
          startup_state = 0;
        }

        if (parameter_voltage_range >= parameter_voltage_limit && pid_state == 1 &&
            parameter_current_range < parameter_voltage_range) {
          pid_active = 1;
          if (startup_state != 1) {
            startup_state = 1;
            startup_timer = adc_field_output_scaled;
          }
          if (startup_timer < 2) {
            startup_timer = 1;
          }
          output_amplitude_value = parameter_voltage_limit;
          adc_field_output_scaled = adc_voltage_output_scaled;
        }
        if (output_amplitude_value >= adc_field_output_scaled &&
            parameter_voltage_range >= parameter_voltage_limit && pid_state == 1 &&
            parameter_current_range >= parameter_voltage_range) {
          pid_active = 1;
          if (startup_state != 1) {
            startup_state = 1;
            startup_timer = adc_field_output_scaled;
          }
          if (startup_timer < 2) {
            startup_timer = 1;
          }
          output_amplitude_value = parameter_voltage_limit;
          adc_field_output_scaled = adc_voltage_output_scaled;
        }
        if (adc_field_output < 2 && parameter_voltage_range >= parameter_voltage_limit &&
            pid_state == 1) {
          pid_active = 1;
          if (startup_state != 1) {
            startup_state = 1;
            startup_timer = adc_field_output_scaled;
          }
          if (startup_timer < 2) {
            startup_timer = 1;
          }
          output_amplitude_value = parameter_voltage_limit;
          adc_field_output_scaled = adc_voltage_output_scaled;
        }

        if (adc_field_output_raw < 5 && alarm_flag == 1 && parameter_feedback_mode == 1) {
          pid_watchdog += 1;
          if (pid_watchdog > OUTPUT_FEEDBACK_LOSS_TICKS) {
            output_fault_flags |= FAULT_FEEDBACK_LOSS;
          }
        } else {
          pid_watchdog = 0;
        }

        output_setpoint = closed_loop_compute_throttled(
            output_amplitude_value, adc_field_output_scaled, pid_active_kp, pid_active_ki);
      }

      if (soft_stop_angle * OUTPUT_ANGLE_SCALE_X100 <= output_setpoint && reset_action_latch == 0) {
        output_setpoint = soft_stop_angle * OUTPUT_ANGLE_SCALE_X100;
      }
      if (soft_start_angle * OUTPUT_ANGLE_SCALE_X100 >= output_setpoint &&
          reset_action_latch == 0) {
        output_setpoint = soft_start_angle * OUTPUT_ANGLE_SCALE_X100;
      }
    }

    if (parameter_control_mode == 2) {
      mode2_target = adc_reference_output;
      output_target_aux = mode2_target % 10000;
      if (output_target_aux > 1000) {
        output_target_aux = 1000;
      }
      if (output_target_aux < 10) {
        output_target_aux = 10;
      }
      if (output_state == 0) {
        output_state = 4;
      }

      if (output_state == 4) {
        if (parameter_soft_start_time == 0) {
          output_state = 5;
        }
        trigger_step =
            udiv_safe((OUTPUT_TRIGGER_PERIOD - soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100) /
                          OUTPUT_FREQUENCY_DIVISOR,
                      parameter_soft_start_time);
        trigger_accum += trigger_step;
        if (ramp_phase == 0) {
          trigger_angle = soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100 + trigger_accum;
          ramp_state = 1;
        }
        if (ramp_phase == 1) {
          trigger_angle = trigger_accum;
          ramp_state = 0;
        }
        output_setpoint = trigger_angle * 100;
        if (output_setpoint < 10) {
          output_setpoint = 10;
        }

        if (output_target_aux * OUTPUT_RAMP_TARGET_SCALE_X100 / 100 + OUTPUT_RAMP_TARGET_OFFSET <
            trigger_angle) {
          output_state = 5;
        }
      }

      if (output_state == 5) {
        ramp_state = 0;
        trigger_angle =
            output_target_aux * OUTPUT_RAMP_TARGET_SCALE_X100 / 100 + OUTPUT_RAMP_TARGET_OFFSET;
        output_setpoint = trigger_angle * 100;
      }

      if (soft_stop_angle * OUTPUT_ANGLE_SCALE_X100 <= output_setpoint && reset_action_latch == 0) {
        output_setpoint = soft_stop_angle * OUTPUT_ANGLE_SCALE_X100;
      }
      if (soft_start_angle * OUTPUT_ANGLE_SCALE_X100 >= output_setpoint &&
          reset_action_latch == 0) {
        output_setpoint = soft_start_angle * OUTPUT_ANGLE_SCALE_X100;
      }
    }
  } else {
  }

  /* 收到停机请求且处于运行态：立即执行安全关断。 */
  if (run_config_flag == 0 && output_state != 0 && run_request == 1) {
    board_outputs_set_safe();
    trigger_step = 0;
    trigger_accum = 0;
    trigger_angle = 0;
    output_setpoint = 0;
    bsp_gpio_p0_22_set(0);
    bsp_gpio_p1_22_set(0);
    output_state = 0;
    ramp_phase = 0;
  }

  if (run_config_flag != 0 || output_state == 0) {
    if (adc_reference_output >= 10) {
      return;
    }
  }

  /* 稳定态转入软停斜坡。 */
  if (output_state == 5) {
    output_state = 4;
    trigger_accum = output_setpoint / 100;
  }
  /* 软停时间为 0 时直接关断输出。 */
  if (parameter_soft_stop_time == 0) {

    board_outputs_set_safe();
    trigger_step = 0;
    trigger_accum = 0;
    trigger_angle = 0;
    output_setpoint = 0;
    if (run_config_flag == 0) {
      bsp_gpio_p0_22_set(0);
      bsp_gpio_p1_22_set(0);
    }
    output_state = 0;
    ramp_phase = 0;
    return;
  }

  trigger_step =
      udiv_safe((OUTPUT_TRIGGER_PERIOD - soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100) /
                    OUTPUT_FREQUENCY_DIVISOR,
                parameter_soft_stop_time);
  if (trigger_accum > trigger_step) {
    output_state = 4;
    if (ramp_state == 0) {
      ramp_phase = 1;
    }
    trigger_accum -= trigger_step;
    if (ramp_state == 1) {
      trigger_angle = soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100 + trigger_accum;
    }
    if (ramp_state == 0) {
      trigger_angle = trigger_accum;
    }
    output_setpoint = trigger_angle * 100;
    if (soft_stop_angle * OUTPUT_ANGLE_SCALE_X100 <= output_setpoint && reset_action_latch == 0) {
      output_setpoint = soft_stop_angle * OUTPUT_ANGLE_SCALE_X100;
    }
    if (soft_start_angle * OUTPUT_ANGLE_SCALE_X100 >= output_setpoint && reset_action_latch == 0) {

      board_outputs_set_safe();
      trigger_step = 0;
      trigger_accum = 0;
      trigger_angle = 0;
      output_setpoint = 0;
      if (run_config_flag == 0) {
        bsp_gpio_p0_22_set(0);
        bsp_gpio_p1_22_set(0);
      }
      output_state = 0;
      ramp_phase = 0;
      return;
    }
    return;
  }

  board_outputs_set_safe();
  trigger_step = 0;
  trigger_accum = 0;
  trigger_angle = 0;
  output_setpoint = 0;
  if (run_config_flag == 0) {
    bsp_gpio_p0_22_set(0);
    bsp_gpio_p1_22_set(0);
  }
  output_state = 0;
  ramp_phase = 0;
  return;
}

/* 运行/停机预设：根据 run_config_flag 设置输出给定与输出状态。 */
void output_run_stop_preset(void) {
  if (run_config_flag == 1) {
    output_setpoint = protocol_work_3[OUTPUT_RAMP_PRESET_INDEX] * 100;
    output_state = 5;
  }
  if (run_config_flag == 0) {
    output_setpoint = *(protocol_work_3);
    output_state = 0;
    bsp_gpio_p0_22_set(0);
    bsp_gpio_p1_22_set(0);
  }
  return;
}
