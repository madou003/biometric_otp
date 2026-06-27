from flask import Flask, request, jsonify
import pyodbc
import bcrypt
import smtplib
from email.mime.text import MIMEText
from email.mime.multipart import MIMEMultipart
import os
from dotenv import load_dotenv

# Load environment variables from .env file
load_dotenv()

app = Flask(__name__)

# ==================== SMTP CONFIGURATION ====================
# Load SMTP settings from .env file (or environment variables)
SMTP_SERVER = os.getenv('SMTP_SERVER', 'smtp.gmail.com')
SMTP_PORT = int(os.getenv('SMTP_PORT', 587))
SENDER_EMAIL = os.getenv('SENDER_EMAIL')
SENDER_PASSWORD = os.getenv('SENDER_PASSWORD')

# Validate SMTP configuration
if not SENDER_EMAIL or not SENDER_PASSWORD:
    print("⚠️  WARNING: SMTP credentials not configured!")
    print("   Create a .env file with SENDER_EMAIL and SENDER_PASSWORD")
    print("   Or set environment variables before starting Flask")
else:
    print(f"✅ SMTP Configured: {SENDER_EMAIL} via {SMTP_SERVER}:{SMTP_PORT}")

# --- TICKETS ENDPOINTS ---
@app.route('/tickets', methods=['POST'])
def create_ticket():
    data = request.get_json()
    userId = data.get('userId')
    userEmail = data.get('userEmail')
    title = data.get('title')
    description = data.get('description')
    type_ = data.get('type')
    perimeter = data.get('perimeter')
    format_ = data.get('format')
    urgency = data.get('urgency')
    status = data.get('status', 'En attente')
    if not all([title, description, type_, perimeter, format_, urgency]):
        return jsonify({'error': 'Tous les champs obligatoires doivent être remplis'}), 400
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute(
        '''
        INSERT INTO tickets (userId, userEmail, title, description, type, perimeter, format, urgency, status, createdAt)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, GETDATE())
        ''',
        (userId, userEmail, title, description, type_, perimeter, format_, urgency, status)
    )
    conn.commit()
    conn.close()
    return jsonify({'message': 'Ticket created successfully'}), 201

@app.route('/tickets', methods=['GET'])
def get_tickets():
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute('''SELECT id, userId, userEmail, title, description, type, perimeter, format, urgency, status, createdAt, updatedAt, solution, solvedBy, solvedAt FROM tickets ORDER BY createdAt DESC''')
    tickets = [
        dict(zip([column[0] for column in cursor.description], row))
        for row in cursor.fetchall()
    ]
    conn.close()
    return jsonify(tickets)

@app.route('/tickets/<int:ticket_id>', methods=['PATCH'])
def update_ticket(ticket_id):
    data = request.get_json()
    status = data.get('status')
    solution = data.get('solution')
    solvedBy = data.get('solvedBy')
    update_fields = []
    update_values = []
    if status:
        update_fields.append('status=?')
        update_values.append(status)
    if solution:
        update_fields.append('solution=?')
        update_values.append(solution)
    if solvedBy:
        update_fields.append('solvedBy=?')
        update_values.append(solvedBy)
        update_fields.append('solvedAt=GETDATE()')
    update_fields.append('updatedAt=GETDATE()')
    if not update_fields:
        return jsonify({'error': 'No fields to update'}), 400
    sql = f"UPDATE tickets SET {', '.join(update_fields)} WHERE id=?"
    update_values.append(ticket_id)
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute(sql, tuple(update_values))
    conn.commit()
    conn.close()
    return jsonify({'message': 'Ticket updated'}), 200


# --- REPORTS ENDPOINTS ---
@app.route('/reports', methods=['POST'])
def create_report():
    data = request.get_json()
    userId = data.get('userId')
    userEmail = data.get('userEmail')
    title = data.get('title')
    description = data.get('description')
    if not title or not description:
        return jsonify({'error': 'Title and description required'}), 400
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute(
        '''
        INSERT INTO reports (userId, userEmail, title, description, status, createdAt)
        VALUES (?, ?, ?, ?, 'open', GETDATE())
        ''',
        (userId, userEmail, title, description)
    )
    conn.commit()
    conn.close()
    return jsonify({'message': 'Report created successfully'}), 201

