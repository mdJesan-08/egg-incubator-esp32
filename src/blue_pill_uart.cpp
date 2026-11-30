#include "blue_pill_uart.h"
#include "app_config.h"
#include "incubator_state.h"

namespace {
HardwareSerial BluePillUART(2);
String uartLine;
bool uartOverflow = false;
}

void beginBluePillUART()
{
  BluePillUART.begin(UART_BAUD, SERIAL_8N1, STM32_RX, STM32_TX);
}

static void parseSensorLine(String line)
{
  if (line.startsWith("CTRL:")) {
    char mode[7] = {};
    unsigned int heater, valid, relays, humidityValid;
    int consumed = 0;
    if (sscanf(line.c_str(), "CTRL:%6[A-Z],HEAT:%u,VALID:%u,R:%u,HUM:%u%n",
               mode, &heater, &valid, &relays, &humidityValid, &consumed) == 5 &&
        consumed == (int)line.length() && heater <= 1 && valid <= 1 && relays <= 15 && humidityValid <= 1 &&
        (strcmp(mode, "AUTO") == 0 || strcmp(mode, "MANUAL") == 0) &&
        (relays & 1U) == heater) {
      autonomousTemperature = strcmp(mode, "AUTO") == 0;
      controlTemperatureValid = valid;
      controlHumidityValid = humidityValid;
      for (int i = 0; i < 4; ++i) relayState[i] = (relays & (1U << i)) != 0;
      controlStatusValid = true;
      lastControlStatusMs = millis();
    }
    return;
  }
  if (line == "ADC:ERR") {
    humidityAdcValid = false;
    return;
  }
  if (line.startsWith("ADC:")) {
    unsigned int raw, mv;
    int consumed = 0;
    if (sscanf(line.c_str(), "ADC:%u,MV:%u%n", &raw, &mv, &consumed) == 2 &&
        consumed == (int)line.length() && raw <= 4095 && mv <= 3300) {
      humidityAdcRaw = (uint16_t)raw;
      humidityAdcMv = (uint16_t)mv;
      humidityAdcValid = true;
      lastHumidityAdcMs = millis();
    }
    return;
  }
  // Expected Blue Pill format: T:28.45 C, P:1008.42 hPa
  int tStart = line.indexOf("T:");
  int cPos = line.indexOf(" C", tStart);
  int pStart = line.indexOf("P:", cPos);
  int hpaPos = line.indexOf(" hPa", pStart);

  if (tStart < 0 || cPos < 0 || pStart < 0 || hpaPos < 0) {
    return;
  }

  temperatureC = line.substring(tStart + 2, cPos).toFloat();
  pressureHpa = line.substring(pStart + 2, hpaPos).toFloat();

  sensorDataValid = true;
  lastSensorDataMs = millis();

  Serial.print("Blue Pill data: ");
  Serial.println(line);
}

void sendRelayCommand(int relay, bool on)
{
  // Blue Pill firmware must parse this line and control PA1–PA4.
  BluePillUART.printf("RELAY:%d:%s\r\n", relay, on ? "ON" : "OFF");

  Serial.printf("Sent to Blue Pill: RELAY:%d:%s\n",
                relay, on ? "ON" : "OFF");
}

void sendMotorCommand(const String &direction)
{
  BluePillUART.printf("MOTOR:%s\r\n", direction.c_str());
}

void pollBluePillUART()
{
    while (BluePillUART.available() > 0)
    {
        char c = (char)BluePillUART.read();

        if (c == '\n')
        {
            uartLine.trim();

            // Show ALL Blue Pill responses, including relay diagnostics.
            Serial.print("STM32 -> ");
            Serial.println(uartLine);

            if (!uartOverflow) parseSensorLine(uartLine);
            uartOverflow = false;
            uartLine = "";
        }
        else if (c != '\r' && !uartOverflow)
        {
            if (uartLine.length() < 150)
            {
                uartLine += c;
            }
            else
            {
                uartLine = "";
                uartOverflow = true;
            }
        }
    }
}

void sendTemperatureMode(bool autonomous)
{
  BluePillUART.printf("MODE:%s\r\n", autonomous ? "AUTO" : "MANUAL");
}
