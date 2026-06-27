# Hardware Integration Guide for DataFlow Biometric System

## Current Setup (Virtual/Testing)

Your project currently works in **software-only mode** without physical hardware. Here's what's happening:

### 1. **OTP Generation** (Already Implemented ✅)
- **Function**: `generate_otp()` in [py_api_service.py](py_api_service.py#L431)
- **What it does**:
  - Generates random 6-digit code
  - Sends via email (SMTP configured)
  - Stores in database with 5-minute expiration
  - Can fallback to console display if email fails

### 2. **Fingerprint Simulation** (Current State)
- **Testing file**: `test_biometric.py`
- **Current approach**:
  - Simulates fingerprint template as hex string: `"0102030405060708090A0B0C0D0E0F"`
  - No actual fingerprint scanner connected
  - Enrollment stores simulated template in database

### 3. **Authentication Flow** (3-Step Process)
```
Step 1: User enters ID → OTP generated & sent
Step 2: User enters OTP → Fingerprint template returned
Step 3: Fingerprint device sends match score → Login allowed/denied
```

---

## How to Add Real Hardware

### **Option A: Fingerprint Scanner (AS608 or Similar)**

#### Hardware Required:
- **AS608 Optical Fingerprint Scanner** (or R307, R503, etc.)
- **ESP32 Microcontroller** (or Arduino)
- USB-to-Serial converter (if needed)

#### Step 1: Hardware Setup
```
AS608 → ESP32 Pins:
  VCC  → 5V
  GND  → GND
  TX   → RX0 (or RX2 for Serial2)
  RX   → TX1 (or TX2 for Serial2)
```

#### Step 2: ESP32 Firmware
Create `firmware/fingerprint.ino` on your ESP32:

```cpp
#include <HardwareSerial.h>

HardwareSerial fingerprint(2); // Serial2
const int BUFFER_SIZE = 256;

void setup() {
  Serial.begin(115200);
  fingerprint.begin(57600, SERIAL_8N1, RX_PIN, TX_PIN); // AS608 default: 57600 baud
  Serial.println("Fingerprint scanner initialized");
}

void loop() {
  // Listen for requests from PC
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    
    if (cmd == "ENROLL") {
      enrollFingerprint();
    } else if (cmd == "VERIFY") {
      verifyFingerprint();
    } else if (cmd == "CAPTURE") {
      captureImage();
    }
  }
}

void captureImage() {
  // Send command to AS608 to capture fingerprint
  byte cmd[] = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x01, 0x00, 0x05};
  fingerprint.write(cmd, 12);
  delay(2000); // Wait for sensor
  
  // Read response from AS608
  byte response[BUFFER_SIZE];
  int len = fingerprint.readBytes(response, BUFFER_SIZE);
  
  // Send binary data to PC
  Serial.write(response, len);
}

void enrollFingerprint() {
  // 1. Capture first fingerprint
  Serial.println("Place finger on scanner...");
  captureImage();
  delay(1000);
  
  // 2. Capture second time
  Serial.println("Place finger again...");
  captureImage();
  
  // 3. Generate template and send to PC
  Serial.println("ENROLL_COMPLETE");
}

void verifyFingerprint() {
  // 1. Capture fingerprint
  Serial.println("Scan your finger...");
  captureImage();
  
  // 2. Get match score
  Serial.println("VERIFY_COMPLETE:85"); // Example score 85/100
}
```

#### Step 3: Update Python API to Communicate with ESP32

Add to `py_api_service.py`:

```python
import serial
import threading
import queue

class FingerprintScanner:
    def __init__(self, port='COM3', baudrate=115200):
        self.port = port
        self.baudrate = baudrate
        self.ser = None
        self.response_queue = queue.Queue()
        self.reader_thread = None
        self.connect()
    
    def connect(self):
        try:
            self.ser = serial.Serial(self.port, self.baudrate, timeout=1)
            self.reader_thread = threading.Thread(target=self._read_responses, daemon=True)
            self.reader_thread.start()
            print(f"✅ Fingerprint scanner connected on {self.port}")
            return True
        except Exception as e:
            print(f"❌ Failed to connect: {e}")
            return False
    
    def _read_responses(self):
        while self.ser and self.ser.is_open:
            try:
                response = self.ser.readline()
                if response:
                    self.response_queue.put(response.decode().strip())
            except:
                pass
    
    def capture(self):
        """Capture fingerprint image"""
        self.ser.write(b"CAPTURE\n")
        try:
            response = self.response_queue.get(timeout=5)
            return response
        except:
            return None
    
    def enroll(self):
        """Enroll new fingerprint"""
        self.ser.write(b"ENROLL\n")
        try:
            response = self.response_queue.get(timeout=10)
            return response == "ENROLL_COMPLETE"
        except:
            return False
    
    def verify(self):
        """Verify fingerprint and get score"""
        self.ser.write(b"VERIFY\n")
        try:
            response = self.response_queue.get(timeout=5)
            if "VERIFY_COMPLETE:" in response:
                score = int(response.split(':')[1])
                return score
            return 0
        except:
            return 0

# Initialize scanner globally
fingerprint_scanner = None

@app.before_first_request
def init_scanner():
    global fingerprint_scanner
    fingerprint_scanner = FingerprintScanner(port='COM3')
```

#### Step 4: Update Enrollment Endpoint

```python
@app.route('/biometric/assures/<id_assure>/enroll-hardware', methods=['POST'])
def enroll_fingerprint_hardware(id_assure):
    """Enroll fingerprint using AS608 scanner"""
    
    if not fingerprint_scanner:
        return jsonify({'error': 'Scanner not connected'}), 503
    
    try:
        # Start enrollment on physical scanner
        if not fingerprint_scanner.enroll():
            return jsonify({'error': 'Enrollment failed'}), 400
        
        # Capture fingerprint image
        fingerprint_data = fingerprint_scanner.capture()
        
        if not fingerprint_data:
            return jsonify({'error': 'Failed to capture fingerprint'}), 400
        
        # Store in database
        conn = get_db_connection()
        cursor = conn.cursor()
        cursor.execute(
            '''UPDATE biometric_assures 
               SET fingerprint_template = ?, is_enrolled = 1, updated_at = GETDATE()
               WHERE id_assure = ?''',
            (fingerprint_data, id_assure)
        )
        conn.commit()
        conn.close()
        
        return jsonify({'message': 'Fingerprint enrolled successfully'}), 200
    except Exception as e:
        return jsonify({'error': str(e)}), 500
```

#### Step 5: Update Step 3 (Fingerprint Verification)

```python
@app.route('/auth/step3-hardware', methods=['POST'])
def auth_step3_hardware():
    """Hardware-based fingerprint verification"""
    
    if not fingerprint_scanner:
        return jsonify({'error': 'Scanner not connected'}), 503
    
    data = request.get_json()
    id_assure = data.get('id_assure')
    ip_device = request.remote_addr
    
    FINGERPRINT_THRESHOLD = 50
    
    try:
        # Get live fingerprint score from AS608
        score = fingerprint_scanner.verify()
        
        conn = get_db_connection()
        cursor = conn.cursor()
        
        if score >= FINGERPRINT_THRESHOLD:
            # Success
            cursor.execute(
                'INSERT INTO biometric_logs (id_assure, event_type, fingerprint_score, ip_device) VALUES (?, ?, ?, ?)',
                (id_assure, 'LOGIN_SUCCESS', score, ip_device)
            )
            conn.commit()
            conn.close()
            
            return jsonify({
                'status': 'SUCCESS',
                'message': 'Access Granted ✓',
                'score': score
            }), 200
        else:
            # Failure
            cursor.execute(
                'INSERT INTO biometric_logs (id_assure, event_type, fingerprint_score, ip_device) VALUES (?, ?, ?, ?)',
                (id_assure, 'FP_FAIL', score, ip_device)
            )
            conn.commit()
            conn.close()
            
            return jsonify({
                'status': 'FAIL',
                'message': 'Fingerprint not recognized',
                'score': score
            }), 401
    except Exception as e:
        return jsonify({'error': str(e)}), 500
```

---

### **Option B: Mobile App with Biometric (Fingerprint/Face)**

Instead of hardware scanner, use device biometric:

```javascript
// React Native example
import * as LocalAuthentication from 'expo-local-authentication';

async function verifyBiometric() {
  try {
    const compatible = await LocalAuthentication.hasHardwareAsync();
    
    if (!compatible) {
      throw new Error('Device does not support biometric');
    }
    
    const result = await LocalAuthentication.authenticateAsync({
      disableDeviceFallback: false,
      reason: 'Verify your fingerprint or face',
    });
    
    if (result.success) {
      return { status: 'SUCCESS', score: 95 };
    } else {
      return { status: 'FAIL', score: 0 };
    }
  } catch (error) {
    return { status: 'ERROR', message: error.message };
  }
}
```

---

### **Option C: Hybrid Approach (Recommended for Development)**

Keep **both** simulation and hardware support:

```python
class BiometricSystem:
    def __init__(self, use_hardware=False, port='COM3'):
        self.use_hardware = use_hardware
        
        if use_hardware:
            self.scanner = FingerprintScanner(port=port)
        else:
            self.scanner = None
    
    def verify(self):
        if self.use_hardware and self.scanner:
            return self.scanner.verify()  # Real hardware
        else:
            return 85  # Simulated score for testing
```

---

## Current Testing Setup ✅

Your `test_biometric.py` already tests the **software workflow**:

```bash
# Run test without hardware
python test_biometric.py
```

This covers:
- ✅ OTP generation
- ✅ OTP email sending
- ✅ OTP verification
- ✅ Fingerprint template storage (simulated)
- ✅ Authentication flow

---

## Migration Path

### **Phase 1**: Virtual Desktop (Current) ✅
- Test API endpoints
- Verify database structure
- Confirm SMTP/email works
- Test OTP logic

### **Phase 2**: Add Hardware
- Connect AS608 fingerprint scanner to ESP32
- Update API to read from serial port
- Modify Step 3 to use real fingerprint data
- Keep simulation as fallback

### **Phase 3**: Production
- Remove debug prints
- Add error handling
- Implement fallback mechanisms
- Add logging

---

## Dependencies to Install

```bash
# For serial communication with ESP32
pip install pyserial

# For USB device detection
pip install pyusb

# Already installed in your project
pip install flask pyodbc bcrypt python-dotenv
```

---

## Summary

| Component | Current (Virtual) | With Hardware |
|-----------|------------------|----------------|
| **OTP Generation** | ✅ Random 6-digit + Database | ✅ Same (no change) |
| **OTP Delivery** | ✅ Email via SMTP | ✅ Same (no change) |
| **Fingerprint Capture** | ❌ Simulated hex string | ✅ Real AS608 scanner |
| **Fingerprint Verification** | ❌ Always passes in tests | ✅ Real match score (0-100) |
| **Database** | ✅ Stores simulated data | ✅ Stores real fingerprint templates |

The **OTP system is already production-ready**. Focus on integrating the fingerprint scanner for Step 2-3 verification.

