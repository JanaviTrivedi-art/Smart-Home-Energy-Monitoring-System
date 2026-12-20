# Implementation Methodology

The Smart Home Energy Monitoring System was engineered using a modular, five-stage IoT development methodology that decouples sensing simulation, cloud message brokering, stream processing, visualization, and verification.

## Stage 1: Hardware Simulation & Analog Input Modeling (Wokwi)
- **Platform:** Wokwi online simulator (`https://wokwi.com/projects/483921658631108609`).
- **Controller:** ESP32 DevKit (`board-esp32-devkit-c-v4`).
- **Signal Input:** A potentiometer connects its wiper to `GPIO34` (`ADC1_CH6`), `VCC` to `3.3 V`, and `GND` to `GND`.
- **ADC Scaling:** Using 12-bit resolution (`0–4095`), raw ADC counts map linearly to simulated load current (`0.00–30.00 A`):
  $$I_{\text{sim}} = \left(\frac{\text{ADC}_{\text{raw}}}{4095}\right) \times 30.00\text{ A}$$
- *Limitation note:* This linear proxy models load variation for demonstration only; it does not sample real AC waveforms or replace an SCT-013 current transformer.

## Stage 2: Electrical Computation & JSON Serialization
- **Voltage Assumption:** Fixed nominal single-phase residential voltage $V = 230.00\text{ V}$.
- **Active Power Estimation (PF = 1.0):**
  $$P = V \times I_{\text{sim}}\quad\text{(W)}$$
- **Accumulated Energy Integration:** Over each elapsed interval $\Delta t$ (in milliseconds):
  $$E_{k} = E_{k-1} + \left(\frac{P}{1000}\right) \times \left(\frac{\Delta t}{3{,}600{,}000}\right)\quad\text{(kWh)}$$
- **Serialization:** Formatted into compact JSON every `2000 ms`:
  ```json
  {"current":5.00,"voltage":230.00,"power":1150.00,"energy":0.000100}
  ```

## Stage 3: MQTT Publish-Subscribe Transport (HiveMQ)
- **Network Access:** ESP32 joins `Wokwi-GUEST` (open simulation Wi-Fi).
- **Client Library:** `PubSubClient` with randomized client ID (`ESP32-SmartEnergy-<hex>`) to prevent collisions on the public broker.
- **Broker:** `broker.hivemq.com`, TCP port `1883` (WebSocket port `8000` for browser inspection via HiveMQ WebSocket Client).
- **Topic:** `smart-home-energy/483921658631108609/data`.
- **QoS:** `0` (at-most-once delivery), appropriate for high-frequency non-billing live telemetry.

## Stage 4: Stream Processing & Fault Handling (Node-RED)
1. **Subscription:** `mqtt in` receives UTF-8 payloads from `broker.hivemq.com:1883` on the exact project topic.
2. **Parsing:** Dedicated `json` node converts payload text to a JavaScript object.
3. **Validation & Guardrails:** A `function` node rejects non-object payloads, arrays, missing keys, `NaN`/`Infinity`, negative quantities, and unrealistic spikes (`current > 200`, `voltage > 500`, `power > 100000`).
4. **Session Analytics:** Computes cumulative `sampleCount`, `peakPower`, rolling `avgPower`, `energyWh`, and localized timestamps, storing full state in `flow` context (`shemState`) so browser refreshes restore accurate data immediately.
5. **Connection Monitoring:** A `status` node scoped to `mqtt in` maps broker events to `CONNECTED`, `RECONNECTING`, or `DISCONNECTED`.
6. **Stale-Data Detection:** A resettable `trigger` node (`duration = 10 s`, `extend = true`, `op1type = nul`) waits silently while heartbeats arrive every ~2 s. If 10 seconds pass with no valid message, it fires `stale: true`, activating the red banner alert, diagnostic text update, and a single non-spamming toast notification.
7. **Exception Capture:** A `catch` node captures malformed JSON errors and updates status diagnostics without crashing the runtime.

## Stage 5: Real-Time Visualization (FlowFuse Dashboard 2.0)
- Built strictly with `@flowfuse/node-red-dashboard` (`v1.40.1`), using a responsive 12-column grid layout with breakpoints at `0 px`, `576 px`, `768 px`, and `1024 px`.
- Separates system status, gauges, numerical readouts + Energy KPI card, real-time Power-vs-Time line chart, and diagnostics into distinct visual groups.
- All `ui-template` components use full-state updates with `resendOnRefresh: true` and `storeOutMessages: true` plus a 1-second client-side age counter so the UI remains accurate across page reloads.

## Stage 6: Verification & Packaging
- Validate flow JSON schema, unique node IDs, zero broken wires, and JavaScript syntax of every `function` node.
- Run Node-RED against the generated `flow.json` and confirm HTTP availability of the Dashboard 2.0 endpoint and live broker connection.
- Publish real MQTT telemetry sequences to `broker.hivemq.com:1883` covering normal load, changing load, energy accumulation, malformed payload rejection, and >10 s silence stale-data detection.
- Package all source code, flow JSON, documentation, and checklists into a clean distributable ZIP archive (excluding `node_modules`).
