/*
 * Smart Home Energy Monitoring System - ESP32 Firmware (Wi-Fi First Hardening)
 *
 * Project URL : https://wokwi.com/projects/483921658631108609
 * Board       : ESP32 DevKit v1
 * Sensor Input: Potentiometer on GPIO34 (ADC1_CH6, 12-bit: 0-4095)
 *               [Simulated proxy for current input; NOT an SCT-013 sensor]
 *
 * Wi-Fi Fixes Applied:
 *   - One-time Wi-Fi initialization in setup() with proper ordering:
 *       WiFi.persistent(false) -> WiFi.mode(WIFI_STA) -> WiFi.setSleep(false)
 *       -> WiFi.setAutoReconnect(true) -> WiFi.onEvent(...)
 *   - Removed repeated WiFi.mode(WIFI_STA) and WiFi.disconnect(false) calls
 *     from the reconnect loop (they reset active association handshakes).
 *   - Added ESP32 Wi-Fi event callback logging exact IEEE 802.11 disconnect
 *     reason codes (ARDUINO_EVENT_WIFI_STA_DISCONNECTED).
 *   - Timestamped Serial Monitor diagnostics for init, attempt #, status code
 *     + name, IP address, RSSI, gateway, DNS, and disconnect reason.
 *   - Bounded initial connection wait (15 s) + non-blocking exponential backoff
 *     (2s -> 4s -> 8s -> 16s -> 30s cap) using WiFi.reconnect() / WiFi.begin().
 *   - Explicit gate: MQTT attempts run ONLY when WiFi.status() == WL_CONNECTED.
 *
 * Preserved Configuration:
 *   - Wi-Fi  : Wokwi-GUEST, password "", channel 6
 *   - MQTT   : broker.hivemq.com:1883, QoS 0
 *   - Topic  : smart-home-energy/483921658631108609/data
 *   - Sensor : GPIO34, 0-30 A simulated current, assumed 230 V, 2 s interval
 */

#include <WiFi.h>
#include <PubSubClient.h>

// ---------------- Wi-Fi Configuration (Wokwi) --------
const char* WIFI_SSID                 = "Wokwi-GUEST";
const char* WIFI_PASSWORD             = "";
const int   WIFI_CHANNEL              = 6;       // Wokwi simulated AP channel

// ---------------- MQTT Configuration (Preserved) -----
const char* MQTT_BROKER               = "broker.hivemq.com";
const int   MQTT_PORT                 = 1883;
const char* MQTT_TOPIC                = "smart-home-energy/483921658631108609/data";

// ---------------- Hardware Configuration -------------
const int   POT_PIN                   = 34;      // ADC1_CH6 (input-only, Wi-Fi safe)
const float ASSUMED_VOLT              = 230.0f;  // Assumed nominal mains voltage (V)
const float MAX_CURRENT_A             = 30.0f;   // Full-scale simulated current (A)

// ---------------- Timing & Backoff Settings ----------
const unsigned long PUBLISH_INTERVAL_MS    = 2000;   // Telemetry cadence (2 s)
const unsigned long INITIAL_BACKOFF_MS     = 2000;   // Start backoff at 2 s
const unsigned long MAX_BACKOFF_MS         = 30000;  // Cap backoff at 30 s
const unsigned long WIFI_INIT_TIMEOUT_MS   = 15000;  // Bounded initial Wi-Fi wait
const unsigned long WIFI_POLL_LOG_MS       = 2000;   // Print status code every 2 s
const unsigned int  WIFI_MAX_BURST_RETRIES = 6;      // Burst limit before 30s cooldown
const unsigned int  MQTT_MAX_BURST_RETRIES = 6;      // Burst limit before 30s cooldown

// ---------------- Global Objects & State -------------
WiFiClient   wifiClient;
PubSubClient mqttClient(wifiClient);

char          mqttClientId[48];

