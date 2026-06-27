/*
 * DataFlow Biometric Authentication - ESP32/Arduino Firmware
 * 
 * Fingerprint Scanner: AS608 (or R307, R503)
 * Microcontroller: ESP32 / Arduino Mega
 * 
 * This firmware handles:
 * - Fingerprint enrollment (2-step capture)
 * - Fingerprint verification (1:1 matching)
 * - Communication with Python Flask API
 * - LCD/Serial feedback
 * 
 * Wiring:
 *   AS608 VCC  → ESP32 5V
 *   AS608 GND  → ESP32 GND
 *   AS608 TX   → ESP32 RX2 (Serial2, pin 16)
 *   AS608 RX   → ESP32 TX2 (Serial2, pin 17)
 * 
 * Author: DataFlow Team
 * Date: 2026
 */

#include <HardwareSerial.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include "Adafruit_Fingerprint.h"

// ==================== CONFIGURATION ====================
// WiFi Configuration
const char* SSID = "TOPNET_B3B0";
const char* PASSWORD = "98593811GUEDRIA";

// API Server Configuration
const char* API_SERVER = "http://192.168.1.19:5001";  // PC IP where Flask is running (default)
const char* API_USER_AGENT = "DataFlow-ESP32/1.0";

// API server used for HTTP calls
String apiServer = String(API_SERVER);

// Hardware Pins
#define RX2_PIN 16  // RX for Serial2 (Fingerprint Scanner)
#define TX2_PIN 17  // TX for Serial2
#define LED_PIN 2   // Status LED
#define BUTTON_ENROLL 32  // Button for enrollment mode
#define BUTTON_VERIFY 33  // Button for verification mode
#define ENABLE_PHYSICAL_BUTTONS 0  // Set to 1 only if GPIO buttons are wired

// I2C LCD Configuration
#define LCD_ADDR 0x27        // I2C address (common: 0x27 or 0x3F)
#define LCD_COLS 16          // 16x2 LCD (change to 20 for 20x4)
#define LCD_ROWS 2           // 2 lines (change to 4 for 20x4)
#define I2C_SDA 21           // SDA pin (ESP32 default)
#define I2C_SCL 22           // SCL pin (ESP32 default)

// 4x4 Keypad Configuration
#define KEYPAD_ROWS 4
#define KEYPAD_COLS 4

char keypadKeys[KEYPAD_ROWS][KEYPAD_COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte keypadRowPins[KEYPAD_ROWS] = {13, 12, 14, 27};
byte keypadColPins[KEYPAD_COLS] = {26, 25, 33, 32};

// AS608 Parameters
#define FINGERPRINT_BAUD 57600
#define FINGERPRINT_TIMEOUT 5000

// ==================== GLOBAL VARIABLES ====================

HardwareSerial fingerprint_serial(2);  // Serial2
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&fingerprint_serial);
LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);  // Initialize LCD
Keypad customKeypad = Keypad(makeKeymap(keypadKeys), keypadRowPins, keypadColPins, KEYPAD_ROWS, KEYPAD_COLS);

// State machine
enum SystemState {
  STATE_IDLE,
  STATE_ENROLLING_STEP1,
  STATE_ENROLLING_STEP2,
  STATE_VERIFYING,
  STATE_ERROR
};

SystemState current_state = STATE_IDLE;
String current_id_assure = "";
String pending_id_entry = "";
uint8_t fingerprint_buffer[256];  // Buffer to store fingerprint data
int fingerprint_buffer_len = 0;
uint16_t last_enrolled_template_slot = 0;

void initKeypad();
void handleKeypadCommand(char key);
void handleIdleKeypadEntry(char key);
void startVerificationFlowWithId(const String& id_assure);
String readKeypadInput(const String& title, const String& subtitle, bool secret, uint8_t maxLen);

// ==================== SETUP ====================

void setup() {
  Serial.begin(115200);  // USB Serial for debug
  delay(2000);
  
  Serial.println("\n\n");
  Serial.println("╔════════════════════════════════════════════════════╗");
  Serial.println("║   DataFlow Biometric Authentication System        ║");
  Serial.println("║   ESP32 Fingerprint Scanner Firmware v1.0        ║");
  Serial.println("╚════════════════════════════════════════════════════╝");
  Serial.println();
  
  // Initialize pins
  pinMode(LED_PIN, OUTPUT);
  #if ENABLE_PHYSICAL_BUTTONS
  pinMode(BUTTON_ENROLL, INPUT_PULLUP);
  pinMode(BUTTON_VERIFY, INPUT_PULLUP);
  #endif
  
  // Initialize I2C LCD
  Wire.begin(I2C_SDA, I2C_SCL);
  delay(200);
  
  Serial.println("[LCD] Initializing display...");
  if (!initLCD()) {
    Serial.println("[WARNING] LCD initialization failed - continuing without display");
  }

  initKeypad();
  
  // Initialize fingerprint sensor
  fingerprint_serial.begin(FINGERPRINT_BAUD, SERIAL_8N1, RX2_PIN, TX2_PIN);
  delay(100);
  
  Serial.println("[INIT] Initializing Fingerprint Sensor...");
  if (!initFingerprint()) {
    Serial.println("[ERROR] Failed to initialize fingerprint sensor!");
    current_state = STATE_ERROR;
    setLED(255, 0, 0);  // Red
    return;
  }
  
  // Connect to WiFi
  Serial.println("[WIFI] Connecting to WiFi...");
  connectToWiFi();

  // Using configured API server from code
  
  // Test API connection
  Serial.println("[API] Testing API connection...");
  if (!testAPIConnection()) {
    Serial.println("[WARNING] Could not connect to API server - offline mode");
  }
  
  Serial.println("[READY] System ready!");
  #if ENABLE_PHYSICAL_BUTTONS
  Serial.println("Press Button 1 (GPIO32) for ENROLLMENT");
  Serial.println("Press Button 2 (GPIO33) for VERIFICATION");
  #else
  Serial.println("[KEYPAD] Use A to enroll, B to verify, C to show status");
  #endif
  Serial.println();
  
  current_state = STATE_IDLE;
  setLED(0, 255, 0);  // Green - Ready
  
  // Display ready message on LCD
  lcdPrint("DataFlow", "Press # to begin");
}

// ==================== MAIN LOOP ====================

