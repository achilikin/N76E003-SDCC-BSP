/*
  The MIT License (MIT)

  An example how application can store configuration in the
  flash memory of N76E003 MC
*/
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

typedef struct {
	uint8_t duty;	/* backlight PWM duty 1 to 100 */
	uint8_t flags;	/* configuration flags */
} cfg_t;

#define CFG_CPM_EN     0x01 /** enable UART CPM output */
#define CFG_LCD_EN     0x02 /** enable LCD */
#define CFG_LCD_MANUAL 0x80 /** LCD output in manual mode */

extern cfg_t cfg;

/** loads  configuration from the flash memory */
void cfg_load(void);

/** saves any changes to the flash memory */
void cfg_save(void);

#endif

