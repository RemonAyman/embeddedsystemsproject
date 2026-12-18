/*
 * lcd.c — HAL 16x2 LCD through a PCF8574 I2C backpack. Wiring and timing are in lcd.h.
 */
#include <util/delay.h>      /* fixed waits only during LCD_Init and LCD_Clear */
#include "std_types.h"
#include "twi.h"
#include "lcd.h"

/* PCF8574 pin bits */
#define LCD_RS          0x01
#define LCD_EN          0x04
#define LCD_BACKLIGHT   0x08

/* HD44780 commands */
#define LCD_CMD_CLEAR          0x01
#define LCD_CMD_ENTRY_MODE     0x06   /* cursor moves right after each character */
#define LCD_CMD_DISPLAY_ON     0x0C   /* display on, cursor off, blink off */
#define LCD_CMD_FUNCTION_4BIT  0x28   /* 4-bit bus, 2 lines, 5x8 font */
#define LCD_CMD_SET_DDRAM      0x80   /* + address: move the cursor */

static u8 lcdAddress   = 0;
static u8 lcdBacklight = LCD_BACKLIGHT;

/* Send one 4-bit half (already in bits 7..4) with an EN pulse: 2 I2C bytes. */
static void LCD_SendNibble(u8 nibble, u8 rs)
{
    u8 frame[2];

    frame[0] = (nibble & 0xF0) | rs | lcdBacklight | LCD_EN;   /* EN = 1 */
    frame[1] = (nibble & 0xF0) | rs | lcdBacklight;            /* EN = 0 -> LCD reads */
    TWI_Write(lcdAddress, frame, 2);
}

/* Send a full byte: high nibble then low nibble, in ONE I2C transfer (4 bytes). */
static void LCD_SendByte(u8 value, u8 rs)
{
    u8 frame[4];
    u8 high = value & 0xF0;
    u8 low  = (u8)(value << 4);

    frame[0] = high | rs | lcdBacklight | LCD_EN;
    frame[1] = high | rs | lcdBacklight;
    frame[2] = low  | rs | lcdBacklight | LCD_EN;
    frame[3] = low  | rs | lcdBacklight;
    TWI_Write(lcdAddress, frame, 4);
}

static void LCD_Command(u8 command)
{
    LCD_SendByte(command, 0);       /* RS = 0 -> command */
}

Std_Return LCD_Init(void)
{
    /* Find the backpack: 0x27 (PCF8574) or 0x3F (PCF8574A) */
    if (TWI_Probe(0x27))
    {
        lcdAddress = 0x27;
    }
    else if (TWI_Probe(0x3F))
    {
        lcdAddress = 0x3F;
    }
    else
    {
        lcdAddress = 0;
        return E_NOK;
    }

    _delay_ms(50);                  /* LCD needs >40 ms after power-up */

    /* Datasheet "initialization by instruction" to force 4-bit mode:
       send 0x3 three times, then 0x2. */
    LCD_SendNibble(0x30, 0);
    _delay_ms(5);
    LCD_SendNibble(0x30, 0);
    _delay_ms(1);
    LCD_SendNibble(0x30, 0);
    _delay_ms(1);
    LCD_SendNibble(0x20, 0);        /* now in 4-bit mode */
    _delay_ms(1);

    LCD_Command(LCD_CMD_FUNCTION_4BIT);
    LCD_Command(LCD_CMD_DISPLAY_ON);
    LCD_Command(LCD_CMD_ENTRY_MODE);
    LCD_Clear();
    return E_OK;
}

u8 LCD_GetAddress(void)
{
    return lcdAddress;
}

void LCD_Clear(void)
{
    LCD_Command(LCD_CMD_CLEAR);
    _delay_ms(2);                   /* "clear" takes 1.52 ms inside the LCD */
}

void LCD_SetCursor(u8 row, u8 col)
{
    /* Row 0 starts at LCD memory address 0x00, row 1 at 0x40 */
    u8 address = (row == 0) ? 0x00 : 0x40;

    if (col >= LCD_COLS)
    {
        col = LCD_COLS - 1;
    }
    LCD_Command(LCD_CMD_SET_DDRAM | (address + col));
}

void LCD_WriteChar(char c)
{
    LCD_SendByte((u8)c, LCD_RS);    /* RS = 1 -> character */
}

void LCD_WriteString(const char *text)
{
    if (text == NULL)
    {
        return;
    }
    while (*text != '\0')
    {
        LCD_WriteChar(*text);
        text++;
    }
}

void LCD_WriteNumber(u32 number)
{
    char digits[11];
    u8 count = 0;

    do
    {
        digits[count] = (char)('0' + (number % 10));
        number = number / 10;
        count++;
    } while (number > 0);

    while (count > 0)
    {
        count--;
        LCD_WriteChar(digits[count]);
    }
}

void LCD_WriteLine(u8 row, const char *text)
{
    u8 col = 0;

    LCD_SetCursor(row, 0);
    while ((text != NULL) && (*text != '\0') && (col < LCD_COLS))
    {
        LCD_WriteChar(*text);
        text++;
        col++;
    }
    while (col < LCD_COLS)          /* wipe the rest of the row */
    {
        LCD_WriteChar(' ');
        col++;
    }
}

void LCD_Backlight(u8 on)
{
    u8 frame;

    lcdBacklight = on ? LCD_BACKLIGHT : 0;
    frame = lcdBacklight;           /* all other pins 0, only the backlight bit */
    TWI_Write(lcdAddress, &frame, 1);
}
