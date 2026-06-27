/*
 * BIOMETRIC GUARDIAN - DataFlow Assurance
 * Cahier des Charges v1.0 - Avril 2026
 * 
 * 3-Factor Authentication System:
 * Factor 1: ID Entry (4x4 Keypad)
 * Factor 2: OTP Verification (Email)
 * Factor 3: Fingerprint Biometrics (AS608)
 * 
 * Hardware: ESP32 + AS608 + LCD 16x2 + 4x4 Keypad + LEDs + Buzzer
 * Power: USB from PC (no external adapter needed)
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

// ==================== WIFI CONFIGURATION ====================
const char* SSID = "Ooredoo-32251D";
const char* PASSWORD = "496E6859Er!76";
const char* API_URL = "http://192.168.0.124:5001";

// ==================== AS608 UART CONFIGURATION ====================
#define RX_PIN 16  // GPIO16 - AS608 TX
#define TX_PIN 17  // GPIO17 - AS608 RX
#define BAUD_RATE 57600

HardwareSerial AS608Serial(2);  // UART2 for AS608

// ==================== LCD I2C INTERFACE CONFIGURATION ====================
// I2C Address: 0x27 (alternative: 0x3F)
#define SDA_PIN 21  // GPIO21 - I2C SDA
#define SCL_PIN 22  // GPIO22 - I2C SCL

LiquidCrystal_I2C lcd(0x27, 16, 2);  // 16 columns, 2 rows

// ==================== 4x3 KEYPAD CONFIGURATION ====================
// Note: Column 4 (GPIO 32) removed - only using 3 columns
// Column 4 contained A, B, C, D which are not needed
const byte ROWS = 4;
const byte COLS = 3;

char hexaKeys[ROWS][COLS] = {
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};

// Keypad Rows: GPIO 13, 12, 14, 27
// Keypad Cols: GPIO 26, 25, 33 (Column 4 GPIO 32 not used)
byte rowPins[ROWS] = {13, 12, 14, 27};      // Row pinouts
byte colPins[COLS] = {26, 25, 33};          // Column pinouts (3 columns only)

Keypad customKeypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS);

// ==================== LED CONFIGURATION ====================
#define LED_GREEN 2    // GPIO2 - Green LED (success)
#define LED_RED 4      // GPIO4 - Red LED (failure)
#define BUZZER 15      // GPIO15 - Buzzer (changed from GPIO5 to avoid LCD conflict)

// ==================== GLOBAL VARIABLES ====================
String user_id = "";
String otp_code = "";
String fingerprint_template = "";
int fingerprint_score = 0;
bool is_authenticated = false;

// ==================== FUNCTION DECLARATIONS ====================
void setup_wifi();
void setup_sensor();
void setup_lcd();
void setup_pins();
void show_welcome_screen();
void input_user_id();
void step1_request_otp();
void input_otp();
void step2_verify_otp();
void step3_verify_fingerprint();
void simulate_fingerprint_read();
void led_blink(int pin, int times, int delay_ms);
void buzzer_beep(int frequency, int duration);
void lcd_print_line(int line, String text);
void lcd_clear_line(int line);

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n===== BIOMETRIC GUARDIAN =====");
  Serial.println("Cahier des Charges v1.0");
  Serial.println("DataFlow Assurance IoT");
  
  // Initialize components
  setup_pins();
  setup_lcd();
  setup_wifi();
  setup_sensor();
  
  show_welcome_screen();
}

// ==================== MAIN LOOP ====================
void loop() {
  // Wait for user to press # to start authentication
  char key = customKeypad.getKey();
  
  if (key == '#') {
    // Start authentication sequence
    Serial.println("\n[AUTH] Starting 3-factor authentication...");
    
    input_user_id();
    
    if (user_id.length() == 0) {
      lcd_print_line(0, "Erreur: ID vide");
      buzzer_beep(100, 500);  // Low frequency for error
      delay(2000);
      show_welcome_screen();
      return;
    }
    
    // Step 1: Request OTP
    step1_request_otp();
    delay(1000);
    
    // Step 2: Input and Verify OTP
    input_otp();
    step2_verify_otp();
    delay(1000);
    
    // Step 3: Fingerprint Verification
    step3_verify_fingerprint();
    delay(2000);
    
    // Show result
    if (is_authenticated) {
      Serial.println("\n✅ AUTHENTICATION SUCCESSFUL!");
      lcd_print_line(0, "Acces Autorise");
      lcd_print_line(1, "Bienvenue!");
      led_blink(LED_GREEN, 3, 500);
      buzzer_beep(1000, 1000);  // High frequency for success
    } else {
      Serial.println("\n❌ AUTHENTICATION FAILED!");
      lcd_print_line(0, "Acces Refuse");
      lcd_print_line(1, "Erreur");
      led_blink(LED_RED, 3, 300);
      buzzer_beep(200, 300);
      buzzer_beep(200, 300);
    }
    
    delay(3000);
    show_welcome_screen();
    
    // Reset for next attempt
    user_id = "";
    otp_code = "";
    is_authenticated = false;
  }
}

// ==================== LCD SETUP ====================
void setup_lcd() {
  // Initialize I2C
  Wire.begin(SDA_PIN, SCL_PIN);
  delay(100);
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();  // Turn on backlight
  lcd.print("Init...");
  delay(500);
}

// ==================== PIN SETUP ====================
void setup_pins() {
  // LED pins
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  
  // Initialize all to LOW
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, LOW);
  digitalWrite(BUZZER, LOW);
}

// ==================== WELCOME SCREEN ====================
void show_welcome_screen() {
  Serial.println("\n[LCD] Showing welcome screen...");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Biometric Guard");
  lcd.setCursor(0, 1);
  lcd.print("Appuyez # Start");
  
  digitalWrite(LED_GREEN, HIGH);
  delay(200);
  digitalWrite(LED_GREEN, LOW);
}

// ==================== INPUT USER ID ====================
void input_user_id() {
  Serial.println("[INPUT] Waiting for user ID...");
  Serial.println("[INPUT] Enter ID (via Serial Monitor or Keypad, then press # or Enter):");
  lcd_clear_line(0);
  lcd_clear_line(1);
  lcd.setCursor(0, 0);
  lcd.print("Entrez ID:");
  
  user_id = "";
  unsigned long timeout = millis() + 60000;  // 60 second timeout
  
  while (user_id.length() < 20 && millis() < timeout) {
    // Check Serial input first (for testing without keypad)
    if (Serial.available()) {
      char key = Serial.read();
      if (key == '\n' || key == '\r') {
        if (user_id.length() > 0) {
          Serial.println("\n[INPUT] ID entered via Serial: " + user_id);
          return;
        }
      } else if (isDigit(key)) {
        user_id += key;
        Serial.print(key);  // Echo the input
      } else if (key == '*' || key == 'c' || key == 'C') {
        // Backspace on '*' or 'c'
        if (user_id.length() > 0) {
          user_id.remove(user_id.length() - 1);
          Serial.print("\b \b");  // Backspace visual feedback
        }
      }
    }
    
    // Also check keypad
    char key = customKeypad.getKey();
    if (key) {
      if (key == '#') {
        if (user_id.length() > 0) {
          Serial.println("\n[INPUT] ID entered via Keypad: " + user_id);
          return;
        }
      } else if (key == '*') {
        if (user_id.length() > 0) {
          user_id.remove(user_id.length() - 1);
        }
      } else if (isDigit(key)) {
        user_id += key;
      }
    }
    
    // Display ID on LCD
    lcd_print_line(1, user_id);
    delay(100);
  }
  
  if (user_id.length() == 0) {
    Serial.println("[INPUT] ID input timeout!");
  }
}

// ==================== STEP 1: REQUEST OTP ====================
void step1_request_otp() {
  Serial.println("\n[STEP 1] Requesting OTP...");
  lcd_clear_line(0);
  lcd_clear_line(1);
  lcd.setCursor(0, 0);
  lcd.print("Envoi OTP...");
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[ERROR] WiFi not connected");
    lcd_print_line(1, "Erreur WiFi");
    buzzer_beep(200, 500);
    return;
  }
  
  HTTPClient http;
  String endpoint = String(API_URL) + "/auth/step1";
  
  http.begin(endpoint);
  http.addHeader("Content-Type", "application/json");
  
  String payload = "{\"id_assure\":\"" + user_id + "\"}";
  
  int httpCode = http.POST(payload);
  String response = http.getString();
  http.end();
  
  Serial.println("[HTTP] Status: " + String(httpCode));
  Serial.println("[HTTP] Response: " + response);
  
  if (httpCode == 200) {
    DynamicJsonDocument doc(512);
    deserializeJson(doc, response);
    
    String email_hint = doc["email_hint"].as<String>();
    
    Serial.println("[STEP 1] ✅ OTP generated and sent!");
    lcd_clear_line(0);
    lcd_clear_line(1);
    lcd.setCursor(0, 0);
    lcd.print("Code envoye!");
    lcd.setCursor(0, 1);
    lcd.print("Email: " + email_hint);
    
    led_blink(LED_GREEN, 2, 300);
    buzzer_beep(1000, 200);
    delay(2000);
  } else {
    Serial.println("[STEP 1] ❌ Failed to get OTP");
    lcd_print_line(0, "ID Inconnu");
    led_blink(LED_RED, 3, 300);
    buzzer_beep(200, 500);
  }
}

// ==================== INPUT OTP ====================
void input_otp() {
  Serial.println("[INPUT] Waiting for OTP...");
  Serial.println("[INPUT] Enter 6-digit OTP (via Serial Monitor or Keypad):");
  lcd_clear_line(0);
  lcd_clear_line(1);
  lcd.setCursor(0, 0);
  lcd.print("Entrez OTP:");
  
  otp_code = "";
  unsigned long timeout = millis() + 60000;  // 60 second timeout
  
  while (otp_code.length() < 6 && millis() < timeout) {
    // Check Serial input first (for testing without keypad)
    if (Serial.available()) {
      char key = Serial.read();
      if (key == '\n' || key == '\r') {
        if (otp_code.length() == 6) {
          Serial.println("[INPUT] OTP entered via Serial: " + otp_code);
          return;
        }
      } else if (isDigit(key)) {
        otp_code += key;
        Serial.print("*");  // Echo as asterisk for security
      } else if (key == 'c' || key == 'C') {
        // Clear on 'c'
        otp_code = "";
        Serial.println("\n[INPUT] Cleared");
      }
    }
    
    // Also check keypad
    char key = customKeypad.getKey();
    if (key) {
      if (key == '#') {
        if (otp_code.length() == 6) {
          Serial.println("\n[INPUT] OTP entered via Keypad: " + otp_code);
          return;
        }
      } else if (key == '*') {
        if (otp_code.length() > 0) {
          otp_code.remove(otp_code.length() - 1);
        }
      } else if (isDigit(key)) {
        otp_code += key;
      }
    }
    
    // Display OTP on LCD (masked for security)
    String masked = "";
    for (int i = 0; i < otp_code.length(); i++) {
      masked += "*";
    }
    lcd_print_line(1, masked + " " + String(6 - otp_code.length()));
    delay(100);
  }
  
  if (otp_code.length() < 6) {
    Serial.println("[INPUT] OTP input timeout!");
  }
}

// ==================== STEP 2: VERIFY OTP ====================
void step2_verify_otp() {
  Serial.println("\n[STEP 2] Verifying OTP...");
  lcd_clear_line(0);
  lcd_clear_line(1);
  lcd.setCursor(0, 0);
  lcd.print("Verification...");
  
  if (otp_code.length() == 0) {
    Serial.println("[STEP 2] ❌ No OTP provided");
    lcd_print_line(1, "OTP vide");
    return;
  }
  
  HTTPClient http;
  String endpoint = String(API_URL) + "/auth/step2";
  
  http.begin(endpoint);
  http.addHeader("Content-Type", "application/json");
  
  String payload = "{\"id_assure\":\"" + user_id + "\",\"otp\":\"" + otp_code + "\"}";
  
  int httpCode = http.POST(payload);
  String response = http.getString();
  http.end();
  
  Serial.println("[HTTP] Status: " + String(httpCode));
  
  if (httpCode == 200) {
    DynamicJsonDocument doc(2048);
    deserializeJson(doc, response);
    
    fingerprint_template = doc["fingerprint_template"].as<String>();
    
    Serial.println("[STEP 2] ✅ OTP verified!");
    lcd_clear_line(0);
    lcd_clear_line(1);
    lcd.setCursor(0, 0);
    lcd.print("OTP Valide!");
    lcd.setCursor(0, 1);
    lcd.print("Posez doigt...");
    
    led_blink(LED_GREEN, 1, 300);
    buzzer_beep(1000, 200);
    delay(2000);
  } else {
    Serial.println("[STEP 2] ❌ OTP verification failed");
    lcd_clear_line(0);
    lcd_clear_line(1);
    lcd.setCursor(0, 0);
    lcd.print("OTP Invalide!");
    lcd.setCursor(0, 1);
    lcd.print("ou Expire");
    
    led_blink(LED_RED, 3, 300);
    buzzer_beep(200, 300);
    buzzer_beep(200, 300);
  }
}

// ==================== STEP 3: VERIFY FINGERPRINT ====================
void step3_verify_fingerprint() {
  Serial.println("\n[STEP 3] Reading fingerprint...");
  lcd_clear_line(0);
  lcd_clear_line(1);
  lcd.setCursor(0, 0);
  lcd.print("Lecture empreinte");
  
  // Simulate fingerprint reading
  simulate_fingerprint_read();
  
  Serial.println("[FINGERPRINT] Score: " + String(fingerprint_score));
  
  // Send to API
  HTTPClient http;
  String endpoint = String(API_URL) + "/auth/step3";
  
  http.begin(endpoint);
  http.addHeader("Content-Type", "application/json");
  
  String payload = "{\"id_assure\":\"" + user_id + "\",\"fingerprint_score\":" + String(fingerprint_score) + "}";
  
  Serial.println("[STEP 3] Sending: " + payload);
  
  int httpCode = http.POST(payload);
  String response = http.getString();
  http.end();
  
  Serial.println("[HTTP] Status Code: " + String(httpCode));
  Serial.println("[HTTP] Response Body: " + response);
  
  if (httpCode == 200) {
    DynamicJsonDocument doc(512);
    DeserializationError error = deserializeJson(doc, response);
    
    if (error) {
      Serial.println("[JSON ERROR] Failed to parse: " + String(error.c_str()));
      Serial.println("[STEP 3] ❌ Invalid response format");
    } else {
      String status = doc["status"].as<String>();
      String message = doc["message"].as<String>();
      
      Serial.println("[STEP 3] Status from API: " + status);
      Serial.println("[STEP 3] Message: " + message);
      
      if (status == "SUCCESS") {
        is_authenticated = true;
        Serial.println("[STEP 3] ✅ FINGERPRINT VERIFIED!");
      } else if (status == "FAIL") {
        Serial.println("[STEP 3] ❌ Fingerprint mismatch - Score too low");
      } else if (status == "LOCKED") {
        Serial.println("[STEP 3] ❌ Account locked - Too many attempts");
      } else {
        Serial.println("[STEP 3] ❌ Unexpected status: " + status);
      }
    }
  } else if (httpCode == 401) {
    Serial.println("[STEP 3] ❌ Unauthorized (401) - Fingerprint verification failed");
  } else if (httpCode == 403) {
    Serial.println("[STEP 3] ❌ Forbidden (403) - Account locked");
  } else if (httpCode == 500) {
    Serial.println("[STEP 3] ❌ Server error (500) - Check Flask logs");
  } else if (httpCode == -1) {
    Serial.println("[STEP 3] ❌ Connection failed - Cannot reach API");
    Serial.println("[DEBUG] Check WiFi connection and API_URL: " + String(API_URL));
  } else {
    Serial.println("[STEP 3] ❌ Unexpected HTTP error: " + String(httpCode));
  }
}

// ==================== SIMULATE FINGERPRINT READING ====================
void simulate_fingerprint_read() {
  /*
   * AS608 Fingerprint Sensor Authentication:
   * 1. Capture fingerprint image from sensor
   * 2. Extract features/template
   * 3. Compare with stored template from database
   * 4. Return match score (0-100)
   */
  
  Serial.println("[FINGERPRINT] Reading from AS608 sensor...");
  Serial.println("[FINGERPRINT] Place your finger on the sensor...");
  lcd_clear_line(0);
  lcd_clear_line(1);
  lcd.setCursor(0, 0);
  lcd.print("Lecteur...");
  lcd.setCursor(0, 1);
  lcd.print("Doigt pret?");
  
  fingerprint_score = 0;
  
  // For testing: Simulated or Serial input
  // In production, use real AS608 functions below
  
  if (use_simulated_fingerprint()) {
    // Simulated mode: Ask for score via Serial/Keypad
    get_simulated_score();
  } else {
    // Real mode: Use AS608 sensor
    read_as608_fingerprint();
  }
  
  Serial.println("[FINGERPRINT] Match Score: " + String(fingerprint_score));
  
  if (fingerprint_score >= 50) {
    Serial.println("[FINGERPRINT] ✅ AUTHORIZED (Score >= 50)");
    lcd_print_line(0, "Authentifie!");
    lcd_print_line(1, "Score: " + String(fingerprint_score));
  } else {
    Serial.println("[FINGERPRINT] ❌ DENIED (Score < 50)");
    lcd_print_line(0, "Non reconnue");
    lcd_print_line(1, "Score: " + String(fingerprint_score));
  }
  delay(2000);
}