# List all reports
@app.route('/reports', methods=['GET'])
def get_reports():
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute('''SELECT id, userId, userEmail, title, description, status, createdAt, updatedAt, solvedBy, solvedAt, solution FROM reports ORDER BY createdAt DESC''')
    reports = [
        dict(zip([column[0] for column in cursor.description], row))
        for row in cursor.fetchall()
    ]
    conn.close()
    return jsonify(reports)

# Solve a report (admin)
@app.route('/reports/<int:report_id>', methods=['PATCH'])
def solve_report(report_id):
    data = request.get_json()
    solution = data.get('solution')
    solvedBy = data.get('solvedBy')
    if not solution or not solvedBy:
        return jsonify({'error': 'Solution and solvedBy required'}), 400
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute(
        '''
        UPDATE reports SET status='solved', solution=?, solvedBy=?, solvedAt=GETDATE(), updatedAt=GETDATE() WHERE id=?
        ''',
        (solution, solvedBy, report_id)
    )
    conn.commit()
    conn.close()
    return jsonify({'message': 'Report solved'}), 200


# --- LOGS ENDPOINTS ---
@app.route('/logs', methods=['POST'])
def add_log():
    data = request.get_json()
    userId = data.get('userId')
    userEmail = data.get('userEmail')
    action = data.get('action')
    details = data.get('details', '')
    ip = data.get('ip')
    if not action:
        return jsonify({'error': 'Action is required'}), 400
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute(
        """
        INSERT INTO logs (userId, userEmail, action, details, ip, createdAt)
        VALUES (?, ?, ?, ?, ?, GETDATE())
        """,
        (userId, userEmail, action, details, ip)
    )
    conn.commit()
    conn.close()
    return jsonify({'message': 'Log added successfully'}), 201

@app.route('/logs', methods=['GET'])
def get_logs():
    limit = int(request.args.get('limit', 100))
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute(f"SELECT TOP {limit} id, userId, userEmail, action, details, ip, createdAt FROM logs ORDER BY createdAt DESC")
    logs = [
        dict(zip([column[0] for column in cursor.description], row))
        for row in cursor.fetchall()
    ]
    conn.close()
    return jsonify(logs)


@app.route('/users', methods=['POST'])
def create_user():
    data = request.get_json()
    email = data.get('email')
    password = data.get('password')
    fullName = data.get('fullName', email)
    role = data.get('role', 'user')
    isActive = data.get('isActive', True)

    if not email or not password:
        return jsonify({'error': 'Email and password required'}), 400

    password_hash = bcrypt.hashpw(password.encode(), bcrypt.gensalt()).decode()
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute(
        "INSERT INTO users (email, passwordHash, fullName, role, isActive) VALUES (?, ?, ?, ?, ?)",
        (email, password_hash, fullName, role, isActive)
    )
    conn.commit()
    conn.close()
    return jsonify({'message': 'User created successfully', 'email': email}), 201

@app.before_request
def log_request_info():
    print('Request:', request.method, request.path)

def get_db_connection():
    try:
        conn_str = (
            r'DRIVER={ODBC Driver 17 for SQL Server};'
            r'SERVER=(localdb)\MyInstance;'
            r'DATABASE=DataFlow;'
            r'Trusted_Connection=yes;'
        )
        return pyodbc.connect(conn_str)
    except Exception as e:
        print(f"[DB CONNECTION ERROR] {e}")
        raise

