/* ADC0 初始化、启动、等待与通道扫描接口。 */
#ifndef FIRMWARE_DRIVERS_ADC_H
#define FIRMWARE_DRIVERS_ADC_H

#include <stdint.h>

void adc_init(void);
void adc0_start(void);
uint32_t adc0_wait_done(void);
void adc0_scan_channels(void);

#endif /* FIRMWARE_DRIVERS_ADC_H */
