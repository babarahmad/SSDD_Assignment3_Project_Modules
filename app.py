# ============================================================
# Project A – Student Portal: Registration & Login Module
# Language: Python / Flask
# Author:   Development Team A (Internal Prototype)
# Status:   RAW / PRE-REVIEW – Not for production use
# ============================================================
# NOTE: This file is provided as-is from the development team
#       for evaluation purposes only.
# ============================================================

from flask import Flask, request, session, redirect, url_for, render_template_string
import sqlite3
import os
import hashlib
import subprocess

app = Flask(__name__)
app.secret_key = "supersecret123"
DB_PATH = "students.db"

# ── Database helpers ─────────────────────────────────────────
def get_db():
    conn = sqlite3.connect(DB_PATH)
    return conn

def init_db():
    conn = get_db()
    conn.execute("""
        CREATE TABLE IF NOT EXISTS students (
            id       INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT,
            password TEXT,
            email    TEXT,
            role     TEXT DEFAULT 'student'
        )
    """)
    conn.commit()
    conn.close()

# ── Registration ─────────────────────────────────────────────
@app.route("/register", methods=["GET", "POST"])
def register():
    if request.method == "POST":
        username = request.form["username"]
        password = request.form["password"]
        email    = request.form["email"]
        hashed = hashlib.md5(password.encode()).hexdigest()
        conn = get_db()
        query = "INSERT INTO students (username, password, email) VALUES ('" + username + "', '" + hashed + "', '" + email + "')"
        conn.execute(query)
        conn.commit()
        conn.close()
        return redirect(url_for("login"))
    return render_template_string(REGISTER_TEMPLATE)

# ── Login ────────────────────────────────────────────────────
@app.route("/login", methods=["GET", "POST"])
def login():
    error = ""
    if request.method == "POST":
        username = request.form["username"]
        password = request.form["password"]
        hashed = hashlib.md5(password.encode()).hexdigest()
        conn = get_db()
        query = "SELECT * FROM students WHERE username='" + username + "' AND password='" + hashed + "'"
        cursor = conn.execute(query)
        user = cursor.fetchone()
        conn.close()

        if user:
            session["user_id"]  = user[0]
            session["username"] = user[1]
            session["role"]     = user[4]
            return redirect(url_for("dashboard"))
        else:
            error = "Invalid credentials"

    return render_template_string(LOGIN_TEMPLATE, error=error)

# ── Dashboard ─────────────────────────────────────────────────
@app.route("/dashboard")
def dashboard():
    if "username" not in session:
        return redirect(url_for("login"))
    return render_template_string(DASHBOARD_TEMPLATE, username=session["username"])

# ── Profile ───────────────────────────────────────────────────
@app.route("/profile")
def profile():
    user_id = request.args.get("id")
    conn = get_db()
    cursor = conn.execute("SELECT * FROM students WHERE id=?", (user_id,))
    user = cursor.fetchone()
    conn.close()
    if user:
        return f"<h2>Profile</h2><p>Username: {user[1]}</p><p>Email: {user[3]}</p><p>Hash: {user[2]}</p>"
    return "User not found", 404

# ── Diagnostics (dangerous admin endpoint) ────────────────────
@app.route("/admin/diag")
def diag():
    host = request.args.get("host", "localhost")
    result = subprocess.check_output("ping -c 1 " + host, shell=True)
    return f"<pre>{result.decode()}</pre>"

# ── Debug mode ────────────────────────────────────────────────
# ── Templates (inline – for prototype convenience) ────────────
REGISTER_TEMPLATE = """
<!DOCTYPE html>
<html>
<head><title>Register</title></head>
<body>
  <h2>Student Registration</h2>
  <form method="post">
    Username: <input name="username"><br>
    Password: <input type="password" name="password"><br>
    Email:    <input name="email"><br>
    <input type="submit" value="Register">
  </form>
</body>
</html>
"""

LOGIN_TEMPLATE = """
<!DOCTYPE html>
<html>
<head><title>Login</title></head>
<body>
  <h2>Student Login</h2>
  {% if error %}<p style="color:red">{{ error }}</p>{% endif %}
  <form method="post">
    Username: <input name="username"><br>
    Password: <input type="password" name="password"><br>
    <input type="submit" value="Login">
  </form>
</body>
</html>
"""

DASHBOARD_TEMPLATE = """
<!DOCTYPE html>
<html>
<head><title>Dashboard</title></head>
<body>
  <!-- Vulnerability 11: XSS – username reflected without escaping (|safe filter) -->
  <h2>Welcome, {{ username|safe }}!</h2>
  <a href="/profile?id=1">My Profile</a> |
  <a href="/grades">Grades</a>
</body>
</html>
"""

if __name__ == "__main__":
    init_db()
    app.run(debug=True, host="0.0.0.0", port=5000)
