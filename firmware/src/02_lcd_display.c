/* =============================================================================
 * src/02_lcd_display.c — 反编译模块 02（12864 LCD 显示）可编译副本
 * 目标B 阶段4 修正（对照反汇编 0x7A8/0x8F4/0x94A/0xB44/0xD3C）：
 *   1) Delay(int) = 延时×50（0x7A8），定义在 01_startup.c:418 → extern。
 *   2) disp_data 真实 2 参 (byte, invert)；disp_cmd 真实 1 参 —— Ghidra 多造了参数
 *      与 extraout_r3，已按反汇编还原（RS=1/0 → Delay → lcd_data_byte → E 脉冲）。
 *   3) disp_render_char8 4 参 / disp_render_char16 5 参 / disp_string 4 参：
 *      disp_string 内 char8 调用去掉多余实参、char16 调用补 invert 实参。
 *   4) &DAT_xxxx 字符串标签（flash GBK 数据区）→ 数字地址（flash XIP 直读）。
 *      splash/static/calib 屏 disp_string 3 参调用的第 4 参 invert 反汇编未显式
 *      设置，暂取 0（正写），待 W7 对照 0x427C 反汇编复核。
 * ========================================================================== */
#include "inc/types.h"
#include "inc/reg.h"
#include "inc/globals.h"
#include "inc/firmware_language.h"
#include <stdbool.h>

extern void Delay(int loops);   /* 01_startup.c（0x7A8 延时×50） */

/* 0x000007B6 —— LCD 背光/控制线：on<1 → 关闭（CLR bit24），否则开启（SET bit24）
 * （state_machine 屏幕超时>5000 拍后调 lcd_ctrl_line(0) 关闭；非 RS！RS 实为 bit27）
 * （DAT_00000BB4=0x2009C000 池基址；+0x3C=CLR / +0x38=SET） */
void lcd_ctrl_line(int on)
{
  if (on < 1) {
    *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x1000000;
  }
  else {
    *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x1000000;
  }
  return;
}

/* 0x000007D6 —— 写一个字节到数据线 DB0-7（P1.0-7），按位 SET/CLR */
void lcd_data_byte(uint byte_val)
{
  if ((byte_val & 0x80) == 0) {
    *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x8000;
  }
  else {
    *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x8000;
  }
  if ((byte_val & 0x40) == 0) {
    *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x4000;
  }
  else {
    *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x4000;
  }
  if ((byte_val & 0x20) == 0) {
    *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x400;
  }
  else {
    *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x400;
  }
  if ((byte_val & 0x10) == 0) {
    *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x200;
  }
  else {
    *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x200;
  }
  if ((byte_val & 8) == 0) {
    *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x100;
  }
  else {
    *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x100;
  }
  if ((byte_val & 4) == 0) {
    *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x10;
  }
  else {
    *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x10;
  }
  if ((byte_val & 2) == 0) {
    *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 2;
  }
  else {
    *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 2;
  }
  if ((byte_val & 1) == 0) {
    *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 1;
  }
  else {
    *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 1;
  }
  return;
}

/* 0x000008F4 —— 写数据（RS=1，P1.27），invert==0 正写 / else 反写（^0xFF）
 * 反汇编核实：实参 2 个（byte_val, invert）；RS=1 → Delay(1) → lcd_data_byte(byte_val[^0xFF])
 *   → Delay(1) → E=1 → Delay(1) → E=0 → Delay(1)。原 Ghidra 3 参/extraout 为伪影。 */
void disp_data(uint byte_val,int invert)
{
  *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x8000000;  /* P1.27 RS=1（数据模式） */
  Delay(1);
  if (invert == 0) {
    lcd_data_byte(byte_val);
  }
  else {
    lcd_data_byte(byte_val ^ 0xff);
  }
  Delay(1);
  *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x10000000;  /* P1.28 E=1 */
  Delay(1);
  *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x10000000;  /* P1.28 E=0 */
  Delay(1);
  return;
}

/* 0x0000094A —— 写命令（RS=0，P1.27）—— 反汇编核实 1 实参 */
void disp_cmd(uint cmd)
{
  *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x8000000;  /* P1.27 RS=0（命令模式） */
  Delay(1);
  lcd_data_byte(cmd);
  Delay(1);
  *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x10000000;  /* E=1 */
  Delay(1);
  *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x10000000;  /* E=0 */
  Delay(1);
  return;
}

/* 0x00000992 —— 清屏：上下两半各 8 页（0xB8..0xBF），每页 64 字节写 0 */
void disp_clear(void)
{
  int fio;
  byte col;
  byte page;

  fio = DAT_00000b64;
  *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x4000000;   /* CS1=1（上半屏） */
  *(volatile uint *)(fio + 0x3c) = *(volatile uint *)(fio + 0x3c) | 0x2000000;                 /* CS2=0 */
  Delay(10);
  disp_cmd(0xc0);                          /* 起始行=0 */
  for (page = 0; fio = DAT_00000b64, page < 8; page = page + 1) {
    disp_cmd(page + 0xb8);                /* 页 0..7 */
    for (col = 0; col < 0x40; col = col + 1) {
      disp_data(0,0);
    }
  }
  *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x4000000;
  *(volatile uint *)(fio + 0x38) = *(volatile uint *)(fio + 0x38) | 0x2000000;
  Delay(10);
  disp_cmd(0xc0);
  for (page = 0; page < 8; page = page + 1) {
    disp_cmd(page + 0xb8);
    for (col = 0; col < 0x40; col = col + 1) {
      disp_data(0,0);
    }
  }
  return;
}

