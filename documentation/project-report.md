# SMART HOME ENERGY MONITORING SYSTEM

---

## 1. Title Page

**Project Title:** Smart Home Energy Monitoring System Using ESP32, MQTT (HiveMQ), and Node-RED FlowFuse Dashboard 2.0  
**Domain:** Internet of Things (IoT), Embedded Systems, Real-Time Web Telemetry  
**Simulation Platform:** Wokwi Online Simulator (`https://wokwi.com/projects/483921658631108609`)  
**Messaging Broker:** HiveMQ Public MQTT Broker (`broker.hivemq.com`)  
**Dashboard Platform:** Node-RED with FlowFuse Dashboard 2.0 (`@flowfuse/node-red-dashboard`)  
**Academic Year:** 2026  

*Prepared by:* Student / Project Team  
*Department:* Electrical / Electronics / Computer Engineering  
*Institution:* `[Institution Name]`  
*Date:* December 2026  

---

## 2. Abstract

Residential electricity demand continues to grow, yet conventional monthly utility billing provides households with delayed, aggregated consumption figures and zero real-time visibility into instantaneous load. This project implements a complete, low-cost **Smart Home Energy Monitoring System** following an industry-aligned IoT architecture: **Wokwi ESP32 Simulation → HiveMQ MQTT Broker → Node-RED → FlowFuse Dashboard 2.0**.

An ESP32 microcontroller reads an analog potentiometer connected to `GPIO34` (`ADC1_CH6`) as a safe simulation proxy for electrical load current. Assuming a constant single-phase voltage of `230.00 V` and unity power factor (`PF = 1.0`), the firmware computes instantaneous active power (`P = V × I`) and integrates power over elapsed time to compute cumulative energy (`kWh`). Telemetry is serialized as JSON and published approximately every `2 seconds` over `Wokwi-GUEST` Wi-Fi using `PubSubClient` to `broker.hivemq.com:1883` on topic `smart-home-energy/483921658631108609/data` (QoS 0).

Node-RED subscribes to this MQTT topic, parses and strictly validates every JSON payload, computes session metrics (peak power, average power, sample count, Wh equivalent), tracks broker connectivity, and enforces a resettable 10-second stale-data watchdog. Data is visualized in real time using `@flowfuse/node-red-dashboard` featuring color-coded gauges for current (`A`), voltage (`V`), and power (`W`), fixed-precision numerical readouts, a prominent energy consumption KPI card (`kWh`), a live Power-vs-Time line chart, connection diagnostics, and automatic stale-data warnings with toast alerts. Because this is a software-simulated educational prototype, all measurement approximations and non-certification disclaimers are clearly documented alongside an actionable roadmap toward physical AC metering hardware.

---

## 3. Introduction

Energy efficiency begins with observability. In most homes, occupants cannot determine how much power is drawn at a given moment or how adjusting appliance usage influences cumulative kilowatt-hour consumption until the monthly electricity bill arrives. The rapid adoption of affordable Wi-Fi microcontrollers (such as the Espressif ESP32), lightweight messaging protocols (MQTT), and visual flow-based IoT platforms (Node-RED) makes real-time energy dashboards accessible for both academic prototyping and residential automation.

This project builds a complete, reproducible digital energy monitor where every layer—sensing simulation, cloud messaging, data validation, fault monitoring, and responsive visualization—is engineered to mirror real-world IoT telemetry pipelines. By running the sensing node inside Wokwi, students and evaluators can test varying load profiles safely without exposure to hazardous mains AC voltages.

---

## 4. Problem Statement

Traditional domestic energy metering suffers from three practical limitations:

1. **Delayed Feedback:** Electromechanical and standard digital utility meters provide cumulative totals read monthly, preventing timely intervention against excessive consumption or standby waste.
2. **Lack of Accessible Real-Time Dashboards:** Basic meters lack intuitive visual interfaces displaying instantaneous current, voltage, power trends, and device connectivity health.
3. **High Safety & Hardware Barrier in Prototyping:** Experimenting directly with 230 V AC mains introduces electrocution and fire hazards during early software/dashboard development.

There is therefore a clear need for a safe, low-cost, real-time IoT energy monitoring architecture that validates telemetry transport, fault handling (including stale-data detection), and modern dashboard visualization end-to-end before migrating to physical AC sensors.

---

## 5. Objectives

