# Testing and Verification Results

All automated server, HTTP, Socket.IO, MQTT broker, validation, error handling, stale-data watchdog, and recovery checks were re-executed live after diagnosing and resolving the stopped port `1881` Node-RED background process.

> **Verification Transparency Note:** Chrome DevTools remote debugging was unavailable on this machine (`DevToolsActivePort` not found at `C:\Users\PC\AppData\Local\Google\Chrome\User Data\DevToolsActivePort`). Tests requiring direct browser UI rendering or interaction inside the **Wokwi web editor** are explicitly marked **Pending Manual Verification** below rather than claimed as passed.

---

## Diagnostic Findings (Why `localhost:1881/dashboard/energy` Stopped Loading)
- **Root Cause:** The earlier background Node-RED server task (`task-61`) was canceled by the host runtime at `17:59:30 IST` (`2026-12-20T12:29:30Z`), stopping the listener on port `1881`. No crash or fatal error occurred in Node-RED or FlowFuse Dashboard 2.0 logs.
- **Additional Configuration Improvements Applied:**
  1. Changed `uiPort` in `node-red/settings.js` from `1880` → `1881` so standalone launches never collide with the existing Node-RED instance on port `1880`.
  2. Removed the `start:default-port` (`1880`) script from `node-red/package.json`.
  3. Added `node-red/start-dashboard.bat` so the dashboard can be launched independently in a persistent Windows console window outside the chat session.
  4. Patched both `ui-template` widgets (`shem000000tpl01` and `shem000000tpl02`) in `node-red/flow.json` to use `immediate: true` Vue watchers so browser refreshes immediately display the latest telemetry/stale state.

---

## Environment Summary
| Item | Verified Value |
|------|----------------|
| Node.js | `v26.15.1` |
| npm | `11.21.3` |
| Node-RED | `v5.0.11` |
| FlowFuse Dashboard 2.0 | `@flowfuse/node-red-dashboard` `1.41.0` (`^1.40.1` in `package.json`) |
| Standalone Port | `1881` *(existing Node-RED on port `1880` PID `18136` untouched)* |
| Dashboard URL | `http://localhost:1881/dashboard/energy` |
| MQTT Broker | `broker.hivemq.com:1883` |
| MQTT Topic (QoS 0) | `smart-home-energy/483921658631108609/data` |
| Verification Date | `2026-12-20` (`18:09 IST`) |

---

## Test Matrix

