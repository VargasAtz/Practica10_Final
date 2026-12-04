# 🌐 Controlador PID de Temperatura con ESP32, Servidor Web (HMI) y Servomotor

---

## 📋 Descripción

En esta práctica se desarrolla un sistema embebido IoT de **control PID (Proporcional–Integral–Derivativo)** de temperatura en lazo cerrado basado en **ESP32**, evolucionando la interfaz física local hacia un **Servidor Web embebido (HMI)** con monitoreo gráfico en tiempo real y exportación de datos.

El microcontrolador se conecta a una red **Wi-Fi (2.4 GHz)** y aloja una interfaz web interactiva (`HTML5`, `CSS3`, `JavaScript` + `<canvas>`) mediante la librería `WebServer`. Desde cualquier navegador web en la red local, el usuario puede supervisar en vivo la temperatura del proceso (`VP`), el punto de referencia (`SP`), el error instantáneo (`SP - VP`) y el porcentaje de potencia entregado al *dimmer* accionado por el **servomotor** (`20°` a `180°`), así como sintonizar las ganancias `Kp`, `Ki` y `Kd`, visualizar la curva de respuesta en tiempo real y descargar el historial completo en formato **CSV compatible con Excel**.

La práctica integra:
- 🌡️ Adquisición digital de temperatura mediante sensor **DS18B20** (*OneWire* en `GPIO 25`).
- 📐 Algoritmo **PID discreto** ($T_s \approx 1.0\text{ s}$) con derivada sobre la variable medida (*Derivative on Measurement*) y *anti-windup* condicional.
- ⚙️ Actuación proporcional mediante **Servomotor** (`PWM` a `50 Hz`, rango `20°`–`180°` en `GPIO 26`) acoplado a un *dimmer* de potencia.
- 🌐 **Servidor Web embebido** (`HTTP` puerto `80`) con API REST (`/data` en JSON y `/set` por parámetros GET).
- 📊 Gráfica dinámica en `<canvas>` HTML5 (ventana deslizante de 90 muestras) y descarga directa de registros en `.csv` con codificación UTF-8 BOM.
- 🔌 Control de etapa de ventilación y enfriamiento mediante **4 módulos de relevadores** (*Active-Low*) y **2 LEDs indicadores**.
- 🧪 Simulación hardware mediante **Wokwi**.

---

## 🎯 Objetivo

Implementar un controlador PID de temperatura con interfaz web (SCADA/HMI ligero) en un **ESP32**, sustituyendo los periféricos locales (Keypad 4×4 y LCD I2C) por un servidor web embebido capaz de graficar la respuesta transitoria del sistema, sintonizar parámetros en línea y exportar bitácoras experimentales en formato CSV.

Al finalizar la práctica, el estudiante será capaz de:
1. Configurar el **ESP32** en modo estación (`WIFI_STA`) y desplegar un servidor HTTP (`WebServer`) con páginas almacenadas en memoria flash (`PROGMEM`).
2. Desarrollar endpoints REST (`/data` y `/set`) para intercambiar telemetría en formato **JSON** y recibir consignas de control de forma asíncrona mediante `fetch()` en JavaScript.
3. Implementar un **controlador PID discreto** con protección *anti-windup* y derivada sobre la medición para gobernar un servomotor (`20°`–`180°`).
4. Registrar y exportar series temporales de un lazo de control hacia archivos **CSV** para su posterior análisis en hojas de cálculo o MATLAB/Python.

---

## 🧰 Material requerido

### Hardware

| Componente | Especificación | Cantidad |
| :--- | :--- | :---: |
| **ESP32 DevKit** | Módulo ESP32-WROOM-32 (38 pines) con conectividad Wi-Fi 2.4 GHz | 1 |
| **Sensor de Temperatura** | DS18B20 digital (Protocolo OneWire) | 1 |
| **Resistencia Pull-Up** | 4.7 kΩ (4700 Ω) para línea de datos `DQ` del DS18B20 | 1 |
| **Servomotor** | Estándar / Micro servo SG90 / MG996R (`50 Hz`, `500–2400 µs`) | 1 |
| **Módulos de Relevador** | 1 canal / banco de 4 canales (5 V, disparo *Active-Low*) | 4 |
| **Actuadores Térmicos / Aire** | 1 Celda Peltier (12 V) + 3 Ventiladores (1 disipador + 2 internos) | 4 |
| **LEDs Indicadores** | 1 LED Rojo (`OUT > 2%`) y 1 LED Azul (Indicador de enfriamiento) | 2 |
| **Resistencias Limitadoras** | 1 kΩ (1000 Ω) para protección de los LEDs | 2 |
| **Protoboard** | Tablero de pruebas | 2 |
| **Cables Dupont** | Macho-Macho / Macho-Hembra | Varios |