/* 0x00000A30 —— P1 口 GPIO 初始化 + LCD 上电初始化序列
 *   P1.0-7(DB)+P1.24-28(控制) 置输出；然后 CS 切换 + disp_cmd(0xC0)+disp_cmd(0x3F) 开显示 */
void gpio1_init(void)
{
  int fio;

  fio = DAT_00000b64;
  *(volatile uint *)(DAT_00000b64 + 0x20) = *(volatile uint *)(DAT_00000b64 + 0x20) | 0x8000000;   /* FIODIR bit27 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 0x10000000;                /* bit28 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 0x4000000;                 /* bit26 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 0x2000000;                 /* bit25 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 1;                         /* bit0 DB0 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 2;                         /* bit1 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 0x10;                      /* bit4 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 0x100;                     /* bit8 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 0x200;                     /* bit9 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 0x400;                     /* bit10 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 0x4000;                    /* bit14 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 0x8000;                    /* bit15 */
  *(volatile uint *)(fio + 0x20) = *(volatile uint *)(fio + 0x20) | 0x1000000;                 /* bit24 */
  *(volatile uint *)(fio + 0x3c) = *(volatile uint *)(fio + 0x3c) | 0x1000000;                 /* RES=0 */
  *(volatile uint *)(fio + 0x3c) = *(volatile uint *)(fio + 0x3c) | 0x8000000;                 /* R/W=0 */
  Delay(1);
  *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x10000000;  /* E=0 */
  Delay(1);
  fio = DAT_00000b64;
  *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x4000000;
  *(volatile uint *)(fio + 0x3c) = *(volatile uint *)(fio + 0x3c) | 0x2000000;
  Delay(1);
  disp_cmd(0xc0);
  disp_cmd(0x3f);                          /* DISPLAY ON */
  Delay(1);
  fio = DAT_00000b64;
  *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x4000000;
  *(volatile uint *)(fio + 0x38) = *(volatile uint *)(fio + 0x38) | 0x2000000;
  Delay(1);
  disp_cmd(0xc0);
  disp_cmd(0x3f);
  Delay(1);
  disp_clear();
  return;
}

/* ==================== 字符渲染 ==================== */

/* 菜单扩展 16x16 宋体点阵；SimSun 16px，列优先，上下两页。 */
static const uint8_t menu_gbk_glyphs[11][32] = {
  {0x00,0x08,0x08,0x89,0xca,0x28,0x98,0x00,0x00,0xff,0x20,0x40,0x80,0x00,0x00,0x00,0x00,0x02,0x01,0x00,0xff,0x01,0x06,0x00,0x00,0xff,0x00,0x00,0x00,0x03,0x00,0x00}, /* 补 */
  {0x00,0x80,0x60,0xf8,0x47,0x30,0x12,0x94,0x90,0x9f,0x90,0x94,0x12,0x50,0x30,0x00,0x01,0x00,0x00,0xff,0x00,0x44,0xe4,0x54,0x4c,0x44,0x44,0x54,0x64,0xc4,0x00,0x00}, /* 偿 */
  {0x02,0x02,0xe2,0x22,0x22,0xf2,0x2e,0x22,0x22,0xe2,0x22,0x22,0xe2,0x02,0x02,0x00,0x00,0x00,0xff,0x40,0x40,0x7f,0x49,0x49,0x49,0x7f,0x40,0x40,0xff,0x00,0x00,0x00}, /* 面 */
  {0x40,0x40,0x42,0xcc,0x00,0x20,0x22,0xe2,0x22,0x22,0xe2,0x22,0x22,0x20,0x00,0x00,0x00,0x80,0x40,0x3f,0x40,0xa0,0x98,0x87,0x80,0x80,0x9f,0xa0,0xa0,0xbc,0x80,0x00}, /* 远 */
  {0x00,0x00,0xfe,0x02,0x12,0x92,0x92,0x92,0x92,0x92,0x92,0x12,0x02,0xfe,0x00,0x00,0x00,0x00,0xff,0x00,0x00,0x1f,0x08,0x08,0x08,0x08,0x1f,0x40,0x80,0x7f,0x00,0x00}, /* 同 */
  {0x40,0x40,0x40,0x7c,0x40,0x40,0x40,0xff,0x44,0x44,0x44,0x44,0x44,0x40,0x40,0x00,0x80,0x90,0x88,0x46,0x40,0x40,0x20,0x2f,0x10,0x10,0x08,0x04,0x02,0x00,0x00,0x00}, /* 步 */
  {0xfc,0x24,0x24,0xfc,0x80,0x62,0xaa,0x32,0x22,0x26,0x29,0x21,0xb1,0x2d,0x60,0x00,0x3f,0x11,0x11,0x3f,0x88,0x44,0x2b,0x12,0x0e,0x00,0x1a,0x12,0xff,0x12,0x12,0x00}, /* 瞬 */
  {0x20,0x10,0xec,0x27,0xf4,0x2c,0xe0,0x00,0x22,0x92,0x0e,0xd2,0x22,0x1e,0x00,0x00,0x80,0x60,0x1f,0x09,0x3f,0x89,0xff,0x00,0x0a,0x09,0x09,0xff,0x09,0x09,0x08,0x00}, /* 解 */
  {0x20,0x20,0x20,0xff,0x20,0x20,0x20,0x10,0x4c,0x8b,0x08,0x08,0x08,0xf8,0x00,0x00,0x10,0x30,0x10,0x0f,0x08,0x08,0x00,0x10,0x10,0x09,0x44,0x82,0x40,0x3f,0x00,0x00}, /* 均 */
  {0x40,0x40,0x42,0xcc,0x00,0x50,0x4e,0xc8,0x48,0x7f,0xc8,0x48,0x48,0x40,0x00,0x00,0x00,0x40,0x20,0x1f,0x20,0x50,0x4c,0x43,0x40,0x40,0x4f,0x50,0x50,0x5c,0x40,0x00}, /* 选 */
  {0x10,0x10,0x10,0xff,0x10,0x10,0x40,0x48,0x48,0x48,0x7f,0x48,0xc8,0x48,0x40,0x00,0x04,0x44,0x82,0x7f,0x01,0x00,0x02,0x02,0x0a,0x12,0x42,0x82,0x7f,0x02,0x02,0x00}, /* 持 */
};


