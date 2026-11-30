# 💡 Ridy-10-Lite Smart Desk Lamp Core OS (ESP32-S3)

A high-precision, dual-channel LED lighting controller and smart desk lamp retrofit engineered around the **ESP32-S3** microcontroller and the stock **Ridy-10-Lite (X8-6R-21)** power stage. Built on a clean, modular C++ architecture using **PlatformIO** and the **Arduino** framework, this project transforms commercial consumer hardware with gamma-corrected Soft-Fade dimming, through-enclosure capacitive touch sensing, zero-fragmentation ring-buffer diagnostics, autonomous Multi-AP Wi-Fi roaming, distributed Climate Station synchronization with manual override protection, and wireless OTA firmware updates.

## 📸 Hardware & Web UI Gallery

| Stock PCB Retrofit (`X8-6R-21`) | ESP32-S3 Wiring & Type-C Mod | Embedded Dark-Mode Web Admin |
| :---: | :---: | :---: |
| ![PCB Retrofit](docs/pcb_retrofit.jpg) | ![ESP32-S3 Wiring](docs/wiring.jpg) | ![Web Admin UI](docs/web_ui.jpg) |

---

## 🎨 Lighting Engine & Capacitive Interaction (`LampController`)

- **Gamma-Corrected Soft-Fade & 3-Mode Color Cycle:**
  - **Mode 1 (Warm Relax — ~3000K):** Dedicated warm yellow channel (`Q2`).
  - **Mode 2 (Cool Focus — ~6000K):** Dedicated cool white channel (`Q1`).
  - **Mode 3 (Balanced Daylight — ~4500K):** Dual-channel mixing capped at `55%` duty cycle per rail (`MIX_CHANNEL_LIMIT`) to protect the `5V / 2A` power supply.
  - **Quadratic Gamma Curve & Soft-Fade:** Perceptually linear dimming paired with smooth exponential transitions (`FADE_SPEED_SWITCH` / `FADE_SPEED_DIMMING`).
- **Single-Electrode Gesture State Machine (`GPIO 1`):**
  - **Short Tap (`45 ms – 450 ms`):** Cycles through `Warm` → `Cool` → `Mix` → `Off`.
  - **Long Press (`> 450 ms`):** Engages continuous bidirectional dimming (`10%` – `100%`) with automatic direction reversal upon release.
  - **Manual Override Trigger:** Physical touch gestures automatically engage the session override lock (`OVERRIDE LOCKED`) when operating in *Climate Station Sync* mode, preventing automated scenes from overwriting user adjustments until the room is vacated.

## ⚡ Hardware Reverse-Engineering & Firmware Optimization

1. **MOSFET Gate Drive & PWM Frequency (`AO3400A`):** Configured the ESP32-S3 LEDC hardware timer to `1000 Hz` with `10-bit resolution (0–1023)` to eliminate camera/eye flicker while matching the `47 kΩ` series gate resistors (`R3`, `R2`) on the stock `AO3400A` MOSFETs (`Q1`, `Q2`) for negligible switching heat.
2. **Capacitive Touch Calibration & Hysteresis:** Tuned hardware measurement cycles (`touchSetCycles(0x0800, 0x1000)`), a 30-sample boot calibration routine (`calibrateTouch()`), a 4-sample moving average, and an asymmetric Schmitt-trigger hysteresis threshold (`+3500` ON / `< +2000` OFF) to prevent false air-gap triggers.
3. **Flash Wear-Leveling NVS State Persistence:** Uses a 3-second debounced lazy-save pipeline (`NVS_SAVE_DELAY_MS`) to commit brightness and active mode to non-volatile `Preferences` without wearing out SPI Flash sectors during smooth dimming sweeps.
4. **Zero-Fragmentation Ring-Buffer Logger (`SysLogger`):** Fixed-size static circular buffer (`12 entries × 84 chars`) streaming color-coded `INFO`, `WARN`, and `ERR` events simultaneously to `Serial` and the Web UI without dynamic heap allocation.
5. **Power Stage & USB Type-C Modernization:** Replaced the legacy micro-USB connector with **USB Type-C** (`5V / 2A`) tied into the `J3` / `U1 Pin 1` 5V rail.

## 🔒 Modular Network Stack, Web UI & Link API (`network/`)

The asynchronous network subsystem (`ESPAsyncWebServer` + `ArduinoJson`) is decoupled into dedicated modules hosting an embedded `PROGMEM` single-page app styled in the Core OS dark-graphite aesthetic (`#FC5A2C` Grapefruit & `#00BEFF` Cyan accents). See **[HowToUseWiFiOTA.md](HowToUseWiFiOTA.md)** for full setup and OTA instructions.

