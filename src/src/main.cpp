
/*
====================================================
 SKYSCAN WEATHER STATION
 Created and developed by DIY Elektronics
 ESP32-2432S028R - ILI9341
 Open-Meteo Live Weather
====================================================
*/

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <Preferences.h>
#include <math.h>
#include <time.h>

// --------------------------------------------------
// HARDWARE
// --------------------------------------------------

#ifndef TFT_BL
#define TFT_BL 21
#endif

TFT_eSPI tft = TFT_eSPI();
WebServer server(80);
Preferences preferences;

#define BACKLIGHT_CHANNEL 0
#define BACKLIGHT_BRIGHTNESS 255

#define SCREEN_W 320
#define SKY_BG       0x0841
#define HEADER_BG    0x10A3
#define PANEL_BG     0x18E3
#define PANEL_EDGE   0x39E7
#define ACCENT       0x07FF
#define MUTED        0xBDF7

// --------------------------------------------------
// SETTINGS
// --------------------------------------------------

String wifiSSID = "";
String wifiPassword = "";
String zipCode = "";

bool setupMode = false;
bool serverStarted = false;

unsigned long lastWeatherUpdate = 0;
unsigned long lastStatusUpdate = 0;
unsigned long lastReconnectAttempt = 0;

const unsigned long WEATHER_INTERVAL = 15UL * 60UL * 1000UL;

// --------------------------------------------------
// WEATHER DATA
// --------------------------------------------------

float temperature = NAN;
float humidity = NAN;
float windSpeed = NAN;
float pressureInHg = NAN;

int weatherCode = -1;

String forecastDate[5];
float forecastHigh[5];
float forecastLow[5];
int forecastCode[5];

bool weatherAvailable = false;
String locationName = "";
String locationState = "";
String lastUpdateText = "";

unsigned long lastClockUpdate = 0;

// --------------------------------------------------
// DISPLAY INITIALIZATION
// --------------------------------------------------

void initializeDisplay() {
    Serial.begin(115200);
    delay(500);

    tft.init();
    tft.setRotation(1);
    tft.setSwapBytes(true);

    ledcSetup(BACKLIGHT_CHANNEL, 5000, 8);
    ledcAttachPin(TFT_BL, BACKLIGHT_CHANNEL);
    ledcWrite(BACKLIGHT_CHANNEL, BACKLIGHT_BRIGHTNESS);

    delay(200);
}

// --------------------------------------------------
// WEATHER DESCRIPTION
// --------------------------------------------------

String weatherDescription(int code) {
    if (code == 0) return "Clear sky";
    if (code == 1) return "Mostly clear";
    if (code == 2) return "Partly cloudy";
    if (code == 3) return "Overcast";
    if (code == 45 || code == 48) return "Fog";
    if (code == 51 || code == 53 || code == 55) return "Drizzle";
    if (code == 56 || code == 57) return "Freezing drizzle";
    if (code == 61 || code == 63 || code == 65) return "Rain";
    if (code == 66 || code == 67) return "Freezing rain";
    if (code == 71 || code == 73 || code == 75) return "Snow";
    if (code == 77) return "Snow grains";
    if (code == 80 || code == 81 || code == 82) return "Rain showers";
    if (code == 85 || code == 86) return "Snow showers";
    if (code == 95) return "Thunderstorm";
    if (code == 96 || code == 99) return "Thunder / hail";
    return "Unknown";
}

// --------------------------------------------------
// DASHBOARD DRAWING
// --------------------------------------------------

void drawHeader() {
    tft.fillRect(0, 0, SCREEN_W, 36, HEADER_BG);

    tft.setTextColor(TFT_CYAN, HEADER_BG);
    tft.drawString("SKYSCAN", 9, 5, 4);
    tft.setTextColor(TFT_WHITE, HEADER_BG);
tft.drawString("by DIY Elektronics", 11, 27, 1);

    struct tm timeinfo;

    tft.setTextColor(TFT_WHITE, HEADER_BG);

    if (getLocalTime(&timeinfo, 10)) {
        char clockText[12];
        strftime(clockText, sizeof(clockText), "%I:%M %p", &timeinfo);
        tft.drawRightString(clockText, 310, 11, 2);
    } else {
        tft.drawRightString("--:--", 310, 11, 2);
    }
}

