/* 显示字符串资源的固定 Flash 地址映射。 */
#ifndef FIRMWARE_APP_UI_STRINGS_H
#define FIRMWARE_APP_UI_STRINGS_H

#include <stdint.h>

uint32_t ui_string_resolve(uint32_t string_address);

#define UI_STR_AUTH_LOCK_LINE_1 0x0704u /* 故障状态 */
#define UI_STR_CPU_ERROR 0x0710u        /* CPU 错误 */
#define UI_STR_INTERLOCK_TITLE 0x071Cu  /* 校准模式 */
#define UI_STR_INTERLOCK_LINE_2 0x0728u /* 输出电压50% */
#define UI_STR_INTERLOCK_LINE_3 0x0734u /* 参数: */
#define UI_STR_INTERLOCK_LINE_4 0x0740u /* 工作状态: 停止 */

#define UI_STR_SPLASH_LINE_1 0x42C8u /* 输入信号:     % */
#define UI_STR_SPLASH_LINE_2 0x42DCu /* 输出电压:     V */
#define UI_STR_SPLASH_LINE_3 0x42F0u /* 输出电流:     A */

#define UI_STR_SPLASH_LINE_4 0x4304u           /* 模式: */
#define UI_STR_STATUS_FAULT 0x4334u            /* 故障 */
#define UI_STR_STATUS_RUNNING 0x4340u          /* 停机 */
#define UI_STR_STATUS_OUTPUT_DISABLED 0x4348u  /* 运行 */
#define UI_STR_CONTROL_MODE_VOLTAGE 0x4354u    /* 恒压 */
#define UI_STR_CONTROL_MODE_CURRENT 0x435Cu    /* 恒流 */
#define UI_STR_CONTROL_MODE_MANUAL 0x4364u     /* 开环 */
#define UI_STR_STATIC_PAGE_TITLE 0x436Cu       /* 1.基本参数设置 */
#define UI_STR_STATIC_PAGE_LINE_2 0x437Cu      /* 2.保护参数设置 */
#define UI_STR_STATIC_PAGE_LINE_3 0x438Cu      /* 3.通讯参数设置 */
#define UI_STR_STATIC_PAGE_LINE_4 0x439Cu      /* 4.恢复出厂参数 */
#define UI_STR_CALIBRATION_PAGE_TITLE 0x43ACu  /* 1.U 相电流:    c */
#define UI_STR_CALIBRATION_PAGE_LINE_2 0x43C0u /* 2.V 相电流:    c */
#define UI_STR_CALIBRATION_PAGE_LINE_3 0x43D4u /* 3.W 相电流:    c */
#define UI_STR_CALIBRATION_PAGE_LINE_4 0x43E8u /* 4.输出电流:    c */

#define UI_STR_MAIN_RUNTIME_LABEL_1 0x4CA0u   /* 1.本次运行时间: */
#define UI_STR_MAIN_RUNTIME_LABEL_2 0x4CB4u   /* 60000时30分 */
#define UI_STR_MAIN_RUNTIME_LABEL_3 0x4CC8u   /* 2.累计运行时间: */
#define UI_STR_MAIN_CALIBRATION_LABEL 0x4CF4u /* 密码:------ */

#define UI_STR_MAIN_CALIBRATION_VALUE 0x4D04u /* 60 S */
#define UI_STR_MAIN_RESET_LABEL 0x4D0Cu       /* 初始参数设置 */
#define UI_STR_MAIN_RESTART_LABEL 0x4D20u     /* 密码:------ */
#define UI_STR_RESETTING 0x4D6Cu              /* 复位 */
#define UI_STR_RESTARTING 0x4D7Cu             /* 重启 */

#define UI_STR_PASSWORD_ERROR 0x5210u /* 密码错误 */

