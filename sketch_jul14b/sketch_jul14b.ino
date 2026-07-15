#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>

const char* ssid = "T_LECLAIRE";
const char* password = "LolaCharlie11298";

WebServer server(80);
WebSocketsServer webSocket(81);

const int signalPin = D2;

bool lastState = false;

unsigned long lastEdgeTime = 0;
unsigned long lastPulseTime = 0;

float frequency = 0.0;

void handleRoot() {
  String html = <!DOCTYPE html>
<html>

<head>

<title>ESP32 Monitor</title>

//

  if (digitalRead(signalPin) == HIGH)
    html += "<h1>🟢 ON</h1>";
  else
    html += "<h1>🔴 OFF</h1>";

  html += "</body></html>";

  server.send(200, "text/html", html);
}

void webSocketEvent(uint8_t num,
                    WStype_t type,
                    uint8_t * payload,
                    size_t length)
{
    switch(type)
    {
        case WStype_CONNECTED:
            Serial.println("WebSocket Client Connected");
            break;

        case WStype_DISCONNECTED:
            Serial.println("WebSocket Client Disconnected");
            break;

        default:
            break;
    }
}

void setup() {

  pinMode(signalPin, INPUT_PULLUP);

  Serial.begin(115200);

  WiFi.begin(ssid, password);

  server.begin();

    webSocket.begin();
    webSocket.onEvent(webSocketEvent);

  Serial.print("Connecting");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);

  server.begin();
}

void loop()
{
    server.handleClient();
    webSocket.loop();

    bool state = digitalRead(signalPin);

    if(state != lastState)
    {
        unsigned long now = millis();

        // Measure frequency on rising edge
        if(state == HIGH)
        {
            if(lastEdgeTime != 0)
            {
                frequency = 1000.0 / (now - lastEdgeTime);
            }

            lastEdgeTime = now;
        }

        lastPulseTime = now;
        lastState = state;

        StaticJsonDocument<200> doc;

        doc["state"] = state;
        doc["frequency"] = frequency;
        doc["lastPulse"] = lastPulseTime;

        String json;

        serializeJson(doc, json);

        webSocket.broadcastTXT(json);

        Serial.println(json);
    }
}