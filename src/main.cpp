#include <Arduino.h>
#include <Wire.h>
#include <MPU6050.h>

// Crea un oggetto MPU6050
MPU6050 mpu;

void setup() {
  // Inizializza la comunicazione seriale
  Serial.begin(115200);

  // Inizializza la comunicazione I2C
  Wire.begin();

  Serial.println("Inizializzazione MPU6050...");

  // Inizializza il sensore
  mpu.initialize();

  // Verifica la connessione
  if (mpu.testConnection()) {
    Serial.println("MPU6050 connesso con successo!");
  } else {
    Serial.println("Errore: MPU6050 non trovato!");
    while (1); // Blocca il programma se il sensore non è trovato
  }

  delay(1000);
}

void loop() {
  // Variabili per memorizzare i dati del sensore
  int16_t ax, ay, az; // Accelerometro
  int16_t gx, gy, gz; // Giroscopio

  // Leggi i dati dall'accelerometro e giroscopio
  mpu.getAcceleration(&ax, &ay, &az);
  mpu.getRotation(&gx, &gy, &gz);

  // Stampa i valori dell'accelerometro
  Serial.print("Accelerometro: ");
  Serial.print("X="); Serial.print(ax);
  Serial.print(" Y="); Serial.print(ay);
  Serial.print(" Z="); Serial.print(az);

  // Stampa i valori del giroscopio
  Serial.print(" | Giroscopio: ");
  Serial.print("X="); Serial.print(gx);
  Serial.print(" Y="); Serial.print(gy);
  Serial.print(" Z="); Serial.println(gz);

  delay(500); // Attendi mezzo secondo prima della prossima lettura
}