def send_otp_email(recipient_email, id_assure, otp_code):
    """
    Send OTP via email using SMTP
    
    Args:
        recipient_email: Target email address
        id_assure: User ID for context
        otp_code: The 6-digit OTP code
    
    Returns:
        bool: True if email sent successfully, False otherwise
    """
    try:
        # Create message
        subject = "🔐 Your OTP Code - DataFlow Biometric Guardian"
        
        # HTML email template
        html_body = f"""
        <html>
            <body style="font-family: Arial, sans-serif; background-color: #f5f5f5; padding: 20px;">
                <div style="background-color: white; padding: 30px; border-radius: 10px; max-width: 500px; margin: 0 auto;">
                    <h2 style="color: #2c3e50; text-align: center;">🔐 Your One-Time Password</h2>
                    <p style="color: #555; font-size: 16px;">Hello <strong>{id_assure}</strong>,</p>
                    <p style="color: #555; font-size: 14px;">You requested a login OTP for your DataFlow Biometric Guardian account.</p>
                    
                    <div style="background-color: #3498db; padding: 15px; text-align: center; border-radius: 5px; margin: 20px 0;">
                        <span style="font-size: 32px; color: white; font-weight: bold; letter-spacing: 5px;">{otp_code}</span>
                    </div>
                    
                    <p style="color: #e74c3c; font-size: 12px;"><strong>⚠️ This OTP expires in 5 minutes.</strong></p>
                    <p style="color: #555; font-size: 12px;">If you did not request this code, please ignore this email and ensure your account is secure.</p>
                    
                    <hr style="border: none; border-top: 1px solid #ddd; margin: 20px 0;">
                    <p style="color: #999; font-size: 11px; text-align: center;">
                        DataFlow Biometric Guardian<br>
                        Secure Authentication System
                    </p>
                </div>
            </body>
        </html>
        """
        
        # Plain text fallback
        text_body = f"""
Hello {id_assure},

Your OTP Code: {otp_code}

This code expires in 5 minutes.

If you did not request this code, please ignore this email and ensure your account is secure.

DataFlow Biometric Guardian - Secure Authentication System
        """
        
        # Create message object
        message = MIMEMultipart("alternative")
        message["Subject"] = subject
        message["From"] = SENDER_EMAIL
        message["To"] = recipient_email
        
        # Attach both HTML and plain text
        message.attach(MIMEText(text_body, "plain"))
        message.attach(MIMEText(html_body, "html"))
        
        # Send email via SMTP
        with smtplib.SMTP(SMTP_SERVER, SMTP_PORT) as server:
            server.starttls()  # Secure connection
            server.login(SENDER_EMAIL, SENDER_PASSWORD)
            server.sendmail(SENDER_EMAIL, recipient_email, message.as_string())
        
        print(f"✅ [EMAIL SENT] OTP sent to {recipient_email}")
        print(f"   [OTP DEBUG] {id_assure}: {otp_code}")  # For testing only
        return True
        
    except smtplib.SMTPAuthenticationError:
        print(f"❌ [EMAIL ERROR] SMTP Authentication failed. Check SENDER_EMAIL and SENDER_PASSWORD")
        print(f"   [OTP DEBUG] {id_assure}: {otp_code}")  # Fallback to console
        return False
    except smtplib.SMTPException as e:
        print(f"❌ [EMAIL ERROR] SMTP Error: {str(e)}")
        print(f"   [OTP DEBUG] {id_assure}: {otp_code}")  # Fallback to console
        return False
    except Exception as e:
        print(f"❌ [EMAIL ERROR] {str(e)}")
        print(f"   [OTP DEBUG] {id_assure}: {otp_code}")  # Fallback to console
        return False

@app.route('/login', methods=['POST'])
def login():
    data = request.get_json()
    email = data.get('email')
    password = data.get('password')
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute("SELECT id, email, fullName, role, isActive, passwordHash FROM users WHERE email = ?", email)
    row = cursor.fetchone()
    conn.close()
    if not row:
        return jsonify({'error': 'Invalid credentials'}), 401
    user = {
        'id': row[0],
        'email': row[1],
        'fullName': row[2],
        'role': row[3],
        'isActive': row[4],
    }
    password_hash = row[5]
    if not bcrypt.checkpw(password.encode(), password_hash.encode()):
        return jsonify({'error': 'Invalid credentials'}), 401
    return jsonify({'message': 'Login successful', 'user': user})

@app.route('/users', methods=['GET'])
def get_users():
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute("SELECT id, email, fullName, role, isActive FROM users")
    users = [
        dict(zip([column[0] for column in cursor.description], row))
        for row in cursor.fetchall()
    ]
    conn.close()
    return jsonify(users)


