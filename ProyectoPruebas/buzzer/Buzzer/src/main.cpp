#include <Arduino.h>

// Pines del buzzer y LEDs
#define BUZZER_PIN 18
#define LED1_PIN 23
#define LED2_PIN 22
#define LED3_PIN 1

// Variable para controlar la secuencia
bool startSequenceFlag = true;

void startSequence() {
  // Secuencia de inicio de carrera
  digitalWrite(LED1_PIN, LOW); // Apaga todos los LEDs antes de iniciar
  digitalWrite(LED2_PIN, LOW);
  digitalWrite(LED3_PIN, LOW);

  for (int i = 0; i < 3; i++) {
    // Enciende el LED correspondiente
    if (i == 0) digitalWrite(LED1_PIN, HIGH);
    if (i == 1) digitalWrite(LED2_PIN, HIGH);
    if (i == 2) digitalWrite(LED3_PIN, HIGH);

    // Genera el pitido
    ledcWriteTone(0, 500); // Pitido grave de 500 Hz
    delay(500);            // Duración del pitido
    ledcWriteTone(0, 0);   // Silencio
    delay(700);            // Tiempo entre pitidos
  }

  // Apaga todos los LEDs después de los pitidos
  digitalWrite(LED1_PIN, LOW);
  digitalWrite(LED2_PIN, LOW);
  digitalWrite(LED3_PIN, LOW);

  // Sonido final "pum"
  ledcWriteTone(0, 500);   // Tono aún más grave de 200 Hz
  delay(1500);              // Duración del "pum"
  ledcWriteTone(0, 0);     // Apaga el buzzer
}

void setup() {
  // Configuración del buzzer y LEDs
  ledcSetup(0, 500, 8);           // Canal 0, frecuencia inicial de 500 Hz, resolución de 8 bits
  ledcAttachPin(BUZZER_PIN, 0);   // Asigna el canal 0 al pin del buzzer
  pinMode(LED1_PIN, OUTPUT);      // Configura el pin del LED 1 como salida
  pinMode(LED2_PIN, OUTPUT);      // Configura el pin del LED 2 como salida
  pinMode(LED3_PIN, OUTPUT);      // Configura el pin del LED 3 como salida

  Serial.begin(115200);           // Inicializa la comunicación serial
  Serial.println("Secuencia controlada por variable booleana.");
}

void loop() {
  // Comprueba el estado de la variable de control
  if (startSequenceFlag) {
    startSequence();          // Ejecuta la secuencia si el flag está activado
    startSequenceFlag = false; // Resetea el flag después de ejecutarla
  }

  // Simulación: Activa el flag desde el monitor serial para pruebas
  if (Serial.available() > 0) {
    char command = Serial.read();
    if (command == 'S') {
      startSequenceFlag = true;
      Serial.println("Secuencia activada.");
    }
  }
  delay(2000);
}


