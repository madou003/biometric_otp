# Biometric Guardian - Complete Wiring Diagram
## ESP32 + AS608 + LCD I2C + 4x3 Keypad + LEDs + Buzzer

---

## 🔋 Power Distribution

```
USB 5V from PC → ESP32 VCC (5V pin)
GND (all components) → ESP32 GND
```

| Component | VCC | GND | Notes |
|-----------|-----|-----|-------|
| ESP32 | USB 5V | GND | Main controller |
| LCD I2C | 5V | GND | ~50mA |
| AS608 Sensor | 5V | GND | ~100mA max |
| Keypad | GND only | - | Matrix input (no power) |
| Green LED | Via GPIO2 | GND | 20mA |
| Red LED | Via GPIO4 | GND | 20mA |
| Buzzer | Via GPIO15 | GND | ~30mA |

---

## 📺 LCD I2C (16x2 Display)

**Connection:** I2C Protocol (2 wires: Clock + Data)

```
LCD Pin 1 (GND)  ← GND (power rail)
LCD Pin 2 (VCC)  ← 5V (power rail)
LCD Pin 3 (SDA)  ← GPIO 21 (ESP32)
LCD Pin 4 (SCL)  ← GPIO 22 (ESP32)
```

**Wiring:**
- GND (black) → GND rail
- VCC (red) → 5V rail
- SDA (blue) → GPIO21
- SCL (yellow) → GPIO22

**I2C Address:** 0x27 (or 0x3F if different module)

---

## 🔍 AS608 Fingerprint Sensor (UART)

**Connection:** Serial Communication (57600 baud, 8-N-1)

```
AS608 Pin 1 (GND)  ← GND (power rail)
AS608 Pin 2 (VCC)  ← 5V (power rail)
AS608 Pin 3 (TX)   ← GPIO 16 (ESP32 RX)
AS608 Pin 4 (RX)   ← GPIO 17 (ESP32 TX)
```

**Wiring:**
- GND (black) → GND rail
- VCC (red) → 5V rail
- TX (white) → GPIO16
- RX (green) → GPIO17

**UART Configuration in Code:**
```cpp
#define RX_PIN 16  // AS608 TX → ESP32 RX
#define TX_PIN 17  // AS608 RX → ESP32 TX
#define BAUD_RATE 57600
HardwareSerial AS608Serial(2);
```

---

## 🔢 4x3 Keypad Matrix

**Layout:**
```
    Col0   Col1   Col2
     |      |      |
R0 —1 —— 2 —— 3
     |      |      |
R1 —4 —— 5 —— 6
     |      |      |
R2 —7 —— 8 —— 9
     |      |      |
R3 —* —— 0 —— #
```

**GPIO Connections:**

**Rows (Output):**
```
R0 (Pin 1) ← GPIO 13
R1 (Pin 2) ← GPIO 12
R2 (Pin 3) ← GPIO 14
R3 (Pin 4) ← GPIO 27
```

**Columns (Input):**
```
C0 (Pin 5) ← GPIO 26
C1 (Pin 6) ← GPIO 25
C2 (Pin 7) ← GPIO 33
```

**Wiring Table:**
| Keypad Pin | GPIO | Description |
|-----------|------|-------------|
| 1 (R0) | GPIO13 | Row 0 |
| 2 (R1) | GPIO12 | Row 1 |
| 3 (R2) | GPIO14 | Row 2 |
| 4 (R3) | GPIO27 | Row 3 |
| 5 (C0) | GPIO26 | Column 0 |
| 6 (C1) | GPIO25 | Column 1 |
| 7 (C2) | GPIO33 | Column 2 |

**Code Configuration:**
```cpp
const byte ROWS = 4;
const byte COLS = 3;

byte rowPins[ROWS] = {13, 12, 14, 27};    // Row pins
byte colPins[COLS] = {26, 25, 33};        // Column pins
```

---

## 💡 LEDs

**Green LED (Success indicator)**
```
LED Anode (long leg) ← GPIO 2 (via ~330Ω resistor)
LED Cathode (short leg) ← GND
```

**Red LED (Failure indicator)**
```
LED Anode (long leg) ← GPIO 4 (via ~330Ω resistor)
LED Cathode (short leg) ← GND
```

**Resistor Sizing:**
- Forward voltage: ~2V
- LED current: 20mA
- (5V - 2V) / 0.02A = 150Ω (use 330Ω for safety)

---

## 🔊 Buzzer

**Piezo Buzzer (Active)**
```
Positive (red) ← GPIO 15 (via ~100Ω resistor)
Negative (black) ← GND
```

**Code:**
```cpp
#define BUZZER 15
tone(BUZZER, 1000, 500);  // 1kHz for 500ms
```

---

## 📊 Complete GPIO Pinout Summary