unsigned long lastPublishMs       = 0;
unsigned long lastEnergyMs        = 0;
unsigned long lastWiFiAttemptMs   = 0;
unsigned long lastMqttAttemptMs   = 0;
unsigned long wifiBackoffMs       = INITIAL_BACKOFF_MS;
unsigned long mqttBackoffMs       = INITIAL_BACKOFF_MS;

unsigned int  wifiRetryCount      = 0;
unsigned int  mqttRetryCount      = 0;
unsigned int  publishFailStreak   = 0;
unsigned long publishOkCount      = 0;
unsigned long publishErrCount     = 0;

volatile bool wifiEventDisconnected    = false;
volatile int  lastWifiDisconnectReason = 0;
volatile bool wifiEventGotIp           = false;

bool          wifiInitialized     = false;
bool          wifiEverConnected   = false;
bool          wifiWasConnected    = false;
bool          mqttWasConnected    = false;
bool          wifiAttemptPending  = false;
double        energyKWh           = 0.0;

// ---------------- Diagnostic Helpers -----------------
void logPrefix(const char* tag) {
  unsigned long ms = millis();
  Serial.print("[T+");
  Serial.print(ms / 1000);
  Serial.print(".");
  Serial.print((ms % 1000) / 100);
  Serial.print("s][");
  Serial.print(tag);
  Serial.print("] ");
}

const char* wifiStatusText(wl_status_t status) {
  switch (status) {
    case WL_IDLE_STATUS:     return "WL_IDLE_STATUS";
    case WL_NO_SSID_AVAIL:   return "WL_NO_SSID_AVAIL";
    case WL_SCAN_COMPLETED:  return "WL_SCAN_COMPLETED";
    case WL_CONNECTED:       return "WL_CONNECTED";
    case WL_CONNECT_FAILED:  return "WL_CONNECT_FAILED";
    case WL_CONNECTION_LOST: return "WL_CONNECTION_LOST";
    case WL_DISCONNECTED:    return "WL_DISCONNECTED";
    default:                 return "WL_UNKNOWN";
  }
}

const char* wifiReasonText(int reason) {
  switch (reason) {
    case 1:   return "UNSPECIFIED";
    case 2:   return "AUTH_EXPIRE";
    case 3:   return "AUTH_LEAVE";
    case 4:   return "ASSOC_EXPIRE";
    case 8:   return "ASSOC_LEAVE";
    case 15:  return "4WAY_HANDSHAKE_TIMEOUT";
    case 200: return "BEACON_TIMEOUT";
    case 201: return "NO_AP_FOUND";
    case 202: return "AUTH_FAIL";
    case 203: return "ASSOC_FAIL";
    case 204: return "HANDSHAKE_TIMEOUT";
    case 205: return "CONNECTION_FAIL";
    default:  return "OTHER";
  }
}

const char* mqttStateText(int rc) {
  switch (rc) {
    case -4: return "MQTT_CONNECTION_TIMEOUT";
    case -3: return "MQTT_CONNECTION_LOST";
    case -2: return "MQTT_CONNECT_FAILED";
    case -1: return "MQTT_DISCONNECTED";
    case  0: return "MQTT_CONNECTED";
    case  1: return "MQTT_CONNECT_BAD_PROTOCOL";
    case  2: return "MQTT_CONNECT_BAD_CLIENT_ID";
    case  3: return "MQTT_CONNECT_UNAVAILABLE";
    case  4: return "MQTT_CONNECT_BAD_CREDENTIALS";
    case  5: return "MQTT_CONNECT_UNAUTHORIZED";
    default: return "MQTT_UNKNOWN_STATE";
  }
}

unsigned long computeNextBackoff(unsigned int attempt, unsigned int maxBurst) {
  if (attempt >= maxBurst) {
    return MAX_BACKOFF_MS;
  }
  unsigned long delayMs = INITIAL_BACKOFF_MS;
  for (unsigned int i = 1; i < attempt && delayMs < MAX_BACKOFF_MS; i++) {
    delayMs *= 2;
  }
  if (delayMs > MAX_BACKOFF_MS) {
    delayMs = MAX_BACKOFF_MS;
  }
  return delayMs;
}

