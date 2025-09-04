#include "HassManager/HassManager.h"
#include "secrets.h"

HassManager::HassManager() : client(), device(), mqtt(client, device) {};

void HassManager::setup() { 
  byte mac[WL_MAC_ADDR_LENGTH];
  WiFi.macAddress(mac);
  device.setUniqueId(mac, sizeof(mac));
  device.setName("NodeMCU_Clock");
  device.setSoftwareVersion("1.0.0");
  device.enableSharedAvailability();
}

void HassManager::begin() {
  mqtt.begin(SECRET_MQTT_BROKER_IP);
}

void HassManager::loop() {
  mqtt.loop();
}