void loop() {
  char keypad_key = customKeypad.getKey();
  if (keypad_key) {
    Serial.print("[KEYPAD] Key pressed: ");
    Serial.println(keypad_key);
    if (current_state == STATE_IDLE && (isDigit(keypad_key) || keypad_key == '#' || keypad_key == '*' || keypad_key == 'C' || keypad_key == 'c')) {
      handleIdleKeypadEntry(keypad_key);
    } else {
      handleKeypadCommand(keypad_key);
    }
  }

  // Check button inputs only when physical buttons are wired
  #if ENABLE_PHYSICAL_BUTTONS
  if (digitalRead(BUTTON_ENROLL) == LOW) {
    delay(50);  // Debounce
    if (digitalRead(BUTTON_ENROLL) == LOW) {
      Serial.println("\n[EVENT] ENROLLMENT BUTTON PRESSED");
      startEnrollmentFlow();
      while (digitalRead(BUTTON_ENROLL) == LOW) delay(10);
      delay(500);
    }
  }
  
  if (digitalRead(BUTTON_VERIFY) == LOW) {
    delay(50);  // Debounce
    if (digitalRead(BUTTON_VERIFY) == LOW) {
      Serial.println("\n[EVENT] VERIFICATION BUTTON PRESSED");
      startVerificationFlow();
      while (digitalRead(BUTTON_VERIFY) == LOW) delay(10);
      delay(500);
    }
  }
  #endif
  
  // Check serial input for API commands
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    handleSerialCommand(command);
  }
  
  delay(100);
}

// ==================== FINGERPRINT SENSOR FUNCTIONS ====================

bool initFingerprint() {
  /*
   * Initialize and verify fingerprint sensor communication
   */
  delay(500);
  
  if (finger.verifyPassword()) {
    Serial.println("[OK] Fingerprint sensor found!");
    finger.getParameters();
    Serial.print("[INFO] Status reg: 0x");
    Serial.println(finger.status_reg, HEX);
    Serial.print("[INFO] System ID: 0x");
    Serial.println(finger.system_id, HEX);
    Serial.print("[INFO] Sensor capacity: ");
    Serial.println(finger.capacity);
    Serial.print("[INFO] Security level: ");
    Serial.println(finger.security_level);
    Serial.print("[INFO] Device address: 0x");
    Serial.println(finger.device_addr, HEX);
    Serial.print("[INFO] Packet size: ");
    Serial.println(finger.packet_len);
    Serial.print("[INFO] Baud rate: ");
    Serial.println(finger.baud_rate);
    return true;
  } else {
    Serial.println("[ERROR] Fingerprint sensor NOT found!");
    Serial.println("[ERROR] Check wiring:");
    Serial.println("  AS608 TX → ESP32 RX2 (GPIO16)");
    Serial.println("  AS608 RX → ESP32 TX2 (GPIO17)");
    Serial.println("  AS608 VCC → 5V");
    Serial.println("  AS608 GND → GND");
    return false;
  }
}

uint8_t readFingerprint() {
  /*
   * Capture fingerprint image from sensor
   * Returns: status code
   */
  Serial.println("[SENSOR] Waiting for valid image...");
  lcdPrint("Scanning...", "Place Finger");
  setLED(0, 0, 255);  // Blue - Waiting
  
  uint8_t p = FINGERPRINT_NOFINGER;
  int attempts = 0;
  
  while (attempts < 400) {  // extended timeout (~40 seconds)
    p = finger.getImage();
    
    if (p == FINGERPRINT_OK) {
      Serial.println("[OK] Image captured!");
      lcdPrint("Image Captured", "Processing...");
      setLED(0, 255, 0);  // Green
      return p;
    }
    
    if (p == FINGERPRINT_NOFINGER) {
      Serial.print(".");
    } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
      Serial.println("[ERROR] Communication error with sensor");
      return p;
    } else if (p == FINGERPRINT_IMAGEFAIL) {
      Serial.println("[ERROR] Image failed - try again");
    } else {
      Serial.print("[ERROR] Sensor returned code: ");
      Serial.println(p);
    }
    
    attempts++;
    
    delay(100);
  }
  
  Serial.println();
  Serial.println("[TIMEOUT] Failed to capture fingerprint");
  Serial.println("[HINT] Keep your finger flat and still on the sensor until it captures");
  return p;
}

uint8_t enrollmentStep1() {
  /*
   * Enrollment Step 1: Capture and store first fingerprint
   */
  Serial.println("\n╔═══════════════════════════════════════╗");
  Serial.println("║   STEP 1: First Fingerprint Capture   ║");
  Serial.println("╚═══════════════════════════════════════╝");
  Serial.println("[1] Place your finger on the scanner...");
  lcdPrint("ENROLL STEP 1/2", "Place Finger");
  
  uint8_t p = readFingerprint();
  if (p != FINGERPRINT_OK) {
    Serial.println("[ERROR] Step 1 failed");
    return 0;
  }
  
  // Convert image to character file
  p = finger.image2Tz(1);  // Store in slot 1
  if (p != FINGERPRINT_OK) {
    Serial.println("[ERROR] Failed to convert image (Slot 1)");
    return 0;
  }
  
  Serial.println("[OK] First fingerprint captured and stored!");
  lcdPrint("Step 1 OK", "Saved");
  delay(2000);
  
  return 1;
}

uint8_t enrollmentStep2() {
  /*
   * Enrollment Step 2: Capture and store second fingerprint
   */
  Serial.println("\n╔═══════════════════════════════════════╗");
  Serial.println("║   STEP 2: Second Fingerprint Capture  ║");
  Serial.println("╚═══════════════════════════════════════╝");
  Serial.println("[2] Remove your finger, then place it again...");
  lcdPrint("ENROLL STEP 2/2", "Remove & Place");
  
  delay(3000);  // Wait for user to remove finger
  
  uint8_t p = readFingerprint();
  if (p != FINGERPRINT_OK) {
    Serial.println("[ERROR] Step 2 failed");
    return 0;
  }
  
  // Convert second image to character file
  p = finger.image2Tz(2);  // Store in slot 2
  if (p != FINGERPRINT_OK) {
    Serial.println("[ERROR] Failed to convert image (Slot 2)");
    return 0;
  }
  
  Serial.println("[OK] Second fingerprint captured and stored!");
  
  // Combine the two captures into a model and store it in flash so later
  // verification can search against it.
  p = finger.createModel();
  if (p != FINGERPRINT_OK) {
    if (p == FINGERPRINT_ENROLLMISMATCH) {
      Serial.println("[ERROR] Fingerprints don't match - enrollment failed");
      Serial.println("[HINT] Try again with cleaner finger placement");
    } else {
      Serial.println("[ERROR] Failed to create enrollment model");
    }
    return 0;
  }

  finger.getTemplateCount();
  uint16_t template_slot = finger.templateCount + 1;
  if (template_slot == 0 || template_slot > finger.capacity) {
    Serial.println("[ERROR] No free template slots available");
    return 0;
  }

  p = finger.storeModel(template_slot);
  if (p != FINGERPRINT_OK) {
    Serial.println("[ERROR] Failed to store fingerprint template");
    return 0;
  }

  last_enrolled_template_slot = template_slot;

  finger.getTemplateCount();
  Serial.println("[OK] Fingerprints match and template stored!");
  Serial.print("[TEMPLATE SLOT] ");
  Serial.println(template_slot);
  lcdPrint("Match OK!", "Slot: " + String(template_slot));
  
  delay(2000);
  
  return 1;
}