// ==================== CHECK IF USING SIMULATED MODE ====================
bool use_simulated_fingerprint() {
  // Check if we have a valid template from database
  if (fingerprint_template.length() == 0) {
    Serial.println("[FINGERPRINT] No template in database, using simulated mode");
    return true;
  }
  return false;  // Use real AS608
}

// ==================== GET SIMULATED SCORE (FOR TESTING) ====================
void get_simulated_score() {
  Serial.println("[INPUT] Enter simulated fingerprint score (0-100) via Serial Monitor:");
  
  String score_input = "";
  unsigned long timeout = millis() + 60000;
  
  lcd_print_line(0, "Mode simulation");
  lcd_print_line(1, "Score (0-100)?");
  
  while (score_input.length() < 3 && millis() < timeout) {
    if (Serial.available()) {
      char key = Serial.read();
      if (key == '\n' || key == '\r') {
        if (score_input.length() > 0) {
          fingerprint_score = score_input.toInt();
          Serial.println("\n[FINGERPRINT] Simulated score: " + String(fingerprint_score));
          break;
        }
      } else if (isDigit(key)) {
        score_input += key;
        Serial.print(key);
      }
    }
    
    char key = customKeypad.getKey();
    if (key) {
      if (key == '#' && score_input.length() > 0) {
        fingerprint_score = score_input.toInt();
        Serial.println("\n[FINGERPRINT] Simulated score: " + String(fingerprint_score));
        break;
      }
    }
    delay(100);
  }
}

