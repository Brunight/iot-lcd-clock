# Esp8266 / Esp32 Preact

## Description

This project is a simple template to start a new project with Preact, tailwind and Vite for the ESP8266, using PlatformIO.

## How to use

1. Clone this repository with submodules: `git clone --recurse-submodules <url>` (or run `git submodule update --init` afterwards)
2. Copy `secrets.example.ini` to `secrets.ini` and fill in your WiFi credentials, OTA password and MQTT broker. This file is git-ignored.
3. Copy `clock.example.ini` to `clock_N.ini` (one per clock; git-ignored) with the pins, backlight pin, `HASS_DEVICE_NAME` and OTA upload settings of that board, then list it in `extra_configs` in `platformio.ini`. Omit `SECRET_JWT` to disable authentication.
4. Build and upload the code with `pio run -t upload` or use the PlatformIO IDE.
5. Open the serial monitor to see the IP address of the ESP8266 and access it on your browser.

### ESP32

To use this project in ESP32 boards, just open the `platformio.ini` file, comment the line with `default_envs = esp12e` and uncomment the line with `default_envs = node32s`. Platformio should handle everything else by itself.

### Development

- Create a `interface/.env` file following the `interface/.env.example`
- Run `yarn dev` inside the `interface/` folder
- API requests in localhost will be proxied to the ESP during development.
