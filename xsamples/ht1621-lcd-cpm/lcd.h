/*
  The MIT License (MIT)

  Simple HT1621 driver for 6-digit LCD display

  Internal HT1621 segments map to LCD.

  HT1621 expects segs to be written D0 firsts.

  '6P', '5P', '4P' - point (dot) signs
  'B1', 'B2', 'B3' - battery level

  LCD segments buffer map is 6 bytes:

  buff seg  data  data  data  data
  addr addr bit3  bit2  bit1  bit0
  ---- ---- ----  ----  ----  ----
  0x00   0  6A    6B    6C    6P
         1  6F    6G    6E    6D
  0x01   2  5A    5B    5C    5P
         3  5F    5G    5E    5D
  0x02   4  4A    4B    4C    4P
         5  4F    4G    4E    4D
  0x03   6  3A    3B    3C    B1
         7  3F    3G    3E    3D
  0x04   8  2A    2B    2C    B2
         9  2F    2G    2E    2D
  0x05  10  1A    1B    1C    B3
        11  1F    1G    1E    1D
*/

#ifndef HT1621_LCD_H
#define HT1621_LCD_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#if 0
}
#endif
#endif

/**
 * Set LCD_EXTRA to 0 to disable extra features.
 * Extra features include:
 *  - Precision dot indicator
 * 	- Battery level indicator
 * 	- Memory dump functionality
 *  - Extended characters output support
 */
#define LCD_EXTRA 1

#define LCD_NUM_DIGITS   6  /** number of digits on the display */
#define LCD_NUM_SEGMENTS 12 /** size of active HT1621 segments map */

void lcd_init(uint8_t bias_com_cfg, uint8_t fill);

void lcd_buf_init(uint8_t fill);

#define lcd_clear() lcd_buf_init(0)
#define lcd_fill() lcd_buf_init(0xFF)

/**
 * Display the symbol at the given digit position
 * @param pos LCD digit index 0 to 5
 * @param val 0-15 value or any of supported symbols if LCD_EXTRA is enabled
 */
void lcd_set_symbol(uint8_t pos, uint8_t val);

/**
 * Display right aligned 16bit value
 * @param val value in range 0 to 65535 to display
 * @param sign true for negative numbers
 */
void lcd_printn(uint16_t val, bool sign);

#if LCD_EXTRA

/** dump lcd memory buffer */
void lcd_dump(void);

/** write raw data to lcd memory buffer */
void lcd_set_raw(uint8_t pos, uint8_t val);

#define LCD_DIGIT1_SEG 10
#define LCD_DIGIT2_SEG  8
#define LCD_DIGIT3_SEG  6
#define LCD_DIGIT4_SEG  4
#define LCD_DIGIT5_SEG  2
#define LCD_DIGIT6_SEG  0

#define LCD_BAT_LEVELS 	3 /** number of battery level segments */

/* segment index in the buffer */
#define LCD_BAT1_SEG 6
#define LCD_BAT2_SEG 8
#define LCD_BAT3_SEG 10

/* Set the battery level indicator */
void lcd_set_battery_level(uint8_t level);

/**
 * Set LCD precision by turning on corresponding dot sign
 * @param precision in 1-3 range, anything else will turn dot off
 */
void lcd_set_precision(uint8_t precision);

/**
 * Display 16bit value starting at given position
 * and with given width. Will be left-padded with spaces if needed.
 * No checks for width validity are done, so if wrong starting position
 * is provided then value will overflow to pos 0.
 * @param val value in range 0 to 65535 to display
 * @param pos starting position to display
 * @param width number of postions to be used
 */
void lcd_printn_ex(uint16_t val, uint8_t pos, uint8_t width);

#endif

#ifdef __cplusplus
}
#endif
#endif