| # | Test Case | Status | Verification Evidence |
|---|-----------|--------|-----------------------|
| 1 | Flow JSON structure, unique IDs, wire integrity, and JS syntax check | **PASS** | `40` nodes, `0` broken wires, `0` missing config refs, all `6` `function` nodes compiled cleanly. |
| 2 | Existing Node-RED installation on port `1880` untouched | **PASS** | Port `1880` remained listening on PID `18136` throughout diagnosis, restart, and testing. |
| 3 | FlowFuse Dashboard 2.0 HTTP & WebSocket endpoints on port `1881` | **PASS** | `127.0.0.1:1881/dashboard/energy` → `HTTP 200 (1596 B)`; `localhost:1881/dashboard/energy` → `HTTP 200 (1596 B)`; `/dashboard/socket.io/?EIO=4&transport=polling` → `HTTP 200` (`has sid: true`). |
| 4 | Deployed configuration & widget inventory | **PASS** | `40` nodes (`3` gauges, `1` chart, `8` text displays, `2` templates with `immediate: true`, `1` toast notification); broker `broker.hivemq.com:1883`, topic `smart-home-energy/483921658631108609/data`, QoS `0`. |
| 5 | HiveMQ MQTT broker connection | **PASS** | Node-RED log: `Connected to broker: mqtt://broker.hivemq.com:1883`; `shemState.mqttStatus = "CONNECTED"`. |
| 6 | Initial startup stale-data watchdog | **PASS** | With zero initial publishes, startup state cleanly transitioned to `dataActive: false`, `stale: true`, `streamState: "STALE"`, `warningText: "WARNING: No MQTT message received for 10+ seconds"`. |
| 7 | JSON parsing, load variation (Current & Power), Voltage | **PASS** | Live MQTT publishes `2.00 → 5.00 → 12.50 → 20.00 A` at `230.00 V` produced `460 → 1150 → 2875 → 4600 W` (`peakPower = 4600 W`, `avgPower = 2271.25 W`, `sampleCount = 4`). |
| 8 | Energy accumulation (`kWh`) | **PASS** | Monotonically progressed `0.000256 → 0.000895 → 0.002492 → 0.005048 → 0.005687 kWh` (`energyWh = 5.687`). |
| 9 | Negative/out-of-range payload validation rejection | **PASS** | Publishing `{"current":-5,"voltage":230,"power":-1150,"energy":0.006}` logged `[warn] Dropped payload: field "current" cannot be negative (-5)` and kept `I=20 A`, `P=4600 W`, `n=4`. |
| 10 | Malformed JSON `catch` handling | **PASS** | Publishing `{bad-json` populated `parseError` without crashing or corrupting valid readings (`I=20 A`, `P=4600 W`). |
| 11 | 10-second stale-data watchdog during stream silence | **PASS** | After `12.5 s` of silence (with MQTT `PINGREQ` keepalive active), watchdog set `stale: true`, `dataActive: false`, `streamState: "STALE"`. |
| 12 | Automatic recovery from `STALE` → `ACTIVE` | **PASS** | Recovery payload `{current:5, voltage:230, power:1150, energy:0.005687}` restored `stale: false`, `dataActive: true`, `streamState: "ACTIVE"`, cleared `parseError`, and incremented `sampleCount` to `5` within `2.5 s`. |
| 13 | Wokwi ESP32 Wi-Fi (`Wokwi-GUEST`) & live Wokwi MQTT publishing | **Pending Manual Verification** | `0` pre-existing Wokwi messages arrived during the `4 s` listen window (simulation not running). Chrome remote debugging was unavailable to open Wokwi. |
| 14 | Visual browser rendering of Dashboard 2.0 gauges, Energy card, live Power chart, and toast alert | **Pending Manual Verification** | Chrome DevTools remote debugging unavailable (`DevToolsActivePort` missing). Open `http://localhost:1881/dashboard/energy` directly in Chrome/Edge to verify visually and capture screenshots. |

---

## Captured Live Test Output (`2026-12-20 18:09 IST`)

```text
=== 1. WAIT FOR NODE-RED & DASHBOARD 2.0 ON PORT 1881 ===
127.0.0.1:1881/dashboard/energy -> HTTP 200 (1596 B)
localhost:1881/dashboard/energy -> HTTP 200 (1596 B)
socket.io polling handshake     -> HTTP 200 (has sid: true)
=== 2. VERIFY DEPLOYED FLOW & WIDGETS ===
Nodes: 40 | Gauges: 3 | Texts: 8 | Charts: 1 | Templates: 2 | Notifications: 1
Broker: broker.hivemq.com:1883 | Topic: smart-home-energy/483921658631108609/data | QoS: 0
Template immediate watchers -> tpl01: true, tpl02: true
=== 3. CHECK INITIAL STATE & CONNECT TO HIVEMQ ===
Initial state: {"mqttStatus":"CONNECTED","mqttClass":"ok","current":null,"voltage":null,"power":null,"energy":null,"energyWh":null,"peakPower":0,"avgPower":0,"powerSum":0,"sampleCount":0,"lastTsMs":null,"lastTsIso":null,"lastTsLocal":"No messages yet","dataActive":false,"stale":true,"streamState":"STALE","streamText":"NO DATA (>10s)","warningText":"WARNING: No MQTT message received for 10+ seconds","parseError":""}
Test MQTT client CONNECTED to broker.hivemq.com:1883
=== 4. LISTEN 4s FOR LIVE WOKWI ESP32 TRAFFIC ===
Pre-existing live Wokwi messages observed: 0
=== 5. TEST SIMULATED POTENTIOMETER LOAD PROGRESSION ===
PUB I=2A P=460W E=0.000256kWh -> STATE I=2A V=230V P=460W E=0.000256kWh peak=460W avg=460W n=1 mqtt=CONNECTED stream=ACTIVE
PUB I=5A P=1150W E=0.000895kWh -> STATE I=5A V=230V P=1150W E=0.000895kWh peak=1150W avg=805W n=2 mqtt=CONNECTED stream=ACTIVE
PUB I=12.5A P=2875W E=0.002492kWh -> STATE I=12.5A V=230V P=2875W E=0.002492kWh peak=2875W avg=1495W n=3 mqtt=CONNECTED stream=ACTIVE
PUB I=20A P=4600W E=0.005048kWh -> STATE I=20A V=230V P=4600W E=0.005048kWh peak=4600W avg=2271.25W n=4 mqtt=CONNECTED stream=ACTIVE
=== 6. TEST NEGATIVE VALUE VALIDATION REJECTION ===
AFTER NEGATIVE PAYLOAD -> I=20A P=4600W n=4 (expected still 20A / 4600W / n=4)
=== 7. TEST MALFORMED JSON CATCH HANDLING ===
AFTER BAD JSON -> I=20A P=4600W parseError="Expected property name or '}' in JSON at position 1 (line 1 column 2)"
=== 8. TEST 10s STALE-DATA WATCHDOG ===
AFTER 12.5s SILENCE -> stale=true dataActive=false streamState=STALE warning="WARNING: No MQTT message received for 10+ seconds"
=== 9. TEST AUTO-RECOVERY FROM STALE -> ACTIVE ===
AFTER RECOVERY -> stale=false dataActive=true streamState=ACTIVE I=5A V=230V P=1150W E=0.005687kWh peak=4600W avg=2047W n=5 parseError=""
=== ALL CHECKS FINISHED ===
```


