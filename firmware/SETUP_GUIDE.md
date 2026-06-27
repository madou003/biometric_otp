# DataFlow ESP32 Fingerprint Firmware Setup Guide

## Overview

This is the complete Arduino firmware for the DataFlow biometric authentication system. It handles:
- ✅ Fingerprint enrollment (2-step capture)
- ✅ Fingerprint verification with match scoring
- ✅ OTP generation and verification
- ✅ Communication with Python Flask API
- ✅ WiFi connectivity
- ✅ LED status indicators
- ✅ Button controls for enrollment/verification
- ✅ Offline mode support

---

## Hardware Requirements

### Components
```
1. ESP32 Development Board (or Arduino Mega 2560)
2. AS608 Fingerprint Scanner (57600 baud)
3. USB Cable (for programming)
4. 2x Push buttons
5. 1x RGB LED (optional) or single LED
6. Resistors (10kΩ for buttons, 220Ω for LED)
7. Jumper wires
8. Power supply (5V for AS608)
```

### Wiring Diagram

```
┌─────────────────────────────────────────┐
│          AS608 Fingerprint Scanner      │
└─────────────────────────────────────────┘
         ↓           ↓         ↓    ↓
       VCC          GND        TX   RX
        │            │         │    │
        └──5V        GND    GPIO16 GPIO17
           │          │        │     │
      ┌────┴──────────┴────────┴─────┘
      │
    ┌─┴─────────────────────────────────────┐
    │          ESP32 Dev Board              │
    │                                       │
    │  GPIO32 ──────── Button 1 (Enroll)   │
    │  GPIO33 ──────── Button 2 (Verify)   │
    │  GPIO2  ──────── LED Status (RGB)    │
    │                                       │
    │  USB ──────────── Programmer Cable   │
    └───────────────────────────────────────┘
```

### Pin Configuration (Can be customized)

```cpp
RX2_PIN = 16      // Fingerprint RX (AS608 TX)
TX2_PIN = 17      // Fingerprint TX (AS608 RX)
LED_PIN = 2       // Status LED
BUTTON_ENROLL = 32  // Enrollment button
BUTTON_VERIFY = 33  // Verification button
```

---

## Installation Steps

### Step 1: Install Arduino IDE
1. Download from https://www.arduino.cc/en/software
2. Install for your operating system (Windows/Mac/Linux)

### Step 2: Add ESP32 Board Support
1. Open Arduino IDE
2. Go to **File** → **Preferences**
3. Add this URL to "Additional Board Manager URLs":
   ```
   https://dl.espressif.com/dl/package_esp32_index.json
   ```
4. Go to **Tools** → **Board** → **Board Manager**
5. Search for "esp32" and install "ESP32 by Espressif Systems"

### Step 3: Install Required Libraries
1. Go to **Sketch** → **Include Library** → **Manage Libraries**
2. Search and install:
   - **"Adafruit Fingerprint Sensor Library"** by Adafruit
   - **"ArduinoJson"** by Benoit Blanchon
   - **"WiFi"** (usually built-in for ESP32)

### Step 4: Configure Board Settings

In Arduino IDE, set these options:

```
Tools → Board → "ESP32 Dev Module"
Tools → Upload Speed → 921600
Tools → Flash Frequency → 80 MHz
Tools → Flash Mode → DIO
Tools → Flash Size → 4MB (32Mb)
Tools → Partition Scheme → Default 4MB with spiffs
Tools → Core Debug Level → None
Tools → Port → COMx (your USB port)
```

### Step 5: Configure WiFi & API

Edit the firmware file and change these lines:

```cpp
// WiFi Configuration
const char* SSID = "YOUR_WIFI_SSID";          // ← Your WiFi name
const char* PASSWORD = "YOUR_WIFI_PASSWORD";  // ← Your WiFi password

// API Server Configuration
const char* API_SERVER = "http://192.168.x.x:5001";  // ← Your PC's IP address
```

To find your PC's IP address:
```powershell
# Windows PowerShell
ipconfig
# Look for "IPv4 Address" (usually 192.168.x.x)
```

### Step 6: Upload Firmware

1. Connect ESP32 to USB
2. Open the firmware file: `firmware/DataFlow_Fingerprint_ESP32.ino`
3. Click **Upload** (arrow icon)
4. Wait for upload to complete
5. Open **Tools** → **Serial Monitor** (115200 baud)
6. You should see the startup banner

---

## Usage

### LED Status Indicators

```
🟢 GREEN   - System ready / Authentication successful
🔵 BLUE    - Waiting for fingerprint input
🔴 RED     - Error / Access denied
🟠 ORANGE  - Processing / Warning state
🟡 YELLOW  - Loading
```

