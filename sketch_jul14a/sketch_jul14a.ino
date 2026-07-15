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

<style>

body{

background:#202020;

color:white;

font-family:Arial;

text-align:center;

margin-top:80px;

}

#state{

font-size:80px;

}

#freq{

font-size:40px;

}

</style>

</head>

<body>

<h1>Machine Status</h1>

<div id="state">Waiting...</div>

<div id="freq"></div>

<script>

let ws = new WebSocket("ws://"+location.hostname+":81/");

ws.onmessage=function(event){

let data=JSON.parse(event.data);

document.getElementById("state").innerHTML=data.state?"🟢 ON":"⚫ OFF";

document.getElementById("freq").innerHTML=

data.frequency.toFixed(2)+" Hz";

}

</script>

</body>

</html>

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