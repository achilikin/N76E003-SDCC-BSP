#include <N76E003.h>
#include <pwm.h>
#include <uart.h>
#include <tick.h>
#include <terminal.h>
#include <ht1621.h>

#include "main.h"
#include "cfg.h"
#include "lcd.h"

#define APP_VERSION "2612.01"

/* list of supported commands */
const __code char cmd_list[] =
	"\n"
	"reset\n"				  /* sw reset */
	"cpm  on|off\n"			  /* UART CPM output on|off */
#if LCD_EXTRA
	/* almost all commands will turn 'manual' LCD mode - CPM will not be displayed */
	"lcd dump\n"			  /* dump lcd off-screen memory, does not change manual mode */
	"lcd dot 1-3\n"			  /* set precision: 1, 2, 3, anything else turns dot off */
	"lcd bat 0-3\n"			  /* set battery level, 0 - off, 1 - low, 2 - medium, 3 - high */
	"lcd map 0-11 xX\n"		  /* write raw value (4 bits) directly to HT1621 segment map memory */
	"lcd raw 0-5 xXX\n"		  /* write to lcd off-screen memory */
#endif
	"lcd led [1-100]\n"		  /* set backlight level, does not change manual mode */
	"lcd print 0-65535\n"	  /* display number on lcd */
	"lcd on|off|clear|fill";  /* lcd control commands, 'clear' will also remove manual mode */

