#include "ClockManager/DisplaySettings.h"
#include "utils/rgb/hexColor.h"

// Wide enough for thresholds in °F as well as °C.
static const int MIN_TEMPERATURE = -60;
static const int MAX_TEMPERATURE = 140;

uint16_t DisplaySettings::temperatureColor(int temperature) const {
  if (!useThresholds) {
    return normalColor;
  }
  if (temperature > hotAbove) {
    return hotColor;
  }
  if (temperature < coldBelow) {
    return coldColor;
  }
  return normalColor;
}

static void setColor(JsonObject json, const char* key, uint16_t color) {
  char hex[8];
  formatHexColor(color, hex);
  json[key] = hex;
}

void DisplaySettings::toJson(JsonObject json) const {
  json["blinkColon"] = blinkColon;
  json["showWeekday"] = showWeekday;
  json["showDate"] = showDate;
  json["showSeconds"] = showSeconds;
  json["showTemperature"] = showTemperature;
  json["showWeatherIcon"] = showWeatherIcon;
  setColor(json, "weekdayColor", weekdayColor);
  setColor(json, "dateColor", dateColor);

  JsonObject temperature = json["temperature"].to<JsonObject>();
  temperature["useThresholds"] = useThresholds;
  temperature["hotAbove"] = hotAbove;
  temperature["coldBelow"] = coldBelow;
  setColor(temperature, "hotColor", hotColor);
  setColor(temperature, "normalColor", normalColor);
  setColor(temperature, "coldColor", coldColor);
}

// Each reader returns false only when the key is present but invalid.
static bool readBool(JsonObjectConst json, const char* key, bool& out) {
  JsonVariantConst value = json[key];
  if (value.isNull()) return true;
  if (!value.is<bool>()) return false;
  out = value.as<bool>();
  return true;
}

static bool readColor(JsonObjectConst json, const char* key, uint16_t& out) {
  JsonVariantConst value = json[key];
  if (value.isNull()) return true;
  return value.is<const char*>() && parseHexColor(value.as<const char*>(), out);
}

static bool readTemperature(JsonObjectConst json, const char* key, int& out) {
  JsonVariantConst value = json[key];
  if (value.isNull()) return true;
  if (!value.is<int>()) return false;
  int temperature = value.as<int>();
  if (temperature < MIN_TEMPERATURE || temperature > MAX_TEMPERATURE) return false;
  out = temperature;
  return true;
}

const char* DisplaySettings::merge(JsonObjectConst json) {
  DisplaySettings next = *this;

  if (!readBool(json, "blinkColon", next.blinkColon)) return "blinkColon must be a boolean";
  if (!readBool(json, "showWeekday", next.showWeekday)) return "showWeekday must be a boolean";
  if (!readBool(json, "showDate", next.showDate)) return "showDate must be a boolean";
  if (!readBool(json, "showSeconds", next.showSeconds)) return "showSeconds must be a boolean";
  if (!readBool(json, "showTemperature", next.showTemperature)) return "showTemperature must be a boolean";
  if (!readBool(json, "showWeatherIcon", next.showWeatherIcon)) return "showWeatherIcon must be a boolean";
  if (!readColor(json, "weekdayColor", next.weekdayColor)) return "weekdayColor must be #rrggbb";
  if (!readColor(json, "dateColor", next.dateColor)) return "dateColor must be #rrggbb";

  JsonVariantConst temperatureValue = json["temperature"];
  if (!temperatureValue.isNull()) {
    if (!temperatureValue.is<JsonObjectConst>()) return "temperature must be an object";
    JsonObjectConst temperature = temperatureValue.as<JsonObjectConst>();

    if (!readBool(temperature, "useThresholds", next.useThresholds)) return "useThresholds must be a boolean";
    if (!readTemperature(temperature, "hotAbove", next.hotAbove)) return "hotAbove must be an integer from -60 to 140";
    if (!readTemperature(temperature, "coldBelow", next.coldBelow)) return "coldBelow must be an integer from -60 to 140";
    if (!readColor(temperature, "hotColor", next.hotColor)) return "hotColor must be #rrggbb";
    if (!readColor(temperature, "normalColor", next.normalColor)) return "normalColor must be #rrggbb";
    if (!readColor(temperature, "coldColor", next.coldColor)) return "coldColor must be #rrggbb";
  }

  if (next.coldBelow > next.hotAbove) return "coldBelow must not be above hotAbove";

  *this = next;
  return nullptr;
}