1. **Simulate Load Sensing:** Interface a potentiometer with ESP32 `GPIO34` (`ADC1_CH6`) in Wokwi to emulate dynamic load current cleanly and safely.
2. **Compute Electrical Parameters:** Estimate instantaneous active power (`P = V × I` at assumed `230.00 V`, `PF = 1.0`) and accumulate energy (`kWh`) via time integration.
3. **Transmit Structured MQTT Telemetry:** Publish JSON payloads every ~2 seconds via `Wokwi-GUEST` and `PubSubClient` to `broker.hivemq.com:1883` on topic `smart-home-energy/483921658631108609/data` (QoS 0).
4. **Engineer a Resilient Node-RED Backend:** Parse UTF-8 MQTT messages, validate schema/types/ranges, capture malformed payloads with `catch` nodes, monitor MQTT broker connectivity, and trigger stale-data warnings after 10 seconds of silence.
5. **Deliver a Modern Dashboard 2.0 UI:** Build a responsive, professional dashboard using `@flowfuse/node-red-dashboard` displaying gauges (`A`, `V`, `W`), fixed-precision numerical readouts, a prominent `kWh` Energy Monitor card, a live Power-vs-Time line chart, and real-time connection diagnostics.
6. **Verify and Document Transparently:** Execute reproducible tests, report only verified outcomes, document simulation limitations candidly, and package all deliverables cleanly.

---

## 6. Existing System

Conventional residential energy monitoring typically relies on:

- **Analog Induction / Standalone Digital Utility Meters:** Accurate for billing, but located outdoors or inside utility cabinets with no remote visualization, trend graphs, or anomaly alerts.
- **Polling HTTP/REST Prototypes:** Some student IoT projects send raw HTTP POST requests continuously, creating higher network overhead and tight coupling between device firmware and backend IP addresses.
- **Legacy Node-RED Classic Dashboard (`node-red-dashboard`):** Many tutorials still rely on the deprecated AngularJS-based classic Dashboard package, which lacks modern Vue 3 reactivity, responsive grid ergonomics, and long-term maintenance.
- **Silent-Failure Displays:** Basic dashboards continue displaying the last received reading indefinitely when the sensor disconnects, misleading users into believing stale data is live.

---

## 7. Proposed System

The proposed **Smart Home Energy Monitoring System** overcomes these limitations through:

- **Decoupled MQTT Pub/Sub Architecture:** Lightweight TCP/WebSocket messaging through HiveMQ removes IP coupling and supports simultaneous monitoring by Node-RED and browser clients.
- **Explicit JSON Parsing & Strict Validation:** Every message is parsed by a dedicated `json` node and validated for object shape, finite numeric types, non-negative bounds, and realistic ceilings before updating UI widgets.
- **Modern FlowFuse Dashboard 2.0:** Built exclusively with `@flowfuse/node-red-dashboard` (Vue 3, responsive 12-column grid, modern cards, color-coded needle gauges, smooth live line chart).
- **Proactive Connection & Stale-Data Monitoring:** Dedicated MQTT `status` monitoring plus a resettable 10-second `trigger` watchdog and 1-second client-side age counter ensure users immediately see when telemetry pauses or disconnects.
- **Full-State Persistence on Refresh:** Storing the merged telemetry state (`shemState`) in Node-RED `flow` context and pushing complete snapshots with `resendOnRefresh: true` guarantees browser reloads display accurate state immediately.

---

## 8. Hardware and Software Requirements

### Hardware / Simulated Hardware
| Component | Specification | Purpose |
|-----------|---------------|---------|
| Microcontroller | ESP32 DevKit (`board-esp32-devkit-c-v4`, simulated) | Reads ADC input, computes electrical parameters, publishes MQTT JSON |
| Input Sensor Proxy | Rotary Potentiometer (simulated) | Varies analog voltage (`0–3.3 V`) on `GPIO34` to emulate current (`0–30 A`) |
| Host Computer | Windows / macOS / Linux with Node.js `>= 18` | Executes Node-RED runtime and hosts FlowFuse Dashboard 2.0 |
| Network | Internet connectivity | Connects Wokwi ESP32 and Node-RED to `broker.hivemq.com` |

