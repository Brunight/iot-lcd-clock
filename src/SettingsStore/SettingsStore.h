#ifndef SETTINGS_STORE_H
#define SETTINGS_STORE_H

#include <Arduino.h>
#include <ArduinoJson.h>

// Small key -> string store for the clock's saved state (brightness, time colour, display
// settings). It lives outside LittleFS, so `pio run -t uploadfs` (which replaces the
// whole file system image) doesn't erase it:
// - ESP32: one NVS entry, through Preferences. NVS spreads writes over its pages.
// - ESP8266: the EEPROM sector, which sits after the file system in flash. Each save is
//   appended as a new record, and the sector is only erased once it is full (about every
//   8 saves), instead of on every save as the EEPROM library does.
// All values are kept as one JSON object, in RAM and in flash.
//
// Changes are written once nothing has changed for writeDelayMs, so a burst (a brightness
// slider, a Home Assistant automation following another light) costs one flash write.
// flush() writes a pending change immediately; call it before restarting.
//
// Values saved by older firmware in LittleFS (/json-data-files/<key>) are copied in the
// first time their key is read.
class SettingsStore {
public:
  void begin();
  // Writes a pending change once it is old enough. Call from loop().
  void loop();
  void flush();

  String load(const String &key);
  void save(const String &key, const String &value);
  void remove(const String &key);

private:
  static const uint32_t writeDelayMs = 30000;

  JsonDocument values;
  bool started = false;
  bool dirty = false;
  uint32_t changedAt = 0;

  void markDirty();
  bool readStored(String &json);
  void writeStored(const String &json);
  String loadLegacyFile(const String &key);
  void removeLegacyFile(const String &key);

#ifdef ESP8266
  // Offset in the sector where the next record goes; past the end when the sector must be
  // erased first.
  uint32_t nextRecordOffset = 0;
#endif
};

#endif
