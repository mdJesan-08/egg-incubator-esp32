#include "web_dashboard.h"
#include "app_config.h"
#include "blue_pill_uart.h"
#include "dashboard_page.h"
#include "incubator_state.h"

#include <WiFi.h>
#include <WebServer.h>

namespace {
WebServer server(80);
}

void beginWebDashboard()
{
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_NAME, AP_PASSWORD);

  Serial.print("Wi-Fi name: ");
  Serial.println(AP_NAME);
  Serial.print("Dashboard address: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", PAGE);
  });

  server.on("/api/status", HTTP_GET, []() {
    bool connected =
      sensorDataValid && (millis() - lastSensorDataMs < 5000);

    String json = "{";
    json += "\"sensorConnected\":";
    json += connected ? "true" : "false";
    json += ",\"temperature\":" + String(temperatureC, 2);
    json += ",\"pressure\":" + String(pressureHpa, 2);
    bool adcFresh = humidityAdcValid && millis() - lastHumidityAdcMs < 5000U;
    json += ",\"humidityAdcConnected\":";
    json += adcFresh ? "true" : "false";
    json += ",\"humidityAdcRaw\":" + String(humidityAdcRaw);
    json += ",\"humidityAdcMv\":" + String(humidityAdcMv);
    json += ",\"humidityPercent\":" + String(humidityAdcRaw * 100.0f / 4095.0f, 2);
    bool controlFresh = controlStatusValid && millis() - lastControlStatusMs < 5000U;
    json += ",\"controlConnected\":";
    json += controlFresh ? "true" : "false";
    json += ",\"autonomousTemperature\":";
    json += autonomousTemperature ? "true" : "false";
    json += ",\"controlTemperatureValid\":";
    json += controlTemperatureValid ? "true" : "false";
    json += ",\"controlHumidityValid\":";
    json += controlHumidityValid ? "true" : "false";
    json += ",\"relays\":[";
    for (int i = 0; i < 4; i++) {
      if (i > 0) json += ",";
      json += relayState[i] ? "true" : "false";
    }
    json += "]}";

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
  });

  server.on("/api/relay", HTTP_POST, []() {
    int id = server.arg("id").toInt();
    String state = server.arg("state");

    if (id < 1 || id > 4 || (state != "ON" && state != "OFF")) {
      server.send(400, "text/plain", "Invalid relay command");
      return;
    }

    if ((id == 1 || id == 2 || id == 4) && (!controlStatusValid || millis() - lastControlStatusMs >= 5000U)) {
      server.send(503, "text/plain", "Waiting for Blue Pill control status");
      return;
    }
    if ((id == 1 || id == 2 || id == 4) && autonomousTemperature) {
      server.send(409, "text/plain", "Heating light, mist generator and cooling fan are controlled by autonomous mode");
      return;
    }
    bool on = (state == "ON");
    sendRelayCommand(id, on);

    server.send(200, "text/plain",
                "Relay " + String(id) + " command sent: " + state);
  });

  server.on("/api/mode", HTTP_POST, []() {
    String mode = server.arg("mode");
    if (mode != "AUTO" && mode != "MANUAL") {
      server.send(400, "text/plain", "Invalid autonomous mode");
      return;
    }
    sendTemperatureMode(mode == "AUTO");
    server.send(200, "text/plain", "Autonomous mode requested: " + mode +
                ". Waiting for Blue Pill confirmation.");
  });

  server.on("/api/motor", HTTP_POST, []() {
    String direction = server.arg("direction");
    if (direction != "LEFT" && direction != "RIGHT" && direction != "STOP") {
      server.send(400, "text/plain", "Invalid motor direction");
      return;
    }
    sendMotorCommand(direction);
    server.send(200, "text/plain", "Motor command sent: " + direction + (direction == "STOP" ? "" : " (1.5-second movement)"));
  });

  sendMotorCommand("STOP");
  server.begin();
  Serial.println("Dashboard server started");
}

void handleWebDashboard()
{
  server.handleClient();
}
