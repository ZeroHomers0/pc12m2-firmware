/* 控制、通信和存储相关的领域常量。 */
#ifndef FIRMWARE_COMMON_CONSTANTS_H
#define FIRMWARE_COMMON_CONSTANTS_H

#define OUTPUT_ANGLE_FULL_DEG 0xB4     /* 180°：触发角公式 180° - 当前角 */
#define OUTPUT_ANGLE_SCALE_X100 0x18BD /* 6333(×100)：角度系数，角×6333/100 得 PWM 值 */
#define OUTPUT_TRIGGER_PERIOD 0x2C88   /* 周期基量：触发周期/扫描步进基准 */
#define OUTPUT_SOFT_START_INITIAL 0x1771 /* 6001：软起动斜坡累加初始值 */
#define OUTPUT_RANGE_MAX 0x1771 /* 6001：闭环增益/参数量程上限（closed_loop 增益钳位） */
#define OUTPUT_TRIGGER_WINDOW 0x36    /* 触发窗口 MR0 */
#define OUTPUT_FREQUENCY_DIVISOR 0x32 /* 50：频率换算除数 */
#define TIMER1_MR0_50HZ 0x488         /* TIMER1 显示扫描 MR0（50Hz '2'） */
#define TIMER1_MR0_60HZ 0x261         /* TIMER1 显示扫描 MR0（60Hz '<'） */

#define UART3_BAUD_FACTOR_0 0x3BB
#define UART3_BAUD_FACTOR_3 0x3B6
#define UART3_BAUD_FACTOR_4 0x3B1
#define UART3_BAUD_FACTOR_5 0x3AA
#define UART3_BAUD_FACTOR_6 0x39D
#define UART3_BAUD_FACTOR_7 0x393

#define CLOSED_LOOP_ACCUMULATOR_MAX 0x5CC60  /* 积分累加钳位上界 */
#define CLOSED_LOOP_ACCUMULATOR_MIN 0x116520 /* 积分累加钳位下界 */
#define CLOSED_LOOP_MODE2_DIVISOR 0x46       /* 控制模式 2 的除数 */

#define EEPROM_MAGIC_BANK_A 0x55     /* 'U'：银行 A 校验 */
#define EEPROM_MAGIC_BANK_B 0x66     /* 'f'：银行 B 校验 */
#define AUTH_CHALLENGE_CONSTANT 0x55 /* 认证挑战固定字节 */

/* 系统时钟与 PLL 初始化常量 */
#define SYSTEM_PLL0_CONFIG_VALUE 0x00050063u
#define SYSTEM_PCONP_DEFAULT 0x042887DEu
#define SYSTEM_CLOCK_FINAL_VALUE 0x0000303Au

#endif /* FIRMWARE_COMMON_CONSTANTS_H */