---

## 🔌 Diagrama de conexión

Al delegar la interfaz de usuario al navegador web vía Wi-Fi, se liberan los pines anteriormente ocupados por el teclado matricial y la pantalla LCD I2C, simplificando el cableado físico:

### 🌡️ Sensor DS18B20 y ⚙️ Servomotor

| Componente | Pin | Conexión ESP32 | Observación |
| :--- | :---: | :---: | :--- |
| **DS18B20** | `VCC` | **3.3 V** | Alimentación del sensor |
| **DS18B20** | `DQ` | **GPIO 25** | Bus OneWire con resistencia *pull-up* de **4.7 kΩ** a 3.3 V |
| **DS18B20** | `GND` | **GND** | Tierra común |
| **Servomotor** | `PWM` | **GPIO 26** | Señal PWM `50 Hz` (`20°` = 0% potencia, `180°` = 100% potencia) |
| **Servomotor** | `V+` | **5 V** | Alimentación positiva |
| **Servomotor** | `GND` | **GND** | Referencia de tierra |

### 🔌 Banco de Relevadores y 💡 LEDs Indicadores

| Componente / Módulo | Pin ESP32 | Carga / Señal | Estado en `loop()` |
| :--- | :---: | :--- | :--- |
| **Relé 2 (`RELAY_PELTIER`)** | **GPIO 27** | Celda Peltier | `HIGH` (Apagada en ciclo de calentamiento) |
| **Relé 3 (`RELAY_VENT1`)** | **GPIO 14** | Ventilador Disipador Peltier | `LOW` (Encendido continuo) |
| **Relé 4 (`RELAY_VENT2`)** | **GPIO 12** | Ventilador Interno 1 | `HIGH` (Apagado en ciclo de calentamiento) |
| **Relé 5 (`RELAY_VENT3`)** | **GPIO 13** | Ventilador Interno 2 | `LOW` (Encendido continuo) |
| **LED_ROJO** | **GPIO 16** | LED Rojo + R **1 kΩ** a GND | `HIGH` cuando `salidaPID > 2.0%` |
| **LED_AZUL** | **GPIO 17** | LED Azul + R **1 kΩ** a GND | `HIGH` (Estado operativo) |

---

## 🔗 Conexión completa

```text
                                      ESP32
                             ┌─────────────────────┐
                             │                     │
  DS18B20 DQ ───[4.7kΩ]─────►┤ GPIO 25             │
                             │             Wi-Fi   ├───────► Servidor Web HTTP (:80)
  LED Rojo (OUT>2%) ◄─[1kΩ]──┤ GPIO 16   (2.4 GHz) │         (Gráfica + CSV + PID)
  LED Azul (Oper)   ◄─[1kΩ]──┤ GPIO 17             │
                             │                     │
  Servomotor (PWM) ◄─────────┤ GPIO 26             │
  Relé Peltier ◄─────────────┤ GPIO 27             │
  Relé Vent Disipador ◄──────┤ GPIO 14             │
  Relé Vent Interno 1 ◄──────┤ GPIO 12             │
  Relé Vent Interno 2 ◄──────┤ GPIO 13             │
                             │                     │
  3.3V (Sensor) ◄────────────┤ 3V3             GND ├───────► Tierra Común
                             └─────────────────────┘
```

---

## 📚 Librerías

### PlatformIO (`platformio.ini`)

Las librerías `WiFi.h` y `WebServer.h` forman parte nativa del *core* de Arduino para ESP32, por lo que solo se declaran las dependencias externas de sensores y actuadores:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    paulstoffregen/OneWire
    milesburton/DallasTemperature
    madhephaestus/ESP32Servo
```

---

## 💻 Código

Archivo: `src/main.cpp`

> **Nota:** Antes de compilar y cargar el programa, actualice las constantes `ssid` y `password` con los datos de su red Wi-Fi de **2.4 GHz**.

```cpp
#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <WebServer.h>

// ==========================================
// 1. CREDENCIALES DE TU RED WI-FI (2.4 GHz)
// ==========================================
const char* ssid = "TU_RED_WIFI";
const char* password = "TU_PASSWORD_WIFI";

