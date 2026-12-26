/* ADC0 驱动：初始化、启动、等待和六通道扫描平均换算。 */

#include "common/types.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "drivers/adc.h"

/* ADC0 初始化：配置 PCLKSEL/PINSEL（ADC 时钟分频）、开启 ADC 电源并设置 AD0CR 初值。 */
void adc_init(void) {
  PIN_SELECT->PINSEL[1] = PIN_SELECT->PINSEL[1] & 0xffc03fff;
  PIN_SELECT->PINSEL[1] = PIN_SELECT->PINSEL[1] | 0x154000; /* PCLK ADC=CCLK */
  PIN_SELECT->PINSEL[3] = PIN_SELECT->PINSEL[3] & 0xcfffffff;
  PIN_SELECT->PINSEL[3] = PIN_SELECT->PINSEL[3] | 0x30000000;
  PIN_SELECT->PINSEL[3] = PIN_SELECT->PINSEL[3] & 0xcfffffff;
  PIN_SELECT->PINSEL[3] = PIN_SELECT->PINSEL[3] | 0x30000000;
  PIN_SELECT->PINSEL[3] = PIN_SELECT->PINSEL[3] & 0x3fffffff;
  PIN_SELECT->PINSEL[3] = PIN_SELECT->PINSEL[3] | 0xc0000000;
  PIN_SELECT->PINSEL[3] = PIN_SELECT->PINSEL[3] & 0x3fffffff;
  PIN_SELECT->PINSEL[3] = PIN_SELECT->PINSEL[3] | 0xc0000000;
  SYSTEM_CONTROL->power_control = SYSTEM_CONTROL->power_control | 0x1000; /* PCONP ADC 上电 */
  ADC0->CR = 0x00201820;                                                  /* AD0CR 初值 */
  return;
}

/* ADC0 启动转换（CR bit27=START）。 */
void adc0_start(void) {
  ADC0->CR = ADC0->CR & 0xf8ffffff;
  ADC0->CR = ADC0->CR | 0x1000000;
  return;
}

/* 等待转换完成（GDR bit31=DONE）并返回 12 位结果（>>4）。 */
uint32_t adc0_wait_done(void) {
  do {
  } while ((ADC0->GDR & 0x80000000) == 0);
  return (ADC0->GDR & 0xffff) >> 4;
}

/* 逐通道扫描：每通道连续采样 5 点存入原始数据数组，按通道轮转顺序
 * 计算平均并结合互感器参数与标定除数换算为实际测量值。 */
