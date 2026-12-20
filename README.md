# Smart Home Energy Monitoring System

An end-to-end Internet of Things (IoT) energy monitoring project built with **ESP32 (Wokwi Simulation)**, **HiveMQ MQTT**, **Node-RED**, and **FlowFuse Dashboard 2.0**. The system continuously simulates electrical load current, computes instantaneous power and cumulative energy consumption, publishes real-time JSON telemetry over MQTT, detects high-load and overload conditions across three operating bands, and monitors stream freshness with a 10-second stale-data watchdog.

> **Simulation Disclaimer:** This is an educational IoT simulation, **not** a calibrated or certified electricity meter. A rotary potentiometer on `GPIO34` simulates current variation — it is **not** a physical current transformer (e.g., SCT-013). Mains voltage is assumed constant at `230.00 V` with unity power factor (`PF = 1.0`).

---

## Project Demonstrations and Resources

| Resource | Link | Access Scope |
|----------|------|--------------|
| **Wokwi ESP32 Simulation** | https://wokwi.com/projects/483940948860466177 | Public online simulation |
| **Original Reference Wokwi Project** | https://wokwi.com/projects/483921658631108609 | Public (MQTT topic namespace source) |
| **Node-RED Dashboard 2.0** | `http://localhost:1881/dashboard/energy` | **Localhost only** — accessible only when Node-RED is running on your computer |
| **Node-RED Workspace (Flow Editor)** | `http://localhost:1881/#flow/shem00000000tab1` | **Localhost only** — accessible only when Node-RED is running on your computer |
| **HiveMQ WebSocket Client** | https://www.hivemq.com/demos/websocket-client/ | Public browser MQTT inspector |

> **Important:** The Node-RED Dashboard and Workspace links use `localhost:1881` and are **not publicly accessible URLs**. Start Node-RED locally using [`node-red/start-dashboard.bat`](node-red/start-dashboard.bat) or `npm start` inside `node-red/` before opening them.

---

## Table of Contents

