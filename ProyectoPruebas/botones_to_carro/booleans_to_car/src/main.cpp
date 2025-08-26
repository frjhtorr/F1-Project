#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

#define WIFI_SSID "Vera"
#define WIFI_PASSWORD "Suki2003"
#define API_KEY "AIzaSyDPxTqZsg3M3LoAYPMHfkiqQ9fugvOWroc"
#define DATABASE_URL "https://emb-proyecto-default-rtdb.firebaseio.com/"

#define dc_motor_PWM 4

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool signupOK = false;

SemaphoreHandle_t dataMutex;

bool acelerar = false;
bool frenar = false;

int pwmValue = 0;
const int PWM_MAX = 180;
const int PWM_INCREMENT = 10;

void tareaMotorDC(void *pvParameters) {
  while (1) {
    xSemaphoreTake(dataMutex, portMAX_DELAY);
    bool acelerarCopy = acelerar;
    bool frenarCopy = frenar;
    xSemaphoreGive(dataMutex);

    if (frenarCopy) {
      pwmValue = 0;
    } else if (acelerarCopy) {
      pwmValue += PWM_INCREMENT;
      if (pwmValue > PWM_MAX) pwmValue = PWM_MAX;
    } else {
      pwmValue -= PWM_INCREMENT;
      if (pwmValue < 0) pwmValue = 0;
    }
    ledcWrite(0, pwmValue);
    Serial.printf("PWM Motor DC: %d\n", pwmValue);
    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}

void setup() {
  Serial.begin(115200);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Conectando a WiFi...");
  }
  Serial.println("WiFi conectado");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  if (Firebase.signUp(&config, &auth, "", "")) {
    signupOK = true;
    Serial.println("Firebase autenticado");
  }
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  ledcSetup(0, 5000, 8); // Canal 0, 5kHz, 8 bits (0-255)
  ledcAttachPin(dc_motor_PWM, 0);

  dataMutex = xSemaphoreCreateMutex();

  xTaskCreatePinnedToCore(tareaMotorDC, "Tarea Motor DC", 2048, NULL, 2, NULL, 1);
}

void loop() {
  if (Firebase.ready()) {
    if (Firebase.RTDB.getString(&fbdo, "/CONTROL1/FORWARD")) {
      xSemaphoreTake(dataMutex, portMAX_DELAY);
      acelerar = fbdo.stringData() == "true";
      xSemaphoreGive(dataMutex);
    }
    if (Firebase.RTDB.getString(&fbdo, "/CONTROL1/BACKWARDS")) {
      xSemaphoreTake(dataMutex, portMAX_DELAY);
      frenar = fbdo.stringData() == "true";
      xSemaphoreGive(dataMutex);
    }
  }
  delay(200); // Esperar 200ms antes de nueva lectura
}
