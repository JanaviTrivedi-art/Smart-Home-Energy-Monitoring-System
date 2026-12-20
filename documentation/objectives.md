# Project Objectives

## Primary Objective
To design, implement, validate, and document a complete real-time **Smart Home Energy Monitoring System** following the IoT pipeline:

`Wokwi → ESP32 → MQTT → HiveMQ → Node-RED → FlowFuse Dashboard 2.0`

## Specific Objectives
1. **Simulate Load Sensing on ESP32:** Interface a potentiometer with `GPIO34` (`ADC1_CH6`) on an ESP32 inside Wokwi to emulate varying electrical load current in a safe, repeatable, hardware-free environment.
2. **Compute Electrical Parameters:** Estimate instantaneous active power using `P = V × I` (assuming `V = 230.00 V` and `PF = 1.0`) and accumulate energy consumption (`kWh`) through time integration.
3. **Establish Reliable MQTT Telemetry:** Connect the ESP32 via `Wokwi-GUEST` Wi-Fi and `PubSubClient` to `broker.hivemq.com:1883` and publish well-formed JSON payloads approximately every 2 seconds to `smart-home-energy/483921658631108609/data`.
4. **Build a Robust Node-RED Data Pipeline:** Parse incoming UTF-8 MQTT strings into JSON objects, enforce schema/range validation, gracefully handle malformed payloads with `catch` nodes, and compute session metrics (peak power, average power, sample count).
5. **Develop a Modern Dashboard 2.0 Interface:** Build a responsive, visually polished dashboard using `@flowfuse/node-red-dashboard` (not deprecated classic Dashboard) containing:
   - Current gauge and numerical display (A)
   - Voltage gauge and numerical display (V)
   - Power gauge and numerical display (W)
   - Prominent accumulated energy display (kWh)
   - Real-time Power vs. Time line chart
   - Live MQTT status, incoming data activity indicator, last message timestamp, and 10-second stale-data warning
6. **Verify End-to-End Reliability:** Test connectivity, message parsing, load responsiveness, energy accumulation, live graphing, and stale-data alerting using reproducible verification steps without fabricating test claims.
7. **Document Limitations & Academic Deliverables:** Clearly state all simulation assumptions and deliver an importable Node-RED flow, reference firmware, modular technical documents, and a complete academic project report.
