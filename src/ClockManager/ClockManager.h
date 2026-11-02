#ifndef CLOCK_MANAGER_H
#define CLOCK_MANAGER_H

#include <ArduinoJson.h>
#include <ArduinoHA.h>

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
    void saveCurrentTimeColor();
    uint16_t getSavedTimeColor();

    void setShouldBlinkColon(bool value);
    void saveShouldBlinkColon();
    bool getSavedShouldBlinkColon();

  private:
    JsonDocument queueDocument;
    JsonArray queue = queueDocument.to<JsonArray>();
    void addToQueue(String action, JsonObject data);
    void addToQueue(String action);

    int pwmToInt8(int value);
    int int8ToPwm(int value);

    int brightness;
    bool shouldBlinkColon;
    uint16_t timeColor;
    uint16_t shadedTimeColor;
};

#endif