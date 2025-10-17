#include <WiFi.h>

#include "Adafruit_MQTT.h"

#include "Adafruit_MQTT_Client.h"
 
#define WLAN_SSID       "imthiam"

#define WLAN_PASS       "12345678"
 
#define AIO_SERVER      "io.adafruit.com"

#define AIO_SERVERPORT  1883

#define AIO_USERNAME    "imthiam"

#define AIO_KEY         "aio_fRWG22Ul5x6UWwKvXEN50pNk8lNb"
 
#define PIR_PIN         27
 
WiFiClient client;

Adafruit_MQTT_Client mqtt(&client, AIO_SERVER, AIO_SERVERPORT, AIO_USERNAME, AIO_KEY);

Adafruit_MQTT_Publish presenceFeed = Adafruit_MQTT_Publish(&mqtt, AIO_USERNAME "/feeds/presence");
 
unsigned long lastPing = 0;

unsigned long lastPublish = 0;
 
void connectWiFi() {

  WiFi.begin(WLAN_SSID, WLAN_PASS);

  while (WiFi.status() != WL_CONNECTED) delay(300);

}
 
void connectMQTT() {

  int8_t ret;

  while ((ret = mqtt.connect()) != 0) {

    mqtt.disconnect();

    delay(5000);

  }

}
 
void setup() {

  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);

  connectWiFi();

  connectMQTT();

}
 
void loop() {

  if (!mqtt.connected()) connectMQTT();

  mqtt.processPackets(10);

  if (millis() - lastPing > 15000) {

    mqtt.ping();

    lastPing = millis();

  }
 
  if (millis() - lastPublish > 5000) {

    lastPublish = millis();

    int state = digitalRead(PIR_PIN);

    if (presenceFeed.publish(state ? "1" : "0")) {

      Serial.print("Présence envoyée: ");

      Serial.println(state);

    } else {

      Serial.println("Erreur d'envoi !");

    }

  }

}
