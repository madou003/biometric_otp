/*
 * DataFlow Biometric Guardian - ESP32 + AS608 Authentication
 * 
 * This code implements 3-step biometric authentication:
 * 1. Request OTP with user ID
 * 2. Scan & enroll fingerprint
 * 3. Verify fingerprint score
 * 
 * Hardware: ESP32 + AS608 Fingerprint Sensor
 * API: Flask on localhost:5001
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// ==================== WIFI CONFIGURATION ====================
const char* SSID = "YOUR_SSID";           // WiFi network name
const char* PASSWORD = "YOUR_PASSWORD";    // WiFi password
const char* API_URL = "http://192.168.1.31:5001"; // Flask API (change IP if needed)

// ==================== AS608 CONFIGURATION ====================
#define RX_PIN 16  // ESP32 RX2 (connects to AS608 TX)
#define TX_PIN 17  // ESP32 TX2 (connects to AS608 RX)
#define BAUD_RATE 57600

HardwareSerial AS608Serial(2);  // UART2 for AS608

// ==================== GLOBAL VARIABLES ====================
String user_id = "";
String otp_code = "";
String fingerprint_template = "";
int fingerprint_score = 0;
bool is_authenticated = false;

// ==================== FUNCTION DECLARATIONS ====================
void setup_wifi();
void setup_sensor();
void step1_request_otp();
void step2_enroll_fingerprint();
void step3_verify_fingerprint();
void read_fingerprint();
void send_http_request(String method, String endpoint, String payload);
void print_status(String message, bool success = true);

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);  // Debug serial
  delay(1000);
  
  print_status("===== DataFlow Biometric Guardian =====", true);
  print_status("System Starting...", true);
  
  // Setup WiFi
  setup_wifi();
  
  // Setup AS608
  setup_sensor();
  
  // Wait for user input
  Serial.println("\n📱 Enter user ID (e.g., TEST1234567890):");
}

// ==================== MAIN LOOP ====================
void loop() {
  // Get user ID from Serial
  if (Serial.available()) {
    user_id = Serial.readStringUntil('\n');
    user_id.trim();
    
    if (user_id.length() > 0) {
      print_status("Starting 3-step authentication...", true);
      
      // Step 1: Request OTP
      step1_request_otp();
      delay(1000);
      
      // Step 2: Enroll/Verify Fingerprint & Get Template
      step2_enroll_fingerprint();
      delay(1000);
      
      // Step 3: Calculate score & Verify
      step3_verify_fingerprint();
      delay(1000);
      
      // Display results
      if (is_authenticated) {
        print_status("✅ AUTHENTICATION SUCCESSFUL!", true);
        Serial.println("📊 User access GRANTED");
      } else {
        print_status("❌ Authentication failed", false);
      }
      
      // Reset for next test
      Serial.println("\n📱 Enter user ID for next test:");
      user_id = "";
    }
  }
}

// ==================== WIFI SETUP ====================
void setup_wifi() {
  Serial.println("\n📡 Connecting to WiFi: " + String(SSID));
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    print_status("✅ WiFi Connected!", true);
    Serial.println("   IP: " + WiFi.localIP().toString());
  } else {
    print_status("❌ WiFi Failed", false);
  }
}

// ==================== AS608 SETUP ====================
void setup_sensor() {
  Serial.println("\n🖐️  Initializing AS608 Fingerprint Sensor...");
  
  AS608Serial.begin(BAUD_RATE, SERIAL_8N1, RX_PIN, TX_PIN);
  delay(1000);
  
  // Ping sensor
  AS608Serial.write(0xEF);
  AS608Serial.write(0x01);
  
  if (AS608Serial) {
    print_status("✅ AS608 Serial initialized", true);
  } else {
    print_status("❌ AS608 Serial failed", false);
  }
}

// ==================== STEP 1: REQUEST OTP ====================
void step1_request_otp() {
  print_status("STEP 1: Requesting OTP...", true);
  
  if (WiFi.status() != WL_CONNECTED) {
    print_status("❌ WiFi not connected", false);
    return;
  }
  
  HTTPClient http;
  String endpoint = String(API_URL) + "/auth/step1";
  
  http.begin(endpoint);
  http.addHeader("Content-Type", "application/json");
  
  // Create payload: {"id_assure": "TEST1234567890"}
  String payload = "{\"id_assure\":\"" + user_id + "\"}";
  
  int httpCode = http.POST(payload);
  String response = http.getString();
  http.end();
  
  Serial.println("POST " + endpoint);
  Serial.println("Status: " + String(httpCode));
  Serial.println("Response: " + response);
  
  if (httpCode == 200) {
    // Parse JSON response
    DynamicJsonDocument doc(512);
    deserializeJson(doc, response);
    
    String email_hint = doc["email_hint"].as<String>();
    print_status("✅ OTP generated and sent!", true);
    Serial.println("📧 Email hint: " + email_hint);
    Serial.println("📱 Check your email for OTP code");
    
    // Get OTP from Serial input
    Serial.println("Enter OTP from email:");
    while (!Serial.available()) delay(100);
    otp_code = Serial.readStringUntil('\n');
    otp_code.trim();
    Serial.println("OTP entered: " + otp_code);
  } else {
    print_status("❌ Failed to get OTP", false);
  }
}

// ==================== STEP 2: VERIFY OTP & GET TEMPLATE ====================
void step2_enroll_fingerprint() {
  print_status("STEP 2: Verifying OTP & Getting Fingerprint Template...", true);
  
  if (otp_code.length() == 0) {
    print_status("❌ No OTP provided", false);
    return;
  }
  
  HTTPClient http;
  String endpoint = String(API_URL) + "/auth/step2";
  
  http.begin(endpoint);
  http.addHeader("Content-Type", "application/json");
  
  // Create payload: {"id_assure": "TEST1234567890", "otp": "123456"}
  String payload = "{\"id_assure\":\"" + user_id + "\",\"otp\":\"" + otp_code + "\"}";
  
  int httpCode = http.POST(payload);
  String response = http.getString();
  http.end();
  
  Serial.println("POST " + endpoint);
  Serial.println("Status: " + String(httpCode));
  
  if (httpCode == 200) {
    DynamicJsonDocument doc(2048);
    deserializeJson(doc, response);
    
    fingerprint_template = doc["fingerprint_template"].as<String>();
    int slot = doc["slot"].as<int>();
    
    print_status("✅ OTP verified! Fingerprint template received", true);
    Serial.println("📍 Fingerprint slot: " + String(slot));
    Serial.println("🖐️  Place your finger on the sensor...");
  } else {
    print_status("❌ OTP verification failed", false);
    Serial.println("Response: " + response);
  }
}

// ==================== STEP 3: VERIFY FINGERPRINT ====================
void step3_verify_fingerprint() {
  print_status("STEP 3: Calculating Fingerprint Score...", true);
  
  // Read fingerprint and calculate score
  read_fingerprint();
  
  // Send to API
  HTTPClient http;
  String endpoint = String(API_URL) + "/auth/step3";
  
  http.begin(endpoint);
  http.addHeader("Content-Type", "application/json");
  
  // Create payload: {"id_assure": "TEST1234567890", "fingerprint_score": 85}
  String payload = "{\"id_assure\":\"" + user_id + "\",\"fingerprint_score\":" + String(fingerprint_score) + "}";
  
  int httpCode = http.POST(payload);
  String response = http.getString();
  http.end();
  
  Serial.println("POST " + endpoint);
  Serial.println("Status: " + String(httpCode));
  Serial.println("Response: " + response);
  
  if (httpCode == 200) {
    DynamicJsonDocument doc(512);
    deserializeJson(doc, response);
    
    String status = doc["status"].as<String>();
    String message = doc["message"].as<String>();
    
    if (status == "SUCCESS") {
      is_authenticated = true;
      print_status("✅ FINGERPRINT VERIFIED!", true);
      Serial.println("📊 Message: " + message);
    } else {
      print_status("❌ Fingerprint verification failed", false);
      Serial.println("📊 Message: " + message);
    }
  } else {
    print_status("❌ Server error", false);
  }
}

// ==================== FINGERPRINT READING ====================
void read_fingerprint() {
  Serial.println("🖐️  Reading fingerprint...");
  Serial.println("(Simulating AS608 reading)");
  
  /*
   * In real implementation, you would:
   * 1. Send command to AS608 to read fingerprint
   * 2. Get image buffer from sensor
   * 3. Calculate feature extraction
   * 4. Compare with template
   * 5. Get match score
   * 
   * For now, we'll simulate with random score for testing
   */
  
  // Read from Serial for testing
  Serial.println("Enter simulated fingerprint score (0-100):");
  while (!Serial.available()) delay(100);
  String score_str = Serial.readStringUntil('\n');
  score_str.trim();
  
  fingerprint_score = score_str.toInt();
  
  if (fingerprint_score >= 50) {
    print_status("✅ Fingerprint score: " + String(fingerprint_score) + "/100 (PASS)", true);
  } else {
    print_status("❌ Fingerprint score: " + String(fingerprint_score) + "/100 (FAIL)", false);
  }
}

// ==================== HELPER FUNCTIONS ====================
void print_status(String message, bool success = true) {
  if (success) {
    Serial.println(message);
  } else {
    Serial.println(message);
  }
}
