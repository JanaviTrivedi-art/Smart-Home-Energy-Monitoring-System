# Node-RED Backend & Dashboard 2.0

This folder contains the complete, importable **Node-RED FlowFuse Dashboard 2.0** backend for the **Smart Home Energy Monitoring System**.

## Contents
- `flow.json` — Complete 40-node importable flow (MQTT In, JSON parser, strict payload validation, gauges, numerical readouts, Energy KPI card, live power line chart, MQTT status monitoring, 10-second stale-data watchdog, toast notification, error handling, and debug nodes).
- `package.json` — Declares the required `@flowfuse/node-red-dashboard` (`^1.40.1`) dependency and start scripts.

> **Important:** This project uses **FlowFuse Dashboard 2.0** (`@flowfuse/node-red-dashboard`), NOT the deprecated classic `node-red-dashboard` package.

## MQTT Configuration (Preserved)
| Parameter | Value |
|-----------|-------|
| Broker | `broker.hivemq.com` |
| TCP Port | `1883` |
| WebSocket Port (browser test client) | `8000` |
| Topic | `smart-home-energy/483921658631108609/data` |
| QoS | `0` |
| Datatype | `utf8` (fed explicitly into the JSON parser node) |

## Expected JSON Payload
```json
{
  "current": 5.00,
  "voltage": 230.00,
  "power": 1150.00,
  "energy": 0.000100
}
```

## Option 1: Run Standalone on Port 1881 (Recommended)
Double-click **`start-dashboard.bat`**, or run from PowerShell inside this `node-red/` directory:
```powershell
npm install
npm start
```
Then open:
- **Live Dashboard:** http://localhost:1881/dashboard/energy
- **Node-RED Editor:** http://localhost:1881

*(Port `1881` is enforced in both `package.json` and `settings.js` so any existing Node-RED instance on port `1880` remains completely untouched.)*

## Option 2: Import into an Existing Node-RED Installation
1. Ensure `@flowfuse/node-red-dashboard` is installed (`Manage palette → Install`).
2. Open your Node-RED editor (e.g., http://localhost:1880).
3. Go to **Menu (☰) → Import → Select a file to import** and pick `node-red/flow.json`.
4. If you already have another `ui-base` node using `/dashboard`, open the `SMART HOME ENERGY MONITORING SYSTEM` page config node (`ui-page`) and assign it to your existing `ui-base` node (or change the new `ui-base` path to `/energy-app`).
5. Click **Deploy**.
6. Open `<host>:<port>/dashboard/energy`.

## Flow Pipeline Stages
1. **MQTT In** — Subscribes to `smart-home-energy/483921658631108609/data` on `broker.hivemq.com:1883` (QoS 0).
2. **Parse JSON Payload** — Converts UTF-8 MQTT string into a JavaScript object.
3. **Catch Errors** — Captures malformed JSON or runtime errors without crashing the dashboard.
4. **Validate & Extract Telemetry** — Rejects null/array/non-numeric/negative/out-of-range payloads; computes peak power, average power, sample count, Wh equivalent, and formatted timestamp.
5. **Format Readouts & Status** — Produces fixed-precision strings with consistent units (`A`, `V`, `W`, `kWh`).
6. **Dashboard Gauges** — Half-circle needle gauges for Current (0–30 A), Voltage (0–280 V), and Power (0–7000 W).
7. **Energy Monitor KPI Card** — Prominent `kWh` hero readout with `Wh`, Peak/Average Power, assumed Power Factor, and simulation disclaimer.
8. **Real-Time Power Graph** — Live smooth line chart (X-axis: Time, Y-axis: Power in W), retaining the last 100 points / 1 hour.
9. **MQTT Connection Monitor** — `status` node scoped to `mqtt in`, reporting `CONNECTED`, `RECONNECTING`, or `DISCONNECTED`.
10. **10s Stale-Data Watchdog** — Resettable `trigger` node (`extend: true`, `10 s`) emitting a red banner alert, diagnostic update, and top-right toast notification if no valid message arrives for 10+ seconds.