- **Multi-AP Wi-Fi Roaming, NTP & Watchdog (`NetManager`):** Scans the RF spectrum on boot and connects to the strongest of up to **6 saved SSIDs** stored in NVS, with automatic fallback to `RidyLamp-AP` (`192.168.4.1`), clean mDNS responder re-registration (`ridy-lamp.local`), POSIX timezone-aware NTP clock synchronization (`configTzTime`), and a 15-second non-blocking reconnect watchdog.
- **Dual Operating Modes & Manual Override Lock:** Supports NVS-persisted switching between **Climate Station Sync** (`stationSync = true`) and **Local Standalone** (`stationSync = false`), paired with a configurable **Manual Override Lock** (`man_ovr`) and Web UI reset control (`Reset Lock`).
- **HTTP Basic Authentication & Admin REST API (`web_api`):** Protects `/`, `/api/telemetry`, `/api/control`, `/api/config`, `/api/save`, and `/api/logs/clear` behind configurable credentials stored in NVS.
- **Extended Climate Station Link API (`link_api`):** Authenticated low-latency endpoint (`/api/link` via `X-Link-Key`) ingesting presence triggers (`presence`, `delay`), ambient illuminance (`BH1750` lux), room temperature/humidity (`SHT31`), and active scene profiles (`scene`, `scene_on`, `scene_mode`, `scene_bri`) from the external **ESP32-S3 Climate Station**, returning live lamp state along with `sync` and `ovr` lock flags.
- **Live Hardware Telemetry & ArduinoOTA:** Real-time monitoring of Wi-Fi RSSI, free/minimum heap watermarks, internal silicon temperature (`temperatureRead()`), live capacitive `Touch Delta (Δ)`, NTP local time, Climate Station link health, and password-protected Over-The-Air updates (`ridy-lamp.local`).

## 🔬 Hardware Research Notes: 1.28" Round TFT (`GC9A01`)

During hardware prototyping with a 7-pin `1.28" 240×240` round IPS module (`VER1.0`, `IC: GC9A01`) on **ESP32-S3-DevKitC-1 N16R8** via `LovyanGFX` (`SPI2_HOST`), the following hardware findings were documented for future assembly:

- **PCB Hardware Strapping (`R8`):** This board revision includes a populated pull-down resistor `R8` (`CS下拉电阻`) tying `CS` directly to `GND`, alongside an internal RC reset network. When driving this module, `pin_cs` must be set to `-1` (with the corresponding ESP32 GPIO left in high-impedance `INPUT` mode) and SPI configured to **`SPI_MODE3`**.
- **On-Board LDO (`U3`):** The display PCB integrates a 3.3V LDO (`U3`) and `100 Ω` (`101`) series damping resistors on all data lines (`SCL`, `SDA`, `DC`, `RST`), supporting `5V` on `VCC` with `3.3V` logic levels.
- **Octal PSRAM & GDMA Isolation (`N16R8`):** On ESP32-S3 modules equipped with Octal PSRAM (`R8`), full-screen `8-bit RGB332` sprites (`240 × 240 = 57.6 KB`) must be explicitly allocated in **Internal SRAM** (`canvas.setPsram(false)`) to avoid GDMA cache/bus contention during `pushSprite()`.
- **FPC Ribbon Fragility:** The frameless glass panel's FPC ribbon exit is sensitive to mechanical bending; if backlight LEDs illuminate (`LED+`/`LED-`) while digital SPI commands fail across all modes, the glass-to-FPC digital traces are damaged and the panel requires replacement.

## 🔌 Hardware Pinout & Interface Map

| Component / Signal | Stock PCB Point (`X8-6R-21`) | ESP32-S3 Pin | Technical Notes |
| :--- | :--- | :--- | :--- |
| **Power `+5V`** | Upper pad of jumper `J3` (or `U1 Pin 1`) | `5V (VIN)` | 5V / 2A rail (Schottky diode isolation recommended) |
| **Ground (`GND`)** | USB shield / `U1 Pin 8` | `GND` | Common system ground |
| **Cool White PWM** | White wire before `R3` (`47 kΩ` -> `Q1`) | `GPIO 4` | LEDC Channel 0 (`1 kHz`, 10-bit) |
| **Warm Yellow PWM** | Blue wire before `R2` (`47 kΩ` -> `Q2`) | `GPIO 5` | LEDC Channel 1 (`1 kHz`, 10-bit) |
| **Capacitive Touch** | Thick white wire from copper foil | `GPIO 1` | Hardware Touch1 (`0x0800` cycle tuned) |
| **TFT CS** *(Reserved)* | — | `GPIO 10` | SPI2 CS (`-1` if module has `R8` pull-down) |
| **TFT MOSI (`SDA`)** *(Reserved)* | — | `GPIO 11` | Hardware SPI2 MOSI |
| **TFT SCLK (`SCL`)** *(Reserved)* | — | `GPIO 12` | Hardware SPI2 CLK |
| **TFT DC** *(Reserved)* | — | `GPIO 13` | Data / Command select |
| **TFT RST** *(Reserved)* | — | `GPIO 14` | Hardware Reset |
| **I2C SDA** *(Spare / Fallback)* | — | `GPIO 8` | Reserved I2C SDA (`3.3V` logic) |
| **I2C SCL** *(Spare / Fallback)* | — | `GPIO 9` | Reserved I2C SCL (`3.3V` logic) |
| **UART TX** *(Spare / Fallback)* | — | `GPIO 17` | Reserved UART TX (`256000 baud`) |
| **UART RX** *(Spare / Fallback)* | — | `GPIO 18` | Reserved UART RX (`256000 baud`) |