/* 扩展 8×8 字形：X 与 O —— 原厂字库仅 36 字符（map @0x1546 无 X/O），产品信息
 * "厂商:XIANPOWER" 的 X/O 查表未命中会渲染空白（原厂串 SINEP0WER 用数字 0 因此无感）。
 * 本表为对本固件的有意扩展：与原字库同格式（每字 0x10 字节 = 8 列 × 2 页，
 * 列高字节 bit7=行首），disp_render_char8 对 X 提前匹配。
 * 字形风格与原字库一致：字符使用 col0-6、有效像素位于行3-13、笔画 1px。
 * 'O' 直接复用原字库数字 '0'（原厂 SINEP0WER 即用 0 代替 O）。
 * 'X' 的两条斜线在行8、col3 真实相交；上下页只是 LCD 的 8 行分页，不是字形
 * 中间留白。此前把行5-9 留空会把 X 画成菱形，已按原字库 N/A/V 的实际行高修正。
 * 注意：这是对原 BIN 的**有意定制偏离**（原 BIN 渲染 X/O 为空白），A/B 快照区
 * 无差异，仅"渲染 X/O 字符"的 GPIO 写迹与 OLD 不同（OLD 不写）。 */
static const unsigned char ext_char8_x[0x10] = {
    /* 'X' 上页（行3-7，两斜线收敛） */ 0x08,0x30,0xC0,0x00,0xC0,0x30,0x08,0x00,
    /* 'X' 下页（行8中心相交，行9-13发散） */ 0x20,0x18,0x06,0x01,0x06,0x18,0x20,0x00,
};

/* 英文界面补充字形：原厂紧凑 ASCII 字库缺少 / G J K L Q Y；O 复用数字 0，
 * X 使用上面的专用点阵。点阵格式与原字库一致（8 列 × 2 页，每字 0x10 字节）。 */
static const unsigned char ext_char8_map[] = "/GJKLQY";
static const unsigned char ext_char8_font[][0x10] = {
  {0x00,0x00,0x00,0x80,0x60,0x10,0x08,0x00,0x00,0x0c,0x03,0x00,0x00,0x00,0x00,0x00}, /* / */
  {0xf0,0x18,0x08,0x08,0x18,0x10,0x00,0x00,0x1f,0x30,0x20,0x21,0x31,0x1f,0x00,0x00}, /* G */
  {0x00,0x08,0x08,0xf8,0x08,0x08,0x00,0x00,0x18,0x20,0x20,0x1f,0x00,0x00,0x00,0x00}, /* J */
  {0xf8,0xc0,0x20,0x30,0x18,0x08,0x00,0x00,0x3f,0x20,0x01,0x02,0x2c,0x30,0x20,0x00}, /* K */
  {0xf8,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3f,0x20,0x20,0x20,0x20,0x30,0x00,0x00}, /* L */
  {0xf0,0x18,0x08,0x08,0x18,0xf0,0x00,0x00,0x1f,0x30,0x20,0x24,0x18,0x3f,0x20,0x00}, /* Q */
  {0x08,0x18,0x60,0x80,0x68,0x18,0x08,0x00,0x00,0x00,0x20,0x3f,0x20,0x00,0x00,0x00}, /* Y */
};

/* 语言选择页新增汉字：语 言 择 文；选 已在 menu_gbk_glyphs 内。 */
static const uint16_t language_gbk_codes[] = {0xd3ef,0xd1d4,0xd4f1,0xcec4};
static const uint8_t language_gbk_glyphs[][0x20] = {
  {0x42,0xcc,0x00,0x00,0x82,0x92,0x92,0xf2,0x9e,0x92,0x92,0xf2,0x82,0x80,0x00,0x00,0x00,0x7f,0x20,0x10,0x00,0xfc,0x44,0x44,0x44,0x44,0x44,0xfc,0x00,0x00,0x00,0x00}, /* 语 */
  {0x04,0x24,0x24,0x24,0x24,0x25,0x26,0x24,0x24,0x24,0x24,0x24,0x04,0x04,0x00,0x00,0x00,0xf9,0x49,0x49,0x49,0x49,0x49,0x49,0x49,0x49,0x49,0xf9,0x00,0x00,0x00,0x00}, /* 言 */
  {0x10,0xff,0x10,0x00,0x82,0x86,0x4a,0x52,0xa2,0x52,0x4a,0x86,0x80,0x80,0x00,0x00,0x82,0x7f,0x01,0x00,0x10,0x12,0x12,0x12,0xff,0x12,0x12,0x12,0x10,0x00,0x00,0x00}, /* 择 */
  {0x08,0x08,0x38,0xc8,0x08,0x09,0x0e,0x08,0x08,0xc8,0x38,0x08,0x08,0x08,0x00,0x00,0x80,0x40,0x40,0x20,0x11,0x0a,0x04,0x0a,0x11,0x20,0x40,0x40,0x80,0x80,0x00,0x00}, /* 文 */
};

/* α 等比例采样 Times New Roman 原字形（30×31），上下占满16行。
 * α 占两列，下标 min/max 各占两列：总宽仍为4列，值列/单位列不移动。
 * 所有扩展点阵与原 X/O 扩展集中在本字符资源区。 */