uint16_t verifyFingerprint() {
  /*
   * Verify fingerprint against enrolled template
   * Returns: match score (0-100)
   */
  Serial.println("\n╔═══════════════════════════════════════╗");
  Serial.println("║     FINGERPRINT VERIFICATION          ║");
  Serial.println("╚═══════════════════════════════════════╝");
  Serial.println("[VERIFY] Place your finger on the scanner...");
  lcdPrint("STEP 3/3", "Scan Fingerprint");
  
  uint8_t p = readFingerprint();
  if (p != FINGERPRINT_OK) {
    Serial.print("[ERROR] Failed to capture fingerprint (code: ");
    Serial.print(p);
    Serial.println(")");
    return 0;
  }
  
  // Convert image to character file
  p = finger.image2Tz(1);
  Serial.print("[DEBUG] image2Tz returned: "); Serial.println(p);
  if (p != FINGERPRINT_OK) {
    Serial.println("[ERROR] Failed to process image");
    return 0;
  }
  
  // Search for match
  p = finger.fingerFastSearch();
  Serial.print("[DEBUG] fingerFastSearch returned: "); Serial.println(p);
  if (p == FINGERPRINT_OK) {
    Serial.print("[FOUND] Match at position #");
    Serial.println(finger.fingerID);
    Serial.print("[SCORE] Confidence: ");
    Serial.println(finger.confidence);
    lcdPrint("Match Found!", "Score: " + String(finger.confidence));
    return finger.confidence;  // Return match score
  } else if (p == FINGERPRINT_NOTFOUND) {
    Serial.println("[NO MATCH] Fingerprint not found in database");
    lcdPrint("NO MATCH", "Try Again");
    return 0;
  } else {
    Serial.println("[ERROR] Error searching for fingerprint");
    lcdPrint("ERROR", "Scan Failed");
    return 0;
  }
}

// ==================== ENROLLMENT FLOW ====================

void startEnrollmentFlow() {
  /*
   * Complete enrollment workflow:
   * 1. Get user ID (via serial)
   * 2. Capture first fingerprint
   * 3. Capture second fingerprint
   * 4. Create fingerprint template
   * 5. Send to API
   * 6. Store in database
   */
  
  if (current_state != STATE_IDLE) {
    Serial.println("[ERROR] System not in IDLE state");
    return;
  }
  
  current_state = STATE_ENROLLING_STEP1;
  setLED(255, 165, 0);  // Orange - Enrolling
  
  Serial.println("\n╔════════════════════════════════════════════════════╗");
  Serial.println("║          FINGERPRINT ENROLLMENT PROCESS           ║");
  Serial.println("║              (2-Step Verification)                 ║");
  Serial.println("╚════════════════════════════════════════════════════╝");
  
  lcdPrint("ENROLLMENT MODE", "2-Step Process");
  delay(2000);
  
  // Get user ID
  current_id_assure = readKeypadInput("Enter ID", "# to submit", false, 16);
  if (current_id_assure.length() == 0) {
    Serial.println("[ERROR] No Assure ID entered");
    lcdError("ID Missing");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);
    return;
  }

  Serial.println(current_id_assure);
  lcdPrint("ID:", current_id_assure);
  delay(1500);
  // Lookup user email from backend by ID (do not prompt for email)
  Serial.println("[API] Looking up Assure ID in backend...");
  lcdPrint("Checking ID...", "Please wait");
  String user_email = "";
  if (WiFi.status() == WL_CONNECTED) {
    user_email = fetchAssureEmail(current_id_assure);
  } else {
    Serial.println("[OFFLINE] No WiFi - cannot lookup email");
  }

  if (user_email.length() == 0) {
    Serial.println("[ERROR] Assure ID not found or no email in DB");
    lcdError("ID Incorrect");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);  // Red
    delay(2000);
    lcdPrint("DataFlow", "Ready");
    return;
  }

  Serial.print("[OK] Email for ID: ");
  Serial.println(user_email);
  
  // Step 1: Capture first fingerprint
  if (!enrollmentStep1()) {
    Serial.println("[ENROLLMENT] Step 1 failed");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);  // Red
    return;
  }
  
  current_state = STATE_ENROLLING_STEP2;
  
  // Step 2: Capture second fingerprint
  if (!enrollmentStep2()) {
    Serial.println("[ENROLLMENT] Step 2 failed");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);  // Red
    return;
  }
  
  // Step 3: Create fingerprint template
  if (!createEnrolledTemplate()) {
    Serial.println("[ERROR] Failed to create enrollment template");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);  // Red
    return;
  }
  
  // Step 4: Send to API
  if (!sendEnrollmentToAPI(current_id_assure)) {
    Serial.println("[ERROR] Failed to send enrollment to API");
    current_state = STATE_IDLE;
    setLED(255, 165, 0);  // Orange - warning
    return;
  }
  
  Serial.println("\n╔════════════════════════════════════════════════════╗");
  Serial.println("║         ✅ ENROLLMENT SUCCESSFUL!                ║");
  Serial.println("║   Fingerprint stored and ready for verification   ║");
  Serial.println("╚════════════════════════════════════════════════════╝\n");
  
  current_state = STATE_IDLE;
  setLED(0, 255, 0);  // Green
}

// ==================== VERIFICATION FLOW ====================

void startVerificationFlow() {
  String id_assure = readKeypadInput("STEP 1/3: ID", "Enter Assure ID", false, 16);
  startVerificationFlowWithId(id_assure);
}

