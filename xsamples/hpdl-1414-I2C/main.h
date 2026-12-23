#ifndef MAIN_H
#define MAIN_H

#include <N76E003.h>

#ifdef MARK_PIN
/** set pin to high and back to trace a time marker on oscilloscope */
#define MARK do{MARK_PIN=1;MARK_PIN=0;}while(0)
#else
#define MARK
#endif

/** MCP23017 GPIOB bit 2 is connected to HPDL#0 WR pin */
#define HPDL_WR0 0x04
/** Placeholder for HPDL#1 WR pin connected to MCP23017 GPIOB bit 3 */
#define HPDL_WR1 0x08
/** Placeholder for HPDL#2 WR pin connected to MCP23017 GPIOB bit 4 */
#define HPDL_WR2 0x10
/** Placeholder for HPDL#3 WR pin connected to MCP23017 GPIOB bit 5 */
#define HPDL_WR3 0x20
/** Placeholder for HPDL#4 WR pin connected to MCP23017 GPIOB bit 6 */
#define HPDL_WR4 0x40
/** Placeholder for HPDL#5 WR pin connected to MCP23017 GPIOB bit 7 */
#define HPDL_WR5 0x80

#define HPDL_WR_MASK (HPDL_WR5 | HPDL_WR4 | HPDL_WR3 | HPDL_WR2 | HPDL_WR1 | HPDL_WR0)

int8_t commander(__idata char* cmd); /** cli handler */

void timer(void); /** timer handler called every second if enabled */
void timer_reset(void); /** restart timer counter */

#endif
