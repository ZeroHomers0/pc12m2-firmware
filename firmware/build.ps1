<#
  firmware/build.ps1 — Windows PowerShell 构建入口
  与 build.sh / Makefile 使用同一工具链、编译选项和链接布局。
  产出：build/firmware.elf / .hex / .bin / .map
#>
$ErrorActionPreference = 'Stop'
$firmwareRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location -LiteralPath $firmwareRoot

$toolchainCandidates = @(
    'C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin',
    'C:\Program Files\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin'
)
$toolchain = $toolchainCandidates | Where-Object { Test-Path (Join-Path $_ 'arm-none-eabi-gcc.exe') } | Select-Object -First 1
if (-not $toolchain) {
    $gcc = Get-Command arm-none-eabi-gcc -ErrorAction SilentlyContinue
    if ($gcc) { $toolchain = Split-Path -Parent $gcc.Source }
}
if (-not $toolchain) { throw "找不到 arm-none-eabi-gcc，请安装 Arm GNU Toolchain 14.2.Rel1。" }

$gcc = Join-Path $toolchain 'arm-none-eabi-gcc.exe'
$objcopy = Join-Path $toolchain 'arm-none-eabi-objcopy.exe'
$size = Join-Path $toolchain 'arm-none-eabi-size.exe'
$commonFlags = ([IO.File]::ReadAllText((Join-Path $firmwareRoot 'compiler_flags.txt')) -split '\s+' | Where-Object { $_ })
$cpu = @($commonFlags | Where-Object { $_ -like '-mcpu=*' -or $_ -eq '-mthumb' -or $_ -like '-mfloat-abi=*' })

$buildDir = Join-Path $firmwareRoot 'build'
if (Test-Path -LiteralPath $buildDir) { Remove-Item -LiteralPath $buildDir -Recurse -Force }
$objDir = Join-Path $buildDir 'obj'
New-Item -ItemType Directory -Path $objDir -Force | Out-Null

function Invoke-Tool {
    param([string]$Label, [string]$Executable, [object[]]$Arguments)
    & $Executable @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Label 失败（退出码 $LASTEXITCODE）" }
}

Write-Host '== 编译 ==' -ForegroundColor Cyan
Invoke-Tool '编译 startup_lpc1765.s' $gcc ($commonFlags + @('-c', '-o', (Join-Path $objDir 'startup.o'), 'startup/startup_lpc1765.s'))
Invoke-Tool '编译 data_image.s' $gcc ($commonFlags + @('-c', '-o', (Join-Path $objDir 'data_image.o'), 'startup/data_image.s'))
$objects = @((Join-Path $objDir 'startup.o'), (Join-Path $objDir 'data_image.o'))
$sources = @(Get-ChildItem -LiteralPath 'src' -Recurse -Filter '*.c' -File) + @(Get-ChildItem -LiteralPath 'generated' -Filter '*.c' -File)
foreach ($source in ($sources | Sort-Object FullName)) {
    $relative = [IO.Path]::GetRelativePath($firmwareRoot, $source.FullName) -replace '\\','/'
    $obj = Join-Path $objDir ($relative -replace '\.c$', '.o')
    New-Item -ItemType Directory -Path (Split-Path -Parent $obj) -Force | Out-Null
    Write-Host "  $relative"
    Invoke-Tool "编译 $relative" $gcc ($commonFlags + @('-c', '-o', $obj, $source.FullName))
    $objects += $obj
}

Write-Host '== 链接 ==' -ForegroundColor Cyan
$elf = Join-Path $buildDir 'firmware.elf'
Invoke-Tool '链接 firmware.elf' $gcc ($cpu + @('-T', 'linker/lpc1765.ld', '-nostdlib', '-o', $elf) + $objects + @('-lgcc', '-Wl,--gc-sections', '-Wl,-Map,' + (Join-Path $buildDir 'firmware.map')))
Invoke-Tool '生成 firmware.hex' $objcopy @('-O', 'ihex', $elf, (Join-Path $buildDir 'firmware.hex'))
Invoke-Tool '生成 firmware.bin' $objcopy @('--gap-fill=0xFF', '-O', 'binary',
    '--only-section=.isr_vector', '--only-section=.crp', '--only-section=.text', '--only-section=.fw_image',
    $elf, (Join-Path $buildDir 'firmware.bin'))
Invoke-Tool '读取固件大小' $size @($elf)
Write-Host 'OK: build/firmware.elf / firmware.hex / firmware.bin / firmware.map' -ForegroundColor Green