void startVerificationFlowWithId(const String& id_assure) {
  /*
   * Verification workflow:
   * 1. Get user ID
   * 2. Get OTP from user (via Step 1 of API)
   * 3. Verify OTP (via Step 2 of API)
   * 4. Scan fingerprint
   * 5. Send match score to API (Step 3)
   * 6. Grant/Deny access
   */
  
  if (current_state != STATE_IDLE) {
    Serial.println("[ERROR] System not in IDLE state");
    return;
  }
  
  if (id_assure.length() == 0) {
    Serial.println("[ERROR] No Assure ID entered");
    lcdError("ID Missing");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);
    return;
  }

  current_id_assure = id_assure;
  current_state = STATE_VERIFYING;
  setLED(0, 0, 255);  // Blue - Verifying
  
  Serial.println("\n╔════════════════════════════════════════════════════╗");
  Serial.println("║         BIOMETRIC AUTHENTICATION PROCESS          ║");
  Serial.println("║              (3-Step Verification)                 ║");
  Serial.println("╚════════════════════════════════════════════════════╝");
  
  lcdPrint("AUTHENTICATION", "3-Step Process");
  delay(2000);
  
  Serial.println(current_id_assure);
  lcdPrint("ID: " + current_id_assure.substring(0, 15), "");
  delay(1500);
  
  // Step 1 API: Generate OTP
  lcdPrint("Generating OTP...", "");
  String masked_email = "";
  int step1_res = apiStep1(current_id_assure, masked_email);
  if (step1_res == -1) {
    Serial.println("[ERROR] Assure ID not found");
    lcdError("ID Incorrect");
    current_state = STATE_IDLE;
    setLED(255, 0, 0); // Red
    delay(2000);
    lcdPrint("DataFlow", "Ready");
    return;
  } else if (step1_res != 1) {
    Serial.println("[ERROR] Failed to generate OTP");
    lcdPrint("OTP Failed", "Try Again");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);  // Red
    return;
  }
  if (masked_email.length() == 0) {
    masked_email = "ma*****@gmail.com";
  }
  lcdPrint("OTP Sent to", masked_email);
  delay(2000);
  
  // Step 2: Get OTP from user
  String otp_code = readKeypadInput("STEP 2/3: OTP", "Enter 6 digits", true, 6);
  if (otp_code.length() != 6) {
    Serial.println("[ERROR] OTP must be 6 digits");
    lcdError("OTP Invalid");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);
    return;
  }
  Serial.println(otp_code);
  lcdPrint("OTP Entered", "Verifying...");
  delay(700);
  
  // Step 2 API: Verify OTP
  lcdPrint("Checking OTP...", "Please wait");
  int step2_res = apiStep2(current_id_assure, otp_code);
  if (step2_res == -1) {
    Serial.println("[ERROR] Invalid OTP");
    lcdError("Invalid OTP");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);  // Red
    delay(2000);
    lcdPrint("DataFlow", "Ready");
    return;
  } else if (step2_res != 1) {
    Serial.println("[ERROR] OTP verification failed");
    lcdPrint("OTP Verify Err", "Try Again");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);
    return;
  }
  lcdPrint("OTP Valid!", "Proceed...");
  delay(1500);
  // Give user time to place finger: wait for '#' or finger presence (30s)
  lcdPrint("STEP 3/3", "Place Finger or #");
  unsigned long wait_start = millis();
  bool ready_to_scan = false;
  while (millis() - wait_start < 30000) { // 30 seconds
    // Check keypad for '#' to start scan immediately
    char pk = customKeypad.getKey();
    if (pk == '#') { ready_to_scan = true; break; }
    // Check serial enter
    if (Serial.available()) {
      char s = Serial.read();
      if (s == '\n' || s == '\r') { ready_to_scan = true; break; }
    }
    // Quick probe for finger presence without consuming full capture
    uint8_t probe = finger.getImage();
    if (probe == FINGERPRINT_OK) {
      // there's a finger, proceed to full verification
      ready_to_scan = true;
      break;
    }
    delay(200);
  }

  if (!ready_to_scan) {
    Serial.println("[ERROR] No finger detected within timeout");
    lcdError("No Finger Detected");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);
    delay(2000);
    lcdPrint("DataFlow", "Ready");
    return;
  }

  // Step 3: Scan fingerprint and send score to API
  uint8_t match_score = 0;
  int fp_attempts = 0;
  const int FP_MAX_ATTEMPTS = 3;
  while (fp_attempts < FP_MAX_ATTEMPTS) {
    match_score = verifyFingerprint();
    if (match_score > 0) break; // got a capture (may still be a non-match)
    fp_attempts++;
    if (fp_attempts < FP_MAX_ATTEMPTS) {
      lcdPrint("Scan Failed", "Try Again...");
      Serial.println("[INFO] Retrying fingerprint scan...");
      delay(1200);
    }
  }

  if (match_score == 0) {
    Serial.println("[DENIED] Fingerprint not recognized");
    lcdError("Fingerprint Incorrect");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);  // Red
    delay(2000);
    lcdPrint("DataFlow", "Ready");
    return;
  }

  // Send the captured score to the backend only after a valid scan
  if (!apiStep3(current_id_assure, match_score)) {
    Serial.println("[ERROR] Authentication failed at server");
    lcdPrint("Auth Failed", "Server Error");
    current_state = STATE_IDLE;
    setLED(255, 0, 0);  // Red
    delay(2000);
    lcdPrint("DataFlow", "Ready");
    return;
  }
  
  if (match_score >= 40) {
    Serial.println("\n╔════════════════════════════════════════════════════╗");
    Serial.println("║         ✅ ACCESS GRANTED!                        ║");
    Serial.println("║         Welcome to DataFlow System                 ║");
    Serial.println("╚════════════════════════════════════════════════════╝\n");
    
    lcdPrint("ACCESS GRANTED", "Score: " + String(match_score));
    setLED(0, 255, 0);  // Green
    delay(3000);
  } else {
    Serial.println("\n╔════════════════════════════════════════════════════╗");
    Serial.println("║         ❌ ACCESS DENIED!                         ║");
    Serial.println("║         Fingerprint not recognized                 ║");
    Serial.println("╚════════════════════════════════════════════════════╝\n");
    
    lcdPrint("ACCESS DENIED", "Score: " + String(match_score));
    setLED(255, 0, 0);  // Red
    delay(3000);
  }
  
  current_state = STATE_IDLE;
  setLED(0, 255, 0);  // Green
}

// ==================== TEMPLATE MANAGEMENT ====================

uint8_t createEnrolledTemplate() {
  /*
   * Create a fingerprint template from the two captured images
   * This template is stored in the sensor's flash memory
   */
  Serial.println("[TEMPLATE] Creating enrollment template...");
  
  // Create template from the two character files in slots 1 and 2
  uint8_t p = finger.createModel();
  
  if (p == FINGERPRINT_OK) {
    Serial.println("[OK] Template created successfully!");
    Serial.print("[TEMPLATE ID] Template #");
    Serial.println(finger.templateCount);
    Serial.print("[QUALITY] Quality: ");
    Serial.println(finger.confidence);
    
    // Store template to fingerprint_buffer for API transmission
    // (In real implementation, you'd read from sensor memory)
    captureTemplateData();
    
    return 1;
  } else if (p == FINGERPRINT_ENROLLMISMATCH) {
    Serial.println("[ERROR] Fingerprints do not match");
    return 0;
  } else {
    Serial.println("[ERROR] Unknown error creating template");
    return 0;
  }
}