## 📂 Modular Project Structure

```text
Ridy-10-Lite-ESP32S3/
├── platformio.ini              # Locked Espressif32 @ 6.7.0, libraries & OTA configuration
├── HowToUseWiFiOTA.md          # Wi-Fi provisioning, Multi-AP & ArduinoOTA documentation
├── LAMP_BEHAVIOR_UA.md         # Operating modes & Manual Override behavior specification (UA)
├── CLIMATE_STATION_PROMPT.md   # Technical integration brief for Climate Station hub
├── README.md                   # Project architecture & hardware documentation
└── src/
    ├── main.cpp                # Non-blocking loop and hardware module orchestration
    ├── config/
    │   └── config.h            # GPIO pinout, PWM parameters, NTP timezone & touch timings
    ├── display/
    │   ├── display_manager.h   # LovyanGFX GC9A01 SPI2 device & sprite interface
    │   └── display_manager.cpp # Internal SRAM RGB332 framebuffer & hardware test routines
    ├── lamp/
    │   ├── lamp_controller.h   # Lighting & touch controller interface
    │   └── lamp_controller.cpp # Gamma Soft-Fade, bidirectional dimming, override & NVS save
    ├── network/
    │   ├── net_manager.h       # Network core facade, NVS state, NTP & override lock logic
    │   ├── net_manager.cpp     # 6-AP roaming, mDNS responder, NTP sync, watchdog & OTA
    │   ├── web_api.h           # Admin REST API route registration
    │   ├── web_api.cpp         # Auth-protected Web UI, telemetry, control & config endpoints
    │   ├── link_api.h          # Climate Station Link API route registration
    │   ├── link_api.cpp        # Telemetry ingestion, scene sync & presence endpoint (/api/link)
    │   └── web_ui.h            # Embedded PROGMEM dark-mode Web Admin SPA & log console
    └── system/
        ├── sys_logger.h        # Zero-heap circular log buffer interface
        └── sys_logger.cpp      # 12-entry ring logger mirrored to Serial & Web UI
```

## 🚀 Roadmap: Stage 2 & Stage 3 Distributed Automation & HUD

- [x] **Stage 1 (Completed):** PCB reverse-engineering, USB-C retrofit, 10-bit dual-channel PWM, gamma Soft-Fade, bidirectional touch dimming, NVS state persistence, `SysLogger`, modular `network/` stack (`NetManager`, `web_api`, `link_api`), Web Admin UI, and ArduinoOTA.
- [x] **Stage 2A — NTP Time Synchronization (Completed):** Timezone-aware clock sync (`configTzTime`) for accurate log timestamps, Web UI clock display, and future round HUD rendering.
- [x] **Stage 2B — Extended Climate Station Link Protocol (Completed):** Expanded `/api/link` to ingest ambient illuminance (`BH1750` lux), room temperature/humidity (`SHT31`), and scene commands (`scene`, `scene_on`, `scene_mode`, `scene_bri`) from the **Climate Station** hub.
- [x] **Stage 2C — Dual Operating Modes & Manual Override Lock (Completed):** Web UI mode selector (`Climate Station` vs. `Local Standalone`) with NVS-persisted **Manual Override Lock** (`OVERRIDE LOCKED`) triggered by physical touch and auto-cleared upon room exit (`presence=0`).
- [ ] **Stage 2D — Climate Station Time/Lux Scenarios:** Implement multi-profile time-of-day and ambient lux scenes (*Day Focus*, *Evening Relax*, *Night Dim*) on the **Climate Station** hub with live scene pushing to the lamp.
- [ ] **Stage 2E — Round TFT HUD (`GC9A01`):** Activate the `240×240` `RGB332` Core OS circular dashboard upon replacement display installation (clock, active lighting arc, lux, temperature/humidity, and Wi-Fi status).
- [ ] **Stage 3 — ESP-NOW Low-Latency Peer-to-Peer Link:** Migrate real-time presence triggers, climate telemetry, and scene synchronization between **Climate Station** and **Ridy-10-Lite** from HTTP/TCP polling to direct **ESP-NOW** peer-to-peer packets for sub-10ms latency, lower RF power consumption, and router-independent operation (retaining Wi-Fi STA/AP for Web Admin UI, NTP, and OTA).