# --- BIOMETRIC ENDPOINTS ---


@app.route('/health', methods=['GET'])
def health_check():
    """Simple liveness check for devices and the ESP32 firmware."""
    return jsonify({'status': 'ok'}), 200

# Biometric Assures (Insurance with fingerprints)
@app.route('/biometric/assures', methods=['POST'])
def create_assure():
    """Create a new biometric assurance record"""
    data = request.get_json()
    id_assure = data.get('id_assure')
    email = data.get('email')
    fingerprint_slot = data.get('fingerprint_slot', 0)
    
    if not id_assure or not email:
        return jsonify({'error': 'id_assure and email are required'}), 400
    
    conn = get_db_connection()
    cursor = conn.cursor()
    try:
        cursor.execute(
            '''INSERT INTO biometric_assures (id_assure, email, fingerprint_slot, is_enrolled)
               VALUES (?, ?, ?, 0)''',
            (id_assure, email, fingerprint_slot)
        )
        conn.commit()
        return jsonify({'message': 'Assure created', 'id_assure': id_assure}), 201
    except Exception as e:
        return jsonify({'error': str(e)}), 400
    finally:
        conn.close()

@app.route('/biometric/assures/<id_assure>', methods=['GET'])
def get_assure(id_assure):
    """Get biometric assurance record by id_assure"""
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute(
        'SELECT id, id_assure, email, fingerprint_slot, is_enrolled, created_at FROM biometric_assures WHERE id_assure = ?',
        (id_assure,)
    )
    row = cursor.fetchone()
    conn.close()
    
    if not row:
        return jsonify({'error': 'Assure not found'}), 404
    
    assure = dict(zip([column[0] for column in cursor.description], row))
    return jsonify(assure), 200

@app.route('/biometric/assures/<id_assure>/enroll', methods=['PATCH'])
def enroll_fingerprint(id_assure):
    """Enroll fingerprint for assure"""
    data = request.get_json()
    fingerprint_template = data.get('fingerprint_template')
    
    if not fingerprint_template:
        return jsonify({'error': 'fingerprint_template required'}), 400
    
    conn = get_db_connection()
    cursor = conn.cursor()
    try:
        cursor.execute(
            '''UPDATE biometric_assures 
               SET fingerprint_template = ?, is_enrolled = 1, updated_at = GETDATE()
               WHERE id_assure = ?''',
            (fingerprint_template.encode() if isinstance(fingerprint_template, str) else fingerprint_template, id_assure)
        )
        conn.commit()
        return jsonify({'message': 'Fingerprint enrolled'}), 200
    finally:
        conn.close()


# Biometric OTP
@app.route('/biometric/otp/generate', methods=['POST'])
def generate_otp():
    """Generate OTP for biometric assure"""
    import random
    import string
    from datetime import datetime, timedelta
    
    data = request.get_json()
    id_assure = data.get('id_assure')
    
    if not id_assure:
        return jsonify({'error': 'id_assure required'}), 400
    
    otp_code = ''.join(random.choices(string.digits, k=6))
    expires_at = datetime.now() + timedelta(minutes=5)
    
    conn = get_db_connection()
    cursor = conn.cursor()
    try:
        cursor.execute(
            '''INSERT INTO biometric_otp (id_assure, otp_code, expires_at, is_used)
               VALUES (?, ?, ?, 0)''',
            (id_assure, otp_code, expires_at)
        )
        conn.commit()
        return jsonify({'otp_code': otp_code, 'expires_at': expires_at.isoformat()}), 201
    except Exception as e:
        return jsonify({'error': str(e)}), 400
    finally:
        conn.close()

