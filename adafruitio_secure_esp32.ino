#include <ESP32Servo.h>
#include "AdafruitIO_WiFi.h"

// ========== CONFIGURATION WIFI ==========
#define WIFI_SSID       "imthiam"
#define WIFI_PASS       "12345678"

// ========== CONFIGURATION ADAFRUIT IO ==========
#define IO_USERNAME  "imthiam"
#define IO_KEY       "aio_fRWG22Ul5x6UWwKvXEN50pNk8lNb"

AdafruitIO_WiFi io(IO_USERNAME, IO_KEY, WIFI_SSID, WIFI_PASS);

// Feeds Adafruit IO
AdafruitIO_Feed *rgb_feed = io.feed("rgb");
AdafruitIO_Feed *servo_feed = io.feed("servo");

// ========== CONFIGURATION SERVO ==========
#define PIN_SG90 22           // GPIO 22 - Signal Servo
#define SERVO_MIN_PULSE 500   // µs
#define SERVO_MAX_PULSE 2400  // µs
#define SERVO_FREQ 50         // Hz

Servo sg90;

// ========== CONFIGURATION LED RGB ==========
#define RED_PIN 5             // GPIO 5 - Pin Rouge
#define GREEN_PIN 6           // GPIO 6 - Pin Vert
#define BLUE_PIN 7            // GPIO 7 - Pin Bleu

// ========== CONFIGURATION I2C (optionnel pour extension) ==========
#define I2C_SDA 21            // GPIO 21 - I2C SDA
#define I2C_SCL 20            // GPIO 20 - I2C SCL
#define PCA9685_ADDR 0x40     // Adresse I2C du PCA9685 (si utilisé)

// ========== VARIABLES ==========
int currentRed = 0;
int currentGreen = 0;
int currentBlue = 0;
int currentAngle = 90;

void setup() {
  Serial.begin(115200);
  delay(100);
  
  Serial.println("\n\n=== Démarrage ESP32 ===");
  
  // ===== Configuration Servo =====
  Serial.println("Initialisation Servo...");
  sg90.setPeriodHertz(SERVO_FREQ);
  sg90.attach(PIN_SG90, SERVO_MIN_PULSE, SERVO_MAX_PULSE);
  sg90.write(90);  // Position initiale
  currentAngle = 90;
  Serial.println("✓ Servo initialisé (GPIO 22)");
  
  // ===== Configuration LED RGB =====
  Serial.println("Initialisation LED RGB...");
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  setColor(0, 0, 0);  // LED éteinte
  Serial.println("✓ LED RGB initialisée (GPIO 5, 6, 7)");
  
  // ===== Connexion Adafruit IO =====
  Serial.println("\nConnexion à Adafruit IO...");
  Serial.print("Username: ");
  Serial.println(IO_USERNAME);
  
  io.connect();
  
  // Enregistrer les callbacks
  rgb_feed->onMessage(handleRGBMessage);
  servo_feed->onMessage(handleServoMessage);
  
  // Attendre la connexion
  int timeout = 0;
  while (io.status() < AIO_CONNECTED && timeout < 20) {
    Serial.print(".");
    delay(500);
    timeout++;
  }
  
  if (io.status() >= AIO_CONNECTED) {
    Serial.println("\n✓ Connecté à Adafruit IO!");
    Serial.print("Feeds: ");
    Serial.println(IO_USERNAME);
    Serial.println("  - rgb");
    Serial.println("  - servo");
  } else {
    Serial.println("\n✗ Erreur de connexion!");
  }
  
  // Test LED
  Serial.println("\nTest LED RGB...");
  setColor(255, 0, 0);
  delay(200);
  setColor(0, 255, 0);
  delay(200);
  setColor(0, 0, 255);
  delay(200);
  setColor(0, 0, 0);
  
  Serial.println("\n=== Prêt ===\n");
}

void loop() {
  io.run();
  
  // Afficher l'état de connexion
  if (io.status() >= AIO_CONNECTED) {
    // Connecté
  } else {
    Serial.println("Reconnexion...");
    io.connect();
  }
  
  delay(100);
}

// ========== FONCTION CONTRÔLE LED RGB ==========
void setColor(int redValue, int greenValue, int blueValue) {
  // Limiter les valeurs entre 0 et 255
  redValue = constrain(redValue, 0, 255);
  greenValue = constrain(greenValue, 0, 255);
  blueValue = constrain(blueValue, 0, 255);
  
  analogWrite(RED_PIN, redValue);
  analogWrite(GREEN_PIN, greenValue);
  analogWrite(BLUE_PIN, blueValue);
  
  currentRed = redValue;
  currentGreen = greenValue;
  currentBlue = blueValue;
  
  Serial.print("[LED RGB] R:");
  Serial.print(redValue);
  Serial.print(" G:");
  Serial.print(greenValue);
  Serial.print(" B:");
  Serial.println(blueValue);
}

// ========== CALLBACK RGB ==========
void handleRGBMessage(AdafruitIO_Data *data) {
  String message = data->toString();
  message.trim();
  
  Serial.print("[RGB Message] ");
  Serial.println(message);
  
  // Format "R,G,B" exemple: "255,0,0"
  if (message.indexOf(',') > 0) {
    int r = message.substring(0, message.indexOf(',')).toInt();
    String temp = message.substring(message.indexOf(',') + 1);
    int g = temp.substring(0, temp.indexOf(',')).toInt();
    int b = temp.substring(temp.indexOf(',') + 1).toInt();
    
    setColor(r, g, b);
  }
  // Couleurs nommées
  else if (message == "RED") {
    setColor(255, 0, 0);
  }
  else if (message == "GREEN") {
    setColor(0, 255, 0);
  }
  else if (message == "BLUE") {
    setColor(0, 0, 255);
  }
  else if (message == "YELLOW") {
    setColor(255, 255, 0);
  }
  else if (message == "CYAN") {
    setColor(0, 255, 255);
  }
  else if (message == "MAGENTA") {
    setColor(255, 0, 255);
  }
  else if (message == "WHITE") {
    setColor(255, 255, 255);
  }
  else if (message == "PURPLE") {
    setColor(170, 0, 255);
  }
  else if (message == "ORANGE") {
    setColor(255, 165, 0);
  }
  else if (message == "OFF") {
    setColor(0, 0, 0);
  }
}

// ========== CALLBACK SERVO ==========
void handleServoMessage(AdafruitIO_Data *data) {
  int angle = data->toInt();
  
  Serial.print("[Servo Message] Angle: ");
  Serial.println(angle);
  
  if (angle >= 0 && angle <= 180) {
    sg90.write(angle);
    currentAngle = angle;
    
    Serial.print("✓ Servo positionné à ");
    Serial.print(angle);
    Serial.println("°");
  } else {
    Serial.print("✗ Angle invalide: ");
    Serial.println(angle);
  }
}

// ========== FONCTION DEBUG ==========
void printStatus() {
  Serial.println("\n=== STATUS ===");
  Serial.print("WiFi: ");
  Serial.println(io.status() >= AIO_CONNECTED ? "Connecté" : "Déconnecté");
  Serial.print("LED RGB: R=");
  Serial.print(currentRed);
  Serial.print(" G=");
  Serial.print(currentGreen);
  Serial.print(" B=");
  Serial.println(currentBlue);
  Serial.print("Servo: ");
  Serial.print(currentAngle);
  Serial.println("°");
  Serial.println("==============\n");
}