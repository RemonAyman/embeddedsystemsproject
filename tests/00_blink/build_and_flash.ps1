# Build main.c for ATmega32 and burn it with the USBasp.
$ErrorActionPreference = "Stop"
$bin = "C:\avr\avr-gcc-16.1.0-x64-windows\bin"
$avrdude = "C:\avr\avrdude\avrdude.exe"
Set-Location $PSScriptRoot

& "$bin\avr-gcc.exe" -mmcu=atmega32 -Os -Wall -o blink.elf main.c   # C -> machine code
& "$bin\avr-objcopy.exe" -O ihex -R .eeprom blink.elf blink.hex     # machine code -> .hex file
& "$bin\avr-size.exe" blink.elf                                     # how much flash it uses
& $avrdude -c usbasp -p m32 -U flash:w:blink.hex:i                  # burn (fuses are NOT touched)