void drawCurrentWeather() {
    tft.fillRoundRect(6, 43, 156, 124, PANEL_BG, 8);
    tft.drawRoundRect(6, 43, 156, 124, PANEL_EDGE, 8);

    tft.setTextColor(TFT_WHITE, PANEL_BG);
    String location = locationName.length() ?
                  locationName + ", " + locationState :
                  "CURRENT WEATHER";

    tft.drawString(location, 15, 51, 2);

    char tempText[16];

    if (weatherAvailable && !isnan(temperature)) {
        snprintf(tempText, sizeof(tempText), "%.1f", temperature);

        tft.setTextColor(TFT_CYAN, PANEL_BG);
        tft.drawString(tempText, 15, 76, 6);

        tft.setTextColor(TFT_WHITE, PANEL_BG);
        tft.drawString("F", 119, 91, 2);

        tft.setTextColor(TFT_WHITE, PANEL_BG);
        tft.drawString(weatherDescription(weatherCode), 15, 139, 2);
    } else {
        tft.setTextColor(TFT_CYAN, PANEL_BG);
        tft.drawString("--", 17, 75, 7);

        tft.setTextColor(TFT_WHITE, PANEL_BG);
        tft.drawString("Waiting for data", 15, 137, 2);
    }
}

void drawWeatherDetails() {
    const int x = 170;
    const int w = 144;

    char value[24];

    tft.fillRoundRect(x, 43, w, 36, PANEL_BG, 6);
    tft.setTextColor(ACCENT, PANEL_BG);
    tft.drawString("HUMIDITY", x + 9, 49, 2);

    tft.setTextColor(TFT_WHITE, PANEL_BG);
    if (weatherAvailable && !isnan(humidity)) {
        snprintf(value, sizeof(value), "%.0f%%", humidity);
    } else {
        strcpy(value, "--");
    }
    tft.drawRightString(value, x + w - 9, 49, 2);

    tft.fillRoundRect(x, 86, w, 36, PANEL_BG, 6);
    tft.setTextColor(ACCENT, PANEL_BG);
    tft.drawString("WIND", x + 9, 92, 2);

    tft.setTextColor(TFT_WHITE, PANEL_BG);
    if (weatherAvailable && !isnan(windSpeed)) {
        snprintf(value, sizeof(value), "%.1f mph", windSpeed);
    } else {
        strcpy(value, "-- mph");
    }
    tft.drawRightString(value, x + w - 9, 92, 2);

    tft.fillRoundRect(x, 129, w, 36, PANEL_BG, 6);
    tft.setTextColor(ACCENT, PANEL_BG);
    tft.drawString("PRESSURE", x + 9, 135, 2);

    tft.setTextColor(TFT_WHITE, PANEL_BG);
    if (weatherAvailable && !isnan(pressureInHg)) {
        snprintf(value, sizeof(value), "%.2f", pressureInHg);
    } else {
        strcpy(value, "--");
    }
    tft.drawRightString(value, x + w - 9, 135, 2);
}
String getWeekday(String date) {
    if (date.length() < 10) return "---";

    int y = date.substring(0, 4).toInt();
    int m = date.substring(5, 7).toInt();
    int d = date.substring(8, 10).toInt();

    static const int offsets[] =
        {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};

    y -= (m < 3);

    int day = (y + y / 4 - y / 100 + y / 400 +
               offsets[m - 1] + d) % 7;

    const char* names[] =
        {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

    return names[day];
}
void drawForecast() {
    tft.fillRect(0, 174, SCREEN_W, 66, HEADER_BG);

    tft.setTextColor(TFT_CYAN, HEADER_BG);
    tft.drawString("5 DAY FORECAST", 9, 179, 2);

    for (int i = 0; i < 5; i++) {
        int x = 10 + (i * 63);

        tft.setTextColor(TFT_WHITE, HEADER_BG);

        if (weatherAvailable && forecastDate[i].length() >= 10) {
            String dateLabel = getWeekday(forecastDate[i]);
            tft.drawCentreString(dateLabel, x + 20, 201, 1);

            char highLow[20];
            if (!isnan(forecastHigh[i]) && !isnan(forecastLow[i])) {
                snprintf(highLow, sizeof(highLow), "%.0f/%.0f",
                         forecastHigh[i], forecastLow[i]);
            } else {
                strcpy(highLow, "--/--");
            }

            tft.setTextColor(TFT_YELLOW, HEADER_BG);
            tft.drawCentreString(highLow, x + 20, 218, 1);
        } else {
            tft.drawCentreString("---", x + 20, 201, 1);
            tft.setTextColor(TFT_YELLOW, HEADER_BG);
            tft.drawCentreString("--/--", x + 20, 218, 1);
        }
    }
}


void drawNetworkStatus() {
    tft.fillRect(8, 158, 304, 16, SKY_BG);

    tft.setTextColor(MUTED, SKY_BG);

    if (WiFi.status() == WL_CONNECTED) {
        tft.drawString("WiFi: CONNECTED", 9, 158, 1);
    } else {
        tft.drawString("WiFi: OFFLINE", 9, 158, 1);
    }

    if (weatherAvailable) {
        tft.setTextColor(TFT_GREEN, SKY_BG);
        tft.drawRightString("LIVE", 310, 158, 1);
    }

    if (lastUpdateText.length()) {
        tft.setTextColor(MUTED, SKY_BG);
        tft.drawString(
            "Updated " + lastUpdateText,
            177, 174, 1
        );
    }
}


void drawDashboard() {
    tft.fillScreen(SKY_BG);

    drawHeader();
    drawCurrentWeather();
    drawWeatherDetails();
    drawNetworkStatus();
    drawForecast();
}

// --------------------------------------------------
// SETTINGS STORAGE
// --------------------------------------------------

void loadSettings() {
    preferences.begin("skyscan", true);

    wifiSSID = preferences.getString("ssid", "");
    wifiPassword = preferences.getString("password", "");
    zipCode = preferences.getString("zip", "");

    preferences.end();
}

void saveSettings() {
    preferences.begin("skyscan", false);

    preferences.putString("ssid", wifiSSID);
    preferences.putString("password", wifiPassword);
    preferences.putString("zip", zipCode);

    preferences.end();
}

// --------------------------------------------------
// WIFI SETUP PORTAL
// --------------------------------------------------

String setupPage() {
    return R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SKYSCAN Setup</title>
<style>
body{background:#071b35;color:white;font-family:Arial;text-align:center;padding:20px}
.box{max-width:400px;margin:auto;background:#123456;padding:22px;border-radius:12px}
input{box-sizing:border-box;width:100%;padding:13px;margin:9px 0;border:0;border-radius:6px;font-size:16px}
button{width:100%;padding:14px;background:#00bcd4;color:#001522;border:0;border-radius:6px;font-size:17px;font-weight:bold}
</style>
</head>
<body>
<div class="box">
<h1>SKYSCAN</h1>
<h3>Weather Station Setup</h3>
<form action="/save" method="POST">
<input name="ssid" placeholder="Wi-Fi Network Name" required>
<input name="password" type="password" placeholder="Wi-Fi Password">
<input name="zip" placeholder="US ZIP Code" maxlength="10" required>
<button type="submit">SAVE SETTINGS</button>
</form>
<p>Created by DIY Elektronics</p>
</div>
</body>
</html>
)rawliteral";
}

void handleRoot() {
    server.send(200, "text/html", setupPage());
}

void handleSave() {
    if (!server.hasArg("ssid") || !server.hasArg("zip")) {
        server.send(400, "text/plain", "Missing WiFi name or ZIP code.");
        return;
    }

    wifiSSID = server.arg("ssid");
    wifiPassword = server.arg("password");
    zipCode = server.arg("zip");

    wifiSSID.trim();
    zipCode.trim();

    if (wifiSSID.length() == 0 || zipCode.length() != 5) {
        server.send(400, "text/plain",
                    "Please enter a WiFi name and a 5-digit US ZIP code.");
        return;
    }

    saveSettings();

    server.send(200, "text/html",
        "<html><body style='background:#071b35;color:white;"
        "font-family:Arial;text-align:center;padding:30px'>"
        "<h1>SKYSCAN SETTINGS SAVED</h1>"
        "<p>Weather station restarting...</p></body></html>");

    delay(1500);
    ESP.restart();
}

void startSetupServer() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP("SKYSCAN-SETUP");

    server.on("/", HTTP_GET, handleRoot);
    server.on("/save", HTTP_POST, handleSave);

    server.begin();
    serverStarted = true;
    setupMode = true;

    Serial.println("WiFi setup network: SKYSCAN-SETUP");
    Serial.println("Open http://192.168.4.1");
}

// --------------------------------------------------
// WIFI CONNECTION
// --------------------------------------------------

void connectWiFi() {
    if (WiFi.status() == WL_CONNECTED) {
    configTzTime(
        "EST5EDT,M3.2.0/2,M11.1.0/2",
        "pool.ntp.org",
        "time.nist.gov"
    );
}
    loadSettings();

    if (wifiSSID.length() == 0) {
        startSetupServer();
        return;
    }

    WiFi.mode(WIFI_STA);
    WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());

    Serial.print("Connecting to ");
    Serial.println(wifiSSID);

    unsigned long startAttempt = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - startAttempt < 20000) {
        delay(500);
        Serial.print(".");
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("WiFi connected!");
        Serial.println(WiFi.localIP());
        setupMode = false;
    } else {
        Serial.println("WiFi failed. Starting setup portal.");
        startSetupServer();
    }
}