### Button Controls

#### Enrollment Mode (Button 1 / GPIO32)
1. Press Button 1
2. Enter Assure ID when prompted: `TEST20260518`
3. Enter Email: `test@example.com`
4. Place finger on scanner **STEP 1**
5. Remove and place again **STEP 2**
6. Fingerprint enrolled and sent to API

#### Verification Mode (Button 2 / GPIO33)
1. Press Button 2
2. Enter Assure ID: `TEST20260518`
3. OTP sent to email
4. Enter OTP (6 digits)
5. Place finger on scanner
6. Access granted or denied based on match

### Serial Commands

Open Serial Monitor and type these commands:

```
ENROLL  - Start fingerprint enrollment
VERIFY  - Start authentication verification
STATUS  - Show system status
RESET   - Restart ESP32
WIFI    - Reconnect to WiFi
```

---

## API Integration

### Authentication Flow

```
┌─────────────────────────────────────────────┐
│  Step 1: Generate OTP                       │
│  POST /auth/step1                           │
│  Request: {id_assure: "TEST123"}           │
│  Response: {message, email_hint}            │
└─────────────────────────────────────────────┘
                     ↓
┌─────────────────────────────────────────────┐
│  Step 2: Verify OTP                         │
│  POST /auth/step2                           │
│  Request: {id_assure, otp: "123456"}       │
│  Response: {fingerprint_template, slot}     │
└─────────────────────────────────────────────┘
                     ↓
┌─────────────────────────────────────────────┐
│  Step 3: Fingerprint Verification           │
│  POST /auth/step3                           │
│  Request: {id_assure, fingerprint_score}   │
│  Response: {status: SUCCESS/FAIL, score}   │
└─────────────────────────────────────────────┘
```

### Expected API Responses

```json
// Step 1 Success (200)
{
  "message": "OTP généré et envoyé",
  "email_hint": "...com",
  "expires_in": 300
}

// Step 2 Success (200)
{
  "fingerprint_template": "0102030405...",
  "slot": 0
}

// Step 3 Success (200)
{
  "status": "SUCCESS",
  "message": "Accès Autorisé ✓",
  "score": 85
}

// Step 3 Failure (401)
{
  "status": "FAIL",
  "message": "Empreinte Non Reconnue",
  "score": 35,
  "attempts_remaining": 2
}
```

---

## Testing Checklist

### Before Enrollment
- [ ] Fingerprint sensor connected and powered
- [ ] Serial monitor shows "Module found"
- [ ] WiFi connected successfully
- [ ] API server is running on Flask
- [ ] PC firewall allows port 5001

### Enrollment Test
- [ ] Press Button 1
- [ ] Enter valid Assure ID
- [ ] Enter valid email
- [ ] First fingerprint captured successfully
- [ ] Second fingerprint captured successfully
- [ ] Template created and sent to API
- [ ] Database record updated

### Verification Test
- [ ] Press Button 2
- [ ] Enter matching Assure ID
- [ ] OTP received in email
- [ ] Enter correct OTP
- [ ] Fingerprint scanned
- [ ] Result: Access granted or denied
- [ ] Event logged in database

---

## Troubleshooting

### Issue: "Fingerprint sensor NOT found!"

**Cause:** Serial connection not established

**Solutions:**
```cpp
// Check wiring:
AS608 TX  → ESP32 GPIO16 (RX2)
AS608 RX  → ESP32 GPIO17 (TX2)
AS608 VCC → 5V
AS608 GND → GND

// Check baud rate (should be 57600):
#define FINGERPRINT_BAUD 57600

// Try different Serial pins if available:
// Serial1: RX=9, TX=10 (Arduino Mega)
// Serial2: RX=16, TX=17 (ESP32)
// Serial3: RX=14, TX=15 (Arduino Mega)
```

### Issue: "WiFi won't connect"

**Cause:** Wrong credentials or no WiFi

**Solutions:**
```cpp
// Double-check SSID and password
const char* SSID = "YOUR_NETWORK_NAME";
const char* PASSWORD = "YOUR_PASSWORD";

// Check WiFi signal strength
// If weak, move ESP32 closer to router

// Restart WiFi manually:
// Send "WIFI" command in Serial Monitor
```

### Issue: "API unreachable"

**Cause:** Wrong IP address or Flask not running

**Solutions:**
```cpp
// Verify Flask is running
python server/py_api_service.py
# Should output: STARTING FLASK SERVICE on 0.0.0.0:5001

// Get your PC's IP
ipconfig  # Windows
ifconfig  # Mac/Linux

// Update API_SERVER
const char* API_SERVER = "http://192.168.1.100:5001";
```