void printWiFiDetails() {
  Serial.print("IP=");
  Serial.print(WiFi.localIP());
  Serial.print(" | GW=");
  Serial.print(WiFi.gatewayIP());
  Serial.print(" | DNS=");
  Serial.print(WiFi.dnsIP());
  Serial.print(" | RSSI=");
  Serial.print(WiFi.RSSI());
  Serial.print(" dBm | CH=");
  Serial.println(WiFi.channel());
}

// ---------------- Wi-Fi Event Handler ----------------
void onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      wifiEventGotIp = true;
      wifiEventDisconnected = false;
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      lastWifiDisconnectReason = info.wifi_sta_disconnected.reason;
      wifiEventDisconnected = true;
      wifiEventGotIp = false;
      break;
    default:
      break;
  }
}

// ---------------- One-Time Wi-Fi Init ----------------
void initWiFiOnce() {
  if (wifiInitialized) {
    return;
  }
  wifiInitialized = true;

  logPrefix("Wi-Fi");
  Serial.print("Initializing WIFI_STA | SSID=");
  Serial.print(WIFI_SSID);
  Serial.print(" | Password=<empty> | Channel=");
  Serial.println(WIFI_CHANNEL);

  // Order matters on ESP32: persistent(false) BEFORE mode(WIFI_STA)
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);          // Keep radio awake for reliable virtual AP / TCP
  WiFi.setAutoReconnect(true);   // Allow STA auto-reconnect without manual reset
  WiFi.onEvent(onWiFiEvent);

  logPrefix("Wi-Fi");
  Serial.print("MAC=");
  Serial.print(WiFi.macAddress());
  Serial.print(" | mode=WIFI_STA | sleep=OFF | autoReconnect=ON | status=");
  Serial.print((int)WiFi.status());
  Serial.print(" (");
  Serial.print(wifiStatusText(WiFi.status()));
  Serial.println(")");
}

