# Arduino IDE Setup for ESP32 + AS608

## 📥 Step 1: Install Arduino IDE

Download and install Arduino IDE from: https://www.arduino.cc/en/software

(Or use VS Code + Arduino Extension)

---

## 🔧 Step 2: Add ESP32 Board Support

1. Open Arduino IDE
2. Go to **File → Preferences**
3. Find **Additional boards manager URLs**
4. Add this URL:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
5. Click OK
6. Go to **Tools → Board → Board Manager**
7. Search for "esp32"
8. Install **ESP32 by Espressif Systems**

---

## 📚 Step 3: Install Required Libraries

Go to **Sketch → Include Library → Manage Libraries**

Search and install:

1. **ArduinoJson** (by Benoit Blanchon)
   - Version: 6.x or higher
   - Used for JSON parsing

2. **WiFi** (Built-in with ESP32)
   - Usually comes with ESP32 board

3. **HTTPClient** (Built-in with ESP32)
   - For making HTTP requests

**Installation steps:**
- Type library name in search box
- Click "Install"
- Wait for completion
- Repeat for each library

---

## ⚙️ Step 4: Configure Arduino IDE

### Select Board
- **Tools → Board → ESP32 Arduino → ESP32 Dev Module**

### Select COM Port
- **Tools → Port → COM3** (or your ESP32 port)
- *On Windows: Look for "USB-SERIAL CH340" or similar*
- *On Mac/Linux: Look for "/dev/ttyUSB0" or "/dev/cu.usbserial-*"*

### Set Upload Speed
- **Tools → Upload Speed → 115200**

### Set Partition Scheme
- **Tools → Partition Scheme → Huge APP (3MB No OTA)**

---

## 📝 Step 5: Update Code Configuration

Open `ESP32_AS608_Code.ino` and update:

```cpp
// Line 16-17: WiFi Settings
const char* SSID = "YOUR_SSID";           // Change to your WiFi name
const char* PASSWORD = "YOUR_PASSWORD";    // Change to your WiFi password

// Line 18: API URL (change IP to your computer's IP)
const char* API_URL = "http://192.168.1.31:5001";
```

### How to find your computer's IP:

**Windows:**
```powershell
ipconfig
# Look for "IPv4 Address: 192.168.x.x"
```

**Mac/Linux:**
```bash
ifconfig | grep inet
# Look for inet 192.168.x.x
```

---

## 🔌 Step 6: Connect Hardware

1. **Wiring**: Follow [HARDWARE_WIRING.md](HARDWARE_WIRING.md)
2. **USB Cable**: Connect ESP32 to computer
3. **Power**: AS608 connected to 5V
4. **Serial**: GPIO16/17 connected to AS608 RX/TX

---

## ⬆️ Step 7: Upload Code

1. Open `ESP32_AS608_Code.ino` in Arduino IDE
2. Click **Sketch → Verify** (compile check)
3. Click **Sketch → Upload** (upload to ESP32)

**Expected output:**
```
Compiling sketch...
Uploading...
Hard resetting via RTS pin...
```

---

## 🖥️ Step 8: Monitor Serial Output

1. **Tools → Serial Monitor**
2. Set **Baud Rate: 115200**
3. You should see:
   ```
   ===== DataFlow Biometric Guardian =====
   System Starting...
   📡 Connecting to WiFi: YOUR_SSID
   ✅ WiFi Connected!
   🖐️  Initializing AS608 Fingerprint Sensor...
   📱 Enter user ID (e.g., TEST1234567890):
   ```

---

## 🧪 Testing the Setup

### Test 1: WiFi Connection
- Check Serial Monitor for IP address
- Should show: `IP: 192.168.x.x`

### Test 2: AS608 Sensor
- Place finger on sensor
- Should read fingerprint in step 2-3

### Test 3: API Communication
- Enter user ID from database
- Should send requests to Flask API
- Should receive OTP email

---

## 🐛 Troubleshooting

| Problem | Solution |
|---------|----------|
| **"Board not found"** | Check USB cable, try different port, install CH340 driver |
| **"Compilation error"** | Check library versions, ensure ArduinoJson is installed |
| **"WiFi connection fails"** | Check SSID/password, verify network is open/WPA2 |
| **"API connection fails"** | Check API_URL IP address, ensure Flask is running |
| **"AS608 not responding"** | Check TX/RX wiring, verify baud rate 57600 |
| **Serial Monitor shows garbage** | Change baud rate to 115200 |

---

## 📚 Additional Resources

- **ESP32 Pinout**: https://i.pinimg.com/originals/5f/c4/1f/5fc41f36d0f37ccab9ecb8a42ff0afc8.png
- **AS608 Documentation**: Check sensor manual for detailed specs
- **Arduino JSON Library**: https://arduinojson.org/
- **ESP32 Arduino Core**: https://github.com/espressif/arduino-esp32

---

## ✅ Checklist

- [ ] Arduino IDE installed
- [ ] ESP32 board support added
- [ ] Libraries installed (ArduinoJson, WiFi, HTTPClient)
- [ ] Arduino IDE configured for ESP32
- [ ] Code updated with WiFi credentials
- [ ] Code updated with correct API URL
- [ ] Hardware wiring completed
- [ ] ESP32 connected via USB
- [ ] Code uploaded successfully
- [ ] Serial Monitor showing correct output
- [ ] WiFi connection working
- [ ] AS608 sensor responding

---

## 🚀 Next Steps

Once everything is working:

1. Test Step 1 (OTP request)
   - Create user in database
   - Check email for OTP

2. Test Step 2 (OTP verification)
   - Enter OTP from email
   - Should get fingerprint template

3. Test Step 3 (Fingerprint verification)
   - Place finger on sensor
   - Get match score
   - Authenticate!

**You're ready for biometric authentication!** 🔐
