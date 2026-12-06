# Power management

[English / 日本語](POWER_MANAGEMENT_JP.md) · [Project](../README.md)

Default APO is POWMAN after 60 seconds. Wi-Fi activity, faults, games and matrix diagnostics inhibit sleep. POWMAN is restricted to RUN calculator UI; if refused, SAFE standby is used. The firmware blanks the OLED, captures CPU/RAM and settings in `.uninitialized_data`, checksums the snapshot, configures SRAM retention and four GPIO wake channels (GP21/26/27/28), disconnects USB and requests power-down. ENTER is the recommended wake key. GP20 is not a POWMAN wake channel. On wake, an early routine checks CRC and normal setup restores the state. No flash writes are made by this path.

```mermaid
flowchart TD
 A[Idle 60 s] --> B{Safe to sleep?}
 B -- No --> A
 B -- Yes --> C[OLED off / snapshot / CRC]
 C --> D[SRAM retention / POWMAN]
 D --> E[ENTER wake]
 E --> F{CRC valid?}
 F -- Yes --> G[Restore CPU RAM and settings]
 F -- No --> H[Normal boot]
```

Development measurements (not a controlled same-condition comparison): normal 14.3 mA, POWMAN 0.756 mA, recovered 13.8 mA. At 24 MHz, contrast 16: 9.8 mA in a separate test. V4.0.9.2 cold-start clock is 48 MHz; contrast is 16. `clock 24` selects the lower clock; `apo report` reports warm recovery. These are historical prototype measurements, not new V4.0.9.2 validation.

Source: supplied V4.0.9.2 archive. Documentation review only; compilation and hardware testing not performed.