// ---------------- Wi-Fi Connection Manager -----------
void ensureWiFiConnected(bool blockingInitial) {
  initWiFiOnce();

  // Report any asynchronous disconnect event captured by callback
  if (wifiEventDisconnected) {
    wifiEventDisconnected = false;
    logPrefix("Wi-Fi");
    Serial.print("EVENT STA_DISCONNECTED | reason=");
    Serial.print(lastWifiDisconnectReason);
    Serial.print(" (");
    Serial.print(wifiReasonText(lastWifiDisconnectReason));
    Serial.println(")");
  }

  wl_status_t st = WiFi.status();

  if (st == WL_CONNECTED) {
    if (!wifiWasConnected || wifiEventGotIp) {
      wifiEventGotIp     = false;
      wifiWasConnected   = true;
      wifiEverConnected  = true;
      wifiAttemptPending = false;
      wifiRetryCount     = 0;
      wifiBackoffMs      = INITIAL_BACKOFF_MS;

      logPrefix("Wi-Fi");
      Serial.print("CONNECTED (code=");
      Serial.print((int)st);
      Serial.print(", ");
      Serial.print(wifiStatusText(st));
      Serial.print(") | ");
      printWiFiDetails();
    }
    return;
  }

  // Transitioned from connected -> disconnected
  if (wifiWasConnected) {
    wifiWasConnected  = false;
    mqttWasConnected  = false;
    wifiRetryCount    = 0;
    wifiBackoffMs     = INITIAL_BACKOFF_MS;
    lastWiFiAttemptMs = 0;

    logPrefix("Wi-Fi");
    Serial.print("LOST (code=");
    Serial.print((int)st);
    Serial.print(", ");
    Serial.print(wifiStatusText(st));
    Serial.print(", lastReason=");
    Serial.print(lastWifiDisconnectReason);
    Serial.print(" ");
    Serial.print(wifiReasonText(lastWifiDisconnectReason));
    Serial.println(") — auto-reconnect scheduled");
  }

  unsigned long now = millis();
  if (!blockingInitial && wifiAttemptPending && (now - lastWiFiAttemptMs < wifiBackoffMs)) {
    return;
  }

  lastWiFiAttemptMs  = now;
  wifiAttemptPending = true;
  wifiRetryCount++;

  logPrefix("Wi-Fi");
  Serial.print("Attempt #");
  Serial.print(wifiRetryCount);
  if (wifiRetryCount > WIFI_MAX_BURST_RETRIES) {
    Serial.print(" (cooldown)");
  }
  Serial.print(" | status=");
  Serial.print((int)st);
  Serial.print(" (");
  Serial.print(wifiStatusText(st));
  Serial.print(") | SSID=");
  Serial.print(WIFI_SSID);
  Serial.print(" | ch=");
  Serial.println(WIFI_CHANNEL);

  // Do NOT call WiFi.disconnect() or WiFi.mode() repeatedly in the retry loop.
  // Use WiFi.begin() on first connect or hard failure; WiFi.reconnect() otherwise.
  if (!wifiEverConnected || st == WL_NO_SSID_AVAIL || st == WL_CONNECT_FAILED) {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);
  } else {
    WiFi.reconnect();
  }

  if (blockingInitial) {
    unsigned long startMs   = millis();
    unsigned long lastLogMs = startMs;

    while (WiFi.status() != WL_CONNECTED && (millis() - startMs < WIFI_INIT_TIMEOUT_MS)) {
      delay(200);
      if (millis() - lastLogMs >= WIFI_POLL_LOG_MS) {
        lastLogMs = millis();
        wl_status_t cur = WiFi.status();
        logPrefix("Wi-Fi");
        Serial.print("Waiting... status=");
        Serial.print((int)cur);
        Serial.print(" (");
        Serial.print(wifiStatusText(cur));
        Serial.print(") | elapsed=");
        Serial.print((millis() - startMs) / 1000);
        Serial.println(" s");
      }
    }

    wl_status_t finalSt = WiFi.status();
    if (finalSt == WL_CONNECTED) {
      wifiEventGotIp     = false;
      wifiWasConnected   = true;
      wifiEverConnected  = true;
      wifiAttemptPending = false;
      wifiRetryCount     = 0;
      wifiBackoffMs      = INITIAL_BACKOFF_MS;

      logPrefix("Wi-Fi");
      Serial.print("CONNECTED (code=");
      Serial.print((int)finalSt);
      Serial.print(", ");
      Serial.print(wifiStatusText(finalSt));
      Serial.print(") | ");
      printWiFiDetails();
      return;
    }

    wifiBackoffMs = computeNextBackoff(wifiRetryCount, WIFI_MAX_BURST_RETRIES);
    logPrefix("Wi-Fi");
    Serial.print("Initial connect FAILED/TIMED OUT after ");
    Serial.print(WIFI_INIT_TIMEOUT_MS / 1000);
    Serial.print(" s | status=");
    Serial.print((int)finalSt);
    Serial.print(" (");
    Serial.print(wifiStatusText(finalSt));
    Serial.print(") | lastReason=");
    Serial.print(lastWifiDisconnectReason);
    Serial.print(" (");
    Serial.print(wifiReasonText(lastWifiDisconnectReason));
    Serial.print(") | next retry in ");
    Serial.print(wifiBackoffMs / 1000);
    Serial.println(" s");
    return;
  }

  wifiBackoffMs = computeNextBackoff(wifiRetryCount, WIFI_MAX_BURST_RETRIES);
  logPrefix("Wi-Fi");
  Serial.print("Next retry in ");
  Serial.print(wifiBackoffMs / 1000);
  Serial.println(" s (if still disconnected)");
}

