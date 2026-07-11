#include <WiFi.h>
#include <WebServer.h>
#include "secrets.h"

WebServer server(80);
const int LED_PIN = 2; // built-in LED on most ESP32 dev boards
bool ledState = false;

const char htmlPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP INFORMATION</title>
  <style>
    body { background:#4361ee; font-family:Arial; text-align:center; color:#333; }
    h1 { color:#eaf0ff; margin-top:30px; }
    .container { display:flex; justify-content:center; gap:20px; flex-wrap:wrap; margin-top:20px; }
    .box { background:#cfe0fb; border-radius:10px; padding:20px; width:300px; }
    button { background:#4361ee; color:white; border:none; padding:12px; width:100%; border-radius:6px; font-weight:bold; cursor:pointer; margin-top:10px; }
    input { width:90%; padding:10px; margin-top:10px; border-radius:6px; border:1px solid #999; }
    #networks { text-align:left; margin-top:10px; }
  </style>
</head>
<body>
  <h1>ESP INFORMATION</h1>
  <div class="container">
    <div class="box">
      <h2>Scan Network</h2>
      <button onclick="scanNetworks()">Scan network</button>
      <div id="networks"></div>
    </div>
    <div class="box">
      <h2>LED CONTROL</h2>
      <p><b>TYPE ON/OFF</b></p>
      <input type="text" id="ledInput" placeholder="Type ON or OFF">
      <button onclick="sendLED()">SEND</button>
      <p>LED IS <span id="ledStatus">OFF</span></p>
    </div>
  </div>

<script>
function scanNetworks() {
  document.getElementById("networks").innerHTML = "<p>Scanning...</p>";
  fetch('/scan').then(r => r.json()).then(data => {
    let html = "";
    data.forEach(n => html += "<p>" + n.ssid + " (" + n.rssi + " dBm)</p>");
    document.getElementById("networks").innerHTML = html;
  }).catch(err => {
    document.getElementById("networks").innerHTML = "<p>Scan failed/timed out. Try again.</p>";
  });
}
function sendLED() {
  let val = document.getElementById("ledInput").value.toUpperCase();
  fetch('/led?state=' + val).then(r => r.text()).then(state => {
    document.getElementById("ledStatus").innerText = state;
  });
}
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

void handleScan() {
  // Simple blocking scan. If browser times out, consider AsyncWebServer instead.
  int n = WiFi.scanNetworks();
  String json = "[";
  for (int i = 0; i < n; i++) {
    if (i) json += ",";
    json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  json += "]";
  server.send(200, "application/json", json);
}

void handleLED() {
  String state = server.arg("state");
  if (state == "ON") {
    digitalWrite(LED_PIN, HIGH);
    ledState = true;
  } else if (state == "OFF") {
    digitalWrite(LED_PIN, LOW);
    ledState = false;
  }
  server.send(200, "text/plain", ledState ? "ON" : "OFF");
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected! IP address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/scan", handleScan);
  server.on("/led", handleLED);
  server.begin();
}

void loop() {
  server.handleClient();
}