---

## 3-Band Load & Overload Detection Verification (`2026-12-20 19:24 IST`)

Implemented **zero-duplicate** threshold-based overload detection directly inside `node-red/flow.json`:
- **0.00 – 14.99 A:** GREEN — `NORMAL`
- **15.00 – 20.00 A:** AMBER — `HIGH`
- **> 20.00 – 30.00 A:** RED — `OVERLOAD`
- **Total Nodes:** `40` (`3` gauges, `1` notification node reused via dynamic `msg.ui_update.color`, `0` duplicates added)
- **Current Gauge (`shem000000gau01`):** `min: 0`, `max: "30"`, segments at `0` (`#22c55e` `NORMAL`), `15` (`#f59e0b` `HIGH`), `20.01` (`#ef4444` `OVERLOAD`), plus dynamic `class` (`shem-gauge-overload` / `shem-gauge-high`) and `ui_update.label`.
- **Notifications (`shem000000noti01`):** Edge-triggered red toast (`#dc2626`, `8 s`) on `NORMAL/HIGH → OVERLOAD` and green recovery toast (`#16a34a`, `6 s`) on `OVERLOAD → NORMAL/HIGH`. Stale toast explicitly sets `#dc2626`.

### Captured Live MQTT Sweep Output
```text
DASHBOARD HTTP: 200 | bytes: 1596
CURRENT GAUGE: min=0, max=30, segments=[0: NORMAL, 15: HIGH, 20.01: OVERLOAD]
TOTAL NODES: 40 | GAUGES: 3 | NOTIFICATIONS: 1
HIVEMQ CONNACK: 20020000
TEST 14.99 A -> I=14.99 A | P=3447.70 W | E=0.002915 kWh | loadStatus=NORMAL   | overload=false | warning="Normal — receiving live telemetry"
TEST 15.00 A -> I=15.00 A | P=3450.00 W | E=0.004832 kWh | loadStatus=HIGH     | overload=false | warning="HIGH LOAD: 15.00 A (approaching 20 A limit)"
TEST 20.00 A -> I=20.00 A | P=4600.00 W | E=0.007388 kWh | loadStatus=HIGH     | overload=false | warning="HIGH LOAD: 20.00 A (approaching 20 A limit)"
TEST 20.50 A -> I=20.50 A | P=4715.00 W | E=0.010007 kWh | loadStatus=OVERLOAD | overload=true  | warning="OVERLOAD: 20.50 A exceeds 20.00 A limit!"
TEST 25.00 A -> I=25.00 A | P=5750.00 W | E=0.013201 kWh | loadStatus=OVERLOAD | overload=true  | warning="OVERLOAD: 25.00 A exceeds 20.00 A limit!"
TEST 30.00 A -> I=30.00 A | P=6900.00 W | E=0.017034 kWh | loadStatus=OVERLOAD | overload=true  | warning="OVERLOAD: 30.00 A exceeds 20.00 A limit!"
TEST 18.00 A -> I=18.00 A | P=4140.00 W | E=0.019334 kWh | loadStatus=HIGH     | overload=false | warning="HIGH LOAD: 18.00 A (approaching 20 A limit)"
TEST 10.00 A -> I=10.00 A | P=2300.00 W | E=0.020612 kWh | loadStatus=NORMAL   | overload=false | warning="Normal — receiving live telemetry"
```