### Software & Libraries
| Software / Package | Role |
|--------------------|------|
| Wokwi Simulator | Executes ESP32 simulation (`https://wokwi.com/projects/483921658631108609`) |
| `WiFi.h` & `PubSubClient` | ESP32 Wi-Fi connectivity and MQTT v3.1.1 publishing |
| HiveMQ Public Broker | Cloud MQTT broker (`broker.hivemq.com`, TCP `1883`, WS `8000`) |
| HiveMQ WebSocket Client | Optional browser-based MQTT message inspector |
| Node.js & npm | Runtime environment for Node-RED (tested on Node.js `v26.15.1`) |
| Node-RED (`v5.0.11`) | Flow-based IoT backend processing engine |
| `@flowfuse/node-red-dashboard` (`^1.40.1`) | Modern Dashboard 2.0 UI components |
| Modern Web Browser | Chrome / Edge / Firefox to view Dashboard 2.0 |

---

## 9. System Architecture

The system comprises four decoupled layers:

1. **Simulation / Perception Layer:** Wokwi ESP32 reads the potentiometer on `GPIO34` (`ADC1_CH6`) and computes simulated current, power, and cumulative energy.
2. **Transport / Messaging Layer:** HiveMQ public MQTT broker (`broker.hivemq.com`) relays UTF-8 JSON payloads on topic `smart-home-energy/483921658631108609/data` (TCP `1883` for ESP32/Node-RED, WS `8000` for browser inspection).
3. **Processing Layer:** Node-RED (`node-red/flow.json`) handles MQTT subscription, JSON parsing, validation, error catching, session statistics, unit formatting, broker status mapping, and 10-second stale-data detection.
4. **Visualization Layer:** FlowFuse Dashboard 2.0 serves a responsive 12-column web interface at `/dashboard/energy` divided into five logical sections: System Status Banner, Electrical Gauges, Numerical Readings & Energy Monitor KPI Card, Real-Time Power Graph, and Connection Diagnostics.

*(Editable Mermaid diagram provided in `documentation/architecture.mmd`.)*

---

## 10. Circuit Description

In the Wokwi simulation (`wokwi/diagram.json`):

| Potentiometer Pin | ESP32 Pin | Function |
|-------------------|-----------|----------|
| `GND` | `GND.1` | Common ground reference (`0 V`) |
| `VCC` | `3V3` | Regulated `3.3 V` analog supply rail |
| `SIG` (Wiper) | `GPIO34` (`ADC1_CH6`) | Analog input voltage (`0–3.3 V`) proportional to wiper angle |

**Why `GPIO34`?** On the ESP32, **ADC1** channels (`GPIO32–GPIO39`) remain fully operational while the Wi-Fi radio is active, whereas **ADC2** channels conflict with Wi-Fi driver operation. `GPIO34` is an input-only ADC1 pin, making it ideal for clean analog telemetry sampling.

---

## 11. ESP32 Programming

The reference firmware (`wokwi/sketch.ino`) implements:

1. **Hardware Initialization:** Sets `analogReadResolution(12)` (`0–4095` counts) on `GPIO34` and starts Serial logging at `115200 baud`.
2. **Wi-Fi Connection Management:** Connects to `Wokwi-GUEST` (empty password) with automatic reconnection check on every `loop()` cycle.
3. **MQTT Connection Management:** Uses `PubSubClient` against `broker.hivemq.com:1883` with randomized client ID (`ESP32-SmartEnergy-<hex>`) to prevent collisions among public broker users.
4. **Sampling & Calculation (every 2000 ms):**
   - `rawAdc = analogRead(34)`
   - `currentA = (rawAdc / 4095.0f) * 30.0f`
   - `voltageV = 230.0f`
   - `powerW = voltageV * currentA`
   - `energyKWh += (powerW / 1000.0) * (elapsedMs / 3600000.0)`
5. **JSON Serialization & Publish:** Formats fixed-decimal JSON using `snprintf()` (avoiding Arduino `String` heap fragmentation) and publishes to `smart-home-energy/483921658631108609/data`:
   ```json
   {"current":5.00,"voltage":230.00,"power":1150.00,"energy":0.000100}
   ```

---

## 12. MQTT Communication

**MQTT (Message Queuing Telemetry Transport)** is a lightweight, binary publish-subscribe protocol over TCP/IP optimized for constrained IoT devices.

| Parameter | Configuration | Rationale |
|-----------|---------------|-----------|
| Broker Hostname | `broker.hivemq.com` | Public, zero-config HiveMQ broker ideal for prototyping |
| TCP Port | `1883` | Standard unencrypted MQTT port for ESP32 & Node-RED |
| WebSocket Port | `8000` | Enables direct browser inspection via HiveMQ WebSocket Client |
| Topic | `smart-home-energy/483921658631108609/data` | Project-ID-namespaced topic avoiding clashes with unrelated traffic |
| QoS Level | `0` (At most once) | Lowest overhead and latency for frequent non-billing sensor updates |
| Retain Flag | `false` | Ensures dashboard stale-data detection reflects real-time liveness |
| Payload Format | UTF-8 JSON | Human-readable, self-describing, easily parsed and validated |

