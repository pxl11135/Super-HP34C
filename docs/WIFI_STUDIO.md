# Wi-Fi Studio

[English / 日本語](WIFI_STUDIO_JP.md) · [Project](../README.md)

In RUN, enter `wifi on` or select Wi-Fi Studio and press ENTER. Connect to the AP `HP34C-SUPER` using the password configured in `studio.h`, then open the URL printed on the USB console. Use a trusted local connection only; change the shared default password before use. The HTTP server provides `/`, `/state`, `/key`, `/validate`, `/program`. Validation checks whitespace-separated key tokens, maximum 256 tokens and 4096 bytes. Upload clears the current program, enters tokens via the ACT key path and returns to RUN; a fault can leave a partial program. Save a backup first. Use `wifi off` to stop the AP and re-enable eligibility for APO. Library names are 1–16 ASCII letters, digits, underscores or hyphens.

Source: supplied V4.0.9.2 archive. Documentation review only; compilation and hardware testing not performed.
