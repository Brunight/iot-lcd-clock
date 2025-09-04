#ifndef GLOBALS_H
#define GLOBALS_H

#include "WebServer/WebServer.h"
#include "TftManager/TftManager.h"
#include "ClockManager/ClockManager.h"
#include "DataFilesManager/DataFilesManager.h"
#include "HassManager/HassManager.h"

extern WebServer webServer;
extern TftManager tftManager;
extern ClockManager clockManager;
extern DataFilesManager dataFilesManager;
extern HassManager hassManager;

#endif