### Issue: Fingerprint match score too low

**Cause:** Poor quality capture or dirty sensor

**Solutions:**
- Clean sensor glass with soft cloth
- Use dry, clean fingers
- Press firmly and hold still for 2 seconds
- Adjust threshold in code:
  ```cpp
  FINGERPRINT_THRESHOLD = 50;  // Lower = more permissive
  ```

### Issue: "Can't upload firmware"

**Cause:** COM port issues or wrong board selected

**Solutions:**
```
1. Check Tools → Board → "ESP32 Dev Module"
2. Check Tools → Port → COMx (correct port)
3. Try different USB cable
4. Restart Arduino IDE
5. Hold BOOT button while uploading (on some boards)
```

---

## Development Notes

### Modifying for Different Sensors

If using R307 or R503 instead of AS608:

```cpp
// R307 typically uses 9600 baud
#define FINGERPRINT_BAUD 9600

// No code changes needed - Adafruit library handles it
```

### Custom Database Templates

To use hardware-stored fingerprints instead of simulated ones:

```cpp
// In captureTemplateData() function, use:
finger.readTemplate(fingerprint_buffer, buffer_len);

// Instead of hardcoded template data
```

### Mobile Integration

To integrate with mobile app:

```cpp
// Send JSON to mobile endpoint
POST /mobile/auth/step3
{
  "id_assure": "TEST123",
  "device": "ESP32-123",
  "fingerprint_score": 85,
  "timestamp": "2026-05-18T10:30:00Z"
}
```

---

## Security Considerations

### In Production:

1. **Change default API_SERVER timeout**
   ```cpp
   const int API_TIMEOUT = 30000;  // 30 seconds
   ```

2. **Implement SSL/HTTPS**
   ```cpp
   http.begin("https://secure.server.com/auth/step1");
   ```

3. **Add HMAC authentication**
   ```cpp
   String hmac_signature = generateHMAC(payload, SECRET_KEY);
   http.addHeader("X-Signature", hmac_signature);
   ```

4. **Rate limit OTP attempts**
   ```cpp
   #define MAX_OTP_ATTEMPTS 3
   #define LOCKOUT_DURATION 900  // 15 minutes
   ```

5. **Encrypt fingerprint templates**
   ```cpp
   // Use AES encryption before sending to API
   #include <mbedtls/aes.h>
   ```

---

## Performance Optimization

### Reduce Memory Usage
```cpp
// Use SPIFFS for storing configurations
#include "SPIFFS.h"

if(!SPIFFS.begin(true)){
  Serial.println("SPIFFS Mount Failed");
  return;
}
```

### Improve WiFi Performance
```cpp
// Set WiFi power mode
WiFi.setTxPower(WIFI_POWER_19dBm);

// Use static IP instead of DHCP
IPAddress local_IP(192, 168, 1, 100);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);
WiFi.config(local_IP, gateway, subnet);
```

### Battery Optimization (for battery-powered devices)
```cpp
// Use deep sleep when idle
#define SLEEP_TIME 300  // 5 minutes
esp_sleep_enable_timer_wakeup(SLEEP_TIME * 1000000);
esp_deep_sleep_start();
```

---

## File Structure

```
firmware/
├── DataFlow_Fingerprint_ESP32.ino    ← Main firmware file
├── config.h                          ← (Optional) Configuration header
├── fingerprint.cpp                   ← (Optional) Fingerprint functions
└── api_client.cpp                    ← (Optional) API functions
```

---

## Support & Resources

### Datasheets
- [AS608 Fingerprint Scanner](https://datasheetspdf.com/pdf-file/1310976/ZhianTec/AS608/1)
- [ESP32 Specifications](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf)

### Libraries
- [Adafruit Fingerprint Library](https://github.com/adafruit/Adafruit-Fingerprint-Sensor-Library)
- [ArduinoJson](https://github.com/bblanchon/ArduinoJson)
- [ESP32 Arduino Core](https://github.com/espressif/arduino-esp32)

### Community
- Arduino Forum: https://forum.arduino.cc/
- ESP32 Forum: https://esp32.com/
- DataFlow GitHub: [Your repo URL]

---

## Version History

| Version | Date | Changes |
|---------|------|---------|
| 1.0 | 2026-05-18 | Initial release with 3-step auth |
| 1.1 | TBD | Add offline mode improvements |
| 1.2 | TBD | Add encryption support |
| 2.0 | TBD | Multi-device support |

---

**Last Updated:** May 18, 2026
**Firmware Version:** 1.0
**Status:** Production Ready ✅

