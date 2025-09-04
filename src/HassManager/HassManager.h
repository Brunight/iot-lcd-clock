#ifndef HASS_MANAGER_H
#define HASS_MANAGER_H

#include <ArduinoHA.h>

#ifdef ESP32
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif

class HassManager { 
public:
  HassManager();

  WiFiClient client;
  HADevice device;
  HAMqtt mqtt;


  void setup();
  void begin();
  void loop();
};

#endif