static const uint8_t menu_ascii_codes[] = {0x6d,0x69,0x6e,0x61,0x78,0x80,0x81,0x82,0x83,0x84,0x85};
static const uint8_t menu_ascii_glyphs[11][16] = {
  {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x7c,0x08,0x7c,0x08,0x7c,0x00,0x00,0x00}, /* m */
  {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x50,0x74,0x40,0x00,0x00,0x00,0x00}, /* i */
  {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x78,0x08,0x08,0x08,0x70,0x00,0x00,0x00}, /* n */
  {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x20,0x54,0x54,0x54,0x78,0x00,0x00,0x00}, /* a */
  {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x48,0x30,0x00,0x30,0x48,0x00,0x00,0x00}, /* x */
  {0xe0,0xf8,0xfc,0x1e,0x03,0x01,0x01,0x02,0x07,0x1f,0x7f,0x70,0xc0,0x80,0x80,0xc0}, /* alpha left */
  {0x06,0x38,0xf0,0xfe,0x7e,0x02,0x00,0x00,0x70,0x3e,0x1f,0x3f,0xe0,0xc0,0x60,0x00}, /* alpha right */
  {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x7c,0x08,0x7c,0x08,0x7c,0x00,0x50,0x74}, /* min left */
  {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x40,0x00,0x78,0x08,0x08,0x08,0x70,0x00}, /* min right */
  {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x7c,0x08,0x7c,0x08,0x7c,0x20,0x54,0x54}, /* max left */
  {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x54,0x78,0x48,0x30,0x00,0x30,0x48,0x00}, /* max right */
};

/* 0x00000AF4（OLD 入口；NEW 0xB50）—— 渲染 8×8 ASCII 字符
 *   查表 0x10001546（DAT_00000b68 指向，0x24 个 8×8 字符映射表）→ 字形表
 *   0x10001306（DAT_00000f70 指向，每字 0x10 字节）
 *   X 匹配扩展字形表（见 ext_char8_x）；O 复用原字库数字 0；其余查原字库。
 *   col<8 → 上半屏（CS1），否则下半屏（CS2，col-8）
 *   row=行，col=列×8+0x40 地址 */
void disp_render_char8(uint ch,char row,uint col,undefined4 invert)
{
  int fio;
  uint bit_i;
  uint tbl_idx;
  uint32_t gbase;

  fio = DAT_00000b64;
  tbl_idx = 0;
  if (ch == 0x4f) {                  /* 'O'：直接复用原字库索引0的数字'0' */
    tbl_idx = 0;
    gbase = DAT_00000f70;
  }
  else if (ch == 0x58) {             /* 'X'：原厂字库无 X，走扩展字形表 */
    tbl_idx = 0;
    gbase = (uint32_t)ext_char8_x;
  }
  else if (ch == 0x6d || ch == 0x69 || ch == 0x6e || ch == 0x61 || ch == 0x78 || (ch >= 0x80 && ch <= 0x85)) {
    while (menu_ascii_codes[tbl_idx] != ch) tbl_idx++;
    gbase = (uint32_t)menu_ascii_glyphs;
  }
  else {
    for (tbl_idx = 0; tbl_idx < sizeof(ext_char8_map) - 1U; ++tbl_idx) {
      if (ext_char8_map[tbl_idx] == ch) {
        gbase = (uint32_t)ext_char8_font;
        goto glyph8_found;
      }
    }
    tbl_idx = 0;
    while( true ) {
      if (0x23 < tbl_idx) {
        return;
      }
      if (*(volatile byte *)(DAT_00000b68 + tbl_idx) == ch) break;
      tbl_idx = tbl_idx + 1 & 0xff;
    }
    gbase = DAT_00000f70;
  }
glyph8_found:
  if ((int)col < 8) {
    *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x4000000;
    *(volatile uint *)(fio + 0x38) = *(volatile uint *)(fio + 0x38) | 0x2000000;
  }
  else {
    *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x4000000;
    *(volatile uint *)(fio + 0x3c) = *(volatile uint *)(fio + 0x3c) | 0x2000000;
    col = col - 8 & 0xff;
  }
  Delay(10);
  disp_cmd(0xc0);
  disp_cmd(row * '\x02' + -0x48);      /* 页 = 行×2 - 0x48 */
  for (bit_i = 0; bit_i < 8; bit_i = bit_i + 1 & 0xff) {
    disp_cmd(col * 8 + 0x40 + bit_i & 0xff);   /* 列地址 */
    disp_data(*(volatile undefined1 *)(gbase + tbl_idx * 0x10 + bit_i),invert);
  }
  disp_cmd(row * '\x02' + -0x47);      /* 下一行 */
  for (bit_i = 0; bit_i < 8; bit_i = bit_i + 1 & 0xff) {
    disp_cmd(col * 8 + 0x40 + bit_i & 0xff);
    disp_data(*(volatile undefined1 *)(gbase + tbl_idx * 0x10 + bit_i + 8),invert);
  }
  return;
}

