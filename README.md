# Esp8266 / Esp32 Preact

## Description

This project is a simple template to start a new project with Preact, tailwind and Vite for the ESP8266, using PlatformIO.

## How to use

1. Clone this repository with submodules: `git clone --recurse-submodules <url>` (or run `git submodule update --init` afterwards)
2. Copy `secrets.example.ini` to `secrets.ini` and fill in your WiFi credentials, OTA password and MQTT broker. This file is git-ignored.
3. Copy `clock.example.ini` to `clock_N.ini` (one per clock; git-ignored) with the pins, backlight pin, `HASS_DEVICE_NAME` and OTA upload settings of that board, then list it in `extra_configs` in `platformio.ini`. Omit `SECRET_JWT` to disable authentication.
4. Build and upload the code with `pio run -t upload` or use the PlatformIO IDE. Upload the files in `data/` (fonts, icons) with `pio run -t uploadfs`. The clock's saved settings are kept in NVS (ESP32) or EEPROM (ESP8266), outside the file system, so `uploadfs` doesn't reset them.
5. Open the serial monitor to see the IP address of the ESP8266 and access it on your browser.

### Home Assistant

Each clock joins Home Assistant through MQTT discovery as a device with one light (on/off, brightness and time colour). The device page's "Visit" link opens the clock's web interface, where the other display settings live.

The weather comes from Home Assistant: an automation publishes it as one retained JSON message on the topic set by `SECRET_MQTT_TOPIC_WEATHER` in `secrets.ini` (`weather/state` by default):

```json
{ "temperature": 24.97, "unit": "°C", "code": 800, "night": false }
```

- `temperature` is shown rounded, in the sensor's unit (°C or °F); the hot/cold thresholds use the same unit.
- `code` is an [OpenWeatherMap condition code](https://openweathermap.org/weather-conditions), which picks the weather icon. `night` picks its night variant.
- `temperature` and `code` are `null` while Home Assistant has no value, and the clock hides that part instead of showing stale data.

To set it up, create an automation in Home Assistant, switch the editor to **Edit in YAML** and paste the following. It uses the [OpenWeatherMap](https://www.home-assistant.io/integrations/openweathermap/) sensors; replace the entity IDs if yours differ.

```yaml
alias: MQTT Weather State
description: Publishes the weather the LCD clocks show as one retained JSON message.
triggers:
  - trigger: state
    entity_id:
      - sensor.openweathermap_temperature
      - sensor.openweathermap_weather_code
    to: null # state changes only (including to unavailable), not attribute updates
  - trigger: state
    entity_id: sun.sun
    to: null # day/night switch for the weather icon
conditions: []
actions:
  - action: mqtt.publish
    data:
      topic: weather/state
      retain: true # a clock gets the current weather as soon as it connects
      qos: 0
      evaluate_payload: false
      payload: >-
        {{ {
          'temperature': states('sensor.openweathermap_temperature') | float(none),
          'unit': state_attr('sensor.openweathermap_temperature', 'unit_of_measurement'),
          'code': states('sensor.openweathermap_weather_code') | int(none),
          'night': is_state('sun.sun', 'below_horizon')
        } | to_json }}
mode: queued
max: 3
```

After saving it, use **Run actions** once so the topic has a message before the next weather change.

### ESP32

To use this project in ESP32 boards, just open the `platformio.ini` file, comment the line with `default_envs = esp12e` and uncomment the line with `default_envs = node32s`. Platformio should handle everything else by itself.

### Development

The web interface lives in `interface/` (Preact, Vite, Tailwind v4 and daisyUI v5) and needs [Bun](https://bun.com) 1.4 or newer. The firmware build runs `bun install` and `bun run build` for you through `scripts/build_interface.py`.

- Create a `interface/.env` file following the `interface/.env.example`
- Run `bun install` and then `bun dev` inside the `interface/` folder
- API and WebSocket requests in localhost will be proxied to the ESP during development.
- Check your changes with `bun check` (types), `bun lint src` and `bun fmt --check src` (or `bun fmt src` to fix).

The build gzips everything into `interface/dist/_esp32/static_files.h` (see `interface/plugins/esp-static-files.ts`), which the firmware serves from flash. Home Assistant's "Visit" link on the device page opens `/settings`.