void adc0_scan_channels(void) {
  volatile uint32_t *val_ptr;
  volatile uint8_t *avg_idx;
  volatile uint32_t *out_ptr;
  volatile uint32_t *ch5_raw;
  int sample;
  volatile uint32_t *sample_buffer;
  uint32_t sample32;

  avg_idx = &adc_scan_index;
  adc_scan_index = adc_scan_index + 1;
  if (5 < *avg_idx) {
    *avg_idx = 0;
  }

  val_ptr = (&ADC0->CR);
  *(&ADC0->CR) = *(&ADC0->CR) & 0xffffffc0;
  *val_ptr = *val_ptr | 4;
  adc0_start();
  sample = adc0_wait_done();
  adc_channel0_samples[adc_scan_index] = sample;

  val_ptr = (&ADC0->CR);
  *(&ADC0->CR) = *(&ADC0->CR) & 0xffffffc0;
  *val_ptr = *val_ptr | 2;
  adc0_start();
  sample = adc0_wait_done();
  adc_channel1_samples[adc_scan_index] = sample;

  val_ptr = (&ADC0->CR);
  *(&ADC0->CR) = *(&ADC0->CR) & 0xffffffc0;
  *val_ptr = *val_ptr | 1;
  adc0_start();
  sample = adc0_wait_done();
  adc_channel2_samples[adc_scan_index] = sample;

  val_ptr = (&ADC0->CR);
  *(&ADC0->CR) = *(&ADC0->CR) & 0xffffffc0;
  *val_ptr = *val_ptr | 0x20;
  adc0_start();
  sample = adc0_wait_done();
  adc_channel3_samples[adc_scan_index] = sample;

  val_ptr = (&ADC0->CR);
  *(&ADC0->CR) = *(&ADC0->CR) & 0xffffffc0;
  *val_ptr = *val_ptr | 8;
  adc0_start();
  sample32 = adc0_wait_done();
  adc_channel4_samples[adc_scan_index] = sample32;

  val_ptr = (&ADC0->CR);
  *(&ADC0->CR) = *(&ADC0->CR) & 0xffffffc0;
  *val_ptr = *val_ptr | 0x10;
  adc0_start();
  sample32 = adc0_wait_done();
  adc_channel5_samples[adc_scan_index] = sample32;

  /* 电流通道 0 的 5 点平均与标定换算。 */
  avg_idx = &adc_average_index_a;
  if (adc_scan_index == 0) {
    adc_average_index_a = adc_average_index_a + 1;
    if (9 < *avg_idx) {
      *avg_idx = 0;
    }
    sample_buffer = adc_channel0_average_buffer;
    adc_channel0_average_buffer[adc_average_index_a] =
        (uint32_t)(*(adc_channel0_samples) + adc_channel0_samples[1] + adc_channel0_samples[2] +
                   adc_channel0_samples[3] + adc_channel0_samples[4]) /
        5;
    val_ptr = &adc_average_work;
    adc_average_work = sample_buffer[adc_average_index_a];
    out_ptr = &adc_output_current_a;
    adc_output_current_a =
        (parameter_transformer_ratio * *val_ptr * 2) / parameter_current_calibration_a;
    if ((run_config_flag == '\0') && (*out_ptr < 10)) {
      *out_ptr = 0;
    }
  }

  /* 电流通道 1 的 5 点平均与标定换算。 */
  avg_idx = &adc_average_index_b;
  if (adc_scan_index == 1) {
    adc_average_index_b = adc_average_index_b + 1;
    if (9 < *avg_idx) {
      *avg_idx = 0;
    }
    sample_buffer = adc_channel1_average_buffer;
    adc_channel1_average_buffer[adc_average_index_b] =
        (uint32_t)(*(adc_channel1_samples) + adc_channel1_samples[1] + adc_channel1_samples[2] +
                   adc_channel1_samples[3] + adc_channel1_samples[4]) /
        5;
    val_ptr = &adc_average_work;
    adc_average_work = sample_buffer[adc_average_index_b];
    out_ptr = &adc_output_current_b;
    adc_output_current_b =
        (parameter_transformer_ratio * *val_ptr * 2) / parameter_current_calibration_b;
    if ((run_config_flag == '\0') && (*out_ptr < 10)) {
      *out_ptr = 0;
    }
  }

  /* 电流通道 2 的 5 点平均与标定换算。 */
  avg_idx = &adc_average_index_c;
  if (adc_scan_index == 2) {
    adc_average_index_c = adc_average_index_c + 1;
    if (9 < *avg_idx) {
      *avg_idx = 0;
    }
    sample_buffer = adc_channel2_average_buffer;
    adc_channel2_average_buffer[adc_average_index_c] =
        (uint32_t)(*(adc_channel2_samples) + adc_channel2_samples[1] + adc_channel2_samples[2] +
                   adc_channel2_samples[3] + adc_channel2_samples[4]) /
        5;
    val_ptr = &adc_average_work;
    adc_average_work = sample_buffer[adc_average_index_c];
    adc_output_current_c_raw = *val_ptr;
    val_ptr = &adc_output_current_c;
    adc_output_current_c =
        (parameter_transformer_ratio * adc_average_work * 2) / parameter_current_calibration_c;
    if ((run_config_flag == '\0') && (*val_ptr < 10)) {
      *val_ptr = 0;
    }
  }

  /* 参考电压通道的 5 点/10 点平均与换算。 */
  avg_idx = &adc_average_index_ref;
  if (adc_scan_index == 3) {
    adc_average_index_ref = adc_average_index_ref + 1;
    if (9 < *avg_idx) {
      *avg_idx = 0;
    }
    ch5_raw = adc_channel3_average_buffer;
    adc_channel3_average_buffer[adc_average_index_ref] =
        (uint32_t)(*(adc_channel3_samples) + adc_channel3_samples[1] + adc_channel3_samples[2] +
                   adc_channel3_samples[3] + adc_channel3_samples[4]) /
        5;
    val_ptr = &adc_average_work;
    adc_average_work = (uint32_t)(*ch5_raw + ch5_raw[1] + adc_channel3_average_buffer[2] +
                                  adc_channel3_average_buffer[3] + adc_channel3_average_buffer[4] +
                                  adc_channel3_average_buffer[5] + adc_channel3_average_buffer[6] +
                                  adc_channel3_average_buffer[7] + adc_channel3_average_buffer[8] +
                                  adc_channel3_average_buffer[9]) /
                       10;
    out_ptr = &adc_reference_output;
    adc_reference_output = (*val_ptr * 0x65) / 400;
    if (parameter_input_mode == '\0') {
      if (1000 < *out_ptr) {
        *out_ptr = 1000;
      }
      if (adc_reference_output < 10) {
        adc_reference_output = 0;
      }
    }
    if (parameter_input_mode == '\x01') {
      if (adc_reference_output < 0xcd) {
        adc_reference_output = 0;
      }
      val_ptr = &adc_reference_output;
      if (0xcc < adc_reference_output) {
        adc_reference_output = (adc_reference_output - 200) * 5 >> 2;
        if (1000 < *val_ptr) {
          *val_ptr = 1000;
        }
        if (adc_reference_output < 10) {
          adc_reference_output = 0;
        }
      }
      adc_average_work = (adc_average_work - 800) * 5 >> 2;
    }
    if (parameter_control_mode == '\0') {
      adc_gain_b_output = (parameter_voltage_range * adc_average_work) / 0xf78;
    }
    if (parameter_control_mode == '\x01') {
      adc_gain_b_output = (parameter_current_range * adc_average_work) / 0xf78;
    }
  }

  /* 励磁/字段通道在输入模式 4 下进行 5 点平均。 */
  avg_idx = &adc_field_average_index;
  if (adc_scan_index == '\x04') {
    adc_field_average_index = adc_field_average_index + 1;
    if (9 < *avg_idx) {
      *avg_idx = 0;
    }
    sample_buffer = adc_channel4_average_buffer;
    adc_channel4_average_buffer[adc_field_average_index] =
        (uint32_t)(*(adc_channel4_samples) + (adc_channel4_samples)[1] + (adc_channel4_samples)[2] +
                   (adc_channel4_samples)[3] + (adc_channel4_samples)[4]) /
        5;
    val_ptr = &adc_average_work;
    adc_average_work = sample_buffer[adc_field_average_index];
    adc_field_output_raw = (*val_ptr * 0x65) / 400;
    val_ptr = &adc_average_work;
    adc_average_work = (parameter_current_range * adc_average_work) / parameter_field_calibration;
    adc_field_output = *val_ptr;
    adc_field_output_scaled = adc_average_work;
    if ((run_config_flag == '\0') && (adc_field_output < 10)) {
      adc_field_output = 0;
    }
  }

  /* 电压通道在输入模式 5 下进行 5 点平均。 */
  avg_idx = &adc_voltage_average_index;
  if (adc_scan_index == '\x05') {
    adc_voltage_average_index = adc_voltage_average_index + 1;
    if (9 < *avg_idx) {
      *avg_idx = 0;
    }
    sample_buffer = adc_channel5_average_buffer;
    adc_channel5_average_buffer[adc_voltage_average_index] =
        (uint32_t)(*(adc_channel5_samples) + (adc_channel5_samples)[1] + (adc_channel5_samples)[2] +
                   (adc_channel5_samples)[3] + (adc_channel5_samples)[4]) /
        5;
    val_ptr = &adc_average_work;
    adc_average_work = sample_buffer[adc_voltage_average_index];
    adc_voltage_output_raw = (*val_ptr * 0x65) / 400;
    val_ptr = &adc_average_work;
    adc_average_work = (parameter_voltage_range * adc_average_work) / parameter_voltage_calibration;
    adc_voltage_output = *val_ptr;
    adc_voltage_output_scaled = adc_average_work;
    if ((run_config_flag == '\0') && (adc_voltage_output < 10)) {
      adc_voltage_output = 0;
    }
  }
  return;
}