/* Odd half-width columns can straddle the two 64-pixel LCD controllers. */
static void disp_render_char16_odd(uint32_t gbase,uint32_t tbl_idx,
                                   char row,int col,undefined4 invert)
{
  int fio;
  uint32_t page;
  uint32_t bit_i;
  uint32_t pixel_col;
  uint32_t chip;
  uint32_t active_chip;

  fio = DAT_00000f78;
  for (page = 0; page < 2; ++page) {
    active_chip = 2;
    for (bit_i = 0; bit_i < 0x10; ++bit_i) {
      pixel_col = ((uint32_t)col * 8U) + bit_i;
      chip = (pixel_col < 0x40U) ? 0U : 1U;
      if (chip != active_chip) {
        if (chip == 0U) {
          *(volatile uint *)(DAT_00000b64 + 0x3c) = *(volatile uint *)(DAT_00000b64 + 0x3c) | 0x4000000;
          *(volatile uint *)(fio + 0x38) = *(volatile uint *)(fio + 0x38) | 0x2000000;
        }
        else {
          *(volatile uint *)(DAT_00000b64 + 0x38) = *(volatile uint *)(DAT_00000b64 + 0x38) | 0x4000000;
          *(volatile uint *)(fio + 0x3c) = *(volatile uint *)(fio + 0x3c) | 0x2000000;
        }
        Delay(10);
        disp_cmd(0xc0);
        disp_cmd(row * 2 + -0x48 + page);
        active_chip = chip;
      }
      disp_cmd((pixel_col & 0x3fU) + 0x40U);
      disp_data(*(volatile undefined1 *)(gbase + tbl_idx * 0x20U +
                                        page * 0x10U + bit_i), invert);
    }
  }
}

/* 0x00000C3A —— 渲染 16×16 汉字（GB 双字节）
 *   查表 0x10000FC4（0x8F 个汉字，每字 2 字节码）→ 字形 0x10000FCC（每字 0x20 字节）
 *   行占 2 页（上半字 + 下半字） */
static void disp_render_char16_at(uint gb_hi,uint gb_lo,char row,int col,
                                  undefined4 invert,bool exact_column)
{
  int fio;
  uint col2;
  uint32_t gbase = DAT_00000f7c;
  uint bit_i;
  uint tbl_idx;

  fio = DAT_00000f78;
  tbl_idx = 0;
  col2 = (col - (col >> 0x1f) & 0x1ffU) >> 1;
  static const uint16_t menu_gbk_codes[] = {0xb2b9,0xb3a5,0xc3e6,0xd4b6,0xcdac,0xb2bd,0xcbb2,0xbde2,0xbef9,0xd1a1,0xb3d6};
  uint32_t code = (gb_hi << 8) | gb_lo;
  uint32_t ext_index;
  for (ext_index = 0; ext_index < 11; ext_index++) {
    if (menu_gbk_codes[ext_index] == code) break;
  }
  if (ext_index < 11) {
    tbl_idx = ext_index;
    gbase = (uint32_t)menu_gbk_glyphs;
  }
  else {
    for (ext_index = 0; ext_index < sizeof(language_gbk_codes) / sizeof(language_gbk_codes[0]); ext_index++) {
      if (language_gbk_codes[ext_index] == code) break;
    }
    if (ext_index < sizeof(language_gbk_codes) / sizeof(language_gbk_codes[0])) {
      tbl_idx = ext_index;
      gbase = (uint32_t)language_gbk_glyphs;
    }
    else while( true ) {
      if (0x8e < tbl_idx) {
        return;
      }
      if ((*(volatile byte *)(DAT_00000f74 + tbl_idx * 2) == gb_hi) &&
         (*(volatile byte *)(DAT_00000f74 + tbl_idx * 2 + 1) == gb_lo)) break;
      tbl_idx = tbl_idx + 1 & 0xff;
    }
  }
  if (exact_column && (col & 1) != 0) {
    disp_render_char16_odd(gbase, tbl_idx, row, col, invert);
    return;
  }
  if (col2 < 4) {
    *(volatile uint *)(DAT_00000f78 + 0x3c) = *(volatile uint *)(DAT_00000f78 + 0x3c) | 0x4000000;
    *(volatile uint *)(fio + 0x38) = *(volatile uint *)(fio + 0x38) | 0x2000000;
  }
  else {
    *(volatile uint *)(DAT_00000f78 + 0x38) = *(volatile uint *)(DAT_00000f78 + 0x38) | 0x4000000;
    *(volatile uint *)(fio + 0x3c) = *(volatile uint *)(fio + 0x3c) | 0x2000000;
    col2 = col2 - 4 & 0xff;
  }
  Delay(10);
  disp_cmd(0xc0);
  disp_cmd(row * '\x02' + -0x48);
  for (bit_i = 0; bit_i < 0x10; bit_i = bit_i + 1 & 0xff) {
    disp_cmd(col2 * 0x10 + 0x40 + bit_i & 0xff);
    disp_data(*(volatile undefined1 *)(gbase + tbl_idx * 0x20 + bit_i),invert);
  }
  disp_cmd(row * '\x02' + -0x47);
  for (bit_i = 0; bit_i < 0x10; bit_i = bit_i + 1 & 0xff) {
    disp_cmd(col2 * 0x10 + 0x40 + bit_i & 0xff);
    disp_data(*(volatile undefined1 *)(gbase + tbl_idx * 0x20 + bit_i + 0x10),invert);
  }
  return;
}

void disp_render_char16(uint gb_hi,uint gb_lo,char row,int col,undefined4 invert)
{
  disp_render_char16_at(gb_hi, gb_lo, row, col, invert, false);
}

/* 0x00000D3C —— 字符串渲染：逐字符，<0xA1 走 8×8 半角，>=0xA1 走 16×16 全角（双字节）
 * W7a：反编译把 str_addr 直传**原固件 flash 字符串地址**（如 0x47dc），GCC 重链接后该
 *   地址是指令字节。此处经 strpool_map 把 flash 地址映射到内嵌 GBK blob 偏移；未命中
 *   （RAM/外设地址）原样返回。见 src/strpool.c。 */