#define UI_STR_CALIBRATION_RESULT_TITLE_1 0x564Cu /* 5.输出电压:    c */
#define UI_STR_CALIBRATION_RESULT_TITLE_2 0x5660u /* 6.急停设置: */
#define UI_STR_CALIBRATION_RESULT_SHARED 0x566Cu  /*  */
#define UI_STR_CALIBRATION_RESULT_TITLE_3 0x5674u /* 7.复位设置: */
#define UI_STR_CALIBRATION_RESULT_TITLE_4 0x5688u /* 8.反馈设置: */
#define UI_STR_CALIBRATION_RESULT_VALUE_1 0x569Cu /* 9.输入设置: */
#define UI_STR_CALIBRATION_RESULT_VALUE_2 0x56B0u /* 10控制方式: */
#define UI_STR_CALIBRATION_RESULT_VALUE_3 0x56C4u /* 11αmax限制:   度 */
#define UI_STR_CALIBRATION_RESULT_VALUE_4 0x56D8u /*  */

#define UI_STR_EMERGENCY_STOP_OFF 0x5B2Cu  /* 急停 */
#define UI_STR_EMERGENCY_STOP_ON 0x5B34u   /* 模选 */
#define UI_STR_EMERGENCY_STOP_AUTO 0x5B3Cu /* 解限 */

#define UI_STR_AUXILIARY_MODE_OFF 0x5F48u     /* 复位 */
#define UI_STR_OPTION_DISABLED 0x5F54u        /* 关闭 */
#define UI_STR_FEEDBACK_ON 0x5F5Cu            /* 检测 */
#define UI_STR_INPUT_MODE_ANALOG 0x5F68u      /* 电压 */
#define UI_STR_INPUT_MODE_DIGITAL 0x5F70u     /* 电流 */
#define UI_STR_OUTPUT_PHASE_A 0x5F7Cu         /* 全控 */
#define UI_STR_OUTPUT_PHASE_B 0x5F84u         /* 半控 */
#define UI_STR_BASIC_SHARED_LABEL 0x5F98u     /*  */
#define UI_STR_BASIC_SHARED_LABEL_ALT 0x5FA0u /*  */
#define UI_STR_BASIC_LABEL_01 0x5FACu         /* 1.基本参数设置 */
#define UI_STR_BASIC_LABEL_02 0x5FC0u         /* 2.保护参数设置 */
#define UI_STR_BASIC_LABEL_03 0x5FD4u         /* 3.通讯参数设置 */
#define UI_STR_BASIC_LABEL_04 0x5FE8u         /* 4.恢复出厂参数 */
#define UI_STR_BASIC_LABEL_05 0x5FFCu         /* 5.PID 参数设置 */

#define UI_STR_BASIC_LABEL_06 0x6010u              /* 6.同步参数校准 */
#define UI_STR_BASIC_LABEL_07 0x6024u              /* 7.运行时间查询 */
#define UI_STR_BASIC_LABEL_08 0x6038u              /* 8.产品版本信息 */
#define UI_STR_MENU_MANUAL_CURRENT_BALANCE 0x604Cu /* 9.手动均流 */

#define UI_STR_BASIC_LABEL_10 0x647Cu        /* 1.运行模式: */
#define UI_STR_BASIC_LABEL_11 0x6490u        /* 2.电压量程:    V */
#define UI_STR_BASIC_LABEL_12 0x64A4u        /* 3.电流量程:    A */
#define UI_STR_BASIC_LABEL_13 0x64B8u        /* 4.互感器比:    A */
#define UI_STR_CONTROL_MODE_OPTION_1 0x64D0u /* 恒压 */
#define UI_STR_CONTROL_MODE_OPTION_2 0x64D8u /* 恒流 */
#define UI_STR_CONTROL_MODE_OPTION_3 0x64E0u /* 开环 */
#define UI_STR_BASIC_RESULT_01 0x64F8u       /* 1.过压保护:    V */

