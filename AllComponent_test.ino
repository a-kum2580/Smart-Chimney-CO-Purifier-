#include <WiFiS3.h>
#include <OneWire.h>
#include <DallasTemperature.h>

const char* WIFI_SSID = "Postgradpc4";
const char* WIFI_PASS = "1234567890";

// ALL PIN DEFINITIONS
#define MQ7_UPSTREAM_PIN A1
#define MQ7_DOWNSTREAM_PIN A2
#define TEMP_SENSOR_PIN 2
#define STATUS_LED_GREEN 8
#define STATUS_LED_YELLOW 9
#define STATUS_LED_RED 10
#define BUZZER_PIN 6

OneWire oneWire(TEMP_SENSOR_PIN);
DallasTemperature tempSensor(&oneWire);
WiFiServer server(80);
bool wifiConnected = false;

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(100);

  
  Serial.println("Starting Smart Chimney...");
  
  // INITIALIZE ALL PINS
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(STATUS_LED_GREEN, OUTPUT);
  pinMode(STATUS_LED_YELLOW, OUTPUT);
  pinMode(STATUS_LED_RED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  // Turn everything off initially
  digitalWrite(LED_BUILTIN, LOW);
  digitalWrite(STATUS_LED_GREEN, LOW);
  digitalWrite(STATUS_LED_YELLOW, LOW);
  digitalWrite(STATUS_LED_RED, LOW);
  digitalWrite(BUZZER_PIN, HIGH); // Buzzer off (active low)
  
  tempSensor.begin();
  
  connectWiFi();
  
  if (wifiConnected) {
    server.begin();
    Serial.print("Server started: http://");
    Serial.println(WiFi.localIP());
  }
  
  Serial.println("System ready!");
}

void connectWiFi() {
  Serial.print("Connecting to ");
  Serial.println(WIFI_SSID);
  
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  
  for (int i = 0; i < 20; i++) {
    if (WiFi.status() == WL_CONNECTED) break;
    delay(500);
    Serial.print(".");
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    IPAddress ip = WiFi.localIP();
    Serial.println("\nConnected! IP: " + ip.toString());
    digitalWrite(LED_BUILTIN, HIGH);
  } else {
    Serial.println("\nFailed!");
    digitalWrite(LED_BUILTIN, LOW);
  }
}

float readMQ7(int pin) {
  int val = analogRead(pin);
  float volt = (val / 1023.0) * 5.0;
  if (volt < 0.1) volt = 0.1;
  float RS = ((5.0 * 10.0) / volt) - 10.0;
  float ratio = RS / 27.5;
  float ppm = 100.0 * pow(ratio, -1.5);
  if (ppm < 0) ppm = 0;
  if (ppm > 1000) ppm = 1000;
  return ppm;
}

float readTemp() {
  tempSensor.requestTemperatures();
  float t = tempSensor.getTempCByIndex(0);
  return (t == DEVICE_DISCONNECTED_C) ? 25.0 : t;
}

String makeJSON(float up, float down, float temp) {
  float eff = 0;
  if (up > 0) {
    eff = ((up - down) / up) * 100.0;
    if (eff < 0) eff = 0;
    if (eff > 100) eff = 100;
  }
  
  String status = "safe";
  if (down >= 400) status = "danger";
  else if (down >= 250) status = "warning";
  
  // Update status indicators
  updateIndicators(status);
  
  return "{\"up\":" + String(up,1) + ",\"down\":" + String(down,1) + 
         ",\"temp\":" + String(temp,1) + ",\"status\":\"" + status + 
         "\",\"eff\":" + String(eff,1) + ",\"t\":" + String(millis()) + "}";
}

void updateIndicators(String status) {
  // Turn all LEDs off first
  digitalWrite(STATUS_LED_GREEN, LOW);
  digitalWrite(STATUS_LED_YELLOW, LOW);
  digitalWrite(STATUS_LED_RED, LOW);
  
  if (status == "safe") {
    digitalWrite(STATUS_LED_GREEN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH); // Buzzer off
  } else if (status == "warning") {
    digitalWrite(STATUS_LED_YELLOW, HIGH);
    digitalWrite(BUZZER_PIN, HIGH); // Buzzer off
  } else if (status == "danger") {
    digitalWrite(STATUS_LED_RED, HIGH);
    digitalWrite(BUZZER_PIN, LOW); // Buzzer ON for danger
  }
}

