/* 输出级：SCR 触发角计算、保护、软起停与中断处理。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "bsp/gpio.h"
#include "app/closed_loop.h"
#include "app/output_stage.h"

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
  soft_start_angle = 0xb4 - parameter_start_phase;
  if (soft_start_angle == 0) {
    soft_start_angle = 1;
  }
  soft_stop_angle = 0xb4 - parameter_phase_limit;

  /* 停机状态下刷新控制模式对应的增益上限与模式 2 比例。 */
  if (run_config_flag == 0) {
    alarm_flag = 0;
    if (parameter_control_mode == 0) {
      output_gain_limit = parameter_current_range / 0xf;
    }
    /* 控制方式 1：电流闭环路径。 */
    if (parameter_control_mode == 1) {
      output_gain_limit = parameter_voltage_range / 0xf;
    }
    /* 控制方式 2：开环固定比例路径。 */
    if (parameter_control_mode == 2) {
      mode2_scale = udiv_safe(parameter_current_limit * 1000, parameter_current_range);
      output_gain_limit = parameter_current_range / 0xf;
    }
  }

  /* 运行状态且给定有效时执行保护检测与闭环动作。 */
  if (run_config_flag == 1 && adc_reference_output >= 10) {

    /* 过压保护：超过阈值并持续 50 × 时间参数拍后置位 bit4。 */
    if (parameter_overvoltage_limit != 0 && adc_voltage_output > parameter_overvoltage_limit) {
      ov_count_1 += 1;
      if (ov_count_1 > 50 * parameter_overvoltage_time) {
        ov_count_1 = 0;
        output_fault_flags |= 0x10;
      }
    } else {
      ov_count_1 = 0;
    }

    /* 欠压保护：低于阈值并持续 50 × 时间参数拍后置位 bit5。 */
    if (parameter_undervoltage_limit != 0 && adc_voltage_output < parameter_undervoltage_limit) {
      ov_count_2 += 1;
      if (ov_count_2 > 50 * parameter_undervoltage_time) {
        ov_count_2 = 0;
        output_fault_flags |= 0x20;
      }
    } else {
      ov_count_2 = 0;
    }

    /* IF 过流/严重过流分级保护：按 1.5/2/2.5/3/3.5 倍阈值缩短延时。 */
    if (parameter_if_overload_limit != 0) {
      ov_count_3 += 1;
      if (adc_field_output < parameter_if_overload_limit) {
        ov_count_3 = 0;
      }
      if (adc_field_output >= parameter_if_overload_limit &&
          ov_count_3 > 50 * parameter_if_overload_time) {
        output_fault_flags |= 0x8;
      }
      if (15 * parameter_if_overload_limit / 10 < adc_field_output &&
          ov_count_3 > 20 * parameter_if_overload_time) {
        output_fault_flags |= 0x8;
      }
      if (2 * parameter_if_overload_limit < adc_field_output &&
          ov_count_3 > 10 * parameter_if_overload_time) {
        output_fault_flags |= 0x8;
      }
      if (25 * parameter_if_overload_limit / 10 < adc_field_output &&
          ov_count_3 > 5 * parameter_if_overload_time) {
        output_fault_flags |= 0x200;
      }
      if (3 * parameter_if_overload_limit < adc_field_output &&
          ov_count_3 > 2 * parameter_if_overload_time) {
        output_fault_flags |= 0x200;
      }
      if (35 * parameter_if_overload_limit / 10 < adc_field_output && ov_count_3 > 1) {
        output_fault_flags |= 0x200;
      }
    }

    alarm_timer += 1;
    if (alarm_timer > 0x5dc) {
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
        startup_timer = 0x1771;
      }

      if (output_state == 4) {
        output_target_aux = adc_reference_output;
        trigger_step = udiv_safe(
            (OUTPUT_TRIGGER_PERIOD - soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100) / 50,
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

        if (output_target_aux * 0x2f8 / 100 + 0xedd < trigger_angle) {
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
          if (output_frequency > 50) {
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
          if (startup_timer > 0x1770) {
            startup_timer = 0x1770;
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
          if (pid_watchdog > 0x64) {
            output_fault_flags |= 0x800;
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
        startup_timer = 0x1771;
      }

      if (output_state == 4) {
        output_target_aux = adc_reference_output;
        trigger_step = udiv_safe(
            (OUTPUT_TRIGGER_PERIOD - soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100) / 50,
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

        if (output_target_aux * 0x2f8 / 100 + 0xedd < trigger_angle) {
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
          if (output_frequency > 50) {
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
          if (startup_timer > 0x1770) {
            startup_timer = 0x1770;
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
          if (pid_watchdog > 0x64) {
            output_fault_flags |= 0x800;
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
        trigger_step = udiv_safe(
            (OUTPUT_TRIGGER_PERIOD - soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100) / 50,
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

        if (output_target_aux * 0x2f8 / 100 + 0xedd < trigger_angle) {
          output_state = 5;
        }
      }

      if (output_state == 5) {
        ramp_state = 0;
        trigger_angle = output_target_aux * 0x2f8 / 100 + 0xedd;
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
      udiv_safe((OUTPUT_TRIGGER_PERIOD - soft_start_angle * OUTPUT_ANGLE_SCALE_X100 / 100) / 50,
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
    output_setpoint = protocol_work_3[0xfa] * 100;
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

/* EINT1 外部中断：清挂起并记录输入请求（方向 2）。 */
void EINT1_IRQHandler(void) {
  SYSTEM_CONTROL->external_interrupt = SYSTEM_CONTROL->external_interrupt | 2;
  if (input_pending == '\0') {
    input_pending = 2;
  }
  eint1_flag = 1;
  return;
}

/* EINT2 外部中断：清挂起并记录输入请求（方向 1）。 */
void EINT2_IRQHandler(void) {
  SYSTEM_CONTROL->external_interrupt = SYSTEM_CONTROL->external_interrupt | 4;
  if (input_pending == '\0') {
    input_pending = 1;
  }
  eint2_flag = 1;
  return;
}

/* EINT3 外部中断：清挂起，更新相位/失相保护与 TIMER2 触发参数。 */
void EINT3_IRQHandler(void) {
  SYSTEM_CONTROL->external_interrupt = SYSTEM_CONTROL->external_interrupt | 8;
  if (output_state == 0) {
    if (input_pending == 1) {
      mode_byte = 1;
    }
    if (input_pending == 2) {
      mode_byte = 2;
    }
    input_pending = 0;
  }
  eint3_flag = 1;
  output_debounce_count = output_debounce_count + 1;
  if (output_debounce_count >= 10) {
    output_debounce_count = 0;

    if ((0x60 < phase_counter) && (phase_counter < 0x68)) {
      frequency_hz_byte = 0x32;
      hold_count = 0;
    }
    if ((0x51 < phase_counter) && (phase_counter < 0x56)) {
      frequency_hz_byte = 0x3c;
      hold_count = 0;
    }

    if (((phase_counter < 0x61) || (phase_counter > 0x67)) && (frequency_hz_byte == 0x32)) {
      hold_count = hold_count + 1;
      if (hold_count >= 5) {

        hold_count = 0;
        frequency_hz_byte = 0;
        run_config_flag = 0;
        board_outputs_set_safe();
        trigger_step = 0;
        trigger_accum = 0;
        trigger_angle = 0;
        output_setpoint = 0;
        bsp_gpio_p0_22_set(0);
        bsp_gpio_p1_22_set(0);
        output_state = 0;
        ramp_phase = 0;
        output_fault_flags = output_fault_flags | 0x2000;
      }
    }

    if (((phase_counter < 0x52) || (phase_counter > 0x55)) && (frequency_hz_byte == 0x3c)) {
      hold_count = hold_count + 1;
      if (hold_count >= 5) {

        hold_count = 0;
        frequency_hz_byte = 0;
        run_config_flag = 0;
        board_outputs_set_safe();
        trigger_step = 0;
        trigger_accum = 0;
        trigger_angle = 0;
        output_setpoint = 0;
        bsp_gpio_p0_22_set(0);
        bsp_gpio_p1_22_set(0);
        output_state = 0;
        ramp_phase = 0;
        output_fault_flags = output_fault_flags | 0x2000;
      }
    }
    phase_counter = 0;
  }

  if ((output_state <= 1) || (output_state > 7) || (output_fault_flags != 0) ||
      (frequency_hz_byte < 0x32)) {
    board_outputs_set_safe();
  } else {

    TIMER2->TCR = 2;
    TIMER2->IR = 0xff;
    if (frequency_hz_byte == 0x32) {
      output_scale = output_setpoint;
      output_scale = output_scale * 0x58 / 100;
      output_scale = output_scale / 100;
      if (output_scale > 0x2725) {
        output_scale = 0x2725;
      }
      output_divisor = (uint32_t)((0x2726 - output_scale) * 10) / 0x22d;
      if (mode_byte == 1) {
        TIMER2->MR0 = parameter_frequency_adjust * 10 + 0x31c7 - output_scale;
      }
      if (mode_byte == 2) {
        TIMER2->MR0 = parameter_frequency_adjust * 10 + 0x31db - output_scale;
      }
    }
    if (frequency_hz_byte == 0x3c) {
      output_scale = output_setpoint;
      output_scale = output_scale * 75 / 100;
      output_scale = output_scale / 100;
      if (output_scale > 0x21fc) {
        output_scale = 0x21fc;
      }
      output_divisor = (uint32_t)((0x21fd - output_scale) * 10) / 0x1e3;
      if (mode_byte == 1) {
        TIMER2->MR0 = parameter_frequency_adjust * 10 + 0x269f - output_scale;
      }
      if (mode_byte == 2) {
        TIMER2->MR0 = parameter_frequency_adjust * 10 + 0x26b8 - output_scale;
      }
    }
    TIMER2->TCR = 1;
  }
  return;
}

/* TIMER2 中断：重装 TIMER1 与 TIMER2 触发时序初值。 */
void TIMER2_IRQHandler(void) {
  TIMER2->IR = 0xff;
  TIMER2->TCR = 2;
  step_counter_byte = 0;
  TIMER1->TCR = 2;
  TIMER1->IR = 0xff;
  TIMER1->MR0 = 0x31;
  TIMER1->TCR = 1;
  return;
}

/* TIMER1 中断：12 相触发脉冲扫描输出（sc 计数 0..0xf0，按段选择触发引脚）。 */
void TIMER1_IRQHandler(void) {
  volatile uint8_t *sc = &step_counter_byte;
  volatile uint8_t *dir = &trig_dir_byte;
  volatile uint8_t *tp = &parameter_phase_calib;
  volatile uint8_t *c2 = &parameter_master_slave_offset;
  volatile uint8_t *mb = &mode_byte;
  volatile uint8_t *fh = &frequency_hz_byte;

  TIMER1->IR = 0xff;
  TIMER1->TCR = 2;
  *sc = *sc + 1;

  if (*sc % 0x14 == 0) {
    if (*fh == 0x32) {
      if (*dir == 0) {
        TIMER1->MR0 = 0xc8 + *tp * 4;
      }
      if (*dir == 1) {
        TIMER1->MR0 = 0xc8 + (0xc8 - *tp) * 4;
      }
    }
    if (*fh == 0x3c) {
      if (*dir == 0) {
        TIMER1->MR0 = 0x82 + *tp * 2;
      }
      if (*dir == 1) {
        TIMER1->MR0 = 0x82 + (0xc8 - *tp) * 2;
      }
    }
  } else {
    TIMER1->MR0 = 0x36;
  }

  if (*sc <= 0xf0) {
    TIMER1->TCR = 1;
  }

  if (*sc <= 0x14)
    *dir = 0;
  if ((*sc > 0x14) && (*sc <= 0x28))
    *dir = 1;
  if ((*sc > 0x28) && (*sc <= 0x3c))
    *dir = 0;
  if ((*sc > 0x3c) && (*sc <= 0x50))
    *dir = 1;
  if ((*sc > 0x50) && (*sc <= 0x64))
    *dir = 0;
  if ((*sc > 0x64) && (*sc <= 0x78))
    *dir = 1;
  if ((*sc > 0x78) && (*sc <= 0x8c))
    *dir = 0;
  if ((*sc > 0x8c) && (*sc <= 0xa0))
    *dir = 1;
  if ((*sc > 0xa0) && (*sc <= 0xb4))
    *dir = 0;
  if ((*sc > 0xb4) && (*sc <= 0xc8))
    *dir = 1;
  if ((*sc > 0xc8) && (*sc <= 0xdc))
    *dir = 0;
  if ((*sc > 0xdc) && (*sc <= 0xf0))
    *dir = 1;
  if (*sc > 0xf0)
    *dir = 0;

  if ((*sc > 0) && (*sc <= 0x14)) {
    if (*mb == 1) {
      if (*sc % 2) {
        FIO2->CLR = FIO2->CLR | 0x200;
        FIO0->CLR = FIO0->CLR | 0x80000;
      } else {
        FIO2->SET = FIO2->SET | 0x200;
        FIO0->SET = FIO0->SET | 0x80000;
      }
    } else {
      if (*sc % 2) {
        FIO0->CLR = FIO0->CLR | 0x20000;
        FIO0->CLR = FIO0->CLR | 0x10000;
      } else {
        FIO0->SET = FIO0->SET | 0x20000;
        FIO0->SET = FIO0->SET | 0x10000;
      }
    }
  }

  if ((*sc > 0x14) && (*sc <= 0x28)) {
    if (*c2 < 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x20;
          FIO2->CLR = FIO2->CLR | 0x40;
        } else {
          FIO2->SET = FIO2->SET | 0x20;
          FIO2->SET = FIO2->SET | 0x40;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x40;
          FIO0->CLR = FIO0->CLR | 0x100;
        } else {
          FIO2->SET = FIO2->SET | 0x40;
          FIO0->SET = FIO0->SET | 0x100;
        }
      }
    } else if (*c2 > 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO0->CLR = FIO0->CLR | 0x100;
          FIO2->CLR = FIO2->CLR | 0x40;
        } else {
          FIO0->SET = FIO0->SET | 0x100;
          FIO2->SET = FIO2->SET | 0x40;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x80;
          FIO0->CLR = FIO0->CLR | 0x100;
        } else {
          FIO2->SET = FIO2->SET | 0x80;
          FIO0->SET = FIO0->SET | 0x100;
        }
      }
    }
  }

  if ((*sc > 0x28) && (*sc <= 0x3c)) {
    if (*mb == 1) {
      if (*sc % 2) {
        FIO0->CLR = FIO0->CLR | 0x10000;
        FIO0->CLR = FIO0->CLR | 0x80000;
      } else {
        FIO0->SET = FIO0->SET | 0x10000;
        FIO0->SET = FIO0->SET | 0x80000;
      }
    } else {
      if (*sc % 2) {
        FIO0->CLR = FIO0->CLR | 0x80000;
        FIO0->CLR = FIO0->CLR | 0x10000;
      } else {
        FIO0->SET = FIO0->SET | 0x80000;
        FIO0->SET = FIO0->SET | 0x10000;
      }
    }
  }

  if ((*sc > 0x3c) && (*sc <= 0x50)) {
    if (*c2 < 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO0->CLR = FIO0->CLR | 0x100;
          FIO2->CLR = FIO2->CLR | 0x40;
        } else {
          FIO0->SET = FIO0->SET | 0x100;
          FIO2->SET = FIO2->SET | 0x40;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x40;
          FIO2->CLR = FIO2->CLR | 0x20;
        } else {
          FIO2->SET = FIO2->SET | 0x40;
          FIO2->SET = FIO2->SET | 0x20;
        }
      }
    } else if (*c2 > 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO0->CLR = FIO0->CLR | 0x100;
          FIO2->CLR = FIO2->CLR | 0x80;
        } else {
          FIO0->SET = FIO0->SET | 0x100;
          FIO2->SET = FIO2->SET | 0x80;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x40;
          FIO0->CLR = FIO0->CLR | 0x100;
        } else {
          FIO2->SET = FIO2->SET | 0x40;
          FIO0->SET = FIO0->SET | 0x100;
        }
      }
    }
  }

  if ((*sc > 0x50) && (*sc <= 0x64)) {
    if (*mb == 1) {
      if (*sc % 2) {
        FIO0->CLR = FIO0->CLR | 0x10000;
        FIO0->CLR = FIO0->CLR | 0x20000;
      } else {
        FIO0->SET = FIO0->SET | 0x10000;
        FIO0->SET = FIO0->SET | 0x20000;
      }
    } else {
      if (*sc % 2) {
        FIO0->CLR = FIO0->CLR | 0x80000;
        FIO2->CLR = FIO2->CLR | 0x200;
      } else {
        FIO0->SET = FIO0->SET | 0x80000;
        FIO2->SET = FIO2->SET | 0x200;
      }
    }
  }

  if ((*sc > 0x64) && (*sc <= 0x78)) {
    if (*c2 < 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO0->CLR = FIO0->CLR | 0x100;
          FIO2->CLR = FIO2->CLR | 0x80;
        } else {
          FIO0->SET = FIO0->SET | 0x100;
          FIO2->SET = FIO2->SET | 0x80;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x100;
          FIO2->CLR = FIO2->CLR | 0x20;
        } else {
          FIO2->SET = FIO2->SET | 0x100;
          FIO2->SET = FIO2->SET | 0x20;
        }
      }
    } else if (*c2 > 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO0->CLR = FIO0->CLR | 0x80;
          FIO2->CLR = FIO2->CLR | 0x80;
        } else {
          FIO0->SET = FIO0->SET | 0x80;
          FIO2->SET = FIO2->SET | 0x80;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x40;
          FIO2->CLR = FIO2->CLR | 0x20;
        } else {
          FIO2->SET = FIO2->SET | 0x40;
          FIO2->SET = FIO2->SET | 0x20;
        }
      }
    }
  }

  if ((*sc > 0x78) && (*sc <= 0x8c)) {
    if (*mb == 1) {
      if (*sc % 2) {
        FIO0->CLR = FIO0->CLR | 0x8000;
        FIO0->CLR = FIO0->CLR | 0x20000;
      } else {
        FIO0->SET = FIO0->SET | 0x8000;
        FIO0->SET = FIO0->SET | 0x20000;
      }
    } else {
      if (*sc % 2) {
        FIO0->CLR = FIO0->CLR | 0x40000;
        FIO2->CLR = FIO2->CLR | 0x200;
      } else {
        FIO0->SET = FIO0->SET | 0x40000;
        FIO2->SET = FIO2->SET | 0x200;
      }
    }
  }

  if ((*sc > 0x8c) && (*sc <= 0xa0)) {
    if (*c2 < 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO0->CLR = FIO0->CLR | 0x80;
          FIO2->CLR = FIO2->CLR | 0x80;
        } else {
          FIO0->SET = FIO0->SET | 0x80;
          FIO2->SET = FIO2->SET | 0x80;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x100;
          FIO0->CLR = FIO0->CLR | 0x80;
        } else {
          FIO2->SET = FIO2->SET | 0x100;
          FIO0->SET = FIO0->SET | 0x80;
        }
      }
    } else if (*c2 > 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO0->CLR = FIO0->CLR | 0x80;
          FIO2->CLR = FIO2->CLR | 0x100;
        } else {
          FIO0->SET = FIO0->SET | 0x80;
          FIO2->SET = FIO2->SET | 0x100;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x100;
          FIO2->CLR = FIO2->CLR | 0x20;
        } else {
          FIO2->SET = FIO2->SET | 0x100;
          FIO2->SET = FIO2->SET | 0x20;
        }
      }
    }
  }

  if ((*sc > 0xa0) && (*sc <= 0xb4)) {
    if (*mb == 1) {
      if (*sc % 2) {
        FIO0->CLR = FIO0->CLR | 0x8000;
        FIO0->CLR = FIO0->CLR | 0x40000;
      } else {
        FIO0->SET = FIO0->SET | 0x8000;
        FIO0->SET = FIO0->SET | 0x40000;
      }
    } else {
      if (*sc % 2) {
        FIO0->CLR = FIO0->CLR | 0x40000;
        FIO0->CLR = FIO0->CLR | 0x8000;
      } else {
        FIO0->SET = FIO0->SET | 0x40000;
        FIO0->SET = FIO0->SET | 0x8000;
      }
    }
  }

  if ((*sc > 0xb4) && (*sc <= 0xc8)) {
    if (*c2 < 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO0->CLR = FIO0->CLR | 0x80;
          FIO2->CLR = FIO2->CLR | 0x100;
        } else {
          FIO0->SET = FIO0->SET | 0x80;
          FIO2->SET = FIO2->SET | 0x100;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x80;
          FIO0->CLR = FIO0->CLR | 0x80;
        } else {
          FIO2->SET = FIO2->SET | 0x80;
          FIO0->SET = FIO0->SET | 0x80;
        }
      }
    } else if (*c2 > 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x20;
          FIO2->CLR = FIO2->CLR | 0x100;
        } else {
          FIO2->SET = FIO2->SET | 0x20;
          FIO2->SET = FIO2->SET | 0x100;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x100;
          FIO0->CLR = FIO0->CLR | 0x80;
        } else {
          FIO2->SET = FIO2->SET | 0x100;
          FIO0->SET = FIO0->SET | 0x80;
        }
      }
    }
  }

  if ((*sc > 0xc8) && (*sc <= 0xdc)) {
    if (*mb == 1) {
      if (*sc % 2) {
        FIO2->CLR = FIO2->CLR | 0x200;
        FIO0->CLR = FIO0->CLR | 0x40000;
      } else {
        FIO2->SET = FIO2->SET | 0x200;
        FIO0->SET = FIO0->SET | 0x40000;
      }
    } else {
      if (*sc % 2) {
        FIO0->CLR = FIO0->CLR | 0x20000;
        FIO0->CLR = FIO0->CLR | 0x8000;
      } else {
        FIO0->SET = FIO0->SET | 0x20000;
        FIO0->SET = FIO0->SET | 0x8000;
      }
    }
  }

  if ((*sc > 0xdc) && (*sc <= 0xf0)) {
    if (*c2 < 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x20;
          FIO2->CLR = FIO2->CLR | 0x100;
        } else {
          FIO2->SET = FIO2->SET | 0x20;
          FIO2->SET = FIO2->SET | 0x100;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x80;
          FIO0->CLR = FIO0->CLR | 0x100;
        } else {
          FIO2->SET = FIO2->SET | 0x80;
          FIO0->SET = FIO0->SET | 0x100;
        }
      }
    } else if (*c2 > 0x64) {
      if (*mb == 1) {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x20;
          FIO2->CLR = FIO2->CLR | 0x40;
        } else {
          FIO2->SET = FIO2->SET | 0x20;
          FIO2->SET = FIO2->SET | 0x40;
        }
      } else {
        if (*sc % 2) {
          FIO2->CLR = FIO2->CLR | 0x80;
          FIO0->CLR = FIO0->CLR | 0x80;
        } else {
          FIO2->SET = FIO2->SET | 0x80;
          FIO0->SET = FIO0->SET | 0x80;
        }
      }
    }
  }

  if (*sc > 0xf0) {
    *sc = 0;
  }
  return;
}
