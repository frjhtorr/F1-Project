#include <Arduino.h>

const int servoPin = 18; // Pin GPIO para la señal PWM
const int freq = 50;     // Frecuencia PWM (50 Hz)
const int pwmChannel = 0; // Canal PWM
const int resolution = 16; // Resolución en bits (0-65535)

// Duty cycle calculado para 0°, 90° y 180°
const int dutyCycle0 = 3276;   // 2.5% de 65535
const int dutyCycle90 = 4915; // 7.5% de 65535
const int dutyCycle180 = 6553; // 12.5% de 65535

void setup() {
  // Configurar PWM
  ledcSetup(pwmChannel, freq, resolution);
  ledcAttachPin(servoPin, pwmChannel);
}

void loop() {
  // Mover el servo a 0°
  ledcWrite(pwmChannel, dutyCycle0);
  delay(1000); // Esperar 1 segundo

  // Mover el servo a 90°
  ledcWrite(pwmChannel, dutyCycle90);
  delay(1000); // Esperar 1 segundo

  // Mover el servo a 180°
  ledcWrite(pwmChannel, dutyCycle180);
  delay(1000); // Esperar 1 segundo
}
