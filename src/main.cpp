/***************************************************************************************
//
//                                  L o L i n   2 6
//
//                                                                    қuran march 2026
***************************************************************************************/

// #define USE_SPIFF diese Zeile wird im platformio bereits vorbereitet.

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

#ifdef USE_SPIFF
  #include <SPIFFS.h>
  #define MY_FS SPIFFS
#else
  #include <LittleFS.h>
  #define MY_FS LittleFS
#endif

AsyncWebServer server(80);

const int LED_PIN = 5;   // ggf. auf 2 ändern
bool ledOn = false;
String lastClient = "-";

String processor(const String& var)
{
    if (var == "LED")    return ledOn ? "ON" : "OFF";
    if (var == "UPTIME") return String(millis() / 1000) + " s";
    if (var == "TEMP")   return String(temperatureRead(), 1) + " &deg;C";
    if (var == "WHO")    return lastClient;
    if (var == "COUNT")  return String(WiFi.softAPgetStationNum());
    return "";
}

void setLed(bool on)
{
    ledOn = on;
    digitalWrite(LED_PIN, on ? HIGH : LOW);
}

void setup()
{
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);
    setLed(false);

    if (!MY_FS.begin(true))
    {
        Serial.println("FS konnte nicht gestartet werden");
        return;
    }

    WiFi.softAP("LOLIN32", "", 1, 0, 10);  // webserver ssid; password; 10: max Clients

    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());

    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        lastClient = request->client()->remoteIP().toString();
        request->send(MY_FS, "/index.html", String(), false, processor);
    });

    server.on("/toggle", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        setLed(!ledOn);
        request->redirect("/");
    });

    server.serveStatic("/", MY_FS, "/");
    server.begin();
}

void loop()
{
}