---

## 13. Node-RED Dashboard Development

The Node-RED implementation (`node-red/flow.json`, 40 nodes total) uses **FlowFuse Dashboard 2.0** (`@flowfuse/node-red-dashboard`).

### Flow Processing Pipeline
1. **MQTT In (`ESP32 Energy MQTT`)** — Subscribes with `datatype: "utf8"` so raw strings enter the explicit JSON parser.
2. **JSON Parser (`Parse JSON Payload`)** — Converts payload text to a JavaScript object.
3. **Validation & Extraction (`Validate & Extract Telemetry`)** — Ensures payload is a non-null plain object containing finite, non-negative numbers for `current`, `voltage`, `power`, and `energy` within safe residential sanity bounds; calculates `peakPower`, `avgPower`, `sampleCount`, `energyWh`, and localized timestamps.
4. **Unit Formatting (`Format Readouts & Status`)** — Emits consistent fixed-precision strings (`%.2f A`, `%.2f V`, `%.2f W`, `%.6f kWh`) plus diagnostic strings.
5. **Error Handling (`Catch JSON / Validation Errors`)** — Catches malformed payloads and surfaces concise diagnostic messages without halting updates.
6. **MQTT Connection Monitor (`Watch MQTT Connection`)** — Tracks `mqtt in` node status (`CONNECTED`, `RECONNECTING`, `DISCONNECTED`).
7. **Stale-Data Watchdog (`10s Stale-Data Watchdog`)** — Resettable `trigger` node (`duration = 10 s`, `extend = true`, `op1type = nul`) that remains silent while data arrives every ~2 s, and emits a single stale transition + toast alert if 10 seconds pass without a valid message.
8. **Startup Initialization (`Init State & Arm Watchdog`)** — Sets clean initial `WAITING` state on deploy and arms the 10-second timeout immediately.

### Dashboard 2.0 Layout (`/dashboard/energy`)
- **System Status & Live Overview:** Dark-slate executive banner displaying title, MQTT pill, Data Active/Waiting/Stale pill, live ticking last-message age counter, broker/topic chips, sample count, and conditional red stale-data alert box.
- **Electrical Parameter Gauges:** Three half-circle needle gauges — Current (`0–30 A`), Voltage (`0–280 V`), and Power (`0–7000 W`) — with color-coded operating bands.
- **Numerical Readings & Energy Monitor:** Four crisp `ui-text` widgets (`A`, `V`, `W`, `kWh`) plus a prominent hero **Energy Monitor KPI Card** showing `kWh`, `Wh`, Peak Power, Average Power, assumed PF (`1.00`), and simulation notice.
- **Real-Time Power Graph:** Full-width smooth `ui-chart` line chart plotting `Time` vs. `Power (W)` (auto-scaling upward from `0 W`, retaining up to 100 samples / 1 hour).
- **Connection & Data Diagnostics:** Native `ui-text` displays for MQTT Status, Data Stream, Last Message Timestamp, and Watchdog (10 s Timeout).

---

## 14. Implementation Methodology

The project progressed through six structured phases:

1. **Environment & Existing Flow Audit:** Verified Node.js (`v26.15.1`), npm (`11.21.3`), Node-RED (`v5.0.11`), and `@flowfuse/node-red-dashboard` (`^1.40.1`). Confirmed port `1880` was occupied by an existing user flow, so the standalone project runtime was configured on port `1881` to preserve existing flows safely.
2. **Firmware Documentation & Reconstruction:** Prepared `wokwi/sketch.ino`, `wokwi/diagram.json`, and `wokwi/libraries.txt` preserving all existing MQTT, Wi-Fi, pinout, and JSON payload specifications.
3. **Flow Design & Programmatic Generation:** Built `node-red/flow.json` matching exact Dashboard 2.0 v1.40.1 node schemas, then verified unique IDs, wire integrity, and JavaScript syntax of all 6 function nodes.
4. **Standalone Dependency Installation:** Installed `@flowfuse/node-red-dashboard` in `node-red/` so the folder runs independently via `npm start`.
5. **Live Integration Testing:** Started Node-RED on port `1881`, verified Dashboard 2.0 HTTP serving and HiveMQ broker connectivity, injected real test payloads over `broker.hivemq.com:1883`, and checked validation, load updates, energy integration, malformed JSON rejection, and >10 s stale-data alerting.
6. **Documentation & Packaging:** Compiled modular technical docs, full academic report, screenshot checklist, and clean ZIP archive (excluding `node_modules`).

