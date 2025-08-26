#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define servo_motor 4
#define mod_motorA 25
#define dc_motor_PWM 27
#define ir_sensor 13

#define boton_acelerar 12
#define boton_frenar 14
#define boton_derecha 32
#define boton_izquierda 33

bool derecha = false;
bool izquierda = false;
bool acelerar = false;
bool frenar = false;

// Variables para el control del motor DC
int pwmValue = 0; // Valor actual del PWM
const int PWM_MAX = 200;
const int PWM_INCREMENT = 5;
const int DELAY_PWM = 50;

// Función para leer los botones
void leerBotones(void *pvParameters) {
  while (1) {
    // Leer el estado de los botones
    acelerar = digitalRead(boton_acelerar);
    frenar = digitalRead(boton_frenar);
    derecha = digitalRead(boton_derecha);
    izquierda = digitalRead(boton_izquierda);
    vTaskDelay(10 / portTICK_PERIOD_MS); // Revisar botones cada 10 ms
  }
}

// Función para controlar el motor DC
void controlMotorDC(void *pvParameters) {
  while (1) {
    if (frenar) {
      digitalWrite(mod_motorA, LOW);
      pwmValue = 0;
      ledcWrite(0, pwmValue);
    } else if (acelerar) {
      digitalWrite(mod_motorA, LOW);
      if (pwmValue < PWM_MAX) {
        pwmValue += PWM_INCREMENT;
        if (pwmValue > PWM_MAX) pwmValue = PWM_MAX;
      }
      ledcWrite(0, pwmValue);
    } else {
      if (pwmValue > 0) {
        pwmValue -= PWM_INCREMENT;
        if (pwmValue < 0) pwmValue = 0;
      }
      ledcWrite(0, pwmValue);
    }
    vTaskDelay(DELAY_PWM / portTICK_PERIOD_MS);
  }
}

// Función para controlar el servomotor
void controlServoMotor(void *pvParameters) {
  while (1) {
    if (derecha) {
      ledcWrite(1, 6553); // 180 grados (2 ms)
    } else if (izquierda) {
      ledcWrite(1, 3276); // 0 grados (1 ms)
    } else {
      ledcWrite(1, 4915); // 90 grados (1.5 ms)
    }
    vTaskDelay(20 / portTICK_PERIOD_MS); // 20 ms para mantener la señal PWM
  }
}


void setup() {
  Serial.begin(115200);
  // Configuración de pines
  pinMode(mod_motorA, OUTPUT);
  pinMode(dc_motor_PWM, OUTPUT);
  pinMode(servo_motor, OUTPUT);

  pinMode(boton_acelerar, INPUT);
  pinMode(boton_frenar, INPUT);
  pinMode(boton_derecha, INPUT);
  pinMode(boton_izquierda, INPUT);

  // Configurar PWM para el motor DC
  ledcSetup(0, 5000, 8); // Canal 0, 5 kHz, resolución de 8 bits
  ledcAttachPin(dc_motor_PWM, 0);

  // Configurar PWM para el servomotor
  ledcSetup(1, 50, 16); // Canal 1, 50 Hz, resolución de 16 bits
  ledcAttachPin(servo_motor, 1);

  // Crear tareas paralelas
  xTaskCreatePinnedToCore(controlMotorDC, "Control Motor DC", 1000, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(controlServoMotor, "Control Servo", 1000, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(leerBotones, "Leer Botones", 1000, NULL, 1, NULL, 0);
}

void loop() {
  // No es necesario hacer nada en el loop principal
  Serial.print("PWM: ");
  Serial.print(pwmValue);
  delay(2000);

}
