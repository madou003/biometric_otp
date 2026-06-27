# Biometric Guardian - LCD 16×2 Parallel Interface Wiring

Your LCD has the **full parallel interface** (16 pins, not I2C). This guide shows how to wire it correctly.

---

## 📋 LCD 16×2 Pinout (Standard)

| Pin | Name | Purpose | ESP32 Connection |
|-----|------|---------|------------------|
| 1 | GND | Ground | GND |
| 2 | VCC | Power (+5V) | Vin (5V from USB) |
| 3 | V0 | Contrast | GND (full brightness) or potentiometer |
| 4 | RS | Register Select | **GPIO 35** |
| 5 | RW | Read/Write | **GND** (write mode only) |
| 6 | E | Enable | **GPIO 34** |
| 7 | D0 | Data 0 | Not used (4-bit mode) |
| 8 | D1 | Data 1 | Not used (4-bit mode) |
| 9 | D2 | Data 2 | Not used (4-bit mode) |
| 10 | D3 | Data 3 | Not used (4-bit mode) |
| 11 | D4 | Data 4 | **GPIO 19** |
| 12 | D5 | Data 5 | **GPIO 23** |
| 13 | D6 | Data 6 | **GPIO 18** |
| 14 | D7 | Data 7 | **GPIO 8** |
| 15 | BLA | Backlight Anode (+) | **5V** (via resistor if needed) |
| 16 | BLK | Backlight Cathode (-) | **GND** |

---

## 🔌 Complete Wiring Diagram

```
LCD 16×2 Parallel Interface
┌────────────────────────────────────────┐
│ Pin  Signal  ESP32 GPIO                │
├────────────────────────────────────────┤
│ 1    GND  → GND (breadboard)           │
│ 2    VCC  → 5V (USB power)             │
│ 3    V0   → GND (contrast adjust)      │
│ 4    RS   → GPIO 35                    │
│ 5    RW   → GND (write mode)           │
│ 6    E    → GPIO 34                    │
│ 7-10 D0-3 → Not connected (4-bit mode) │
│ 11   D4   → GPIO 19                    │
│ 12   D5   → GPIO 23                    │
│ 13   D6   → GPIO 18                    │
│ 14   D7   → GPIO 8                     │
│ 15   BLA  → 5V                         │
│ 16   BLK  → GND                        │
└────────────────────────────────────────┘
```

---

## 📝 Wiring Steps

1. **Power connections**
   - LCD Pin 2 (VCC) → 5V rail (USB)
   - LCD Pin 15 (BLA) → 5V rail
   - LCD Pin 1, 5, 16 (GND, RW, BLK) → GND rail

2. **Control lines**
   - LCD Pin 4 (RS) → GPIO 35
   - LCD Pin 6 (E) → GPIO 34

3. **Data lines (4-bit mode)**
   - LCD Pin 11 (D4) → GPIO 19
   - LCD Pin 12 (D5) → GPIO 23
   - LCD Pin 13 (D6) → GPIO 18
   - LCD Pin 14 (D7) → GPIO 8

4. **Contrast (optional)**
   - LCD Pin 3 (V0) → GND for full brightness
   - OR connect to middle pin of 10kΩ potentiometer (for adjustable contrast)

5. **Backlight (if separate)**
   - LCD Pin 15 (BLA) → 5V (through 220Ω resistor)
   - LCD Pin 16 (BLK) → GND

---

## ✅ Wiring Checklist

- [ ] LCD Pin 1 (GND) → GND
- [ ] LCD Pin 2 (VCC) → 5V
- [ ] LCD Pin 3 (V0) → GND (or potentiometer)
- [ ] LCD Pin 4 (RS) → GPIO 35
- [ ] LCD Pin 5 (RW) → GND
- [ ] LCD Pin 6 (E) → GPIO 34
- [ ] LCD Pin 11 (D4) → GPIO 19
- [ ] LCD Pin 12 (D5) → GPIO 23
- [ ] LCD Pin 13 (D6) → GPIO 18
- [ ] LCD Pin 14 (D7) → GPIO 8
- [ ] LCD Pin 15 (BLA) → 5V
- [ ] LCD Pin 16 (BLK) → GND