> **Note on `15.00 A` Band:** Per the approved 3-band specification (`0–14.99 A: NORMAL`, `15–20.00 A: HIGH`, `>20.00–30.00 A: OVERLOAD`), `15.00 A` evaluates to **`HIGH`** (while `14.99 A` evaluates to `NORMAL`).
> **Manual Visual Verification Still Required:** Browser rendering of the pulsing `OVERLOAD WARNING` banner, red/green toast colors, `.shem-gauge-overload` highlight border, and live Wokwi `0–30 A` potentiometer sweep must be confirmed visually in Chrome/Edge (Chrome remote debugging unavailable).


---

## MQTT Connectivity & 3-Layer Diagnostics Hardening (`2026-12-20 20:28 IST`)

### Measured Root Cause Findings
1. **Independent MQTT connections:** Node-RED's subscriber and ESP32's publisher are independent clients on `broker.hivemq.com:1883`. Node-RED stayed `CONNECTED` (and automatically reconnected in `16 s` after a brief broker drop logged at `20:17:45 → 20:18:01`), whereas Wokwi stopped publishing at `07:39:53 pm` (`sampleCount: 133`, `peakPower: 6900 W`).
2. **Public HiveMQ broker latency variance:** Live TCP probes measured:
   - Probe 1 (`19:41 IST`): TCP `444 ms`, `CONNACK` `636 ms`, `PINGRESP RTT` `818 ms`.
   - Probe 2 (`20:25 IST`): TCP `336 ms`, **`CONNACK` `4,704 ms`**, `PINGRESP RTT` `680 ms`.
   - Probe 3 (`20:27 IST`): `CONNACK` `638 ms`.
   This confirms multi-second public-broker handshake spikes contribute directly to transient ESP32 disconnects when timeouts are tight or retries hammer the broker.
3. **Firmware issues addressed in `wokwi/sketch.ino` (backup preserved at `wokwi/sketch.ino.bak`):**
   - Calls `wifiClient.stop()` before and after failed `mqttClient.connect()` calls to prevent leaked lwIP sockets.
   - Added DNS resolution check (`WiFi.hostByName`) on MQTT connection failure to differentiate DNS/Wokwi-network issues from broker refusals.
   - Strict exponential backoff sequence (`2 s → 4 s → 8 s → 16 s → 30 s` cap, max `6` burst retries before `30 s` cooldown), resetting cleanly on reconnect.
   - Stable per-boot `mqttClientId`, `setKeepAlive(45)`, `setSocketTimeout(15)`, `setBufferSize(256)`, `delay(5)` cooperative yield, and `mqttClient.loop()` on every cycle + before/after `publish()`.
   - Removed destructive `WiFi.disconnect(false)` on every retry (driver reset only every 3rd consecutive Wi-Fi failure) and kept Wi-Fi resets completely decoupled from MQTT reconnects.
