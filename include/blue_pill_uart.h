#pragma once

#include <Arduino.h>

void beginBluePillUART();
void pollBluePillUART();
void sendRelayCommand(int relay, bool on);
void sendMotorCommand(const String &direction);

void sendTemperatureMode(bool autonomous);
