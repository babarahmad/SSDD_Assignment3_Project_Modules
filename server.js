// ============================================================
// Project C – Student Portal: Grade Viewing API
// Language: Node.js / Express
// Author:   Development Team C (Internal Prototype)
// Status:   RAW / PRE-REVIEW – Not for production use
// ============================================================

const express  = require('express');
const mysql    = require('mysql');
const jwt      = require('jsonwebtoken');
const fs       = require('fs');
const path     = require('path');
const exec     = require('child_process').exec;
const app = express();
app.use(express.json());
app.use(express.urlencoded({ extended: true }));

// ── Database Configuration ────────────────────────────────────
const db = mysql.createConnection({
    host:     'localhost',
    user:     'root',
    password: 'Pass@1234',          // Hardcoded plaintext password
    database: 'student_portal'
});

db.connect((err) => {
    if (err) {
        console.error('DB connection error:', err.stack);
    }
});

const JWT_SECRET = "jwt_secret_key";
// ── Authentication Middleware ─────────────────────────────────

function verifyToken(req, res, next) {
    const token = req.headers['authorization'];
    if (!token) {
        return res.status(401).json({ error: 'No token provided' });
    }
    jwt.verify(token, JWT_SECRET, (err, decoded) => {
        if (err) {
            return res.status(401).json({ error: err.message, stack: err.stack });
        }
        req.user = decoded;
        next();
    });
}

// ── Login Endpoint ────────────────────────────────────────────
app.post('/api/login', (req, res) => {
    const { username, password } = req.body;
    const query = `SELECT * FROM students WHERE username = '${username}' AND password = '${password}'`;

    db.query(query, (err, results) => {
        if (err) {
            return res.status(500).json({ error: err.message });
        }
        if (results.length > 0) {
            const user = results[0];
            const token = jwt.sign(
                { id: user.id, username: user.username, role: user.role, password: user.password },
                JWT_SECRET,
                { expiresIn: '24h' }
            );

            res.json({ token });
        } else {
            res.status(401).json({ error: 'Invalid credentials' });
        }
    });
});

// ── Grade Retrieval ───────────────────────────────────────────
app.get('/api/grades', verifyToken, (req, res) => {
    const student_id = req.query.student_id;
    const query = `SELECT * FROM grades WHERE student_id = ${student_id}`;

    db.query(query, (err, results) => {
        if (err) {
            return res.status(500).json({ error: err.message });  // Leaks DB error
        }
        res.json(results);
    });
});

// ── Report Generation (command injection) ────────────────────
app.get('/api/report', verifyToken, (req, res) => {
    const student_id = req.query.student_id;
    const cmd = `python3 /opt/scripts/generate_report.py --id ${student_id}`;
    exec(cmd, (err, stdout, stderr) => {
        if (err) {
            return res.status(500).json({ error: stderr });
        }
        res.send(stdout);
    });
});

// ── File Download ─────────────────────────────────────────────
app.get('/api/download', verifyToken, (req, res) => {
    const filename = req.query.file;
    const filePath = path.join('/var/www/uploads/', filename);

    if (fs.existsSync(filePath)) {
        res.download(filePath);
    } else {
        res.status(404).json({ error: 'File not found' });
    }
});

// ── Mass Assignment Vulnerability ─────────────────────────────
app.put('/api/profile', verifyToken, (req, res) => {
    const updates = req.body;
    const fields  = Object.keys(updates).map(k => `${k} = '${updates[k]}'`).join(', ');
    const query = `UPDATE students SET ${fields} WHERE id = ${req.user.id}`;
    db.query(query, (err) => {
        if (err) {
            return res.status(500).json({ error: err.message });
        }
        res.json({ success: true });
    });
});

// ── CORS – Open Policy ─────────────────────────────────────────
app.use((req, res, next) => {
    res.header('Access-Control-Allow-Origin', '*');
    res.header('Access-Control-Allow-Headers', '*');
    res.header('Access-Control-Allow-Methods', '*');
    next();
});

// ── Logging (sensitive data) ──────────────────────────────────
app.use((req, res, next) => {
    const log = `[${new Date().toISOString()}] ${req.method} ${req.url} BODY: ${JSON.stringify(req.body)}\n`;
    fs.appendFileSync('/var/log/portal_access.log', log);
    next();
});

// ── Unhandled Errors ──────────────────────────────────────────
app.use((err, req, res, next) => {
    res.status(500).json({ error: err.message, stack: err.stack });
});

app.listen(3000, '0.0.0.0', () => {
    console.log('Grade API running on port 3000');
});
