# SMTP Configuration Guide for OTP Email Delivery

This guide explains how to set up SMTP to send real OTP emails to users.

---

## � Quick Start (Recommended: .env File Method)

**Step 1: Install python-dotenv**
```bash
pip install python-dotenv
```

**Step 2: Create `.env` file in `server/` folder**

Create `server/.env`:
```env
SMTP_SERVER=smtp.gmail.com
SMTP_PORT=587
SENDER_EMAIL=your-email@gmail.com
SENDER_PASSWORD=your-app-password
```

**Step 3: Start Flask**
```bash
cd server
python py_api_service.py
```

**That's it!** Flask will automatically load the `.env` file. ✅

---

## �🔧 Configuration Options

### Option 1: Gmail (Recommended for Testing)

**Step 1: Enable 2-Factor Authentication**
- Go to https://myaccount.google.com/security
- Enable "2-Step Verification"

**Step 2: Generate App Password**
- Go to https://myaccount.google.com/apppasswords
- Select "Mail" and "Windows Computer"
- Copy the 16-character password

**Step 3: Add to `.env` file**

Create `server/.env`:
```env
SMTP_SERVER=smtp.gmail.com
SMTP_PORT=587
SENDER_EMAIL=your-email@gmail.com
SENDER_PASSWORD=xxxx xxxx xxxx xxxx
```

**Step 4: Start Flask**
```bash
cd server
python py_api_service.py
```

---

### Option 2: Outlook/Microsoft 365

**Step 1: Enable SMTP Authentication**
- Sign in to https://account.microsoft.com
- Go to Settings → Security & privacy
- Enable "Allow less secure app access" (if using regular password)

**Step 2: Add to `.env` file**

Create `server/.env`:
```env
SMTP_SERVER=smtp-mail.outlook.com
SMTP_PORT=587
SENDER_EMAIL=your-email@outlook.com
SENDER_PASSWORD=your-password
```

**Step 3: Start Flask**
```bash
cd server
python py_api_service.py
```

---

### Option 3: Custom SMTP Server

For corporate or custom email servers, add to `server/.env`:

```env
SMTP_SERVER=mail.company.com
SMTP_PORT=587
SENDER_EMAIL=noreply@company.com
SENDER_PASSWORD=your-password
```

Then start Flask:
```bash
cd server
python py_api_service.py
```

---

## 🔄 Alternative: Environment Variables (Legacy)

If you prefer not to use `.env` files, you can still use environment variables:

**Windows PowerShell:**
```powershell
$env:SMTP_SERVER = 'smtp.gmail.com'
$env:SMTP_PORT = '587'
$env:SENDER_EMAIL = 'your-email@gmail.com'
$env:SENDER_PASSWORD = 'your-app-password'

cd server
python py_api_service.py
```

---

## 📝 Permanent Setup (Windows)

### Using .env file (Easiest)
Just create `server/.env` once with your credentials - no need to set environment variables every time!

### Using System Environment Variables (Alternative)
To make settings permanent in Windows:

1. Open "Edit the system environment variables"
2. Click "Environment Variables"
3. Under "User variables for [username]", click "New"
4. Add each variable:
   - `SMTP_SERVER`
   - `SMTP_PORT`
   - `SENDER_EMAIL`
   - `SENDER_PASSWORD`
5. Click OK and restart PowerShell

---

## 🧪 Testing the Configuration

### Test 1: Check Flask Logs

After starting Flask and running the test:
```
✅ [EMAIL SENT] OTP sent to user@gmail.com
   [OTP DEBUG] TEST1234567890: 906554
```

### Test 2: Check Email Inbox

Look for emails with subject: **🔐 Your OTP Code - DataFlow Biometric Guardian**

### Test 3: Troubleshooting

If you see errors:

**Error: "SMTP Authentication failed"**
- Verify SENDER_EMAIL and SENDER_PASSWORD are correct
- For Gmail: Use 16-character App Password, NOT regular password
- For Outlook: Enable "Allow less secure app access"

**Error: "Connection refused"**
- Check SMTP_SERVER and SMTP_PORT
- Verify firewall isn't blocking port 587 (TLS)
- Try port 465 (SSL) instead if available

**Error: "SMTPException"**
- Check email server settings
- Verify SENDER_EMAIL is a valid address
- Test SMTP server with: `telnet smtp.gmail.com 587`

---

## 🔐 Security Best Practices

**DO:**
- ✅ Use environment variables (never hardcode credentials)
- ✅ Use App Passwords instead of real passwords
- ✅ Use TLS/STARTTLS (port 587)
- ✅ Log email delivery status
- ✅ Monitor failed email attempts

**DON'T:**
- ❌ Store passwords in source code
- ❌ Commit .env files to Git
- ❌ Use unencrypted connections
- ❌ Share SENDER_PASSWORD with anyone

---

## 📧 Email Template Customization

Edit the `send_otp_email()` function in `py_api_service.py` to customize:
- Email subject
- HTML body design
- Company branding
- Expiration message
- Footer information

---

## 📊 Monitoring Email Delivery

Check Flask logs for email status:
- **✅ Success**: `[EMAIL SENT] OTP sent to...`
- **❌ Failure**: `[EMAIL ERROR]...`
- **⏬ Fallback**: Console OTP: `[OTP DEBUG]...`

---

## 🚀 Production Setup

For production, use:
1. **Dedicated email service** (SendGrid, AWS SES, Mailgun)
2. **Email queuing** (Celery + Redis)
3. **Rate limiting** for OTP requests
4. **Email templates** from database
5. **Delivery tracking** and analytics

Example with SendGrid API (future enhancement):
```python
import sendgrid
from sendgrid.helpers.mail import Mail

def send_otp_email_sendgrid(recipient_email, otp_code):
    sg = sendgrid.SendGridAPIClient(os.environ.get('SENDGRID_API_KEY'))
    # ... send via SendGrid
```

---

## 📞 Support

For SMTP setup help:
- Gmail Support: https://support.google.com/mail/answer/185833
- Outlook Support: https://support.microsoft.com/en-us/office/pop-imap-and-smtp-settings
- Your Email Provider's Documentation