void captureTemplateData() {
  /*
   * Capture fingerprint template data from sensor
   * In a real implementation, you would:
   * 1. Read from sensor memory
   * 2. Convert to hex string
   * 3. Store in fingerprint_buffer
   */
  
  // For this example, we'll create a representative template
  // In production, use: finger.readTemplate(fingerprint_buffer, buffer_len);
  
  // Simulated template data (32 bytes representing biometric data)
  uint8_t template_data[] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F
  };
  
  memcpy(fingerprint_buffer, template_data, sizeof(template_data));
  fingerprint_buffer_len = sizeof(template_data);
  
  Serial.print("[BUFFER] Template data captured, length: ");
  Serial.println(fingerprint_buffer_len);
}

String templateToHexString() {
  /*
   * Convert fingerprint template to hex string for API transmission
   */
  String hex_string = "";
  for (int i = 0; i < fingerprint_buffer_len; i++) {
    if (fingerprint_buffer[i] < 16) hex_string += "0";
    hex_string += String(fingerprint_buffer[i], HEX);
  }
  return hex_string;
}

// ==================== API COMMUNICATION ====================

bool createUserRecord(String id_assure, String email) {
  /*
   * Create biometric assurance record in API
   * Endpoint: POST /biometric/assures
   */
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[OFFLINE] No WiFi connection - continuing with local data");
    return true;
  }
  
  HTTPClient http;
  String url = apiServer + "/biometric/assures";
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  
  // Create JSON payload
  StaticJsonDocument<200> doc;
  doc["id_assure"] = id_assure;
  doc["email"] = email;
  doc["fingerprint_slot"] = 0;
  
  String payload;
  serializeJson(doc, payload);
  
  Serial.print("[API] Creating user record: ");
  Serial.println(payload);
  
  int httpCode = http.POST(payload);
  String response = http.getString();
  
  http.end();
  
  if (httpCode == 201 || httpCode == 409) {  // 409 = already exists
    Serial.println("[OK] User record created/exists");
    return true;
  } else {
    Serial.print("[ERROR] HTTP ");
    Serial.print(httpCode);
    Serial.print(": ");
    Serial.println(response);
    return false;
  }
}

bool sendEnrollmentToAPI(String id_assure) {
  /*
   * Send enrolled fingerprint template to API
   * Endpoint: PATCH /biometric/assures/{id}/enroll
   */
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[OFFLINE] No WiFi - enrollment not sent to API");
    return false;
  }
  
  HTTPClient http;
  String url = apiServer + "/biometric/assures/" + id_assure + "/enroll";
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  
  // Create JSON payload with fingerprint template
  StaticJsonDocument<512> doc;
  doc["fingerprint_template"] = templateToHexString();
  
  String payload;
  serializeJson(doc, payload);
  
  Serial.print("[API] Sending enrollment: ");
  Serial.println(url);
  
  int httpCode = http.sendRequest("PATCH", payload);
  String response = http.getString();
  
  http.end();
  
  if (httpCode == 200) {
    Serial.println("[OK] Enrollment sent to API");
    return true;
  } else {
    Serial.print("[ERROR] HTTP ");
    Serial.print(httpCode);
    Serial.print(": ");
    Serial.println(response);
    return false;
  }
}

String fetchAssureEmail(String id_assure) {
  /*
   * Fetch assure record from API and return email if exists
   * Returns empty string if not found or on error
   */
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[OFFLINE] No WiFi available");
    return "";
  }

  HTTPClient http;
  String url = apiServer + "/biometric/assures/" + id_assure;
  http.begin(url);
  http.setTimeout(10000);

  Serial.print("[API] GET ");
  Serial.println(url);

  int httpCode = http.GET();
  String response = http.getString();
  http.end();

  if (httpCode == 200) {
    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, response);
    if (err) {
      Serial.println("[ERROR] Failed to parse assure JSON");
      return "";
    }
    const char* email = doc["email"] | "";
    return String(email);
  } else if (httpCode == 404) {
    Serial.println("[INFO] Assure not found (404)");
    return "";
  } else {
    Serial.print("[ERROR] HTTP "); Serial.println(httpCode);
    return "";
  }
}

// apiStep1: returns 1=success, -1=id not found, 0=other error
int apiStep1(String id_assure, String &masked_email_out) {
  /*
   * API Step 1: Generate OTP
   * Endpoint: POST /auth/step1
   * Request: {id_assure}
   * Response: {message, email_hint, expires_in}
   */
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[OFFLINE] No WiFi - generating local OTP");
    // Generate local 6-digit OTP
    randomSeed(micros());
    uint32_t otp = random(100000, 999999);
    Serial.print("[LOCAL OTP] ");
    Serial.println(otp);
    masked_email_out = "";
    return true;
  }
  
  HTTPClient http;
  String url = apiServer + "/auth/step1";
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  
  StaticJsonDocument<200> doc;
  doc["id_assure"] = id_assure;
  
  String payload;
  serializeJson(doc, payload);
  
  Serial.print("[API STEP 1] Generating OTP for: ");
  Serial.println(id_assure);
  
  int httpCode = http.POST(payload);
  String response = http.getString();
  
  http.end();
  
  if (httpCode == 200) {
    StaticJsonDocument<256> response_doc;
    DeserializationError err = deserializeJson(response_doc, response);
    if (!err) {
      masked_email_out = response_doc["masked_email"] | "";
    } else {
      masked_email_out = "";
    }
    Serial.println("[OK] OTP generated and sent to email");
    Serial.println("[RESPONSE] " + response);
    return 1;
  } else if (httpCode == 404) {
    Serial.println("[ERROR] ID not found");
    return -1;
  } else {
    Serial.print("[ERROR] HTTP ");
    Serial.print(httpCode);
    Serial.print(": ");
    Serial.println(response);
    return 0;
  }
}