// --------------------------------------------------
// HTTPS JSON REQUEST
// --------------------------------------------------


bool getJson(const String& url, JsonDocument& doc) {
    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    http.setTimeout(20000);

    Serial.println("Opening HTTPS connection...");

    if (!http.begin(client, url)) {
        Serial.println("HTTP begin failed");
        return false;
    }

    int httpCode = http.GET();

    Serial.print("HTTP response code: ");
    Serial.println(httpCode);

    String payload = http.getString();

    http.end();

    Serial.println("----- SERVER RESPONSE -----");
    Serial.println(payload);
    Serial.println("---------------------------");

    if (httpCode != HTTP_CODE_OK) {
        Serial.println("Server returned an HTTP error");
        return false;
    }

    DeserializationError error = deserializeJson(doc, payload);

    if (error) {
        Serial.print("JSON parsing failed: ");
        Serial.println(error.c_str());
        return false;
    }

    Serial.println("JSON successfully parsed!");
    return true;
}


// --------------------------------------------------
// ZIP CODE TO COORDINATES
// Uses Zippopotam.us for US ZIP lookup
// --------------------------------------------------

bool getCoordinates(float& latitude, float& longitude) {
    if (zipCode.length() != 5) {
        Serial.println("Invalid ZIP code");
        return false;
    }

    String url = "https://api.zippopotam.us/us/" + zipCode;

    JsonDocument doc;

    Serial.println("Looking up ZIP code...");

    if (!getJson(url, doc)) {
        Serial.println("ZIP lookup failed");
        return false;
    }

    JsonObject place = doc["places"][0];

    if (place.isNull()) {
        Serial.println("ZIP code not found");
        return false;
    }

    latitude = String((const char*)place["latitude"]).toFloat();
    longitude = String((const char*)place["longitude"]).toFloat();
    locationName = place["place name"].as<String>();
locationState = place["state abbreviation"].as<String>();

Serial.print("Weather location: ");
Serial.print(locationName);
Serial.print(", ");
Serial.println(locationState);

    Serial.print("Latitude: ");
    Serial.println(latitude);

    Serial.print("Longitude: ");
    Serial.println(longitude);

    return true;
}

