#ifndef MAIN_H
#define MAIN_H

#include <N76E003.h>
#include <pinterrupt.h>

#ifdef MARK_PIN
/** set pin to high and back to trace a time marker on oscilloscope */
#define MARK do{MARK_PIN=1;MARK_PIN=0;}while(0)
#else
#define MARK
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

int8_t commander(__idata char* cmd); /** cli handler */

void timer(void); /** timer handler called every second if enabled */
void timer_reset(void); /** restart timer counter */

uint8_t hpdl_test(void); /** test HPDL-1414 display */
void hpdl_write(uint8_t addr, uint8_t data); /** write character to HPDL-1414 display */

#endif