WebServer server(80);

// === PROTOTIPOS DE FUNCIONES ===
void configurarServidorWeb();

const int ONE_WIRE_BUS = 25; 
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Servomotor para el Dimmer 
const int SERVO_PIN = 26;
Servo myServo;
const int THETA_MIN = 20;  // 0% de potencia del foco
const int THETA_MAX = 180; // 100% de potencia del foco

// Actuadores 
const int RELAY_PELTIER = 27; // Celda Peltier
const int RELAY_VENT1 = 14;   // Ventilador Disipador Peltier
const int RELAY_VENT2 = 12;   // Ventilador Interno 1 
const int RELAY_VENT3 = 13;   // Ventilador Interno 2 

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

  // Estado inicial de actuadores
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

  digitalWrite(RELAY_PELTIER, HIGH);
  digitalWrite(RELAY_VENT1, LOW);
  digitalWrite(RELAY_VENT2, HIGH); 
  digitalWrite(RELAY_VENT3, LOW); 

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

  // Entrega los datos en tiempo real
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
```

---

## 🖥️ Resultado esperado

### 1. Monitor Serial (Arranque y Dirección IP)

Al energizar el ESP32 y establecer enlace con el punto de acceso Wi-Fi, el Monitor Serial (`115200 baudios`) muestra la dirección IP asignada por DHCP:

```text
--- Iniciando Sistema PID del Horno ---
Conectando a WiFi: TU_RED_WIFI
.....
==========================================
¡WiFi Conectado con éxito!
Abre esta dirección en tu navegador: [http://192.168.1.105](http://192.168.1.105)
==========================================
```

### 2. Interfaz Web Embebida (`http://<IP_ESP32>/`)

Al ingresar la IP en un navegador (PC o teléfono móvil conectado a la misma red), se despliega el panel de supervisión y control compuesto por:
- **Tarjetas de Telemetría (actualización cada `1 s`):** `Temperatura Proceso (VP)`, `Setpoint (SP)`, `Error (SP - VP)` y `Salida Control (Dimmer %)`.
- **Gráfica en Tiempo Real (`<canvas>`):** Traza continuamente `VP` (línea roja continua) frente a `SP` (línea azul discontinua) con autoescalado vertical.
- **Gestión de Bitácora:** Botón **`Reiniciar Gráfica`** para limpiar el historial en memoria del navegador y botón **`Descargar Excel (CSV)`** que genera el archivo `datos_horno_pid.csv`.
- **Panel de Sintonización PID:** Formulario para modificar `Setpoint` (`0–80 °C`), `Kp`, `Ki` y `Kd` en caliente.

### 3. Endpoints HTTP del Servidor

| Ruta | Método | Descripción | Formato de Respuesta / Parámetros |
| :--- | :---: | :--- | :--- |
| `/` | `GET` | Sirve la interfaz gráfica HTML/CSS/JS desde `PROGMEM` | `text/html` |
| `/data` | `GET` | Devuelve el estado instantáneo del lazo PID | `application/json` (`vp`, `sp`, `err`, `out`, `kp`, `ki`, `kd`) |
| `/set` | `GET` | Actualiza consignas y ganancias en el microcontrolador | Query params: `?sp=35&kp=20&ki=1&kd=5` → `text/plain` (`OK`) |

---

## 🧪 Simulación en Wokwi

La práctica puede simularse utilizando los siguientes componentes en Wokwi (para simular Wi-Fi en Wokwi, configure `"ssid": "Wokwi-GUEST"` y `"password": ""`):
- `board-esp32-devkit-c-v4`
- `wokwi-servo`
- `wokwi-ds18b20`
- `wokwi-relay-module` (x4)
- `wokwi-led` (x2: rojo y azul)
- `wokwi-resistor` (x3: 4700 Ω para DS18B20, 1000 Ω x2 para LEDs)
- `wokwi-breadboard` (x2)

### Estructura de archivos recomendada

```text
controlador-pid-web-esp32/
│
├── include/
├── lib/
├── src/
│   └── main.cpp
├── diagram.json
├── platformio.ini
└── README.md
```

### Archivo `diagram.json` (Wokwi)

```json
{
  "version": 1,
  "author": "Uri Shaked",
  "editor": "wokwi",
  "parts": [
    {
      "type": "wokwi-breadboard",
      "id": "bb1",
      "top": -145.8,
      "left": -53.2,
      "rotate": 270,
      "attrs": {}
    },
    {
      "type": "wokwi-breadboard",
      "id": "bb2",
      "top": -145.8,
      "left": -254.8,
      "rotate": 270,
      "attrs": {}
    },
    { "type": "board-esp32-devkit-c-v4", "id": "esp", "top": 57.6, "left": 120.04, "attrs": {} },
    {
      "type": "wokwi-resistor",
      "id": "r1",
      "top": -24.85,
      "left": 38.4,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r2",
      "top": -44.05,
      "left": 38.4,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay2",
      "top": 447.8,
      "left": -83.6,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay3",
      "top": 447.8,
      "left": -150.8,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay4",
      "top": 447.8,
      "left": -218,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay5",
      "top": 447.8,
      "left": -285.2,
      "rotate": 90,
      "attrs": {}
    },
    { "type": "wokwi-gnd", "id": "gnd2", "top": 0, "left": -135, "attrs": {} },
    {
      "type": "wokwi-ds18b20",
      "id": "temp1",
      "top": 162.07,
      "left": 455.28,
      "attrs": { "temperature": "82.8" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r3",
      "top": 157.55,
      "left": 38.4,
      "attrs": { "value": "4700" }
    },
    {
      "type": "wokwi-led",
      "id": "led1",
      "top": -90,
      "left": -101.4,
      "attrs": { "color": "red", "flip": "" }
    },
    {
      "type": "wokwi-led",
      "id": "led2",
      "top": -42,
      "left": -91.8,
      "attrs": { "color": "blue", "flip": "" }
    },
    { "type": "wokwi-servo", "id": "servo1", "top": 526, "left": 172.8, "attrs": {} }
  ],
  "connections": [
    [ "esp:TX", "$serialMonitor:RX", "", [] ],
    [ "esp:RX", "$serialMonitor:TX", "", [] ],
    [ "esp:5V", "bb2:tp.1", "red", [ "h-143.85" ] ],
    [ "relay2:VCC", "bb2:tp.4", "red", [ "v-105.6", "h-67.2", "v-96", "h9.6" ] ],
    [ "relay2:GND", "bb2:tn.5", "black", [ "v-96", "h-66.8", "v-115.2" ] ],
    [ "relay3:VCC", "bb2:tp.6", "red", [ "v-86.4", "h-19.2", "v-134.4" ] ],
    [ "relay3:GND", "bb2:tn.7", "black", [ "v-76.8", "h-18.8", "v-163.2" ] ],
    [ "relay4:VCC", "bb2:tp.8", "red", [ "v0" ] ],
    [ "relay4:GND", "bb2:tn.9", "black", [ "v-259.2", "h0.4" ] ],
    [ "relay5:VCC", "bb2:tp.10", "red", [ "v0" ] ],
    [ "relay5:GND", "bb2:tn.11", "black", [ "v-288", "h0.4" ] ],
    [ "relay2:IN", "bb2:9b.h", "blue", [ "v-86.4", "h134.6" ] ],
    [ "relay3:IN", "bb2:8b.g", "green", [ "v-67.2", "h192.2", "v-9.6" ] ],
    [ "relay4:IN", "bb2:7b.f", "gold", [ "v-57.6", "h230.6", "v-153.6" ] ],
    [ "relay5:IN", "bb2:5b.f", "orange", [ "v-48", "h307.4" ] ],
    [ "esp:GND.1", "bb2:tn.1", "black", [ "h-124.65", "v28.8" ] ],
    [ "led2:A", "bb2:30t.a", "green", [ "v0", "h28.4", "v-19.2" ] ],
    [ "led1:A", "bb2:32t.b", "green", [ "v9.6", "h28.4" ] ],
    [ "led1:C", "gnd2:GND", "green", [ "v0", "h-38.4" ] ],
    [ "led2:C", "gnd2:GND", "green", [ "v0" ] ],
    [ "esp:3V3", "bb1:bp.17", "red", [ "h-9.45", "v-29.6" ] ],
    [ "esp:GND.3", "bb1:bn.10", "black", [ "h0" ] ],
    [ "temp1:GND", "bb1:bn.2", "black", [ "v0" ] ],
    [ "temp1:VCC", "bb1:bp.1", "red", [ "v38.4", "h-124.8" ] ],
    [ "temp1:DQ", "bb2:11b.h", "orange", [ "v-163.2", "h-19.2" ] ],
    [ "r3:1", "bb1:bp.19", "red", [ "v0" ] ],
    [ "bb2:30b.j", "bb1:8t.b", "green", [ "h0" ] ],
    [ "bb2:32b.j", "bb1:9t.c", "green", [ "h0" ] ],
    [ "bb2:10b.i", "servo1:PWM", "violet", [ "h0", "v422.4" ] ],
    [
      "servo1:V+",
      "bb2:tp.2",
      "red",
      [ "h-67.2", "v-211.1", "h-76.8", "v-86.4", "h-67.2", "v-67.2" ]
    ],
    [
      "bb2:tn.3",
      "servo1:GND",
      "black",
      [ "h-48.1", "v77.6", "h76.8", "v86.4", "h76.8", "v192" ]
    ],
    [ "r1:1", "bb2:30t.c", "", [ "$bb" ] ],
    [ "r1:2", "bb2:30b.g", "", [ "$bb" ] ],
    [ "r2:1", "bb2:32t.c", "", [ "$bb" ] ],
    [ "r2:2", "bb2:32b.g", "", [ "$bb" ] ],
    [ "r3:1", "bb2:11t.c", "", [ "$bb" ] ],
    [ "r3:2", "bb2:11b.g", "", [ "$bb" ] ]
  ],
  "dependencies": {}
}
```

---

## ⚠️ Problemas frecuentes

| Problema | Causa probable | Posible solución |
| :--- | :--- | :--- |
| **El ESP32 se queda imprimiendo puntos `....` y no conecta** | Red Wi-Fi de 5 GHz o credenciales incorrectas | El ESP32 únicamente soporta bandas **Wi-Fi de 2.4 GHz** (o *hotspot* móvil configurado en 2.4 GHz). |
| **El navegador no carga la página al escribir la IP** | Dispositivo cliente en otra subred o uso de `https://` | Verificar que la PC/celular esté en la misma red Wi-Fi y escribir explícitamente `http://<IP_ESP32>`. |
| **Picos de consumo al mover el servomotor junto con Wi-Fi** | El radio Wi-Fi del ESP32 demanda picos de corriente de hasta `300–400 mA` | Alimentar el servomotor y los relevadores con una fuente externa de **5 V** con tierra común (`GND`) para evitar reinicios por *brownout*. |
| **El archivo CSV muestra símbolos extraños en acentos o `°C` en Excel** | Codificación sin marca de orden de bytes (BOM) | El código ya incluye el prefijo `\uFEFF` (UTF-8 BOM) para que Microsoft Excel abra el archivo con codificación correcta automáticamente. |
| **Se pierden los datos históricos al recargar la página** | El arreglo `registroCompleto` reside en la memoria RAM del navegador | Descargar el archivo `.csv` antes de refrescar la pestaña o cerrar el navegador. |

---

## 🧠 Conceptos aprendidos

### 1. Arquitectura Cliente–Servidor Embebida (REST + JSON)
El ESP32 opera como un servidor HTTP ligero almacenando el documento completo en la memoria flash (`PROGMEM`) para conservar la memoria RAM dinámica. El cliente web consulta periódicamente el recurso `/data` mediante `fetch()` asíncrono cada `1000 ms`, desacoplando la renderización gráfica (`<canvas>`) del lazo de tiempo real del controlador PID.

### 2. Control PID Discreto con Actuación sobre Dimmer
En cada instante de muestreo $k$ con periodo $T_s = 1.0\text{ s}$, el controlador evalúa:

$$u[k] = K_p e[k] + K_i \sum_{j=0}^{k} e[j]\,T_s - K_d \frac{T[k] - T[k-1]}{T_s}$$

La salida saturada $u[k] \in [0\%, 100\%]$ se transforma en un desplazamiento angular $\theta \in [20^\circ, 180^\circ]$ del servomotor acoplado mecánicamente al potenciómetro de un *dimmer* AC, modulando de forma continua la potencia térmica entregada al horno.

---

## 📊 Flujo del programa

```text
               INICIO
                 │
                 ▼
  Inicializar Serial, DS18B20 (GPIO 25) y Servo (20°)
                 │
                 ▼
  Configurar Salidas (4 Relés y 2 LEDs)
                 │
                 ▼
  Conectar a Wi-Fi (WIFI_STA) e Iniciar WebServer (:80)
                 │
                 ▼
  ┌──────► Atender Peticiones HTTP (server.handleClient())
  │              │  ├── GET /     ──► Enviar Interfaz HTML (PROGMEM)
  │              │  ├── GET /data ──► Enviar JSON (vp, sp, err, out, Kp, Ki, Kd)
  │              │  └── GET /set  ──► Actualizar T_ref, Kp, Ki, Kd
  │              │
  │              ▼
  │     ¿Pasaron 1000 ms (millis)? ── NO ──┐
  │              │                         │
  │             SÍ                         │
  │              │                         │
  │              ▼                         │
  │    Calcular Ts y Leer DS18B20          │
  │              │                         │
  │              ▼                         │
  │    Calcular P, I (Anti-Windup) y D     │
  │    Saturar u = P + I + D en [0..100%]  │
  │              │                         │
  │              ▼                         │
  │    Mapear y Mover Servo (20° a 180°)   │
  │    Actualizar LED Rojo (OUT > 2.0%)    │
  │              │                         │
  └──────────────┴─────────────────────────┘
```

---

## 📝 Actividad para el estudiante

Modifique el programa y la interfaz web para ampliar las capacidades de análisis, seguridad y conectividad del sistema:

### Nivel 1 — Básico
1. Agregar en la tarjeta de salida web el **ángulo actual del servomotor** (`20°` a `180°`) enviándolo dentro del objeto JSON del endpoint `/data`.
2. Incluir un **botón de Paro / Modo Manual** en la página web que permita fijar directamente el porcentaje de apertura del *dimmer* (`0%–100%`) para realizar pruebas de respuesta al escalón (*Step Test*) en lazo abierto y obtener la curva de reacción del horno.

### Nivel 2 — Intermedio
1. Implementar **WiFiManager** o un modo **Access Point (`WIFI_AP`)** de respaldo para que el ESP32 genere su propia red Wi-Fi (`Horno_PID_ESP32`) en caso de no encontrar el router configurado.
2. Guardar las constantes sintonizadas (`T_ref`, `Kp`, `Ki`, `Kd`) en memoria no volátil utilizando `Preferences.h` para mantener la configuración tras reiniciar el microcontrolador.

### Nivel 3 — Integración
1. Ampliar la gráfica `<canvas>` de la interfaz web para superponer una tercera curva con la **señal de control (`OUT %`)** en un eje secundario, permitiendo observar visualmente cuándo el controlador entra en saturación o cuándo actúa el término derivativo.
2. Activar automáticamente la **celda Peltier (`GPIO 27`)** y el ventilador interno (`GPIO 12`) desde el lazo PID cuando el error sea negativo ($T_{\text{actual}} > T_{\text{ref}} + 1.0\text{ }^\circ\text{C}$), convirtiendo el horno en un sistema térmico bidireccional frío/calor controlado vía web.

---

## 📈 Extensión: Sistemas SCADA embebidos y telemetría IoT

Con esta arquitectura que integra control PID en tiempo discreto, servidor web embebido, visualización gráfica en tiempo real y exportación de bitácoras CSV, el sistema representa un nodo IoT industrial listo para supervisión remota y análisis de procesos:

```text
  Navegador Web (PC / Móvil) ◄─── Wi-Fi HTTP/JSON ───► ESP32 (WebServer + PID) ──► Servo Dimmer ──► Horno
         │                                                      ▲                                      │
         └──► Exportación CSV (Excel / Análisis)                └────────── Sensor DS18B20 ◄───────────┘
```

---

## 📌 Competencias desarrolladas

- Desarrollo de **servidores web embebidos (`HTTP` / `REST` / `JSON`)** en microcontroladores ESP32.
- Diseño de interfaces HMI responsivas con visualización gráfica en tiempo real (`<canvas>`) y exportación de datos en **CSV**.
- Implementación de algoritmos de **Control PID discreto** con protección *anti-windup* y derivada sobre la medición.
- Modulación continua de potencia mediante **servomotores PWM** y adquisición digital de temperatura por **OneWire**.

---

## 👨‍💻 Autores

**Ángel de Jesús Alaniz Guerrero**  
**Astrid Atzin Vargas Torres**  
**Edgar Antonio Ramirez Torres**  

Sistemas Embebidos — ESP32  
Práctica orientada al desarrollo de sistemas embebidos, control automático e Internet de las Cosas (IoT) aplicado a procesos térmicos.
````[cite: 9]
