# Build and installation — V4.0.9.2

[日本語](INSTALL_JP.md) | [Home](../README.md)

1. Install Arduino IDE and the Earle Philhower Arduino-Pico core. Select Raspberry Pi Pico 2 W. A core supporting RP2350 POWMAN is required; the exact tested core version is not recorded here.
2. Install Adafruit GFX Library, Adafruit SH110X and Adafruit SSD1306 using Library Manager, including dependencies. WiFi, WebServer, Wire and LittleFS are supplied by the core.
3. Open [the sketch](../firmware/ACT_Emulator_34C_V4_0_9_2/ACT_Emulator_34C_V4_0_9_2.ino). Keep the sketch directory and all headers together.
4. Verify (compile) before uploading. For initial USB flashing, hold BOOTSEL while connecting USB and use the IDE upload procedure. Disconnect the battery before USB programming unless the power path is verified safe.
5. Open the serial monitor at 9600 baud; check `status` and `romcheck`. Check the OLED, keyboard, RUN/PRGM switch, Wi-Fi and APO wake on hardware.

The supplied firmware embeds ROM data. No new build or hardware test was performed. Existing flash data may be affected by upload settings; back up first. Keep private pending third-party rights clearance. See [notices](THIRD_PARTY_NOTICES.md).
