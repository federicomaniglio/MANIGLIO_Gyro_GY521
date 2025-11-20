#include <Arduino.h>
#include <Wire.h>
#include <MPU6050.h>

MPU6050 mpu(0x68);

float angoloCorrente = 0.0;
unsigned long ultimoTempo = 0;

// Offset di calibrazione
float offsetZ = 0.0;
float deviazioneSigmaZ = 0.0;  // Deviazione standard del rumore

void calibraGiroscopio() {
  Serial.println("\nCalibrazione in corso...");
  Serial.println("NON MUOVERE il sensore!");
  delay(2000);

  const int numLetture = 1000;  // Molte più letture per precisione
  long sommaZ = 0;
  long sommaQuadratiZ = 0;

  for (int i = 0; i < numLetture; i++) {
    int16_t gx, gy, gz;
    mpu.getRotation(&gx, &gy, &gz);
    sommaZ += gz;
    sommaQuadratiZ += (long)gz * gz;
    delay(5);
  }

  // Calcola la media per ottenere l'offset
  offsetZ = (float)sommaZ / numLetture;

  // Calcola la deviazione standard (rumore)
  float varianza = ((float)sommaQuadratiZ / numLetture) - (offsetZ * offsetZ);
  deviazioneSigmaZ = sqrt(varianza);

  Serial.print("Offset calibrato: ");
  Serial.println(offsetZ);
  Serial.print("Deviazione standard (rumore): ");
  Serial.println(deviazioneSigmaZ);
  Serial.println("Calibrazione completata!\n");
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

  // Configura il giroscopio per massima sensibilità e minimo rumore
  mpu.setFullScaleGyroRange(MPU6050_GYRO_FS_250);  // Range più piccolo = più precisione

  // Abilita il filtro passa-basso interno dell'MPU6050
  mpu.setDLPFMode(MPU6050_DLPF_BW_20);  // Filtro a 20Hz

  delay(1000);

  // Calibra il giroscopio
  calibraGiroscopio();

  Serial.println("=== RIFERIMENTO IMPOSTATO ===");
  Serial.println("Posizione iniziale: 0°");
  Serial.println("Ruota il sensore sull'asse orizzontale\n");

  angoloCorrente = 0.0;
  ultimoTempo = millis();
}

void loop() {
  int16_t gx, gy, gz;

  // Leggi il giroscopio
  mpu.getRotation(&gx, &gy, &gz);

  // Calcola il tempo trascorso (in secondi)
  unsigned long tempoCorrente = millis();
  float dt = (tempoCorrente - ultimoTempo) / 1000.0;
  ultimoTempo = tempoCorrente;

  // Sottrai l'offset e converti in gradi/secondo
  // Con FS_250: sensibilità = 131 LSB/(deg/s)
  float velocitaRotazione = (gz - offsetZ) / 131.0;

  // Zona morta DINAMICA basata sul rumore misurato
  // Usiamo 3 sigma (99.7% di confidenza che sia rumore)
  float sogliaDinamica = 3.0 * (deviazioneSigmaZ / 131.0);

  if (abs(velocitaRotazione) < sogliaDinamica) {
    velocitaRotazione = 0.0;
  }

  // Integra per ottenere l'angolo
  angoloCorrente += velocitaRotazione * dt;

  // Stampa l'angolo corrente con info di debug
  Serial.print("Rotazione: ");
  if (angoloCorrente >= 0) {
    Serial.print("+");
  }
  Serial.print(angoloCorrente, 2);
  Serial.print("° | Vel: ");
  Serial.print(velocitaRotazione, 3);
  Serial.print("°/s | Raw: ");
  Serial.print(gz - offsetZ, 1);
  Serial.print(" | Soglia: ");
  Serial.print(sogliaDinamica, 3);
  Serial.println("°/s");

  delay(50);
}