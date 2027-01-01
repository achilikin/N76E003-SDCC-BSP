#include <N76E003.h>
#include <pwm.h>
#include <tick.h>
#include <event.h>
#include <uart.h>
#include <ht1621.h>
#include <terminal.h>
#include <pinterrupt.h>

#include "main.h"
#include "cfg.h"
#include "lcd.h"

/** pin interrupt configuration for pulse detection: P3.0 */
#define PIN_IRQ_PULSE_PORT PIN_IRQ_PORT3
#define PULSE_PIN 0
#define EVT_PULSE 0x80 /** falling edge event */

#define PWM_PERIOD 100

/*
 *             N76E003 small dev board pinout:
 *						 V D C R G
 *						 D A L S N
 *						 D T K T D
 *						 | | | | |
 *			       +---------------------+
 *		        ---| 1 P0.5       P0.4 20|--- LCD LED (PWM3)
 * 	   UART0 TX ---| 2 P0.6       P0.3 19|---
 *	   UART0 RX ---| 3 P0.7       P0.2 18|--- [ICP] CLK
 *	  RST [ICP] ---| 4 P2.0       P0.1 17|--- LCD DATA
 *		  PULSE ---| 5 P3.0       P0.0 16|--- LCD /WR
 *		   MARK ---| 6 P1.7       P1.0 15|--- LCD /CS
 *          GND ---| 7 GND        P1.1 14|---
 * DC 7-15V VIN ---| 8 VIN        P1.2 13|---
 *	  DC 5V VDD ---| 9 VDD        P1.3 12|---
 *              ---|10 P1.5       P1.4 11|---
 *	               +---------------------+
 *						   | | | |
 *						   T R V G
 *						   X X D N
 *						   0 0 D D
 */

static uint8_t  cps[60]; /* counts per second, updated every second */
static uint16_t cpm; /* counts per minute, updated every second */

void main(void)
{
	event_t evt;
	uint8_t tick;
	uint8_t isec; /* index for cps array */

	Set_All_GPIO_Quasi_Mode;
	MARK_OFF;

	lcd_init(HT1621_BIAS_3 | HT1621_COM_4, 0);

	sfr_page(1);
	P0SR |= SET_BIT4; /* P0.4/PWM3 high speed skew rate */
	PIOCON1 |= SET_BIT3; /* P0.4/PWM3 pin functions as PWM3 output */

	/* set P1.7 (MARK) high speed skew rate, falling edge faster ~2 nsec */
	P1SR |= SET_BIT7;
	/* P3.0 (PULSE) is input TTL mode, disable Schmitt trigger */
	P3S &= ~SET_BIT0;
	sfr_page(0);

	P30_Input_Mode; /* set P3.0 (PULSE) high-impedance input-only mode */

	uart_init(UART_BR_38400, true);

	/* initialize pin interrupt to process negative pulses */
	pin_irq_init_port(PIN_IRQ_PULSE_PORT);
	pin_irq_set_pin(PULSE_PIN, PIN_IRQ_EDGE | PIN_IRQ_FALL);

	cfg_load();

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

	/* PWM configuration */
	P04_PushPull_Mode; /* pin 20: PWM3 output */
	pwm_clock_fsys(); /* select Fsys as PWM clock source */
	PWM_CLOCK_DIV_8; /* 20kHz with PWM_PERIOD = 100 */
	pwm_clear();

	/* for edge aligned PWM frequency == Fpwm /({PWMPH, PWNPL} + 1) */
	pwm_period_set(PWM_PERIOD - 1);
	set_pwm_duty(cfg.duty);

	PWM_EDGE_TYPE; /* set pwm generator to edge type */
	PWM_INDEPENDENT_MODE;

	pwm_load(); /* load PWM values */
	pwm_start(); /* and start PWM */

	cli_init(commander);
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
			}
		}
	}
}

void timer(void)
{
	if (cfg.flags & CFG_CPM_EN) {
		uart_putn(cpm);
		uart_putc('\n');
	}

	if (cfg.flags & CFG_LCD_MANUAL)
		return;

	lcd_printn(cpm, false);
}

void pin_interrupt_handler(void) INTERRUPT(IRQ_PIN, IRQ_PIN_REG_BANK)
{
	/* ~6 us measured by wrapping by MARK_ON/MARK_OFF */
	event_put(EVT_PULSE, 0);
	PIF = 0;
}

void set_pwm_duty(uint8_t duty)
{
	if (duty == 0)
		pwm_channel_set_mode(PWM_CHANNEL, PWM_MODE_LOW);
	else if (duty == 100)
		pwm_channel_set_mode(PWM_CHANNEL, PWM_MODE_HIGH);
	else {
		pwm_channel_set_mode(PWM_CHANNEL, PWM_MODE_RUN);
		pwm_duty_set(PWM_CHANNEL, duty);
		pwm_load();
	}
}