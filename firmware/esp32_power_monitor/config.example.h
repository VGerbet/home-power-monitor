#pragma once

// Copy this file to config.h and update the values for your environment.

static constexpr char WIFI_SSID[] = "your-wifi-ssid";
static constexpr char WIFI_PASSWORD[] = "your-wifi-password";
static constexpr char HEALTHCHECKS_PING_URL[] = "https://hc-ping.com/your-check-uuid";
static constexpr char DEVICE_LABEL[] = "secondary-power-network";

static constexpr unsigned long HEARTBEAT_INTERVAL_MS = 60000UL;
static constexpr unsigned long HEARTBEAT_RETRY_INTERVAL_MS = 15000UL;
static constexpr unsigned long WIFI_RETRY_INTERVAL_MS = 10000UL;
static constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 30000UL;
static constexpr uint16_t HTTP_TIMEOUT_MS = 10000U;
static constexpr uint32_t SERIAL_BAUD_RATE = 115200U;

#ifdef LED_BUILTIN
static constexpr int STATUS_LED_PIN = LED_BUILTIN;
#else
static constexpr int STATUS_LED_PIN = 2;
#endif

// Many ESP32 dev boards wire the onboard LED as active-low.
static constexpr bool STATUS_LED_ACTIVE_LOW = true;

// Default is simplicity over strict certificate validation.
// Set to false and fill HEALTHCHECKS_ROOT_CA below if you want certificate validation.
static constexpr bool HEALTHCHECKS_TLS_INSECURE = true;

static const char HEALTHCHECKS_ROOT_CA[] PROGMEM = R"EOF(

)EOF";

