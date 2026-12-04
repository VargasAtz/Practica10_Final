#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <WebServer.h>

// ==========================================
// 1. CREDENCIALES DE TU RED WI-FI (2.4 GHz)
// ==========================================
const char* ssid = "OPPO A60";
const char* password = "pinchesAme";

WebServer server(80);

// === PROTOTIPOS DE FUNCIONES ===
void configurarServidorWeb();

// ==========================================
// 2. CONFIGURACIÓN DE HARDWARE (PINES ACTUALES)
// ==========================================
// Sensor DS18B20
const int ONE_WIRE_BUS = 25; 
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Servomotor para el Dimmer (GPIO 26)
const int SERVO_PIN = 26;
Servo myServo;
const int THETA_MIN = 20;  // 0% de potencia del foco
const int THETA_MAX = 180; // 100% de potencia del foco

// Actuadores (Lógica activa en LOW para relés Normalmente Abiertos)
const int RELAY_PELTIER = 27; // Celda Peltier (SIEMPRE ENCENDIDA)
const int RELAY_VENT1 = 14;   // Ventilador Disipador Peltier (SIEMPRE ENCENDIDO)
const int RELAY_VENT2 = 12;   // Ventilador Interno 1 (SIEMPRE ENCENDIDO)
const int RELAY_VENT3 = 13;   // Ventilador Interno 2 (SIEMPRE ENCENDIDO)

// LEDs Indicadores
const int LED_ROJO = 16;  // Foco entregando potencia
const int LED_AZUL = 17;  // Peltier operando

// ==========================================
// 3. VARIABLES DEL PROCESO Y CONTROL PID
// ==========================================
float tempActual = 0.0;
float tempAnterior = 0.0;
bool primeraLectura = true;
float T_ref = 35.0;        // Setpoint (SP)

float Kp = 20.0;           
float Ki = 1.0;            
float Kd = 5.0;            

float error = 0.0;
float integral = 0.0;
float salidaPID = 0.0;     // Salida de control (0 - 100 %)

unsigned long tiempoAnteriorPID = 0;
const unsigned long intervaloPID = 1000; // Ts = 1.0 segundo

