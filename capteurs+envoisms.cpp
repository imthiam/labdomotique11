#include <WiFi.h>

#include "Adafruit_MQTT.h"

#include "Adafruit_MQTT_Client.h"

#include <Adafruit_Sensor.h>
#include <Arduino.h>
#include <Wire.h>
#include <HTTPClient.h>

#include "Adafruit_BME680.h"

 
#define WLAN_SSID      "TP-Link_CCE3" //"imthiam"
#define WLAN_PASS      "64577807" //"12345678"


 
#define AIO_SERVER      "io.adafruit.com"

#define AIO_SERVERPORT  1883

//#define AIO_USERNAME    "imthiam"
//#define AIO_KEY         "aio_fRWG22Ul5x6UWwKvXEN50pNk8lNb"

#define AIO_USERNAME  "Mstpha"
#define AIO_KEY       "aio_Ztqa569lyjVboHBuRrjaHkmSh8tt"
#define PIR_PIN         27


#define SEALEVELPRESSURE_HPA (1013.25)

/*******************
 * Choose between I2C or SPI
 */
#define USE_I2C  // Comment this line to use SPI instead of I2C

#ifdef USE_I2C
// Connect "SCL" pin on the BME680 with GPIO 22 on the ESP32
// Connect "SDA" pin on the BME680 with GPIO 21 on the ESP32
Adafruit_BME680 bme;
#else
#define BME_SCK 14   // Connect "SCL" pin on the BME680 with GPIO 14 on the ESP32
#define BME_MISO 12  // Connect "SDO" pin on the BME680 with GPIO 12 on the ESP32
#define BME_MOSI 13  // Connect "SDA" pin on the BME680 with GPIO 13 on the ESP32
#define BME_CS 15    // Connect "CS"  pin on the BME680 with GPIO 15 on the ESP32
Adafruit_BME680 bme(BME_CS, BME_MOSI, BME_MISO, BME_SCK);
#endif
  
WiFiClient client;

Adafruit_MQTT_Client mqtt(&client, AIO_SERVER, AIO_SERVERPORT, AIO_USERNAME, AIO_KEY);

Adafruit_MQTT_Publish presenceFeed = Adafruit_MQTT_Publish(&mqtt, AIO_USERNAME "/feeds/presence");
Adafruit_MQTT_Publish tempFeed = Adafruit_MQTT_Publish(&mqtt, AIO_USERNAME "/feeds/temperature");

unsigned long lastPing = 0;
uint64_t sleepTime = 1000;

unsigned long lastPublish = 0;
 
void connectWiFi() {

  WiFi.begin(WLAN_SSID, WLAN_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.println("Retrying wifi connection");
    delay(300);}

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

   esp_err_t result = esp_sleep_enable_timer_wakeup(sleepTime);

  Serial.println(F("BME680 test"));

  if (!bme.begin()) {
      Serial.println("Could not find a valid BME680 sensor, check wiring!");
      while (1);
  }

  // Set up oversampling and filter initialization
  bme.setTemperatureOversampling(BME680_OS_8X);
  bme.setHumidityOversampling(BME680_OS_2X);
  bme.setPressureOversampling(BME680_OS_4X);
  bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
  bme.setGasHeater(320, 150);  // 320*C for 150 ms

  connectWiFi();

  connectMQTT();

}

const char* user = "59507524";    // Ton identifiant Free Mobile
const char* pass = "fScdl43xr7oTR3"; // Clé API Free
const char* messagefeu = "température dangereusement haute";
const char* messagebas = "température dangereusement basse";
const char* messagefeu1 = "La maison brule";
int a =0;

void tempcallback(int temp){
    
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
    
  a++;
}

int bme_temp(){
  if (!bme.performReading()) {
        Serial.println("Failed to perform reading :(");
        return -1;
    }
    int temp = bme.temperature;
    Serial.print("Temperature = ");
    Serial.print(temp);
    Serial.println(" *C");

    return (temp);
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
    int temp =  bme_temp();

    if (presenceFeed.publish(state ? "1" : "0") && tempFeed.publish(temp)) {

      Serial.print("Envoi Présence: "  );

      Serial.print(state);
      Serial.print(" et Température :");
      Serial.println(temp);

      tempcallback(temp);

    } else {

      Serial.println("Erreur d'envoi !");

    }

    esp_light_sleep_start();

  }

}