@app.route('/biometric/otp/verify', methods=['POST'])
def verify_otp():
    """Verify OTP code"""
    from datetime import datetime
    
    data = request.get_json()
    id_assure = data.get('id_assure')
    otp_code = data.get('otp_code')
    
    if not id_assure or not otp_code:
        return jsonify({'error': 'id_assure and otp_code required'}), 400
    
    conn = get_db_connection()
    cursor = conn.cursor()
    try:
        cursor.execute(
            '''SELECT id, expires_at, is_used FROM biometric_otp 
               WHERE id_assure = ? AND otp_code = ?
               ORDER BY created_at DESC''',
            (id_assure, otp_code)
        )
        row = cursor.fetchone()
        
        if not row:
            return jsonify({'error': 'Invalid OTP'}), 401
        
        otp_id, expires_at, is_used = row[0], row[1], row[2]
        
        if is_used:
            return jsonify({'error': 'OTP already used'}), 401
        
        if datetime.now() > expires_at:
            return jsonify({'error': 'OTP expired'}), 401
        
        # Mark OTP as used
        cursor.execute('UPDATE biometric_otp SET is_used = 1 WHERE id = ?', otp_id)
        conn.commit()
        
        return jsonify({'message': 'OTP verified successfully'}), 200
    finally:
        conn.close()


# Biometric Logs
@app.route('/biometric/logs', methods=['POST'])
def log_biometric_event():
    """Log biometric authentication event"""
    data = request.get_json()
    id_assure = data.get('id_assure')
    event_type = data.get('event_type')  # LOGIN_SUCCESS / OTP_FAIL / FP_FAIL / LOCKED
    fingerprint_score = data.get('fingerprint_score')
    ip_device = data.get('ip_device')
    
    if not id_assure or not event_type:
        return jsonify({'error': 'id_assure and event_type required'}), 400
    
    conn = get_db_connection()
    cursor = conn.cursor()
    try:
        cursor.execute(
            '''INSERT INTO biometric_logs (id_assure, event_type, fingerprint_score, ip_device)
               VALUES (?, ?, ?, ?)''',
            (id_assure, event_type, fingerprint_score, ip_device)
        )
        conn.commit()
        return jsonify({'message': 'Event logged'}), 201
    finally:
        conn.close()

@app.route('/biometric/logs/<id_assure>', methods=['GET'])
def get_biometric_logs(id_assure):
    """Get biometric logs for assure"""
    conn = get_db_connection()
    cursor = conn.cursor()
    cursor.execute(
        '''SELECT id, id_assure, event_type, fingerprint_score, ip_device, attempt_at 
           FROM biometric_logs WHERE id_assure = ? ORDER BY attempt_at DESC''',
        (id_assure,)
    )
    logs = [dict(zip([column[0] for column in cursor.description], row)) for row in cursor.fetchall()]
    conn.close()
    return jsonify(logs), 200


# --- BIOMETRIC AUTHENTICATION FLOW (3-Step Process) ---

@app.route('/auth/step1', methods=['POST'])
def auth_step1():
    """
    Step 1: Assure enters ID → Verify existence, generate OTP
    Request: {id_assure}
    Response: {message, email_hint} or {error, code}
    """
    from datetime import datetime, timedelta

    def mask_email(email):
        if not email or '@' not in email:
            return '***'
        local_part, domain = email.split('@', 1)
        prefix = local_part[:2] if len(local_part) >= 2 else local_part[:1]
        return f"{prefix}*****@{domain}"
    
    data = request.get_json()
    id_assure = data.get('id_assure')
    ip_device = request.remote_addr
    
    if not id_assure:
        return jsonify({'error': 'id_assure required', 'code': 'MISSING_ID'}), 400
    
    conn = get_db_connection()
    cursor = conn.cursor()
    
    try:
        # Step 4: Verify assure exists
        cursor.execute(
            'SELECT id, email, is_enrolled FROM biometric_assures WHERE id_assure = ?',
            (id_assure,)
        )
        assure = cursor.fetchone()
        
        if not assure:
            # biometric_logs has a foreign key to biometric_assures, so an unknown
            # ID cannot be inserted there. Return a clean not-found response instead.
            return jsonify({'error': 'ID Inconnu', 'code': 'NOT_FOUND'}), 404
        
        assure_id, email, is_enrolled = assure[0], assure[1], assure[2]
        
        # Step 5: Generate OTP (6 digits)
        import random
        import string
        otp_code = ''.join(random.choices(string.digits, k=6))
        expires_at = datetime.now() + timedelta(minutes=5)
        
        # Store OTP
        cursor.execute(
            '''INSERT INTO biometric_otp (id_assure, otp_code, expires_at, is_used)
               VALUES (?, ?, ?, 0)''',
            (id_assure, otp_code, expires_at)
        )
        
        # Log event
        cursor.execute(
            'INSERT INTO biometric_logs (id_assure, event_type, ip_device) VALUES (?, ?, ?)',
            (id_assure, 'OTP_GENERATED', ip_device)
        )
        conn.commit()
        
        # Send OTP via email
        email_sent = send_otp_email(email, id_assure, otp_code)
        
        if not email_sent:
            print(f"⚠️  WARNING: Email delivery failed, but OTP stored in database")
            print(f"   Check SMTP configuration or use console OTP for testing")
        
        return jsonify({
            'message': 'OTP généré et envoyé',
            'masked_email': mask_email(email),
            'expires_in': 300  # 5 minutes
        }), 200
        
    except Exception as e:
        return jsonify({'error': str(e), 'code': 'SERVER_ERROR'}), 500
    finally:
        try:
            conn.close()
        except:
            pass


