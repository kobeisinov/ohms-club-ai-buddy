# 03 · Hardware reference

Everything about the board, in one place. When you're about to wire something
up, check this page first.

---

## The board

| | |
|---|---|
| **Chip** | ESP32-C3FN4 / FH4 — single-core 32-bit RISC-V @ 160 MHz |
| **Flash** | 4 MB built in |
| **Wireless** | 2.4 GHz Wi-Fi + Bluetooth 5 (LE), onboard ceramic antenna |
| **Screen** | 0.42-inch OLED, SSD1306 controller, **72 × 40 px**, monochrome |
| **USB** | USB-C, native USB (no separate serial chip) |
| **Logic level** | **3.3 V** |
| **Interfaces** | 2 × UART, 1 × I²C, 1 × SPI, 5 × ADC, 11 × GPIO/PWM |

---

## Pin map — the important table

> **Read this before wiring anything.**

| Pin | Also called | Status | Notes |
|---|---|---|---|
| **GPIO5** | A5, MISO | 🔴 **TAKEN** | OLED **SDA** — hardwired to the screen |
| **GPIO6** | MOSI | 🔴 **TAKEN** | OLED **SCL** — hardwired to the screen |
| **GPIO9** | "SCL" on silkscreen | 🔴 **TAKEN** | **BOOT button** |
| GPIO18 | USB D− | ⛔ **NEVER USE** | Breaks USB/serial |
| GPIO19 | USB D+ | ⛔ **NEVER USE** | Breaks USB/serial |
| **GPIO0** | A0 | ✅ free | analog or digital |
| **GPIO1** | A1 | ✅ free | analog or digital |
| **GPIO2** | A2 | ✅ free | analog or digital |
| **GPIO3** | A3 | ✅ free | analog or digital |
| **GPIO4** | A4 | ✅ free | analog or digital |
| **GPIO7** | SS | ✅ free | digital only |
| **GPIO8** | "SDA" on silkscreen | ✅ free | digital only — see warning below |
| **GPIO10** | | ✅ free | digital only |
| GPIO20 | RX | ⚠️ usable | only if you don't need hardware UART |
| GPIO21 | TX | ⚠️ usable | only if you don't need hardware UART |

**Good default choices:** GPIO2 and GPIO3 for a first sensor. GPIO0–4 if you
need analog.

### ⚠️ The silkscreen lies about I²C

The vendor's pinout diagram labels **GPIO8 as "SDA"** and **GPIO9 as "SCL"**,
because those are the ESP32-C3's *default* I²C pins.

**The onboard screen does not use them.** It is wired to **SDA = GPIO5,
SCL = GPIO6** — stated in the vendor's own wiring note
(*屏幕接线: SCL → GPIO6, SDA → GPIO5*).

Consequences you need to know:

- If you initialise I²C on pins 8/9, **the screen stays black** and nothing
  obviously errors. This wastes a lot of people's afternoon.
- **GPIO8 is genuinely free** for your own use, despite the "SDA" label.
- **GPIO9 is not free** — it's the BOOT button, regardless of the "SCL" label.
- Adding an *external* I²C sensor? Put it on the **same bus as the screen**
  (GPIO5/6) — I²C is designed for multiple devices sharing two wires. Just
  make sure it doesn't use address `0x3C`.

---

## Power pins

| Pin | What it is | Use for |
|---|---|---|
| **V3** | 3.3 V regulated output | Almost every sensor module |
| **V5** | 5 V straight from USB | Only modules that truly need 5 V |
| **GD / GND** | Ground | **Every** module needs this |

**Rules that keep your board alive:**

1. **Never connect more than 3.3 V to a GPIO pin.** The pins are not 5 V
   tolerant. A 5 V signal can permanently damage the chip.
2. If a module runs on **V5**, its output signal will also be ~5 V. It needs a
   voltage divider (two resistors) before touching a GPIO. Ask an organiser —
   this affects the ultrasonic module in particular.
3. **Most kit modules work fine on 3.3 V.** Start there. If a module seems
   dead on 3.3 V, then consider 5 V *and* the divider.
4. Total current from V3 is limited. One or two small sensors: fine. A relay,
   a motor, or a strip of LEDs: needs its own power supply.

---

## The two buttons

| Button | Pin | Can code read it? |
|---|---|---|
| **BOOT** | GPIO9 | ✅ **Yes** — active LOW, use `INPUT_PULLUP` |
| **RST / EN** | — | ❌ **No** — wired to the chip's hardware reset line |

BOOT is your one input button. Pressing RST reboots the board like a power
cycle; your program can never see it happen. If you want a second button,
wire a button module from the kit to a free GPIO.

Reading BOOT in code:

```cpp
pinMode(9, INPUT_PULLUP);
if (digitalRead(9) == LOW) {   // LOW means pressed
  // ...
}
```

---

## The screen

| | |
|---|---|
| Resolution | **72 × 40 pixels** |
| Controller | SSD1306, I²C address `0x3C` |
| Colour | Monochrome — a pixel is on or off |
| Text | Default font is 6 × 8 px → **12 characters per line, 5 lines** |

**Two things that catch people out:**

**1. It's 72×40, not a standard size.** The controller chip actually has RAM
for 128×64, but only a 72-pixel-wide window is physically visible, sitting
centred in that memory at column offset 28. The official Adafruit library
doesn't know this size, so this repo ships a patched copy in
`firmware/ohmie/lib/`. If your image looks shifted sideways, change **only**
this line in `platformio.ini`:

```ini
-DSSD1306_PANEL72_COL_OFFSET=28   ; try 26-30
```

**2. Text overflows silently.** Write 20 characters and you'll see the first
12; the rest just aren't there. It looks like a bug in your logic but it's
just the edge of the screen. Count your characters.

Useful coordinates:

```
(0,0) ────────────────── (71,0)
  │                         │
  │      72 x 40            │
  │                         │
(0,39) ───────────────── (71,39)
```

---

## Where the specs came from

The chip and board figures above are from the vendor's product listing for
this exact board (*ESP32C3 0.42" OLED development board, ceramic antenna,
4MB flash, 160 MHz, 2.4G Wi-Fi & BLE5, 2×UART / 5×ADC / 1×SPI / 1×I²C /
11×GPIO-PWM*), cross-checked against the pin diagram and its screen-wiring
note. If you have a visibly different board, the pin map may differ — flash
the firmware and read the serial log, which prints the pins it actually
found the screen on.
