# Super-HP34C

English | [日本語](README_JP.md)

### A 1979 Classic Reborn with Modern Technology

A modern revival of the Hewlett-Packard HP-34C programmable RPN calculator using a Raspberry Pi Pico 2 W, an OLED display, ACT emulation, Wi-Fi and advanced power management.

<p align="center"><img src="images/super34c_front.webp" width="340" alt="Super HP-34C completed calculator"></p>

## The story behind Super-HP34C

One day, I acquired a non-working HP-34C at an auction.

After taking it apart and investigating the fault, I found that the calculator's processor LSI had failed. The LED display also appeared to have bubbles inside it, and only four of its ten digits still lit up. With replacement parts difficult to obtain, restoring the original electronics was no easy task.

Yet there is something special about the build quality of classic HP calculators: the design of the enclosure, the tactile feel of the keys, and the solid presence of the calculator in your hand. It seemed far too good to leave unusable.

I began to wonder: could I bring this calculator back to life as a practical instrument while preserving everything that made it so satisfying to use?

I replaced the failed processor with a Raspberry Pi Pico 2 W, running the original HP-34C ROM through an ACT emulator, and substituted an OLED for the damaged LED display. The original enclosure and keyboard PCB were retained, without designing a custom replacement PCB.

Initially, my goal was simply to make the calculator work again. As development progressed, however, I found that enhancing its capabilities with modern technology was even more rewarding than restoring it to its original specification.

Faster calculations, low-power operation, Wi-Fi connectivity, a browser-based programming environment and a program library gradually became part of the project — capabilities beyond those available in 1979.

And so **Super-HP34C** was born.

The aim is to give a classic HP calculator a new lease of life through modern technology, while preserving its distinctive build quality and RPN operating experience.

## Features

- ACT processor emulation running HP-34C firmware
- Original keyboard and RUN/PRGM switch
- 128 × 32 OLED display with status and battery indicators
- Adjustable CPU clock and display contrast
- Wi-Fi access point and browser-based programming Studio
- USB serial interface and program library
- LittleFS persistent storage
- Automatic power-off with RAM retention and physical-key wake-up
- Additional games and display animations

## System architecture

```mermaid
flowchart TD
    K[Original HP-34C keyboard] --> P[RP2350 / Pico 2 W]
    S[RUN / PRGM switch] --> P
    P --> E[ACT emulator]
    R[HP-34C ROM] --> E
    E --> D[Display and calculator state]
    D --> O[SSD1306 OLED via I2C]
    P <--> F[LittleFS storage]
    P <--> W[Wi-Fi Studio]
    P <--> U[USB serial]
    B[3.7 V Li-Po battery] --> V[VSYS / power management]
    V --> P
```

This is a conceptual architecture diagram, not a wiring schematic. The ACT emulator executes the calculator ROM; the surrounding firmware handles modern hardware and extended features.

## Hardware specifications

| Item | Specification |
| --- | --- |
| Original calculator | HP-34C (1979) |
| Microcontroller | Raspberry Pi Pico 2 W / RP2350 |
| Cold-start CPU clock (V4.0.9.2) | 48 MHz |
| Display | SSD1306, 128 × 32, I2C |
| Keyboard | Original HP-34C keyboard matrix |
| Enclosure | Original HP-34C case |
| Battery | 3.7 V Li-Po |
| Interfaces | USB serial, Wi-Fi |
| Storage | LittleFS |
| Low-power mode | POWMAN with RAM retention |
| Firmware milestone | V4.0.9.2 (source revision) |

## Power management

A major objective was to reduce power consumption without sacrificing the original calculator experience. The calculator can enter a low-power state automatically and resume with its calculation state retained.

### Representative POWMAN measurements

| State | Measured current |
| --- | ---: |
| Active before sleep | 14.3 mA |
| POWMAN standby | 0.756 mA |
| Active after wake-up | 13.8 mA |

