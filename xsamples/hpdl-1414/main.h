#ifndef MAIN_H
#define MAIN_H

#include <N76E003.h>
#include <pinterrupt.h>

#ifdef MARK_PIN
/*
 * Set pin to high and back to trace a time marker on oscilloscope
 * Pin flop time is ~240ns
 */
#define MARK do{MARK_PIN=1;MARK_PIN=0;}while(0)
#define MARK_ON do{MARK_PIN=1;}while(0)
#define MARK_OFF do{MARK_PIN=0;}while(0)
#else
#define MARK
#define MARK_ON
#define MARK_OFF
#endif

/** pin interrupt configuration for pulse detection: P3.0 */
#define PIN_IRQ_PULSE_PORT PIN_IRQ_PORT3
#define PULSE_PIN 0

#define EVT_PULSE 0x80 /** falling edge event */

#define HPDL_D0 P04
#define HPDL_D1 P03
#define HPDL_D2 P01
#define HPDL_D3 P00
#define HPDL_D4 P10
#define HPDL_D5 P11
#define HPDL_D6 P12

#define HPDL_A0 P13
#define HPDL_A1 P14

#define HPDL_WR	P15

extern uint8_t cfg; /** configuration bits */

#define CFG_CPM_EN 		 0x01 /** enable UART CPM output */
#define CFG_HPDL_TEST_EN 0x02 /** enable HPDL-1414 display test */
#define CFG_HPDL_MANUAL  0x04 /** HPDL-1414 is in manual mode */

extern uint8_t tick; /** tick counter, incremented every 250 msec */
# define timer_reset() do{tick=0;}while(0) /** reset tick counter */

void timer(void); /** timer handler called every second if enabled */

void hpdl_test(void); /** test HPDL-1414 display */
void hpdl_write(uint8_t addr, uint8_t data); /** write character to HPDL-1414 display */

int8_t commander(__idata char* cmd); /** cli handler */

#endif
