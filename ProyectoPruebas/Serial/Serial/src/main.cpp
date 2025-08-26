#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h> // only for esp_wifi_set_channel()

#define CHANNEL 1
#define Tiempo_Transmision 100

// Pines de los botones
#define BTN_DER 4
#define BTN_IZQ 15
#define BTN_ACEL 34
#define BTN_FREN 39

// Estructura para enviar datos
typedef struct Mensaje {
    bool derecha;
    bool izquierda;
    bool acelerar;
    bool frenar;
} Mensaje;

esp_now_peer_info_t slave;
Mensaje myData;

//-------------------------------------------------- Estados del envío
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
    char macStr[18];
    snprintf(macStr, sizeof(macStr), "%02x:%02x:%02x:%02x:%02x:%02x",
             mac_addr[0], mac_addr[1], mac_addr[2],
             mac_addr[3], mac_addr[4], mac_addr[5]);
    Serial.print("Last Packet Sent to: ");
    Serial.println(macStr);
    Serial.print("Last Packet Send Status: ");
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
}

//-------------------------------------------------- Comunicación ESP-NOW
void InitESPNow() {
    WiFi.disconnect();
    if (esp_now_init() == ESP_OK) {
        Serial.println("ESPNow Init Success");
    } else {
        Serial.println("ESPNow Init Failed");
        ESP.restart();
    }
}

//-------------------------------------------------- Leer estados de los botones
void readButtonStates() {
    myData.derecha = digitalRead(BTN_DER);  // Lectura de botón derecha
    myData.izquierda = digitalRead(BTN_IZQ); // Lectura de botón izquierda
    myData.acelerar = digitalRead(BTN_ACEL); // Lectura de botón acelerar
    myData.frenar = digitalRead(BTN_FREN);   // Lectura de botón frenar
}

//-------------------------------------------------- Enviar datos
void sendData() {
    const uint8_t *peer_addr = slave.peer_addr;

    Serial.print("Sending: ");
    Serial.print(myData.derecha);
    Serial.print(", ");
    Serial.print(myData.izquierda);
    Serial.print(", ");
    Serial.print(myData.acelerar);
    Serial.print(", ");
    Serial.println(myData.frenar);

    esp_err_t result = esp_now_send(peer_addr, (uint8_t *)&myData, sizeof(myData));
    Serial.print("Send Status: ");
    if (result == ESP_OK) {
        Serial.println("Success");
    } else {
        Serial.println("Failed");
    }
}

//-------------------------------------------------- Iniciar WiFi
void wifi_init() {
    WiFi.mode(WIFI_STA);
    esp_wifi_set_channel(CHANNEL, WIFI_SECOND_CHAN_NONE);
    Serial.println("ESPNow/Basic/Master Example");
    Serial.print("STA MAC: ");
    Serial.println(WiFi.macAddress());
    Serial.print("STA CHANNEL ");
    Serial.println(WiFi.channel());
    InitESPNow();
    esp_now_register_send_cb(OnDataSent);
}

//-------------------------------------------------- Setup
void setup() {
    // Configurar pines de botones
    pinMode(BTN_DER, INPUT);
    pinMode(BTN_IZQ, INPUT);
    pinMode(BTN_ACEL, INPUT);
    pinMode(BTN_FREN, INPUT);

    Serial.begin(115200);
    wifi_init();
}

//-------------------------------------------------- Loop
void loop() {
    readButtonStates(); // Leer los estados de los botones
    sendData();         // Enviar los datos por ESP-NOW

    Serial.println("----------------------------------------");
    Serial.print("Derecha: "); Serial.println(myData.derecha);
    Serial.print("Izquierda: "); Serial.println(myData.izquierda);
    Serial.print("Acelerar: "); Serial.println(myData.acelerar);
    Serial.print("Frenar: "); Serial.println(myData.frenar);

    delay(Tiempo_Transmision); // Esperar antes del siguiente envío
}
