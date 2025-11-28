// UNO R4 WiFi – Flying fish via WiFi HTTP

#include <Arduino_LED_Matrix.h>
#include <WiFiS3.h>
#include "arduino_secrets.h"   // define SECRET_SSID och SECRET_PASS

// --- WiFi ---
char ssid[] = SECRET_SSID;
char pass[] = SECRET_PASS;
int status = WL_IDLE_STATUS;
WiFiServer server(80);

// --- Fish I/O pins ---
const uint8_t PIN_RIGHT = 2;  // "turn right" output
const uint8_t PIN_LEFT  = 3;  // "turn left"  output

ArduinoLEDMatrix matrix;

// ---------- LED matrix helpers (12x8) ----------
static inline void setPixel(uint32_t frame[3], uint8_t c, uint8_t r) {
  if (c >= 12 || r >= 8) return;
  uint8_t word = c / 4;                 // 0..2
  uint8_t byteInWord = c % 4;           // 0..3
  uint8_t bitPos = byteInWord * 8 + r;  // LSB = top row
  frame[word] |= (1u << bitPos);
}

void matrixShowCount(uint8_t n) {
  uint32_t frame[3] = {0, 0, 0};
  for (uint8_t i = 0; i < n && i < 8; ++i) setPixel(frame, 0, i);
  matrix.loadFrame(frame);
}

// ---------- Direction "enum" som bara värden ----------
const uint8_t DIR_STOP    = 0;
const uint8_t DIR_LEFT    = 1;
const uint8_t DIR_RIGHT   = 2;
const uint8_t DIR_FORWARD = 3;

uint8_t currentDirection = DIR_STOP;
unsigned long lastCommandMs = 0;

// Stop if we don't receive a commando in 1 second 
const unsigned long COMMAND_TIMEOUT_MS = 1000;  

// ---------- Motor control (non-blocking) ----------

void applyDirection(uint8_t dir) {
  switch (dir) {
    case DIR_LEFT:
      Serial.println(F("→ left (continuous)"));
      digitalWrite(PIN_LEFT, HIGH);
      digitalWrite(PIN_RIGHT, LOW);
      break;
    case DIR_RIGHT:
      Serial.println(F("→ right (continuous)"));
      digitalWrite(PIN_LEFT, LOW);
      digitalWrite(PIN_RIGHT, HIGH);
      break;
    case DIR_FORWARD:
      Serial.println(F("→ forward (continuous)"));
      digitalWrite(PIN_LEFT, HIGH);
      digitalWrite(PIN_RIGHT, HIGH);
      break;
    case DIR_STOP:
    default:
      Serial.println(F("→ stop"));
      digitalWrite(PIN_LEFT, LOW);
      digitalWrite(PIN_RIGHT, LOW);
      break;
  }
}

// Called in loop() every round
void updateMotion() {
  unsigned long now = millis();

  // Timeout: if no commando received for a while then STOP
  if (currentDirection != DIR_STOP &&
      (now - lastCommandMs > COMMAND_TIMEOUT_MS)) {
    currentDirection = DIR_STOP;
    applyDirection(currentDirection);
  }
}

// ---------- WiFi status print ----------
void printWifiStatus() {
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());

  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);

  Serial.print("Open a browser to: http://");
  Serial.println(ip);
}

// ---------- Setup ----------
void setup() {
  pinMode(PIN_RIGHT, OUTPUT);
  pinMode(PIN_LEFT,  OUTPUT);
  digitalWrite(PIN_RIGHT, LOW);
  digitalWrite(PIN_LEFT,  LOW);

  matrix.begin();
  matrixShowCount(1);  // 1 LED = boot

  Serial.begin(115200);
  while (!Serial) { ; }

  Serial.println(F("UNO R4 WiFi – Fish HTTP controller starting (non-blocking)…"));

  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Communication with WiFi module failed!");
    matrixShowCount(2);
    while (true) { delay(1000); }
  }

  String fv = WiFi.firmwareVersion();
  if (fv < WIFI_FIRMWARE_LATEST_VERSION) {
    Serial.println("Please upgrade the WiFi firmware.");
  }

  matrixShowCount(2);   // Try connecting
  while (status != WL_CONNECTED) {
    Serial.print("Attempting to connect to SSID: ");
    Serial.println(ssid);
    status = WiFi.begin(ssid, pass);
    delay(10000);
  }

  server.begin();
  printWifiStatus();
  matrixShowCount(3);   // WiFi OK

  currentDirection = DIR_STOP;
  applyDirection(currentDirection);
  lastCommandMs = millis();
}

// ---------- Loop: HTTP-server and motion update ----------
void loop() {
  WiFiClient client = server.available();

  if (client) {
    Serial.println("New client");
    String currentLine = "";
    bool requestHandled = false;

    matrixShowCount(4);
    delay(50);
    matrixShowCount(3);

    while (client.connected()) {
      if (client.available()) {
        char c = client.read();

        if (c == '\n') {
          if (currentLine.length() == 0) {
            client.println("HTTP/1.1 200 OK");
            client.println("Content-Type: text/html");
            client.println("Connection: close");
            client.println();
            client.println("<!DOCTYPE html><html><body>");
            client.println("<h1>UNO R4 Fish Controller</h1>");
            client.println("<p><a href=\"/F\">FORWARD</a></p>");
            client.println("<p><a href=\"/L\">LEFT</a></p>");
            client.println("<p><a href=\"/R\">RIGHT</a></p>");
            client.println("<p><a href=\"/S\">STOP</a></p>");
            client.println("</body></html>");
            client.println();
            break;
          } else {
            currentLine = "";
          }
        } else if (c != '\r') {
          currentLine += c;

          if (!requestHandled && currentLine.startsWith("GET /")) {
            if (currentLine.startsWith("GET /F")) {
              currentDirection = DIR_FORWARD;
              lastCommandMs = millis();
              applyDirection(currentDirection);
              requestHandled = true;
            } else if (currentLine.startsWith("GET /L")) {
              currentDirection = DIR_LEFT;
              lastCommandMs = millis();
              applyDirection(currentDirection);
              requestHandled = true;
            } else if (currentLine.startsWith("GET /R")) {
              currentDirection = DIR_RIGHT;
              lastCommandMs = millis();
              applyDirection(currentDirection);
              requestHandled = true;
            } else if (currentLine.startsWith("GET /S")) {
              currentDirection = DIR_STOP;
              lastCommandMs = millis();
              applyDirection(currentDirection);
              requestHandled = true;
            }
          }
        }
      }

      updateMotion();
    }

    client.stop();
    Serial.println("Client disconnected");
  }

  updateMotion();
}
