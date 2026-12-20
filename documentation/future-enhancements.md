# Future Enhancements

While the current project delivers a fully functional simulated Smart Home Energy Monitoring System, several engineering upgrades can evolve it into a production-ready residential metering and energy management platform:

## 1. Real AC Sensing Hardware
- **Current Sensing:** Replace the GPIO34 potentiometer proxy with a non-invasive split-core current transformer such as **SCT-013-030** or **SCT-013-000** (with proper burden resistor, DC biasing circuit, and TVS/clamping protection) sampled for true-RMS current calculation.
- **Voltage Sensing:** Add a step-down isolation transformer module such as **ZMPT101B** to measure real mains AC voltage fluctuations instead of assuming a constant 230 V.
- **Dedicated Energy Metering IC:** Migrate from software ADC estimation to a calibrated metering IC such as **PZEM-004T v3.0**, **HLW8032**, or **ADE7953** for hardware-accelerated true-RMS voltage, current, active/reactive power, frequency, and power factor (PF) computation.

## 2. Three-Phase & Multi-Circuit Monitoring
- Scale to multiple CT channels (lighting, HVAC, water heater, kitchen appliances) or three-phase mains (`L1`, `L2`, `L3`) to enable circuit-level load disaggregation and imbalance detection.

## 3. Time-Series Database & Historical Analytics
- Persist incoming MQTT telemetry in **InfluxDB** or **TimescaleDB** for long-term storage beyond Node-RED's in-memory 100-point chart buffer.
- Generate daily, weekly, and monthly energy summaries, peak-demand heatmaps, and year-over-year comparisons.

## 4. Electricity Tariff & Cost Estimation
- Integrate slab-based or Time-of-Use (ToU) utility tariff schedules to compute real-time estimated billing cost and projected monthly utility bills.

## 5. Automated Alerts & Demand Response
- Add threshold-based alerts via **Telegram**, **Email**, **Pushover**, or **SMS** when instantaneous power exceeds a configurable budget or when stale data persists.
- Integrate smart relays or Matter/MQTT smart plugs for automated load shedding of non-essential loads during peak tariff periods.

## 6. MQTT Security & Private Broker Deployment
- Migrate from the unauthenticated public `broker.hivemq.com` broker to a private **HiveMQ Cloud**, **EMQX**, or self-hosted **Eclipse Mosquitto** broker.
- Enforce **TLS encryption (port 8883)**, username/password or client-certificate authentication, and strict topic ACLs.

## 7. Non-Volatile Energy Persistence & OTA Updates
- Store accumulated `energyKWh` periodically in ESP32 **NVS / Preferences** (or external FRAM/EEPROM) so energy totals survive power outages and resets.
- Support Over-the-Air (**OTA**) firmware updates for deployed residential nodes.

## 8. Machine Learning & Anomaly Detection
- Apply forecasting models (ARIMA, Prophet, LSTM) to predict daily energy demand.
- Detect abnormal standby loads, appliance faults, or sudden consumption spikes automatically.
