#include <Arduino.h>

// Pines conectados al puente H
const int pinMotorA = 4;  // IN1 del puente H
const int pinMotorB = 0;  // IN2 del puente H

void setup() {
  Serial.begin(115200);

  // Configuramos los pines como salidas
  pinMode(pinMotorA, OUTPUT);
  pinMode(pinMotorB, OUTPUT);

  Serial.println("Motor listo para control.");
}

void loop() {
  Serial.println("Giro en sentido horario");
  digitalWrite(pinMotorA, HIGH);
  digitalWrite(pinMotorB, LOW);
  delay(3000);

  Serial.println("Parando motor");
  digitalWrite(pinMotorA, LOW);
  digitalWrite(pinMotorB, LOW);
  delay(1000);

  Serial.println("Giro en sentido antihorario");
  digitalWrite(pinMotorA, LOW);
  digitalWrite(pinMotorB, HIGH);
  delay(3000);

  Serial.println("Parando motor");
  digitalWrite(pinMotorA, LOW);
  digitalWrite(pinMotorB, LOW);
  delay(1000);
}
