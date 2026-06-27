# DataFlow LCD Display Setup Guide

## LCD Hardware Overview

### Supported Displays
- **16x2 LCD** (2 lines, 16 characters) - **Most Common**
- **20x4 LCD** (4 lines, 20 characters)
- Any I2C-compatible LCD module

### I2C Backpack
Your LCD likely has an I2C backpack (small module on back) that allows communication via just 2 wires:
- **SDA** (Serial Data)
- **SCL** (Serial Clock)

---

## Wiring Diagram

```
ESP32 Board                  I2C LCD Module
───────────────────────────────────────────
                           ┌──────────────┐
5V ──────────────────────→ VCC            │
GND ─────────────────────→ GND            │
GPIO21 (SDA) ───────────→ SDA    LCD 16x2│
GPIO22 (SCL) ───────────→ SCL            │
                           │   w/ I2C     │
                           │  Backpack    │
                           └──────────────┘
```

### Pin Reference

| Component | ESP32 Pin | LCD Pin | Alternative |
|-----------|-----------|---------|------------|
| Power     | 5V        | VCC     | 3.3V (not recommended) |
| Ground    | GND       | GND     | GND |
| Data      | GPIO21    | SDA     | GPIO4, GPIO19 |
| Clock     | GPIO22    | SCL     | GPIO5, GPIO23 |

---

## Configuration Steps

### Step 1: Install LCD Library

1. **Open Arduino IDE**
2. Go to **Sketch** → **Include Library** → **Manage Libraries**
3. Search for: `LiquidCrystal I2C`
4. Look for library by **Frank de Brabander**
5. Click **Install**

**Alternative Library:**
- Search: `LiquidCrystal_I2C`
- By: **Marco Schwartz**
- Use if first one doesn't work

### Step 2: Find Your LCD I2C Address

If LCD doesn't work, find the correct address:

**Method 1: Use Arduino Code Snippet**

```cpp
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);  // SDA=21, SCL=22
  
  Serial.println("\nI2C Address Scanner");
  Serial.println("Scanning...\n");
  
  byte address;
  int devices = 0;
  
  for(address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    if(Wire.endTransmission() == 0) {
      Serial.print("LCD Found at address: 0x");
      if(address < 16) Serial.print("0");
      Serial.println(address, HEX);
      devices++;
    }
  }
  
  if(devices == 0) {
    Serial.println("No I2C devices found!");
  } else {
    Serial.println("Scan Complete!");
  }
}

void loop() {}
```

**Method 2: Check Common Addresses**

Most I2C LCD modules use one of these addresses:
```
0x27  ← Most Common
0x3F  ← Alternative
0x25
0x26
0x2D
0x2E
```

### Step 3: Update Firmware Configuration

Open `DataFlow_Fingerprint_ESP32.ino` and find:

```cpp
// I2C LCD Configuration
#define LCD_ADDR 0x27        // Update this address if needed
#define LCD_COLS 16          // Change to 20 for 20x4 LCD
#define LCD_ROWS 2           // Change to 4 for 20x4 LCD
#define I2C_SDA 21           // SDA pin
#define I2C_SCL 22           // SCL pin
```

**For 20x4 LCD:**
```cpp
#define LCD_COLS 20
#define LCD_ROWS 4
```

**For different I2C address:**
```cpp
#define LCD_ADDR 0x3F  // Your detected address
```

---

## Troubleshooting

### Problem: "LCD not initializing" warning

**Cause:** Wrong I2C address or library issue

**Solutions:**
1. Run I2C Address Scanner code above
2. Update `LCD_ADDR` in firmware
3. Check wiring again
4. Install alternative library (Marco Schwartz version)

### Problem: LCD screen is blank/dark

**Cause:** Backlight not configured

**Solution:**
- Look for small blue potentiometer on I2C backpack
- Adjust with screwdriver (turn clockwise/counterclockwise)
- Should see text appear

### Problem: Text is garbled or wrong characters

**Cause:** Wrong library or address

**Solutions:**
1. Verify I2C address with scanner
2. Try alternative library
3. Check if display is 5V (not 3.3V)

### Problem: No I2C devices found

**Cause:** Wiring issue or power problem

**Solutions:**
```
□ Check SDA/SCL pins (21 and 22 on ESP32)
□ Check VCC and GND connections
□ Use separate 5V power supply if available
□ Try pull-up resistors (4.7kΩ) on SDA/SCL
□ Check USB power is providing enough current
□ Try different micro-USB cable
```

### Problem: LCD works sometimes, then fails

**Cause:** Loose connections

**Solutions:**
- Resolder I2C connections
- Use soldered wires instead of breadboard
- Check for pin bending/damage
- Try different USB cable with better power delivery

---

## Display Messages

### Startup
```
┌────────────────┐
│DataFlow        │
│Ready           │
└────────────────┘
```

