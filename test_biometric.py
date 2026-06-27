#!/usr/bin/env python3
"""
Biometric Authentication Test Script
Tests the 3-step authentication flow without physical hardware
"""

import requests
import json
import time
from datetime import datetime

API_URL = "http://localhost:5001"

class BiometricTester:
    def __init__(self):
        self.otp_code = None
        # Generate unique ID based on timestamp
        self.id_assure = f"TEST{int(time.time())}"
        self.email = None
    
    def print_step(self, step, description):
        print(f"\n{'='*60}")
        print(f"STEP {step}: {description}")
        print(f"{'='*60}")
    
    def print_response(self, method, endpoint, status, response):
        print(f"\n{method} {endpoint}")
        print(f"Status: {status}")
        print(f"Response: {json.dumps(response, indent=2, ensure_ascii=False)}")
    
    def create_test_assure(self):
        """Create a test biometric assurance record"""
        self.print_step(0, "Create Test Assure")
        
        # Use email if already provided, otherwise ask
        if not self.email:
            default_email = f"{self.id_assure}@test.com"
            user_input = input(f"\n📧 Enter email for test user (or press Enter for {default_email}): ").strip()
            self.email = user_input if user_input else default_email
        
        payload = {
            "id_assure": self.id_assure,
            "email": self.email,
            "fingerprint_slot": 0
        }
        
        response = requests.post(f"{API_URL}/biometric/assures", json=payload)
        self.print_response("POST", "/biometric/assures", response.status_code, response.json())
        
        if response.status_code == 201:
            print(f"✅ Test assure created successfully")
            print(f"   ID: {self.id_assure}")
            print(f"   Email: {self.email}")
            return True
        elif response.status_code == 409:
            print(f"⚠️  ID already exists, but continuing...")
            return True
        return False
    
    def enroll_fingerprint(self):
        """Enroll a test fingerprint"""
        self.print_step(0, "Enroll Test Fingerprint")
        
        # Simulate fingerprint template (in reality this comes from AS608)
        payload = {
            "fingerprint_template": "0102030405060708090A0B0C0D0E0F"
        }
        
        response = requests.patch(
            f"{API_URL}/biometric/assures/{self.id_assure}/enroll",
            json=payload
        )
        self.print_response("PATCH", f"/biometric/assures/{self.id_assure}/enroll", 
                           response.status_code, response.json())
        
        if response.status_code == 200:
            print("✅ Fingerprint enrolled successfully")
            return True
        return False
    
    def step1_verify_id(self):
        """Step 1: Assure enters ID → Verify existence, generate OTP"""
        self.print_step(1, "Assure enters ID → Request OTP")
        
        payload = {"id_assure": self.id_assure}
        
        response = requests.post(f"{API_URL}/auth/step1", json=payload)
        self.print_response("POST", "/auth/step1", response.status_code, response.json())
        
        if response.status_code == 200:
            print("✅ OTP generated and sent via email")
            return True
        return False
    
    def step2_verify_otp(self, otp_code):
        """Step 2: Assure enters OTP → Validate OTP, return fingerprint template"""
        self.print_step(2, "Assure enters OTP → Get Fingerprint Template")
        
        payload = {
            "id_assure": self.id_assure,
            "otp": otp_code
        }
        
        response = requests.post(f"{API_URL}/auth/step2", json=payload)
        self.print_response("POST", "/auth/step2", response.status_code, response.json())
        
        if response.status_code == 200:
            print("✅ OTP verified, fingerprint template returned")
            return True
        return False
    
    def get_otp_from_logs(self):
        """Get the OTP code from Flask logs (displayed in console)"""
        print("\n⏳ Check Flask logs for the OTP code...")
        print("   It will appear as: '🔐 OTP Generated: XXXXXX'")
        otp = input("📱 Enter OTP code: ").strip()
        return otp
    
    def step3_verify_fingerprint(self, score):
        """Step 3: ESP32/AS608 sends fingerprint match score"""
        self.print_step(3, f"Send Fingerprint Match Score ({score}/100)")
        
        payload = {
            "id_assure": self.id_assure,
            "fingerprint_score": score
        }
        
        try:
            response = requests.post(f"{API_URL}/auth/step3", json=payload)
            
            # Check if response has valid JSON
            try:
                result = response.json()
            except:
                print(f"Response Status: {response.status_code}")
                print(f"Response Body: {response.text}")
                print(f"❌ Invalid JSON response from server")
                return False
            
            self.print_response("POST", "/auth/step3", response.status_code, result)
            
            if response.status_code == 200 and result.get('status') == 'SUCCESS':
                print("✅ Authentication successful! Access granted")
                return True
            else:
                print(f"❌ Authentication failed: {result.get('message')}")
                return False
        except Exception as e:
            print(f"❌ Error: {str(e)}")
            return False
    
    def get_audit_logs(self):
        """Get all audit logs for the assure"""
        self.print_step("AUDIT", "Get All Authentication Logs")
        
        response = requests.get(f"{API_URL}/biometric/logs/{self.id_assure}")
        self.print_response("GET", f"/biometric/logs/{self.id_assure}", 
                           response.status_code, response.json())
    
    def run_success_scenario(self):
        """Test successful authentication flow"""
        print("\n\n")
        print("█" * 60)
        print("█ SCENARIO 1: SUCCESSFUL AUTHENTICATION")
        print("█" * 60)
        
        # Setup
        if not self.create_test_assure():
            print("❌ Failed to create test assure")
            return
        
        if not self.enroll_fingerprint():
            print("❌ Failed to enroll fingerprint")
            return
        
        # Step 1: Request OTP
        if not self.step1_verify_id():
            print("❌ Failed to request OTP")
            return
        
        # Get OTP from database (or you can input manually)
        otp = self.get_otp_from_logs()
        
        # Step 2: Verify OTP
        if not self.step2_verify_otp(otp):
            print("❌ Failed to verify OTP")
            return
        
        # Step 3: Verify fingerprint with high score
        if not self.step3_verify_fingerprint(85):
            print("❌ Authentication failed")
            return
        
        # View audit logs
        self.get_audit_logs()
    
    def run_failure_scenario(self):
        """Test failed authentication with lockout"""
        print("\n\n")
        print("█" * 60)
        print("█ SCENARIO 2: FAILED ATTEMPTS & LOCKOUT")
        print("█" * 60)
        
        # Setup
        if not self.create_test_assure():
            return
        
        if not self.enroll_fingerprint():
            return
        
        # Step 1
        self.step1_verify_id()
        otp = input("\n📱 Enter OTP: ")
        
        # Step 2
        if not self.step2_verify_otp(otp):
            return
        
        # Step 3: Multiple failures (low score)
        print("\n\n🔴 Attempting authentication with LOW fingerprint score...")
        
        for attempt in range(4):
            print(f"\n👉 Attempt {attempt + 1}/3")
            self.step3_verify_fingerprint(30)  # Score too low
            
            if attempt < 3:
                time.sleep(1)
        
        # View audit logs
        self.get_audit_logs()

