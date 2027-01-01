#include <N76E003.h>
#include <uart.h>
#include <tick.h>
#include <terminal.h>

#include "main.h"

#define APP_VERSION "2612.01"

/* list of supported commands */
const __code char cmd_list[] =
	"\n"
	"reset\n"		/* sw reset */
	"cpm  on|off\n"	/* UART CPM output on|off */
	"hpdl @ACCCC\n"	/* A - address '0' to '3', C - character to display */
	"hpdl $addr $char\n"
	"hpdl test on|off\n";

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

	if (str_is(cmd, "hpdl")) {
		if (str_is(arg, "test")) {
			arg = get_arg(arg);
			if (str_is(arg, "on"))
				cfg |= CFG_HPDL_TEST_EN;
			else if (str_is(arg, "off"))
				cfg &= ~(CFG_HPDL_TEST_EN | CFG_HPDL_MANUAL);
			else
				goto EARG;
			if (cfg & CFG_HPDL_TEST_EN) {
				hpdl_test();
				timer_reset();
			} else {
				for (i = 0; i < 4; i++)
					hpdl_write(i, ' ');
			}
			goto EOK;
		}

		uint8_t addr;
		if (arg[0] == '@') {
			arg++;
			addr = arg[0];
			if ((addr < '0') || (addr > '3'))
				goto EARG;
			cfg |= CFG_HPDL_MANUAL; /* force manual mode */
			addr -= '0';
			arg++;
			for (i = 0; (addr < 4) && (i < 4); i++) {
				if (arg[i])
					hpdl_write(addr ^ 0x03, arg[i]);
				addr++;
			}
			goto EOK;
		}

		addr = argtou(arg, &arg);
		if (addr > 3)
			goto EARG;
		addr ^= 0x03; /* convert to left-to-right addressing */
		uint8_t val = arg[0];
		if (val < 0x21)
			val = ' ';
		/* only printable characters are allowed */
		if (val > 0x5F)
			goto EARG;
		cfg |= CFG_HPDL_MANUAL; /* force manual mode */
		hpdl_write(addr, val);
		goto EOK;
	}

	if (str_is(cmd, "cpm")) {
		if (str_is(arg, "on"))
			cfg |= CFG_CPM_EN;
		else if (str_is(arg, "off"))
			cfg &= ~CFG_CPM_EN;
		else
			goto EARG;
		goto EOK;
	}

	return CLI_ENOTSUP;
EARG:
	return CLI_EARG;
EOK:
	return CLI_EOK;
}

static uint8_t test = 0;
const static uint8_t tval[3] = { 'O', '*', '.' };

void hpdl_test(void)
{
	for (uint8_t i = 0; i < 4; i++)
		hpdl_write(i ^ 0x03, tval[test]);

	test += 1;
	if (test > 2)
		test = 0;
}
