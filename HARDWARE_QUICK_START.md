# 🚀 Hardware Integration - Quick Start Guide

## 📋 Files You Need

1. **HARDWARE_WIRING.md** - Wiring diagram & connections
2. **ESP32_AS608_Code.ino** - Arduino code
3. **ARDUINO_SETUP.md** - Full Arduino IDE setup

---

## ⚡ Quick Wiring (5 minutes)

### ESP32 ↔ AS608 Connections

```
ESP32 Pin → AS608 Pin
─────────────────────
GPIO16  → RX
GPIO17  → TX
5V      → VCC
GND     → GND
```

**That's it!** 4 wires total.

---

## 💻 Quick Arduino Setup (10 minutes)

### 1. Install Arduino IDE
https://www.arduino.cc/en/software

### 2. Add ESP32 Board
- File → Preferences
- Add: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
- Tools → Board Manager → Search "esp32" → Install

### 3. Install Libraries
- Sketch → Include Library → Manage Libraries
- Search and install: **ArduinoJson**
- (WiFi & HTTPClient come with ESP32)

### 4. Update Code (3 lines)

In `ESP32_AS608_Code.ino`:

```cpp
Line 16: const char* SSID = "YOUR_WIFI_NAME";
Line 17: const char* PASSWORD = "YOUR_WIFI_PASSWORD";
Line 18: const char* API_URL = "http://YOUR_PC_IP:5001";
```

**Find your PC IP:**
```powershell
ipconfig  # Look for IPv4 Address: 192.168.x.x
```

### 5. Upload
- Select Tools → Board → ESP32 Dev Module
- Select Tools → Port → COM3 (or your port)
- Sketch → Upload

---

## 🔐 Authentication Flow

```
┌─────────────────────────────────────────┐
│  STEP 1: REQUEST OTP                    │
├─────────────────────────────────────────┤
│ ESP32 sends: {id_assure: "TEST123"}     │
│ Flask returns: OTP in email             │
│ User reads email & enters OTP           │
└─────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────┐
│  STEP 2: VERIFY OTP & GET TEMPLATE      │
├─────────────────────────────────────────┤
│ ESP32 sends: {id_assure, otp: "123456"} │
│ Flask returns: Fingerprint template     │
│ AS608: Ready to scan                    │
└─────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────┐
│  STEP 3: VERIFY FINGERPRINT             │
├─────────────────────────────────────────┤
│ User places finger on AS608             │
│ Sensor reads fingerprint                │
│ ESP32 calculates score (0-100)          │
│ Sends: {id_assure, score: 85}           │
│ Flask: ✅ SUCCESS or ❌ FAILED          │
└─────────────────────────────────────────┘
```

---

## 🧪 Testing Checklist

### Before Hardware Test
- [ ] Flask running (`python py_api_service.py`)
- [ ] Database connected
- [ ] SMTP email working

### Hardware Setup
- [ ] Wiring correct (use HARDWARE_WIRING.md)
- [ ] ESP32 powered via USB
- [ ] AS608 powered via 5V

### Arduino Code
- [ ] WiFi SSID updated
- [ ] WiFi password updated
- [ ] API URL has correct IP address
- [ ] Code compiled & uploaded
- [ ] Serial Monitor showing output

### Test Flow
1. **Test WiFi**: Serial Monitor shows IP
2. **Test API**: Enter user ID → See Flask logs
3. **Test OTP**: Check email for code
4. **Test Fingerprint**: Place finger → Get score
5. **Test Auth**: See SUCCESS/FAILED result

---

## 🔍 Debugging Commands

### Check WiFi
```
Arduino Serial Monitor (115200 baud)
Look for: "✅ WiFi Connected! IP: 192.168.x.x"
```

### Check Flask
```powershell
# In separate terminal
cd server
python py_api_service.py
# Look for: "* Running on http://127.0.0.1:5001"
```

### Check Database
```powershell
# In SQL Server Management Studio
SELECT * FROM biometric_assures;
SELECT * FROM biometric_logs;
```

### Check Email
```
Check Gmail inbox for:
Subject: 🔐 Your OTP Code - DataFlow Biometric Guardian
```

---

## 📊 API Endpoints Reference

| Step | Endpoint | Request | Response |
|------|----------|---------|----------|
| 1 | POST /auth/step1 | `{id_assure}` | `{email_hint, expires_in}` |
| 2 | POST /auth/step2 | `{id_assure, otp}` | `{fingerprint_template, slot}` |
| 3 | POST /auth/step3 | `{id_assure, fingerprint_score}` | `{status, message}` |

---

## 💡 Pro Tips

1. **Test without hardware first**: Use Serial input to simulate scores
2. **Keep WiFi on**: Stays connected throughout flow
3. **Use same user ID**: Must exist in database from earlier test
4. **Check email spam folder**: OTP emails might go there
5. **Monitor Flask logs**: See exactly what's happening

---

## 🆘 Common Errors & Fixes

| Error | Fix |
|-------|-----|
| `"Compilation failed"` | Check ArduinoJson installed |
| `"Board not found"` | Check USB cable, install CH340 driver |
| `"Cannot connect to WiFi"` | Verify SSID/password spelling |
| `"API request failed"` | Check API_URL IP address matches PC |
| `"AS608 not responding"` | Check GPIO16/17 wiring |
| `"OTP verification failed"` | Check OTP code is correct |

---

## 📞 Quick Reference

```
ESP32 Serial Monitor: COM3 @ 115200 baud
AS608 Serial: GPIO16/17 @ 57600 baud
Flask API: http://192.168.1.31:5001
Database: (localdb)\MyInstance
Email: mediimadou@gmail.com (from .env)
```

---

## ✅ Success Indicators

✅ Serial Monitor shows WiFi connected
✅ Serial Monitor shows API responses
✅ Email received with OTP code
✅ Fingerprint template received in Step 2
✅ Serial shows "✅ AUTHENTICATION SUCCESSFUL!"

**You're ready to go!** 🚀

---

## 📚 Full Documentation

- Detailed wiring → **HARDWARE_WIRING.md**
- Arduino setup → **ARDUINO_SETUP.md**
- Code explanation → **ESP32_AS608_Code.ino** (comments)
- API endpoints → **SMTP_SETUP.md** or test with test_biometric.py

Good luck! 🔐
