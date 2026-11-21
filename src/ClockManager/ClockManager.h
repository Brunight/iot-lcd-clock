#ifndef CLOCK_MANAGER_H
#define CLOCK_MANAGER_H

#include <ArduinoJson.h>
#include <ArduinoHA.h>
#include "ClockManager/DisplaySettings.h"

class ClockManager {
  public:
    ClockManager();
    void begin();
    void loop();

    void printAllInfo();
    void printAllInfo(bool force);
    void printTime();
    void printTime(bool force);
    void printSeconds();
    void printSeconds(bool force);
    void printDate();
    void printDate(bool force);
    void printWeather();
    void printWeather(bool force);

    void setBrightness(int value);
    void saveCurrentBrightness();
    int getSavedBrightness();

    void setTimeColor(uint16_t color);
    // Pre-renders the blinking colon in timeColor and shadedTimeColor (see printSeconds).
    void renderColonSprites();
    void saveCurrentTimeColor();
    uint16_t getSavedTimeColor();

    // Display settings, saved as JSON in clock/settings.json.
    void loadSettings();
    void saveSettings();

    // JSON object with every user-editable setting, as served by /api/clock/settings.
    String getSettingsJson();
    String getSettingsJson(const DisplaySettings& settings);

    // Parses the weather JSON from Home Assistant (see SECRET_MQTT_TOPIC_WEATHER).
    void handleWeatherMessage(const uint8_t* payload, uint16_t length);

    // Light (backlight on/off, brightness, time colour), shared by Home Assistant and the web interface.
    void applyLightState(bool on);
    void applyLightBrightness(uint8_t brightness);
    void applyLightColor(HALight::RGBColor color);
    // {"on": bool, "brightness": 0-255, "color": "#rrggbb"}, as served by /api/clock/light.
    String getLightJson();

    // Sends {"type":"state","light":{...},"settings":{...}} to every WebSocket client.
    void broadcastState();

  private:
    JsonDocument queueDocument;
    JsonArray queue = queueDocument.to<JsonArray>();
    void addToQueue(String action, JsonObject data);
    void addToQueue(String action);

    int pwmToInt8(int value);
    int int8ToPwm(int value);

    int brightness;
    DisplaySettings settings;
    uint16_t timeColor;
    uint16_t shadedTimeColor;
};

#endif