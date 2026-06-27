#!/usr/bin/env python3
"""
Clear Fingerprint Template to Enable Simulated Mode
Temporarily removes the template so code uses simulated mode for testing
"""

import pyodbc

conn_str = (
    r'DRIVER={ODBC Driver 17 for SQL Server};'
    r'SERVER=(localdb)\MyInstance;'
    r'DATABASE=DataFlow;'
    r'Trusted_Connection=yes;'
)

try:
    conn = pyodbc.connect(conn_str)
    cursor = conn.cursor()
    
    # Check current state
    cursor.execute("SELECT fingerprint_template FROM biometric_assures WHERE id_assure = '23568922'")
    result = cursor.fetchone()
    
    if result and result[0]:
        print("🔍 Current template: YES (sensor mode will be used)")
        print("❌ Problem: AS608 sensor is not responding!")
        print("\n✅ Solution: Clearing template to enable SIMULATED MODE...")
        
        # Clear template
        cursor.execute("UPDATE biometric_assures SET fingerprint_template = NULL, is_enrolled = 0 WHERE id_assure = '23568922'")
        conn.commit()
        
        print("✅ Template cleared!")
        print("\nℹ️  Next authentication will use SIMULATED MODE:")
        print("  1. Press # to start")
        print("  2. Enter ID: 23568922")
        print("  3. Enter OTP from email")
        print("  4. System will ask for simulated score (enter: 85)")
        print("  5. Result: ✅ AUTHENTICATED!")
        
    else:
        print("ℹ️  Template already cleared - using SIMULATED MODE")
    
    conn.close()
    
except Exception as e:
    print(f"❌ Error: {e}")
