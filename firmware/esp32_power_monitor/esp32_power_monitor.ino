#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "config.h"

RTC_DATA_ATTR uint32_t g_bootCount = 0;

namespace {

constexpr char kFirmwareVersion[] = "1.0.0";

enum class LedMode {
  Booting,
  Connecting,
  Online,
  HeartbeatError,
};

LedMode g_ledMode = LedMode::Booting;
unsigned long g_nextWifiAttemptAt = 0;
unsigned long g_nextHeartbeatAt = 0;

bool deadlineReached(unsigned long now, unsigned long deadline) {
  return static_cast<long>(now - deadline) >= 0;
}

void setLed(bool on) {
  const bool pinLevel = STATUS_LED_ACTIVE_LOW ? !on : on;
  digitalWrite(STATUS_LED_PIN, pinLevel ? HIGH : LOW);
}

void updateLed(unsigned long now) {
  switch (g_ledMode) {
    case LedMode::Booting:
      setLed(((now / 150UL) % 2UL) == 0UL);
      return;

    case LedMode::Connecting:
      setLed(((now / 500UL) % 2UL) == 0UL);
      return;

    case LedMode::Online:
      setLed(true);
      return;

    case LedMode::HeartbeatError: {
      const unsigned long cycle = now % 1200UL;
      setLed(cycle < 100UL || (cycle >= 200UL && cycle < 300UL));
      return;
    }
  }
}

void logWifiState() {
  Serial.print(F("WiFi connected. IP="));
  Serial.print(WiFi.localIP());
  Serial.print(F(" RSSI="));
  Serial.println(WiFi.RSSI());
}

bool connectToWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }

  const unsigned long now = millis();
  if (!deadlineReached(now, g_nextWifiAttemptAt)) {
    return false;
  }

  g_ledMode = LedMode::Connecting;
  g_nextWifiAttemptAt = now + WIFI_RETRY_INTERVAL_MS;

  Serial.print(F("Connecting to WiFi SSID: "));
  Serial.println(WIFI_SSID);

  WiFi.disconnect(false, true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  const unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED &&
         !deadlineReached(millis(), start + WIFI_CONNECT_TIMEOUT_MS)) {
    updateLed(millis());
    delay(50);
  }

  if (WiFi.status() == WL_CONNECTED) {
    logWifiState();
    g_ledMode = LedMode::Online;
    return true;
  }

  Serial.println(F("WiFi connection attempt timed out."));
  g_ledMode = LedMode::HeartbeatError;
  return false;
}

bool sendHeartbeat() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("Skipping heartbeat: WiFi disconnected."));
    g_ledMode = LedMode::Connecting;
    return false;
  }

  WiFiClientSecure client;
  if (HEALTHCHECKS_TLS_INSECURE) {
    client.setInsecure();
  } else {
    client.setCACert(HEALTHCHECKS_ROOT_CA);
  }

  HTTPClient http;
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS);

  if (!http.begin(client, HEALTHCHECKS_PING_URL)) {
    Serial.println(F("Failed to initialize HTTPS request."));
    g_ledMode = LedMode::HeartbeatError;
    return false;
  }

  http.setUserAgent(String(F("esp32-power-monitor/")) + kFirmwareVersion +
                    String(F(" (")) + DEVICE_LABEL + String(F(")")));

  Serial.print(F("Sending heartbeat to Healthchecks for "));
  Serial.println(DEVICE_LABEL);

  const int statusCode = http.GET();
  http.end();

  if (statusCode >= 200 && statusCode < 300) {
    Serial.print(F("Heartbeat accepted with HTTP "));
    Serial.println(statusCode);
    g_ledMode = LedMode::Online;
    return true;
  }

  Serial.print(F("Heartbeat failed with status "));
  if (statusCode > 0) {
    Serial.println(statusCode);
  } else {
    Serial.println(HTTPClient::errorToString(statusCode));
  }

  g_ledMode = LedMode::HeartbeatError;
  return false;
}

}  // namespace

void setup() {
  pinMode(STATUS_LED_PIN, OUTPUT);
  setLed(false);

  Serial.begin(SERIAL_BAUD_RATE);
  delay(250);

  ++g_bootCount;
  g_ledMode = LedMode::Booting;

  Serial.println();
  Serial.println(F("ESP32 secondary power monitor starting."));
  Serial.print(F("Firmware version: "));
  Serial.println(kFirmwareVersion);
  Serial.print(F("Boot count: "));
  Serial.println(g_bootCount);
  Serial.print(F("Device label: "));
  Serial.println(DEVICE_LABEL);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);

  if (connectToWifi() && sendHeartbeat()) {
    g_nextHeartbeatAt = millis() + HEARTBEAT_INTERVAL_MS;
  } else {
    g_nextHeartbeatAt = millis() + HEARTBEAT_RETRY_INTERVAL_MS;
  }
}

void loop() {
  const unsigned long now = millis();
  updateLed(now);

  if (!connectToWifi()) {
    delay(50);
    return;
  }

  if (!deadlineReached(now, g_nextHeartbeatAt)) {
    delay(50);
    return;
  }

  if (sendHeartbeat()) {
    g_nextHeartbeatAt = millis() + HEARTBEAT_INTERVAL_MS;
  } else {
    g_nextHeartbeatAt = millis() + HEARTBEAT_RETRY_INTERVAL_MS;
  }

  delay(50);
}