extern uint32_t strpool_map(uint32_t addr);
void disp_string(int str_addr,undefined4 row,uint col,undefined4 invert)
{
  uint i;
  /* Only the new menu item needs odd-column GBK placement. */
  bool exact_column = (uint32_t)str_addr == UI_TEXT_MENU_LANGUAGE;
  undefined4 invert_tmp;   /* Ghidra 死存储伪影：仅赋值未读，保留（invert 实参直接下发） */

  str_addr = (int)strpool_map((uint32_t)str_addr);
  invert_tmp = invert;     /* 死存储，无逻辑影响 */
  for (i = 0; (i < 0x10 && (*(volatile char *)(str_addr + i) != '\0')); i = i + 1 & 0xff)
  {
    /* GBK α=A6 C1；全高字形与紧凑下标总宽保持4个半角列。 */
    if (*(volatile uint8_t *)(str_addr + i) == 0xa6 &&
        *(volatile uint8_t *)(str_addr + i + 1) == 0xc1) {
      disp_render_char8(0x80,row,col,invert);
      disp_render_char8(0x81,row,col + 1,invert);
      col = col + 2;
      i = i + 1;
      /* 已授权菜单中的 min/max 紧凑下标，3个字母共占16像素。 */
      if (*(volatile uint8_t *)(str_addr + i + 1) == 'm' &&
          ((*(volatile uint8_t *)(str_addr + i + 2) == 'i' &&
            *(volatile uint8_t *)(str_addr + i + 3) == 'n') ||
           (*(volatile uint8_t *)(str_addr + i + 2) == 'a' &&
            *(volatile uint8_t *)(str_addr + i + 3) == 'x'))) {
        uint32_t base = *(volatile uint8_t *)(str_addr + i + 2) == 'i' ? 0x82 : 0x84;
        disp_render_char8(base,row,col,invert);
        disp_render_char8(base + 1,row,col + 1,invert);
        col = col + 2;
        i = i + 3;
      }
    }
    else if (*(volatile byte *)(str_addr + i) < 0xa1) {
      disp_render_char8(*(volatile undefined1 *)(str_addr + i),row,col,invert);
      col = col + 1;
    }
    else {
      invert_tmp = invert;
      disp_render_char16_at(*(volatile undefined1 *)(str_addr + i),
                            *(volatile undefined1 *)(str_addr + i + 1),
                            row, col, invert, exact_column);
      col = col + 2;
      i = i + 1 & 0xff;
    }
    col = col & 0xff;
  }
  return;
}

/* ==================== 数字/数值格式化 ==================== */

/* 0x00000D94 —— 单个数字 0..9 渲染 */
void disp_digit(undefined4 digit,undefined4 row,undefined4 col,undefined4 invert)
{
  switch(digit) {
  case 0:
    disp_render_char8(0x30,row,col,invert);
    break;
  case 1:
    disp_render_char8(0x31,row,col,invert);
    break;
  case 2:
    disp_render_char8(0x32,row,col,invert);
    break;
  case 3:
    disp_render_char8(0x33,row,col,invert);
    break;
  case 4:
    disp_render_char8(0x34,row,col,invert);
    break;
  case 5:
    disp_render_char8(0x35,row,col,invert);
    break;
  case 6:
    disp_render_char8(0x36,row,col,invert);
    break;
  case 7:
    disp_render_char8(0x37,row,col,invert);
    break;
  case 8:
    disp_render_char8(0x38,row,col,invert);
    break;
  case 9:
    disp_render_char8(0x39,row,col,invert);
  }
  return;
}

/* 0x00000E42 —— 3 位数字（前置空格补齐） */
void disp_number3(int val,undefined4 row,int col,undefined4 invert)
{
  if (val < 100) {
    disp_render_char8(0x20,row,col,invert);
  }
  else {
    disp_digit(val / 100 & 0xff,row,col,invert);
  }
  if (val < 10) {
    disp_render_char8(0x20,row,col + 1U & 0xff,invert);
  }
  else {
    disp_digit((val / 10) % 10 & 0xff,row,col + 1U & 0xff,invert);
  }
  disp_digit(val % 10 & 0xff,row,col + 2U & 0xff,invert);
  if (col == 0xb && ui_language_get() == UI_LANGUAGE_ENGLISH) {
    disp_render_char8(0x20,row,0xe,invert);
  }
  return;
}

/* 0x00000ED0 —— 4 位数字（前置空格补齐） */
void disp_uint4(uint val,undefined4 row,int col,undefined4 invert)
{
  if (val < 1000) {
    disp_render_char8(0x20,row,col,invert);
  }
  else {
    disp_digit(val / 1000 & 0xff,row,col,invert);
  }
  if (val < 100) {
    disp_render_char8(0x20,row,col + 1U & 0xff,invert);
  }
  else {
    disp_digit((val / 100) % 10,row,col + 1U & 0xff,invert);
  }
  if (val < 10) {
    disp_render_char8(0x20,row,col + 2U & 0xff,invert);
  }
  else {
    disp_digit((val / 10) % 10,row,col + 2U & 0xff,invert);
  }
  disp_digit(val % 10,row,col + 3U & 0xff,invert);
  return;
}

/* 0x00000F8C —— 5 位数字 */
void disp_uint5(uint val,undefined4 row,int col,undefined4 invert)
{
  if (val < 10000) {
    disp_render_char8(0x20,row,col,invert);
  }
  else {
    disp_digit(val / 10000 & 0xff,row,col,invert);
  }
  if (val < 1000) {
    disp_render_char8(0x20,row,col + 1U & 0xff,invert);
  }
  else {
    disp_digit((val / 1000) % 10,row,col + 1U & 0xff,invert);
  }
  if (val < 100) {
    disp_render_char8(0x20,row,col + 2U & 0xff,invert);
  }
  else {
    disp_digit((val / 100) % 10,row,col + 2U & 0xff,invert);
  }
  if (val < 10) {
    disp_render_char8(0x20,row,col + 3U & 0xff,invert);
  }
  else {
    disp_digit((val / 10) % 10,row,col + 3U & 0xff,invert);
  }
  disp_digit(val % 10,row,col + 4U & 0xff,invert);
  return;
}

