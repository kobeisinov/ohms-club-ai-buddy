# 01 · Setting up the toolchain

You need **PlatformIO**, the tool that compiles your code and flashes it onto
the board. Pick the path that matches you.

- **Never used a terminal much?** → [Path A: VS Code](#path-a-vs-code-easiest)
- **Comfortable in a terminal?** → [Path B: command line](#path-b-command-line)

Either is fine. Path A gives you clickable buttons; Path B is faster once set
up. The workshop instructions show terminal commands, but every one of them
has a button equivalent in VS Code.

---

## Path A: VS Code (easiest)

1. Install **[Visual Studio Code](https://code.visualstudio.com/)**.
2. Open it, click the **Extensions** icon in the left sidebar (four squares).
3. Search for **PlatformIO IDE** and click **Install**. It's a big download
   (a few hundred MB) and takes a few minutes. Let it finish — it will say
   "PlatformIO IDE installed" and ask to reload.
4. **File → Open Folder** and choose the `firmware/ohmie` folder from this repo.
5. Wait for the little alien icon 👽 to appear in the left sidebar and for the
   status bar along the bottom to grow some new icons.

At the bottom of the window you now have:

| Icon | What it does |
|---|---|
| ✓ (checkmark) | **Build** — compile only, don't flash |
| → (arrow) | **Upload** — compile and flash to the board |
| 🔌 (plug) | **Serial Monitor** — see what the board is printing |
| 🗑 (bin) | Clean build files |

That's everything. When the workshop says
`pio run --target upload --target monitor`, that's **→** followed by **🔌**.

---

## Path B: command line

### macOS

The reliable way is `pipx`, which keeps PlatformIO in its own isolated
environment:

```bash
brew install pipx
pipx ensurepath
pipx install platformio
```

Then **open a new terminal window** (needed for `PATH` changes to apply) and
check:

```bash
pio --version
```

<details>
<summary><b>If you don't have Homebrew, or pipx isn't an option</b></summary>

You can install with pip instead, but on modern macOS you must add
`--break-system-packages`, otherwise you get an
`error: externally-managed-environment` message:

```bash
pip3 install --break-system-packages -U platformio
```

If `pio` still isn't found afterwards, call it as a module:

```bash
python3 -m platformio --version
```

and use `python3 -m platformio` everywhere the docs say `pio`.
</details>

### Linux

```bash
python3 -m pip install --user -U platformio
```

You'll likely need udev rules so you can access the board without `sudo`:

```bash
curl -fsSL https://raw.githubusercontent.com/platformio/platformio-core/develop/platformio/assets/system/99-platformio-udev.rules \
  | sudo tee /etc/udev/rules.d/99-platformio-udev.rules
sudo udevadm control --reload-rules && sudo udevadm trigger
```

Then log out and back in, or unplug and replug the board.

### Windows

Use **Path A (VS Code)** — it handles drivers and PATH for you and avoids a
lot of pain. If you really want the CLI, install Python from python.org with
*"Add Python to PATH"* ticked, then `pip install -U platformio`.

---

## "command not found: pio"

Very common, and not a real installation failure — it means the program exists
but your shell doesn't know where to find it. Try these in order:

**1. Call it by its full path.** PlatformIO usually installs to:

```bash
~/.platformio/penv/bin/pio --version
```

If that prints a version, you're installed and it's purely a PATH issue.
Add it permanently:

```bash
echo 'export PATH="$HOME/.platformio/penv/bin:$PATH"' >> ~/.zshrc
```

Then **open a new terminal window** — changes don't apply to the one you're in.

**2. Call it as a Python module.**

```bash
python3 -m platformio --version
```

If that works, just use `python3 -m platformio` in place of `pio` everywhere.

**3. Check you actually installed it.** `pip3 show platformio` should print
details. If it says "Package(s) not found", the install silently failed —
scroll back and look for an `externally-managed-environment` error.

---

## Verify everything works

From `firmware/ohmie/`:

```bash
pio run
```

This compiles without touching the board. First run downloads the ESP32
toolchain (a few minutes, one time only). Success looks like:

```
RAM:   [          ]   4.4% (used 14296 bytes from 327680 bytes)
Flash: [==        ]  21.5% (used 282308 bytes from 1310720 bytes)
========================= [SUCCESS] Took 27.53 seconds =========================
```

If you see that, you're ready. → **[Back to 00-START-HERE.md](00-START-HERE.md#step-3--plug-the-board-in)**
