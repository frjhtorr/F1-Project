#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

#define WIFI_SSID "Vera"
#define WIFI_PASSWORD "Suki2003"
#define API_KEY "AIzaSyDPxTqZsg3M3LoAYPMHfkiqQ9fugvOWroc"
#define DATABASE_URL "https://emb-proyecto-default-rtdb.firebaseio.com/"
#define LED_PIN 2  // Pin para un LED (puedes usar otro pin si prefieres)
#define BUTTON_PIN 13  // Definir el pin para el botón

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool signupOK = false;
String carreraId = "";  // Variable para almacenar el ID de la carrera
int maxVuelta = 0;  // Límite de vueltas (se actualizará con el valor de Firebase)

unsigned long lastPressTime = 0;  // Tiempo de la última pulsación
unsigned long currentTime = 0;    // Tiempo actual
unsigned long sector1Time = 0;    // Tiempo para el sector 1
unsigned long sector2Time = 0;    // Tiempo para el sector 2
unsigned long sector3Time = 0;    // Tiempo para el sector 3

int buttonPressCount = 0;  // Contador de presiones del botón
int vuelta = 0;  // Contador de vueltas
unsigned long totalTime = 0;  // Tiempo total por vuelta

const int dataSize = 5;  // Número de datos por vuelta (sector 1, sector 2, sector 3, tiempo total, vuelta)
unsigned long vueltaData[5][5];  // Array bidimensional para almacenar los datos de cada vuelta

void setup() {
  Serial.begin(115200);           // Iniciar comunicación serie
  pinMode(BUTTON_PIN, INPUT_PULLUP);  // Configurar GPIO 23 con resistencia pull-up interna
  pinMode(LED_PIN, OUTPUT);      // Configura el LED como salida
  digitalWrite(LED_PIN, LOW);   // Inicializa el LED apagado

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

  // Solicitar ID de la carrera desde el monitor serial
  Serial.println("Introduce el ID de la carrera:");
  while (Serial.available() == 0) {
    // Espera a que el usuario ingrese el ID
  }
  carreraId = Serial.readString();  // Leer el ID de la carrera desde el monitor serial
  carreraId.trim();  // Eliminar posibles saltos de línea y espacios en blanco

  Serial.print("ID de carrera recibido: ");
  Serial.println(carreraId);

  // Obtener el número de vueltas desde Firebase
  char path[128];
  snprintf(path, sizeof(path), "/carreras/%s/numero_vueltas", carreraId.c_str());
  if (Firebase.RTDB.getString(&fbdo, path)) {
    maxVuelta = fbdo.stringData().toInt();  // Convertir el valor de número de vueltas a entero
  } else {
    Serial.print("⚠️ Error al leer numero_vueltas: ");
    Serial.println(fbdo.errorReason());
  }
}

