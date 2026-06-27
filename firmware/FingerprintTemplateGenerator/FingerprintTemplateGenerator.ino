/*
 * Fingerprint Template Generator
 *
 * Purpose:
 * - Enroll a fingerprint on the AS608 sensor
 * - Store the enrolled model in the sensor
 * - Read the real 512-byte template back from the sensor
 * - Print the template as hex so it can be saved in SQL Server
 *
 * Board: ESP32 Dev Module
 * Sensor: AS608 / R307 / R503
 * Wiring:
 *   TX sensor -> ESP32 GPIO16 (RX2)
 *   RX sensor -> ESP32 GPIO17 (TX2)
 */

#include <HardwareSerial.h>
#include <Arduino.h>
#include "Adafruit_Fingerprint.h"

// Sensor serial port
HardwareSerial fingerprintSerial(2);
Adafruit_Fingerprint finger(&fingerprintSerial);

// ESP32 UART pins
static const int RX2_PIN = 16;
static const int TX2_PIN = 17;
static const uint32_t FINGERPRINT_BAUD = 57600;

// Template buffer: the sensor uploads 512 bytes of template data
uint8_t fingerprintTemplate[512];
int fingerprintTemplateLength = 0;

uint8_t waitForFingerCapture(const char* prompt);
bool exportStoredTemplate(uint16_t slotId);
void printHexByte(uint8_t value);

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("====================================");
  Serial.println("Fingerprint Template Generator");
  Serial.println("====================================");

  fingerprintSerial.begin(FINGERPRINT_BAUD, SERIAL_8N1, RX2_PIN, TX2_PIN);
  delay(100);

  Serial.println("Checking fingerprint sensor...");
  if (!finger.verifyPassword()) {
    Serial.println("Sensor not found or password mismatch.");
    while (true) {
      delay(1000);
    }
  }

  finger.getParameters();
  Serial.print("Sensor capacity: ");
  Serial.println(finger.capacity);
  Serial.print("Sensor template count: ");
  finger.getTemplateCount();
  Serial.println(finger.templateCount);

  Serial.println();
  Serial.println("This sketch will enroll one finger and print its template code.");
}

void loop() {
  finger.getTemplateCount();
  uint16_t slotId = finger.templateCount + 1;
  if (slotId < 1 || slotId > finger.capacity) {
    Serial.println("No free template slot available.");
    delay(2000);
    return;
  }

  Serial.println();
  Serial.print("Saving fingerprint into slot #");
  Serial.println(slotId);

  uint8_t captureMode = waitForFingerCapture("Place finger for capture 1");
  if (captureMode == 0) {
    delay(1000);
    return;
  }

  uint8_t p = 0;
  if (captureMode == 2) {
    p = finger.getImage();
    if (p != FINGERPRINT_OK) {
      Serial.print("Capture 1 failed: ");
      Serial.println(p);
      delay(1000);
      return;
    }
  }

  p = finger.image2Tz(1);
  if (p != FINGERPRINT_OK) {
    Serial.print("Image conversion 1 failed: ");
    Serial.println(p);
    delay(1000);
    return;
  }

  Serial.println("Remove finger, then place again...");
  delay(2500);

  captureMode = waitForFingerCapture("Place finger for capture 2");
  if (captureMode == 0) {
    delay(1000);
    return;
  }

  if (captureMode == 2) {
    p = finger.getImage();
    if (p != FINGERPRINT_OK) {
      Serial.print("Capture 2 failed: ");
      Serial.println(p);
      delay(1000);
      return;
    }
  }

  p = finger.image2Tz(2);
  if (p != FINGERPRINT_OK) {
    Serial.print("Image conversion 2 failed: ");
    Serial.println(p);
    delay(1000);
    return;
  }

  p = finger.createModel();
  if (p != FINGERPRINT_OK) {
    Serial.print("createModel failed: ");
    Serial.println(p);
    if (p == FINGERPRINT_ENROLLMISMATCH) {
      Serial.println("Fingerprints did not match.");
    }
    delay(1000);
    return;
  }

  p = finger.storeModel(slotId);
  if (p != FINGERPRINT_OK) {
    Serial.print("storeModel failed: ");
    Serial.println(p);
    delay(1000);
    return;
  }

  Serial.print("Stored template in slot #");
  Serial.println(slotId);

  if (!exportStoredTemplate(slotId)) {
    Serial.println("Template export failed.");
    delay(2000);
    return;
  }

  Serial.println();
  Serial.println("Template export complete.");
  Serial.println("Copy the hex string from fingerprint_template into SQL Server.");
  Serial.println();

  delay(10000);
}

uint8_t waitForFingerCapture(const char* prompt) {
  Serial.println();
  Serial.println(prompt);
  Serial.println("Place finger now or press '#' to begin.");

  unsigned long start = millis();
  while (millis() - start < 30000) {
    if (Serial.available()) {
      char c = Serial.read();
      if (c == '#' || c == '\n' || c == '\r') {
        return 2;
      }
    }

    uint8_t p = finger.getImage();
    if (p == FINGERPRINT_OK) {
      return 1;
    }

    delay(100);
  }

  Serial.println("Timed out waiting for finger.");
  return 0;
}

bool exportStoredTemplate(uint16_t slotId) {
  Serial.println();
  Serial.print("Loading slot #");
  Serial.println(slotId);

  uint8_t p = finger.loadModel(slotId);
  if (p != FINGERPRINT_OK) {
    Serial.print("loadModel failed: ");
    Serial.println(p);
    return false;
  }

  p = finger.getModel();
  if (p != FINGERPRINT_OK) {
    Serial.print("getModel failed: ");
    Serial.println(p);
    return false;
  }

  // Sensor sends 2 data packets, 267 bytes each, total 534 bytes.
  uint8_t bytesReceived[534];
  memset(bytesReceived, 0xFF, sizeof(bytesReceived));

  uint32_t startTime = millis();
  int index = 0;
  while (index < (int)sizeof(bytesReceived) && (millis() - startTime) < 20000) {
    if (fingerprintSerial.available()) {
      bytesReceived[index++] = fingerprintSerial.read();
    }
  }

  if (index < 534) {
    Serial.print("Template upload incomplete, bytes read: ");
    Serial.println(index);
    return false;
  }

  int packetIndex = 9;
  int templateIndex = 0;

  memcpy(fingerprintTemplate + templateIndex, bytesReceived + packetIndex, 256);
  packetIndex += 256 + 2;
  templateIndex += 256;
  packetIndex += 9;
  memcpy(fingerprintTemplate + templateIndex, bytesReceived + packetIndex, 256);
  fingerprintTemplateLength = 512;

  Serial.println();
  Serial.print("{\"slot\":");
  Serial.print(slotId);
  Serial.print(",\"fingerprint_template\":\"");

  for (int i = 0; i < fingerprintTemplateLength; i++) {
    printHexByte(fingerprintTemplate[i]);
  }

  Serial.println("\"}");

  return true;
}

void printHexByte(uint8_t value) {
  if (value < 16) {
    Serial.print('0');
  }
  Serial.print(value, HEX);
}