### Enrollment Process
```
┌────────────────┐
│ENROLL STEP 1/2 │
│Place Finger    │
└────────────────┘
        ↓
┌────────────────┐
│Image Captured  │
│Processing...   │
└────────────────┘
        ↓
┌────────────────┐
│ENROLL STEP 2/2 │
│Remove & Place  │
└────────────────┘
        ↓
┌────────────────┐
│✅ ENROLLMENT   │
│SUCCESSFUL!     │
└────────────────┘
```

### Authentication (3-Step)
```
┌────────────────┐
│AUTHENTICATION  │
│3-Step Process  │
└────────────────┘
        ↓
┌────────────────┐
│STEP 1/3: ID    │
│Enter ID        │
└────────────────┘
        ↓
┌────────────────┐
│OTP Sent to     │
│Email           │
└────────────────┘
        ↓
┌────────────────┐
│STEP 2/3: OTP   │
│Enter 6 digits  │
└────────────────┘
        ↓
┌────────────────┐
│STEP 3/3        │
│Scan Fingerprnt │
└────────────────┘
        ↓
┌────────────────┐
│ACCESS GRANTED  │
│Score: 85       │
└────────────────┘
```

---

## LCD Functions Available

### Display Text
```cpp
lcdPrint("Line 1 Text", "Line 2 Text");
```

### Show Progress Bar
```cpp
lcdShowProgress("Scanning", 50);  // 50% complete
```

### Show Error
```cpp
lcdError("Invalid OTP");  // Red LED + error message
```

### Show Success
```cpp
lcdSuccess("Access Granted");  // Green LED + success message
```

### Initialize LCD
```cpp
initLCD();  // Automatically called in setup()
```

---

## Customization

### Change Display Brightness

The I2C backpack has a potentiometer (blue knob) for brightness:
- Turn **clockwise** = Brighter
- Turn **counterclockwise** = Dimmer

### Add Custom Characters

For displaying arrows, progress bars, or custom symbols:

```cpp
// Create custom character
byte arrow[8] = {
  B00100,
  B01000,
  B11111,
  B01000,
  B00100,
  B00000,
  B00000,
  B00000
};

void setup() {
  lcd.init();
  lcd.createChar(0, arrow);  // Save as character 0
  lcd.backlight();
}

void loop() {
  lcd.write(byte(0));  // Display custom character
}
```

### Multi-Line Scrolling

For messages longer than 16 characters:

```cpp
void lcdScroll(String text) {
  for(int i = 0; i <= text.length(); i++) {
    lcd.clear();
    lcd.print(text.substring(i));
    delay(300);
  }
}
```

---

## Performance Tips

1. **Don't update too fast**
   - Minimum 100ms between updates
   - Current code handles this automatically

2. **Reduce Serial prints**
   - LCD is much faster than Serial
   - Use LCD for user messages only

3. **Use progress indication**
   - Helps users know system is working
   - Improves user experience

4. **Clear before printing**
   - `lcdPrint()` automatically clears
   - Prevents text overlap

---

## Testing

### Quick Test Code

Add this to `setup()` after LCD initialization:

```cpp
Serial.println("[TEST] Testing LCD display...");

// Test 1: Basic print
lcdPrint("TEST 1/5", "Basic Print");
delay(1500);

// Test 2: Special characters
lcdPrint("TEST 2/5", "!@#$%^&*(");
delay(1500);

// Test 3: Progress bar
lcdShowProgress("TEST 3/5", 75);
delay(1500);

// Test 4: Success
lcdSuccess("TEST PASSED!");
delay(1500);

// Test 5: Error
lcdError("TEST ERROR");
delay(1500);

// Reset
lcdPrint("DataFlow", "Ready");
Serial.println("[OK] LCD tests complete!");
```

---

## Reference

| Function | Purpose | Example |
|----------|---------|---------|
| `lcdPrint()` | Display 2 lines | `lcdPrint("Title", "Message")` |
| `lcdShowProgress()` | Show progress bar | `lcdShowProgress("Loading", 50)` |
| `lcdError()` | Show error message | `lcdError("Failed!")` |
| `lcdSuccess()` | Show success message | `lcdSuccess("Success!")` |
| `initLCD()` | Initialize display | Called in setup() |

---

## Support

**Library Documentation:**
- [LiquidCrystal_I2C GitHub](https://github.com/johnrickman/LiquidCrystal_I2C)

**Common Issues:**
- Address detection in I2C Scanner code above
- Backlight adjustment with potentiometer
- Power supply adequacy for 5V display

**Next Steps:**
1. Install library
2. Wire LCD to ESP32
3. Run address scanner
4. Update `LCD_ADDR` in firmware
5. Upload code
6. Test with Serial Monitor open

---

**Last Updated:** May 18, 2026
**Version:** 1.0
**Status:** Ready for Use ✅