// ==================== READ AND MATCH FINGERPRINT FROM AS608 ====================
void read_as608_fingerprint() {
  /*
   * Real AS608 Fingerprint Matching Process:
   * 1. Capture image from sensor
   * 2. Extract features to buffer 1
   * 3. Match with database template (buffer 2)
   * 4. Get match score
   */
  
  Serial.println("[AS608] Starting fingerprint capture...");
  lcd_print_line(0, "Capture...");
  lcd_print_line(1, "");
  
  // Step 1: Capture image from sensor
  if (!as608_capture_image()) {
    Serial.println("[AS608] ❌ Failed to capture image");
    fingerprint_score = 0;
    return;
  }
  
  Serial.println("[AS608] ✅ Image captured");
  lcd_print_line(1, "Image OK");
  delay(1000);
  
  // Step 2: Extract features to buffer 1
  Serial.println("[AS608] Extracting features...");
  lcd_print_line(0, "Traitement...");
  lcd_print_line(1, "");
  
  if (!as608_extract_features()) {
    Serial.println("[AS608] ❌ Failed to extract features");
    fingerprint_score = 0;
    return;
  }
  
  Serial.println("[AS608] ✅ Features extracted");
  lcd_print_line(1, "Features OK");
  delay(1000);
  
  // Step 3: Load database template and match
  Serial.println("[AS608] Comparing with database template...");
  lcd_print_line(0, "Comparaison...");
  lcd_print_line(1, "");
  
  fingerprint_score = as608_match_templates();
  
  Serial.println("[AS608] Match score: " + String(fingerprint_score));
  lcd_print_line(1, "Score: " + String(fingerprint_score));
}

