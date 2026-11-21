#include "HassManager/HassManager.h"
#include "Globals.h"

HassManager::HassManager() : client(), device(), mqtt(client, device) {};

// The HA library keeps a pointer to this string instead of copying it, so it must outlive setup().
// "http://255.255.255.255/settings" is 31 chars.
static char configurationUrl[40];

void HassManager::setup() {
  // byte mac[WL_MAC_ADDR_LENGTH];
  byte mac[6];
  WiFi.macAddress(mac);
  device.setUniqueId(mac, sizeof(mac));
  device.setName(HASS_DEVICE_NAME);
  device.setSoftwareVersion(FIRMWARE_VERSION);

  // Shows a "Visit" link on the device page in Home Assistant that opens the web interface.
  // Must run after WiFi is connected so the IP is known. Discovery is re-sent on every boot,
  // so the link follows DHCP changes.
  snprintf(configurationUrl, sizeof(configurationUrl), "http://%s/settings", WiFi.localIP().toString().c_str());
  device.setConfigurationUrl(configurationUrl);
  device.enableSharedAvailability();
}

void HassManager::begin() {
  mqtt.begin(SECRET_MQTT_BROKER_IP);
}

void HassManager::loop() {
  mqtt.loop();
}