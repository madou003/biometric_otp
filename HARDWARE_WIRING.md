# ESP32 + AS608 Hardware Setup & Wiring

## 📌 Components

- **Microcontroller**: ESP32 (DevKit v1)
- **Fingerprint Sensor**: AS608 (Optical or Capacitive)
- **USB Cable**: For ESP32 programming
- **Breadboard**: Optional, for easier connections
- **Jumper Wires**: F-F (Female-Female) connectors

---

## 🔌 Wiring Diagram

### ESP32 to AS608 Connection (UART)

```
ESP32 Pin    →    AS608 Pin
─────────────────────────────
GPIO 16 (RX2) → TX (Sensor transmit)
GPIO 17 (TX2) → RX (Sensor receive)
5V           → VCC (Power)
GND          → GND (Ground)
```

### Detailed Pin Layout

**ESP32 DevKit v1 Pinout:**
```
┌─────────────────────────────┐
│  USB   GND  13  12  14  27  │
│   ↓     15  D2   4   2  25  │
│       GND   5  18  19  26   │
│        23  GPIO16  GPIO17    │ ← Use these for AS608!
│        22   21    (Others)  │
│       3V3   EN   GND   VCC  │
└─────────────────────────────┘
```

**AS608 Sensor Pinout:**
```
┌──────────────────────┐
│ 1=GND  2=VCC  3=TX  │
│ 4=RX   5=GND        │
└──────────────────────┘
```

### Complete Wiring Connections

| ESP32 | AS608 | Color | Notes |
|-------|-------|-------|-------|
| GPIO16 (RX2) | PIN 4 (RX) | Green | Serial Receive |
| GPIO17 (TX2) | PIN 3 (TX) | Yellow | Serial Transmit |
| 5V | PIN 2 (VCC) | Red | Power (+5V) |
| GND | PIN 1, PIN 5 (GND) | Black | Ground (-) |

---

## 🔌 Breadboard Layout Example

```
AS608 Sensor (left side of breadboard)
│
GND ─── + ─── 5V
│       │       │
│       │      VCC
│       │       │
│      TX ──→  RX (GPIO16)
│      RX ←──  TX (GPIO17)
│       │
└─────GND

ESP32 (right side of breadboard)
```

---

## ✅ Wiring Checklist

- [ ] GPIO16 (RX2) connected to AS608 TX
- [ ] GPIO17 (TX2) connected to AS608 RX
- [ ] ESP32 5V connected to AS608 VCC
- [ ] ESP32 GND connected to AS608 GND (both pins)
- [ ] All connections secure
- [ ] No loose wires
- [ ] USB cable connected to ESP32

---

## 🧪 Testing Connections

Before uploading code:

1. **Visual Check**: Verify all wires connected correctly
2. **Continuity Test**: Use multimeter if available
3. **Power Test**: ESP32 LED should light up when powered
4. **AS608 Test**: Sensor LED should respond to finger

---

## 📝 Common Issues

| Issue | Solution |
|-------|----------|
| No sensor response | Check TX/RX wiring (swap if needed) |
| Intermittent connection | Secure all jumper wires properly |
| ESP32 won't upload | Check USB cable, try different port |
| AS608 always fails | Verify 5V power, check sensor quality |

---

## 🔧 Additional Notes

- **UART Baud Rate**: 57600 (AS608 default)
- **Voltage**: AS608 needs 5V (ESP32 is 3.3V but TX/RX work at 5V)
- **Sensor Type**: Code works with both capacitive and optical AS608
- **Testing**: Use Arduino Serial Monitor to debug connections