// ==================== AS608: CAPTURE IMAGE ====================
bool as608_capture_image() {
  /*
   * Command: 0x01 0x00 0x03
   * Get image from sensor and store in ImageBuffer
   */
  
  byte cmd[] = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x04};
  // Header: 0xEF01FFFFFFFF | ID: 01 | Type: 01 | Len: 0003 | Cmd: 01 | Checksum
  
  AS608Serial.write(cmd, sizeof(cmd));
  delay(500);
  
  // Check response
  if (AS608Serial.available()) {
    byte response[12];
    AS608Serial.readBytes(response, sizeof(response));
    
    // Check if command executed (0x00 = success)
    if (response[9] == 0x00) {
      Serial.println("[AS608] Image capture successful");
      return true;
    } else {
      Serial.println("[AS608] Image capture failed - error code: 0x" + String(response[9], HEX));
      return false;
    }
  }
  
  return false;
}

// ==================== AS608: EXTRACT FEATURES ====================
bool as608_extract_features() {
  /*
   * Command: 0x02 0x01
   * Extract features from ImageBuffer and store in CharBuffer1
   * Param: 01 = generate template, 02 = create fingerprint
   */
  
  byte cmd[] = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x04, 0x02, 0x01, 0x07};
  // Header | ID | Type | Len | Cmd | Param | Checksum
  
  AS608Serial.write(cmd, sizeof(cmd));
  delay(500);
  
  if (AS608Serial.available()) {
    byte response[12];
    AS608Serial.readBytes(response, sizeof(response));
    
    if (response[9] == 0x00) {
      Serial.println("[AS608] Feature extraction successful");
      return true;
    } else {
      Serial.println("[AS608] Feature extraction failed - error code: 0x" + String(response[9], HEX));
      return false;
    }
  }
  
  return false;
}

