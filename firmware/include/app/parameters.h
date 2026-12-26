/* 参数加载与 live→EEPROM 同步接口。 */
#ifndef FIRMWARE_APP_PARAMETERS_H
#define FIRMWARE_APP_PARAMETERS_H

void parameters_load_config(void);
void parameters_sync_to_eeprom(void);

#endif /* FIRMWARE_APP_PARAMETERS_H */
