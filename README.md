# MANIGLIO Gyro GY521

Progetto Arduino per utilizzare il sensore **GY-521 (MPU6050)** - accelerometro e giroscopio a 6 assi.

## 🔧 Hardware Necessario

- Arduino (Uno/Nano/Mega/ESP32)
- Modulo GY-521 (MPU6050)
- Cavi jumper

## 📌 Collegamenti

| GY-521 | Arduino Uno/Nano |
|--------|------------------|
| VCC    | 5V               |
| GND    | GND              |
| SCL    | A5               |
| SDA    | A4               |
| AD0    | GND              |

## 📚 Librerie Richieste

Aggiungi al `platformio.ini`:
```
ini lib_deps = electroniccats/MPU6050@^1.0.0
```
## 🚀 Utilizzo

1. Collega il modulo GY-521 all'Arduino
2. Carica il codice
3. Apri il Serial Monitor a **115200 baud**
4. Visualizza i dati di accelerometro e giroscopio

## 📡 Indirizzo I2C

- **0x68** (predefinito, AD0 → GND)
- **0x69** (alternativo, AD0 → VCC)

## 📝 Funzionalità

- Lettura accelerometro (X, Y, Z)
- Lettura giroscopio (X, Y, Z)
- Stampa dati su Serial Monitor ogni 500ms

## 📖 Autore

MANIGLIO - 2025