# DataFlow ESP32 Quick Reference Card

## Quick Wiring

```
AS608 → ESP32
VCC  → 5V
GND  → GND
TX   → GPIO16 (RX2)
RX   → GPIO17 (TX2)

Button 1 (ENROLL) → GPIO 32
Button 2 (VERIFY) → GPIO 33
LED Status → GPIO 2
```

## Quick Configuration

```cpp
// In firmware code:
const char* SSID = "YourWiFi";
const char* PASSWORD = "YourPassword";
const char* API_SERVER = "http://192.168.1.100:5001";  // Your PC IP
```

## Serial Monitor Commands

```
115200 baud

ENROLL   → Start fingerprint enrollment
VERIFY   → Start fingerprint verification
STATUS   → Show system status
RESET    → Restart ESP32
WIFI     → Reconnect WiFi
```

## LED Status

| Color  | Meaning |
|--------|---------|
| 🟢 GREEN  | Ready / Success |
| 🔵 BLUE   | Scanning fingerprint |
| 🔴 RED    | Error / Access denied |
| 🟠 ORANGE | Processing |

## Enrollment Process

```
1. Press Button 1
2. Enter ID: TEST20260518
3. Enter Email: test@example.com
4. Place finger on scanner (Step 1)
5. Remove finger, place again (Step 2)
6. ✅ Enrolled!
```

## Verification Process

```
1. Press Button 2
2. Enter ID: TEST20260518
3. Enter OTP from email: 123456
4. Place finger on scanner
5. ✅ Access Granted / ❌ Access Denied
```

## Troubleshooting Quick Fixes

| Problem | Solution |
|---------|----------|
| Sensor not found | Check RX/TX wiring (GPIO16/17) |
| WiFi won't connect | Verify SSID/password spelling |
| API unreachable | Check Flask server is running on PC |
| Upload fails | Select correct board (ESP32 Dev Module) |
| Low match score | Clean sensor, use dry finger |

## Key Files

```
firmware/
├── DataFlow_Fingerprint_ESP32.ino  ← Main code
├── SETUP_GUIDE.md                  ← Full setup instructions
└── QUICK_REFERENCE.md              ← This file
```

## Test Checklist

- [ ] Sensor initialized ✓
- [ ] WiFi connected ✓
- [ ] API responding ✓
- [ ] Enrollment successful ✓
- [ ] Verification working ✓

## Default Pin Layout (ESP32)

```
         USB
          ↓
[GND] [5V] [GPIO17-TX2] [GPIO16-RX2]
   ↓    ↓        ↓             ↓
  AS608 VCC      RX            TX
  
[GPIO32] → Button ENROLL
[GPIO33] → Button VERIFY
[GPIO2]  → LED Status
```

## API Endpoints

```
POST /auth/step1     → Generate OTP
POST /auth/step2     → Verify OTP
POST /auth/step3     → Verify Fingerprint

POST /biometric/assures/{id}/enroll
```

## Baud Rates

```
Serial (USB):  115200  ← Debug messages
Serial2 (AS608): 57600 ← Fingerprint sensor
```

---

**For detailed setup:** See `SETUP_GUIDE.md`
**For full code documentation:** See `DataFlow_Fingerprint_ESP32.ino`

