#!/usr/bin/env bash
# =============================================================================
# firmware/build.sh — 统一固件构建入口
# 用法：bash build.sh
# 产出：build/firmware.elf / firmware.hex / firmware.bin / firmware.map
# =============================================================================
set -e
cd "$(dirname "$0")"

# 工具链自动定位：约定版本优先 → 常见安装目录 → PATH
TC=""
TC_OLD="/c/Program Files (x86)/Arm GNU Toolchain arm-none-eabi/14.2 rel1/bin"
if [ -d "$TC_OLD" ]; then
  TC="$TC_OLD"
else
  for base in "/c/Program Files (x86)/Arm GNU Toolchain arm-none-eabi" \
              "/c/Program Files/Arm GNU Toolchain arm-none-eabi"; do
    if [ -d "$base" ]; then
      TC=$(find "$base" -maxdepth 2 -name bin -type d 2>/dev/null | sort -V | tail -1)
      [ -n "$TC" ] && break
    fi
  done
fi
if [ -z "$TC" ] && command -v arm-none-eabi-gcc >/dev/null 2>&1; then
  TC="$(dirname "$(command -v arm-none-eabi-gcc)")"
fi
if [ -z "$TC" ]; then
  echo "错误: 找不到 Arm GNU Toolchain（arm-none-eabi-gcc）。" >&2
  echo "       请按 docs/DEVELOPMENT.md 安装 Arm GNU Toolchain 14.2.Rel1。" >&2
  exit 1
fi
CC="$TC/arm-none-eabi-gcc"
OBJCOPY="$TC/arm-none-eabi-objcopy"
SIZE="$TC/arm-none-eabi-size"

read -r -a COMMON_FLAGS < compiler_flags.txt
CPU_FLAGS=()
for flag in "${COMMON_FLAGS[@]}"; do
  case "$flag" in
    -mcpu=*|-mthumb|-mfloat-abi=*) CPU_FLAGS+=("$flag") ;;
  esac
done

BUILD_DIR=build
rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR/obj"

echo "== 编译 =="
"$CC" "${COMMON_FLAGS[@]}" -c -o "$BUILD_DIR/obj/startup.o" startup/startup_lpc1765.s
"$CC" "${COMMON_FLAGS[@]}" -c -o "$BUILD_DIR/obj/data_image.o" startup/data_image.s
while IFS= read -r source; do
  obj="$BUILD_DIR/obj/${source%.c}.o"
  mkdir -p "$(dirname "$obj")"
  echo "  $source"
  "$CC" "${COMMON_FLAGS[@]}" -c -o "$obj" "$source"
done < <(find src generated -name '*.c' -print | sort)

echo "== 链接 =="
"$CC" "${CPU_FLAGS[@]}" -T linker/lpc1765.ld -nostdlib -o "$BUILD_DIR/firmware.elf" \
    $(find "$BUILD_DIR/obj" -name '*.o' -print | sort) \
    -lgcc -Wl,--gc-sections -Wl,-Map,"$BUILD_DIR/firmware.map"

echo "== 产物 =="
"$OBJCOPY" -O ihex "$BUILD_DIR/firmware.elf" "$BUILD_DIR/firmware.hex"
"$OBJCOPY" --gap-fill 0xFF -O binary \
    --only-section=.isr_vector --only-section=.crp --only-section=.text --only-section=.fw_image \
    "$BUILD_DIR/firmware.elf" "$BUILD_DIR/firmware.bin"
"$SIZE" "$BUILD_DIR/firmware.elf"
echo "OK: $BUILD_DIR/firmware.elf / firmware.hex / firmware.bin / firmware.map"
