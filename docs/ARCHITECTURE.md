# Architecture

[English / 日本語](ARCHITECTURE_JP.md) · [Project](../README.md)

The RP2350 executes a software model of the ACT/Woodstock processor, not native HP instructions. `act_core.h` defines 14-digit registers, a 256-entry RAM configuration and banked ROM addressing. `rom34c.h` supplies an 8192-word address image. `boot()` resets the core, copies the image and executes 50,000 cycles. `words()` updates external flag 3 from RUN/PGM and calls `woodstock_execute_cycle()`. The key handshake waits for the original ROM's idle state, injects a key and releases it. Display text is decoded from A/B registers; the OLED renderer adds status information independently of the ROM. The main loop services USB, Wi-Fi, battery, physical keys and ACT execution; games and static menus have separate UI paths.

## System diagram
```mermaid
flowchart TD
 K[Original keyboard] --> S[Matrix scanner / key handshake]
 U[USB console] --> S
 W[Wi-Fi Studio] --> S
 S --> A[ACT emulator]
 R[HP-34C ROM image] --> A
 A --> D[Display register decoder]
 D --> O[SSD1306 OLED]
 A <--> M[CPU registers and RAM]
 M <--> F[LittleFS snapshots]
 M <--> P[POWMAN retained SRAM]
```

## Persistence
`MemoryImage` contains CPU state, RAM, sequence and CRC. LittleFS alternates `/34c-a.bin` and `/34c-b.bin`, verifies writes and chooses the latest valid image at boot. Unchanged RAM skips writes. Saving occurs explicitly or on PGM-to-RUN transition, not on idle. Cold boot clears the stack after loading saved state; POWMAN warm recovery restores the captured CPU and RAM instead. Program library files are separate source text, not RAM snapshots.

Source: supplied V4.0.9.2 archive. Documentation review only; compilation and hardware testing not performed.