void handleClient() {
  WiFiClient client = server.available();
  if (client) {
    String request = client.readStringUntil('\r');
    Serial.println("Request: " + request);

    // Handle API endpoint for sensor data
    if (request.indexOf("/data") > -1) {
      float up = readMQ7(MQ7_UPSTREAM_PIN);
      float down = readMQ7(MQ7_DOWNSTREAM_PIN);
      float temp = readTemp();
      
      client.println("HTTP/1.1 200 OK");
      client.println("Content-Type: application/json");
      client.println("Connection: close");
      client.println("Access-Control-Allow-Origin: *");
      client.println();
      client.println(makeJSON(up, down, temp));
      
      client.stop();
      return;
    }

    // Serve the web dashboard
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html");
    client.println("Connection: close");
    client.println();

    // HTML Dashboard with your complete design
    client.println("<!DOCTYPE html>");
    client.println("<html lang='en' data-theme='light'>");
    client.println("<head>");
    client.println("<meta charset='UTF-8'>");
    client.println("<meta name='viewport' content='width=device-width, initial-scale=1.0'>");
    client.println("<title>Smart Chimney CO Purifier</title>");
    
    // Embedded CSS - Your complete style
    client.println("<style>");
    client.println(":root{--bg-primary:linear-gradient(135deg,#667eea 0%,#764ba2 100%);--bg-card:#fff;--text-primary:#333;--text-secondary:#666;--text-muted:#888;--shadow:rgba(0,0,0,0.1);--shadow-hover:rgba(0,0,0,0.15);--border:#e0e0e0;--header-text:#fff}");
    client.println("[data-theme=dark]{--bg-primary:linear-gradient(135deg,#1a1a2e 0%,#16213e 100%);--bg-card:#2d2d44;--text-primary:#e0e0e0;--text-secondary:#b0b0b0;--text-muted:#808080;--shadow:rgba(0,0,0,0.3);--shadow-hover:rgba(0,0,0,0.4);--border:#3d3d5c;--header-text:#fff}");
    client.println("*{margin:0;padding:0;box-sizing:border-box}body{font-family:'Segoe UI',sans-serif;background:var(--bg-primary);min-height:100vh;padding:20px}.container{max-width:1400px;margin:0 auto}");
    client.println("header{text-align:center;color:var(--header-text);margin-bottom:30px}.header-top{display:flex;justify-content:center;align-items:center;gap:20px;margin-bottom:10px;flex-wrap:wrap}");
    client.println("h1{font-size:2.5rem;text-shadow:2px 2px 4px rgba(0,0,0,0.3)}.theme-toggle{background:rgba(255,255,255,0.2);border:2px solid rgba(255,255,255,0.3);color:white;padding:10px 15px;border-radius:50px;cursor:pointer;font-size:1.2rem;transition:all 0.3s ease;backdrop-filter:blur(10px)}.theme-toggle:hover{background:rgba(255,255,255,0.3);transform:scale(1.1)}");
    client.println(".timestamp{font-size:14px;opacity:0.9;margin-bottom:10px}.connection-status{display:flex;align-items:center;justify-content:center;gap:8px;margin-top:10px;font-size:14px;background:rgba(0,0,0,0.2);padding:8px 16px;border-radius:20px;display:inline-flex}");
    client.println(".status-indicator{width:12px;height:12px;border-radius:50%;background:#ffcc00;animation:pulse 2s infinite}.status-indicator.connected{background:#00ff00;animation:none;box-shadow:0 0 10px #00ff00}.status-indicator.disconnected{background:#ff4444;animation:none}@keyframes pulse{0%,100%{opacity:1}50%{opacity:0.5}}");
    client.println(".grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:20px;margin-bottom:30px}.card{background:var(--bg-card);padding:25px;border-radius:15px;box-shadow:0 8px 16px var(--shadow);transition:all 0.3s ease;border:1px solid var(--border)}.card:hover{transform:translateY(-5px);box-shadow:0 12px 24px var(--shadow-hover)}");
    client.println(".card.highlight-card{background:linear-gradient(135deg,rgba(40,167,69,0.1)0%,rgba(40,200,100,0.05)100%);border:2px solid rgba(40,167,69,0.3)}[data-theme=dark] .card.highlight-card{background:linear-gradient(135deg,rgba(40,167,69,0.2)0%,rgba(40,200,100,0.1)100%);border:2px solid rgba(40,167,69,0.4)}");
    client.println(".card h2{font-size:1.1rem;color:var(--text-secondary);margin-bottom:15px}.big{font-size:2.5rem;font-weight:bold;margin:10px 0;color:var(--text-primary)}.subtitle{font-size:0.85rem;color:var(--text-muted);margin-top:5px}");
    client.println(".trend{margin-top:10px;display:flex;align-items:center;gap:5px;font-size:0.9rem}.trend-icon{font-size:1.2rem}.trend.up{color:#dc3545}.trend.down{color:#28a745}.trend.stable{color:var(--text-muted)}");
    client.println(".status{padding:10px 15px;border-radius:8px;display:inline-block;text-transform:uppercase;letter-spacing:1px;font-size:1.5rem!important}.safe{background:#d4edda;color:#155724}.warning{background:#fff3cd;color:#856404}.danger{background:#f8d7da;color:#721c24;animation:alertBlink 1s infinite}@keyframes alertBlink{0%,100%{opacity:1}50%{opacity:0.7}}");
    client.println(".chart-section{background:var(--bg-card);padding:25px;border-radius:15px;box-shadow:0 8px 16px var(--shadow);margin-bottom:30px;border:1px solid var(--border)}.chart-header{display:flex;justify-content:space-between;align-items:center;margin-bottom:20px;flex-wrap:wrap;gap:15px}.chart-header h2{color:var(--text-primary)}");
    client.println(".chart-controls{display:flex;gap:10px;flex-wrap:wrap}.control-btn{background:#007bff;color:white;border:none;padding:8px 15px;border-radius:8px;cursor:pointer;font-size:0.9rem;transition:all 0.3s ease;white-space:nowrap}.control-btn:hover{background:#0056b3;transform:translateY(-2px);box-shadow:0 4px 8px rgba(0,123,255,0.3)}.control-btn.primary{background:#28a745}.control-btn.primary:hover{background:#218838}.control-btn.danger{background:#dc3545}.control-btn.danger:hover{background:#c82333}");
    client.println(".chart-container{position:relative;height:350px;margin-bottom:15px}canvas{max-width:100%}.chart-info{display:flex;justify-content:space-around;padding:15px;background:rgba(0,123,255,0.05);border-radius:8px;flex-wrap:wrap;gap:15px}.chart-info span{color:var(--text-secondary)}.chart-info strong{color:var(--text-primary);font-size:1.1rem}");
    client.println(".alerts-section{background:var(--bg-card);padding:25px;border-radius:15px;box-shadow:0 8px 16px var(--shadow);margin-bottom:30px;border:1px solid var(--border)}.alerts-section h2{color:var(--text-primary);margin-bottom:15px}.alert-list{max-height:300px;overflow-y:auto}");
    client.println(".alert-item{padding:12px;margin-bottom:10px;border-radius:8px;border-left:4px solid;display:flex;justify-content:space-between;align-items:center;animation:slideIn 0.3s ease}@keyframes slideIn{from{opacity:0;transform:translateX(-20px)}to{opacity:1;transform:translateX(0)}}.alert-item.danger{background:rgba(220,53,69,0.1);border-left-color:#dc3545}.alert-item.warning{background:rgba(255,193,7,0.1);border-left-color:#ffc107}.alert-item.info{background:rgba(0,123,255,0.1);border-left-color:#007bff}");
    client.println(".alert-message{flex:1;color:var(--text-primary)}.alert-time{font-size:0.85rem;color:var(--text-muted)}.no-alerts{text-align:center;color:var(--text-muted);padding:20px}");
    client.println(".info-section{background:var(--bg-card);padding:25px;border-radius:15px;box-shadow:0 8px 16px var(--shadow);text-align:center;margin-bottom:30px;border:1px solid var(--border)}.info-section h3{color:var(--text-primary);margin-bottom:15px}.threshold-list{list-style:none;display:flex;justify-content:center;gap:30px;flex-wrap:wrap;margin-bottom:20px}.threshold-list li{display:flex;align-items:center;gap:10px;font-size:1rem;color:var(--text-primary)}");
    client.println(".badge{padding:5px 12px;border-radius:5px;font-weight:bold;font-size:0.85rem}.settings-toggle{margin-top:15px}.settings-panel{background:var(--bg-card);padding:25px;border-radius:15px;box-shadow:0 8px 16px var(--shadow);margin-bottom:30px;display:none;border:1px solid var(--border)}.settings-panel.active{display:block;animation:fadeIn 0.3s ease}@keyframes fadeIn{from{opacity:0;transform:translateY(-10px)}to{opacity:1;transform:translateY(0)}}");
    client.println(".settings-panel h3{color:var(--text-primary);margin-bottom:20px}.settings-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:20px;margin-bottom:20px}.setting-item{display:flex;flex-direction:column;gap:8px}.setting-item label{color:var(--text-primary);font-weight:500}.setting-item input[type=number]{padding:10px;border:2px solid var(--border);border-radius:8px;background:var(--bg-card);color:var(--text-primary);font-size:1rem}.setting-item input[type=checkbox]{width:18px;height:18px;cursor:pointer}");
    client.println("footer{text-align:center;color:var(--header-text);padding:20px;margin-top:30px;opacity:0.8}footer a{color:var(--header-text);text-decoration:none;border-bottom:1px solid var(--header-text)}footer a:hover{opacity:0.8}");
    client.println("@media (max-width:768px){h1{font-size:1.8rem}.header-top{flex-direction:column;gap:10px}.grid{grid-template-columns:1fr}.chart-header{flex-direction:column;align-items:flex-start}.chart-controls{width:100%}.control-btn{flex:1}.threshold-list{flex-direction:column;gap:10px}.chart-container{height:250px}.chart-info{flex-direction:column;text-align:center}.settings-grid{grid-template-columns:1fr}}");
    client.println("</style>");
    client.println("</head>");
    client.println("<body>");
    client.println("<div class='container'>");
    
    // Header
    client.println("<header>");
    client.println("<div class='header-top'>");
    client.println("<h1>🔥 Smart Chimney CO Purifier</h1>");
    client.println("<button id='theme-toggle' class='theme-toggle' title='Toggle dark mode'><span class='icon'>🌙</span></button>");
    client.println("</div>");
    client.println("<p class='timestamp'>Last update: <span id='timestamp'>--</span></p>");
    client.println("<div class='connection-status'><span class='status-indicator' id='ws-status'></span><span id='ws-text'>Connected via HTTP</span></div>");
    client.println("</header>");

    // Main Grid
    client.println("<main>");
    client.println("<section class='grid'>");
    client.println("<div class='card'><h2>Upstream CO</h2><p id='co-up' class='big'>-- ppm</p><p class='subtitle'>Before Purification</p><div class='trend' id='co-up-trend'><span class='trend-icon'>→</span><span class='trend-text'>No change</span></div></div>");
    client.println("<div class='card'><h2>Downstream CO</h2><p id='co-down' class='big'>-- ppm</p><p class='subtitle'>After Purification</p><div class='trend' id='co-down-trend'><span class='trend-icon'>→</span><span class='trend-text'>No change</span></div></div>");
    client.println("<div class='card'><h2>Temperature</h2><p id='temp' class='big'>-- °C</p><p class='subtitle'>System Temperature</p><div class='trend' id='temp-trend'><span class='trend-icon'>→</span><span class='trend-text'>No change</span></div></div>");
    client.println("<div class='card status-card'><h2>System Status</h2><p id='status' class='big status safe'>--</p><p class='subtitle' id='status-desc'>Initializing...</p></div>");
    client.println("<div class='card highlight-card'><h2>Purification Efficiency</h2><p id='eff' class='big'>-- %</p><p class='subtitle'>Catalyst Performance</p></div>");
    client.println("<div class='card highlight-card'><h2>CO Removed</h2><p id='co-removed' class='big'>-- ppm</p><p class='subtitle'>Pollution Reduced</p></div>");
    client.println("<div class='card highlight-card'><h2>Performance</h2><p id='performance' class='big'>--</p><p class='subtitle'>System Rating</p></div>");
    client.println("<div class='card'><h2>Total Readings</h2><p id='total-readings' class='big'>0</p><p class='subtitle'>Data Points Collected</p></div>");
    client.println("</section>");

    // Chart Section
    client.println("<section class='chart-section'>");
    client.println("<div class='chart-header'><h2>Real-Time CO Levels</h2><div class='chart-controls'><button id='pause-chart' class='control-btn'>⏸️ Pause</button><button id='clear-chart' class='control-btn'>🗑️ Clear</button></div></div>");
    client.println("<div class='chart-container'><canvas id='chart'></canvas></div>");
    client.println("<div class='chart-info'><span>Avg Upstream: <strong id='avg-co-up'>--</strong> ppm</span><span>Avg Downstream: <strong id='avg-co-down'>--</strong> ppm</span><span>Avg Efficiency: <strong id='avg-eff'>--</strong>%</span><span>CO Removed: <strong id='total-co-removed'>--</strong> ppm</span></div>");
    client.println("</section>");

    // Alerts Section
    client.println("<section class='alerts-section'><h2>System Alerts</h2><div id='alert-list' class='alert-list'><p class='no-alerts'>No alerts yet</p></div></section>");

    // Info Section
    client.println("<section class='info-section'>");
    client.println("<h3>Safety Thresholds</h3>");
    client.println("<ul class='threshold-list'><li><span class='badge safe'>Safe</span> 0-50 ppm</li><li><span class='badge warning'>Warning</span> 51-100 ppm</li><li><span class='badge danger'>Danger</span> 100+ ppm</li></ul>");
    client.println("<div class='settings-toggle'><button id='settings-btn' class='control-btn'>⚙️ Settings</button></div>");
    client.println("</section>");

    // Settings Panel
    client.println("<section class='settings-panel' id='settings-panel'>");
    client.println("<h3>Dashboard Settings</h3>");
    client.println("<div class='settings-grid'>");
    client.println("<div class='setting-item'><label for='safe-threshold'>Safe Threshold (ppm)</label><input type='number' id='safe-threshold' value='50' min='0' max='200'></div>");
    client.println("<div class='setting-item'><label for='warning-threshold'>Warning Threshold (ppm)</label><input type='number' id='warning-threshold' value='100' min='0' max='500'></div>");
    client.println("<div class='setting-item'><label for='update-interval'>Update Interval (ms)</label><input type='number' id='update-interval' value='2000' min='500' max='10000' step='500'></div>");
    client.println("<div class='setting-item'><label><input type='checkbox' id='sound-alerts' checked> Enable Sound Alerts</label></div>");
    client.println("<div class='setting-item'><label><input type='checkbox' id='notifications' checked> Enable Notifications</label></div>");
    client.println("</div>");
    client.println("<button id='save-settings' class='control-btn primary'>💾 Save Settings</button>");
    client.println("</section>");
    client.println("</main>");

    client.println("<footer><p>Smart Chimney CO Purifier | <a href='#' id='about-link'>About</a></p></footer>");
    client.println("</div>");
    
    // JavaScript - Your complete functionality
    client.println("<script src='https://cdn.jsdelivr.net/npm/chart.js'></script>");
    client.println("<script>");
    // Your complete JavaScript code here (minified for space)
    client.println("const CONFIG={arduinoIP:'192.168.137.92',reconnectInterval:3000,maxDataPoints:60,thresholds:{safe:50,warning:100},soundAlertsEnabled:true,notificationsEnabled:true};");
    client.println("let chart=null,isPaused=false,totalReadings=0,allData=[],previousCOUp=null,previousCODown=null,previousTemp=null,alerts=[],isConnected=false;const ALERT_COOLDOWN=30000,MAX_ALERTS=20;");
    client.println("function calculateEfficiency(u,d){if(u<=0)return 0;const r=Math.max(0,u-d),e=(r/u)*100;return Math.min(Math.max(e,0),100)}function calculatePerformanceRating(e){return e>=80?'Excellent':e>=60?'Good':e>=40?'Fair':'Poor'}");
    client.println("let audioContext=null;function initAudio(){try{audioContext=new (window.AudioContext||window.webkitAudioContext)()}catch(e){console.log('Web Audio API not supported')}}function playAlertSound(f=800,d=200){if(!audioContext||!CONFIG.soundAlertsEnabled)return;const o=audioContext.createOscillator(),g=audioContext.createGain();o.connect(g),g.connect(audioContext.destination),o.frequency.value=f,o.type='sine',g.gain.setValueAtTime(0.3,audioContext.currentTime),g.gain.exponentialRampToValueAtTime(0.01,audioContext.currentTime+d/1000),o.start(audioContext.currentTime),o.stop(audioContext.currentTime+d/1000)}");
    client.println("function initTheme(){const t=localStorage.getItem('theme')||'light';document.documentElement.setAttribute('data-theme',t),updateThemeIcon(t)}function toggleTheme(){const t=document.documentElement.getAttribute('data-theme'),e=t==='dark'?'light':'dark';document.documentElement.setAttribute('data-theme',e),localStorage.setItem('theme',e),updateThemeIcon(e),chart&&updateChartTheme(e)}function updateThemeIcon(t){document.querySelector('.theme-toggle .icon').textContent=t==='dark'?'☀️':'🌙'}function updateChartTheme(t){const e=t==='dark'?'#e0e0e0':'#333333',o=t==='dark'?'rgba(255,255,255,0.1)':'rgba(0,0,0,0.05)';if(chart&&chart.options){chart.options.scales.y.ticks.color=e,chart.options.scales.x.ticks.color=e,chart.options.scales.y.title.color=e,chart.options.scales.x.title.color=e,chart.options.scales.y.grid.color=o,chart.options.plugins.legend.labels.color=e,chart.update()}}");
    client.println("function updateDashboard(u,d,t,s){const e=calculateEfficiency(u,d),c=Math.max(0,u-d),p=calculatePerformanceRating(e);document.getElementById('co-up').textContent=u.toFixed(1)+' ppm',document.getElementById('co-up').className='big '+(u<CONFIG.thresholds.safe?'safe':u<CONFIG.thresholds.warning?'warning':'danger'),document.getElementById('co-down').textContent=d.toFixed(1)+' ppm',document.getElementById('co-down').className='big '+(d<CONFIG.thresholds.safe?'safe':d<CONFIG.thresholds.warning?'warning':'danger'),document.getElementById('eff').textContent=e.toFixed(1)+'%',document.getElementById('temp').textContent=t.toFixed(1)+' °C',document.getElementById('temp').className='big '+(t<40?'safe':t<60?'warning':'danger'),document.getElementById('co-removed').textContent=c.toFixed(1)+' ppm',document.getElementById('performance').textContent=p,updateTrend('co-up-trend',u,previousCOUp),updateTrend('co-down-trend',d,previousCODown),updateTrend('temp-trend',t,previousTemp),previousCOUp=u,previousCODown=d,previousTemp=t;const a=s||(u<CONFIG.thresholds.safe?'safe':u<CONFIG.thresholds.warning?'warning':'danger'),r=document.getElementById('status'),n=document.getElementById('status-desc');r.textContent=a.toUpperCase(),r.className='big status '+a;const l={safe:'All systems normal ✅',warning:'Elevated CO detected ⚠️',danger:'DANGEROUS CO LEVELS! 🚨'};n.textContent=l[a]||'Monitoring...',document.getElementById('timestamp').textContent=new Date().toLocaleTimeString(),allData.push({up:u,down:d,temp:t,time:new Date(),status:a,efficiency:e,coRemoved:c,performance:p}),totalReadings++,document.getElementById('total-readings').textContent=totalReadings,updateGraph(u,d),updateStatistics(),checkAlerts(u,d,t,a,e)}");
    client.println("function updateTrend(e,t,o){const c=document.getElementById(e);if(!c||o===null)return;const a=t-o,p=c.querySelector('.trend-icon'),r=c.querySelector('.trend-text');Math.abs(a)<0.5?(c.className='trend stable',p.textContent='→',r.textContent='Stable'):a>0?(c.className='trend up',p.textContent='↑',r.textContent='+'+a.toFixed(1)):(c.className='trend down',p.textContent='↓',r.textContent=a.toFixed(1))}function updateStatistics(){if(allData.length===0)return;const e=allData.slice(-30),t=e.reduce((o,c)=>o+c.up,0)/e.length,o=e.reduce((c,a)=>c+a.down,0)/e.length,c=e.reduce((a,p)=>a+p.efficiency,0)/e.length,a=e.reduce((p,r)=>p+r.coRemoved,0);document.getElementById('avg-co-up').textContent=t.toFixed(1),document.getElementById('avg-co-down').textContent=o.toFixed(1),document.getElementById('avg-eff').textContent=c.toFixed(1),document.getElementById('total-co-removed').textContent=a.toFixed(1)}");
    client.println("function checkAlerts(u,d,t,s,e){if(s==='danger'){sendAlert('DANGER: High CO Level - '+u.toFixed(1)+' ppm!','high'),addAlert('Dangerous CO level: '+u.toFixed(1)+' ppm','danger')}else if(s==='warning'){sendAlert('Warning: Elevated CO - '+u.toFixed(1)+' ppm','normal'),addAlert('Elevated CO level: '+u.toFixed(1)+' ppm','warning')}e<50&&u>20&&addAlert('Low purification efficiency: '+e.toFixed(1)+'%','warning'),e>85&&addAlert('Excellent purification: '+e.toFixed(1)+'% efficiency!','info'),t>70&&addAlert('High system temperature: '+t.toFixed(1)+'°C','warning'),previousCOUp!==null&&Math.abs(u-previousCOUp)>15&&addAlert('Rapid CO change: '+(u-previousCOUp).toFixed(1)+' ppm','warning')}");
    client.println("function initChart(){const e=document.getElementById('chart').getContext('2d'),t=document.documentElement.getAttribute('data-theme'),o=t==='dark'?'#e0e0e0':'#333333',c=t==='dark'?'rgba(255,255,255,0.1)':'rgba(0,0,0,0.05)';chart=new Chart(e,{type:'line',data:{labels:[],datasets:[{label:'Upstream CO (ppm)',data:[],borderColor:'rgb(220,53,69)',backgroundColor:'rgba(220,53,69,0.1)',borderWidth:2,tension:0.4,fill:false},{label:'Downstream CO (ppm)',data:[],borderColor:'rgb(40,167,69)',backgroundColor:'rgba(40,167,69,0.1)',borderWidth:2,tension:0.4,fill:false}]},options:{responsive:true,maintainAspectRatio:false,animation:{duration:0},scales:{y:{beginAtZero:true,title:{display:true,text:'CO (ppm)',color:o},ticks:{color:o},grid:{color:c}},x:{title:{display:true,text:'Time',color:o},ticks:{color:o,maxTicksLimit:8},grid:{display:false}}},plugins:{legend:{display:true,position:'top',labels:{color:o}},tooltip:{mode:'index',intersect:false,callbacks:{label:e=>e.dataset.label+': '+e.parsed.y.toFixed(1)+' ppm'}}}}})}function updateGraph(e,t){if(!chart||isPaused)return;const o=new Date().toLocaleTimeString();chart.data.labels.push(o),chart.data.datasets[0].data.push(e),chart.data.datasets[1].data.push(t),chart.data.labels.length>CONFIG.maxDataPoints&&(chart.data.labels.shift(),chart.data.datasets[0].data.shift(),chart.data.datasets[1].data.shift()),chart.update('none')}");
    client.println("function pauseChart(){isPaused=!isPaused,document.getElementById('pause-chart').textContent=isPaused?'▶️ Resume':'⏸️ Pause',addAlert(isPaused?'Chart paused':'Chart resumed','info')}function clearChart(){if(confirm('Clear all chart data?')){chart.data.labels=[],chart.data.datasets[0].data=[],chart.data.datasets[1].data=[],allData=[],totalReadings=0,previousCOUp=null,previousCODown=null,previousTemp=null,document.getElementById('total-readings').textContent='0',document.getElementById('avg-co-up').textContent='--',document.getElementById('avg-co-down').textContent='--',document.getElementById('avg-eff').textContent='--',document.getElementById('total-co-removed').textContent='--',chart.update(),addAlert('Chart data cleared','info')}}");
    client.println("function addAlert(e,t='info'){const o={message:e,type:t,time:new Date().toLocaleTimeString()};alerts.unshift(o),alerts.length>MAX_ALERTS&&alerts.pop(),renderAlerts()}function renderAlerts(){const e=document.getElementById('alert-list');e.innerHTML=alerts.length===0?'<p class=\"no-alerts\">No alerts yet</p>':alerts.map(t=>`<div class=\"alert-item ${t.type}\"><span class=\"alert-message\">${t.message}</span><span class=\"alert-time\">${t.time}</span></div>`).join('')}");
    client.println("function sendAlert(e,t='normal'){if(!CONFIG.notificationsEnabled)return;const o=Date.now();if(o-lastAlertTime<ALERT_COOLDOWN)return;'Notification'in window&&Notification.permission==='granted'&&(new Notification('🔥 Smart Chimney Alert',{body:e,icon:'🔥',tag:'chimney-alert',requireInteraction:t==='high'}).onclick=()=>{window.focus()}),lastAlertTime=o,t==='high'&&(playAlertSound(900,300),setTimeout(()=>playAlertSound(900,300),400))}let lastAlertTime=0;function requestNotificationPermission(){'Notification'in window&&Notification.permission==='default'&&Notification.requestPermission().then(e=>{console.log('Notification permission:',e)})}");
    client.println("function toggleSettings(){document.getElementById('settings-panel').classList.toggle('active')}function saveSettings(){CONFIG.thresholds.safe=parseInt(document.getElementById('safe-threshold').value),CONFIG.thresholds.warning=parseInt(document.getElementById('warning-threshold').value),CONFIG.reconnectInterval=parseInt(document.getElementById('update-interval').value),CONFIG.soundAlertsEnabled=document.getElementById('sound-alerts').checked,CONFIG.notificationsEnabled=document.getElementById('notifications').checked,localStorage.setItem('chimneyConfig',JSON.stringify(CONFIG)),addAlert('Settings saved','info'),toggleSettings()}function loadSettings(){const e=localStorage.getItem('chimneyConfig');if(e){const t=JSON.parse(e);Object.assign(CONFIG,t),document.getElementById('safe-threshold').value=CONFIG.thresholds.safe,document.getElementById('warning-threshold').value=CONFIG.thresholds.warning,document.getElementById('update-interval').value=CONFIG.reconnectInterval,document.getElementById('sound-alerts').checked=CONFIG.soundAlertsEnabled,document.getElementById('notifications').checked=CONFIG.notificationsEnabled}}");
    client.println("function fetchData(){fetch('/data').then(e=>e.json()).then(e=>updateDashboard(e.up,e.down,e.temp,e.status)).catch(e=>console.error('Fetch error:',e))}function initEventListeners(){document.getElementById('theme-toggle').addEventListener('click',toggleTheme),document.getElementById('pause-chart').addEventListener('click',pauseChart),document.getElementById('clear-chart').addEventListener('click',clearChart),document.getElementById('settings-btn').addEventListener('click',toggleSettings),document.getElementById('save-settings').addEventListener('click',saveSettings),document.getElementById('about-link').addEventListener('click',e=>{e.preventDefault(),alert('Smart Chimney CO Purifier Dashboard\\nMonitoring real-time carbon monoxide levels and purification efficiency.')})}");
    client.println("document.addEventListener('DOMContentLoaded',()=>{console.log('🚀 Smart Chimney Dashboard - HTTP Version'),initTheme(),initAudio(),initChart(),initEventListeners(),loadSettings(),requestNotificationPermission(),setInterval(fetchData,2000),fetchData()});");
    client.println("</script>");
    client.println("</body>");
    client.println("</html>");
    
    client.stop();
  }
}

void loop() {
  static unsigned long lastPrint = 0;
  static unsigned long lastClientCheck = 0;
  
  // Print sensor data every 2 seconds
  if (millis() - lastPrint > 2000) {
    lastPrint = millis();
    
    float up = readMQ7(MQ7_UPSTREAM_PIN);
    float down = readMQ7(MQ7_DOWNSTREAM_PIN);
    float temp = readTemp();
    
    Serial.println(makeJSON(up, down, temp));
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  }
  
  // Handle clients every 100ms
  if (millis() - lastClientCheck > 100) {
    lastClientCheck = millis();
    if (wifiConnected) {
      handleClient();
    }
  }
  
  // Check WiFi connection every 30 seconds
  static unsigned long lastWiFiCheck = 0;
  if (millis() - lastWiFiCheck > 30000) {
    lastWiFiCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi disconnected - reconnecting...");
      wifiConnected = false;
      connectWiFi();
    }
  }
}