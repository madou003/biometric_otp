-- Biometric Guardian IoT Schema
-- Tables for fingerprint authentication and OTP management

USE DataFlow;
GO

-- Table: biometric_assures
IF NOT EXISTS (SELECT * FROM sys.tables WHERE name = 'biometric_assures')
BEGIN
    CREATE TABLE biometric_assures (
        id INT PRIMARY KEY IDENTITY(1,1),
        id_assure VARCHAR(20) UNIQUE NOT NULL,
        email VARCHAR(100) NOT NULL,
        fingerprint_slot INT NOT NULL,
        fingerprint_template VARBINARY(MAX) NULL,
        is_enrolled BIT DEFAULT 0,
        created_at DATETIME DEFAULT GETDATE(),
        updated_at DATETIME NULL
    );
    CREATE INDEX IX_biometric_assures_id_assure ON biometric_assures(id_assure);
    CREATE INDEX IX_biometric_assures_email ON biometric_assures(email);
END
GO

-- Table: biometric_otp
IF NOT EXISTS (SELECT * FROM sys.tables WHERE name = 'biometric_otp')
BEGIN
    CREATE TABLE biometric_otp (
        id INT PRIMARY KEY IDENTITY(1,1),
        id_assure VARCHAR(20) NOT NULL,
        otp_code VARCHAR(6) NOT NULL,
        expires_at DATETIME NOT NULL,
        is_used BIT DEFAULT 0,
        created_at DATETIME DEFAULT GETDATE(),
        CONSTRAINT FK_biometric_otp_assures FOREIGN KEY (id_assure)
            REFERENCES biometric_assures(id_assure)
    );
    CREATE INDEX IX_biometric_otp_id_assure ON biometric_otp(id_assure);
    CREATE INDEX IX_biometric_otp_code ON biometric_otp(otp_code);
END
GO

-- Table: biometric_logs
IF NOT EXISTS (SELECT * FROM sys.tables WHERE name = 'biometric_logs')
BEGIN
    CREATE TABLE biometric_logs (
        id INT PRIMARY KEY IDENTITY(1,1),
        id_assure VARCHAR(20),
        event_type VARCHAR(30) NOT NULL,
        fingerprint_score INT NULL,
        ip_device VARCHAR(50) NULL,
        attempt_at DATETIME DEFAULT GETDATE(),
        CONSTRAINT FK_biometric_logs_assures FOREIGN KEY (id_assure)
            REFERENCES biometric_assures(id_assure)
    );
    CREATE INDEX IX_biometric_logs_id_assure ON biometric_logs(id_assure);
    CREATE INDEX IX_biometric_logs_event_type ON biometric_logs(event_type);
    CREATE INDEX IX_biometric_logs_attempt_at ON biometric_logs(attempt_at);
END
GO
