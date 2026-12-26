/* 输出保护检查：过压、欠压与 IF 过流/严重过流分级保护。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "app/output_internal.h"

/* 过压保护：超过阈值并持续 50 × 时间参数拍后置位过压故障标志。 */
void output_check_overvoltage(void) {
  if (parameter_overvoltage_limit != 0 && adc_voltage_output > parameter_overvoltage_limit) {
    ov_count_1 += 1;
    if (ov_count_1 > OUTPUT_PROTECTION_TIME_SCALE * parameter_overvoltage_time) {
      ov_count_1 = 0;
      output_fault_flags |= FAULT_OVERVOLTAGE;
    }
  } else {
    ov_count_1 = 0;
  }
}

/* 欠压保护：低于阈值并持续 50 × 时间参数拍后置位欠压故障标志。 */
void output_check_undervoltage(void) {
  if (parameter_undervoltage_limit != 0 && adc_voltage_output < parameter_undervoltage_limit) {
    ov_count_2 += 1;
    if (ov_count_2 > OUTPUT_PROTECTION_TIME_SCALE * parameter_undervoltage_time) {
      ov_count_2 = 0;
      output_fault_flags |= FAULT_UNDERVOLTAGE;
    }
  } else {
    ov_count_2 = 0;
  }
}

/* IF 过流/严重过流分级保护：按 1.5/2/2.5/3/3.5 倍阈值缩短延时。 */
void output_check_phase_imbalance(void) {
  if (parameter_if_overload_limit != 0) {
    ov_count_3 += 1;
    if (adc_field_output < parameter_if_overload_limit) {
      ov_count_3 = 0;
    }
    if (adc_field_output >= parameter_if_overload_limit &&
        ov_count_3 > OUTPUT_PROTECTION_TIME_SCALE * parameter_if_overload_time) {
      output_fault_flags |= FAULT_PHASE_IMBALANCE;
    }
    if (15 * parameter_if_overload_limit / 10 < adc_field_output &&
        ov_count_3 > 20 * parameter_if_overload_time) {
      output_fault_flags |= FAULT_PHASE_IMBALANCE;
    }
    if (2 * parameter_if_overload_limit < adc_field_output &&
        ov_count_3 > 10 * parameter_if_overload_time) {
      output_fault_flags |= FAULT_PHASE_IMBALANCE;
    }
    if (25 * parameter_if_overload_limit / 10 < adc_field_output &&
        ov_count_3 > 5 * parameter_if_overload_time) {
      output_fault_flags |= FAULT_SEVERE_PHASE_IMBALANCE;
    }
    if (3 * parameter_if_overload_limit < adc_field_output &&
        ov_count_3 > 2 * parameter_if_overload_time) {
      output_fault_flags |= FAULT_SEVERE_PHASE_IMBALANCE;
    }
    if (35 * parameter_if_overload_limit / 10 < adc_field_output && ov_count_3 > 1) {
      output_fault_flags |= FAULT_SEVERE_PHASE_IMBALANCE;
    }
  }
}