@app.route('/auth/step2', methods=['POST'])
def auth_step2():
    """
    Step 2: Assure enters OTP → Validate OTP, return fingerprint template
    Request: {id_assure, otp}
    Response: {fingerprint_template, slot} or {error}
    """
    from datetime import datetime
    
    data = request.get_json()
    id_assure = data.get('id_assure')
    otp_code = data.get('otp')
    ip_device = request.remote_addr
    
    if not id_assure or not otp_code:
        return jsonify({'error': 'id_assure and otp required'}), 400
    
    conn = get_db_connection()
    cursor = conn.cursor()
    
    try:
        # Step 8: Validate OTP
        cursor.execute(
            '''SELECT id, expires_at, is_used FROM biometric_otp 
               WHERE id_assure = ? AND otp_code = ?
               ORDER BY created_at DESC''',
            (id_assure, otp_code)
        )
        otp_row = cursor.fetchone()
        
        if not otp_row:
            cursor.execute(
                'INSERT INTO biometric_logs (id_assure, event_type, ip_device) VALUES (?, ?, ?)',
                (id_assure, 'OTP_FAIL', ip_device)
            )
            conn.commit()
            return jsonify({'error': 'OTP Invalide'}), 401
        
        otp_id, expires_at, is_used = otp_row[0], otp_row[1], otp_row[2]
        
        if is_used:
            cursor.execute(
                'INSERT INTO biometric_logs (id_assure, event_type, ip_device) VALUES (?, ?, ?)',
                (id_assure, 'OTP_ALREADY_USED', ip_device)
            )
            conn.commit()
            return jsonify({'error': 'OTP déjà utilisé'}), 401
        
        if datetime.now() > expires_at:
            cursor.execute(
                'INSERT INTO biometric_logs (id_assure, event_type, ip_device) VALUES (?, ?, ?)',
                (id_assure, 'OTP_EXPIRED', ip_device)
            )
            conn.commit()
            return jsonify({'error': 'OTP expiré'}), 401
        
        # Mark OTP as used
        cursor.execute('UPDATE biometric_otp SET is_used = 1 WHERE id = ?', (otp_id,))
        
        # Step 9: Get fingerprint template
        cursor.execute(
            'SELECT fingerprint_template, fingerprint_slot FROM biometric_assures WHERE id_assure = ?',
            (id_assure,)
        )
        assure_fp = cursor.fetchone()
        
        if not assure_fp or not assure_fp[0]:
            return jsonify({'error': 'No fingerprint enrolled'}), 403
        
        fingerprint_template, slot = assure_fp[0], assure_fp[1]
        
        # Log success
        cursor.execute(
            'INSERT INTO biometric_logs (id_assure, event_type, ip_device) VALUES (?, ?, ?)',
            (id_assure, 'OTP_VERIFIED', ip_device)
        )
        conn.commit()
        
        return jsonify({
            'fingerprint_template': fingerprint_template.hex() if isinstance(fingerprint_template, bytes) else fingerprint_template,
            'slot': slot
        }), 200
        
    except Exception as e:
        return jsonify({'error': str(e)}), 500
    finally:
        try:
            conn.close()
        except:
            pass


