/*
  The MIT License (MIT)

  Simple HT1621 driver for 6-digit LCD display
*/
#include <N76E003.h>
#include <ht1621.h>
#include <uart.h>

#include "lcd.h"

#define LCD_BUF_SIZE (LCD_NUM_SEGMENTS / 2)

static __xdata uint8_t lcd_buf[LCD_BUF_SIZE];

/**
 * @param fill character to fill memory with
 */
void lcd_init(uint8_t bias_com_cfg, uint8_t fill)
{
	ht1621_init(bias_com_cfg);
	lcd_buf_init(fill);
}

void lcd_buf_init(uint8_t fill)
{
	for (uint8_t i = 0; i < LCD_BUF_SIZE; i++) {
		lcd_buf[i] = fill;
		ht1621_write_data(i * 2, fill);
	}
}

/* map segment addresses for the digits */
static const uint8_t digit_addr[LCD_NUM_DIGITS] = {
	10, 8, 6, 4, 2, 0
};

/**
 * @brief display digit but preserve corresponding 'dot' value
 *
 * @param idx digit index 0-5
 * @param val value to display, any of supported symbols
 */
static void _set_digit(uint8_t idx, uint8_t val)
{
	uint8_t i, data;

	idx = digit_addr[idx]; /* convert digit index to segment index */
	i = idx / 2; /* get byte index in the buffer */

	data = lcd_buf[i]; /* get buffer data for this segment */
	data &= 0x01; /* keep bit 0 unchanged - it stores 'dot' for the digit */
	data |= val;

	lcd_buf[i] = data;
	ht1621_write_data(idx, data);
}

/* hexadecimal digits mapping
	0xBE, // 0: A B C D E F      (1011 1110)
	0x06, // 1: B C              (0000 0110)
	0x7C, // 2: A B D E G        (0111 1100)
	0x5E, // 3: A B C D G        (0101 1110)
	0xC6, // 4: B C F G          (1100 0110)
	0xDA, // 5: A C D F G        (1101 1010)
	0xFA, // 6: A C D E F G      (1111 1010)
	0x0E, // 7: A B C            (0000 1110)
	0xFE, // 8: A B C D E F G    (1111 1110)
	0xDE, // 9: A B C D F G      (1101 1110)
	0xEE, // A: A B C E F G      (1110 1110)
	0xF2, // b: C D E F G        (1111 0010)
	0xB8, // C: A D E F          (1011 1000)
	0x76, // d: B C D E G        (0111 0110)
	0xF8, // E: A D E F G        (1111 1000)
	0xE8  // F: A E F G          (1110 1000)
*/

/* supported characters defined in pairs and terminated by 0 */
static const uint8_t lcd_alpha[] = {
	/* hexadecimal digits */
	'0', 0xBE, '1', 0x06, '2', 0x7C, '3', 0x5E,
	'4', 0xC6, '5', 0xDA, '6', 0xFA, '7', 0x0E,
	'8', 0xFE, '9', 0xDE, 'A', 0xEE, 'B', 0xF2,
	'C', 0xB8, 'D', 0x76, 'E', 0xF8, 'F', 0xE8,
#if LCD_EXTRA
	/* additional supported characters */
	'G', 0xBA, 'H', 0xE6, 'I', 0xA0, 'J', 0x16,
	'L', 0xB0, 'O', 0xBE, 'P', 0xEC, 'R', 0xA8,
	'S', 0xDA, 'T', 0xF0, 'U', 0xB6, 'Y', 0xD6,

	'a', 0xEE, 'b', 0xF2, 'c', 0x70, 'd', 0x76,
	'e', 0xF8, 'f', 0xE8, 'g', 0xBA, 'h', 0xE2,
	'i', 0x20, 'j', 0x12, 'l', 0xA0, 'm', 0x5A,
	'n', 0x62, 'o', 0x72, 'p', 0xEC, 'r', 0x60,
	's', 0xDA, 't', 0xF0, 'u', 0x32, 'y', 0xD6,

	'-', 0x40, '=', 0x50, '>', 0x4C, '<', 0xC6,
	'?', 0x6C, '!', 0xA0, '"', 0x84, '#', 0x58,
	' ', 0x00, '_', 0x10, '^', 0x08, '\'', 0x04,
	',', 0x02, '/', 0x64, '\\', 0xC2,
#endif
	0,
};