// ==================== AS608: MATCH TEMPLATES ====================
int as608_match_templates() {
  /*
   * Command: 0x03 0x08
   * Match templates in CharBuffer1 and CharBuffer2
   * Returns: Match score (0-255, scaled to 0-100)
   */
  
  byte cmd[] = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x03, 0x08, 0x0E};
  // Header | ID | Type | Len | Cmd | Checksum
  
  AS608Serial.write(cmd, sizeof(cmd));
  delay(500);
  
  if (AS608Serial.available()) {
    byte response[14];
    AS608Serial.readBytes(response, sizeof(response));
    
    if (response[9] == 0x00) {
      // Extract match score from response bytes [10] and [11]
      int raw_score = (response[10] << 8) | response[11];
      
      // Scale to 0-100
      int score = map(raw_score, 0, 255, 0, 100);
      
      Serial.println("[AS608] Match score raw: " + String(raw_score) + ", scaled: " + String(score));
      return score;
    } else {
      Serial.println("[AS608] Match failed - error code: 0x" + String(response[9], HEX));
      return 0;
    }
  }
  
  return 0;
}

// ==================== LED & BUZZER FUNCTIONS ====================
void led_blink(int pin, int times, int delay_ms) {
  for (int i = 0; i < times; i++) {
    digitalWrite(pin, HIGH);
    delay(delay_ms);
    digitalWrite(pin, LOW);
    delay(delay_ms);
  }
}

