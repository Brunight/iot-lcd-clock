#ifndef DISPLAY_SETTINGS_H
#define DISPLAY_SETTINGS_H

#include <Arduino.h>
#include <ArduinoJson.h>

// User-editable display settings, served and updated as JSON by /api/clock/settings:
// {
//   "blinkColon": true,
//   "showWeekday": true, "showDate": true, "showSeconds": true,
//   "showTemperature": true, "showWeatherIcon": true,
//   "weekdayColor": "#ffff00", "dateColor": "#ffff00",
//   "temperature": {
//     "useThresholds": true, "hotAbove": 28, "coldBelow": 20,
//     "hotColor": "#9c1018", "normalColor": "#ce8631", "coldColor": "#1065a5"
//   }
// }
// Colours are kept as RGB565, the display's format, so a colour read back may differ
// slightly from the one sent.
struct DisplaySettings {
  bool blinkColon = true;

  // Which parts of the screen are drawn. The time is always shown.
  bool showWeekday = true;
  bool showDate = true;
  bool showSeconds = true;
  bool showTemperature = true;
  bool showWeatherIcon = true;

  uint16_t weekdayColor = 0xFFE0; // yellow
  uint16_t dateColor = 0xFFE0;

  // Off: the temperature always uses normalColor.
  bool useThresholds = true;
  // Hot when temperature > hotAbove, cold when temperature < coldBelow, in the unit Home
  // Assistant sends the temperature in (°C or °F).
  int hotAbove = 28;
  int coldBelow = 20;
  uint16_t hotColor = 0x9883;
  uint16_t normalColor = 0xCC26;
  uint16_t coldColor = 0x1334;

  uint16_t temperatureColor(int temperature) const;

  void toJson(JsonObject json) const;

  // Applies the keys present in `json` (a partial update). Returns an error message and
  // leaves the settings unchanged if any value is invalid; returns nullptr on success.
  const char* merge(JsonObjectConst json);
};

#endif
