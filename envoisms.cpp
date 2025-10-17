#include <Arduino.h>
#include <driver/adc.h>

#define uS_TO_mS_FACTOR 1000ULL
#define TIME_TO_SLEEP   2000
#define LED_PIN         2
#define LDR_PIN         36

#define LDR_THRESHOLD   300

#include <WiFi.h>
#include <HTTPClient.h>

#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"

#define MQTT_SERVER "io.adafruit.com"
#define MQTT_SERVERPORT 1883  // use 8883 for SSL
#define IO_USERNAME "imthiam"
#define IO_KEY "aio_fRWG22Ul5x6UWwKvXEN50pNk8lNb"
WiFiClient client;

Adafruit_MQTT_Client mqtt(&client, MQTT_SERVER, MQTT_SERVERPORT, IO_USERNAME, IO_KEY);

Adafruit_MQTT_Subscribe temperature = Adafruit_MQTT_Subscribe(&mqtt, IO_USERNAME "/feeds/temperature");

//Adafruit_MQTT_Publish led_lastpub = Adafruit_MQTT_Publish(&mqtt, MQTT_USERNAME "/feeds/led/get");

void MQTT_connect();

const char* ssid = "iPhone de Mstph (2)";
const char* password = "cetrucestprive";

const char* user = "59507524";    // Ton identifiant Free Mobile
const char* pass = "fScdl43xr7oTR3"; // Clé API Free
const char* messagefeu = "température dangereusement haute";
const char* messagebas = "température dangereusement basse";
const char* messagefeu1 = "je brule";
uint64_t sleepTime = 1000000;
int a =0;

void tempcallback(char *data, uint16_t len){
  if (WiFi.status() == WL_CONNECTED ) {
    
  HTTPClient http;
  String url;
    if(a== 0){
       url = "https://smsapi.free-mobile.fr/sendmsg?user=" + String(user) + 
                "&pass=" + String(pass) + 
                "&msg=" + String(messagebas);

    }else if (a== 1)
    {
      url = "https://smsapi.free-mobile.fr/sendmsg?user=" + String(user) + 
                "&pass=" + String(pass) + 
                "&msg=" + String(messagefeu);
    }else if(a == 2){
      url = "https://smsapi.free-mobile.fr/sendmsg?user=" + String(user) + 
                "&pass=" + String(pass) + 
                "&msg=" + String(messagefeu1);
    }else{
      esp_light_sleep_start();
      return;
    }
    
    http.begin(url);
    int httpCode = http.GET();

    if (httpCode == 200) {
      Serial.println("✅ SMS envoyé avec succès !");
    } else {
      Serial.printf("⚠️ Erreur d'envoi, code HTTP : %d\n", httpCode);
    }

    http.end();
    
  }
  a++;
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);

  Serial.print("Connexion WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnecté au WiFi !");

  esp_err_t result = esp_sleep_enable_timer_wakeup(sleepTime);

  temperature.setCallback(tempcallback);
  mqtt.subscribe(&temperature);
  
  MQTT_connect();

}

void loop() {
   MQTT_connect();

  mqtt.processPackets(5000);
}

void MQTT_connect() {
    int8_t ret;
    // Stop if already connected.
    if (mqtt.connected()) {
        return;
    }
    Serial.print("Connecting to MQTT... ");
    uint8_t retries = 3;
    while ((ret = mqtt.connect()) != 0) {  // connect will return 0 for connected
        Serial.println(mqtt.connectErrorString(ret));
        Serial.println("Retrying MQTT connection in 5 seconds...");
        mqtt.disconnect();
        delay(5000);  // wait 5 seconds
        retries--;
        if (retries == 0) {
            // basically die and wait for WDT to reset me
            while (1);
        }
    }
    Serial.println("MQTT Connected!");
}

