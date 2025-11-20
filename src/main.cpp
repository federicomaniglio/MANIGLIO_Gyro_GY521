#include <Arduino.h>
#include <Wire.h>
#include <MPU6050.h>
#include <WiFi.h>
#include <WebServer.h>
#include "credentials.h"


MPU6050 mpu(0x68);
WebServer server(80);

float angoloCorrente = 0.0;
unsigned long ultimoTempo = 0;

// Offset di calibrazione
float offsetZ = 0.0;
float deviazioneSigmaZ = 0.0;

void calibraGiroscopio() {
  Serial.println("\nCalibrazione in corso...");
  Serial.println("NON MUOVERE il sensore!");
  delay(2000);

  const int numLetture = 1000;
  long sommaZ = 0;
  long sommaQuadratiZ = 0;

  for (int i = 0; i < numLetture; i++) {
    int16_t gx, gy, gz;
    mpu.getRotation(&gx, &gy, &gz);
    sommaZ += gz;
    sommaQuadratiZ += (long)gz * gz;
    delay(5);
  }

  offsetZ = (float)sommaZ / numLetture;
  float varianza = ((float)sommaQuadratiZ / numLetture) - (offsetZ * offsetZ);
  deviazioneSigmaZ = sqrt(varianza);

  Serial.print("Offset calibrato: ");
  Serial.println(offsetZ);
  Serial.print("Deviazione standard (rumore): ");
  Serial.println(deviazioneSigmaZ);
  Serial.println("Calibrazione completata!\n");
}

// Pagina HTML con bussola grafica
void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Bussola Giroscopio MPU6050</title>
  <style>
    body {
      font-family: Arial, sans-serif;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      min-height: 100vh;
      margin: 0;
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      color: white;
    }
    h1 {
      margin: 20px 0;
      text-shadow: 2px 2px 4px rgba(0,0,0,0.3);
    }
    .container {
      background: rgba(255, 255, 255, 0.1);
      padding: 30px;
      border-radius: 20px;
      backdrop-filter: blur(10px);
      box-shadow: 0 8px 32px rgba(0,0,0,0.3);
    }
    canvas {
      background: white;
      border-radius: 50%;
      box-shadow: 0 4px 20px rgba(0,0,0,0.3);
    }
    .info {
      margin-top: 20px;
      font-size: 24px;
      font-weight: bold;
      text-align: center;
      text-shadow: 1px 1px 2px rgba(0,0,0,0.3);
    }
    .stats {
      margin-top: 15px;
      font-size: 14px;
      text-align: center;
      opacity: 0.9;
    }
    button {
      margin-top: 20px;
      padding: 12px 30px;
      font-size: 16px;
      background: #ff6b6b;
      color: white;
      border: none;
      border-radius: 25px;
      cursor: pointer;
      box-shadow: 0 4px 15px rgba(0,0,0,0.2);
      transition: all 0.3s;
    }
    button:hover {
      background: #ff5252;
      transform: translateY(-2px);
      box-shadow: 0 6px 20px rgba(0,0,0,0.3);
    }
    button:active {
      transform: translateY(0);
    }
  </style>
