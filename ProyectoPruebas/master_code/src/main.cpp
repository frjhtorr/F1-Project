#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    Serial.println("Prueba de puerto serial");
}

void loop() {
    Serial.println("ESP32 está funcionando...");
    delay(1000);
}