1. [Project Overview & Abstract](#1-project-overview--abstract)
2. [Objectives](#2-objectives)
3. [Key Features](#3-key-features)
4. [System Architecture & Data Flow](#4-system-architecture--data-flow)
5. [Hardware & Software Requirements](#5-hardware--software-requirements)
6. [ESP32 Configuration & Firmware](#6-esp32-configuration--firmware)
7. [Potentiometer-Based Current Simulation](#7-potentiometer-based-current-simulation)
8. [Wi-Fi Connectivity](#8-wi-fi-connectivity)
9. [MQTT Communication (HiveMQ)](#9-mqtt-communication-hivemq)
10. [MQTT Topic & JSON Telemetry Structure](#10-mqtt-topic--json-telemetry-structure)
11. [Node-RED Data Processing](#11-node-red-data-processing)
12. [Dashboard Features & Readings](#12-dashboard-features--readings)
13. [Energy Consumption Calculation](#13-energy-consumption-calculation)
14. [Three-Level Load & Overload Detection](#14-three-level-load--overload-detection)
15. [Stale-Data Monitoring & Connection Status](#15-stale-data-monitoring--connection-status)
16. [Setup & Installation Instructions](#16-setup--installation-instructions)
17. [Wokwi Simulation Instructions](#17-wokwi-simulation-instructions)
18. [Node-RED Setup & Flow Import Instructions](#18-node-red-setup--flow-import-instructions)
19. [Testing & Verification](#19-testing--verification)
20. [Project Screenshots](#20-project-screenshots)
21. [Limitations](#21-limitations)
22. [Future Improvements](#22-future-improvements)
23. [Repository Structure](#23-repository-structure)
24. [Author & License](#24-author--license)

---

## 1. Project Overview & Abstract

Traditional household electricity meters report cumulative consumption monthly, giving occupants no live feedback on instantaneous load or sudden consumption spikes. This project demonstrates a complete, low-cost IoT telemetry pipeline:

```text
Wokwi ESP32 (GPIO34 Potentiometer) → Wokwi-GUEST Wi-Fi → HiveMQ MQTT Broker → Node-RED → FlowFuse Dashboard 2.0
```

An ESP32 DevKit reads a 12-bit analog potentiometer (`0–4095`) on `GPIO34`, maps the reading to simulated load current (`0–30 A` in the hardened repository firmware), calculates estimated active power (`P = V × I` at assumed `230 V`, `PF = 1.0`), integrates energy over elapsed time (`kWh`), and publishes JSON payloads every `2 seconds` to `broker.hivemq.com:1883`. Node-RED parses and validates every payload, runs three-band load classification (`NORMAL`, `HIGH`, `OVERLOAD`), monitors broker connectivity independently from publisher liveness, triggers a `10-second` stale-data watchdog, and renders live gauges, KPIs, alerts, and a Power-vs-Time line chart in **FlowFuse Dashboard 2.0**.

---

## 2. Objectives

- Simulate dynamic household load current safely on an ESP32 using a potentiometer on `GPIO34`.
- Estimate active power (`W`) and cumulative energy (`kWh`) in real time.
- Transmit structured JSON telemetry reliably over MQTT (`HiveMQ`, QoS `0`) every `2 seconds`.
- Validate incoming payloads and handle malformed or out-of-range messages gracefully in Node-RED.
- Build a responsive **FlowFuse Dashboard 2.0** interface (`@flowfuse/node-red-dashboard`, not the deprecated classic dashboard).
- Implement real threshold-based three-level load classification (`NORMAL`, `HIGH`, `OVERLOAD`) with edge-triggered toast notifications.
- Accurately separate **Node-RED ↔ HiveMQ** broker status from **ESP32 publisher liveness** and **10-second data freshness**.

---

## 3. Key Features

- **Real-Time Telemetry Pipeline:** Live updates every `~2 seconds` from Wokwi ESP32 to Dashboard 2.0.
- **Hardened ESP32 Connectivity:** One-time `WIFI_STA` initialization, `WiFi.setSleep(false)`, Wi-Fi disconnect reason event logging, exponential backoff (`2s → 4s → 8s → 16s → 30s`), stable per-boot MQTT Client ID, and strict Wi-Fi gating before MQTT attempts.
- **Strict Payload Validation & Error Handling:** Drops non-object, missing-field, `NaN`, negative, and out-of-range payloads without crashing the dashboard; catches malformed JSON via a dedicated `catch` node.
- **Modern Dashboard 2.0 Interface:** Half-circle needle gauges (`A`, `V`, `W`), fixed-precision numerical readouts, dedicated Energy Monitor KPI card (`kWh`, `Wh`, Peak/Average Power), smooth live Power-vs-Time line chart, and diagnostics panel.
- **Three-Level Overload Detection:** Automated classification across `NORMAL` (`0–14.99 A`), `HIGH` (`15–20.00 A`), and `OVERLOAD` (`> 20–30.00 A`), with dynamic gauge highlighting, banner alert, and edge-triggered red/green notifications.
- **Three-Layer Connection Diagnostics:** Independently reports `MQTT CONNECTED/DISCONNECTED`, `DATA LIVE / ESP32 PUBLISHER INACTIVE`, and `DATA STALE (>10s)` — never displaying a healthy status solely because Node-RED's subscriber is connected.

---

## 4. System Architecture & Data Flow

```mermaid
flowchart LR
    subgraph WOKWI["Wokwi ESP32 Simulation"]
        POT["Potentiometer\n(Simulated Current Proxy)"] -->|"0–3.3 V Analog\nGPIO34 (ADC1_CH6)"| ESP["ESP32 DevKit\nPubSubClient\nV = 230 V, PF = 1.0"]
    end

    subgraph CLOUD["HiveMQ Public MQTT Broker"]
        BROKER["broker.hivemq.com\nTCP: 1883 | WS: 8000 / 8884 TLS\nTopic: smart-home-energy/\n483921658631108609/data"]
    end

    subgraph NODERED["Node-RED Runtime (Port 1881)"]
        MQTTIN["MQTT In (QoS 0, UTF-8)"] --> JSON["JSON Parser"]
        JSON --> VAL["Validate & Extract\n+ 3-Band Overload"]
        JSON -.->|"Error"| CATCH["Catch Node"]
        VAL -.->|"Error"| CATCH
        MQTTIN -.->|"Status"| STAT["Broker Status Map"]
        VAL -->|"Heartbeat"| WDG["10s Stale Watchdog"]
        WDG --> WDG_FN["Stale Alert Handler"]
        VAL --> FMT["Format Readouts\n& 3-Layer Status"]
        WDG_FN --> FMT
        STAT --> FMT
        CATCH --> FMT
    end

    subgraph DASH["FlowFuse Dashboard 2.0"]
        BANNER["Executive Status Banner\n& Overload/Stale Alerts"]
        GAUGES["Gauges: A | V | W"]
        NUMS["Numerical Readouts\n+ Energy KPI Card (kWh)"]
        CHART["Real-Time Power Chart"]
        DIAG["3-Layer Diagnostics"]
        TOAST["Edge-Triggered Toast\n(Red Alert / Green Recovery)"]
    end

    ESP -->|"Wokwi-GUEST Wi-Fi\nJSON every 2 s"| BROKER
    BROKER -->|"TCP 1883"| MQTTIN
    VAL --> GAUGES
    VAL --> CHART
    VAL --> BANNER
    VAL --> TOAST
    FMT --> NUMS
    FMT --> DIAG
    WDG_FN --> BANNER
    WDG_FN --> TOAST
    STAT --> BANNER
```

*(Editable Mermaid source is also stored in [`documentation/architecture.mmd`](documentation/architecture.mmd).)*

---

## 5. Hardware & Software Requirements

### Simulated Hardware (`wokwi/`)
| Component | Specification | Purpose |
|-----------|---------------|---------|
| Microcontroller | ESP32 DevKit (`board-esp32-devkit-c-v4`) | ADC sampling, calculations, Wi-Fi & MQTT client |
| Input Proxy | Rotary Potentiometer | Varies analog voltage (`0–3.3 V`) on `GPIO34` (`ADC1_CH6`) |

### Software & Platforms
| Component | Version / Details |
|-----------|-------------------|
| Simulation Platform | Wokwi Online Simulator |
| ESP32 Libraries | `WiFi.h` (ESP32 core), `PubSubClient` |
| MQTT Broker | HiveMQ Public Broker (`broker.hivemq.com`) |
| Runtime | Node.js (tested on `v26.15.1`) & npm (`11.21.3`) |
| Backend Engine | Node-RED (`v5.0.11`) |
| Dashboard Package | `@flowfuse/node-red-dashboard` (`^1.40.1`, runtime `1.41.0`) |
| Browser | Chrome / Edge / Firefox |

---

## 6. ESP32 Configuration & Firmware

Source file: [`wokwi/sketch.ino`](wokwi/sketch.ino) | Circuit file: [`wokwi/diagram.json`](wokwi/diagram.json) | Library list: [`wokwi/libraries.txt`](wokwi/libraries.txt)

| Pin / Setting | Value | Notes |
|---------------|-------|-------|
| Board | `ESP32 DevKit` | `board-esp32-devkit-c-v4` |
| Potentiometer `VCC` | `3V3` | Regulated `3.3 V` supply |
| Potentiometer `GND` | `GND.1` | Common ground |
| Potentiometer `SIG` | `GPIO34` (`ADC1_CH6`) | Input-only ADC1 pin (does not conflict with Wi-Fi) |
| ADC Resolution | `12-bit` (`0–4095`) | `analogReadResolution(12)` |
| Serial Baud Rate | `115200` | Timestamped diagnostics (`[T+xx.xs][TAG]`) |

---

## 7. Potentiometer-Based Current Simulation

The potentiometer acts strictly as a **software-simulated current input proxy** (not an SCT-013 current sensor):

```cpp
int   rawAdc   = analogRead(POT_PIN);             // 0 .. 4095
float currentA = (rawAdc / 4095.0f) * MAX_CURRENT_A; // 0.00 .. 30.00 A
```

- Repository hardened firmware (`wokwi/sketch.ino`): **`MAX_CURRENT_A = 30.0f`** (`0–30 A`, `0–6900 W` at `230 V`) — supports testing all three bands including `> 20 A` `OVERLOAD`.
- *Note on captured screenshots:* The Wokwi copy screenshots below reflect an earlier `MAX_CURRENT = 20.0` run hitting `20.00 A` (`HIGH`), while the dashboard gauge max is `30 A` and `Peak Power: 6900.00 W` reflects the `30 A` verification sweep.

---

## 8. Wi-Fi Connectivity

- **SSID:** `Wokwi-GUEST`
- **Password:** `""` (empty)
- **Channel:** `6` (Wokwi simulated AP channel)
- **Reliability features in `wokwi/sketch.ino`:**
  - One-time ordered initialization in `setup()`: `WiFi.persistent(false)` → `WiFi.mode(WIFI_STA)` → `WiFi.setSleep(false)` → `WiFi.setAutoReconnect(true)` → `WiFi.onEvent(onWiFiEvent)`.
  - Avoids repeated `WiFi.mode()` or `WiFi.disconnect()` calls inside the retry loop.
  - Bounded `15 s` initial connect wait printing status code + name every `2 s`, followed by non-blocking exponential backoff (`2s → 4s → 8s → 16s → 30s` cap).
  - Logs exact IEEE 802.11 disconnection reasons (`201 NO_AP_FOUND`, `202 AUTH_FAIL`, `204 HANDSHAKE_TIMEOUT`, etc.), IP address, gateway, DNS, RSSI, and channel.
  - Strictly gates MQTT connection attempts behind `WiFi.status() == WL_CONNECTED`.

---

## 9. MQTT Communication (HiveMQ)

| Parameter | Value |
|-----------|-------|
| Broker | `broker.hivemq.com` |
| TCP Port (ESP32 & Node-RED) | `1883` |
| WebSocket Ports (Browser Client) | `8000` (plain WS) / `8884` (TLS WSS) |
| QoS | `0` (At most once) |
| Keepalive (`PubSubClient`) | `45 s` |
| Socket Timeout (`PubSubClient`) | `15 s` |
| Client Buffer Size | `256 bytes` |
| Publish Interval | `2000 ms` (`2 s`) |

Additional safeguards: stable per-boot unique `mqttClientId`, `wifiClient.stop()` socket cleanup before/after failed handshakes, DNS resolution check (`WiFi.hostByName`) on connect failure, continuous `mqttClient.loop()` servicing with cooperative `delay(5)`, and exponential retry backoff (`2s → 4s → 8s → 16s → 30s`).

---

## 10. MQTT Topic & JSON Telemetry Structure

**Topic:** `smart-home-energy/483921658631108609/data`

**Payload Example:**
```json
{
  "current": 10.81,
  "voltage": 230.00,
  "power": 2487.03,
  "energy": 0.033861
}
```

| Field | Type | Unit | Description |
|-------|------|------|-------------|
| `current` | Number | `A` | Simulated current from `GPIO34` potentiometer (`2` decimals) |
| `voltage` | Number | `V` | Assumed constant nominal mains voltage (`230.00 V`) |
| `power` | Number | `W` | Estimated active power (`V × I`, `PF = 1.0`) |
| `energy` | Number | `kWh` | Accumulated energy via discrete time integration (`6` decimals) |

---

## 11. Node-RED Data Processing

Flow file: [`node-red/flow.json`](node-red/flow.json) (`40` nodes, zero duplicate gauges/notifications)

1. **MQTT In (`ESP32 Energy MQTT`)** — Subscribes with `datatype: "utf8"` to `smart-home-energy/483921658631108609/data` (QoS `0`).
2. **JSON Parser (`Parse JSON Payload`)** — Converts raw UTF-8 string to a JavaScript object.
3. **Catch Errors (`Catch JSON / Validation Errors`)** — Captures malformed JSON safely without stopping the flow.
4. **Validate & Extract Telemetry** — Rejects null/array/non-numeric/`NaN`/negative/out-of-range fields (`current > 200`, `voltage > 500`, `power > 100000`); computes `energyWh`, `peakPower`, `avgPower`, `sampleCount`, timestamps, and 3-band load status.
5. **Format Readouts & Status** — Produces fixed-precision unit strings (`A`, `V`, `W`, `kWh`) and clear 3-layer diagnostic labels.
6. **10s Stale-Data Watchdog (`trigger`)** — Extends a `10 s` timer on every valid packet; emits `stale: true` and a red warning toast only when silence exceeds `10 s`.
7. **Broker Status Monitor (`status`)** — Scoped directly to `mqtt in`, reporting `CONNECTED`, `RECONNECTING`, or `DISCONNECTED`.
8. **Startup Initialization (`inject`, `once: true`)** — Initializes dashboard state and arms the 10-second timeout immediately on deploy.

---

## 12. Dashboard Features & Readings

Accessible locally at `http://localhost:1881/dashboard/energy` (built with **FlowFuse Dashboard 2.0**):

- **Executive Header & Status Banner:** Displays title, broker/topic chips, last message timestamp with live ticking age counter, sample count, 4 status pills (`MQTT CONNECTED`, `DATA LIVE / DATA STALE (>10s)`, `ESP32: PUBLISHING / ESP32 PUBLISHER INACTIVE`, `LOAD: NORMAL / HIGH / OVERLOAD`), and conditional red warning banners.
- **Electrical Parameter Gauges:** Half-circle needle gauges for **Current (`0–30 A`)**, **Voltage (`0–280 V`)**, and **Power (`0–7000 W`)**.
- **Numerical Readings:** Crisp fixed-precision tiles for Current (`A`), Voltage (`V`), Active Power (`W`), and Total Energy (`kWh`).
- **Energy Monitor KPI Card:** Prominent hero `kWh` readout with `Wh` equivalent, Peak Power, Average Power, assumed Power Factor (`1.00`), live Load Status, Input Mode, and simulation disclaimer.
- **Real-Time Power Graph:** Smooth line chart (`ui-chart`) plotting `Time` vs. `Power (W)` (last `100` points / `1 hour`, auto-scaling upward from `0 W`).
- **Connection & Data Diagnostics:** Dedicated cards showing MQTT Broker status, ESP32 Telemetry Publisher status, Last Telemetry Message timestamp, and Data Freshness / Status.

---

## 13. Energy Consumption Calculation

Instantaneous active power assumes unity power factor (`PF = 1.0`):

$$P = V \times I = 230.00 \times I_{\text{sim}}\quad(\text{W})$$

Energy is integrated numerically in kilowatt-hours over each elapsed interval $\Delta t$ (milliseconds):

$$E_{k} = E_{k-1} + \left(\frac{P}{1000}\right) \times \left(\frac{\Delta t}{3{,}600{,}000}\right)\quad(\text{kWh})$$

Upon MQTT reconnection, `lastEnergyMs` resets so offline pauses do not create artificial `kWh` spikes.

---

## 14. Three-Level Overload Detection

Configured in both `Validate & Extract Telemetry` (`shem000000func01`) and `Current Gauge (A)` (`shem000000gau01`):

| Band | Current Range | Color | Status | Behavior |
|------|---------------|-------|--------|----------|
| **Normal** | `0.00 – 14.99 A` | Green (`#22c55e`) | `NORMAL` | Normal banner, green pill & gauge band |
| **High** | `15.00 – 20.00 A` | Amber (`#f59e0b`) | `HIGH` | Amber gauge border/title highlight, amber pill & KPI status |
| **Overload** | `> 20.00 – 30.00 A` | Red (`#ef4444`) | `OVERLOAD` | Pulsing red `OVERLOAD WARNING` banner, red gauge card highlight, red edge-triggered toast (`#dc2626`, `8 s`) |

When current drops back to `≤ 20.00 A`, `overload` clears automatically and a **green recovery toast** (`#16a34a`, `6 s`) fires once (preventing notification spam every 2 seconds).

---

## 15. Stale-Data Monitoring & Connection Status

The dashboard never conflates Node-RED's broker connection with ESP32 publisher liveness:

| Layer | Healthy | Degraded / Offline |
|-------|---------|--------------------|
| **MQTT Broker (`Node-RED ↔ HiveMQ`)** | `MQTT CONNECTED` | `MQTT RECONNECTING` / `MQTT DISCONNECTED` |
| **ESP32 Telemetry Publisher** | `DATA LIVE` / `ESP32: PUBLISHING` | `WAITING FOR ESP32` / `ESP32 PUBLISHER INACTIVE` |
| **Data Freshness (10 s Watchdog)** | `DATA LIVE` | `DATA STALE (>10s)` |

The executive banner border displays green **only** when the broker is `CONNECTED` **and** telemetry is `DATA LIVE` **and** `!stale` **and** `!overload`.

---

## 16. Setup & Installation Instructions

### Prerequisites
- Modern web browser (Chrome / Edge / Firefox)
- Internet access to reach Wokwi and `broker.hivemq.com`
- Node.js (`>= 18`; tested with `v26.15.1`) and npm
- Node-RED (`npm install -g node-red`; tested with `v5.0.11`)

### Clone Repository
```bash
git clone https://github.com/JanaviTrivedi-art/Smart-Home-Energy-Monitoring-System.git
cd Smart-Home-Energy-Monitoring-System
```

---

## 17. Wokwi Simulation Instructions

1. Open **https://wokwi.com/projects/483940948860466177**.
2. Verify `diagram.json` connects `pot1:SIG → esp:34`, `pot1:VCC → esp:3V3`, and `pot1:GND → esp:GND.1`.
3. Verify `libraries.txt` includes `PubSubClient`.
4. For the hardened `0–30 A` overload-capable firmware, copy [`wokwi/sketch.ino`](wokwi/sketch.ino) into Wokwi's `sketch.ino` tab and save.
5. Click **Start Simulation** and observe the Serial Monitor for Wi-Fi connection, MQTT `CONNECTED (rc=0)`, and JSON publishes every `2 s`.
6. *(Optional)* Inspect raw broker packets at https://www.hivemq.com/demos/websocket-client/ using `broker.hivemq.com`, port `8884` (TLS), subscribed to `smart-home-energy/483921658631108609/data`.

---

## 18. Node-RED Setup & Flow Import Instructions

### Option A: Standalone on Port `1881` (Recommended)
Inside `node-red/`:
```powershell
npm install
npm start
```
On Windows, you can also double-click [`node-red/start-dashboard.bat`](node-red/start-dashboard.bat).

Then open:
- **Dashboard:** `http://localhost:1881/dashboard/energy`
- **Workspace Editor:** `http://localhost:1881/#flow/shem00000000tab1`

### Option B: Import into an Existing Node-RED Instance
1. Install `@flowfuse/node-red-dashboard` via **Manage palette → Install**.
2. Open **Menu (☰) → Import → Select a file to import** and pick [`node-red/flow.json`](node-red/flow.json).
3. If another `ui-base` already uses `/dashboard`, reassign the `ui-page` node to it (or customize the path).
4. Click **Deploy**.

---

## 19. Testing & Verification

Full captured logs and raw verification outputs are documented in [`documentation/testing-results.md`](documentation/testing-results.md).

| Test | Verification Summary | Status |
|------|----------------------|--------|
| Flow JSON & JS validation | `40` nodes, `0` broken wires, all `6` `function` nodes compiled cleanly | **PASS** |
| Dashboard HTTP & Socket.IO | `HTTP 200` on `localhost:1881/dashboard/energy` & `/dashboard/socket.io/` | **PASS** |
| HiveMQ MQTT broker connection | Connected cleanly; auto-reconnected in `16 s` after transient drop | **PASS** |
| Negative & malformed JSON handling | Negative values rejected; `{bad-json` caught without crashing flow | **PASS** |
| 10 s stale-data watchdog | Correctly showed `MQTT CONNECTED` + `ESP32 PUBLISHER INACTIVE` + `DATA STALE (>10s)` | **PASS** |
| Auto-recovery on resumed publish | Restored `DATA LIVE` immediately when telemetry resumed | **PASS** |
| 3-band threshold sweep | `14.99 A → NORMAL`, `15.00 A → HIGH`, `20.00 A → HIGH`, `20.50 A → OVERLOAD`, `25.00 A → OVERLOAD`, `30.00 A → OVERLOAD` | **PASS** |
| Live Wokwi → HiveMQ → Dashboard | Confirmed via user screenshots (`0.00 A`, `10.81 A`, `20.00 A`, `100+` samples) | **PASS** |

---

## 20. Project Screenshots

All screenshots below are original captures from the Wokwi simulation, live FlowFuse Dashboard 2.0, and Node-RED workspace.

### Wokwi Simulation

![Wokwi Wi-Fi Troubleshooting](screenshots/wokwi/wokwi-wifi-pending-troubleshooting.png)
*Early troubleshooting capture of Wokwi project `483921658631108609` showing `WiFi connection pending. / Reconnecting WiFi...` prior to moving to the active simulation copy.*

![Wokwi Simulation Zero Load](screenshots/wokwi/wokwi-simulation-zero-load.png)
*Wokwi ESP32 simulation (`483940948860466177`) publishing valid JSON at zero load (`Sensor Value: 0`, `0.00 A`, `230.00 V`, `0.00 W`, `0.000000 kWh`) with `MQTT Published Successfully!`.*

![Wokwi Simulation Mid Load](screenshots/wokwi/wokwi-simulation-mid-load.png)
*Wokwi ESP32 mid-load reading (`Sensor Value: 2214`, `10.81 A`, `230.00 V`, `2487.03 W`, `0.033861 kWh`) published over HiveMQ MQTT.*

![Wokwi Simulation High Load 20 A](screenshots/wokwi/wokwi-simulation-high-load-20a.png)
*Wokwi ESP32 copy (`MAX_CURRENT = 20.0`) at maximum ADC reading (`Sensor Value: 4095`, `20.00 A`, `230.00 V`, `4600.00 W`, `0.047151 kWh`). Use the repository's [`wokwi/sketch.ino`](wokwi/sketch.ino) (`MAX_CURRENT_A = 30.0f`) to test above `20 A` into the `OVERLOAD` band.*

---

### Node-RED Energy Dashboard

![Node-RED Dashboard Normal Zero Load](screenshots/node-red/dashboard-normal-zero-load.jpg)
*Live Dashboard 2.0 displaying `MQTT CONNECTED`, `DATA LIVE`, `ESP32: PUBLISHING`, `LOAD: NORMAL`, `0 A`, `230 V`, `0 W`, and `0.018990 kWh` (`68` samples).*

![Node-RED Energy Graph Zero Load](screenshots/node-red/dashboard-energy-graph-zero-load.png)
*Accumulated Energy KPI card (`0.018990 kWh`, `18.99 Wh`, Peak `6900.00 W`, Avg `962.61 W`, Load `NORMAL`), real-time Power-vs-Time line chart, and diagnostics panel.*

![Node-RED Dashboard Mid Load with Stale Warning](screenshots/node-red/dashboard-mid-load-stale-warning.jpg)
*Three-layer diagnostics in action: `MQTT CONNECTED` remains green while `DATA STALE (>10s)` and `ESP32 PUBLISHER INACTIVE` highlight red after `29 s` without ESP32 telemetry (`10.81 A`, `230 V`, `2487.03 W`, `91` samples).*

![Node-RED Energy Graph Mid Load](screenshots/node-red/dashboard-energy-graph-mid-load.png)
*Energy KPI card (`0.040839 kWh`, `40.839 Wh`, Avg `1164.97 W`) and Power graph tooltip showing the `2,487.03 W` mid-load step.*

![Node-RED Dashboard High Load 20 A](screenshots/node-red/dashboard-high-load-20a.jpg)
*Dashboard at `20.00 A` (`4600.00 W`, `0.062638 kWh`, `100` samples): amber `LOAD: HIGH` pill and amber-highlighted `Current Monitor — HIGH` gauge border.*

![Node-RED Energy Graph High Load](screenshots/node-red/dashboard-energy-graph-high-load.png)
*Energy KPI card (`0.062638 kWh`, `62.638 Wh`, Peak `6900.00 W`, Avg `1452.99 W`, `LOAD STATUS: HIGH`) and live Power chart hovering at `4,600 W`.*

---

### Node-RED Workspace

![Node-RED Workspace Overview](screenshots/node-red/node-red-workspace-overview.png)
*Node-RED flow editor (`Smart Home Energy Monitor` tab) showing `ESP32 Energy MQTT` (`connected`), JSON parser, `Validate & Extract Telemetry` (`HIGH | 20.00 A | 4600 W`), 10 s watchdog, MQTT status monitor (`CONNECTED`), error catcher, and live Debug sidebar messages.*

![Node-RED Workspace Widgets](screenshots/node-red/node-red-workspace-widgets.png)
*Right side of the Node-RED flow showing gauge nodes, real-time Power chart, header/KPI templates, numerical readouts, 3-layer diagnostics nodes, toast notification, and live `loadStatus: "HIGH"` debug payloads.*

---

## 21. Limitations

- **Simulated current input:** Potentiometer on `GPIO34` is a proxy, not a physical CT sensor (e.g., SCT-013).
- **Assumed constant voltage & unity PF:** Voltage is fixed at `230.00 V` with `PF = 1.0`; real AC reactive loads and voltage fluctuations are not measured.
- **Not calibrated or certified:** Must not be used for utility billing, electrical protection, or safety compliance.
- **Public MQTT broker:** `broker.hivemq.com` is unauthenticated and plaintext on port `1883`; not suitable for sensitive or production deployments.
- **Volatile storage:** ESP32 energy total resets on reboot; Node-RED chart retains up to `100` points (`1 hour`) in memory.

---

## 22. Future Improvements

- Replace the potentiometer with real AC metering hardware (**SCT-013** + **ZMPT101B**, or **PZEM-004T v3.0**).
- Migrate to a private **TLS-secured MQTT broker** (port `8883`) with authentication and ACLs.
- Persist historical readings in **InfluxDB** or **TimescaleDB** and support multi-circuit/three-phase monitoring.
- Add electricity tariff estimation, Telegram/Email alerts, ESP32 NVS energy persistence, and OTA firmware updates.

*(See [`documentation/future-enhancements.md`](documentation/future-enhancements.md) for the full roadmap.)*

---

## 23. Repository Structure

```text
Smart-Home-Energy-Monitoring-System/
├── README.md                                  # Complete project documentation & screenshots
├── LICENSE                                    # MIT License
├── .gitignore                                 # Excludes node_modules, runtime configs, backups
├── wokwi/
│   ├── sketch.ino                             # Hardened ESP32 firmware (0–30 A, Wi-Fi-first, backoff)
│   ├── diagram.json                           # Wokwi circuit (ESP32 + potentiometer on GPIO34)
│   └── libraries.txt                          # PubSubClient dependency
├── node-red/
│   ├── flow.json                              # Importable 40-node FlowFuse Dashboard 2.0 flow
│   ├── package.json                           # @flowfuse/node-red-dashboard dependency (port 1881)
│   ├── settings.js                            # Node-RED settings enforcing uiPort 1881
│   ├── start-dashboard.bat                    # One-click Windows launcher for port 1881
│   └── README.md                              # Node-RED setup & import instructions
├── screenshots/
│   ├── wokwi/                                 # 4 original Wokwi simulation captures
│   └── node-red/                              # 8 original Dashboard 2.0 & workspace captures
└── documentation/
    ├── project-report.md                      # 21-section academic project report
    ├── abstract.md                            # Project abstract
    ├── objectives.md                          # Primary & specific objectives
    ├── methodology.md                         # Engineering methodology
    ├── system-architecture.md                 # Four-layer architecture description
    ├── architecture.mmd                       # Editable Mermaid flowchart source
    ├── testing-results.md                     # Verified test matrix & raw logs
    └── future-enhancements.md                 # Real-hardware & cloud roadmap
```

---

## 24. Author & License

- **Author:** [JanaviTrivedi-art](https://github.com/JanaviTrivedi-art)
- **License:** [MIT License](LICENSE) — Copyright © 2026 JanaviTrivedi-art
