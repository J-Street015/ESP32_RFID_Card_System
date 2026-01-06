// This script is for the ESP32 RFID card reader and transmits
// the message that the RFID card is presented.
// The receiver ESP32 should then trigger a LED lamp.
// Code was tested and works.

#include <WiFi.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <MFRC522.h>

// WiFi credentials - replace with your actual credentials
const char* ssid = "NETWORK_SSID";
const char* password = "PASSWORD";

// Receiver IP address - replace with the actual IP of your receiving ESP32
const char* receiver_ip = "http://192.168.xxx.xxx/led";

// RC522 Pin Configuration
#define RST_PIN 21
#define SS_PIN 5

// Initialize MFRC522 RFID reader
MFRC522 mfrc522(SS_PIN, RST_PIN);

// Previous card UID to detect card removal
String previousCardUID = "";

// Flag to track if card is currently present
bool cardPresent = false;

void setup() {
  // Initialize serial communication
  Serial.begin(115200);

  // Initialize SPI bus for RC522
  SPI.begin();

  // Initialize RFID reader
  mfrc522.PCD_Init();

  // Connect to WiFi
  WiFi.mode(WIFI_STA); //resets old WIFI settings
  WiFi.begin(ssid, password);

  // Wait for WiFi connection
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  // WiFi connection established message
  Serial.println(" WIFI connection established");
  Serial.print("Transmitter IP: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Check if WiFi is connected
  if (WiFi.status() == WL_CONNECTED) {

    // Look for new RFID cards
    if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {

      // Get the card's UID
      String cardUID = "";
      for (byte i = 0; i < mfrc522.uid.size; i++) {
        cardUID += String(mfrc522.uid.uidByte[i] < 0x10 ? "0" : "");
        cardUID += String(mfrc522.uid.uidByte[i], HEX);
      }
      cardUID.toUpperCase();

      // Only send request if this is a new card (not the same card re-detected)
      if (cardUID != previousCardUID) {
        Serial.println("Card detected: " + cardUID);

        // Send HTTP GET request to turn on LED
        sendHTTPRequest("on");

        previousCardUID = cardUID;
        cardPresent = true;
      }

      // Halt PICC to stop reading this card
      mfrc522.PICC_HaltA();
      mfrc522.PCD_StopCrypto1();

    } else {
      // No card present or card was removed
      if (cardPresent && !mfrc522.PICC_IsNewCardPresent()) {
        Serial.println("Card removed");

        // Send HTTP GET request to turn off LED after 3 seconds
        delay(3000);
        sendHTTPRequest("off");

        previousCardUID = "";
        cardPresent = false;
      }
    }
  } else {
    Serial.println("WiFi disconnected, attempting to reconnect...");
    WiFi.reconnect();
  }

  // Small delay to prevent excessive processing
  delay(100);
}

void sendHTTPRequest(String state) {
  HTTPClient http;

  // Create URL with LED state
  String url = String(receiver_ip) + "?state=" + state;

  Serial.print("Sending HTTP request: ");
  Serial.println(url);

  // Configure HTTP client
  http.begin(url);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  // Send GET request
  int httpCode = http.GET();

  // Check response
  if (httpCode > 0) {
    String payload = http.getString();
    Serial.println("HTTP Response code: " + String(httpCode));
    Serial.println("Response: " + payload);
  } else {
    Serial.println("HTTP Error: " + String(httpCode));
  }

  // Close connection
  http.end();
}