void buzzer_beep(int frequency, int duration) {
  // Simple buzzer tone (note: for better tones, use tone() function)
  tone(BUZZER, frequency, duration);
  delay(duration + 50);
  noTone(BUZZER);
}

// ==================== LCD HELPER FUNCTIONS ====================
void lcd_print_line(int line, String text) {
  lcd.setCursor(0, line);
  // Clear line first
  for (int i = 0; i < 16; i++) {
    lcd.print(" ");
  }
  // Print text
  lcd.setCursor(0, line);
  if (text.length() > 16) {
    lcd.print(text.substring(0, 16));
  } else {
    lcd.print(text);
  }
}

void lcd_clear_line(int line) {
  lcd.setCursor(0, line);
  for (int i = 0; i < 16; i++) {
    lcd.print(" ");
  }
}

// ==================== WIFI SETUP ====================
void setup_wifi() {
  Serial.println("\n[WiFi] Connecting to: " + String(SSID));
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connecting");
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi] ✅ Connected!");
    Serial.println("[WiFi] IP: " + WiFi.localIP().toString());
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi: OK");
    lcd.setCursor(0, 1);
    lcd.print(WiFi.localIP().toString().substring(0, 16));
    delay(2000);
  } else {
    Serial.println("\n[WiFi] ❌ Connection failed");
    lcd_print_line(1, "WIFI ERROR");
  }
}

// ==================== AS608 SETUP ====================
void setup_sensor() {
  Serial.println("\n[AS608] Initializing...");
  
  AS608Serial.begin(BAUD_RATE, SERIAL_8N1, RX_PIN, TX_PIN);
  delay(1000);
  
  Serial.println("[AS608] ✅ Serial initialized at " + String(BAUD_RATE) + " baud");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Systeme Pret");
}