@app.route('/auth/step3', methods=['POST'])
def auth_step3():
    """
    Step 3: ESP32/AS608 sends fingerprint match score
    Request: {id_assure, fingerprint_score}
    Response: {status, message} (LOGIN_SUCCESS or FP_FAIL)
    """
    from datetime import datetime, timedelta
    
    data = request.get_json()
    id_assure = data.get('id_assure')
    score = data.get('fingerprint_score', 0)
    ip_device = request.remote_addr
    
    if not id_assure:
        return jsonify({'error': 'id_assure required'}), 400
    
    FINGERPRINT_THRESHOLD = 40  # 40/100 minimum match score
    MAX_ATTEMPTS = 3
    LOCKOUT_DURATION = 15  # minutes
    
    conn = get_db_connection()
    cursor = conn.cursor()
    
    try:
        # Check if account is locked
        cursor.execute(
            '''SELECT COUNT(*) FROM biometric_logs 
               WHERE id_assure = ? AND event_type = 'FP_FAIL' 
               AND attempt_at > DATEADD(MINUTE, ?, GETDATE())''',
            (id_assure, -LOCKOUT_DURATION)
        )
        recent_failures = cursor.fetchone()[0]
        
        if recent_failures >= MAX_ATTEMPTS:
            cursor.execute(
                'INSERT INTO biometric_logs (id_assure, event_type, ip_device) VALUES (?, ?, ?)',
                (id_assure, 'LOCKED', ip_device)
            )
            conn.commit()
            return jsonify({
                'status': 'LOCKED',
                'message': f'Compte verrouillé pour {LOCKOUT_DURATION} minutes',
                'lockout_remaining': LOCKOUT_DURATION
            }), 403
        
        # Step 12-13: Verify fingerprint score
        if score >= FINGERPRINT_THRESHOLD:
            # Success!
            cursor.execute(
                'INSERT INTO biometric_logs (id_assure, event_type, fingerprint_score, ip_device) VALUES (?, ?, ?, ?)',
                (id_assure, 'LOGIN_SUCCESS', score, ip_device)
            )
            conn.commit()
            
            return jsonify({
                'status': 'SUCCESS',
                'message': 'Accès Autorisé ✓',
                'score': score
            }), 200
        else:
            # Failure
            cursor.execute(
                'INSERT INTO biometric_logs (id_assure, event_type, fingerprint_score, ip_device) VALUES (?, ?, ?, ?)',
                (id_assure, 'FP_FAIL', score, ip_device)
            )
            
            # Check attempt count
            cursor.execute(
                '''SELECT COUNT(*) FROM biometric_logs 
                   WHERE id_assure = ? AND event_type = 'FP_FAIL' 
                   AND attempt_at > DATEADD(MINUTE, ?, GETDATE())''',
                (id_assure, -LOCKOUT_DURATION)
            )
            attempt_count = cursor.fetchone()[0]
            
            conn.commit()
            
            remaining = MAX_ATTEMPTS - attempt_count
            
            if remaining <= 0:
                return jsonify({
                    'status': 'LOCKED',
                    'message': 'Empreinte Non Reconnue - Compte verrouillé',
                    'attempts_remaining': 0
                }), 403
            else:
                return jsonify({
                    'status': 'FAIL',
                    'message': 'Empreinte Non Reconnue',
                    'score': score,
                    'attempts_remaining': remaining
                }), 401
        
    except Exception as e:
        print(f"[ERROR in auth_step3] {str(e)}")
        return jsonify({'error': str(e)}), 500
    finally:
        try:
            conn.close()
        except:
            pass

print(app.url_map)

if __name__ == '__main__':
    print("STARTING FLASK SERVICE on 0.0.0.0:5001")
    app.run(debug=True, host='0.0.0.0', port=5001)