/* 0x00001092 —— 6 位数字（DAT_0000149C=最大位权除数） */
void disp_number(uint val,undefined4 row,int col,undefined4 invert)
{
  if (DAT_0000144c - 1 < val) {
    disp_digit(val / DAT_0000144c & 0xff,row,col,invert);
  }
  else {
    disp_render_char8(0x20,row,col,invert);
  }
  if (val < 10000) {
    disp_render_char8(0x20,row,col + 1U & 0xff,invert);
  }
  else {
    disp_digit((val / 10000) % 10,row,col + 1U & 0xff,invert);
  }
  if (val < 1000) {
    disp_render_char8(0x20,row,col + 2U & 0xff,invert);
  }
  else {
    disp_digit((val / 1000) % 10,row,col + 2U & 0xff,invert);
  }
  if (val < 100) {
    disp_render_char8(0x20,row,col + 3U & 0xff,invert);
  }
  else {
    disp_digit((val / 100) % 10,row,col + 3U & 0xff,invert);
  }
  if (val < 10) {
    disp_render_char8(0x20,row,col + 4U & 0xff,invert);
  }
  else {
    disp_digit((val / 10) % 10,row,col + 4U & 0xff,invert);
  }
  disp_digit(val % 10,row,col + 5U & 0xff,invert);
  return;
}

/* 0x000011BC —— 有符号角度显示（±XX，主从偏移 100±60°）
 *   angle<100 → '-' + (100-angle)；angle>=100 → '+'（0 时不显示符号）+ (angle-100) */
void disp_signed_angle(int angle,undefined4 row,int col,undefined4 invert)
{
  uint mag;

  if (angle < 100) {
    disp_render_char8(0x2d,row,col,invert);   /* '-' */
    mag = 100U - angle & 0xff;
    if (mag < 10) {
      disp_render_char8(0x20,row,col + 1U & 0xff,invert);
    }
    else {
      disp_digit((mag / 10) % 10,row,col + 1U & 0xff,invert);
    }
    disp_digit(mag % 10,row,col + 2U & 0xff,invert);
  }
  else {
    mag = angle - 100U & 0xff;
    if (mag == 0) {
      disp_render_char8(0x20,row,col,invert);
    }
    else {
      disp_render_char8(0x2b,row,col,invert);   /* '+' */
    }
    if (mag < 10) {
      disp_render_char8(0x20,row,col + 1U & 0xff,invert);
    }
    else {
      disp_digit((mag / 10) % 10,row,col + 1U & 0xff,invert);
    }
    disp_digit(mag % 10,row,col + 2U & 0xff,invert);
  }
  if (col == 0xb && ui_language_get() == UI_LANGUAGE_ENGLISH) {
    disp_render_char8(0x20,row,0xe,invert);
  }
  return;
}

/* 0x000012B0 —— 偏移量显示（中心 0x148=328，±显示；用于恢复出厂屏的偏移值） */
void disp_offset(uint offset,undefined4 row,int col,undefined4 invert)
{
  if (offset < 0x148) {
    disp_render_char8(0x2b,row,col,invert);   /* '+' */
    offset = 0x148 - offset;
    if (offset < 100) {
      disp_render_char8(0x20,row,col + 1U & 0xff,invert);
    }
    else {
      disp_digit(offset / 100 & 0xff,row,col + 1U & 0xff,invert);
    }
    if (offset < 10) {
      disp_render_char8(0x20,row,col + 2U & 0xff,invert);
    }
    else {
      disp_digit((offset / 10) % 10,row,col + 2U & 0xff,invert);
    }
    disp_digit(offset % 10,row,col + 3U & 0xff,invert);
  }
  else {
    offset = offset - 0x148;
    if (offset == 0) {
      disp_render_char8(0x20,row,col,invert);
    }
    else {
      disp_render_char8(0x2d,row,col,invert);   /* '-' */
    }
    if (offset < 100) {
      disp_render_char8(0x20,row,col + 1U & 0xff,invert);
    }
    else {
      disp_digit(offset / 100 & 0xff,row,col + 1U & 0xff,invert);
    }
    if (offset < 10) {
      disp_render_char8(0x20,row,col + 2U & 0xff,invert);
    }
    else {
      disp_digit((offset / 10) % 10,row,col + 2U & 0xff,invert);
    }
    disp_digit(offset % 10,row,col + 3U & 0xff,invert);
  }
  return;
}

/* 0x000013E8 —— 2 位数字 */
void disp_uint2(uint val,undefined4 row,int col,undefined4 invert)
{
  if (val < 10) {
    disp_render_char8(0x20,row,col,invert);
  }
  else {
    disp_digit(val / 10 & 0xff,row,col,invert);
  }
  disp_digit(val % 10,row,col + 1U & 0xff,invert);
  return;
}

/* 0x0000143C —— 固定 1 位小数（4 位整数 + '.' + 1 位小数），如 XX.X */
void disp_fixed_1dec(uint val,undefined4 row,int col,undefined4 invert)
{
  if (val < 1000) {
    disp_render_char8(0x20,row,col,invert);
  }
  else {
    disp_digit(val / 1000 & 0xff,row,col,invert);
  }
  if (val < 100) {
    disp_render_char8(0x20,row,col + 1U & 0xff,invert);
  }
  else {
    disp_digit((val / 100) % 10,row,col + 1U & 0xff,invert);
  }
  disp_digit((val / 10) % 10,row,col + 2U & 0xff,invert);
  disp_render_char8(0x2e,row,col + 3U & 0xff,invert);   /* '.' */
  disp_digit(val % 10,row,col + 4U & 0xff,invert);
  return;
}

