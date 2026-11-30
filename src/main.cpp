#include <Arduino.h>

#include "blue_pill_uart.h"
#include "web_dashboard.h"

void setup()
{
  Serial.begin(115200);
  beginBluePillUART();
  beginWebDashboard();
}

void loop()
{
  handleWebDashboard();
  pollBluePillUART();
}
