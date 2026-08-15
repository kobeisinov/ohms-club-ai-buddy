<p align="center">
  <img src="brand/svg/ohms-wordmark-blue.svg" alt="Ohm's Club" width="260">
</p>

<h1 align="center">OHMIE — build your own AI buddy</h1>

<p align="center">
  A half-day hardware workshop by <b>Ohm's Club</b>.<br>
  Take the Ω from our logo, put eyes on it, and give it a little life of its own.
</p>

---

## What you're building

**OHMIE** is a tiny creature that lives on the 0.42-inch screen of an ESP32-C3
board. He is the omega from the Ohm's Club mark, woken up: the arch became his
body, the apostrophe became his antenna, and the omega's feet stayed feet.

By the end of the session your OHMIE will:

- boot with an intro where the Ohm's Club logo turns into him,
- idle, blink, get bored, get sleepy, and doze off,
- let you step him through his moods (tap **BOOT**) or put him to sleep
  (hold **BOOT**), with an arrow on screen pointing out where that button is,
- and **react to the physical world** through a sensor you wire up yourself.

Everything he does is a few dozen lines of readable C++ that you can change.
That's the point — you leave with a pet you modified, not a demo you watched.

## What you need

- The **ESP32-C3 board with the onboard 0.42" OLED** (handed out at the door)
- A **USB-C cable that carries data** — a charge-only cable is the #1 time waster
- A laptop (macOS, Windows or Linux)
- A sensor module from the kit, plus jumper wires, for the last part
- About **3–4 hours**

No prior electronics experience is assumed. If you have never flashed a
microcontroller before, you are exactly who this was written for.

## Start here

| I want to… | Go to |
|---|---|
| Get set up and see OHMIE for the first time | **[docs/00-START-HERE.md](docs/00-START-HERE.md)** |
| Install the toolchain | [docs/01-setup-toolchain.md](docs/01-setup-toolchain.md) |
| Follow along with the workshop | [docs/02-workshop-runsheet.md](docs/02-workshop-runsheet.md) |
| Know which pin is safe to use | [docs/03-hardware-reference.md](docs/03-hardware-reference.md) |
| Wire up a specific sensor | [docs/04-sensor-catalog.md](docs/04-sensor-catalog.md) |
| Give OHMIE new behaviour | [docs/05-extending-ohmie.md](docs/05-extending-ohmie.md) |
| Fix something that's broken | [docs/06-troubleshooting.md](docs/06-troubleshooting.md) |

## Working with an AI agent

This repo is written to be handed to an AI coding agent alongside you.
**[AGENTS.md](AGENTS.md)** tells the agent everything about this board: the
real pin map, the five gotchas that break this hardware, and how to explain
things to someone new. `CLAUDE.md` points to the same file.

Open this folder in your agent-enabled editor and it will pick that up
automatically. Then you can ask things like:

> *"Add a mood where OHMIE looks dizzy, and trigger it when the tilt sensor fires."*

and get an answer that already knows GPIO5/6 are taken and the screen is 12
characters wide.

## Quick start (if you already have PlatformIO)

```bash
cd firmware/ohmie
pio run --target upload --target monitor
```

You should see the Ohm's Club mark wipe in, the omega wake up, and OHMIE say
hello. If not → [troubleshooting](docs/06-troubleshooting.md).

## Repo layout

```
firmware/ohmie/     the OHMIE firmware (PlatformIO project)
  src/main.cpp        intro, mood engine, main loop
  src/ohmie_face.h    how OHMIE is drawn        <- you edit this
  src/sensors.h       where your sensor plugs in <- you edit this
  lib/                patched SSD1306 for the 72x40 panel
docs/               the guides above
brand/              official Ohm's Club logo kit
AGENTS.md           instructions for AI agents
```

## Credits

Built for Ohm's Club. Logo kit and brand colours in `brand/`
(Ohm Blue `#6F9CCB` · Cream `#FAF8F1` · Ink `#1A1A17` · Paper `#FAF9F5`).

*made with solder & coffee.*
