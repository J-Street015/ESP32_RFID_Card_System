// Script for the Receiver ESP32. ESP32 connects to wifi and receives signal from RFID card reader. Then LED will light up
// Code was tested and works.

#include <WiFi.h>
#include <WebServer.h>

// WiFi credentials - replace with your actual credentials
const char* ssid = "NETWORK_SSID";
const char* password = "PASSWORD";

// LED Pin Configuration
#define LED_PIN 22

// Web server on port 80
WebServer server(80);

// LED state tracking
bool ledState = false;
unsigned long ledOnTime = 0;
const unsigned long LED_OFF_DELAY = 3000; // 3 seconds delay

void setup() {
  // Initialize serial communication
  Serial.begin(115200);

  // Configure LED pin as output
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW); // Start with LED off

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
  Serial.print("Receiver IP: ");
  Serial.println(WiFi.localIP());

  // Configure web server routes
  server.on("/led", handleLED);
  server.on("/", handleRoot);

  // Start web server
  server.begin();
}

void loop() {
  // Handle incoming HTTP requests
  server.handleClient();

  // Check if LED should be turned off after delay
  if (ledState && (millis() - ledOnTime >= LED_OFF_DELAY)) {
    digitalWrite(LED_PIN, LOW);
    ledState = false;
    Serial.println("LED turned off (timer expired)");
  }
}

void handleLED() {
  // Get the state parameter from URL
  if (server.hasArg("state")) {
    String state = server.arg("state");

    if (state == "on") {
      digitalWrite(LED_PIN, HIGH);
      ledState = true;
      ledOnTime = millis();
      Serial.println("LED turned on");
      server.send(200, "text/plain", "LED ON");
    } else if (state == "off") {
      digitalWrite(LED_PIN, LOW);
      ledState = false;
      Serial.println("LED turned off");
      server.send(200, "text/plain", "LED OFF");
    } else {
      server.send(400, "text/plain", "Invalid state");
    }
  } else {
    server.send(400, "text/plain", "Missing state parameter");
  }
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><title>ESP32 LED Control</title>";
  html += "<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<style>body{font-family:Arial,sans-serif;text-align:center;margin-top:50px;}";
  html += ".status{font-size:24px;padding:20px;border-radius:10px;margin:20px auto;max-width:300px;}";
  html += ".on{background-color:#4CAF50;color:white;}";
  html += ".off{background-color:#f44336;color:white;}</style></head><body>";
  html += "<h1>ESP32 LED Controller</h1>";
  html += "<div class='status " + String(ledState ? "on" : "off") + "'>";
  html += "LED is " + String(ledState ? "ON" : "OFF");
  html += "</div></body></html>";

  server.send(200, "text/html", html);
}
