# Command reference

[English / 日本語](COMMAND_REFERENCE_JP.md) · [Project](../README.md)

USB serial: 9600 baud. Send one command per line. The following is a practical reference; `help` lists additional shifted key aliases.

| Command | Function |
|---|---|
| `version`, `status`, `romcheck` | Firmware / CPU / ROM CRC |
| `clock 12/24/48/100/150` | Select one frequency in MHz; Wi-Fi off first |
| `clock status`, `clock default` | Report / restore original startup clock tree frequency |
| `contrast 0..255`, `contrast status` | Brightness |
| `apo on/off/status/now` | APO control |
| `apo safe/deep/powman`, `apo report` | Sleep mode / recovery |
| `apo time 60` | Timeout (5–3600 s) |
| `eyes on/off/test/status`, `eyes sleep` | Animation |
| `wifi on/off/status`, `usb status` | Communications |
| `battery`, `keyperf on/off/status` | Diagnostics |
| `menu`, `stack`, `calc`, `lib list`, `lib load NAME` | UI and library |
| `save`, `load`, `memstatus` | State storage |
| `memformat confirm` | Destructive format, only if FS unavailable |
| `oled status`, `oled test`, `oled 32` | Display diagnostics |
| `matrix on/off`, `key OCTAL` | Raw key diagnostics |
| `speed original/turbo`, `panel on/off` | Execution / panel |

Slash-separated alternatives are separate commands, not literal input.

Source: supplied V4.0.9.2 archive. Documentation review only; compilation and hardware testing not performed.
