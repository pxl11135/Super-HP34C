HP-34C Pico V0.1 experimental bring-up
Arduino IDE: Raspberry Pi Pico 2 W (Earle Philhower core). Install Adafruit GFX, Adafruit SH110X, Adafruit SSD1306 via Library Manager. USB serial 9600. OLED GP4 SDA, GP5 SCL, 3V3, GND. Default SH1106, command oled ssd1306 switches controller. ROM embedded; no load required. GPIO K1-K10 GP10-19, columns GP20,21,26,27,28. K8-K10 reserved/raw scan only. Physical map provisional, same positions as 31E for 2,+,ENTER,CLX. GP8/9 reserved; PRGM/RUN via serial only. No WiFi, APO or program persistence yet. ROM assembler produced 7168 words but four pages fail original CRC; not a validated calculator. Original CRC words retained. Arduino compile and hardware not tested. Do not use results for critical calculations. Commands help, status, romcheck, boot, matrix on/off, oled ssd1306/sh1106, speed original/turbo, prgm/run, key OCTAL. Source licenses retained separately; ROM source GPL-3.0-only, ACT core GPL-2.0-only. Private experimental use; review licensing before redistribution.

V0.1.1: Explicit setup/loop declarations and multiline loop to avoid Arduino prototype generation issue. Serial 9600.

V0.1.4: 100 kHz OLED bus, shared serial/OLED key-result snapshot, redraw only on changes, oled test/status diagnostics, CRLF and prompt, key pre-settle at turbo speed in both modes. Original mode idle speed retained; key execution is accelerated. ROM/core and provisional key mapping unchanged. Compile and hardware not verified.

V0.1.4: four-key bench mapping K1/C1=2, K2/C1=+, K1/C2=ENTER, K2/C2=CLX. Other physical positions disabled pending verification. Serial keys unchanged.

V0.1.4: shifted key aliases from Nonpareil 34c.kml and 34c.ncd.tmpl. Enter each operand separately (fix then 4, sto then 1). Each alias sends real ROM key presses. Hardware/ROM unchanged. Not compiled or hardware tested.
