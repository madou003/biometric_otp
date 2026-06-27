#!/usr/bin/env python3
"""
SMTP Configuration Test Script
Test if your SMTP settings are working correctly
"""

import smtplib
from email.mime.text import MIMEText
from email.mime.multipart import MIMEMultipart
import os
from dotenv import load_dotenv

# Load .env file
load_dotenv('server/.env')

def test_smtp():
    # Get SMTP configuration
    SMTP_SERVER = os.getenv('SMTP_SERVER', 'smtp.gmail.com')
    SMTP_PORT = int(os.getenv('SMTP_PORT', 587))
    SENDER_EMAIL = os.getenv('SENDER_EMAIL')
    SENDER_PASSWORD = os.getenv('SENDER_PASSWORD')
    
    print("=" * 60)
    print("SMTP Configuration Test")
    print("=" * 60)
    print(f"SMTP Server: {SMTP_SERVER}")
    print(f"SMTP Port: {SMTP_PORT}")
    print(f"Sender Email: {SENDER_EMAIL}")
    print(f"Password: {'*' * len(SENDER_PASSWORD) if SENDER_PASSWORD else 'NOT SET'}")
    print("=" * 60)
    
    # Validation
    if not SENDER_EMAIL or not SENDER_PASSWORD:
        print("❌ ERROR: SENDER_EMAIL and SENDER_PASSWORD environment variables not set!")
        print("\nSet them with:")
        print('  $env:SENDER_EMAIL = "your-email@gmail.com"')
        print('  $env:SENDER_PASSWORD = "your-app-password"')
        print('  python test_smtp.py')
        return False
    
    # Get test email
    test_email = input("\n📧 Enter test email address to receive test OTP: ").strip()
    if not test_email or '@' not in test_email:
        print("❌ Invalid email address")
        return False
    
    try:
        print(f"\n⏳ Connecting to {SMTP_SERVER}:{SMTP_PORT}...")
        
        # Connect to SMTP server
        with smtplib.SMTP(SMTP_SERVER, SMTP_PORT) as server:
            print("✅ Connected to SMTP server")
            
            # Start TLS
            print("⏳ Starting TLS encryption...")
            server.starttls()
            print("✅ TLS enabled")
            
            # Login
            print(f"⏳ Logging in as {SENDER_EMAIL}...")
            server.login(SENDER_EMAIL, SENDER_PASSWORD)
            print("✅ Authentication successful")
            
            # Create test message
            print("⏳ Creating test email...")
            subject = "🔐 SMTP Test - DataFlow Biometric Guardian"
            html_body = """
            <html>
                <body style="font-family: Arial, sans-serif;">
                    <h2>✅ SMTP Configuration Test Successful!</h2>
                    <p>Your email settings are configured correctly.</p>
                    <div style="background-color: #3498db; padding: 15px; border-radius: 5px;">
                        <span style="font-size: 24px; color: white; font-weight: bold;">TEST OTP: 123456</span>
                    </div>
                    <p>This is a test email from DataFlow Biometric Guardian.</p>
                </body>
            </html>
            """
            
            message = MIMEMultipart("alternative")
            message["Subject"] = subject
            message["From"] = SENDER_EMAIL
            message["To"] = test_email
            message.attach(MIMEText(html_body, "html"))
            
            # Send email
            print(f"⏳ Sending test email to {test_email}...")
            server.sendmail(SENDER_EMAIL, test_email, message.as_string())
            print(f"✅ Email sent successfully!")
            
            print("\n" + "=" * 60)
            print("✅ SMTP TEST PASSED!")
            print("=" * 60)
            print("\nYour email configuration is working correctly.")
            print(f"Check your inbox at {test_email} for the test email.")
            print("\nYou can now use the biometric authentication system with real OTP emails!")
            
            return True
        
    except smtplib.SMTPAuthenticationError:
        print("\n❌ AUTHENTICATION FAILED")
        print("Check your SENDER_EMAIL and SENDER_PASSWORD")
        print("\nFor Gmail:")
        print("  1. Enable 2-Factor Authentication: https://myaccount.google.com/security")
        print("  2. Generate App Password: https://myaccount.google.com/apppasswords")
        print("  3. Use the 16-character password (spaces included)")
        return False
        
    except smtplib.SMTPException as e:
        print(f"\n❌ SMTP ERROR: {str(e)}")
        print("\nTroubleshooting:")
        print("  - Check SMTP_SERVER and SMTP_PORT")
        print("  - Verify firewall allows port 587 (TLS)")
        print("  - Try port 465 (SSL) instead")
        return False
        
    except Exception as e:
        print(f"\n❌ ERROR: {str(e)}")
        return False

if __name__ == "__main__":
    success = test_smtp()
    exit(0 if success else 1)