```mermaid
xychart-beta
    title "POWMAN test: measured current (mA)"
    x-axis [Active, Standby, Wake]
    y-axis "mA" 0 --> 16
    bar [14.3, 0.756, 13.8]
```

Standby current was approximately 95% lower than the active current in this test.

### OLED contrast experiment at 24 MHz

| Contrast setting | Measured current (mA) |
| ---: | ---: |
| 255 | 14.9 |
| 128 | 13.6 |
| 64 | 12.1 |
| 32 | 10.9 |
| 16 | 9.8 |
| 8 | 9.2 |
| 0 | 8.6 |

Contrast 16 and 24 MHz were used in the development test; V4.0.9.2 cold-start clock is 48 MHz. These measurements are from development tests; actual battery current depends on supply voltage, display contents and operating conditions. The contrast experiment and POWMAN test are separate measurements.

## Hardware integration

The original keyboard PCB and mechanical structure were retained. The Pico 2 W was installed inside the original enclosure, and the OLED was fitted behind a replacement smoked display window.

| Pico 2 W mounting | Original PCB wiring (development stage) |
| --- | --- |
| <img src="images/super34c_pico_mount.webp" width="300" alt="Pico mounting"> | <img src="images/super34c_pcb_wiring.webp" width="300" alt="PCB wiring"> |

| Internal assembly | OLED module |
| --- | --- |
| <img src="images/super34c_internal.webp" width="300" alt="Internal assembly"> | <img src="images/super34c_oled_module.webp" width="300" alt="OLED module"> |

| OLED installation | Display test |
| --- | --- |
| <img src="images/super34c_oled_mount.webp" width="300" alt="OLED installation"> | <img src="images/super34c_oled_test.webp" width="300" alt="Display test"> |

| Battery compartment | Completed enclosure |
| --- | --- |
| <img src="images/super34c_battery.webp" width="300" alt="Battery compartment"> | <img src="images/super34c_finished.webp" width="300" alt="Completed calculator"> |

These photographs document different stages of construction, rather than a complete assembly or battery safety guide.

## Wi-Fi Studio and extended functions

The built-in Wi-Fi access point provides a browser-based interface for working with calculator programs. A USB serial interface also provides access to configuration and development commands. The firmware includes a program library, additional games and display animations.

<p align="center"><img src="images/super34c_animation.webp" width="260" alt="Display animation"></p>

## Super-HP34C and Super-HP31E

Two vintage calculators were revived using modern microcontrollers, with different approaches to the display.

<p align="center"><img src="images/super34c_and_31e.webp" width="480" alt="Super HP-34C and Super HP-31E side by side"></p>

| Feature | Super-HP34C | Super-HP31E |
| --- | --- | --- |
| Microcontroller | Pico 2 W | Pico |
| Display | OLED | Original red LED |
| Original keyboard and enclosure | Retained | Retained |
| Wi-Fi | Yes | No |
| Programmable calculator | Yes | No |

Companion project: **[Super-HP31E](https://github.com/pxl11135/Super-HP31E)** — another revival, preserving the original red LED display.

## Project status and firmware

The supplied V4.0.9.2 source archive is included without code changes. No new compilation or hardware validation was performed for this package.

- [Firmware](firmware/ACT_Emulator_34C_V4_0_9_2/)
- [Build and installation](docs/INSTALL.md)

## Acknowledgments and licensing

Independent project, not endorsed by HP or Raspberry Pi. Original notices are retained. ROM redistribution, GPL compatibility and converted TODAY data permissions remain unresolved. Keep the repository private pending clearance.

## Technical documentation

- [Architecture](docs/ARCHITECTURE.md)
- [Hardware and assembly](docs/HARDWARE.md)
- [Power management](docs/POWER_MANAGEMENT.md)
- [User manual](docs/USER_MANUAL.md)
- [Wi-Fi Studio](docs/WIFI_STUDIO.md)
- [Command reference](docs/COMMAND_REFERENCE.md)
- [Third-party notices](docs/THIRD_PARTY_NOTICES.md)
- [Schematics and wiring](hardware/)