// ---------------- MQTT Management (Gated on Wi-Fi) ---
void ensureMQTTConnected() {
  // Strict gate: never touch MQTT or wifiClient sockets while Wi-Fi is down
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (mqttClient.connected()) {
    mqttWasConnected = true;
    return;
  }

  if (mqttWasConnected) {
    int lastRc = mqttClient.state();
    mqttWasConnected  = false;
    mqttRetryCount    = 0;
    mqttBackoffMs     = INITIAL_BACKOFF_MS;
    lastMqttAttemptMs = 0;

    logPrefix("MQTT");
    Serial.print("DISCONNECTED | rc=");
    Serial.print(lastRc);
    Serial.print(" (");
    Serial.print(mqttStateText(lastRc));
    Serial.println(") — scheduling automatic reconnect with backoff");
  }

  unsigned long now = millis();
  if (lastMqttAttemptMs != 0 && (now - lastMqttAttemptMs < mqttBackoffMs)) {
    return;
  }

  lastMqttAttemptMs = now;
  mqttRetryCount++;

  logPrefix("MQTT");
  Serial.print("Connect attempt #");
  Serial.print(mqttRetryCount);
  if (mqttRetryCount > MQTT_MAX_BURST_RETRIES) {
    Serial.print(" (cooldown)");
  }
  Serial.print(" to ");
  Serial.print(MQTT_BROKER);
  Serial.print(":");
  Serial.print(MQTT_PORT);
  Serial.print(" as ");
  Serial.print(mqttClientId);
  Serial.println(" ...");

  // Clean up any stale TCP socket ONLY while Wi-Fi is confirmed connected
  wifiClient.stop();

  if (mqttClient.connect(mqttClientId)) {
    mqttWasConnected  = true;
    mqttRetryCount    = 0;
    mqttBackoffMs     = INITIAL_BACKOFF_MS;
    publishFailStreak = 0;
    lastEnergyMs      = millis();  // Reset dt so offline gaps do not spike kWh

    logPrefix("MQTT");
    Serial.println("CONNECTED (rc=0, MQTT_CONNECTED) — ESP32 publisher active");
  } else {
    int rc = mqttClient.state();
    wifiClient.stop();
    mqttBackoffMs = computeNextBackoff(mqttRetryCount, MQTT_MAX_BURST_RETRIES);

    IPAddress brokerIp;
    bool dnsOk = (WiFi.hostByName(MQTT_BROKER, brokerIp) == 1);

    logPrefix("MQTT");
    Serial.print("CONNECT FAILED | rc=");
    Serial.print(rc);
    Serial.print(" (");
    Serial.print(mqttStateText(rc));
    Serial.print(") | DNS=");
    if (dnsOk) {
      Serial.print(brokerIp);
    } else {
      Serial.print("FAILED");
    }
    Serial.print(" | Wi-Fi=");
    Serial.print(wifiStatusText(WiFi.status()));
    Serial.print(" | next retry in ");
    Serial.print(mqttBackoffMs / 1000);
    Serial.println(" s");
  }
}

// ---------------- Setup & Main Loop ------------------
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("===================================================");
  Serial.println("  SMART HOME ENERGY MONITORING SYSTEM (ESP32)");
  Serial.println("  Wi-Fi First Diagnostics + Hardened MQTT");
  Serial.println("===================================================");

  pinMode(POT_PIN, INPUT);
  analogReadResolution(12);  // 0 - 4095
  randomSeed(micros());

  // Stable unique MQTT Client ID per boot
  uint32_t chipId = (uint32_t)(ESP.getEfuseMac() & 0xFFFFFFFF);
  snprintf(
    mqttClientId,
    sizeof(mqttClientId),
    "ESP32-Energy-%08lX-%04X",
    (unsigned long)chipId,
    (unsigned int)random(0xFFFF)
  );

  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setKeepAlive(45);      // Tolerates Wokwi jitter
  mqttClient.setSocketTimeout(15);  // Tolerates public HiveMQ handshake spikes
  mqttClient.setBufferSize(256);

  logPrefix("INIT");
  Serial.print("MQTT Target: ");
  Serial.print(MQTT_BROKER);
  Serial.print(":");
  Serial.print(MQTT_PORT);
  Serial.print(" | Topic: ");
  Serial.println(MQTT_TOPIC);

  // Step 1: Establish Wi-Fi FIRST (bounded 15 s wait, non-blocking fallback)
  ensureWiFiConnected(true);

  // Step 2: Only attempt MQTT AFTER Wi-Fi is confirmed connected
  if (WiFi.status() == WL_CONNECTED) {
    ensureMQTTConnected();
  } else {
    logPrefix("MQTT");
    Serial.println("DEFERRED — Waiting for Wi-Fi connection before attempting MQTT");
  }

  unsigned long now = millis();
  lastPublishMs = now;
  lastEnergyMs  = now;
}