#define UI_STR_BASIC_RESULT_02 0x650Cu          /* 2.过压时间:    S */
#define UI_STR_BASIC_RESULT_03 0x6520u          /* 3.欠压保护:    V */
#define UI_STR_BASIC_RESULT_04 0x6534u          /* 4.欠压时间:    S */
#define UI_STR_COMMUNICATION_LABEL_01 0x6558u   /* 1.通讯地址: */
#define UI_STR_COMMUNICATION_LABEL_02 0x656Cu   /* 2.波特率: */
#define UI_STR_COMMUNICATION_LABEL_03 0x6580u   /* 3.校验位: */
#define UI_STR_COMMUNICATION_LABEL_04 0x6594u   /* 4.通讯检测: */
#define UI_STR_PARITY_EVEN 0x65B8u              /* 无校验 */
#define UI_STR_PARITY_ODD 0x65C0u               /* 奇校验 */
#define UI_STR_PARITY_NONE 0x65C8u              /* 偶校验 */
#define UI_STR_OPTION_ENABLED 0x65D4u           /* 开启 */
#define UI_STR_BASIC_PID_GROUP_LABEL_01 0x65E4u /* 1.PID 模式: */
#define UI_STR_BASIC_PID_GROUP_LABEL_02 0x65F8u /* 2.P 参数: */

#define UI_STR_BASIC_PID_GROUP_LABEL_03 0x660Cu /* 3.I 参数: */
#define UI_STR_BASIC_PID_GROUP_LABEL_04 0x6620u /* 4.D 参数:   自动 */
#define UI_STR_PID_PROFILE_1 0x6638u            /* 快速 */
#define UI_STR_PID_PROFILE_2 0x6648u            /* 中速 */
#define UI_STR_PID_PROFILE_3 0x6654u            /* 慢速 */
#define UI_STR_PID_PROFILE_4 0x6664u            /* 自定 */

#define UI_STR_PHASE_CALIBRATION_LABEL_1 0x6A80u    /* 同步校准 */
#define UI_STR_PHASE_CALIBRATION_LABEL_2 0x6A8Cu    /* 输出电压50% */
#define UI_STR_PHASE_CALIBRATION_LABEL_3 0x6A98u    /* 参数: */
#define UI_STR_PHASE_CALIBRATION_LABEL_4 0x6AA4u    /* 工作状态: 停机 */
#define UI_STR_PRODUCT_MODEL 0x6ACCu                /* 型号:PC12M-2 */
#define UI_STR_BASIC_MANUAL_BALANCE_LABEL_2 0x6AD8u /* 版本:V2.0 */
#define UI_STR_BASIC_MANUAL_BALANCE_LABEL_3 0x6AE8u /* 厂商:XIANPOWER */
#define UI_STR_BASIC_MANUAL_BALANCE_LABEL_4 0x6AF8u /* 电话:02984205750 */

#define UI_STR_PARAMETER_SETTING_TITLE 0x6B0Cu /* 参数设置 */
#define UI_STR_BASIC_EDIT_LABEL_01 0x6B28u     /* 5.电压限制:    V */
#define UI_STR_BASIC_EDIT_LABEL_02 0x6B3Cu     /* 6.电流限制:    A */
#define UI_STR_BASIC_EDIT_LABEL_03 0x6B50u     /* 7.软起时间:    S */
#define UI_STR_BASIC_EDIT_LABEL_04 0x6B64u     /* 8.软停时间:    S */
#define UI_STR_BASIC_EDIT_LABEL_05 0x6B78u     /* 9.αmin限制:   度 */
#define UI_STR_BASIC_EDIT_LABEL_06 0x6B8Cu     /* 10主从移相:   度 */
#define UI_STR_BASIC_EDIT_LABEL_07 0x6BA0u     /* 11控制方式: */
#define UI_STR_BASIC_EDIT_LABEL_13 0x6BACu     /*  */
#define UI_STR_BASIC_EDIT_LABEL_08 0x6BB4u     /* 12启动方式: */
#define UI_STR_BASIC_EDIT_LABEL_09 0x6BC8u     /* 13急停设置: */
#define UI_STR_BASIC_EDIT_LABEL_10 0x6BDCu     /* 14反馈设置: */
#define UI_STR_BASIC_EDIT_LABEL_11 0x6BF0u     /* 15输入设置: */

#define UI_STR_BASIC_EDIT_LABEL_12 0x6C04u /* 16αmax限制:   度 */

#define UI_STR_UNIT_VOLT 0x7488u   /* V */
#define UI_STR_UNIT_AMPERE 0x7490u /* A */

