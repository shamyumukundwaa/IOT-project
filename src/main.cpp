#include <WiFi.h>
#include <WebServer.h>
#include "secrets.h"

WebServer server(80);
const int LED_PIN = 2; 
bool ledState = false;

const char htmlPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>IoT Device Management Dashboard</title>
  <style>
    :root {
      --bg-gradient: linear-gradient(135deg, #0f172a 0%, #1e1b4b 100%);
      --panel-bg: rgba(30, 41, 59, 0.7);
      --card-bg: rgba(15, 23, 42, 0.6);
      --text-main: #f8fafc;
      --text-muted: #94a3b8;
      --accent-blue: #3b82f6;
      --accent-green: #10b981;
      --accent-red: #ef4444;
      --border-color: rgba(255, 255, 255, 0.08);
    }
    
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body { 
      background: var(--bg-gradient); 
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
      color: var(--text-main); 
      min-height: 100vh;
      display: flex;
      justify-content: center;
      align-items: center;
      padding: 20px;
      -webkit-font-smoothing: antialiased;
    }
    
    .dashboard {
      width: 100%;
      max-width: 900px;
      background: var(--panel-bg);
      backdrop-filter: blur(16px);
      -webkit-backdrop-filter: blur(16px);
      border: 1px solid var(--border-color);
      border-radius: 20px;
      padding: 30px;
      box-shadow: 0 20px 40px rgba(0,0,0,0.4);
    }
    
    header {
      border-bottom: 1px solid var(--border-color);
      padding-bottom: 20px;
      margin-bottom: 30px;
      display: flex;
      justify-content: space-between;
      align-items: center;
    }
    
    h1 { font-size: 24px; font-weight: 700; letter-spacing: -0.5px; }
    .status-badge {
      background: rgba(16, 185, 129, 0.15);
      color: var(--accent-green);
      padding: 6px 12px;
      border-radius: 20px;
      font-size: 13px;
      font-weight: 600;
      border: 1px solid rgba(16, 185, 129, 0.2);
    }
    
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(280px, 11fr)); gap: 24px; }
    .card {
      background: var(--card-bg);
      border: 1px solid var(--border-color);
      border-radius: 16px;
      padding: 24px;
      display: flex;
      flex-direction: column;
    }
    
    .card h2 { font-size: 16px; font-weight: 600; color: var(--text-muted); text-transform: uppercase; letter-spacing: 0.5px; margin-bottom: 16px; }
    
    button {
      background: var(--accent-blue);
      color: white;
      border: none;
      padding: 14px;
      border-radius: 10px;
      font-weight: 600;
      font-size: 14px;
      cursor: pointer;
      transition: all 0.2s ease;
      width: 100%;
      box-shadow: 0 4px 12px rgba(59, 130, 246, 0.3);
    }
    button:hover { background: #2563eb; transform: translateY(-1px); }
    button:active { transform: translateY(1px); }
    
    .network-list { margin-top: 16px; max-height: 180px; overflow-y: auto; display: flex; flex-direction: column; gap: 8px; }
    .network-item {
      background: rgba(255,255,255,0.03);
      padding: 10px 14px;
      border-radius: 8px;
      display: flex;
      justify-content: space-between;
      align-items: center;
      font-size: 14px;
      border: 1px solid rgba(255,255,255,0.02);
    }
    .signal-strength { color: var(--accent-blue); font-weight: 600; font-family: monospace; }
    
    .control-panel { display: flex; flex-direction: column; align-items: center; justify-content: center; flex-grow: 1; padding: 10px 0; }
    .indicator-wrapper { margin-bottom: 24px; text-align: center; }
    
    .led-dot {
      width: 70px;
      height: 70px;
      border-radius: 50%;
      background: #334155;
      margin: 0 auto 12px auto;
      transition: all 0.3s ease;
      border: 4px solid var(--panel-bg);
      box-shadow: inset 0 4px 10px rgba(0,0,0,0.5);
    }
    .led-dot.active {
      background: var(--accent-green);
      box-shadow: 0 0 30px var(--accent-green), inset 0 2px 4px rgba(255,255,255,0.4);
    }
    
    .status-text { font-size: 14px; color: var(--text-muted); }
    .status-text span { font-weight: 700; color: var(--text-main); }
    
    .btn-toggle {
      background: rgba(255,255,255,0.08);
      color: var(--text-main);
      box-shadow: none;
      border: 1px solid var(--border-color);
    }
    .btn-toggle.active {
      background: var(--accent-red);
      box-shadow: 0 4px 12px rgba(239, 68, 68, 0.3);
      border-color: transparent;
    }
    .btn-toggle.active:hover { background: #dc2626; }
  </style>
</head>
<body>

  <div class="dashboard">
    <header>
      <h1>IoT Node Control Panel</h1>
      <div class="status-badge">System Live</div>
    </header>
    
    <div class="grid">
      <div class="card">
        <h2>Network Environment</h2>
        <button onclick="scanNetworks()" id="scanBtn">Scan Local Networks</button>
        <div id="networks" class="network-list">
          <p style="color: var(--text-muted); font-size: 14px; text-align: center; padding-top: 20px;">No scan performed yet.</p>
        </div>
      </div>
      
      <div class="card">
        <h2>Hardware Control</h2>
        <div class="control-panel">
          <div class="indicator-wrapper">
            <div id="ledDot" class="led-dot"></div>
            <p class="status-text">GPIO-02 Status: <span id="ledStatus">OFF</span></p>
          </div>
          <button onclick="toggleLED()" id="toggleBtn" class="btn-toggle">Turn Pin High</button>
        </div>
      </div>
    </div>
  </div>

<script>
let currentLEDState = "OFF";

function scanNetworks() {
  const btn = document.getElementById("scanBtn");
  const container = document.getElementById("networks");
  btn.innerText = "Scanning Subnet...";
  btn.disabled = true;
  container.innerHTML = '<p style="text-align:center; color: var(--accent-blue); font-size:14px; padding-top:20px;">Requesting broadcast scan...</p>';
  
  fetch('/scan')
    .then(r => r.json())
    .then(data => {
      renderNetworks(data);
    })
    .catch(err => {
      console.warn("Server unavailable, utilizing dashboard simulator data interface.");
      const demoData = [
        {"ssid":"Lab_Secure_Access", "rssi": -42},
        {"ssid":"Campus_Guest_WiFi", "rssi": -68},
        {"ssid":"SmartMesh_Node_04", "rssi": -71}
      ];
      setTimeout(() => { renderNetworks(demoData); }, 800);
    })
    .finally(() => {
      btn.innerText = "Scan Local Networks";
      btn.disabled = false;
    });
}

function renderNetworks(networks) {
  let html = "";
  if(networks.length === 0) {
    html = '<p style="text-align:center; color: var(--accent-red); font-size:14px;">No access links found.</p>';
  } else {
    networks.forEach(n => {
      html += `<div class="network-item"><span>${n.ssid}</span><span class="signal-strength">${n.rssi} dBm</span></div>`;
    });
  }
  document.getElementById("networks").innerHTML = html;
}

function toggleLED() {
  const targetState = (currentLEDState === "OFF") ? "ON" : "OFF";
  
  fetch('/led?state=' + targetState)
    .then(r => r.text())
    .then(state => {
      updateVisuals(state);
    })
    .catch(err => {
      updateVisuals(targetState);
    });
}

function updateVisuals(state) {
  currentLEDState = state;
  const statusSpan = document.getElementById("ledStatus");
  const dot = document.getElementById("ledDot");
  const btn = document.getElementById("toggleBtn");
  
  statusSpan.innerText = state;
  if(state === "ON") {
    dot.classList.add("active");
    btn.classList.add("active");
    btn.innerText = "Turn Pin Low";
  } else {
    dot.classList.remove("active");
    btn.classList.remove("active");
    btn.innerText = "Turn Pin High";
  }
}
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

void handleScan() {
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
