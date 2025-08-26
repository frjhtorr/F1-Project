#include <Arduino.h>

// Pin del sensor IR
const int irPin = 23;
int state = 0; // Estado inicial
int counter = 0; // Contador

void setup() {
  Serial.begin(115200); // Inicializamos la comunicación serial
  pinMode(irPin, INPUT); // Configuramos el pin como entrada digital
}

void loop() {
  int sensorValue = digitalRead(irPin); // Leer el valor del sensor (0 o 1)
  
  // Estados: 0 - Blanco inicial, 1 - Pasando sobre negro, 2 - Retorno al blanco
  switch (state) {
    case 0: // En blanco inicial
      if (sensorValue == 0) { // Detecta negro
        state = 1; // Cambia al estado "sobre negro"
      }
      break;

    case 1: // En negro
      if (sensorValue == 1) { // Detecta retorno a blanco
        state = 2; // Cambia al estado "retorno al blanco"
      }
      break;

    case 2: // Retorno al blanco
      if (sensorValue == 1) { // Confirmamos blanco estable
        counter++; // Incrementa el contador
        Serial.print("Conteo: ");
        Serial.println(counter); // Imprime el conteo
        state = 0; // Reinicia al estado inicial
      }
      break;
  }
  
  delay(10); // Pequeño retardo para estabilidad
}