V0.2.3.16: WiFi radio power control using tested Arduino-Pico API.
Requires core supporting WiFi.powerOn(false), powerOff(), isPoweredOn().
APO blocked while radio powered; status reports powered and mode (-1 when off).
Startup and failed AP startup also power down radio.
No changes to ACT, keys, display layout or storage. Compile/hardware test pending.
