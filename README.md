# Assignment 3 – Code Files
## Secure Software Design and Development | CLO3

---

## Contents

| Folder      | File              | Language        | Module                        |
|-------------|-------------------|-----------------|-------------------------------|
| project_a/  | app.py            | Python / Flask  | Student Registration & Login  |
| project_b/  | portal.php        | PHP             | File Upload & Profile Access  |
| project_c/  | server.js         | Node.js/Express | Grade Viewing API             |
| project_d/  | auth_helper.c     | C               | Authentication Helper         |

---

## Setup Notes (Optional – for DAST/dynamic testing)

### Project A – Python/Flask
```bash
pip install flask
python app.py
# Runs on http://localhost:5000
```

### Project C – Node.js
```bash
npm install express mysql jsonwebtoken
node server.js
# Runs on http://localhost:3000
```

### Project D – C
```bash
gcc auth_helper.c -o auth_helper -lpthread
./auth_helper 9090
# Listens on TCP port 9090
```

---

## Recommended Analysis Tools

| Tool          | Target          | Type |
|---------------|-----------------|------|
| Bandit        | Python (proj a) | SAST |
| SonarQube     | All projects    | SAST |
| Semgrep       | All projects    | SAST |
| Flawfinder    | C (proj d)      | SAST |
| NodeJsScan    | Node.js (proj c)| SAST |
| OWASP ZAP     | proj a, b, c    | DAST |
| Nikto         | proj a, b       | DAST |

---

## Important

- These files are **intentionally insecure** for educational purposes.
- Do **NOT** deploy these on any public or production server.
- All analysis must be conducted in a controlled, local environment.
