#include <Arduino.h>
//#include <ESP32Servo.h>
#include <esp_now.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#define CHANNEL   1
int16_t AcX, AcY, AcZ, GyX, GyY, GyZ;
//Ratios de conversión
#define A_R 16384.0
#define G_R 131.0

//Servo myServo;
#define servo_motor 4
#define mod_motorA 25
#define mod_motorB 26
#define dc_motor_PWM 27
#define ir_sensor 13

int state = 0; //Estado inicial
int counter = 0; //Contador

//Conversión de radianes a grados 180/PI
#define RAD_A_DEG 57.295779
 
//Ángulos
float Acc[2];
float Gy[3];
float Angle[3];
float GyBias[3] = {0, 0, 0}; // Bias inicial

String valores1;

long tiempo_prev;
float dt;
unsigned long lastResetTime = 0;

int pwmValMotor;
int servoAngle;



typedef struct Mensaje {
  int datoAcX;
  int datoAcY;
  int datoAcZ;
  int datoGyX;
  int datoGyY;
  int datoGyZ;
} Mensaje;

Mensaje myData;

//----------------------------------Calibración del giroscopio--------------------------------------------------
void calibrateGyro() {
  int samples = 1000;
  for (int i = 0; i < samples; i++) {
    GyBias[0] += myData.datoGyX;
    GyBias[1] += myData.datoGyY;
    GyBias[2] += myData.datoGyZ;
    delay(2);
  }
  GyBias[0] /= samples;
  GyBias[1] /= samples;
  GyBias[2] /= samples;
  Serial.println("Calibración completada:");
  Serial.println("Bias GyX: " + String(GyBias[0]));
  Serial.println("Bias GyY: " + String(GyBias[1]));
  Serial.println("Bias GyZ: " + String(GyBias[2]));
}

//----------------------------------Inicio de la comunicación ESP-NOW-------------------------------------------
void InitESPNow() {
  WiFi.disconnect();
  if (esp_now_init() == ESP_OK) {
    Serial.println("ESPNow Init Success");
  } else {
    Serial.println("ESPNow Init Failed");
    ESP.restart();
  }
}

//----------------------------------Configuración de red del esclavo-------------------------------------------
void configDeviceAP() {
  const char *SSID = "Slave_1";
  bool result = WiFi.softAP(SSID, "Slave_1_Password", CHANNEL, 0);
  if (!result) {
    Serial.println("AP Config failed.");
  } else {
    Serial.println("AP Config Success. Broadcasting with AP: " + String(SSID));
    Serial.print("AP CHANNEL "); 
    Serial.println(WiFi.channel());
  }
}

//----------------------------------Recepción de datos del maestro---------------------------------------------
void OnDataRecv(const uint8_t *mac_addr, const uint8_t *Rxdata, int data_len) {
  memcpy(&myData, Rxdata, sizeof(myData));
}

//----------------------------------Inicialización de Wi-Fi----------------------------------------------------
void wifi_init() {
  Serial.println("ESPNow/Basic/Slave Example");
  WiFi.mode(WIFI_AP);
  configDeviceAP();
  Serial.print("AP MAC: "); Serial.println(WiFi.softAPmacAddress());
  InitESPNow();
  esp_now_register_recv_cb(OnDataRecv);
}

void Angulos(){
// Calcular valores del acelerómetro
  Acc[1] = atan(-1 * (AcX / A_R) / sqrt(pow((AcY / A_R), 2) + pow((AcZ / A_R), 2))) * RAD_A_DEG;
  Acc[0] = atan((AcY / A_R) / sqrt(pow((AcX / A_R), 2) + pow((AcZ / A_R), 2))) * RAD_A_DEG;

  // Corregir bias del giroscopio
  Gy[0] = (GyX - GyBias[0]) / G_R;
  Gy[1] = (GyY - GyBias[1]) / G_R;
  Gy[2] = (GyZ - GyBias[2]) / G_R;

  // Calcular dt
  dt = (millis() - tiempo_prev) / 1000.0;
  if (dt < 0.001) dt = 0.001; // Valor mínimo para evitar problemas
  tiempo_prev = millis();

  // Aplicar filtro complementario
  float alpha = 0.95; // Peso del giroscopio
  Angle[0] = alpha * (Angle[0] + Gy[0] * dt) + (1 - alpha) * Acc[0];
  Angle[1] = alpha * (Angle[1] + Gy[1] * dt) + (1 - alpha) * Acc[1];

  // Calcular YAW mediante integración
  Angle[2] += Gy[2] * dt;

  // Reinicio periódico de los ángulos basado en los datos del acelerómetro
    if (millis() - lastResetTime > 10000) { // Cada 10 segundos
    Angle[0] = Acc[0];
    Angle[1] = Acc[1];
    lastResetTime = millis();
    Serial.println("Ángulos reiniciados usando el acelerómetro.");
  }

  // Mostrar valores
  valores1 = "90, " + String(Angle[0]) + "," + String(Angle[1]) + "," + String(Angle[2]) + ", -90";
  Serial.println(valores1);

}