/* 0x000014F6 —— 1 位小数（2 位整数 + '.' + 1 位小数） */
void disp_decimal1(uint val,undefined4 row,int col,undefined4 invert)
{
  if (val < 100) {
    disp_render_char8(0x20,row,col,invert);
  }
  else {
    disp_digit(val / 100 & 0xff,row,col,invert);
  }
  disp_digit((val / 10) % 10,row,col + 1U & 0xff,invert);
  disp_render_char8(0x2e,row,col + 2U & 0xff,invert);   /* '.' */
  disp_digit(val % 10,row,col + 3U & 0xff,invert);
  return;
}

/* ==================== 整屏渲染 ==================== */

/* 0x000040B0 —— 开机运行画面（4 行运行参数与状态）
 *   右上角显示参数值（sel=0x1000164D 选 menu_param_2/adc_conv_ch3/0x100015D8）；
 *   底部运行状态/子状态文字。12p 等价 6p 0x427C，地址平移、cfg_word/gain_sel 读宽 ldrb。 */
void disp_splash_screen(void)
{
  volatile uint8_t *sel = (volatile uint8_t *)0x1000164D;    /* 显示参数选择（6p 0x10001655） */
  volatile uint32_t *p3  = (volatile uint32_t *)0x100015D8;  /* 第 3 参数值（6p 0x100015D8） */

  disp_string((int)0x42c8,0,0,0);
  disp_string((int)0x42dc,1,0,0);
  disp_string((int)0x42f0,2,0,0);
  disp_string((int)0x4304,3,0,0);
  if (*sel == '\0') {
    disp_fixed_1dec(*menu_param_2,0,9,0);   /* 0x10001768，bl 0x13EC（6p 0x143C） */
  }
  if (*sel == '\x01') {
    disp_fixed_1dec(*adc_conv_ch3,0,9,0);   /* 0x100015A8 */
  }
  if (*sel == '\x02') {
    disp_fixed_1dec(*p3,0,9,0);             /* 0x100015D8 */
  }
  disp_uint4(*adc_conv_ch5,1,9,0);          /* bl 0xE80（6p 0xED0） */
  disp_uint4(*adc_conv_ch4,2,9,0);
  if (*out_param != 0) {                    /* 0x1000161C */
    disp_string((int)0x4334,3,10,0);
  }
  else {
    if (*(volatile uint8_t *)cfg_word == '\0') {   /* 0x10001620 读宽 ldrb */
      disp_string((int)0x4340,3,10,0);
    }
    if (*(volatile uint8_t *)cfg_word == '\x01') {
      disp_string((int)0x4348,3,10,0);
    }
  }
  if (*(volatile uint8_t *)gain_sel == '\0') {     /* 0x1000162C 读宽 ldrb */
    disp_string((int)0x4354,3,0,0);
  }
  if (*(volatile uint8_t *)gain_sel == '\x01') {
    disp_string((int)0x435c,3,0,0);
  }
  if (*(volatile uint8_t *)gain_sel == '\x02') {
    disp_string((int)0x4364,3,0,0);
  }
  return;
}

/* 0x000041B4 —— 基本参数主菜单（4 行菜单项；0x448A 非函数起点）
 *   4 行串 = ADR 计算的实际 flash 地址 0x436C/0x437C/0x438C/0x439C：
 *   "1.通信参数设置" / "2.保存参数设置" / "3.诊断参数设置" / "4.恢复出厂参数"
 *   （2026-08-31 修正：原实现误用 literal pool 指针 0x4814/0x4824/0x4834/0x4844 作串地址） */
void disp_screen_static(void)
{
  disp_clear();
  disp_string((int)0x436c,0,0,1);
  disp_string((int)0x437c,1,0,0);
  disp_string((int)0x438c,2,0,0);
  disp_string((int)0x439c,3,0,0);
  return;
}

/* 0x000041EC —— 标定屏：4 行标定值 + 光标行高亮（ADC 标定除数显示；与相位校准相关）
 *   0x10001725=光标行（6p 0x10001745）；0x10001690/0x10001698/0x100016A0/0x100016A8
 *   =4 个标定值（6p 0x10001698/A0/A8/B0） */
void disp_screen_calib(void)
{
  volatile uint8_t *cur = (volatile uint8_t *)0x10001725;   /* 光标行（6p 0x10001745） */
  volatile uint32_t *v1  = (volatile uint32_t *)0x10001690;
  volatile uint32_t *v2  = (volatile uint32_t *)0x10001698;
  volatile uint32_t *v3  = (volatile uint32_t *)0x100016A0;
  volatile uint32_t *v4  = (volatile uint32_t *)0x100016A8;

  disp_string((int)0x43ac,0,0,0);
  disp_string((int)0x43c0,1,0,0);
  disp_string((int)0x43d4,2,0,0);
  disp_string((int)0x43e8,3,0,0);
  if (*cur == '\0') {
    disp_uint4(*v1,0,0xb,1);   /* 反汇编 0x4224/0x4234 核：if 分支 r3=1、else r3=0 */
  }
  else {
    disp_uint4(*v1,0,0xb,0);
  }
  if (*cur == '\x01') {
    disp_uint4(*v2,1,0xb,1);
  }
  else {
    disp_uint4(*v2,1,0xb,0);
  }
  if (*cur == '\x02') {
    disp_uint4(*v3,2,0xb,1);
  }
  else {
    disp_uint4(*v3,2,0xb,0);
  }
  if (*cur == '\x03') {
    disp_uint4(*v4,3,0xb,1);
  }
  else {
    disp_uint4(*v4,3,0xb,0);
  }
  return;
}