| GPIO Pin | Component | Function | Notes |
|----------|-----------|----------|-------|
| GPIO2 | Green LED | Success indicator | Output |
| GPIO4 | Red LED | Failure indicator | Output |
| GPIO12 | Keypad | Row 1 | Output |
| GPIO13 | Keypad | Row 0 | Output |
| GPIO14 | Keypad | Row 2 | Output |
| GPIO15 | Buzzer | Audio feedback | Output |
| GPIO16 | AS608 | UART RX | Input |
| GPIO17 | AS608 | UART TX | Output |
| GPIO21 | LCD I2C | SDA (Data) | I2C |
| GPIO22 | LCD I2C | SCL (Clock) | I2C |
| GPIO25 | Keypad | Column 1 | Input |
| GPIO26 | Keypad | Column 0 | Input |
| GPIO27 | Keypad | Row 3 | Output |
| GPIO33 | Keypad | Column 2 | Input |

**Total Pins Used:** 14 (18 available on ESP32)

---

## 🔌 Breadboard Layout Example

```
ESP32 (Left Side)          Devices (Right Side)
┌──────────────┐           
│ 3V3          │           
│ GND ────────────── GND Rail (Black)
│ GPIO21 ──────────── LCD SDA (Blue)
│ GPIO22 ──────────── LCD SCL (Yellow)
│ GPIO16 ──────────── AS608 TX (White)
│ GPIO17 ──────────── AS608 RX (Green)
│ GPIO2  ──────────── Green LED + 330Ω ← GND
│ GPIO4  ──────────── Red LED + 330Ω ← GND
│ GPIO15 ──────────── Buzzer + 100Ω ← GND
│ GPIO13 ──────────── Keypad R0
│ GPIO12 ──────────── Keypad R1
│ GPIO14 ──────────── Keypad R2
│ GPIO27 ──────────── Keypad R3
│ GPIO26 ──────────── Keypad C0
│ GPIO25 ──────────── Keypad C1
│ GPIO33 ──────────── Keypad C2
│ 5V ─────────────┬── LCD VCC
│ GND ────────┬───┴── AS608 VCC
└──────────────┘
```

---

## 📋 Wire Color Convention (Recommended)

| Signal Type | Color |
|-------------|-------|
| Power (5V) | Red |
| Power (3.3V) | Orange |
| Ground | Black |
| I2C Data (SDA) | Blue |
| I2C Clock (SCL) | Yellow |
| UART TX | White |
| UART RX | Green |
| Digital Output | Purple |
| Digital Input | Brown |

---

## ✅ Connection Checklist

- [ ] USB 5V connected to ESP32 VCC
- [ ] All GND connected together (common ground)
- [ ] LCD I2C: SDA to GPIO21, SCL to GPIO22
- [ ] AS608 UART: TX to GPIO16, RX to GPIO17
- [ ] Keypad rows: GPIO13, 12, 14, 27
- [ ] Keypad columns: GPIO26, 25, 33
- [ ] Green LED: GPIO2 + 330Ω resistor
- [ ] Red LED: GPIO4 + 330Ω resistor
- [ ] Buzzer: GPIO15 + 100Ω resistor
- [ ] All components have 5V and GND connections
- [ ] No GPIO conflicts
- [ ] I2C address: 0x27 verified on LCD

---

## 🔧 Testing Commands

**Test I2C LCD:**
```cpp
Wire.begin(21, 22);
lcd.init();
lcd.print("Hello");
```

**Test AS608 UART:**
```cpp
AS608Serial.begin(57600, SERIAL_8N1, 16, 17);
AS608Serial.println("TEST");
```

**Test Keypad:**
```cpp
char key = customKeypad.getKey();
if (key) Serial.println(key);
```

**Test LEDs:**
```cpp
digitalWrite(2, HIGH);   // Green on
digitalWrite(4, HIGH);   // Red on
```

**Test Buzzer:**
```cpp
tone(15, 1000, 500);  // 1kHz for 500ms
```

---

## ⚠️ Common Mistakes

❌ **GPIO Conflicts:**
- Don't use GPIO pins used by WiFi (GPIO0, 2, 4, 5, 12-15, 25-27, 32-33 carefully)

❌ **I2C Address Wrong:**
- Check if LCD is 0x27 or 0x3F with: `i2c_scanner` code

❌ **UART Pins Reversed:**
- ESP32 RX must connect to AS608 TX (not TX)
- ESP32 TX must connect to AS608 RX (not RX)

❌ **Missing Resistors on LEDs:**
- Will burn out GPIO pins! Always use limiting resistors

❌ **No Common Ground:**
- All GND must be connected together!

❌ **Keypad Wires Disconnected:**
- Missing wires = columns won't read (use 4x3 with 3 columns)

---

## 🎯 Final Verification

After wiring, verify in Serial Monitor:
```
[WiFi] ✅ Connected!
[AS608] ✅ Serial initialized at 57600 baud
[LCD] Showing welcome screen...
[Keypad] Ready (1-9, 0, *, #)
```

**System ready for 3FA authentication!** ✅