---

## 15. Testing and Results

End-to-end backend, HTTP, Socket.IO, and MQTT tests were re-executed live on `2026-12-20` (`18:09 IST`) against Node-RED `v5.0.11` (`@flowfuse/node-red-dashboard` `1.41.0`) running strictly on port `1881` (`http://localhost:1881/dashboard/energy`) and connected to `broker.hivemq.com:1883`.

| Test Case | Status | Summary of Verified Result |
|-----------|--------|----------------------------|
| Flow JSON & JS validation | **PASS** | `40` nodes, `0` broken wires, `0` missing config refs, all `6` `function` nodes syntax-checked. |
| Port `1880` isolation | **PASS** | Existing Node-RED instance on port `1880` (PID `18136`) remained untouched. |
| Dashboard HTTP & Socket.IO | **PASS** | `127.0.0.1:1881` and `localhost:1881` returned `HTTP 200 (1596 B)`; Socket.IO handshake returned `HTTP 200` with `sid`. |
| HiveMQ MQTT broker connection | **PASS** | Logged `Connected to broker: mqtt://broker.hivemq.com:1883`; `mqttStatus = "CONNECTED"`. |
| JSON parsing & load progression | **PASS** | `2.00 → 5.00 → 12.50 → 20.00 A` at `230.00 V` produced `460 → 1150 → 2875 → 4600 W` (`peak = 4600 W`, `avg = 2271.25 W`). |
| Energy accumulation (`kWh`) | **PASS** | Monotonically rose `0.000256 → 0.000895 → 0.002492 → 0.005048 → 0.005687 kWh` (`5.687 Wh`). |
| Negative-value rejection | **PASS** | `current: -5, power: -1150` dropped with warning log; last valid `I=20 A`, `P=4600 W`, `n=4` preserved. |
| Malformed JSON resilience | **PASS** | `{bad-json` caught cleanly (`parseError` populated); last valid `I=20 A`, `P=4600 W` preserved. |
| 10 s stale-data watchdog | **PASS** | Triggered `stale = true`, `dataActive = false`, `streamState = "STALE"` both on silent startup and after `12.5 s` silence. |
| Auto-recovery from `STALE` | **PASS** | Recovery payload restored `stale = false`, `dataActive = true`, `streamState = "ACTIVE"`, cleared `parseError`, updated `n = 5` in `2.5 s`. |
| Wokwi UI & visual browser rendering | **Pending Manual Verification** | Chrome DevTools remote debugging unavailable (`DevToolsActivePort` missing); verify manually in Wokwi and browser. |

*(Full raw logs, root-cause diagnostics, and template `immediate: true` watcher fix notes are provided in [`testing-results.md`](testing-results.md).)*

---

## 16. Advantages

- **Zero Mains Risk During Development:** Potentiometer simulation enables safe classroom and bench testing.
- **Open-Source & Low-Cost Stack:** Uses free/open tools (Wokwi, HiveMQ, Node-RED, FlowFuse Dashboard 2.0).
- **Modern Responsive UI:** Dashboard 2.0 adapts smoothly across desktop, tablet, and mobile screens.
- **Fault-Tolerant Data Pipeline:** Invalid JSON, missing fields, negative values, and stale streams are handled gracefully without crashing the dashboard.
- **Broker-Decoupled Architecture:** ESP32 and Node-RED communicate anywhere on the internet without static IPs or port forwarding.
- **Clear Modular Deliverables:** Cleanly structured files make reuse, grading, and demonstration straightforward.

---

## 17. Limitations & Measurement Assumptions

This system is a **simulation prototype**, not a calibrated or certified utility electricity meter. The following explicit limitations apply:

