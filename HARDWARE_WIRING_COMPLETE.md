# Biometric Guardian - Complete Hardware Setup
## Cahier des Charges v1.0 - DataFlow Assurance

This guide provides **complete wiring** for the full Biometric Guardian system with all components.

---

## 📋 Complete Component List

| Component | Model | Qty | Notes |
|-----------|-------|-----|-------|
| Microcontroller | ESP32 DevKit v1 | 1 | Dual Core, 240MHz, WiFi |
| Fingerprint Sensor | AS608 | 1 | UART, 57600 baud, up to 127 templates |
| LCD Display | 16×2 with I2C (PCF8574) | 1 | 16 characters × 2 lines |
| Keypad | 4×4 Matrix Membrane | 1 | 16 keys (0-9, A-D, *, #) |
| LED | Green 5mm | 1 | Success indicator |
| LED | Red 5mm | 1 | Failure indicator |
| Buzzer | 5V Passive | 1 | Audio feedback |
| Resistors | 220Ω (for LEDs) | 2 | Current limiting |
| Resistors | 10kΩ (pull-ups) | As needed | Pull-up resistors |
| Breadboard | 830 points | 1 | Prototype board |
| Jumper Wires | M-F, M-M | Kit | Dupont connectors |
| **Power** | **USB from PC** | **1** | **No external adapter needed!** |

---

## 🔌 Complete Wiring Diagram

### AS608 Fingerprint Sensor → ESP32

| AS608 Pin | Purpose | ESP32 Pin | Wire Color |
|-----------|---------|-----------|-----------|
| VCC | Power (3.3V) | 3.3V | Red |
| GND | Ground | GND | Black |
| TX | Serial transmit | GPIO 16 (RX2) | Green |
| RX | Serial receive | GPIO 17 (TX2) | Yellow |

### LCD 16×2 I2C → ESP32

| LCD Pin | Purpose | ESP32 Pin | Wire Color |
|---------|---------|-----------|-----------|
| VCC | Power (5V) | Vin (5V) | Red |
| GND | Ground | GND | Black |
| SDA | I2C Data | GPIO 21 | Blue |
| SCL | I2C Clock | GPIO 22 | Purple |

### 4×4 Keypad → ESP32

| Keypad | Type | ESP32 Pins | Wire Color |
|--------|------|-----------|-----------|
| Row 1 | Output | GPIO 13 | Orange |
| Row 2 | Output | GPIO 12 | Orange |
| Row 3 | Output | GPIO 14 | Orange |
| Row 4 | Output | GPIO 27 | Orange |
| Col 1 | Input | GPIO 26 | Brown |
| Col 2 | Input | GPIO 25 | Brown |
| Col 3 | Input | GPIO 33 | Brown |
| Col 4 | Input | GPIO 32 | Brown |

### LEDs → ESP32

| LED | Color | Anode (+) | Purpose |
|-----|-------|-----------|---------|
| LED1 | Green | GPIO 2 (via 220Ω) | Success indicator |
| LED2 | Red | GPIO 4 (via 220Ω) | Failure indicator |

### Buzzer → ESP32

| Buzzer | Purpose | GPIO | Wire Color |
|--------|---------|------|-----------|
| Signal | Tone output | GPIO 5 | Gray |
| GND | Ground | GND | Black |

---

## 🔋 Power Configuration (PC USB)

### Option 1: Direct USB Power (Recommended for Testing)
```
USB Power Source (PC)
        ↓
    5V → Breadboard VCC rail
    GND → Breadboard GND rail
        ↓
    ESP32 Vin (5V)
    AS608 VCC (via step-down to 3.3V OR 5V if capable)
    LCD VCC (5V via Vin)
```

**⚠️ IMPORTANT**: AS608 voltage
- Some AS608 modules work with **5V directly**
- Others need **3.3V**
- Check your sensor documentation
- If unsure, use 3.3V for safety

### Option 2: USB Power + Step-Down Regulator (For AS608 3.3V)
```
USB Power (PC)
    ↓
5V → Step-down regulator (AMS1117 or similar)
    ↓
3.3V → AS608 VCC
3.3V → ESP32 3.3V pin (optional)
```

---

## 📐 Breadboard Layout

```
USB Power (from PC)
├─ 5V line (red rail)
│  ├─ ESP32 Vin
│  ├─ LCD VCC
│  └─ Buzzer VCC
│
└─ GND line (black rail)
   ├─ ESP32 GND
   ├─ LCD GND
   ├─ AS608 GND
   ├─ Keypad GND
   ├─ LED cathodes (-)
   └─ Buzzer GND

Keypad rows: GPIO 13, 12, 14, 27
Keypad cols: GPIO 26, 25, 33, 32

LCD I2C: GPIO 21 (SDA), GPIO 22 (SCL)

AS608: GPIO 16 (RX), GPIO 17 (TX)

LEDs (with 220Ω resistors):
├─ Green LED: GPIO 2
└─ Red LED: GPIO 4

Buzzer: GPIO 5
```

---

## ✅ Wiring Checklist

### AS608 Sensor
- [ ] VCC connected to 3.3V or 5V (check spec)
- [ ] GND connected to breadboard GND
- [ ] TX connected to GPIO 16 (RX2)
- [ ] RX connected to GPIO 17 (TX2)

### LCD 16×2
- [ ] VCC connected to Vin (5V)
- [ ] GND connected to breadboard GND
- [ ] SDA connected to GPIO 21
- [ ] SCL connected to GPIO 22
- [ ] I2C address confirmed (0x27 or 0x3F)

### 4×4 Keypad
- [ ] Row 1 connected to GPIO 13
- [ ] Row 2 connected to GPIO 12
- [ ] Row 3 connected to GPIO 14
- [ ] Row 4 connected to GPIO 27
- [ ] Col 1 connected to GPIO 26
- [ ] Col 2 connected to GPIO 25
- [ ] Col 3 connected to GPIO 33
- [ ] Col 4 connected to GPIO 32

### LEDs
- [ ] Green LED anode (+) through 220Ω to GPIO 2
- [ ] Red LED anode (+) through 220Ω to GPIO 4
- [ ] Both cathodes (-) to GND

### Buzzer
- [ ] Signal pin connected to GPIO 5
- [ ] GND connected to breadboard GND

### Power
- [ ] USB from PC connected to breadboard 5V and GND rails
- [ ] ESP32 Vin connected to 5V rail
- [ ] All GND connections secure
- [ ] No loose wires

---

## 🧪 Testing Each Component

### Test 1: Power Check
1. Connect USB to ESP32
2. Check LED indicators light up
3. LCD backlight should turn on

### Test 2: Serial Communication
1. Open Arduino Serial Monitor (115200 baud)
2. Should see startup messages
3. WiFi connection status

### Test 3: Keypad
1. Press keys 1-9, *, #, A-D
2. Should see in Serial Monitor:
   ```
   [INPUT] Key pressed: 1
   [INPUT] Key pressed: 2
   ```

### Test 4: LCD Display
1. Should show "Biometric Guard" on line 1
2. Should show "Appuyez # Start" on line 2

### Test 5: LEDs
1. Green LED blinks at startup
2. Red LED can be tested with failed authentication

### Test 6: Buzzer
1. Low tone (200 Hz) = error
2. High tone (1000 Hz) = success

### Test 7: AS608
1. Serial Monitor should show:
   ```
   [AS608] ✅ Serial initialized at 57600 baud
   ```

---

## 🔧 Pin Assignments Summary

```
GPIO Usage Map
├─ GPIO 2  → LED Green (via 220Ω)
├─ GPIO 4  → LED Red (via 220Ω)
├─ GPIO 5  → Buzzer
├─ GPIO 12 → Keypad Row 2
├─ GPIO 13 → Keypad Row 1
├─ GPIO 14 → Keypad Row 3
├─ GPIO 16 → AS608 RX (UART2)
├─ GPIO 17 → AS608 TX (UART2)
├─ GPIO 21 → LCD SDA (I2C)
├─ GPIO 22 → LCD SCL (I2C)
├─ GPIO 25 → Keypad Col 2
├─ GPIO 26 → Keypad Col 1
├─ GPIO 27 → Keypad Row 4
├─ GPIO 32 → Keypad Col 4
└─ GPIO 33 → Keypad Col 3

Analog: None used (all digital)
```

---

## 🔌 USB Power from PC

### What You Need
1. **USB Type-A to USB-C cable** OR
2. **USB Type-A to Micro-USB cable** (older boards)
3. **USB Power Hub** with 2A capacity minimum

### Connection
```
PC USB Port
    ↓
USB Power Hub (optional, for multiple devices)
    ↓
5V power line → Breadboard red rail
GND wire → Breadboard black rail
    ↓
All components powered!
```

### No Extra Power Adapter Needed ✅
- USB provides 500mA-2A depending on port
- ESP32 consumes ~100mA idle, ~200mA WiFi
- LCD ~50mA
- Keypad ~50mA
- LEDs ~20mA
- Buzzer ~100mA (peak)
- **Total: ~350-400mA** ← Well within USB capacity

---

## ⚠️ Troubleshooting

| Problem | Solution |
|---------|----------|
| **No LCD display** | Check I2C address (0x27 vs 0x3F), SCL/SDA wiring |
| **Keypad not responding** | Check row/column GPIO assignments, ensure no pin conflicts |
| **AS608 no response** | Verify TX/RX on GPIO16/17, check baud rate 57600 |
| **LEDs always off** | Check resistor values (220Ω), verify GPIO pins |
| **Buzzer not working** | Check GPIO 5 connection, verify passive buzzer (not active) |
| **WiFi drops** | Move USB hub closer, reduce interference |
| **Laggy keypad input** | Check I2C doesn't conflict with keypad pins |

---

## 📚 Library Dependencies

Install in Arduino IDE (Sketch → Include Library → Manage Libraries):

1. **ArduinoJson** v7.x (JSON parsing)
2. **LiquidCrystal_I2C** v1.1.2+ (LCD control)
3. **Keypad** v3.1.1+ (Matrix keypad)

Built-in libraries (no install needed):
- WiFi (ESP32 core)
- HTTPClient (ESP32 core)
- Wire (I2C - ESP32 core)

---

## 🚀 Next Steps

1. ✅ Verify all wiring matches this guide
2. ✅ Upload code: `ESP32_Full_Code.ino`
3. ✅ Open Serial Monitor (115200 baud)
4. ✅ Test each component individually
5. ✅ Perform authentication flow test
6. ✅ Check Flask API logs for requests

---

## 📞 Quick Support

**Cahier des Charges**: `Biometric Guardian v1.0 (April 2026)`
**Hardware**: ESP32 + AS608 + LCD + Keypad + LEDs + Buzzer
**Power**: USB from PC (500mA-2A)
**Total Cost**: ~70-100 TND

Good luck with your Biometric Guardian! 🔐