4. **Node-RED 3-layer diagnostics (`node-red/flow.json`, still `40` nodes):**
   - Explicitly separates **MQTT Broker (`Node-RED ↔ HiveMQ`)**, **ESP32 Telemetry Publisher (`DATA LIVE` / `ESP32 PUBLISHER INACTIVE` / `WAITING FOR ESP32`)**, and **Data Freshness (`DATA LIVE` / `DATA STALE (>10s)`)**.
   - Banner border turns green **only** when broker is `CONNECTED` **and** telemetry is `DATA LIVE` **and** `!stale` **and** `!overload` (never shows healthy merely because Node-RED's subscriber is connected).
   - Preserved `broker.hivemq.com:1883`, topic, QoS `0`, port `1881`, `/dashboard/energy`, 10 s watchdog, all gauges/charts/KPIs, and 3-band overload detection.

### Tests A–G Status
| Test | Description | Status | Evidence |
|------|-------------|--------|----------|
| **TEST A** | Initial Wokwi connection (Wi-Fi + ESP32 MQTT + telemetry) | **Pending Manual (Wokwi)** | Chrome remote debugging unavailable (`DevToolsActivePort` missing). Paste updated `sketch.ino` into Wokwi and verify Serial Monitor. |
| **TEST B** | 10-minute continuous Wokwi operation | **Pending Manual (Wokwi)** | Requires live Wokwi session running 10+ minutes. |
| **TEST C** | Wi-Fi interruption & recovery | **Pending Manual (Wokwi)** | Requires manual simulation/disconnect inside Wokwi. |
| **TEST D** | MQTT interruption & auto-reconnect | **Partial — Node-RED Verified / ESP32 Pending** | Node-RED auto-reconnected in `16 s` (`20:17:45 → 20:18:01`). ESP32 backoff recovery requires live Wokwi run. |
| **TEST E** | Publisher stopped (>10 s stale warning) | **PASS (Automated)** | `mqtt: 'CONNECTED'`, `stale: true`, `dataActive: false`, `streamText: 'ESP32 PUBLISHER INACTIVE'`, `warning: 'DATA STALE: No ESP32 telemetry received for >10s'`. |
| **TEST F** | Publisher restarted (stale cleared, live resumed) | **PASS (MQTT Test Publisher)** | `stale: false`, `dataActive: true`, `streamText: 'DATA LIVE'` immediately upon resumed publish. Live Wokwi restart pending manual check. |
| **TEST G** | Threshold sweep (`14.99`, `15`, `20`, `20.5`, `25`, `30 A`) | **PASS (Automated via HiveMQ)** | `14.99=NORMAL`, `15.00=HIGH`, `20.00=HIGH`, `20.50=OVERLOAD`, `25.00=OVERLOAD`, `30.00=OVERLOAD`. |

### Captured Raw Output (`2026-12-20 20:27 IST`)
```text
DASH HTTP: 200
SIO HANDSHAKE: 200
DIAG LABELS: MQTT Broker (Node-RED ↔ HiveMQ) | ESP32 Telemetry Publisher | nodes: 40 | has3Layer: true
TEST E (Publisher stopped >10s): {
  mqtt: 'CONNECTED',
  stale: true,
  dataActive: false,
  streamText: 'ESP32 PUBLISHER INACTIVE',
  warning: 'DATA STALE: No ESP32 telemetry received for >10s'
}
TEST PUBLISHER CONNACK in 638ms: 20020000
TEST G 14.99A -> { I: 14.99, P: 3447.7, E: 0.011915, loadStatus: 'NORMAL', overload: false, streamText: 'DATA LIVE', stale: false }
TEST G 15.00A -> { I: 15,    P: 3450,   E: 0.013832, loadStatus: 'HIGH',   overload: false, streamText: 'DATA LIVE', stale: false }
TEST G 20.00A -> { I: 20,    P: 4600,   E: 0.016388, loadStatus: 'HIGH',   overload: false, streamText: 'DATA LIVE', stale: false }
TEST G 20.50A -> { I: 20.5,  P: 4715,   E: 0.019007, loadStatus: 'OVERLOAD', overload: true, streamText: 'DATA LIVE', stale: false }
TEST G 25.00A -> { I: 25,    P: 5750,   E: 0.022201, loadStatus: 'OVERLOAD', overload: true, streamText: 'DATA LIVE', stale: false }
TEST G 30.00A -> { I: 30,    P: 6900,   E: 0.026034, loadStatus: 'OVERLOAD', overload: true, streamText: 'DATA LIVE', stale: false }
TEST F (Resumed -> DATA LIVE, stale cleared): true
```