/**
 * @param idx LCD digit index 0-5
 * @param val any of supported symbols
 */
void lcd_set_symbol(uint8_t idx, uint8_t val)
{
	uint8_t data;

	if (idx >= LCD_NUM_DIGITS)
		return;

	/* hexadecimal 0 - F */
	if (val <= 0x0F) {
		_set_digit(idx, lcd_alpha[val * 2 + 1]);
		return;
	}

#if LCD_EXTRA
	for (data = 0; lcd_alpha[data] != 0; data += 2) {
		if (lcd_alpha[data] == val) {
			_set_digit(idx, lcd_alpha[data + 1]);
			return;
		}
	}
#endif
}

void lcd_printn(uint16_t num, bool sign)
{
	uint8_t data = num % 10;
	lcd_set_symbol(5, data + '0');

	for (uint8_t i = 4; i > 0; i--) {
		num /= 10;
		data = num % 10;
		lcd_set_symbol(i, num ? data + '0' : ' ');
	}

	data = lcd_buf[5]; /* first digit */
	data &= 0x01; /* preserve battery level bit */
	if (sign)
		data |= 0x40;
	lcd_buf[5] = data;
	ht1621_write_data(10, data);
}

#if LCD_EXTRA

/**
 * Set LCD precision by turning on corresponding dot sign
 * @param precision in 1-3 range, anything else will turn dot off
 */
void lcd_set_precision(uint8_t precision)
{
	for (uint8_t idx = 1; idx <= 3; idx++) {
		uint8_t addr = idx - 1; /* Dots are located in bytes 0, 1 and 2 */
		uint8_t data = lcd_buf[addr];

		if (idx == precision)
			data |= 0x01;
		else
			data &= 0xFE;

		lcd_buf[addr] = data;
		ht1621_write_seg(addr * 2, data);
	}
}

/**
 * Display battery level on the LCD
 * @param level battery level: 0 - off, 1 - low, 2 - medium, 3 - high
 */
void lcd_set_battery_level(uint8_t level)
{
	if (level <= LCD_BAT_LEVELS) {
		for (uint8_t idx = 0; idx < LCD_BAT_LEVELS; idx++) {
			uint8_t addr = idx + (LCD_BAT1_SEG / 2);
			uint8_t data = lcd_buf[addr];

			if (idx < level)
				data |= 0x01;
			else
				data &= 0xFE;

			lcd_buf[addr] = data;
			ht1621_write_seg(addr * 2, data);
		}
	}
}

void lcd_printn_ex(uint16_t num, uint8_t dstart, uint8_t width)
{
	uint8_t n;
	uint16_t div = 1;

	if (width > 5) width = 5;

	for (n = 1; n < width; n++)
		div *= 10;

	if (num > 9999)
		n = 5;
	else if (num > 999)
		n = 4;
	else if (num > 99)
		n = 3;
	else if (num > 9)
		n = 2;
	else
		n = 1;

	for (; width; dstart++) {
		if (width > n)
			lcd_set_symbol(dstart & 0x07, ' ');
		else
			lcd_set_symbol(dstart & 0x07, num / div);
		num %= div;
		div /= 10;
		width--;
	}
}

void lcd_dump(void)
{
	for (uint8_t i = 0; i < LCD_BUF_SIZE; i++) {
		uart_putc(' ');
		uart_puth(lcd_buf[i]);
	}
	uart_putc('\n');
}

void lcd_set_raw(uint8_t idx, uint8_t val)
{
	if (idx >= LCD_NUM_DIGITS)
		return;

	idx = digit_addr[idx]; /* get digit's start map segment index */
	ht1621_write_data(idx, val);

	lcd_buf[idx >> 1] = val;
}
#endif