</head>
<body>
  <h1>🧭 Bussola Giroscopio MPU6050</h1>
  <div class="container">
    <canvas id="compass" width="400" height="400"></canvas>
    <div class="info">
      <div>Angolo: <span id="angle">0.00</span>°</div>
      <div class="stats">
        Velocità: <span id="velocity">0.00</span>°/s
      </div>
    </div>
    <button onclick="resetAngle()">🔄 Reset Angolo</button>
  </div>

  <script>
    const canvas = document.getElementById('compass');
    const ctx = canvas.getContext('2d');
    const centerX = canvas.width / 2;
    const centerY = canvas.height / 2;
    const radius = 180;

    function drawCompass(angle, velocity) {
      // Pulisci canvas
      ctx.clearRect(0, 0, canvas.width, canvas.height);

      // Cerchio esterno
      ctx.beginPath();
      ctx.arc(centerX, centerY, radius, 0, 2 * Math.PI);
      ctx.strokeStyle = '#667eea';
      ctx.lineWidth = 8;
      ctx.stroke();

      // Cerchio interno decorativo
      ctx.beginPath();
      ctx.arc(centerX, centerY, radius - 20, 0, 2 * Math.PI);
      ctx.strokeStyle = '#e0e0e0';
      ctx.lineWidth = 2;
      ctx.stroke();

      // Punti cardinali
      ctx.fillStyle = '#333';
      ctx.font = 'bold 24px Arial';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';

      const cardinals = [
        {text: 'N', angle: -90},
        {text: 'E', angle: 0},
        {text: 'S', angle: 90},
        {text: 'W', angle: 180}
      ];

      cardinals.forEach(card => {
        const rad = (card.angle) * Math.PI / 180;
        const x = centerX + Math.cos(rad) * (radius - 50);
        const y = centerY + Math.sin(rad) * (radius - 50);
        ctx.fillText(card.text, x, y);
      });

      // Tacche
      for (let i = 0; i < 360; i += 30) {
        const rad = (i - 90) * Math.PI / 180;
        const x1 = centerX + Math.cos(rad) * (radius - 15);
        const y1 = centerY + Math.sin(rad) * (radius - 15);
        const x2 = centerX + Math.cos(rad) * (radius - 30);
        const y2 = centerY + Math.sin(rad) * (radius - 30);

        ctx.beginPath();
        ctx.moveTo(x1, y1);
        ctx.lineTo(x2, y2);
        ctx.strokeStyle = '#999';
        ctx.lineWidth = 2;
        ctx.stroke();
      }

      // Freccia (ago)
      ctx.save();
      ctx.translate(centerX, centerY);
      ctx.rotate((angle - 90) * Math.PI / 180);

      // Freccia Nord (rossa)
      ctx.beginPath();
      ctx.moveTo(0, 0);
      ctx.lineTo(-12, 12);
      ctx.lineTo(0, -radius + 40);
      ctx.lineTo(12, 12);
      ctx.closePath();
      ctx.fillStyle = '#ff4444';
      ctx.fill();
      ctx.strokeStyle = '#cc0000';
      ctx.lineWidth = 2;
      ctx.stroke();

      // Freccia Sud (bianca)
      ctx.beginPath();
      ctx.moveTo(0, 0);
      ctx.lineTo(-8, -8);
      ctx.lineTo(0, radius - 60);
      ctx.lineTo(8, -8);
      ctx.closePath();
      ctx.fillStyle = '#ffffff';
      ctx.fill();
      ctx.strokeStyle = '#999';
      ctx.lineWidth = 2;
      ctx.stroke();

      ctx.restore();

      // Centro
      ctx.beginPath();
      ctx.arc(centerX, centerY, 10, 0, 2 * Math.PI);
      ctx.fillStyle = '#333';
      ctx.fill();
      ctx.strokeStyle = '#fff';
      ctx.lineWidth = 2;
      ctx.stroke();
    }

    function updateData() {
      fetch('/data')
        .then(response => response.json())
        .then(data => {
          document.getElementById('angle').textContent = data.angle.toFixed(2);
          document.getElementById('velocity').textContent = data.velocity.toFixed(2);
          drawCompass(data.angle, data.velocity);
        })
        .catch(error => console.error('Errore:', error));
    }

    function resetAngle() {
      fetch('/reset')
        .then(response => response.json())
        .then(data => {
          if(data.success) {
            alert('✅ Angolo resettato!');
          }
        })
        .catch(error => console.error('Errore:', error));
    }

    // Aggiorna ogni 100ms
    setInterval(updateData, 100);

    // Disegna iniziale
    drawCompass(0, 0);
  </script>
</body>
</html>
)rawliteral";

  server.send(200, "text/html", html);
}

// Endpoint per i dati JSON
float ultimaVelocita = 0.0;

void handleData() {
  String json = "{";
  json += "\"angle\":" + String(angoloCorrente, 2) + ",";
  json += "\"velocity\":" + String(ultimaVelocita, 2);
  json += "}";
  server.send(200, "application/json", json);
}

// Endpoint per reset angolo
void handleReset() {
  angoloCorrente = 0.0;
  String json = "{\"success\":true}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  Serial.println("Inizializzazione MPU6050...");
  mpu.initialize();

  if (mpu.testConnection()) {
    Serial.println("MPU6050 connesso!");
  } else {
    Serial.println("ERRORE: MPU6050 non trovato!");
    while (1);
  }

  mpu.setFullScaleGyroRange(MPU6050_GYRO_FS_250);
  mpu.setDLPFMode(MPU6050_DLPF_BW_20);

  delay(1000);
  calibraGiroscopio();

  // Connessione WiFi
  Serial.println("\nConnessione al WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi connesso!");
  Serial.print("Indirizzo IP: ");
  Serial.println(WiFi.localIP());

  // Configura le route del webserver
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/reset", handleReset);

  server.begin();
  Serial.println("🌐 WebServer avviato!");
  Serial.println("Apri il browser all'indirizzo: http://" + WiFi.localIP().toString());

  angoloCorrente = 0.0;
  ultimoTempo = millis();
}

void loop() {
  server.handleClient();  // Gestisci le richieste HTTP

  int16_t gx, gy, gz;
  mpu.getRotation(&gx, &gy, &gz);

  unsigned long tempoCorrente = millis();
  float dt = (tempoCorrente - ultimoTempo) / 1000.0;
  ultimoTempo = tempoCorrente;

  float velocitaRotazione = (gz - offsetZ) / 131.0;
  float sogliaDinamica = 3.0 * (deviazioneSigmaZ / 131.0);

  if (abs(velocitaRotazione) < sogliaDinamica) {
    velocitaRotazione = 0.0;
  }

  angoloCorrente += velocitaRotazione * dt;
  ultimaVelocita = velocitaRotazione;

  // Debug su seriale (ridotto)
  static unsigned long ultimoDebug = 0;
  if (millis() - ultimoDebug > 500) {
    Serial.print("Angolo: ");
    Serial.print(angoloCorrente, 2);
    Serial.print("° | Vel: ");
    Serial.print(velocitaRotazione, 3);
    Serial.println("°/s");
    ultimoDebug = millis();
  }

  delay(50);
}