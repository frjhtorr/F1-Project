#include <Arduino.h>

// Pines del puente H
#define IN1 36 // Pin para controlar el lado A del puente H
#define IN2 39 // Pin para controlar el lado B del puente H

void setup() {
  // Configurar los pines como salidas
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
}

void loop() {
  // Probar dirección 1: IN1 alto, IN2 bajo
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  delay(3000); // Mantener durante 3 segundos

  // Probar dirección 2: IN1 bajo, IN2 alto
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  delay(3000); // Mantener durante 3 segundos

  // Detener el motor: Ambos pines bajos
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  delay(3000); // Mantener durante 3 segundos
}
