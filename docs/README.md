# WS2812 LED Controller (ESP8266 + FastLED)

[English](README.md) | [Русский](README_RU.md)

ESP8266 firmware for a 58-LED WS2812 strip. Web UI, 11 effects, color modes (static / palette), speed, scale, fade, direction, WiFi manager, Captive Portal, EEPROM storage, bilingual UI (EN/RU).

## Features

- 11 effects: Color, Cyclone, Breath, Wave, Center Pulse, Color Wave, Spectrum, Fire, Matrix, Plasma, Fireflies
- 2 color modes: static HSV color, palette (7 built-in)
- Speed, scale, fade (0-100% of strip length), direction
- Web UI with per-effect settings (only relevant controls shown)
- WiFi manager: up to 5 saved networks, scan, add, remove
- Captive Portal for initial WiFi setup
- EEPROM storage: settings (2 min autosave), language (2 min), WiFi networks
- Bilingual UI (English / Russian), saved in EEPROM after 2 min of use
- Static IP last octet 125 if free, fallback to DHCP

## Hardware

| Component | Note |
|-----------|------|
| ESP8266 (NodeMCU / Wemos D1 Mini) | 4 MB flash |
| WS2812B strip, 58 LEDs | 5V, ~3.5A at full brightness |
| Power supply 5V >= 4A | common GND with ESP8266 |
| 330 Ohm resistor | in series with data line |

### Wiring

```text
ESP8266 GPIO14 (D5) --[330 Ohm]-- DIN strip
ESP8266 GND         ------------- GND strip and PSU
PSU 5V              ------------- 5V strip
```

## Build

1. Install Arduino IDE with ESP8266 core.
2. Install FastLED library.
3. Open `ws2812_controller.ino`.
4. Select board (NodeMCU 1.0 or generic with 4MB flash, DIO, 40MHz).
5. Upload.

## Usage

1. On first boot: AP `LED-Control` (password `12345678`), connect and open `http://192.168.4.1`.
2. Enter WiFi SSID/password, save, reboot.
3. After reboot: open the IP shown in Serial Monitor (115200 baud).
4. Main page: `http://<ip>/`. WiFi manager: `http://<ip>/wifi`.

## Project structure

```text
.
├── ws2812_controller.ino   # setup and loop
├── config.h                # pins, EEPROM, timers
├── globals.h / globals.cpp # global variables and effect metadata
├── palettes.h / .cpp       # color palettes
├── helpers.h / .cpp        # color helpers, fade percent
├── effects.h / .cpp        # effect functions
├── storage.h / .cpp        # EEPROM storage
├── web.h / .cpp            # HTML pages
├── handlers.h / .cpp       # HTTP handlers
├── wifi_setup.h / .cpp     # AP mode and captive portal
├── docs/
│   ├── README.md           # this file (EN)
│   └── README_RU.md        # Russian version
├── LICENSE                 # GPL-3.0
└── .gitignore
```

## HTTP API

All parameters are passed via GET, response is `OK`.

| Endpoint | Parameter | Description |
|----------|-----------|-------------|
| `/` | - | Main control page |
| `/meta` | - | Effect metadata JSON |
| `/effect` | `val=0..10` | Select effect |
| `/color` | `r,g,b` (0..255) | Static color (RGB) |
| `/hsv` | `h,s,v` (0..255) | Static color (HSV) |
| `/colorMode` | `val=0..1` | 0 = static, 1 = palette |
| `/palette` | `val=0..6` | Select palette |
| `/speed` | `val=1..200` | Speed, % |
| `/scale` | `val=1..50` | Scale |
| `/fade` | `val=0..100` | Fade tail, % of strip length |
| `/dir` | `val=0..1` | Reverse direction |
| `/lang` | `val=0..1` | 0 = EN, 1 = RU |
| `/wifi` | - | WiFi manager page |
| `/wifi/list` | - | Saved networks JSON |
| `/wifi/add` | `ssid,pass` | Add network |
| `/wifi/remove` | `i` | Remove network by index |
| `/wifi/scan` | - | Scan networks JSON |

## Effects

| N | Name | Description |
|---|------|-------------|
| 0 | Color | Solid fill from HSV or palette |
| 1 | Cyclone | Moving dot with fade tail |
| 2 | Breath | Smooth linear brightness change |
| 3 | Wave | Sine brightness wave |
| 4 | Center Pulse | Wave from center |
| 5 | Color Wave | Hue wave along the strip |
| 6 | Spectrum | Segments of palette / rainbow |
| 7 | Fire | Noise-based fire |
| 8 | Matrix | Random falling drops |
| 9 | Plasma | Sum of sines |
| 10 | Fireflies | Wandering dots |

## Palettes

| N | Name | Character |
|---|------|-----------|
| 0 | Rainbow | Classic rainbow |
| 1 | RainbowStripe | Striped rainbow |
| 2 | Cloud | Blue / white clouds |
| 3 | Party | Colorful party |
| 4 | Lava | Lava (red-orange) |
| 5 | Ocean | Ocean (blue-green) |
| 6 | Fireplace | Warm fireplace: dark red, red, orange, amber, no white |

## Known limitations

- `ColorFromPalette` in FastLED accepts an 8-bit index (0-255), so the palette is cyclic. For a smooth gradient across the strip, the step is 1 per LED (58 LEDs = 58 adjacent values). The palette "movement" is a shift that grows via `stepAcc()`.
- `scale` intentionally does not affect palette and rainbow in color modes, otherwise at `scale > 4` the `pos * scale` index is truncated to 8 bits and causes jumps. `scale` works only in "Wave" and "Center Pulse".
- At `speed = 200%` some effects may skip frames. This is normal, reduce the speed.
- Fade is specified in percent of strip length: 0% = 1-3 pixels tail, 100% = full strip tail.

## License

GNU General Public License v3.0 (GPL-3.0). See `LICENSE`.

## Acknowledgments

- [FastLED](https://github.com/FastLED/FastLED) - addressable LED library.
- ESP8266 community for the platform.