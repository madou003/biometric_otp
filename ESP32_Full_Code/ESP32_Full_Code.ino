#include <PxMatrix.h>
#include <Arduino.h>
#include "soc/gpio_struct.h"
#include "driver/gpio.h"

// Pins (UNCHANGED)
#define P_LAT 5
#define P_A 12
#define P_B 13
#define P_C 14
#define P_D 27
#define P_OE 15
#define P_CLK 18

// 32x16 LED matrix
PxMATRIX display(32, 16, P_LAT, P_OE, P_A, P_B, P_C, P_D);

void setup() {
  display.begin(8);        // brightness scan rate
  display.setBrightness(80);

  display.clearDisplay();

  display.setTextColor(display.color565(255, 0, 0));
  display.setCursor(1, 1);
  display.print("TEST");
}

void loop() {
  // 🔥 VERY IMPORTANT: keeps display refreshing
  display.display(70);   // refresh scan
  delay(1);              // small delay prevents watchdog issues
}