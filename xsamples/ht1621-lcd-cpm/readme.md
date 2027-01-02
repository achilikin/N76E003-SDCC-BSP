<!-- omit in toc -->
# Simple HT1621 driver for 6-digit LCD display

- [Nuvoton N76E003 development board](#nuvoton-n76e003-development-board)
- [6-digit LCD](#6-digit-lcd)
	- [LCD Signal Mapping Description](#lcd-signal-mapping-description)
	- [Signal Legend](#signal-legend)
- [Wiring diagram:](#wiring-diagram)
- [Timer event calibration](#timer-event-calibration)
- [Supported commands:](#supported-commands)
- [Used code and data sizes](#used-code-and-data-sizes)

# Nuvoton N76E003 development board
Small Nuvoton N76E003 development board is used for the test app:

<img src="../../img/n76e003-small.jpg" width="400px"/>

This example counts pulses on P3.0 (triggered by the falling edge) and dispays counts per minute on the 6-digits LCD display (only 5 digits are used).

To count pulses pin interrupt is used.

Example uses single HPDL-1414 module, so has some limitations:
* No more than 255 pulses per second
* No more than 15300 pulses per minute (255 * 60)

# 6-digit LCD

Popular 6-digit LCD with 3 decimal points and battery charge indicator:

<img src="./img/lcd_front.jpg" width="800px"/>

Display's dimensions:

<img src="./img/dimensions.svg" width="800px"/>

[LCD frame STL](./img/lcd_frame.stl) file based on the dimensions.

## LCD Signal Mapping Description

This 16-pin, 6-digit 7-segment LCD uses a **4-common (1/4 duty)** multiplex structure. LCD segments are mapped to 6 bytes of HT1621 memory:

| buff addr | seg addr | data bit3 | data bit2 | data bit1 | data bit0 |
| --------- | -------- | --------- | --------- | --------- | --------- |
| 0x00      | 0        | 6A        | 6B        | 6C        | 6P        |
|           | 1        | 6F        | 6G        | 6E        | 6D        |
| 0x01      | 2        | 5A        | 5B        | 5C        | 5P        |
|           | 3        | 5F        | 5G        | 5E        | 5D        |
| 0x02      | 4        | 4A        | 4B        | 4C        | 4P        |
|           | 5        | 4F        | 4G        | 4E        | 4D        |
| 0x03      | 6        | 3A        | 3B        | 3C        | B1        |
|           | 7        | 3F        | 3G        | 3E        | 3D        |
| 0x04      | 8        | 2A        | 2B        | 2C        | B2        |
|           | 9        | 2F        | 2G        | 2E        | 2D        |
| 0x05      | 10       | 1A        | 1B        | 1C        | B3        |
|           | 11       | 1F        | 1G        | 1E        | 1D        |

## Signal Legend

<img src="./img/segments_map.svg" width="800px"/>

* **Digits (`1`–`6`):** Numbered from left to right.
* **Standard 7-Segment Labels (`A`, `B`, `C`, `D`, `E`, `F`, `G`):**
* `A` – Top horizontal segment
* `B` – Top-right vertical segment
* `C` – Bottom-right vertical segment
* `D` – Bottom horizontal segment
* `E` – Bottom-left vertical segment
* `F` – Top-left vertical segment
* `G` – Middle horizontal segment


* **Decimal Points (`4P`, `5P`, `6P`):** Located to the bottom-left of digits `4`, `5`, and `6`.
* **Battery Charge Indicator (`B1`, `B2`, `B3`):** Stacked vertically on the right side**:
* `B3` – Top charge bar
* `B2` – Middle charge bar
* `B1` – Bottom charge bar and battery body icon (both are labeled `B1` in the diagram)

# Wiring diagram:
```
             N76E003 small dev board pinout:
                        V D C R G
                        D A L S N
                        D T K T D
                        | | | | |
                 +---------------------+
              ---| 1 P0.5       P0.4 20|--- LCD LED (PWM3)
     UART0 TX ---| 2 P0.6       P0.3 19|---
     UART0 RX ---| 3 P0.7       P0.2 18|--- [ICP] CLK
   /RST [ICP] ---| 4 P2.0       P0.1 17|--- LCD DATA
       /PULSE ---| 5 P3.0       P0.0 16|--- LCD /WR
         MARK ---| 6 P1.7       P1.0 15|--- LCD /CS
          GND ---| 7 GND        P1.1 14|---
 DC 7-15V VIN ---| 8 VIN        P1.2 13|---
    DC 5V VDD ---| 9 VDD        P1.3 12|---
              ---|10 P1.5       P1.4 11|---
                 +---------------------+
                         | | | |
                         T R V G
                         X X D N
                         0 0 D D
```

To drive LED directly by PWM#3 pin, LED is connected to `LED+` signal using 180 Ohm resistor:

<img src="./img/lcd_back.jpg" width="800px"/>

# Timer event calibration

Exact value for timer event calibrated using MARK signal:
```
if (evt.type == EVT_TICK) {
    MARK; /* pulse MARK_PIN to measure tick cycle */
    ...

```
In this example magic number 236 provides period of 249.52ms:

<img src="./img/tick_calibration.png" width="800px"/>

# Supported commands:
Serial port speed must be set to 38400 baud.

* *reset* do soft reset
* *cpm* turn CPM output ON/OFF (ON by default)
* *lcd dump* dump LCD off-screen memory
* *lcd dot 1-3*	set precision: 1, 2, or 3, anything else turns dot off
* *lcd bat 0-3*	set battery level: 0 - off, 1 - low, 2 - medium, 3 - high
* *lcd map 0-11 xX* write raw 4bit value directly to HT1621 segment map memory
* *lcd raw 0-5 xXX* write raw 8bit hexadecimal value to LCD off-screen buffer
* *lcd print 0-65535* display given number on LCD
* *lcd led [0-100]* set backlight level, %, or prints current state if no % provided
* *lcd on|off* turn HT1621 and LCD on or off
* *lcd clear/fill* set all segments to 0 or 1

```
> help
VER: 2612.01
CMD:
    reset
    cpm  on|off
    lcd dump
    lcd dot 1-3
    lcd bat 0-3
    lcd map 0-11 xX
    lcd raw 0-5 xXX
    lcd print 0-65535
    lcd led [1-100]
    lcd on|off|clear|fill
```

# Used code and data sizes
```
   Name              Start    End  Size   Max Spare
   ---------------- ------ ------ ----- ----- -----------
   REG BANKS        0x0000 0x000F     2     4     2
   IDATA            0x0000 0x009D   158   256    98
   OVERLAYS                           3
   STACK            0x009E 0x00FF    98   248    98
   EXTERNAL RAM     0x0001 0x00cd   205   768   563 73.3% free
   ROM/EPROM/FLASH  0x0000 0x19e6  6631 18432 11801 64.0% free
```

