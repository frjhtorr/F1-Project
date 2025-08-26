#include <Arduino.h>

// Configuración del pin del servomotor
#define SERVO_PIN 4

// Función para generar el pulso PWM para el servomotor
void writeServo(int pulseWidth) {
  // Enviar un pulso HIGH con el ancho correspondiente
  digitalWrite(SERVO_PIN, HIGH);
  delayMicroseconds(pulseWidth);

  // Completar el período con el resto del tiempo (20 ms - ancho del pulso)
  digitalWrite(SERVO_PIN, LOW);
  delayMicroseconds(20000 - pulseWidth);
}

void setup() {
  // Configurar el pin del servomotor como salida
  pinMode(SERVO_PIN, OUTPUT);
  Serial.begin(115200);
  Serial.println("Control de servomotor con PWM manual");
}

void loop() {
  // Mover el servo de 0° a 180° (500 µs a 2500 µs de ancho de pulso)
  for (int angle = 0; angle <= 180; angle += 5) {
    int pulseWidth = map(angle, 0, 180, 500, 2500); // Ajustar el rango del pulso
    writeServo(pulseWidth);
    Serial.print("Ángulo: ");
    Serial.println(angle);
    delay(50); // Esperar antes de cambiar al siguiente ángulo
  }

  // Mover el servo de 180° a 0°
  for (int angle = 180; angle >= 0; angle -= 5) {
    int pulseWidth = map(angle, 0, 180, 500, 2500); // Ajustar el rango del pulso
    writeServo(pulseWidth);
    Serial.print("Ángulo: ");
    Serial.println(angle);
    delay(50); // Esperar antes de cambiar al siguiente ángulo
  }
}


