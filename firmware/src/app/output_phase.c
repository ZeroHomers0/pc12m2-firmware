/* 输出相位与外部中断处理：EINT1/2/3、TIMER2 与 12 相触发扫描中断。 */

#include "common/types.h"
#include "common/constants.h"
#include "memory/firmware_memory_map.h"
#include "bsp/lpc1765_regs.h"
#include "bsp/gpio.h"
#include "drivers/timer.h"
#include "app/output_stage.h"

/* 输出相位与 12 相触发扫描的局部常量。 */
enum {
  OUTPUT_PHASE_SCAN_STEP = 0x14,
  OUTPUT_PHASE_SCAN_REGION0_LAST = 0x14,
  OUTPUT_PHASE_SCAN_REGION1_LAST = 0x28,
  OUTPUT_PHASE_SCAN_REGION2_LAST = 0x3c,
  OUTPUT_PHASE_SCAN_REGION3_LAST = 0x50,
  OUTPUT_PHASE_SCAN_REGION4_LAST = 0x64,
  OUTPUT_PHASE_SCAN_REGION5_LAST = 0x78,
  OUTPUT_PHASE_SCAN_REGION6_LAST = 0x8c,
  OUTPUT_PHASE_SCAN_REGION7_LAST = 0xa0,
  OUTPUT_PHASE_SCAN_REGION8_LAST = 0xb4,
  OUTPUT_PHASE_SCAN_REGION9_LAST = 0xc8,
  OUTPUT_PHASE_SCAN_REGION10_LAST = 0xdc,
  OUTPUT_PHASE_SCAN_REGION11_LAST = 0xf0,
  OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT = 0x64
};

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
      frequency_hz_byte = '2';
      hold_count = 0;
    }
    if ((0x51 < phase_counter) && (phase_counter < 0x56)) {
      frequency_hz_byte = '<';
      hold_count = 0;
    }

    if (((phase_counter < 0x61) || (phase_counter > 0x67)) && (frequency_hz_byte == '2')) {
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
        output_fault_flags = output_fault_flags | FAULT_EMERGENCY_STOP;
      }
    }

    if (((phase_counter < 0x52) || (phase_counter > 0x55)) && (frequency_hz_byte == '<')) {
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
        output_fault_flags = output_fault_flags | FAULT_EMERGENCY_STOP;
      }
    }
    phase_counter = 0;
  }

  if ((output_state <= 1) || (output_state > 7) || (output_fault_flags != 0) ||
      (frequency_hz_byte < '2')) {
    board_outputs_set_safe();
  } else {

    TIMER2->TCR = 2;
    TIMER2->IR = 0xff;
    if (frequency_hz_byte == '2') {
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
    if (frequency_hz_byte == '<') {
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

  if (*sc % OUTPUT_PHASE_SCAN_STEP == 0) {
    if (*fh == '2') {
      if (*dir == 0) {
        TIMER1->MR0 = 0xc8 + *tp * 4;
      }
      if (*dir == 1) {
        TIMER1->MR0 = 0xc8 + (0xc8 - *tp) * 4;
      }
    }
    if (*fh == '<') {
      if (*dir == 0) {
        TIMER1->MR0 = 0x82 + *tp * 2;
      }
      if (*dir == 1) {
        TIMER1->MR0 = 0x82 + (0xc8 - *tp) * 2;
      }
    }
  } else {
    TIMER1->MR0 = OUTPUT_TRIGGER_WINDOW;
  }

  if (*sc <= OUTPUT_PHASE_SCAN_REGION11_LAST) {
    TIMER1->TCR = 1;
  }

  if (*sc <= OUTPUT_PHASE_SCAN_REGION0_LAST)
    *dir = 0;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION0_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION1_LAST))
    *dir = 1;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION1_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION2_LAST))
    *dir = 0;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION2_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION3_LAST))
    *dir = 1;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION3_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION4_LAST))
    *dir = 0;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION4_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION5_LAST))
    *dir = 1;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION5_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION6_LAST))
    *dir = 0;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION6_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION7_LAST))
    *dir = 1;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION7_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION8_LAST))
    *dir = 0;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION8_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION9_LAST))
    *dir = 1;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION9_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION10_LAST))
    *dir = 0;
  if ((*sc > OUTPUT_PHASE_SCAN_REGION10_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION11_LAST))
    *dir = 1;
  if (*sc > OUTPUT_PHASE_SCAN_REGION11_LAST)
    *dir = 0;

  if ((*sc > 0) && (*sc <= OUTPUT_PHASE_SCAN_REGION0_LAST)) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION0_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION1_LAST)) {
    if (*c2 < OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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
    } else if (*c2 > OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION1_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION2_LAST)) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION2_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION3_LAST)) {
    if (*c2 < OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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
    } else if (*c2 > OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION3_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION4_LAST)) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION4_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION5_LAST)) {
    if (*c2 < OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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
    } else if (*c2 > OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION5_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION6_LAST)) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION6_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION7_LAST)) {
    if (*c2 < OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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
    } else if (*c2 > OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION7_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION8_LAST)) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION8_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION9_LAST)) {
    if (*c2 < OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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
    } else if (*c2 > OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION9_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION10_LAST)) {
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

  if ((*sc > OUTPUT_PHASE_SCAN_REGION10_LAST) && (*sc <= OUTPUT_PHASE_SCAN_REGION11_LAST)) {
    if (*c2 < OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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
    } else if (*c2 > OUTPUT_MASTER_SLAVE_OFFSET_MIDPOINT) {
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

  if (*sc > OUTPUT_PHASE_SCAN_REGION11_LAST) {
    *sc = 0;
  }
  return;
}
