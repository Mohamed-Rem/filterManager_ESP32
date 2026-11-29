# Air Filter Manager — ESP32 Firmware

ESP32 firmware for a connected air filter. It reads temperature and humidity from a DHT11 sensor, sends them to a Django server over Wi-Fi, and sets the speed of 4 fans with PWM according to the server's reply.

> This is the **device** part of the project. The web server and dashboard are in a separate repository: [Air_Filter_Arduino_Django](https://github.com/Mohamed-Rem/Air_Filter_Arduino_Django).

## How it works

1. At startup the ESP32 sets up the 4 PWM channels (25 kHz, 8-bit) and connects to Wi-Fi.
2. Every 5 seconds it reads the DHT11 and sends the reading as JSON to the server:
   ```json
   { "temperature": 22.5, "humidity": 41.0, "air_quality": 50 }
   ```
3. The server replies with the fan speeds in percent:
   ```json
   { "fan1": 40, "fan2": 40, "fan3": 0, "fan4": 100 }
   ```
4. The ESP32 converts each value from 0–100 % to a duty cycle from 0 to 255 and applies it to the fans.

If the sensor gives an invalid reading, the ESP32 prints an error and tries again 2 seconds later.

## Hardware

| Component | ESP32 pin |
|-----------|-----------|
| DHT11 data | GPIO 23 |
| Fan 1 (PWM) | GPIO 25 |
| Fan 2 (PWM) | GPIO 26 |
| Fan 3 (PWM) | GPIO 32 |
| Fan 4 (PWM) | GPIO 33 |

- Board: uPesy ESP32 WROOM (`upesy_wroom`)
- Use 4-wire PWM fans, or a transistor/MOSFET driver if your fans don't have a PWM input.

## Tech stack

C++ (Arduino framework), PlatformIO, with these libraries:
- [ArduinoJson](https://github.com/bblanchon/ArduinoJson) `^7.4.2`
- [Adafruit DHT sensor library](https://github.com/adafruit/DHT-sensor-library) `^1.4.6`

PlatformIO installs both automatically.

## Getting started

1. Install [VS Code](https://code.visualstudio.com/) with the **PlatformIO** extension.
2. Clone the repository and open the folder in VS Code:
   ```bash
   git clone https://github.com/Mohamed-Rem/filterManager_ESP32.git
   ```
3. Edit `src/main.cpp` with your Wi-Fi details and your server's address:
   ```cpp
   const char* ssid     = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";

   // IP of the PC running Django + the ID of the filter in the dashboard
   String serverURL = "http://192.168.x.x:8000/api/filters/1/data/";
   ```
4. Connect the ESP32 over USB and run **PlatformIO: Upload**.
5. Open **PlatformIO: Serial Monitor** at **115200 baud** to see the readings, the server's replies and the fan values.

The Django server must be running and reachable on the same network, with a filter whose ID matches the one in `serverURL`.

## Project structure

```
filterManager_ESP32/
├── platformio.ini    # Board, framework and library settings
└── src/
    └── main.cpp      # Firmware: sensor, Wi-Fi, HTTP, PWM
```

## Current limitations

- Air quality is a fixed value (`50`); there is no air-quality sensor yet.
- The Wi-Fi details and the server URL are set in the code.
- Fan speeds update only when the ESP32 sends a reading, so changes take up to about 5 seconds.

## Author

Mohamed Rem — [@Mohamed-Rem](https://github.com/Mohamed-Rem)
