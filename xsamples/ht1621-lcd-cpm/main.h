#ifndef MAIN_H
#define MAIN_H

#include <N76E003.h>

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

#define PWM_CHANNEL 3 /* P0.4 */

void set_pwm_duty(uint8_t duty);

void timer(void); /** timer handler called every second if enabled */

int8_t commander(__idata char* cmd); /** cli handler */

#endif
