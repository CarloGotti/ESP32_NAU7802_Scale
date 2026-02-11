#include <Arduino.h>
#include <Wire.h>
#include "SparkFun_Qwiic_Scale_NAU7802_Arduino_Library.h"

const uint8_t DRDY_PIN = 19;
NAU7802 myScale;
volatile bool newDataAvailable = false;

// Variabili Filtro EMA
float filteredValue = 0;
float alpha = 0.5; // Prova 0.1 per più velocità, 0.01 per massima stabilità

// Analisi del rumore residuo
const int WINDOW_SIZE = 320;
float windowSamples[WINDOW_SIZE];
int windowIndex = 0;

void IRAM_ATTR drdyISR() {
  newDataAvailable = true;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  Wire.setClock(400000);

  if (myScale.begin() == false) {
    Serial.println("Sensore non trovato!");
    while (1);
  }

  myScale.setSampleRate(NAU7802_SPS_320);
  myScale.calibrateAFE();

  pinMode(DRDY_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(DRDY_PIN), drdyISR, RISING);

  // Inizializzazione del filtro con la prima lettura reale
  while(!myScale.available());
  filteredValue = (float)myScale.getReading();
  
  Serial.println("Inizio monitoraggio segnale filtrato...");
}

void loop() {
  if (newDataAvailable) {
    newDataAvailable = false;
    
    long rawReading = myScale.getReading();

    // Applicazione del filtro EMA
    filteredValue = (alpha * rawReading) + ((1.0 - alpha) * filteredValue);

    // Salviamo il dato nel buffer per l'analisi statistica
    windowSamples[windowIndex++] = filteredValue;

    if (windowIndex >= WINDOW_SIZE) {
      float minF = windowSamples[0];
      float maxF = windowSamples[0];
      
      for (int i = 0; i < WINDOW_SIZE; i++) {
        if (windowSamples[i] < minF) minF = windowSamples[i];
        if (windowSamples[i] > maxF) maxF = windowSamples[i];
      }

      float peakToPeakFiltered = maxF - minF;

      Serial.print("Grezzo: "); Serial.print(rawReading);
      Serial.print(" | Filtrato: "); Serial.print(filteredValue, 2);
      Serial.print(" | Rumore P-P residuo: "); Serial.println(peakToPeakFiltered, 2);

      windowIndex = 0;
    }
  }
}