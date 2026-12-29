#include <N76E003.h>
#include <tick.h>
#include <event.h>
#include <uart.h>
#include <terminal.h>

#include "main.h"

/*
 *             N76E003 small dev board pinout:
 *						 V D C R G
 *						 D A L S N
 *						 D T K T D
 *						 | | | | |
 *			       +---------------------+
 *		     NC ---| 1 P0.5       P0.4 20|--- HPDL D0
 * 	   UART0 TX ---| 2 P0.6       P0.3 19|--- HPDL D1
 *	   UART0 RX ---| 3 P0.7       P0.2 18|--- [ICP] CLK
 *	  RST [ICP] ---| 4 P2.0       P0.1 17|--- HPDL D2
 *		  PULSE ---| 5 P3.0       P0.0 16|--- HPDL D3
 *		   MARK ---| 6 P1.7       P1.0 15|--- HPDL D4
 *          GND ---| 7 GND        P1.1 14|--- HPDL D5
 * DC 7-15V VIN ---| 8 VIN        P1.2 13|--- HPDL D6
 *	  DC 5V VDD ---| 9 VDD        P1.3 12|--- HPDL A0
 *      HPDL WR ---|10 P1.5       P1.4 11|--- HPDL A1
 *	               +---------------------+
 *						   | | | |
 *						   T R V G
 *						   X X D N
 *						   0 0 D D
 *
 *
 *                   HPDL-1414 pinout:
 *                +---------------------+
 * 	        D5 ---| 1       +-+       12|--- D6
 * 		    D4 ---| 2       |3|       11|--- D3
 *		   /WR ---| 3       |2|       10|--- D2
 *		    A1 ---| 4       |1|        9|--- D1
 *		    A0 ---| 5       |0|        8|--- D0
 *		   VCC ---| 6       +-+        7|--- GND
 *			 	 +---------------------+
 *
 *  HPDL-1414 to board wiring:
 *  +------+-------+
 * 	| HPDL | Board |
 *  +------+-------+
 *  | D0   | P0.4  |
 *  | D1   | P0.3  |
 *  | D2   | P0.1  |
 *  | D3   | P0.0  |
 *  | D4   | P1.0  |
 *  | D5   | P1.1  |
 *  | D6   | P1.2  |
 *  | A0   | P1.3  |
 *  | A1   | P1.4  |
 *  | WR   | P1.5  |
 *  +------+-------+
 */


uint8_t  tick;

uint8_t  isec; /* index for cps array */
uint8_t  cps[60]; /* counts per second, updated every second */
uint16_t cpm; /* counts per minute, updated every second */

/* configuration bits, CPM output enabled by default */
uint8_t  cfg;

void main(void)
{
	event_t evt;

	Set_All_GPIO_Quasi_Mode;
	MARK_PIN = 0;
	HPDL_WR = 1;

	sfr_page(1);
	/* set P1.0 (MARK) high speed skew rate, falling edge faster ~2 nsec */
	P1SR |= SET_BIT7;
	/* P3.0 (PULSE) is input TTL mode, disable Schmitt trigger */
	P3S &= ~SET_BIT0;
	sfr_page(0);

	P30_Input_Mode; /* set P3.0 (PULSE) high-impedance input-only mode */


	uart_init(UART_BR_38400, true);

	/* initialize pin interrupt to process negative pulses */
	pin_irq_init_port(PIN_IRQ_PULSE_PORT);
	pin_irq_set_pin(PULSE_PIN, PIN_IRQ_EDGE | PIN_IRQ_FALL);

	/**
	 * generate EVT_TIMER every 250 msec, 4 times per second
	 * manually confirmed init value 236 is used instead of 250:
	 * we are running at 16.6MHz plus a few nsec for the interrupt latency
	 */
	tick_init(236);
	EA = 1; /* enable all interrupts to start tick timer */

	/**
	 * add a delay to stop cursor blinking on programming
	 * as NuLink resets the chip multiple time
	 */
	delay(500);

	cli_init(commander);
	cli_exec("hpdl @0   0"); /* will set manual mode */
	cfg = CFG_CPM_EN; /* reset to CPM output by default */
	event_flush(); /* clear any events */
	tick = 0;
	isec = 0;

	/* events processing loop */
	while (1) {
		evt.evt = event_get();

		if (evt.type) {
			if (evt.type == EVT_PULSE) {
				if (cps[isec] < 0xFF) { /* prevent overflow */
					cps[isec] += 1; /* increment the count for this second */
					cpm += 1; /* increment the count for this minute */
				}
				continue;
			}

			if (evt.type == EVT_UART_RX) {
				cli_interact(evt.data);
				continue;
			}

			if (evt.type == EVT_TICK) {
				MARK; /* pulse MARK_PIN to measure tick cycle */
				tick++;
				/* we have 4 tick events per second, so count to 4 before calling our timer handler */
				if (tick >= 4) {
					timer();
					tick = 0;
					isec++; /* select next second */
					if (isec >= 60)
						isec = 0;
					cpm -= cps[isec]; /* subtract the count from 60 seconds ago */
					cps[isec] = 0; /* reset the count for this second */
				}
				continue;
			}
		}
	}
}

void timer(void)
{
	if (cfg & CFG_CPM_EN) {
		uart_putn(cpm);
		uart_putc('\n');
	}

	if (cfg & (CFG_HPDL_TEST_EN | CFG_HPDL_MANUAL)) {
		if (cfg & CFG_HPDL_TEST_EN)
			hpdl_test();
		return;
	}

	uint16_t display_cpm = cpm;
	if (display_cpm > 9999) /* prevent overflow */
		display_cpm = 9999;

	uint8_t data = display_cpm % 10;
	hpdl_write(0, data + '0');

	for (uint8_t i = 1; i < 4; i++) {
		display_cpm /= 10;
		data = display_cpm % 10;
		hpdl_write(i, display_cpm ? data + '0' : ' ');
	}
}

void hpdl_write(uint8_t addr, uint8_t data)
{
	HPDL_A0 = addr & 0x01;
	HPDL_A1 = (addr >> 1) & 0x01;

	HPDL_D0 = data & 0x01;
	HPDL_D1 = (data >> 1) & 0x01;
	HPDL_D2 = (data >> 2) & 0x01;
	HPDL_D3 = (data >> 3) & 0x01;
	HPDL_D4 = (data >> 4) & 0x01;
	HPDL_D5 = (data >> 5) & 0x01;
	HPDL_D6 = (data >> 6) & 0x01;

	/* HPDL_WR flip ~240ns, no extra delay needed */
	HPDL_WR = 0;
	HPDL_WR = 1;

	return;
}

void pin_interrupt_handler(void) INTERRUPT(IRQ_PIN, IRQ_PIN_REG_BANK)
{
	/* ~6 us measured by wrapping by MARK_ON/MARK_OFF */
	event_put(EVT_PULSE, 0);
	PIF = 0;
}