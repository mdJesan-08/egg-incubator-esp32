#include "incubator_state.h"

float temperatureC = 0.0f;
float pressureHpa = 0.0f;
uint16_t humidityAdcRaw = 0;
uint16_t humidityAdcMv = 0;
bool humidityAdcValid = false;
unsigned long lastHumidityAdcMs = 0;
bool sensorDataValid = false;
unsigned long lastSensorDataMs = 0;


bool relayState[4] = {false, false, false, false};


bool autonomousTemperature = false;
bool controlStatusValid = false;
bool controlTemperatureValid = false;
unsigned long lastControlStatusMs = 0;

bool controlHumidityValid = false;
