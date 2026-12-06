# Hardware and assembly

[English / 日本語](HARDWARE_JP.md) · [Project](../README.md)

| Signal | GPIO |
|---|---|
| OLED SDA / SCL | GP4 / GP5 |
| PGM/RUN | GP2 (open=PGM, GND=RUN) |
| K1–K7 | GP10–16 |
| K8–K10 (raw scan) | GP17–19 |
| C1–C5 | GP20,21,26,27,28 |

OLED: SSD1306 128×32, 100 kHz I2C, address 0x3C with 0x3D fallback. Use 3.3 V logic. The prototype reuses the original keyboard PCB and enclosure. Battery supply is 3.7 V Li-Po through the original switch to VSYS; use a protected cell and appropriate external charging arrangement. Do not assume USB connection safely charges the cell; disconnect battery before USB unless power-path isolation is verified. Verify continuity and switch polarity before power-up. The upper matrix rows are marked provisional in source comments; verify against the actual keyboard.

![PCB wiring](../images/super34c_pcb_wiring.webp)
![OLED installation](../images/super34c_oled_mount.webp)

Source: supplied V4.0.9.2 archive. Documentation review only; compilation and hardware testing not performed.
