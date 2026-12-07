# Super-HP34C — User Manual

[日本語](USER_MANUAL_JP.md) | [Project](../README.md)

Firmware V4.0.9.2 · Manual V2.1

<img src="../images/super34c_front.webp" width="260" alt="Super-HP34C">

## 1. Basic operation

Set the physical PGM/RUN switch to RUN and turn on the calculator. Normal cold startup displays the eyes animation before the calculator screen.

| Function | Keys |
|---|---|
| Addition | `2 ENTER 3 +` |
| Division | `8 ENTER 2 ÷` |
| Fixed four decimals | `f A(FIX) 4` |
| Scientific notation | `f B(SCI) 4` |
| Engineering notation | `f GSB(ENG) 4` |
| Degrees / radians / grads | `g A` / `g B` / `g GSB` |

## 2. Opening the extended menu

Set RUN, switch power OFF, hold ENTER alone while switching power ON, then release ENTER when the menu appears. This is a cold-start operation, not an APO wake-up.

```mermaid
flowchart TD
 A[RUN and power OFF] --> B[Hold ENTER and switch ON]
 B --> C[Release ENTER at menu]
 C --> D[Select with plus or minus]
 D --> E[ENTER to confirm]
 E --> F[CLX to go back]
```

Use + for next, − for previous, ENTER to select and CLX to return. CLX at the main menu returns to the calculator.

| Menu order | Function |
|---|---|
| CALCULATOR | Normal calculator |
| STACK VIEW | T/Z/Y/X registers |
| SETUP | Speed and brightness |
| SYSTEM INFO | Version and speed |
| MEMORY | Flash filesystem and saved state |
| ENGINEERING | E24 table and resistor finder |
| Wi-Fi STUDIO | Start/stop Wi-Fi |
| PROGRAM LIBRARY | Load stored programs |
| BREAKOUT | Game |
| TODAY | Events by date |
| QUIZ | Quiz game |

## 3. Wi-Fi Studio

From the initial CALCULATOR menu selection, press + six times (or − five times), then ENTER. At `WiFi OFF ENTER:ON`, press ENTER again. Wait for `WiFi ON ENTER:OFF` and the IP address. Connect your phone or computer to `HP34C-SUPER` using the AP password `34Cstudio2026` (case-sensitive). Open `http://` followed by the displayed IP address in a browser. Keep the local Wi-Fi connection even if the device reports no Internet access.

Studio supports remote keys, editing, validation, program transfer, text files and library management. Back up the active program before transfer: it will be replaced. Do not switch power or PGM/RUN during transfer.

**Wi-Fi connection settings (V4.0.9.2)**

| Setting | Value |
|---|---|
| SSID | `HP34C-SUPER` |
| Password | `34Cstudio2026` |
| Typical URL | `http://192.168.4.1` |

Use the actual IP address displayed on the OLED. This password belongs to the calculator’s own access point, not your home Wi-Fi network.

To stop Wi-Fi, press ENTER at `WiFi ON ENTER:OFF` and wait for OFF. CLX only leaves the screen; it does not stop Wi-Fi. If necessary, cold restart (unsaved state may be lost), or use serial `wifi off`. Wi-Fi blocks APO and battery measurement. Use the fixed shared AP password only in a trusted environment.

## 4. Program library

Up to 32 programs; names 1–16 ASCII letters, digits, underscores or hyphens; source up to 4096 bytes and 256 tokens. Register programs using Studio.

Select PROGRAM LIBRARY, choose with +/−, press ENTER, then confirm `REPLACE PROGRAM?` with ENTER or cancel with CLX. Successful loading returns to the calculator. Execute using the program's corresponding label. `EMPTY - USE PC` means no stored programs. The device menu does not register or delete library entries.

## 5. Programming on the calculator

Switch to PGM and use original HP-34C programming operations. `f CLEAR PRGM` (CHS) clears the existing program; use with care. Returning to RUN triggers state saving. Example Studio source (one command per line):

```text
LBL A
x^2
R/S
```

In RUN, verify `3 A` produces 9. Refer to the original HP-34C manual for full ROM instruction details.

## 6. Setup and information

In SETUP, select SPEED, BRIGHTNESS or BACK using +/−. ENTER toggles ORIG/TURBO or increases brightness by 16, wrapping to 15 after the maximum. SYSTEM INFO shows version and speed; MEMORY shows filesystem and saved-state status. STACK VIEW shows T/Z/Y/X. CLX returns.

## 7. Engineering tools

E24 TABLE: +, − or ENTER switches between two pages; CLX returns.

R-FINDER: enter target resistance in ohms using digits and decimal point; ENTER searches. +/− browses candidates, showing combinations and error. ENTER or CLX returns from results to input. CLX clears input or returns if already empty.

## 8. Games and TODAY

Use RUN with Wi-Fi OFF.

- BREAKOUT: − moves left, + moves right, ENTER starts/advances, CLX exits to calculator.
- QUIZ: +/− selects true/false or multiple-choice format and level, ENTER confirms. ENTER pages through questions. For true/false, + means true and − false. For multiple choice, +/− selects an option and ENTER pages/confirms. Ten questions per round. CLX exits.
- TODAY: +/− changes the selected date digit, ENTER advances; after four digits, search begins. ENTER pages through results, +/− changes items. CLX returns to date selection; CLX again exits.

## 9. APO and battery

Default APO: 60 seconds, POWMAN. The display turns off when safe idle conditions are met. Physical ENTER wakes the calculator with calculation state retained; the wake key is not a calculation input. Wi-Fi prevents APO.

<img src="../images/super34c_battery.webp" width="240" alt="Battery compartment">

Battery indicator: zero to four bars; U means high VSYS (e.g. USB), ? means unavailable. This is an estimate, not a charging indicator. Use suitable Li-Po protection and charging circuitry and verify power wiring before connecting USB.

## 10. Saving state

RAM retention in POWMAN differs from physical power OFF. V4.0.9.2 does not write flash automatically during idle. RUN → PGM → RUN triggers state saving; use this for ROM settings such as FIX and verify after restart. Serial `save` is also available. Not all extension settings are guaranteed to persist across physical power-off.

## 11. Troubleshooting

| Symptom | Check |
|---|---|
| No menu | RUN, physical cold start, ENTER alone |
| No Wi-Fi | Wait for ON and rescan SSID |
| No Studio | AP connection, displayed IP, HTTP |
| No APO | Wi-Fi OFF and safe idle state |
| Empty library | Register via Studio; check filesystem |
| Display format resets | Try RUN → PGM → RUN to save |

## Source and verification

Based on V4.0.9.2 source: main sketch (setup, renderUI, uiKey, setProgramMode, apoIdle), studio.h, library.h, breakout32.h, quiz.h and today.h. Procedures are source-derived; no new hardware or compilation test was performed for this manual. Full original ROM instruction reference is outside its scope.
