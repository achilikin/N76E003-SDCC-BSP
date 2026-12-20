#include <N76E003.h>
#include <i2c.h>
#include <uart.h>
#include <tick.h>
#include <mcp23017.h>
#include <terminal.h>

#include "main.h"

#define APP_VERSION "2612.01"

/* list of supported commands */
const __code char cmd_list[] =
	"\n"
	"reset\n"						/* sw reset */
	"hpdl @ACCCC\n"					/* A - address '0' to '3', C - character to display */
	"hpdl $addr $char\n"
	"hpdl test on|off\n";

uint8_t test = 0;

int8_t hpdl_write(uint8_t addr, uint8_t data);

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
		__code char *list = cmd_list;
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
				test = 1;
			else if (str_is(arg, "off"))
				test = 0;
			else
				goto EARG;
			if (test) {
				timer();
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
			addr -= '0';
			arg++;
			for (i = 0; (addr < 4) && (i < 4); i++) {
				if (hpdl_write(addr ^ 0x03, arg[i]))
					return CLI_ENODEV;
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
		if (hpdl_write(addr, val))
			return CLI_ENODEV;
		goto EOK;
	}

	return CLI_ENOTSUP;
EARG:
	return CLI_EARG;
EOK:
	return CLI_EOK;
}

int8_t hpdl_write(uint8_t addr, uint8_t data)
{
	addr = data;
	return -1;
}

const static uint8_t tval[3] = { 'O', '*', '.' };

void timer(void)
{
	if (test == 0)
		return;

	for (uint8_t i = 0; i < 4; i++)
		hpdl_write(i ^ 0x03, tval[test - 1]);

	test += 1;
	if (test > 3)
		test = 1;
}