---

## 🔧 All Component Wiring

### LCD (16×2 Parallel)
| LCD Pin | Function | ESP32 |
|---------|----------|-------|
| 1 | GND | GND |
| 2 | VCC | 5V |
| 3 | V0 | GND |
| 4 | RS | GPIO 35 |
| 5 | RW | GND |
| 6 | E | GPIO 34 |
| 11-14 | D4-D7 | GPIO 19,23,18,8 |
| 15 | BLA | 5V |
| 16 | BLK | GND |

### AS608 Fingerprint Sensor
| AS608 | ESP32 |
|-------|-------|
| VCC | 3.3V or 5V |
| GND | GND |
| TX | GPIO 16 |
| RX | GPIO 17 |

### 4×4 Keypad
| Keypad | ESP32 |
|--------|-------|
| Row 1 | GPIO 13 |
| Row 2 | GPIO 12 |
| Row 3 | GPIO 14 |
| Row 4 | GPIO 27 |
| Col 1 | GPIO 26 |
| Col 2 | GPIO 25 |
| Col 3 | GPIO 33 |
| Col 4 | GPIO 32 |

### LEDs & Buzzer
| Component | ESP32 |
|-----------|-------|
| LED Green | GPIO 2 (via 220Ω) |
| LED Red | GPIO 4 (via 220Ω) |
| Buzzer | GPIO 15 |

---

## 📊 GPIO Summary

```
GPIO Pin Assignment (Complete)
├─ GPIO 2   → LED Green
├─ GPIO 4   → LED Red
├─ GPIO 8   → LCD D7
├─ GPIO 12  → Keypad Row 2
├─ GPIO 13  → Keypad Row 1
├─ GPIO 14  → Keypad Row 3
├─ GPIO 15  → Buzzer
├─ GPIO 16  → AS608 RX
├─ GPIO 17  → AS608 TX
├─ GPIO 18  → LCD D6
├─ GPIO 19  → LCD D4
├─ GPIO 23  → LCD D5
├─ GPIO 25  → Keypad Col 2
├─ GPIO 26  → Keypad Col 1
├─ GPIO 27  → Keypad Row 4
├─ GPIO 32  → Keypad Col 4
├─ GPIO 33  → Keypad Col 3
├─ GPIO 34  → LCD E
└─ GPIO 35  → LCD RS
```

---

## 🧪 Testing LCD

### In Arduino IDE Serial Monitor (115200 baud):

**Step 1: Check wiring**
```
[LCD] Init complete
[WiFi] Connecting...
```

**Step 2: Should see on LCD**
```
Line 1: "Biometric Guard"
Line 2: "Appuyez # Start"
```

**Step 3: If LCD is blank**
- Check all 16 connections are correct
- Check V0 (contrast) - adjust if needed
- Check 5V and GND are solid connections
- Try different V0 connection (potentiometer vs GND)

---

## 🎯 4-Bit Mode Explanation

We're using **4-bit mode** (not 8-bit) because:
- ✅ Uses only 4 data pins (D4-D7) instead of 8 (D0-D7)
- ✅ Saves GPIO pins on ESP32
- ✅ Works perfectly for text display
- ✅ Industry standard for Arduino/microcontroller projects

Pins D0-D3 are not connected (left floating is OK).

---

## 📚 Arduino IDE Library

Use the built-in library:
```cpp
#include <LiquidCrystal.h>
```

**NO need to install** - it comes with Arduino IDE!

---

## 🚀 Code Update

The code has been updated to use:
```cpp
LiquidCrystal lcd(35, 34, 19, 23, 18, 8);  // RS, E, D4, D5, D6, D7
lcd.begin(16, 2);  // 16 chars, 2 rows
```

Everything should work now! 🎉