// apiStep2: returns 1=success, -1=invalid otp, 0=other error
int apiStep2(String id_assure, String otp_code) {
  /*
   * API Step 2: Verify OTP
   * Endpoint: POST /auth/step2
   * Request: {id_assure, otp}
   * Response: {fingerprint_template, slot} or {error}
   */
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[OFFLINE] No WiFi - skipping OTP verification");
    return true;
  }
  
  HTTPClient http;
  String url = apiServer + "/auth/step2";
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  
  StaticJsonDocument<200> doc;
  doc["id_assure"] = id_assure;
  doc["otp"] = otp_code;
  
  String payload;
  serializeJson(doc, payload);
  
  Serial.print("[API STEP 2] Verifying OTP: ");
  Serial.println(otp_code);
  
  int httpCode = http.POST(payload);
  String response = http.getString();
  
  http.end();
  
  if (httpCode == 200) {
    Serial.println("[OK] OTP verified successfully");
    Serial.println("[RESPONSE] " + response);
    return 1;
  } else if (httpCode == 401) {
    Serial.println("[ERROR] Invalid OTP");
    return -1;
  } else {
    Serial.print("[ERROR] HTTP ");
    Serial.print(httpCode);
    Serial.print(": ");
    Serial.println(response);
    return 0;
  }
}

bool apiStep3(String id_assure, uint8_t fingerprint_score) {
  /*
   * API Step 3: Verify Fingerprint
   * Endpoint: POST /auth/step3
   * Request: {id_assure, fingerprint_score}
   * Response: {status, message, score}
   */
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[OFFLINE] No WiFi - checking locally");
    if (fingerprint_score >= 40) {
      Serial.println("[LOCAL] Access granted");
      return true;
    } else {
      Serial.println("[LOCAL] Access denied");
      return false;
    }
  }
  
  HTTPClient http;
  String url = apiServer + "/auth/step3";
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  
  StaticJsonDocument<200> doc;
  doc["id_assure"] = id_assure;
  doc["fingerprint_score"] = fingerprint_score;
  
  String payload;
  serializeJson(doc, payload);
  
  Serial.print("[API STEP 3] Sending fingerprint score: ");
  Serial.println(fingerprint_score);
  
  int httpCode = http.POST(payload);
  String response = http.getString();
  
  http.end();
  
  if (httpCode == 200) {
    Serial.println("[OK] Authentication successful!");
    Serial.println("[RESPONSE] " + response);
    return true;
  } else if (httpCode == 401) {
    Serial.println("[DENIED] Fingerprint not recognized");
    Serial.println("[RESPONSE] " + response);
    return false;
  } else {
    Serial.print("[ERROR] HTTP ");
    Serial.print(httpCode);
    Serial.print(": ");
    Serial.println(response);
    return false;
  }
}

// ==================== WiFi & NETWORK ====================

void connectToWiFi() {
  /*
   * Connect to WiFi network
   * Configure SSID and PASSWORD at top of file
   */
  
  Serial.print("[WIFI] Connecting to ");
  Serial.println(SSID);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("[OK] WiFi connected!");
    Serial.print("[IP] ");
    Serial.println(WiFi.localIP());
    setLED(0, 255, 0);  // Green
  } else {
    Serial.println();
    Serial.println("[WARNING] WiFi connection failed");
    Serial.println("[INFO] System will work offline mode");
    setLED(255, 165, 0);  // Orange
  }
}

bool testAPIConnection() {
  /*
   * Test connection to API server
   */
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[OFFLINE] No WiFi available");
    return false;
  }
  
  HTTPClient http;
  http.begin(apiServer + "/health");
  http.setTimeout(5000);
  
  int httpCode = http.GET();
  String response = http.getString();
  bool success = (httpCode == 200);
  
  http.end();
  
  if (success) {
    Serial.println("[OK] API server is reachable");
    return true;
  } else {
    Serial.print("[OFFLINE] API unreachable (" + apiServer + "): HTTP ");
    Serial.println(httpCode);
    if (response.length() > 0) {
      Serial.print("[OFFLINE] Response: ");
      Serial.println(response);
    }
    return false;
  }
}

/* Removed runtime serial API server prompt per user request. */

void initKeypad() {
  Serial.println("[KEYPAD] 4x4 keypad initialized");
  customKeypad.setDebounceTime(80);
  customKeypad.setHoldTime(300);
}

void handleKeypadCommand(char key) {
  if (key == 'A') {
    Serial.println("[KEYPAD] A -> enrollment");
    startEnrollmentFlow();
  } else if (key == 'B') {
    Serial.println("[KEYPAD] B -> verification");
    startVerificationFlow();
  } else if (key == 'C') {
    Serial.println("[KEYPAD] C -> status");
    printSystemStatus();
  } else if (key == 'D') {
    Serial.println("[KEYPAD] D -> reset");
    ESP.restart();
  }
}

void handleIdleKeypadEntry(char key) {
  if (key == 'C') {
    pending_id_entry = "";
    lcdPrint("Enter ID then #", "Cleared");
    return;
  }

  if (key == '*') {
    if (pending_id_entry.length() > 0) {
      pending_id_entry.remove(pending_id_entry.length() - 1);
    }
  } else if (key == '#') {
    if (pending_id_entry.length() > 0) {
      String id_to_verify = pending_id_entry;
      pending_id_entry = "";
      startVerificationFlowWithId(id_to_verify);
    } else {
      // No digits typed yet: treat '#' as "begin verification" and prompt for ID
      startVerificationFlow();
    }
    return;
  } else if (isDigit(key) && pending_id_entry.length() < 16) {
    pending_id_entry += key;
  } else {
    return;
  }

  lcdPrint("Enter ID then #", pending_id_entry);
}

String readKeypadInput(const String& title, const String& subtitle, bool secret, uint8_t maxLen) {
  String input = "";
  unsigned long timeout_at = millis() + 60000;

  lcdPrint(title, subtitle);
  Serial.print("[KEYPAD INPUT] ");
  Serial.print(title);
  Serial.print(" - ");
  Serial.println(subtitle);

  while (millis() < timeout_at) {
    if (Serial.available()) {
      char serial_key = Serial.read();
      if (serial_key == '\n' || serial_key == '\r') {
        if (input.length() > 0) {
          Serial.println();
          return input;
        }
      } else if (serial_key == 'c' || serial_key == 'C') {
        input = "";
        Serial.println();
      } else if (serial_key == '*') {
        if (input.length() > 0) {
          input.remove(input.length() - 1);
          Serial.print("\b \b");
        }
      } else if (input.length() < maxLen && (isAlphaNumeric(serial_key) || serial_key == '-' || serial_key == '_')) {
        input += serial_key;
        Serial.print(secret ? '*' : serial_key);
      }
    }

    char key = customKeypad.getKey();
    if (key) {
      if (key == '#') {
        if (input.length() > 0) {
          Serial.println();
          return input;
        }
      } else if (key == 'C') {
        input = "";
      } else if (key == '*') {
        if (input.length() > 0) {
          input.remove(input.length() - 1);
        }
      } else if (input.length() < maxLen && (isAlphaNumeric(key) || key == '-' || key == '_')) {
        input += key;
        Serial.print(secret ? '*' : key);
      }
    }

    String display = input;
    if (secret) {
      display = "";
      for (int i = 0; i < input.length(); i++) {
        display += "*";
      }
    }
    lcdPrint(title, display);
    delay(20);
  }

  Serial.println("[KEYPAD INPUT] Timeout");
  return "";
}