void loop() {
  // 1. Always maintain Wi-Fi first
  ensureWiFiConnected(false);

  // 2. Only service/reconnect MQTT when Wi-Fi is connected
  if (WiFi.status() == WL_CONNECTED) {
    ensureMQTTConnected();
    if (mqttClient.connected()) {
      mqttClient.loop();
    }
  }

  // 3. Publish valid JSON telemetry ONLY when BOTH Wi-Fi and MQTT are connected
  unsigned long now = millis();
  if (now - lastPublishMs >= PUBLISH_INTERVAL_MS) {
    lastPublishMs = now;

    if (WiFi.status() != WL_CONNECTED) {
      logPrefix("PUB");
      Serial.print("SKIPPED — Wi-Fi not connected (code=");
      Serial.print((int)WiFi.status());
      Serial.print(", ");
      Serial.print(wifiStatusText(WiFi.status()));
      Serial.println(")");
      delay(5);
      return;
    }

    if (!mqttClient.connected()) {
      int rc = mqttClient.state();
      logPrefix("PUB");
      Serial.print("SKIPPED — MQTT not connected (rc=");
      Serial.print(rc);
      Serial.print(", ");
      Serial.print(mqttStateText(rc));
      Serial.println(")");
      delay(5);
      return;
    }

    unsigned long elapsedMs = now - lastEnergyMs;
    lastEnergyMs = now;

    // Read potentiometer ADC value (0..4095) as simulated current proxy (0..30 A)
    int   rawAdc   = analogRead(POT_PIN);
    float currentA = (rawAdc / 4095.0f) * MAX_CURRENT_A;

    // Assumed constant mains voltage and unity power factor (PF = 1.0)
    float voltageV = ASSUMED_VOLT;
    float powerW   = voltageV * currentA;

    // Numerical integration for energy (kWh): P(kW) * t(hours)
    double deltaHours = (double)elapsedMs / 3600000.0;
    energyKWh += ((double)powerW / 1000.0) * deltaHours;

    // Format fixed-precision JSON payload matching Node-RED dashboard specification
    char payload[160];
    snprintf(
      payload,
      sizeof(payload),
      "{\"current\":%.2f,\"voltage\":%.2f,\"power\":%.2f,\"energy\":%.6f}",
      currentA,
      voltageV,
      powerW,
      energyKWh
    );

    // Pump MQTT client before & after publish
    mqttClient.loop();
    bool ok = mqttClient.publish(MQTT_TOPIC, payload);
    mqttClient.loop();

    if (ok) {
      publishOkCount++;
      publishFailStreak = 0;
      logPrefix("PUB");
      Serial.print("OK (#");
      Serial.print(publishOkCount);
      Serial.print(") | ADC=");
      Serial.print(rawAdc);
      Serial.print(" | RSSI=");
      Serial.print(WiFi.RSSI());
      Serial.print("dBm -> ");
      Serial.println(payload);
    } else {
      publishErrCount++;
      publishFailStreak++;
      int rc = mqttClient.state();
      logPrefix("PUB");
      Serial.print("ERR (#");
      Serial.print(publishErrCount);
      Serial.print(", streak=");
      Serial.print(publishFailStreak);
      Serial.print(") | rc=");
      Serial.print(rc);
      Serial.print(" (");
      Serial.print(mqttStateText(rc));
      Serial.print(") | Wi-Fi=");
      Serial.println(wifiStatusText(WiFi.status()));
    }
  }

  // Cooperative yield prevents starving Wokwi's virtual Wi-Fi/lwIP task
  delay(5);
}
