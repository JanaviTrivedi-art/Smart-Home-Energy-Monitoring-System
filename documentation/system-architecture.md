# System Architecture

## End-to-End Architectural Layers
The **Smart Home Energy Monitoring System** follows a clean four-layer IoT architecture connecting an edge simulation node to a browser-based real-time monitoring dashboard via lightweight publish-subscribe messaging.

```
[1. Perception / Simulation Layer]   Wokwi ESP32 + Potentiometer (GPIO34)
                 │  Wi-Fi (Wokwi-GUEST)
                 ▼
[2. Transport / Messaging Layer]     HiveMQ Public MQTT Broker (broker.hivemq.com:1883)
                 │  MQTT Subscribe (QoS 0, UTF-8 JSON)
                 ▼
[3. Processing / Backend Layer]      Node-RED Flow Engine (Parse → Validate → Watchdog → State)
                 │  Socket.IO Real-Time Push
                 ▼
[4. Application / UI Layer]          FlowFuse Dashboard 2.0 (Gauges, KPIs, Chart, Alerts)
```

*(See [`architecture.mmd`](architecture.mmd) for the editable Mermaid flowchart source.)*

## Layer Responsibilities

### 1. Edge Simulation Layer (`wokwi/`)
- **Hardware Model:** ESP32 DevKit (`ADC1_CH6` on `GPIO34` — input-only ADC pin free from Wi-Fi ADC2 contention).
- **Signal Conversion:** 12-bit potentiometer reading (`0–4095`) scaled to `0.00–30.00 A` simulated current.
- **Computation:** `V = 230.00 V` (assumed constant), `PF = 1.0`, `P = V × I`, and discrete energy integration into `kWh`.
- **Publishing:** `PubSubClient` emits JSON messages roughly every `2 s` over Wi-Fi (`Wokwi-GUEST`).

### 2. Cloud Messaging Layer (`HiveMQ`)
- **Broker:** `broker.hivemq.com`
- **TCP Port:** `1883` (used by ESP32 and Node-RED)
- **WebSocket Port:** `8000` (used by HiveMQ browser WebSocket debugging client)
- **Topic:** `smart-home-energy/483921658631108609/data`
- **Decoupling Benefit:** Neither ESP32 nor Node-RED needs to know the other's IP address or run behind port forwarding/NAT rules.

### 3. Processing Layer (`node-red/flow.json`)
| Node / Stage | Role |
|--------------|------|
| `mqtt in` | Maintains persistent broker connection and subscribes at QoS 0. |
| `json` | Parses raw UTF-8 MQTT string payloads into structured objects. |
| `catch` | Intercepts malformed JSON and logs errors cleanly to debug & banner state. |
| `Validate & Extract Telemetry` | Verifies required keys (`current`, `voltage`, `power`, `energy`), finite numeric types, non-negative bounds, and realistic upper ceilings; tracks `sampleCount`, `peakPower`, `avgPower`, timestamps, and `energyWh`. |
| `Format Readouts & Status` | Formats fixed-decimal readings with consistent units (`A`, `V`, `W`, `kWh`) and human-readable diagnostic strings. |
| `10s Stale-Data Watchdog` | Resettable `trigger` node (`extend: true`, `10 s`) emitting stale warning and toast notification when incoming messages cease. |
| `Watch MQTT Connection` | `status` node scoped to `mqtt in` mapping broker state to `CONNECTED`, `RECONNECTING`, or `DISCONNECTED`. |
| `Init State & Arm Watchdog` | Startup `inject` (`once: true`) initializing clean `WAITING` dashboard state and arming the 10 s timeout. |

### 4. Presentation Layer (`FlowFuse Dashboard 2.0`)
Responsive 12-column grid page at `/dashboard/energy`:
1. **Group 1 — System Status & Live Overview:** Dark-slate executive header banner with title, MQTT connection pill, `ACTIVE`/`WAITING`/`STALE` pill, live ticking age counter, broker/topic chips, sample count, and conditional red stale-data alert box.
2. **Group 2 — Electrical Parameter Gauges:** Three side-by-side half-circle needle gauges (Current `0–30 A`, Voltage `0–280 V`, Power `0–7000 W`) with green/amber/red thresholds.
3. **Group 3 — Numerical Readings & Energy Monitor:** Four crisp `ui-text` readouts (`A`, `V`, `W`, `kWh`) plus a prominent hero **Energy Monitor KPI Card** (`kWh`, `Wh`, Peak/Avg Power, assumed PF, and explicit simulation disclaimer).
4. **Group 4 — Real-Time Power Graph:** Full-width smooth `ui-chart` line plot (X-axis: Time, Y-axis: Power in W), auto-scaling upward from `0 W`, retaining up to `100` samples or `1 hour`.
5. **Group 5 — Connection & Data Diagnostics:** Dedicated native `ui-text` cards for MQTT Status, Data Stream, Last Message Timestamp, and 10 s Watchdog Status.