// ==================== UTILITY FUNCTIONS ====================

void setLED(uint8_t r, uint8_t g, uint8_t b) {
  /*
   * Set RGB LED status indicator
   * Uses PWM for brightness control
   * For simple LED: digitalWrite(LED_PIN, brightness > 0)
   * 
   * For RGB LED on pins: LED_R, LED_G, LED_B
   * Uncomment and configure as needed
   */
  
  // Uncomment for RGB LED:
  // analogWrite(LED_R_PIN, r);
  // analogWrite(LED_G_PIN, g);
  // analogWrite(LED_B_PIN, b);
  
  // For simple LED:
  digitalWrite(LED_PIN, (r + g + b) > 0);
  
  String color = "";
  if (r > 0 && g == 0 && b == 0) color = "RED";
  else if (r == 0 && g > 0 && b == 0) color = "GREEN";
  else if (r == 0 && g == 0 && b > 0) color = "BLUE";
  else if (r > 0 && g > 0 && b == 0) color = "YELLOW";
  else if (r > 0 && g == 165 && b == 0) color = "ORANGE";
  else color = "OFF";
  
  Serial.print("[LED] ");
  Serial.println(color);
}

void handleSerialCommand(String command) {
  /*
   * Handle commands from Serial monitor
   * Commands:
   *   "ENROLL" - Start enrollment
   *   "VERIFY" - Start verification
   *   "STATUS" - Show system status
   *   "RESET" - Reset system
   */
  
  if (command == "ENROLL") {
    startEnrollmentFlow();
  } else if (command == "VERIFY") {
    startVerificationFlow();
  } else if (command == "STATUS") {
    printSystemStatus();
  } else if (command == "RESET") {
    ESP.restart();
  } else if (command == "WIFI") {
    connectToWiFi();
  } else {
    Serial.println("[UNKNOWN] Command not recognized");
    Serial.println("[HELP] Available commands: ENROLL, VERIFY, STATUS, RESET, WIFI");
  }
}

