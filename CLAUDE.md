# CLAUDE.md

The full instructions for this project live in **[AGENTS.md](./AGENTS.md)**.
Read that file first — it contains the pin map, the known hardware gotchas,
and the house style for this codebase.

Quick orientation while you fetch it:

- **Hardware:** ESP32-C3 with an onboard 0.42" **72×40** SSD1306 OLED.
- **Screen pins:** SDA = **GPIO5**, SCL = **GPIO6**. *Not* the 8/9 printed on
  the vendor pinout — that trips everyone up.
- **Button:** BOOT = GPIO9, active LOW. RST cannot be read from code.
- **Free pins:** GPIO0–4 (analog capable), GPIO7, GPIO8, GPIO10.
- **Build:** `cd firmware/ohmie && pio run --target upload --target monitor`
- **Participants edit:** `src/sensors.h` and `src/ohmie_face.h`.
- **Audience:** beginners. One command at a time, explain why.
