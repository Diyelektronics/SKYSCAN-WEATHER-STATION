# SKYSCAN WEATHER STATION
### Live Weather Monitoring for ESP32
**Created by DIY Elektronics**

<img width="1280" height="720" alt="2026-11-28_13-00-52" src="https://github.com/user-attachments/assets/2ecaad75-16f8-4624-9c56-60ee3a46062f" />


SKYSCAN WEATHER STATION is an ESP32-based Wi-Fi weather station featuring a colorful touchscreen dashboard and live weather information retrieved from online weather services.

Designed and developed by **DIY Elektronics**, SKYSCAN brings current weather conditions and a multi-day forecast to a compact, easy-to-use display.

## Features

- Live weather information over Wi-Fi
- Current temperature in Fahrenheit
- Relative humidity
- Wind speed in MPH
- Atmospheric pressure in inches of mercury (inHg)
- Five-day weather forecast
- Local clock with automatic EST/EDT adjustment
- ZIP-code-based weather location lookup
- On-screen Wi-Fi connection status
- Last weather update indicator
- Wi-Fi setup portal for entering network credentials
- Saved Wi-Fi and location settings
- Automatic weather refresh

## Hardware

Current development hardware:

- ESP32-2432S028R (CYD – Cheap Yellow Display)
- 2.8-inch color TFT touchscreen
- ESP32 microcontroller
- Wi-Fi connection

The project currently uses the ILI9341 display controller.

## Software and Libraries

Developed using:

- Visual Studio Code
- PlatformIO
- Arduino framework
- TFT_eSPI
- ArduinoJson
- ESP32 WiFi libraries
- HTTPClient
- Preferences
- WebServer

## Weather Data

SKYSCAN uses:

- **Zippopotam.us** – ZIP code location lookup
- **Open-Meteo** – Current weather and forecast data
- **NTP time servers** – Internet time synchronization

Weather information is retrieved over Wi-Fi. No external weather sensors are required.

## Initial Setup

1. Build and upload the firmware to the ESP32.
2. Power on the SKYSCAN WEATHER STATION.
3. Connect to the `SKYSCAN-SETUP` Wi-Fi access point when prompted.
4. Open `http://192.168.4.1` in a browser.
5. Enter your Wi-Fi credentials and ZIP code.
6. Save the settings and allow the station to connect.
7. SKYSCAN will retrieve weather information and display it on the touchscreen.

## Project Status

**Active Development**

SKYSCAN WEATHER STATION is an evolving DIY electronics project. Additional display improvements, features, and hardware support may be added in future releases.

## Credits

**Project Creator and Firmware Author:** DIY Elektronics

Website / YouTube: DIY Elektronics

All original SKYSCAN project development and firmware branding are credited to DIY Elektronics.

Third-party libraries and weather data services retain their respective copyrights, licenses, and attribution requirements.

## License

A license has not yet been selected for this project. Until