void printSystemStatus() {
  /*
   * Print current system status
   */
  
  Serial.println("\n╔════════════════════════════════════════════════════╗");
  Serial.println("║           SYSTEM STATUS REPORT                     ║");
  Serial.println("╚════════════════════════════════════════════════════╝");
  Serial.print("State: ");
  switch (current_state) {
    case STATE_IDLE: Serial.println("IDLE"); break;
    case STATE_ENROLLING_STEP1: Serial.println("ENROLLING (Step 1)"); break;
    case STATE_ENROLLING_STEP2: Serial.println("ENROLLING (Step 2)"); break;
    case STATE_VERIFYING: Serial.println("VERIFYING"); break;
    case STATE_ERROR: Serial.println("ERROR"); break;
  }
  
  Serial.print("WiFi: ");
  Serial.println(WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED");
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("Signal: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  }
  
  Serial.print("Current User: ");
  Serial.println(current_id_assure.length() > 0 ? current_id_assure : "NONE");
  
  Serial.print("Fingerprint Sensor: ");
  Serial.println(finger.verifyPassword() ? "OK" : "DISCONNECTED");
  
  Serial.println("\n[BUTTONS]");
  Serial.println("GPIO 32 (BUTTON_ENROLL) - Start Enrollment");
  Serial.println("GPIO 33 (BUTTON_VERIFY) - Start Verification");
  Serial.println("\n[SERIAL COMMANDS]");
  Serial.println("Type 'ENROLL', 'VERIFY', 'STATUS', 'RESET', or 'WIFI'");
  Serial.println();
}

// ==================== LCD DISPLAY FUNCTIONS ====================

bool initLCD() {
  /*
   * Initialize I2C LCD display
   * LCD_ADDR: 0x27 (common) or 0x3F (alternative)
   */

  lcd.init();
  lcd.backlight();
  lcd.clear();

  // Display startup message
  lcd.setCursor(0, 0);
  lcd.print("DataFlow");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  delay(2000);
  lcd.clear();

  Serial.println("[OK] LCD initialized successfully");
  return true;
}

void lcdPrint(String line1, String line2) {
  /*
   * Display two lines on LCD
   * Automatically truncates to fit display width (LCD_COLS)
   * 
   * Example: lcdPrint("STEP 1/3: ID", "Enter value")
   */

  lcd.clear();

  // Line 1: Truncate if too long
  if (line1.length() > LCD_COLS) {
    line1 = line1.substring(0, LCD_COLS);
  }
  lcd.setCursor(0, 0);
  lcd.print(line1);

  // Line 2: Truncate if too long
  if (line2.length() > LCD_COLS) {
    line2 = line2.substring(0, LCD_COLS);
  }
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void lcdShowProgress(String title, int progress) {
  /*
   * Display progress bar on LCD
   * progress: 0-100
   * 
   * Example: lcdShowProgress("Scanning", 50)
   */

  lcd.clear();

  // Title
  if (title.length() > LCD_COLS) {
    title = title.substring(0, LCD_COLS);
  }
  lcd.setCursor(0, 0);
  lcd.print(title);

  // Progress bar (using # characters)
  int bar_length = 16;  // Full width
  int filled = (progress * bar_length) / 100;

  String bar = "";
  for (int i = 0; i < filled; i++) bar += "#";
  for (int i = filled; i < bar_length; i++) bar += "-";

  lcd.setCursor(0, 1);
  lcd.print(bar);
}

void lcdError(String error_msg) {
  /*
   * Display error message on LCD
   * Flashes red LED and shows error on display
   */

  lcdPrint("ERROR", error_msg);
  setLED(255, 0, 0);  // Red
}

void lcdSuccess(String success_msg) {
  /*
   * Display success message on LCD
   * Flashes green LED and shows message
   */

  lcdPrint("SUCCESS", success_msg);
  setLED(0, 255, 0);  // Green
}

// ==================== END OF CODE ====================

/*
 * LCD DISPLAY SETUP INSTRUCTIONS
 * 
 * SUPPORTED LCD TYPES:
 * - 16x2 LCD with I2C backpack (most common)
 * - 20x4 LCD with I2C backpack
 * - Other I2C LCD modules
 * 
 * WIRING (I2C Interface):
 * LCD Pin | ESP32 Pin | Description
 * --------|-----------|------------
 *  VCC   | 5V        | Power (+5V)
 *  GND   | GND       | Ground
 *  SDA   | GPIO21    | I2C Data Line
 *  SCL   | GPIO22    | I2C Clock Line
 * 
 * Note: Some ESP32 boards use different I2C pins:
 * - GPIO4 (SDA) and GPIO5 (SCL) for alternate I2C bus
 * - Check your board's datasheet if needed
 * 
 * LIBRARY INSTALLATION:
 * 1. Sketch → Include Library → Manage Libraries
 * 2. Search: "LiquidCrystal I2C" by Frank de Brabander
 * 3. Install the library (currently in use)
 * 
 * 4. Alternative: "LiquidCrystal_I2C" by Marco Schwartz
 *    (Use if above doesn't work)
 * 
 * LCD ADDRESS DETECTION:
 * If LCD doesn't initialize, find correct I2C address:
 * 
 * // Add this code in setup() temporarily:
 * Wire.begin(21, 22);  // SDA, SCL
 * Serial.println("Scanning I2C devices...");
 * 
 * byte address;
 * int devices = 0;
 * for(address = 1; address < 127; address++) {
 *   Wire.beginTransmission(address);
 *   if(Wire.endTransmission() == 0) {
 *     Serial.print("Found device at 0x");
 *     Serial.println(address, HEX);
 *     devices++;
 *   }
 * }
 * 
 * Common LCD addresses:
 * - 0x27 (most common)
 * - 0x3F (alternative)
 * - 0x25, 0x26, 0x2D, 0x2E
 * 
 * UPDATE IN CODE:
 * #define LCD_ADDR 0x27  // Change this to your address
 * 
 * LCD DISPLAY CONFIGURATION:
 * Standard 16x2 (default):
 *   #define LCD_COLS 16
 *   #define LCD_ROWS 2
 * 
 * For 20x4 display:
 *   #define LCD_COLS 20
 *   #define LCD_ROWS 4
 * 
 * USAGE IN CODE:
 * 
 * Display two lines:
 *   lcdPrint("STEP 1/3: ID", "Enter ID");
 * 
 * Show progress bar:
 *   lcdShowProgress("Scanning", 50);  // 50% progress
 * 
 * Show error:
 *   lcdError("Invalid OTP");
 * 
 * Show success:
 *   lcdSuccess("Access Granted");
 * 
 * 3-STEP AUTHENTICATION DISPLAY SEQUENCE:
 * 
 * ENROLLMENT:
 * ┌─────────────────────────────────┐
 * │ DataFlow                        │ ← Startup
 * │ Ready                           │
 * ├─────────────────────────────────┤
 * │ ENROLLMENT MODE                 │
 * │ 2-Step Process                  │
 * ├─────────────────────────────────┤
 * │ Enter ID:                       │
 * │ Serial Monitor                  │
 * ├─────────────────────────────────┤
 * │ ID: TEST20260518                │
 * │                                 │
 * ├─────────────────────────────────┤
 * │ ENROLL STEP 1/2                 │
 * │ Place Finger                    │
 * ├─────────────────────────────────┤
 * │ Image Captured                  │
 * │ Processing...                   │
 * ├─────────────────────────────────┤
 * │ Step 1 OK                       │
 * │ Saved                           │
 * ├─────────────────────────────────┤
 * │ ENROLL STEP 2/2                 │
 * │ Remove & Place                  │
 * ├─────────────────────────────────┤
 * │ Match OK!                       │
 * │ Score: 95                       │
 * ├─────────────────────────────────┤
 * │ ✅ ENROLLMENT SUCCESSFUL!       │
 * │ Ready for verification          │
 * └─────────────────────────────────┘
 * 
 * AUTHENTICATION (3FA):
 * ┌─────────────────────────────────┐
 * │ AUTHENTICATION                  │
 * │ 3-Step Process                  │
 * ├─────────────────────────────────┤
 * │ STEP 1/3: ID                    │
 * │ Serial Monitor                  │
 * ├─────────────────────────────────┤
 * │ ID: TEST20260518                │
 * │                                 │
 * ├─────────────────────────────────┤
 * │ Generating OTP...               │
 * │                                 │
 * ├─────────────────────────────────┤
 * │ OTP Sent to                     │
 * │ Email                           │
 * ├─────────────────────────────────┤
 * │ STEP 2/3: OTP                   │
 * │ Enter 6 digits                  │
 * ├─────────────────────────────────┤
 * │ OTP: 123456                     │
 * │ Verifying...                    │
 * ├─────────────────────────────────┤
 * │ OTP Valid!                      │
 * │ Proceed...                      │
 * ├─────────────────────────────────┤
 * │ STEP 3/3                        │
 * │ Scan Fingerprint                │
 * ├─────────────────────────────────┤
 * │ Match Found!                    │
 * │ Score: 85                       │
 * ├─────────────────────────────────┤
 * │ ACCESS GRANTED                  │
 * │ Score: 85                       │
 * ├─────────────────────────────────┤
 * │ Welcome!                        │
 * │ DataFlow System                 │
 * └─────────────────────────────────┘
 * 
 * TROUBLESHOOTING LCD:
 * 
 * 1. LCD not showing anything?
 *    - Check I2C wiring (SDA/SCL)
 *    - Verify I2C address (use scanner code above)
 *    - Check backlight brightness knob on I2C module
 *    - Power on/off LCD module
 * 
 * 2. Text is garbled?
 *    - Wrong I2C address - run address scanner
 *    - LCD library version mismatch
 *    - Try "LiquidCrystal_I2C" by Marco Schwartz
 * 
 * 3. I2C not detected?
 *    - Check power (VCC/GND connection)
 *    - Verify SDA/SCL pins
 *    - Add pull-up resistors (usually built-in on backpack)
 *    - Try different I2C pins if available
 * 
 * 4. LCD display too dim/bright?
 *    - Adjust potentiometer on I2C backpack
 *    - (Small blue knob on the module)
 * 
 * TIPS:
 * - Test I2C communication before loading fingerprint code
 * - Ensure LCD library is installed before uploading
 * - Use Serial Monitor to debug LCD initialization
 * - LCD display updates in real-time with all events
 * - Progress bars help users see system status
 * - Error/success messages improve user experience
 * 
 * OPTIONAL ENHANCEMENTS:
 * 1. Add custom characters (spinner, arrows, etc.)
 * 2. Implement scrolling for long messages
 * 3. Add timeout indicators
 * 4. Show WiFi signal strength
 * 5. Display temperature/humidity sensors
 * 6. Add language support (English/French)
*/