def main():
    print("""
    ╔══════════════════════════════════════════════════════════╗
    ║   BIOMETRIC AUTHENTICATION API - TEST SUITE              ║
    ║   Testing without physical ESP32 + AS608 hardware        ║
    ╚══════════════════════════════════════════════════════════╝
    """)
    
    # Check Flask is running
    try:
        # Test with auth/step1 endpoint instead (doesn't need specific ID)
        response = requests.post(f"{API_URL}/auth/step1", json={"id_assure": "test"}, timeout=2)
        # We expect 404 or error, but if we get a response, Flask is running
        print("✅ Connected to Flask API\n")
    except requests.exceptions.ConnectionError:
        print("❌ Cannot connect to Flask API at", API_URL)
        print("   Make sure it's running on port 5001")
        print("   Run in a new terminal: cd server && py py_api_service.py")
        return
    
    tester = BiometricTester()
    
    # User Setup
    print("\n" + "="*60)
    print("USER SETUP")
    print("="*60)
    email_input = input("📧 Enter your email for OTP delivery: ").strip()
    if email_input and '@' in email_input:
        tester.email = email_input
        print(f"✅ Email set to: {tester.email}")
    else:
        tester.email = f"{tester.id_assure}@test.com"
        print(f"⚠️  Using default email: {tester.email}")
    
    print("\n" + "="*60)
    print("TEST SCENARIOS")
    print("="*60)
    print("Choose test scenario:")
    print("1. Successful Authentication (score 85/100)")
    print("2. Failed Attempts & Lockout (score 30/100)")
    print("3. Manual Testing (create assure only)")
    
    choice = input("\nEnter choice (1-3): ").strip()
    
    if choice == "1":
        tester.run_success_scenario()
    elif choice == "2":
        tester.run_failure_scenario()
    elif choice == "3":
        print("\n" + "█"*60)
        print("█ SCENARIO 3: MANUAL USER CREATION")
        print("█"*60)
        
        if tester.create_test_assure():
            if tester.enroll_fingerprint():
                print("\n" + "="*60)
                print("✅ TEST USER READY!")
                print("="*60)
                print(f"User ID: {tester.id_assure}")
                print(f"Email: {tester.email}")
                print(f"\nUse these credentials to test biometric endpoints:")
                print(f"  POST /auth/step1")
                print(f"    {{'id_assure': '{tester.id_assure}'}}")
                print("\nNow you can use curl or Postman to test the flow!")
    else:
        print("Invalid choice")

if __name__ == "__main__":
    main()
