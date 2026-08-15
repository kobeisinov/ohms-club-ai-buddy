# Why this library is vendored

This is Adafruit_SSD1306 **2.5.17** with two small local changes so it can
drive the **72 × 40** panel on the Ohm's Club workshop board. The official
library does not support this size, and there is no build-flag way to add it.

## What was changed

**1. `begin()` — added a 72×40 case.**

The library picks COM-pin and contrast settings from a lookup of known panel
sizes. 72×40 wasn't in the list, so it fell through to the "TBD" branch and
was configured as if it were a different panel.

```cpp
} else if ((WIDTH == 72) && (HEIGHT == 40)) {
  comPins  = 0x12;
  contrast = (vccstate == SSD1306_EXTERNALVCC) ? 0x10 : 0xCF;
}
```

**2. `display()` — added a column offset.**

A 0.42" module is a full SSD1306 with 128 columns of RAM, but only a
72-pixel-wide window is physically visible, and that window sits **centred**
in the RAM: (128 − 72) / 2 = **28**. Upstream always starts writing at column
0, so the image lands 28 columns to the left of the glass and pixels fall off
the edge.

```cpp
} else if (WIDTH == 72) {
  ssd1306_command1(SSD1306_PANEL72_COL_OFFSET);
  ssd1306_command1(SSD1306_PANEL72_COL_OFFSET + WIDTH - 1);
}
```

The offset is a compile-time constant so it can be tuned without editing this
file. Set it in `platformio.ini`:

```ini
-DSSD1306_PANEL72_COL_OFFSET=28
```

## Rules

- **Do not add `adafruit/Adafruit SSD1306` to `lib_deps`.** Two copies of the
  same library will conflict at link time.
- The library name in `library.properties` was changed to
  *"Adafruit SSD1306 (patched for 72x40 panels)"* so it's obvious in the
  PlatformIO dependency graph which copy is being used.
- Everything else is stock upstream, BSD-licensed — see `license.txt`.
