# WiFi-Clock-with-Weather-Date-Monterrey-
A project built with an **Arduino UNO R4 WiFi** and a **4-digit 7-segment display (common anode)**. It connects to the internet to fetch the real-time clock and date for Monterrey (UTC-6) via NTP, along with the current temperature using the free Open-Meteo API.

## Features
The display automatically cycles through three screens:
1. **Time (5 sec):** 12-hour format with a blinking decimal point as a separator.
2. **Temperature (3 sec):** Current weather in degrees Celsius (`XX°C`), updated every 15 minutes from Open-Meteo.
3. **Date (3 sec):** `DD.MM` format with a solid decimal point to distinguish it from the time.

## Hardware Required
* **Arduino UNO R4 WiFi**
* **4-digit 7-segment display** (Common anode)
* **4 resistors** (220 Ω or 330 Ω recommended)
* Breadboard and jumper wires

## Wiring

| Display Pin | Arduino Pin |
| :--- | :--- |
| Segment A | 9 |
| Segment B | 2 |
| Segment C | 3 |
| Segment D | 5 |
| Segment E | 6 |
| Segment F | 8 |
| Segment G | 7 |
| Decimal Point (DP) | 4 |
| Digit 1 (D1) | 10 |
| Digit 2 (D2) | 11 |
| Digit 3 (D3) | 12 |
| Digit 4 (D4) | 13 |

> **Note:** In the code, the digit variables are named `dig1`–`dig4` because `D1`–`D4` are already reserved by the Arduino UNO R4 WiFi core.

## Required Libraries
Install these from the Arduino IDE *Library Manager*:
* **`WiFiS3`** *(included with the Arduino UNO R4 WiFi board package)*
* **`NTPClient`** (by Fabrice Weinberg)
* **`ArduinoJson`** (by Benoit Blanchon)

## Setup & Usage
1. Open the `.ino` file in the Arduino IDE.
2. At the top of the code, enter your **2.4 GHz** WiFi credentials:
   ```cpp
   const char* ssid = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";

## Optional
For more precise weather data in your area, update the coordinates in

const String weatherPath = "/v1/forecast?latitude=25.6866&longitude=-100.3161&current_weather=true";
