/* Poligrafo básico: MAX30102 + MAX6675 (termocupla K)
   Salida CSV por Serial: ms,IR,Red,BPM,TempC
   Requisitos: SparkFun MAX3010x, MAX6675 library
*/

#include <Wire.h>
#include "MAX30105.h"
#include <max6675.h>

MAX30105 particleSensor;

// MAX6675 pins
const int ktcSCK = 13; // SCK (hardware)
const int ktcCS  = 10; // CS (chip select)
const int ktcSO  = 12; // MISO (SO)
MAX6675 thermocouple(ktcSCK, ktcCS, ktcSO);

// Sampling
const unsigned long SAMPLE_INTERVAL = 250; // ms

// Simple BPM estimation variables (ver función)
const int MA_WINDOW = 8;
long irBuffer[MA_WINDOW];
int irIdx = 0;
int lastBPM = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial) {;}
  Serial.println("Iniciando sensores...");

  // Iniciar MAX30102 (I2C)
  Wire.begin();
  if (!particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    Serial.println("ERROR: No se detectó MAX30102 (I2C). Verifica conexiones.");
    // no abortamos por completo: aún podemos leer termocupla
  } else {
    particleSensor.setup();
    particleSensor.setPulseAmplitudeRed(0x1F);
    particleSensor.setPulseAmplitudeIR(0x1F);
    Serial.println("MAX30102 iniciado.");
  }

  // MAX6675 no necesita begin() adicional; constructor lo inicializa
  delay(200);

  // Cabecera CSV
  Serial.println("ms,IR,Red,BPM,TempC");
}

void loop() {
  unsigned long t0 = millis();

  // Lecturas MAX30102
  long ir = 0;
  long red = 0;
  if (particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    // Si llegamos aquí, ya se inicializó; leer valores
    ir = particleSensor.getIR();
    red = particleSensor.getRed();
  } else {
    // si no está inicializado, tratamos de leer getIR() puede devolver 0.
    ir = particleSensor.getIR();
    red = particleSensor.getRed();
  }

  // Lectura MAX6675 (temperatura)
  double tempC = thermocouple.readCelsius(); // si falla devuelve NAN o -127

  // Estimar BPM desde IR (función simple)
  int bpm = estimateBPMfromIR(ir);

  // Imprimir CSV
  Serial.print(millis()); Serial.print(',');
  Serial.print(ir); Serial.print(',');
  Serial.print(red); Serial.print(',');
  Serial.print(bpm); Serial.print(',');
  if (tempC == NAN || tempC == -127.0) Serial.println("ERR");
  else {
    Serial.println(tempC, 2);
  }

  // esperar intervalo
  unsigned long dt = millis() - t0;
  if (dt < SAMPLE_INTERVAL) delay(SAMPLE_INTERVAL - dt);
}

// -------------------------------------------------
// Estimación muy simple de BPM desde IR (demo)
// No es clínica — solo para prototipo/visualización.
int estimateBPMfromIR(long irValue) {
  // Buffer moving average
  irBuffer[irIdx] = irValue;
  irIdx = (irIdx + 1) % MA_WINDOW;
  long sum = 0;
  for (int i=0;i<MA_WINDOW;i++) sum += irBuffer[i];
  long avg = sum / MA_WINDOW;

  static bool above = false;
  static unsigned long lastPeak = 0;
  static long peakValue = 0;
  int bpm = lastBPM;

  long diff = irValue - avg;
  long TH = max(500L, avg / 10); // umbral relativo con piso mínimo
  if (!above && diff > TH && irValue > peakValue) {
    above = true;
    peakValue = irValue;
    unsigned long now = millis();
    if (now - lastPeak > 300) {
      if (lastPeak != 0) {
        unsigned long interval = now - lastPeak;
        bpm = 60000 / interval;
        lastBPM = bpm;
      }
      lastPeak = now;
    }
  } else if (above && diff < 0) {
    above = false;
    peakValue = 0;
  }
  return bpm;
}
