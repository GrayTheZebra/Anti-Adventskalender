#pragma once
#include <Arduino.h>
#include <FS.h>
namespace BackupService {
 bool writeTo(File& output);
 bool restoreFrom(File& input,String& error);
 void factoryDefaults(); // WLAN muss separat durch NetworkService zurueckgesetzt werden
}
