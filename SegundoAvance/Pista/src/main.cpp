#include <Arduino.h>
#include "apwifieeprommode.h"
#include <EEPROM.h>

#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

#define API_KEY "AIzaSyBtFlRCCtZ9u-oRF_HXDYSNwFmLLE5kFpo"
#define DATABASE_URL "https://carreras-f1-default-rtdb.firebaseio.com/"
#define BUZZER_PIN 4
#define LED1_PIN 22
#define LED2_PIN 21
#define LED3_PIN 23

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool signupOK = false;
bool sequenceCompleted = false;  // Controla la ejecución única de la secuencia

void setup() {
  Serial.begin(115200);
  intentoconexion("espgroup1", "123");

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  pinMode(LED3_PIN, OUTPUT);

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  if (Firebase.signUp(&config, &auth, "", "")) {
    signupOK = true;
    Serial.println("✅ Autenticación Firebase exitosa");
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

void loop() {
  if (!signupOK) return;

  // Leer ID de carrera
  if (Firebase.RTDB.getInt(&fbdo, "/carrera_actual/id")) {
    int carreraId = fbdo.intData();
    Serial.print("📟 ID de carrera actual: ");
    Serial.println(carreraId);
  } else {
    Serial.print("❌ Error al obtener ID: ");
    Serial.println(fbdo.errorReason());
  }

  // Leer estado de lights_on
  if (Firebase.RTDB.getInt(&fbdo, "/carrera_actual/lights_on")) {
    int lights_on = fbdo.intData();
    Serial.print("💡 Estado lights_on: ");
    Serial.println(lights_on);

    if (lights_on == 1 && !sequenceCompleted) {
      // Apagar LEDs antes de la secuencia
      digitalWrite(LED1_PIN, LOW);
      digitalWrite(LED2_PIN, LOW);
      digitalWrite(LED3_PIN, LOW);

      // Secuencia de luces y sonidos
      for (int i = 0; i < 3; i++) {
        if (i == 0) digitalWrite(LED1_PIN, HIGH);
        if (i == 1) digitalWrite(LED2_PIN, HIGH);
        if (i == 2) digitalWrite(LED3_PIN, HIGH);

        tone(BUZZER_PIN, 500);
        delay(300);
        noTone(BUZZER_PIN);
        delay(300);
      }

      // Luces encendidas al final
      digitalWrite(LED1_PIN, HIGH);
      digitalWrite(LED2_PIN, HIGH);
      digitalWrite(LED3_PIN, HIGH);

      // "Pum" final
      tone(BUZZER_PIN, 500);
      delay(2500);
      noTone(BUZZER_PIN);

      sequenceCompleted = true;
    }

    // Si vuelve a 0, apagar todo y permitir nuevamente la secuencia
    else if (lights_on == 0 && sequenceCompleted) {
      digitalWrite(LED1_PIN, LOW);
      digitalWrite(LED2_PIN, LOW);
      digitalWrite(LED3_PIN, LOW);
      noTone(BUZZER_PIN);
      sequenceCompleted = false;
    }

  } else {
    Serial.print("❌ Error al obtener lights_on: ");
    Serial.println(fbdo.errorReason());
  }

  delay(2000);  // Esperar un poco antes de la siguiente lectura
}