// --------------------------------------------------
// GET LIVE WEATHER FROM OPEN-METEO
// --------------------------------------------------

bool updateWeather() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("No WiFi connection");
        return false;
    }

    float latitude;
    float longitude;

    if (!getCoordinates(latitude, longitude)) {
        return false;
    }

    String url = "https://api.open-meteo.com/v1/forecast?latitude=";
    url += String(latitude, 4);
    url += "&longitude=";
    url += String(longitude, 4);
    url += "&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m,surface_pressure";
    url += "&daily=weather_code,temperature_2m_max,temperature_2m_min";
    url += "&temperature_unit=fahrenheit";
    url += "&wind_speed_unit=mph";
    url += "&timezone=auto";
    url += "&forecast_days=5";

    Serial.println("Requesting Open-Meteo weather...");

    JsonDocument doc;

    if (!getJson(url, doc)) {
        Serial.println("Weather download failed");
        return false;
    }

    JsonObject current = doc["current"];

    if (current.isNull()) {
        Serial.println("No current weather data");
        return false;
    }

    temperature = current["temperature_2m"] | NAN;
    humidity = current["relative_humidity_2m"] | NAN;
    windSpeed = current["wind_speed_10m"] | NAN;
    weatherCode = current["weather_code"] | -1;

    float pressureHpa = current["surface_pressure"] | NAN;
    pressureInHg = pressureHpa / 33.8639f;

    JsonArray dates = doc["daily"]["time"].as<JsonArray>();
    JsonArray highs = doc["daily"]["temperature_2m_max"].as<JsonArray>();
    JsonArray lows = doc["daily"]["temperature_2m_min"].as<JsonArray>();
    JsonArray codes = doc["daily"]["weather_code"].as<JsonArray>();

    if (dates.isNull() || dates.size() < 5 ||
        highs.size() < 5 || lows.size() < 5 || codes.size() < 5) {
        Serial.println("Forecast data incomplete");
        return false;
    }

    for (int i = 0; i < 5; i++) {
        forecastDate[i] = dates[i].as<String>();
        forecastHigh[i] = highs[i] | NAN;
        forecastLow[i] = lows[i] | NAN;
        forecastCode[i] = codes[i] | -1;
    }
    struct tm timeinfo;

