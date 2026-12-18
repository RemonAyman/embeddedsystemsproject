# build.ps1 — compile a program for the ATmega32 and (optionally) burn it with the USBasp.
#
#   .\firmware\build.ps1 -Main tests\01_dio\main.c            build + burn
#   .\firmware\build.ps1 -Main tests\01_dio\main.c -NoFlash   build only
#
# It compiles the given main.c together with every driver .c file under
# firmware\MCAL and firmware\HAL. Unused functions are removed by the linker
# (-ffunction-sections + --gc-sections), so extra drivers cost no flash.
param(
    [Parameter(Mandatory = $true)][string]$Main,
    [switch]$NoFlash
)
$ErrorActionPreference = "Stop"

$bin     = "C:\avr\avr-gcc-16.1.0-x64-windows\bin"
$avrdude = "C:\avr\avrdude\avrdude.exe"
$fw      = $PSScriptRoot                                  # ...\firmware
$mainAbs = (Resolve-Path $Main).Path
$outDir  = Split-Path $mainAbs                            # output goes next to main.c
$name    = "app"

# Driver sources and the folders that hold their .h files
$sources  = @(Get-ChildItem -Path "$fw\MCAL", "$fw\HAL" -Recurse -Filter *.c -ErrorAction SilentlyContinue |
              ForEach-Object { $_.FullName })
$incDirs  = @("$fw\Common") + @(Get-ChildItem -Path "$fw\MCAL", "$fw\HAL" -Recurse -Directory -ErrorAction SilentlyContinue |
              ForEach-Object { $_.FullName })
$incFlags = $incDirs | ForEach-Object { "-I$_" }

$cflags = @("-mmcu=atmega32", "-DF_CPU=16000000UL", "-Os", "-std=gnu99",
            "-Wall", "-Wextra", "-ffunction-sections", "-fdata-sections")

& "$bin\avr-gcc.exe" @cflags @incFlags $mainAbs @sources "-Wl,--gc-sections" -o "$outDir\$name.elf"
if ($LASTEXITCODE -ne 0) { throw "compile failed" }

& "$bin\avr-objcopy.exe" -O ihex -R .eeprom "$outDir\$name.elf" "$outDir\$name.hex"
& "$bin\avr-size.exe" "$outDir\$name.elf"

if (-not $NoFlash) {
    # Burn flash only. Fuses are never written by this script.
    & $avrdude -c usbasp -p m32 -U "flash:w:$outDir\${name}.hex:i"
    if ($LASTEXITCODE -ne 0) { throw "burn failed" }
}