// ---------------------------------- Tareas FreeRTOS ----------------------------------------

// Tarea para el control del motor DC
void TaskMotorDC(void *pvParameters) {
  for (;;) {
    if (Angle[0] >= 0) {
      digitalWrite(mod_motorA, HIGH);
      digitalWrite(mod_motorB, LOW);

      pwmValMotor = map(Angle[0], 0, 90, 0, 255);
      ledcWrite(0, pwmValMotor);
    } else {
      digitalWrite(mod_motorA, LOW);
      digitalWrite(mod_motorB, HIGH);
      pwmValMotor = map(abs(Angle[0]), 0, 90, 0, 255);
      ledcWrite(0, pwmValMotor);
    }

    // Depuración del valor PWM
    //Serial.print("Motor Angle: "); Serial.println(motorAngle);
    
    vTaskDelay(50 / portTICK_PERIOD_MS); // Ejecutar cada 50 ms
  }
}

// Tarea para el control del servomotor
void writeServo(int pulseWidth) {
  digitalWrite(servo_motor, HIGH);
  delayMicroseconds(pulseWidth);
  digitalWrite(servo_motor, LOW);
  delayMicroseconds(20000 - pulseWidth);  // Completar el período de 20 ms
}

void TaskServo(void *pvParameters) {
  for (;;) {
    // Control del ángulo basado en Angle[1]
    if (Angle[1] >= 0) {
      servoAngle = map(Angle[1], 0, 80, 90, 180);  // Rango 90° a 180°
    } else {
      servoAngle = map(abs(Angle[1]), 0, 80, 90, 0);  // Rango 90° a 0°
    }

    // Convertir el ángulo al ancho de pulso
    int pulseWidth = map(servoAngle, 0, 180, 500, 2500);  // Ajuste a microsegundos

    // Generar el pulso PWM manualmente
    writeServo(pulseWidth);

    vTaskDelay(50 / portTICK_PERIOD_MS);  // Ejecutar cada 50 ms
  }
}

// Tarea para el conteo de vueltas
void TaskIRSensor(void *pvParameters) {
  (void)pvParameters; // Para evitar advertencias si no se usa el parámetro

  for (;;) {
    int sensorValue = digitalRead(ir_sensor); // Leer el valor del sensor (0 o 1)
    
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
    
    vTaskDelay(10 / portTICK_PERIOD_MS); // Pequeño retardo para estabilidad
  }
}



//----------------------------------Configuración inicial del sistema------------------------------------------


void setup() {
  Serial.begin(115200);
  // Configuración del servomotor
  //ESP32PWM::allocateTimer(0); // Permitir la asignación de todos los temporizadores
  /*ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);*/

  wifi_init();  
  Angle[0] = 0.0;
  Angle[1] = 0.0;
  Angle[2] = 0.0;
  calibrateGyro(); // Calibrar giroscopio al inicio

  //myServo.attach(servo_motor);
  ledcSetup(0,5000,8);
  ledcAttachPin(dc_motor_PWM, 0);
  
  pinMode(mod_motorA,OUTPUT);
  pinMode(mod_motorB,OUTPUT);
  pinMode(ir_sensor,INPUT);
  pinMode(servo_motor, OUTPUT);

 //myServo.attach(servo_motor, 500, 2400);

  // Crear tareas para motor DC y servomotor
  xTaskCreate(TaskMotorDC, "TaskMotorDC", 2048, NULL, 1, NULL);
  xTaskCreate(TaskServo, "TaskServo", 1024, NULL, 2, NULL);
  xTaskCreate(TaskIRSensor, "TaskIRSensor",1024,NULL,3,NULL);
}

//----------------------------------Bucle principal------------------------------------------------------------
void loop() {
  static unsigned long lastUpdate = 0;
  unsigned long currentTime = millis();

  // Actualizar ángulos cada 50 ms
  if (currentTime - lastUpdate >= 50) {
    AcX = myData.datoAcX;
    AcY = myData.datoAcY;
    AcZ = myData.datoAcZ;
    GyX = myData.datoGyX;
    GyY = myData.datoGyY;
    GyZ = myData.datoGyZ;

    Angulos();
    lastUpdate = currentTime;
  }
  //Depuración del PWM
  Serial.print("PWM Motor Value: "); Serial.println(pwmValMotor);
  // Depuración del ángulo
  Serial.print("Servo Angle: "); Serial.println(servoAngle);
  //Contador
  Serial.print("Contador: "); Serial.println(counter);

  delay(1500);

}