void registrarVuelta() {
  if (vuelta >= maxVuelta) {
    return;  // Detener la ejecución si alcanzamos el límite de vueltas
  }

  currentTime = millis();  // Obtener el tiempo transcurrido desde el inicio del programa
  int buttonState = digitalRead(BUTTON_PIN);  // Leer el estado del botón

  if (buttonState == LOW) {  // Si el botón está presionado (LOW significa presionado debido a la resistencia pull-up)
    if (lastPressTime != 0) {  // Si no es la primera pulsación
      unsigned long pressDifference = currentTime - lastPressTime;  // Calcular la diferencia entre la última y la actual pulsación

      // Asignar la diferencia de tiempo a los sectores de la vuelta
      if (buttonPressCount == 0) {
        sector1Time = pressDifference;  // Primer tiempo: sector 1
      } 
      else if (buttonPressCount == 1) {
        sector2Time = pressDifference;  // Segundo tiempo: sector 2
      } 
      else if (buttonPressCount == 2) {
        sector3Time = pressDifference;  // Tercer tiempo: sector 3
        
        // Al final de la vuelta, sumamos los tiempos de los tres sectores
        totalTime = sector1Time + sector2Time + sector3Time;

        // Convertir tiempos de milisegundos a minutos:segundos usando snprintf
        char totalTimeFormatted[6];  // Formato "min:seg"
        snprintf(totalTimeFormatted, sizeof(totalTimeFormatted), "%02lu:%02lu", totalTime / 60000, (totalTime / 1000) % 60);
        
        char sector1Formatted[6], sector2Formatted[6], sector3Formatted[6];
        snprintf(sector1Formatted, sizeof(sector1Formatted), "%02lu:%02lu", sector1Time / 60000, (sector1Time / 1000) % 60);
        snprintf(sector2Formatted, sizeof(sector2Formatted), "%02lu:%02lu", sector2Time / 60000, (sector2Time / 1000) % 60);
        snprintf(sector3Formatted, sizeof(sector3Formatted), "%02lu:%02lu", sector3Time / 60000, (sector3Time / 1000) % 60);

        // Guardar los datos de la vuelta en el array
        vueltaData[0][vuelta] = sector1Time;  // Sector 1
        vueltaData[1][vuelta] = sector2Time;  // Sector 2
        vueltaData[2][vuelta] = sector3Time;  // Sector 3
        vueltaData[3][vuelta] = totalTime;    // Tiempo total
        vueltaData[4][vuelta] = vuelta + 1;   // Número de vuelta (vuelta + 1)
        
        // Incrementar el contador de vuelta
        vuelta++;
        
        // Enviar los datos a Firebase
        char path[128];

        // Enviar sector 1
        snprintf(path, sizeof(path), "/carreras/%s/pilotos/piloto_1/sector_1", carreraId.c_str());
        Firebase.RTDB.setString(&fbdo, path, sector1Formatted);

        // Enviar sector 2
        snprintf(path, sizeof(path), "/carreras/%s/pilotos/piloto_1/sector_2", carreraId.c_str());
        Firebase.RTDB.setString(&fbdo, path, sector2Formatted);

        // Enviar sector 3
        snprintf(path, sizeof(path), "/carreras/%s/pilotos/piloto_1/sector_3", carreraId.c_str());
        Firebase.RTDB.setString(&fbdo, path, sector3Formatted);

        // Enviar tiempo total
        snprintf(path, sizeof(path), "/carreras/%s/pilotos/piloto_1/tiempo_total", carreraId.c_str());
        Firebase.RTDB.setString(&fbdo, path, totalTimeFormatted);

        // Enviar número de vuelta (modificado para que sea 'vuelta' en lugar de 'numero_vuelta')
        snprintf(path, sizeof(path), "/carreras/%s/pilotos/piloto_1/vuelta", carreraId.c_str());
        Firebase.RTDB.setInt(&fbdo, path, vuelta);

        // Actualizar el tiempo total por vuelta en tiempos_por_vuelta
        snprintf(path, sizeof(path), "/carreras/%s/pilotos/piloto_1/tiempos_por_vuelta/%d", carreraId.c_str(), vuelta);
        Firebase.RTDB.setString(&fbdo, path, totalTimeFormatted);  // Guardar el tiempo total en el índice correspondiente de 'tiempos_por_vuelta'
      }
    }

    // Reiniciar los valores después de cada vuelta
    buttonPressCount++;
    if (buttonPressCount == 3) {
      buttonPressCount = 0;  // Reiniciar el contador de presiones para la siguiente vuelta
    }

    lastPressTime = currentTime;  // Guardar el tiempo de la pulsación actual

    delay(500);  // Esperar un poco para evitar lecturas múltiples debido al rebote del botón
  }
}

  void loop() {
  char path[128];
  snprintf(path, sizeof(path), "/carreras/%s/lights_counter", carreraId.c_str());

  // Leer el valor de lights_counter desde Firebase
  if (Firebase.RTDB.getInt(&fbdo, path)) {
    int lightsCounter = fbdo.intData();  // Guardar el valor de lights_counter
    if (lightsCounter == 2) {
          registrarVuelta();
      } else { 
        Serial.print("Luces aun no se apagan");
      }
}
}