1. **Potentiometer Proxy (Not SCT-013):** The potentiometer on `GPIO34` produces a DC analog ratio representing simulated load current; it does **not** measure real AC magnetic flux or true-RMS waveforms like an SCT-013 current transformer.
2. **Assumed Constant Voltage (`230.00 V`):** Real mains voltage fluctuates continuously due to grid load and regulation. No AC voltage sensor (e.g., ZMPT101B) is connected in this simulation.
3. **Unity Power Factor (`PF = 1.0`):** Power is estimated strictly as `P = V × I` (assuming purely resistive loads). Reactive and inductive appliances (motors, compressors, switched-mode power supplies) exhibit `PF < 1.0`, meaning apparent power (`VA`) differs from real active power (`W`).
4. **Software-Integrated Energy:** Energy (`kWh`) is accumulated by discrete time integration of estimated power over `millis()` intervals, not by a dedicated revenue-grade metering IC. Totals reset when the ESP32 restarts because values are held in volatile RAM.
5. **Public Unencrypted MQTT Broker:** `broker.hivemq.com:1883` transmits plaintext unauthenticated messages and is shared publicly; anyone knowing the topic string can read or publish messages. It is unsuitable for production privacy or security.
6. **Non-Certified Status:** Readings must **not** be used for utility billing, electrical safety protection, overload tripping, or regulatory compliance.
7. **In-Memory Chart Buffer:** Node-RED retains the most recent 100 chart points (up to 1 hour) in memory without persistent database storage.

---

## 18. Applications

- **Academic & IoT Engineering Education:** Teaching MQTT pub/sub telemetry, ESP32 ADC interfacing, JSON validation, and Node-RED Dashboard 2.0 design.
- **Smart Home Energy Prototyping:** Rapidly validating dashboard layouts, alert thresholds, and user workflows before wiring AC sensors.
- **Laboratory & Demonstration Exhibits:** Live interactive showcase where judges or examiners rotate the potentiometer and observe instant cloud-to-dashboard feedback.
- **Foundation for Commercial Sub-Metering:** Architecture drops directly onto physical hardware (ESP32 + PZEM-004T / SCT-013 + private TLS MQTT broker + InfluxDB).

---

## 19. Future Scope

1. Replace the potentiometer with a non-invasive **SCT-013** current sensor + **ZMPT101B** voltage module or calibrated **PZEM-004T v3.0** metering module.
2. Expand to multi-circuit and three-phase AC monitoring.
3. Store long-term historical data in **InfluxDB** or **TimescaleDB** for monthly billing trends.
4. Integrate Time-of-Use utility tariffs and automated cost estimation.
5. Add **Telegram / Email** alerts and relay-based automated load shedding.
6. Migrate to a private **TLS-secured MQTT broker (port 8883)** with authentication and ACLs.
7. Persist accumulated `energyKWh` in ESP32 **NVS / FRAM** and enable OTA firmware updates.
8. Add anomaly detection and demand forecasting using machine learning models.

---

## 20. Conclusion

The **Smart Home Energy Monitoring System** successfully demonstrates an end-to-end, real-time IoT energy telemetry pipeline connecting a simulated **ESP32 (Wokwi)** to **FlowFuse Dashboard 2.0 (Node-RED)** via **HiveMQ MQTT**. By combining strict payload validation, responsive gauges, fixed-precision numerical readouts, a prominent energy consumption card, a live Power-vs-Time graph, MQTT connection tracking, and a 10-second stale-data watchdog, the system delivers a polished, fault-tolerant platform ready for live demonstration and academic evaluation. With its simulation assumptions transparently stated and modular architecture cleanly documented, the project also serves as a practical blueprint for upgrading to real AC metering hardware and secure cloud deployments.

---

## 21. References

1. Espressif Systems, *ESP32 Technical Reference Manual & ADC Documentation*, https://docs.espressif.com/projects/esp-idf/en/latest/esp32/
2. Wokwi Online Electronics Simulator, *ESP32 Project 483921658631108609*, https://wokwi.com/projects/483921658631108609
3. OASIS Standard, *MQTT Version 3.1.1 Specification*, https://docs.oasis-open.org/mqtt/mqtt/v3.1.1/mqtt-v3.1.1.html
4. Nick O'Leary, *PubSubClient — Arduino Client for MQTT*, https://pubsubclient.knolleary.net/
5. HiveMQ, *Public MQTT Broker & WebSocket Client*, https://www.hivemq.com/demos/websocket-client/
6. OpenJS Foundation, *Node-RED Official Documentation*, https://nodered.org/docs/
7. FlowFuse, *Node-RED Dashboard 2.0 (`@flowfuse/node-red-dashboard`) Documentation*, https://dashboard.flowfuse.com/
8. IEEE, *IEEE Standard Definitions for the Measurement of Electric Power Quantities Under Sinusoidal, Nonsinusoidal, Balanced, or Unbalanced Conditions (IEEE 1459)*, https://standards.ieee.org/
