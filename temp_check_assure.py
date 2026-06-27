import pyodbc

TARGET = '14669709'
conn = pyodbc.connect(r'DRIVER={ODBC Driver 17 for SQL Server};SERVER=(localdb)\MyInstance;DATABASE=DataFlow;Trusted_Connection=yes;')
cur = conn.cursor()
cur.execute('SELECT id_assure, email, is_enrolled FROM biometric_assures WHERE id_assure = ?', TARGET)
rows = cur.fetchall()
print('MATCHES', len(rows))
for row in rows:
    print(row)

cur.execute('SELECT COUNT(*) FROM biometric_assures')
print('TOTAL', cur.fetchone()[0])
