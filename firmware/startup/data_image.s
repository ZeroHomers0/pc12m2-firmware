/* SRAM0 初始化数据镜像：编译期链接到 .fw_image 段（VMA=0x10000000），
 * 由启动代码在跳转 main() 前拷贝到 SRAM0，提供固定地址数据的初始值。 */
    .section .fw_image_data, "a", %progbits
    .global _ram_image_start
    .type   _ram_image_start, %object
_ram_image_start:
    .incbin "assets/sram_init_image.bin"
    .global _ram_image_end
    .type   _ram_image_end, %object
_ram_image_end:
    .size   _ram_image_start, . - _ram_image_start
    .end
