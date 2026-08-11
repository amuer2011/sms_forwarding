#ifndef CONFIG_H
#define CONFIG_H

#include "globals.h"

void saveConfig();
void loadConfig();
const CellularApnProfile* findCellularApnProfile(const String& iccid,
                                                  const String& imsi);
bool isPushChannelValid(const PushChannel& ch);
bool isConfigValid();
String getDeviceUrl();

#endif
