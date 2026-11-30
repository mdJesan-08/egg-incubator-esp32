#pragma once

#include <Arduino.h>

// Latest telemetry and commanded output states shared by UART and HTTP.
extern float temperatureC;
extern float pressureHpa;
extern uint16_t humidityAdcRaw;
extern uint16_t humidityAdcMv;
extern bool humidityAdcValid;
extern unsigned long lastHumidityAdcMs;
extern bool sensorDataValid;
extern unsigned long lastSensorDataMs;
extern bool relayState[4];

extern bool autonomousTemperature;
extern bool controlStatusValid;
extern bool controlTemperatureValid;
extern unsigned long lastControlStatusMs;

extern bool controlHumidityValid;
