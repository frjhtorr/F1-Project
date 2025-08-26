//Slave
// Slave

#include <WiFi.h>
#include <esp_now.h>

//-----------------------ESP NOW

uint8_t receptorMAC[] = {0x8C, 0x4F, 0x00, 0x2F, 0xA8, 0x60}; // Reemplaza con la dirección MAC del Master

// Estructura para recibir los datos del joystick
typedef struct {
  int x;
  int y;
} DatosJoystick;
DatosJoystick datosJoystick;

typedef struct {
  bool sensorState;  // Estado del sensor
} DatosSensor;
DatosSensor datosSensor;  // Variable para almacenar el estado del sensor


// Callback para manejar datos recibidos
void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {
  memcpy(&datosJoystick, incomingData, sizeof(datosJoystick));
}

void configurarPeer() {
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receptorMAC, 6); // Copiar la dirección MAC del Master
  peerInfo.channel = 0;                      // Canal por defecto
  peerInfo.encrypt = false;                  // Sin cifrado
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Error agregando peer");
    return;
  }
}


//-----------------------Sensor
int pinSensor = 34;
TaskHandle_t Sensor;

void enviarEstadoSensor() {
  datosSensor.sensorState = digitalRead(pinSensor); // Leer el estado del sensor
  esp_err_t result = esp_now_send(receptorMAC, (uint8_t *)&datosSensor, sizeof(datosSensor));
  if (result == ESP_OK) {
    Serial.println("Estado del sensor enviado exitosamente");
  } else {
    Serial.println("Error enviando el estado del sensor");
  }
}

void TareaEnviarSensor(void *parameters){
  while(1 == 1){
  enviarEstadoSensor();
  Serial.print("Estado del sensor: ");
  Serial.println(datosSensor.sensorState ? "ALTO" : "BAJO");

  delay(1000);
  }
}


//-----------------------Actuadores
//Declaraciones del MotorDC
int pinMotor = 4;
int freqMotor = 5000;
int channelMotor = 0;
int resolutionMotor = 8;
int dutyCycleMotor = 0;
TaskHandle_t MotorDC;

//Declaraciones del ServoMotor
int PinServo =18;
int freqServo = 50;
int channelServo = 1;
int resolutionServo = 8;
int dutyCycleServo;
TaskHandle_t Servo;

void TareaMotor(void *parameter){
  while (1 == 1) {
  // Obtener el valor del joystick
  int valorJoystick = datosJoystick.y; // Asumiendo que `datosJoystick.y` está actualizado constantemente
  
  // Mapear el valor del joystick al rango del ciclo de trabajo (0 a 255)
  int dutyCycleMotor = map(valorJoystick, 2048, 4095, 0, 255);

  // Limitar el valor en caso de desbordamiento
  dutyCycleMotor = constrain(dutyCycleMotor, 0, 255);

  // Aplicar el ciclo de trabajo mapeado al motor
  ledcWrite(channelMotor, dutyCycleMotor);

  // Mostrar el valor en el puerto serie
  /*Serial.print(" -> Ciclo de trabajo Motor: ");
  Serial.println(dutyCycleMotor);*/

  delay(100); // Esperar 100 ms
}

}

// Mapea el valor del joystick (0-4095) al rango de ciclos de trabajo (6% a 28%)
int mapJoystickToDutyCycle(int joystickValue) {
  return map(joystickValue, 0, 4095, 6, 28);
}

void TareaServo(void *parameter) {
  while (true) {
    // Leer el valor del joystick (simulado aquí como datosJoystick.x)
    int joystickValue = datosJoystick.x; // Asegúrate de que datosJoystick.x esté definido y actualizado
    int dutyCycle = mapJoystickToDutyCycle(joystickValue);

    // Escribir el duty cycle calculado al canal PWM del servo
    ledcWrite(channelServo, dutyCycle);

    // Depurar la salida
    /*Serial.print(" -> Ciclo de trabajo Servo: ");
    Serial.println(dutyCycle);*/

    // Esperar un momento antes de la siguiente actualización
    delay(20); // Ajusta según sea necesario
  }
}

void setup(){
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);  // Configurar ESP32 en modo Station

  // Inicializar ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error iniciando ESP-NOW");
    return;
  }
  //
  configurarPeer();
  // Registrar la función de recepción
  esp_now_register_recv_cb(OnDataRecv);
  Serial.println("Receptor ESP-NOW listo");

  pinMode(pinSensor,INPUT);

  ledcSetup(channelMotor,freqMotor,resolutionMotor);
  ledcAttachPin(pinMotor,channelMotor);

  ledcSetup(channelServo,freqServo,resolutionServo);
  ledcAttachPin(PinServo,channelServo);

  xTaskCreatePinnedToCore(TareaMotor,"MotorDC",1024,NULL,1,&MotorDC,0);
  xTaskCreatePinnedToCore(TareaServo,"Servo",1024,NULL,1,&Servo,1);
  xTaskCreatePinnedToCore(TareaEnviarSensor, "Sensor", 1024, NULL, 1,&Sensor,0);

}

void loop(){
  enviarEstadoSensor();
  Serial.print("Estado del sensor: ");
  Serial.println(datosSensor.sensorState ? "ALTO" : "BAJO");

  delay(1000);

}
