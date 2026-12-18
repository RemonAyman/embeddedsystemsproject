/*
 * lcd.h — HAL driver for the 16x2 character LCD with the I2C "backpack" (PCF8574).
 *
 * The LCD itself (HD44780) has 8 data pins + RS + EN. The backpack is an I2C chip
 * with 8 output pins (P0..P7) wired to the LCD like this:
 *   P0 = RS  (0 = command, 1 = character)
 *   P1 = RW  (always 0 = write)
 *   P2 = EN  (the LCD reads the data on the 1 -> 0 edge of EN)
 *   P3 = backlight (1 = on)
 *   P4..P7 = LCD D4..D7  -> the LCD runs in 4-bit mode: every byte is sent as
 *                           two halves ("nibbles"), high half first.
 * So to send one byte to the LCD we write 4 bytes to the PCF8574 over I2C:
 *   high nibble with EN = 1, same with EN = 0, low nibble with EN = 1, same with EN = 0.
 *
 * This driver uses only the MCAL TWI driver. Address: 0x27 (PCF8574) or 0x3F
 * (PCF8574A); LCD_Init finds which one answers.
 *
 * Timing: start-up needs ~50 ms of fixed waits (once, in LCD_Init) and LCD_Clear
 * needs 2 ms. All other writes need no wait: one I2C byte (~90 us) is longer than
 * any normal LCD command (37 us). To update the screen use LCD_WriteLine, which
 * overwrites a whole row (padded with spaces), so the program never needs LCD_Clear.
 */
#ifndef LCD_H
#define LCD_H

#include "std_types.h"

#define LCD_COLS   16
#define LCD_ROWS   2

/* E_NOK = no LCD answered on the I2C bus. TWI_Init must be called first. */
Std_Return LCD_Init(void);

void LCD_Clear(void);
void LCD_SetCursor(u8 row, u8 col);         /* row 0..1, col 0..15 */
void LCD_WriteChar(char c);
void LCD_WriteString(const char *text);
void LCD_WriteNumber(u32 number);

/* Write 'text' on a whole row, filling the rest with spaces (no clear, no flicker). */
void LCD_WriteLine(u8 row, const char *text);

void LCD_Backlight(u8 on);

/* The address found by LCD_Init (0 if none). */
u8   LCD_GetAddress(void);

#endif /* LCD_H */
