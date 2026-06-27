#!/usr/bin/env python3
"""
Reset Biometric Lockout and Failed Attempts
Clears database lockout for testing user ID 23568922
"""

import pyodbc

# Database connection
conn_str = (
    r'DRIVER={ODBC Driver 17 for SQL Server};'
    r'SERVER=(localdb)\MyInstance;'
    r'DATABASE=DataFlow;'
    r'Trusted_Connection=yes;'
)

try:
    conn = pyodbc.connect(conn_str)
    cursor = conn.cursor()
    
    # Reset option 1: Clear all failed attempts (keep successful ones)
    print("🔄 Clearing failed attempts from database...")
    cursor.execute("DELETE FROM biometric_logs WHERE id_assure = '23568922' AND event_type IN ('FP_FAIL', 'LOCKED')")
    conn.commit()
    
    print("✅ Lockout cleared for user 23568922")
    print("\n📊 Remaining logs:")
    cursor.execute("SELECT event_type, fingerprint_score, attempt_at FROM biometric_logs WHERE id_assure = '23568922' ORDER BY attempt_at DESC")
    for row in cursor.fetchall():
        print(f"  - {row[0]}: Score={row[1]}, Time={row[2]}")
    
    # Show options
    print("\n" + "="*60)
    print("NEXT STEPS:")
    print("="*60)
    print("\n📱 OPTION 1: Use SIMULATED MODE (no sensor needed)")
    print("  - Clear the fingerprint template from database")
    print("  - This forces simulated mode for testing")
    print("  - Run: python reset_template.py")
    print("\n🔧 OPTION 2: Fix AS608 SENSOR (real hardware)")
    print("  - Wire AS608 properly: VCC→5V, GND→GND, TX→GPIO16, RX→GPIO17")
    print("  - Verify UART at 57600 baud")
    print("  - Test with: python test_as608_sensor.py")
    
    conn.close()
    
except Exception as e:
    print(f"❌ Error: {e}")
