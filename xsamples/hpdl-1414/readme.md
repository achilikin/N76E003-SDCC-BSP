<!-- omit in toc -->
# Driving HPDL-1414 Directly

- [Nuvoton N76E003 development board](#nuvoton-n76e003-development-board)
- [Wiring diagram:](#wiring-diagram)
- [Supported commands:](#supported-commands)
	- [cpm](#cpm)
	- [hpdl](#hpdl)
- [Used code and data](#used-code-and-data)

# Nuvoton N76E003 development board
Small Nuvoton N76E003 development board is used for the test app:

<img src="../../img/n76e003-small.jpg" width="400px"/><img src="../../img/schematics-small-board.svg" width="440px"/>

This example counts pulses on P3.0 (triggered by the falling edge) and dispays counts per minute on the single HPDL display directly conned to Nuvoton I/O.

Example limitations:
* No more than 255 pulses per second
* No more than 15300 pulses per minute (255 *60)
* No more than 9999 pulses per minute will be displayed (4 digits: limitation of the HPDL-1414)

# Wiring diagram:
```
                        V D C R G
                        D A L S N
                        D T K T D
                        | | | | |
                 +---------------------+
           NC ---| 1 P0.5       P0.4 20|--- HPDL D0
     UART0 TX ---| 2 P0.6       P0.3 19|--- HPDL D1
     UART0 RX ---| 3 P0.7       P0.2 18|--- [ICP] CLK
    RST [ICP] ---| 4 P2.0       P0.1 17|--- HPDL D2
        PULSE ---| 5 P3.0       P0.0 16|--- HPDL D3
         MARK ---| 6 P1.7       P1.0 15|--- HPDL D4
          GND ---| 7 GND        P1.1 14|--- HPDL D5
 DC 7-15V VIN ---| 8 VIN        P1.2 13|--- HPDL D6
    DC 5V VDD ---| 9 VDD        P1.3 12|--- HPDL A0
      HPDL WR ---|10 P1.5       P1.4 11|--- HPDL A1
                 +---------------------+
                         | | | |
                         T R V G
                         X X D N
                         0 0 D D

                 +---------------------+
           D5 ---| 1       +-+       12|--- D6
           D4 ---| 2       |3|       11|--- D3
          /WR ---| 3       |2|       10|--- D2
           A1 ---| 4       |1|        9|--- D1
           A0 ---| 5       |0|        8|--- D0
          VCC ---| 6       +-+        7|--- GND
                 +---------------------+
```

# Supported commands:
```
> help
VER: 2612.01 (4451 bytes)
CMD:
    reset
    cpm  on|off
    hpdl @ACCCC
    hpdl $addr $char
    hpdl test on|off
```
## cpm
Turns CPU output to the serial port ON/OFF.

Output id ON by default.

## hpdl
Note: left-to-right addressing is used in this example, so the leftmost position is 0 and the rightmost is 3.

``hpdl @ACCCC`` will display charater(s) C starting from address A. Fr example, ``hpdl @01234`` will display ``1234``, ``hpdl @3.`` will set right-most character to ``.``, so ``123.`` will be displayed.

``hpdl $addr $char`` displays the given character at the given address. For example, ``hpdl 2 F`` will display ``F`` at address 2.

``hpdl test on|off`` toggles test mode ON and OFF. When test mode is ON, display will cycle between ``OOOO``, ``****`` and ``....`` strings testing all LED segments.

# Used code and data
```
   Name              Start    End  Size   Max Spare
   ---------------- ------ ------ ----- ----- -----------
   REG BANKS        0x0000 0x000F     2     4     2
   IDATA            0x0000 0x0091   146   256   110
   OVERLAYS                           2
   STACK            0x0092 0x00FF   110   248   110
   EXTERNAL RAM     0x0001 0x00c7   199   768   569 74.1% free
   ROM/EPROM/FLASH  0x0000 0x103a  4155 18432 14277 77.5% free
```