// ==========================================
// 4. PÁGINA WEB EMBEBIDA (HTML + CSS + JS)
// ==========================================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Control PID Horno - ESP32</title>
  <style>
    body { font-family: 'Segoe UI', Arial, sans-serif; background: #12151c; color: #e4e8f0; margin: 0; padding: 16px; }
    .container { max-width: 900px; margin: auto; }
    h1 { text-align: center; font-size: 1.5rem; color: #60a5fa; margin-bottom: 16px; }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 12px; margin-bottom: 18px; }
    .card { background: #1e2330; padding: 14px; border-radius: 10px; text-align: center; border: 1px solid #2d3548; }
    .card span { display: block; font-size: 0.85rem; color: #94a3b8; margin-bottom: 4px; }
    .card strong { font-size: 1.7rem; }
    .vp { color: #f87171; }
    .sp { color: #38bdf8; }
    .err { color: #fbbf24; }
    .out { color: #34d399; }
    .panel { background: #1e2330; padding: 16px; border-radius: 10px; border: 1px solid #2d3548; margin-bottom: 18px; }
    canvas { width: 100%; height: 280px; background: #161a24; border-radius: 8px; display: block; }
    .form-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(140px, 1fr)); gap: 12px; align-items: end; }
    label { display: block; font-size: 0.85rem; color: #cbd5e1; margin-bottom: 4px; }
    input { width: 100%; box-sizing: border-box; padding: 8px; border-radius: 6px; border: 1px solid #3b465e; background: #12151c; color: #fff; font-size: 1rem; }
    button { width: 100%; padding: 10px; border: none; border-radius: 6px; background: #2563eb; color: white; font-size: 1rem; font-weight: bold; cursor: pointer; }
    button:hover { background: #1d4ed8; }
    .actions-bar { display: flex; flex-wrap: wrap; justify-content: space-between; align-items: center; gap: 10px; margin-top: 12px; }
    .btn-csv { width: auto; background: #059669; padding: 9px 16px; font-size: 0.9rem; }
    .btn-csv:hover { background: #047857; }
    .btn-clear { width: auto; background: #475569; padding: 9px 16px; font-size: 0.9rem; }
    .btn-clear:hover { background: #334155; }
    .counter { font-size: 0.85rem; color: #94a3b8; }
    .status { text-align: center; font-size: 0.85rem; color: #34d399; margin-top: 8px; min-height: 18px; }
    .legend { display: flex; justify-content: center; gap: 20px; font-size: 0.85rem; margin-bottom: 8px; }
    .dot-vp { display: inline-block; width: 12px; height: 3px; background: #f87171; vertical-align: middle; margin-right: 5px; }
    .dot-sp { display: inline-block; width: 12px; height: 3px; background: #38bdf8; vertical-align: middle; margin-right: 5px; }
  </style>
</head>
<body>
  <div class="container">
    <h1>Monitor y Control PID del Horno (ESP32)</h1>
    
    <div class="grid">
      <div class="card"><span>Temperatura Proceso (VP)</span><strong class="vp" id="vp">-- °C</strong></div>
      <div class="card"><span>Setpoint (SP)</span><strong class="sp" id="sp">-- °C</strong></div>
      <div class="card"><span>Error (SP - VP)</span><strong class="err" id="err">-- °C</strong></div>
      <div class="card"><span>Salida Control (Dimmer)</span><strong class="out" id="out">-- %</strong></div>
    </div>

    <div class="panel">
      <div class="legend">
        <div><span class="dot-vp"></span>Temperatura (VP)</div>
        <div><span class="dot-sp"></span>Setpoint (SP)</div>
      </div>
      <canvas id="chart" width="820" height="280"></canvas>
      
      <div class="actions-bar">
        <span class="counter" id="contador">Muestras registradas: 0</span>
        <div style="display: flex; gap: 8px;">
          <button type="button" class="btn-clear" onclick="reiniciarDatos()">Reiniciar Gráfica</button>
          <button type="button" class="btn-csv" onclick="descargarCSV()">Descargar Excel (CSV)</button>
        </div>
      </div>
    </div>

    <div class="panel">
      <form class="form-grid" onsubmit="enviarParametros(event)">
        <div><label>Setpoint (°C)</label><input type="number" step="0.1" min="0" max="80" id="in_sp" required></div>
        <div><label>Kp (Proporcional)</label><input type="number" step="0.01" min="0" id="in_kp" required></div>
        <div><label>Ki (Integral)</label><input type="number" step="0.01" min="0" id="in_ki" required></div>
        <div><label>Kd (Derivativo)</label><input type="number" step="0.01" min="0" id="in_kd" required></div>
        <div><button type="submit">Actualizar PID</button></div>
      </form>
      <div class="status" id="msg"></div>
    </div>
  </div>

  <script>
    const maxPuntosGrafica = 90;
    let histVP = [];
    let histSP = [];
    let registroCompleto = [];
    let cargadoInicial = false;

    function dibujarGrafica() {
      const canvas = document.getElementById('chart');
      const ctx = canvas.getContext('2d');
      const w = canvas.width;
      const h = canvas.height;
      const padL = 42, padR = 15, padT = 15, padB = 25;
      const plotW = w - padL - padR;
      const plotH = h - padT - padB;

      ctx.clearRect(0, 0, w, h);
      if (histVP.length === 0) return;

      const todos = histVP.concat(histSP);
      let minVal = Math.floor(Math.min(...todos) - 2);
      let maxVal = Math.ceil(Math.max(...todos) + 2);
      if (maxVal - minVal < 5) { minVal -= 2; maxVal += 3; }

      ctx.strokeStyle = '#262d3d';
      ctx.fillStyle = '#94a3b8';
      ctx.font = '12px Arial';
      ctx.lineWidth = 1;
      for (let i = 0; i <= 5; i++) {
        let y = padT + (plotH * i / 5);
        let val = maxVal - ((maxVal - minVal) * i / 5);
        ctx.beginPath(); ctx.moveTo(padL, y); ctx.lineTo(w - padR, y); ctx.stroke();
        ctx.fillText(val.toFixed(1) + '°', 4, y + 4);
      }

      const mapX = (idx) => padL + (idx / Math.max(1, maxPuntosGrafica - 1)) * plotW;
      const mapY = (val) => padT + plotH - ((val - minVal) / (maxVal - minVal)) * plotH;

      // Línea Setpoint (SP)
      ctx.strokeStyle = '#38bdf8';
      ctx.lineWidth = 2;
      ctx.setLineDash([6, 4]);
      ctx.beginPath();
      histSP.forEach((v, i) => {
        if (i === 0) ctx.moveTo(mapX(i), mapY(v));
        else ctx.lineTo(mapX(i), mapY(v));
      });
      ctx.stroke();
      ctx.setLineDash([]);

      // Línea Temperatura Proceso (VP)
      ctx.strokeStyle = '#f87171';
      ctx.lineWidth = 2.5;
      ctx.beginPath();
      histVP.forEach((v, i) => {
        if (i === 0) ctx.moveTo(mapX(i), mapY(v));
        else ctx.lineTo(mapX(i), mapY(v));
      });
      ctx.stroke();
    }

    async function obtenerDatos() {
      try {
        const res = await fetch('/data');
        const d = await res.json();

        document.getElementById('vp').innerText = d.vp.toFixed(1) + ' °C';
        document.getElementById('sp').innerText = d.sp.toFixed(1) + ' °C';
        document.getElementById('err').innerText = d.err.toFixed(1) + ' °C';
        document.getElementById('out').innerText = d.out.toFixed(0) + ' %';

        if (!cargadoInicial) {
          document.getElementById('in_sp').value = d.sp;
          document.getElementById('in_kp').value = d.kp;
          document.getElementById('in_ki').value = d.ki;
          document.getElementById('in_kd').value = d.kd;
          cargadoInicial = true;
        }

        // Guardar en el arreglo para la gráfica en vivo (últimos 90s)
        histVP.push(d.vp);
        histSP.push(d.sp);
        if (histVP.length > maxPuntosGrafica) { histVP.shift(); histSP.shift(); }

        // Guardar en el historial completo para exportar a Excel (CSV)
        const ahora = new Date();
        registroCompleto.push({
          seg: registroCompleto.length,
          hora: ahora.toLocaleTimeString(),
          vp: d.vp,
          sp: d.sp,
          err: d.err,
          out: d.out,
          kp: d.kp,
          ki: d.ki,
          kd: d.kd
        });
        document.getElementById('contador').innerText = 'Muestras registradas: ' + registroCompleto.length;

        dibujarGrafica();
      } catch (e) {
        console.log('Esperando conexión...');
      }
    }

    function descargarCSV() {
      if (registroCompleto.length === 0) {
        alert('Aún no hay datos registrados para descargar.');
        return;
      }

      // BOM UTF-8 (\uFEFF) para que Excel reconozca acentos y grados (°C) correctamente
      let csv = '\uFEFFTiempo (s),Hora,Temperatura VP (°C),Setpoint SP (°C),Error (°C),Salida Control (%),Kp,Ki,Kd\n';
      
      registroCompleto.forEach(fila => {
        csv += `${fila.seg},${fila.hora},${fila.vp.toFixed(2)},${fila.sp.toFixed(2)},${fila.err.toFixed(2)},${fila.out.toFixed(1)},${fila.kp},${fila.ki},${fila.kd}\n`;
      });

      const blob = new Blob([csv], { type: 'text/csv;charset=utf-8;' });
      const url = URL.createObjectURL(blob);
      const enlace = document.createElement('a');
      enlace.href = url;
      enlace.download = 'datos_horno_pid.csv';
      document.body.appendChild(enlace);
      enlace.click();
      document.body.removeChild(enlace);
      URL.revokeObjectURL(url);
    }

    function reiniciarDatos() {
      histVP = [];
      histSP = [];
      registroCompleto = [];
      document.getElementById('contador').innerText = 'Muestras registradas: 0';
      dibujarGrafica();
    }

    async function enviarParametros(e) {
      e.preventDefault();
      const sp = document.getElementById('in_sp').value;
      const kp = document.getElementById('in_kp').value;
      const ki = document.getElementById('in_ki').value;
      const kd = document.getElementById('in_kd').value;

      const res = await fetch(`/set?sp=${sp}&kp=${kp}&ki=${ki}&kd=${kd}`);
      if (res.ok) {
        const msg = document.getElementById('msg');
        msg.innerText = 'Parámetros actualizados correctamente en el ESP32';
        setTimeout(() => msg.innerText = '', 3000);
      }
    }

    setInterval(obtenerDatos, 1000);
    obtenerDatos();
  </script>
</body>
</html>
)rawliteral";

// ==========================================
// 5. SETUP
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n--- Iniciando Sistema PID del Horno ---");

  // Inicializar Sensor DS18B20
  sensors.begin();
  sensors.requestTemperatures();
  float lecturaInicial = sensors.getTempCByIndex(0);
  if (lecturaInicial != DEVICE_DISCONNECTED_C) {
    tempActual = lecturaInicial;
    tempAnterior = lecturaInicial;
    primeraLectura = false;
  }

  // Inicializar Servomotor
  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2400);
  myServo.write(THETA_MIN);

  // Configurar Actuadores y LEDs
  pinMode(RELAY_PELTIER, OUTPUT);
  pinMode(RELAY_VENT1, OUTPUT);
  pinMode(RELAY_VENT2, OUTPUT);
  pinMode(RELAY_VENT3, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(LED_AZUL, OUTPUT);

  // Peltier y ventiladores encendidos permanentemente (LOW)
  digitalWrite(RELAY_PELTIER, LOW); 
  digitalWrite(RELAY_VENT1, LOW);   
  digitalWrite(RELAY_VENT2, LOW);   
  digitalWrite(RELAY_VENT3, LOW);   
  digitalWrite(LED_ROJO, LOW);
  digitalWrite(LED_AZUL, HIGH);

  // Conexión Wi-Fi
  Serial.print("Conectando a WiFi: ");
  Serial.println(ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n==========================================");
  Serial.println("¡WiFi Conectado con éxito!");
  Serial.print("Abre esta dirección en tu navegador: http://");
  Serial.println(WiFi.localIP());
  Serial.println("==========================================\n");

  configurarServidorWeb();
}

// ==========================================
// 6. LOOP PRINCIPAL
// ==========================================
void loop() {
  // Atender peticiones de la página web
  server.handleClient();

  // Mantener Peltier y ventiladores encendidos continuamente
  digitalWrite(RELAY_PELTIER, HIGH);
  digitalWrite(RELAY_VENT1, LOW);
  digitalWrite(RELAY_VENT2, HIGH); 
  digitalWrite(RELAY_VENT3, LOW); 

  // Algoritmo PID Discreto (Ts = 1.0 segundo)
  unsigned long tiempoActual = millis();
  if (tiempoActual - tiempoAnteriorPID >= intervaloPID) {
    float Ts = (tiempoActual - tiempoAnteriorPID) / 1000.0;
    tiempoAnteriorPID = tiempoActual; 

    sensors.requestTemperatures(); 
    float lectura = sensors.getTempCByIndex(0);

    if (lectura != DEVICE_DISCONNECTED_C) {
      tempActual = lectura;
      if (primeraLectura) {
        tempAnterior = tempActual;
        primeraLectura = false;
      }
    }

    // 1. Error
    error = T_ref - tempActual;

    // 2. Proporcional
    float P = Kp * error;

    // 3. Derivativa sobre la temperatura medida
    float D = -Kd * (tempActual - tempAnterior) / Ts;

    // 4. Integral con Anti-Windup condicional
    bool saturadoArriba = (salidaPID >= 100.0 && error > 0);
    bool saturadoAbajo  = (salidaPID <= 0.0 && error < 0);
    if (!saturadoArriba && !saturadoAbajo) {
      integral += error * Ts;
    }
    float I = Ki * integral;

    // 5. Suma y Saturación (0% a 100%)
    float u = P + I + D;
    if (u > 100.0) u = 100.0;
    else if (u < 0.0) u = 0.0;

    salidaPID = u;
    tempAnterior = tempActual;

    // 6. Mover Servomotor
    int servoAngle = map((int)salidaPID, 0, 100, THETA_MIN, THETA_MAX);
    servoAngle = constrain(servoAngle, THETA_MIN, THETA_MAX);
    myServo.write(servoAngle);

    // 7. LED indicador de calentamiento
    digitalWrite(LED_ROJO, (salidaPID > 2.0) ? HIGH : LOW);
  }
}

// ==========================================
// 7. RUTAS DEL SERVIDOR WEB
// ==========================================
void configurarServidorWeb() {
  // Entrega la página web
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", index_html);
  });

  // Entrega los datos en tiempo real (JSON)
  server.on("/data", HTTP_GET, []() {
    String json = "{";
    json += "\"vp\":" + String(tempActual, 2) + ",";
    json += "\"sp\":" + String(T_ref, 2) + ",";
    json += "\"err\":" + String(error, 2) + ",";
    json += "\"out\":" + String(salidaPID, 1) + ",";
    json += "\"kp\":" + String(Kp, 2) + ",";
    json += "\"ki\":" + String(Ki, 2) + ",";
    json += "\"kd\":" + String(Kd, 2);
    json += "}";
    server.send(200, "application/json", json);
  });

  // Recibe los parámetros desde la web
  server.on("/set", HTTP_GET, []() {
    if (server.hasArg("sp")) {
      float nuevoSP = server.arg("sp").toFloat();
      if (nuevoSP >= 0 && nuevoSP <= 80) T_ref = nuevoSP;
    }
    if (server.hasArg("kp")) Kp = server.arg("kp").toFloat();
    if (server.hasArg("ki")) {
      float nuevoKi = server.arg("ki").toFloat();
      if (nuevoKi != Ki) integral = 0.0;
      Ki = nuevoKi;
    }
    if (server.hasArg("kd")) Kd = server.arg("kd").toFloat();

    server.send(200, "text/plain", "OK");
  });

  server.begin();
}