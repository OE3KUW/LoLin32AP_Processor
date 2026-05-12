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
AsyncEventSource events("/events"); // Server-Sent-Events-Kanal für Daten vom ESP32 zur Webseite

const int LED_PIN = 5;   
bool ledOn = false;
String lastClient = "-";

float currentTemp = 20.0;
unsigned long lastTempSend = 0;


String processor(const String& var)
{
    if (var == "LED")    return ledOn ? "ON" : "OFF";
    if (var == "UPTIME") return String(millis() / 1000) + " s";
    if (var == "TEMP")   return String(temperatureRead(), 1) + " &deg;C";
    if (var == "WHO")    return lastClient;
    if (var == "COUNT")  return String(WiFi.softAPgetStationNum());

    if (var == "BAR") return "170"; // 0 - 300 ! 

    if (var == "ICON")
        return ledOn ? "/icon_on.ico" : "/icon_off.ico";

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

    Serial.print("\nAP IP: ");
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

    server.addHandler(&events);
    server.serveStatic("/", MY_FS, "/");   // alle Dateinen verfügbar machen!!!
    server.begin();
}

void loop()
{
    if (millis() - lastTempSend >= 1000)  // Alternative: Timer-Interrupt
    {
        lastTempSend = millis();

        currentTemp += 0.2; if (currentTemp > 50) currentTemp = 20.0;

        char msg[20];
        sprintf(msg, "%u", (unsigned int)(currentTemp * 5));
        printf("%s\n", msg); 
        
        events.send(msg, "temperature", millis()); // vorher: millis() / 1000 -> Übertragung steht ab 23! - 
        // statt millis vielleicht Zähler verwenden....oder den Parameter ganz weglassen
    }
}