#pragma once

#include <Arduino.h>

constexpr int STM32_RX = 16;  // ESP32 RX2: receives from Blue Pill TX
constexpr int STM32_TX = 17;  // ESP32 TX2: sends commands to Blue Pill
constexpr uint32_t UART_BAUD = 115200;

#include "wifi_credentials.h"

