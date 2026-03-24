# Home Power Monitor

DIY ESP32 monitor for a secondary electrical network. The ESP32 is powered from an outlet on the network you want to monitor, joins your main WiFi, and pings a hosted heartbeat endpoint on Healthchecks.io every 60 seconds.

If the second network loses power, the ESP32 stops pinging. Healthchecks.io marks the check as late, then down, and sends alerts. When power returns, the next successful ping closes the incident and sends a recovery alert.

## Project Layout

- `firmware/esp32_power_monitor/esp32_power_monitor.ino`: ESP32 sketch
- `firmware/esp32_power_monitor/config.example.h`: local configuration template

## Hardware

- 1x ESP32 development board
- 1x USB power adapter plugged into the secondary electrical network
- Main home WiFi coverage at the monitor location

This project does not connect the ESP32 directly to mains voltage or to the electrical panel.

## Healthchecks Interface

This project uses a single Healthchecks check as the remote interface:

- Dashboard state: `Up`, `Late`, `Down`
- Alert channel: email by default
- History: outage start, outage end, duration

Recommended Healthchecks settings:

- Schedule type: `Simple`
- Period: `1 minute`
- Grace Time: `1 minute`

With those values, a lost heartbeat becomes:

- `Late` after about 1 minute
- `Down` after about 2 minutes

Healthchecks documents the `Period` and `Grace Time` model here:

- https://healthchecks.io/docs/
- https://healthchecks.io/docs/configuring_checks/

## Setup

1. Create a free account at `https://healthchecks.io/`.
2. Create a check manually in the dashboard.
3. Set the schedule to `Simple`, with `Period = 1 minute` and `Grace Time = 1 minute`.
4. Enable email notifications for the check.
5. Copy the check's ping URL.
6. Copy `firmware/esp32_power_monitor/config.example.h` to `firmware/esp32_power_monitor/config.h`.
7. Fill in your WiFi credentials and the Healthchecks ping URL.
8. Open `firmware/esp32_power_monitor/esp32_power_monitor.ino` in Arduino IDE.
9. Select an ESP32 board, then build and flash it.
10. Plug the ESP32 power supply into the secondary electrical network.

## Flashing Notes

The sketch uses the standard ESP32 Arduino libraries:

- `WiFi.h`
- `WiFiClientSecure.h`
- `HTTPClient.h`

In Arduino IDE:

1. Install ESP32 board support from Espressif.
2. Open the sketch directory `firmware/esp32_power_monitor`.
3. Add a local `config.h` file from the template.
4. Select your board, port, and upload.

## Firmware Behavior

- Connects to WiFi in station mode
- Sends an HTTPS heartbeat every 60 seconds
- Retries failed heartbeats faster than the normal interval
- Reconnects automatically after WiFi loss or power restoration
- Drives a status LED:
  - fast blink while booting
  - slow blink while connecting to WiFi
  - solid on when healthy
  - double blink when heartbeat delivery is failing

## Security Note

The default configuration uses TLS without certificate pinning (`setInsecure()`) for simplicity. If you want strict certificate validation, set `HEALTHCHECKS_TLS_INSECURE` to `false` and provide the current root CA certificate in `config.h`.

## Expected Cost

This design is intended to stay on the free Healthchecks tier for a single monitored device. Current pricing and plan details should be checked before deployment:

- https://healthchecks.io/pricing/