#define UI_STR_START_MODE_OPTION_1 0x78ACu /* 远程 */
#define UI_STR_START_MODE_OPTION_2 0x78B4u /* 本地 */
#define UI_STR_START_MODE_OPTION_3 0x78BCu /* 面板 */
#define UI_STR_START_MODE_OPTION_4 0x78C8u /* 瞬动 */
#define UI_STR_START_MODE_OPTION_5 0x78D0u /* 保持 */

#define UI_STR_PROTECTION_LABEL_01 0x7D30u     /* IF过载保护:    A */
#define UI_STR_PROTECTION_LABEL_02 0x7D44u     /* IF过载时间:    S */
#define UI_STR_PROTECTION_LABEL_03 0x7D58u     /* CT过载保护:    A */
#define UI_STR_PROTECTION_LABEL_04 0x7D6Cu     /* CT过载时间:    S */
#define UI_STR_PROTECTION_LABEL_05 0x7D80u     /* 9.缺相保护: */
#define UI_STR_PROTECTION_SHARED_LABEL 0x7D8Cu /*  */
#define UI_STR_PROTECTION_LABEL_06 0x7D94u     /* 10三相平衡:    % */

#define UI_STR_UNIT_DEGREE 0x8638u /* % */

#define UI_STR_PARITY_STOP 0x8A64u           /* 1 ST0P */
#define UI_STR_RUNTIME_HOURS_SHARED 0x8A74u  /*  */
#define UI_STR_RUNTIME_HOURS_LABEL_1 0x8A98u /* 恢复中 */

#define UI_STR_RUNTIME_HOURS_LABEL_2 0x8EA8u /* 恢复完成 */
#define UI_STR_RUNTIME_HOURS_LABEL_3 0x8EB8u /* 重新启动 */
#define UI_STR_RUNTIME_HOURS_LABEL_4 0x8EE0u /* 恢复初始 */

#define UI_STR_PID_PAGE_LABEL_01 0x9348u /* 5.调节初点: */
#define UI_STR_PID_PAGE_LABEL_02 0x935Cu /* 6.调节终点: */
#define UI_STR_PID_PAGE_LABEL_03 0x9370u /* 7.移位快量: */
#define UI_STR_PID_PAGE_LABEL_04 0x9384u /* 8.移位中量: */
#define UI_STR_PID_PAGE_SHARED 0x9398u   /* 9.移位慢量: */

#define UI_STR_STATUS_MONITOR_TITLE 0xA0B0u   /* 故障状态 */
#define UI_STR_STATUS_MONITOR_LABEL 0xA0C0u   /* 无 */
#define UI_STR_STATUS_MONITOR_FAULT_1 0xA0D4u /* 缺相保护 */
#define UI_STR_STATUS_MONITOR_FAULT_2 0xA0E8u /* IF过载保护 */
#define UI_STR_STATUS_MONITOR_FAULT_3 0xA0FCu /* 过压保护 */

#define UI_STR_STATUS_MONITOR_FAULT_4 0xA110u  /* 欠压保护 */
#define UI_STR_STATUS_MONITOR_FAULT_5 0xA124u  /* CT过载保护 */
#define UI_STR_STATUS_MONITOR_FAULT_6 0xA138u  /* 相序错误 */
#define UI_STR_STATUS_MONITOR_FAULT_7 0xA14Cu  /* 三相电流不平衡 */
#define UI_STR_STATUS_MONITOR_FAULT_8 0xA160u  /* IF过流保护 */
#define UI_STR_STATUS_MONITOR_FAULT_9 0xA174u  /* CT过流保护 */
#define UI_STR_STATUS_MONITOR_FAULT_10 0xA188u /* 反馈故障 */
#define UI_STR_STATUS_MONITOR_FAULT_11 0xA19Cu /* 电池反接 */
#define UI_STR_STATUS_MONITOR_FAULT_12 0xA1B0u /* 过热保护 */
#define UI_STR_STATUS_MONITOR_FAULT_13 0xA1C4u /* 通讯错误 */
#define UI_STR_STATUS_MONITOR_FAULT_14 0xA1D8u /* 频率错误 */

#define UI_STR_FREQUENCY_STOPPED 0xA98Cu /* 停止 */

#endif /* FIRMWARE_APP_UI_STRINGS_H */