if (getLocalTime(&timeinfo, 10)) {
    char updateText[20];
    strftime(updateText, sizeof(updateText), "%I:%M %p", &timeinfo);
    lastUpdateText = String(updateText);
} else {
    lastUpdateText = "Time unavailable";
}
    weatherAvailable = true;

    Serial.println("Weather successfully updated!");
    Serial.print("Temperature: ");
    Serial.println(temperature);
    Serial.print("Humidity: ");
    Serial.println(humidity);
    Serial.print("Wind MPH: ");
    Serial.println(windSpeed);
    Serial.print("Pressure inHg: ");
    Serial.println(pressureInHg);

    drawDashboard();

    return true;
}

// --------------------------------------------------
// SETUP
// --------------------------------------------------


void setup() {
    initializeDisplay();

    Serial.begin(115200);

    Serial.println();
    Serial.println("================================");
    Serial.println(" SKYSCAN WEATHER STATION");
    Serial.println(" DIY Elektronics");
    Serial.println(" LIVE WEATHER SYSTEM");
    Serial.println("================================");

    drawDashboard();

    connectWiFi();

    if (WiFi.status() == WL_CONNECTED) {

        // Set Maine local time (EST/EDT)
        configTzTime(
            "EST5EDT,M3.2.0/2,M11.1.0/2",
            "pool.ntp.org",
            "time.nist.gov"
        );

        // Wait up to 15 seconds for clock synchronization
        struct tm timeinfo;

        Serial.println("Waiting for internet clock...");

        if (getLocalTime(&timeinfo, 15000)) {
            Serial.println("Clock synchronized!");
        } else {
            Serial.println("Clock synchronization pending.");
        }

        updateWeather();
        lastWeatherUpdate = millis();
    }

    drawDashboard();
}


// --------------------------------------------------
// MAIN LOOP
// --------------------------------------------------

void loop() {
    if (serverStarted) {
        server.handleClient();
    }

    if (!setupMode && WiFi.status() != WL_CONNECTED) {
        if (millis() - lastReconnectAttempt >= 30000) {
            lastReconnectAttempt = millis();
            Serial.println("Attempting WiFi reconnect...");
            WiFi.reconnect();
        }
    }

    if (!setupMode &&
        WiFi.status() == WL_CONNECTED &&
        millis() - lastWeatherUpdate >= WEATHER_INTERVAL) {

        lastWeatherUpdate = millis();

        if (!updateWeather()) {
            Serial.println("Weather refresh failed; keeping last readings.");
        }
    }

    if (millis() - lastStatusUpdate >= 5000) {
        lastStatusUpdate = millis();
        drawNetworkStatus();
        if (millis() - lastClockUpdate >= 1000) {
    lastClockUpdate = millis();
    drawHeader();
}
    }

    delay(5);
}
