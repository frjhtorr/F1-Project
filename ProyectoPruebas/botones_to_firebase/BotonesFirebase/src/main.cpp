#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

#define WIFI_SSID "arcagarz"
#define WIFI_PASSWORD "arturocar"
#define API_KEY "AIzaSyDPxTqZsg3M3LoAYPMHfkiqQ9fugvOWroc"
#define DATABASE_URL "https://emb-proyecto-default-rtdb.firebaseio.com/"


// Pines de los botones
#define BTN_DER 4
#define BTN_IZQ 15
#define BTN_ACEL 34
#define BTN_FREN 39


FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool signupOK = false;
String carreraId = "";  // Variable para almacenar el ID de la carrera

//-------------------------------------------------- Leer estados de los botones

void setup() {
  Serial.begin(115200);           // Iniciar comunicación serie
  // Configurar pines de botones
  pinMode(BTN_DER, INPUT);
  pinMode(BTN_IZQ, INPUT);
  pinMode(BTN_ACEL, INPUT);
  pinMode(BTN_FREN, INPUT);


  // Conexión a Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(100);
  }
  Serial.println("✅ Conectado a WiFi");

  // Configuración de Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // Autenticación
  if (Firebase.signUp(&config, &auth, "", "")) {
    signupOK = true;
    Serial.println("✅ Autenticación Firebase exitosa");
  } 

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);


}

  void loop() {
}


