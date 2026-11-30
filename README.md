# egg-incubator-esp32

ESP32 Wi-Fi dashboard and UART gateway for the Blue Pill egg incubator.

## Hardware and build

- ESP32 DOIT DevKit V1 / ESP32-WROOM, using PlatformIO with the Arduino framework.
- ESP32 GPIO16 (RX) connects to Blue Pill PA9 (TX).
- ESP32 GPIO17 (TX) connects to Blue Pill PA10 (RX).
- Common ground; UART at 115200 baud, 8-N-1.

Open this folder in VS Code with PlatformIO installed. Use Build and Upload, or run:

```sh
pio run
pio run --target upload
```

Before building, copy `include/wifi_credentials.example.h` to `include/wifi_credentials.h` and set your Wi-Fi access-point name and password. The local credentials file is ignored by Git. UART settings are in `include/app_config.h`. Connect to the configured access point and open the dashboard address printed on the serial monitor.

## Features

- BMP280 temperature and pressure display.
- Raw humidity ADC count, approximate PA0 voltage, and an uncalibrated percentage estimate (`ADC / 4095 * 100`).
- Manual relay controls and a confirmed autonomous mode reported by the Blue Pill.
- Autonomous temperature control at 37.2–37.8 °C and estimated humidity target of 58%.
- Cooling fan cycles 30 seconds ON and 30 seconds OFF in autonomous mode.
- Single-click left/right motor requests; the Blue Pill times each movement for 1.5 seconds.

The Blue Pill firmware performs autonomous regulation and motor timing locally. This repository contains the ESP32 side only; matching Blue Pill firmware is required.

## Source layout

- `src/main.cpp`: setup and loop orchestration.
- `include/app_config.h`: UART and Wi-Fi configuration.
- `src/blue_pill_uart.cpp`: telemetry parsing and command transmission.
- `src/web_dashboard.cpp`: access point and HTTP routes.
- `src/dashboard_page.cpp`: dashboard HTML, CSS, and JavaScript.
- `src/incubator_state.cpp`: shared telemetry and confirmed control state.

The humidity percentage is an ADC scaling estimate, not calibrated relative humidity. Hardware validation and sensor calibration are still required.