int8_t commander(__idata char *cmd)
{
	uint8_t i;
	__idata char *arg = get_arg(cmd);

	if (str_is(cmd, "help")) {
		uart_putsc("VER: ");
		uart_putsc(APP_VERSION);
		uart_putsc(" (");
		uart_putn(sdcc_get_code_size());
		uart_putsc(" bytes)\n");

		uart_putsc("CMD:");
		const __code char *list = cmd_list;
		for (;; list++) {
			uint8_t ch = *list;
			if (ch == 0)
				break;
			if (ch == '\n') {
				uart_putc('\n');
				uart_putsc("    ");
				continue;
			}
			uart_putc(ch);
		}
		uart_putc('\n');
		goto EOK;
	}

	if (str_is(cmd, "reset")) {
		uart_putsc("\nresetting...\n");
		while (!uart_tx_empty());
		sw_reset();
	}

	if (str_is(cmd, "cpm")) {
		if (str_is(arg, "on"))
			cfg.flags |= CFG_CPM_EN;
		else if (str_is(arg, "off"))
			cfg.flags &= ~CFG_CPM_EN;
		else
			goto EARG;
		goto EOK;
	}

	if (str_is(cmd, "lcd")) {
		/**
		 * addressing digits individually
		 * display up to 6 symbols in the 'IS' format,
		 * where 'I' is the digit Index and 'S' the symbol to display,
		 * for example, 'lcd 0A2B3C4D' will display 'ABCd',
		 * 'lcd 0A1 2 3A' will display 'A  A'
		 */
		if ((*arg >= '0') && (*arg <= '5')) {
			for (i = 0; i < (LCD_NUM_DIGITS * 2); i++) {
				if (arg[i] == 0)
					break;
				uint8_t n = arg[i++] - '0'; /* digit index */
				lcd_set_symbol(n, arg[i]);
			}
			cfg.flags |= CFG_LCD_MANUAL;
			goto EOK;
		}

		if (str_is(arg, "print")) {
			arg = get_arg(arg);
			/*
			 * this is 6 digits display, uint16_t is limited to 5 digits: 65535,
			 * so we will display 5 digits and leave the first digit blank
			 */
			lcd_printn(argtou(arg, &arg), false);
			cfg.flags |= CFG_LCD_MANUAL;
			goto EOK;
		}

		if (str_is(arg, "led")) {
			arg = get_arg(arg);
			i = argtou(arg, &arg);
			if (i > 100) i = 100;
			set_pwm_duty(i);
			cfg.duty = i;
			cfg_save();
			goto EOK;
		}

#if LCD_EXTRA
		if (str_is(arg, "dot")) {
			arg = get_arg(arg);
			i = argtou(arg, &arg);
			lcd_set_precision(i);
			cfg.flags |= CFG_LCD_MANUAL;
			goto EOK;
		}

		if (str_is(arg, "bat")) {
			arg = get_arg(arg);
			i = argtou(arg, &arg);
			if (i > LCD_BAT_LEVELS)
				goto EARG;
			lcd_set_battery_level(i);
			cfg.flags |= CFG_LCD_MANUAL;
			goto EOK;
		}

		/**
		 * write raw value to lcd buffer:
		 * 'lcd raw I xXX' where 'I' is the digit Index and 'xXX' hexadecimal value to write
		 * for example, 'lcd raw 2 x80' will display dot for digit position 2
		 */
		if (str_is(arg, "raw")) {
			arg = get_arg(arg);
			if ((*arg >= '0') && (*arg <= '5')) {
				i = argtou(arg, &arg); /* digit index */
				uint8_t val = argtou(arg, &arg); /* byte in hexadecimal format */
				lcd_set_raw(i, val);
				cfg.flags |= CFG_LCD_MANUAL;
				goto EOK;
			}
		}

		/**
		 * write four bits directly to HT1621 segments map:
		 * 'lcd map I xX' where 'I' is the segment map Index and 'xX' hexadecimal value to write
		 * for example, 'lcd map 16 xF' will display 'C' for digit position 0
		 * See lcd_lpwm.h for HT1621 segments map
		 */
		if (str_is(arg, "map")) {
			arg = get_arg(arg); /* start segment index */
			i = argtou(arg, &arg); /* value to write */
			if (i < LCD_NUM_SEGMENTS) {
				ht1621_write_seg(i, argtou(arg, &arg));
				cfg.flags |= CFG_LCD_MANUAL;
				goto EOK;
			}
		}

		/** dump lcd buffer to serial port */
		if (str_is(arg, "dump")) {
			lcd_dump();
			goto EOK;
		}

#endif /* LCD_EXTRA */

		/** clear lcd buffer and screen */
		if (str_is(arg, "clear")) {
			lcd_clear();
			cfg.flags &= ~CFG_LCD_MANUAL;
			goto EOK;
		}
		/** display all lcd segments */
		if (str_is(arg, "fill")) {
			lcd_fill();
			cfg.flags |= CFG_LCD_MANUAL;
			goto EOK;
		}

		/** turn on backlight led and HT1621 */
		if (str_is(arg, "on")) {
			ht1621_write_cmd(HT1621_SYS_EN);
			ht1621_write_cmd(HT1621_LCD_ON);
			pwm_duty_set(PWM_CHANNEL, cfg.duty);
			pwm_load();
			cfg.flags |= CFG_LCD_EN;
			goto SAVE;
		}
		/** turn off backlight led and HT1621 */
		if (str_is(arg, "off")) {
			ht1621_write_cmd(HT1621_SYS_DIS); /* will disable lcd as well */
			pwm_duty_set(PWM_CHANNEL, 1);
			pwm_load();
			cfg.flags &= ~CFG_LCD_EN;
			goto SAVE;
		}

		/** control lcd display backlight */
		if (*arg == '\0') {
			if (cfg.flags & CFG_LCD_EN)
				uart_putsc("on");
			else
				uart_putsc("off");
			uart_putsc(" backlight ");
			uart_putn(cfg.duty);
			uart_putsc("%");
			uart_putc('\n');
			cfg.flags &= ~CFG_LCD_MANUAL;
			goto EOK;
		}
		goto EARG;
	}

	return CLI_ENOTSUP;
EARG:
	return CLI_EARG;
SAVE:
	cfg_save();
EOK:
	return CLI_EOK;
}
