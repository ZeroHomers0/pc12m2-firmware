/* lpc1765.ld — LPC1765 链接脚本
 *
 * 内存布局：
 *   FLASH : 0x0, 256K（向量表、代码、只读数据与 SRAM 镜像的加载地址）
 *   SRAM0 : 0x10000000, 32K
 *           0x10000000-0x10002110 为初始化数据镜像（fw_image，运行时拷贝）
 *           0x10002110-0x100029A0 为固定地址状态与 .bss 区，栈顶 _estack=0x100029A0
 *   SRAM1 : 0x2007C000, 16K（编译期全局变量与运行时辅助数据）
 * ========================================================================== */
ENTRY(Reset_Handler)

MEMORY
{
  FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 256K
  SRAM0 (rwx) : ORIGIN = 0x10000000, LENGTH = 32K
  SRAM1 (rwx) : ORIGIN = 0x2007C000, LENGTH = 16K
}

_estack = 0x100029A0;

/* Cortex-M 函数向量含 Thumb bit，链接符号本身为偶地址，故补六个 +1。 */
_vector_checksum = 0 - (_estack + Reset_Handler + NMI_Handler + HardFault_Handler +
                        MemManage_Handler + BusFault_Handler + UsageFault_Handler + 6);

SECTIONS
{
  .isr_vector :
  {
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } > FLASH

  /* LPC17xx 代码读保护（CRP）控制字：flash 偏移 0x2FC 的 32 位字。
   * 必须为 0xFFFFFFFF（无保护）。固定放在 0x2FC..0x2FF，让 .text 从 0x300
   * 开始，普通代码绕开该地址（否则指令字节会被 Boot ROM 误读为 CRP 值）。 */
  .crp 0x2FC :
  {
    KEEP(*(.crp))
  } > FLASH

  .text :
  {
    *(.text*)            /* 含 Reset_Handler */
    *(.rodata*)
    *(.glue_7)
    *(.glue_7t)
    . = ALIGN(4);
    _etext = .;
  } > FLASH

  /* SRAM0 初始化镜像：VMA 固定 0x10000000，LMA 在 Flash。 */
  . = 0x10000000;
  .fw_image :
  {
    _ram_image_vma_start = .;
    KEEP(*(.fw_image_data))          /* data_image.s 的 .incbin */
    _ram_image_vma_end = .;
  } > SRAM0 AT > FLASH
  _ram_image_lma_start = LOADADDR(.fw_image);

  /* SRAM0 清零区：0x10002110-0x100029A0，由启动代码清零。
   * 注意：段内 "." 赋值是相对段起点的偏移，故 . = 0x890（=0x29A0-0x2110）；
   * 符号用 ABSOLUTE() 取绝对。 */
  . = ORIGIN(SRAM0) + 0x2110;
  .fw_bss (NOLOAD) :
  {
    _ram_bss_start = ABSOLUTE(.);
    . = 0x890;
    _ram_bss_end = ABSOLUTE(.);
  } > SRAM0

  /* 编译期全局数据（SRAM1）。 */
  .data :
  {
    _sdata = .;
    *(.data*)
    *(.data.*)
    . = ALIGN(4);
    _edata = .;
  } > SRAM1 AT > FLASH
  _sidata = LOADADDR(.data);

  .bss (NOLOAD) :
  {
    _sbss = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } > SRAM1
}
