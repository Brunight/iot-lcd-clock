#include "SettingsStore.h"
#include <LittleFS.h>

#ifdef ESP32
#include <Preferences.h>
static const char* const nvsNamespace = "clock";
static const char* const nvsKey = "store";
#elif defined(ESP8266)
#include <spi_flash.h>
extern "C" uint32_t _EEPROM_start;

// The sector is a log of records, each one a full copy of the settings:
//   uint32 magic, uint16 length, uint16 checksum, then `length` bytes of JSON, padded to
//   4 bytes (flash writes must be 4-byte aligned).
// Erased flash reads 0xFF, so the first all-0xFF header marks the free space. The last
// valid record is the current one. A record cut short by a power loss fails its checksum
// and is skipped.
static const uint32_t recordMagic = 0x434C4B32; // "CLK2"
static const uint32_t headerSize = 8;
static const uint32_t sectorSize = SPI_FLASH_SEC_SIZE;
static const uint32_t maxRecordLength = 2048;

static uint32_t sectorAddress() {
  return (uint32_t)&_EEPROM_start - 0x40200000;
}

static uint32_t paddedLength(uint32_t length) {
  return (length + 3) & ~3u;
}

static uint16_t checksum(const uint8_t* data, size_t length) {
  // FNV-1a, folded to 16 bits.
  uint32_t hash = 2166136261u;
  for (size_t i = 0; i < length; i++) {
    hash = (hash ^ data[i]) * 16777619u;
  }
  return (hash >> 16) ^ (hash & 0xFFFF);
}
#endif

static const char* const legacyDirectory = "/json-data-files/";

void SettingsStore::begin() {
  if (started) {
    return;
  }
  started = true;

  // Only needed to migrate values from older firmware.
  if (!LittleFS.begin()) {
    Serial.println("An Error has occurred while mounting LittleFS");
  }

  String json;
  if (!readStored(json) || deserializeJson(values, json) || !values.is<JsonObject>()) {
    values.clear();
    values.to<JsonObject>();
  }
}

void SettingsStore::loop() {
  if (dirty && millis() - changedAt >= writeDelayMs) {
    flush();
  }
}

void SettingsStore::flush() {
  if (!dirty) {
    return;
  }
  dirty = false;
  String json;
  serializeJson(values, json);
  writeStored(json);
}

String SettingsStore::load(const String &key) {
  JsonVariantConst value = values[key];
  if (value.is<const char*>()) {
    return value.as<String>();
  }

  String legacy = loadLegacyFile(key);
  if (legacy.length()) {
    save(key, legacy);
  }
  return legacy;
}

void SettingsStore::save(const String &key, const String &value) {
  JsonVariantConst current = values[key];
  if (current.is<const char*>() && value.equals(current.as<const char*>())) {
    return;
  }
  values[key] = value;
  markDirty();
}

void SettingsStore::remove(const String &key) {
  if (!values[key].isNull()) {
    values.remove(key);
    markDirty();
  }
  // Otherwise load() would migrate the old file back in.
  removeLegacyFile(key);
}

void SettingsStore::markDirty() {
  dirty = true;
  changedAt = millis();
}

#ifdef ESP32

bool SettingsStore::readStored(String &json) {
  Preferences prefs;
  if (!prefs.begin(nvsNamespace, true)) {
    return false;
  }
  json = prefs.getString(nvsKey, "");
  prefs.end();
  return json.length() > 0;
}

void SettingsStore::writeStored(const String &json) {
  Preferences prefs;
  if (!prefs.begin(nvsNamespace, false)) {
    Serial.println("SettingsStore: could not open NVS");
    return;
  }
  prefs.putString(nvsKey, json);
  prefs.end();
}

#elif defined(ESP8266)

bool SettingsStore::readStored(String &json) {
  uint32_t offset = 0;
  uint32_t latestOffset = 0;
  uint16_t latestLength = 0;
  bool found = false;

  while (offset + headerSize <= sectorSize) {
    uint32_t header[2];
    if (!ESP.flashRead(sectorAddress() + offset, header, headerSize)) {
      break;
    }
    if (header[0] == 0xFFFFFFFF && header[1] == 0xFFFFFFFF) {
      break; // Free space.
    }
    uint16_t length = header[1] & 0xFFFF;
    uint16_t sum = header[1] >> 16;
    if (header[0] != recordMagic || length > maxRecordLength ||
        offset + headerSize + paddedLength(length) > sectorSize) {
      // Not ours (data from an older sketch) or damaged: no safe place to append, so the
      // next write erases the sector.
      offset = sectorSize;
      break;
    }

    uint32_t padded = paddedLength(length);
    std::unique_ptr<uint32_t[]> buffer(new uint32_t[padded / 4 + 1]);
    if (ESP.flashRead(sectorAddress() + offset + headerSize, buffer.get(), padded) &&
        checksum((uint8_t*)buffer.get(), length) == sum) {
      latestOffset = offset;
      latestLength = length;
      found = true;
    }
    offset += headerSize + padded;
  }
  nextRecordOffset = offset;

  if (!found) {
    return false;
  }
  uint32_t padded = paddedLength(latestLength);
  std::unique_ptr<uint32_t[]> buffer(new uint32_t[padded / 4 + 1]);
  if (!ESP.flashRead(sectorAddress() + latestOffset + headerSize, buffer.get(), padded)) {
    return false;
  }
  json = "";
  json.concat((const char*)buffer.get(), latestLength);
  return true;
}

void SettingsStore::writeStored(const String &json) {
  uint32_t length = json.length();
  uint32_t padded = paddedLength(length);
  if (length > maxRecordLength || headerSize + padded > sectorSize) {
    Serial.println("SettingsStore: settings too large, not saved");
    return;
  }

  uint32_t recordSize = headerSize + padded;
  std::unique_ptr<uint32_t[]> record(new uint32_t[recordSize / 4]);
  memset(record.get(), 0xFF, recordSize);
  memcpy((uint8_t*)record.get() + headerSize, json.c_str(), length);
  record[0] = recordMagic;
  record[1] = length | ((uint32_t)checksum((const uint8_t*)json.c_str(), length) << 16);

  if (nextRecordOffset + recordSize > sectorSize) {
    if (!ESP.flashEraseSector(sectorAddress() / sectorSize)) {
      Serial.println("SettingsStore: flash erase failed");
      return;
    }
    nextRecordOffset = 0;
  }

  if (!ESP.flashWrite(sectorAddress() + nextRecordOffset, record.get(), recordSize)) {
    Serial.println("SettingsStore: flash write failed");
    // Don't write over a possibly half-written record: erase before the next write.
    nextRecordOffset = sectorSize;
    return;
  }
  nextRecordOffset += recordSize;
}

#endif

String SettingsStore::loadLegacyFile(const String &key) {
  const String path = legacyDirectory + key;
  if (!LittleFS.exists(path)) {
    return "";
  }
  File file = LittleFS.open(path, "r");
  String content = file.readString();
  file.close();
  return content;
}

void SettingsStore::removeLegacyFile(const String &key) {
  const String path = legacyDirectory + key;
  if (LittleFS.exists(path)) {
    LittleFS.remove(path);
  }
}
