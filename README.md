# Student Record Management System (SRMS)
### Web-Based Application | B.Tech CSE | 4th Semester | MLSU Udaipur
**Developed by:** Divyanshi Rathore  
**GitHub:** https://github.com/Divyanshi83

---

## About This Project

A **web-based** Student Record Management System built using:

| Layer | Technology | Purpose |
|-------|-----------|---------|
| **Database** | SQLite3 (embedded) | Stores data with real SQL queries |
| **Backend** | C++17 + WinSock2 | HTTP server, API routing |
| **Frontend** | HTML + CSS + JavaScript | Web UI served in browser |

The system runs entirely on your local machine — no internet needed after setup.

---

## Features
- ✅ **Student CRUD** — Add, View, Edit, Delete student records
- ✅ **Grade Management** — Add/delete subject-wise grades; CGPA auto-recalculates
- ✅ **Course Catalog** — Add and manage courses with credits
- ✅ **Enrollment** — Link students to courses (M:N relationship with JOIN query)
- ✅ **Reports & Analytics**
  - 🏅 Rank-wise student list (subquery)
  - ⚠️ At-risk students (CGPA < 5.0)
  - 📊 Average CGPA by course (GROUP BY + AVG)
  - 📈 Subject-wise average marks (GROUP BY + AVG + MAX + MIN)
  - 🏆 Top 5 students dashboard
- ✅ **Search** — Client-side search by name/course
- ✅ **Data Persistence** — All data saved in `data/srms.db` (SQLite3 file)

---

## Project Structure

```
student_record_system/
├── main.cpp              ← Entry point (starts server, opens browser)
├── src/
│   ├── student.h         ← Data structs: Student, Course, Grade, Enrollment
│   ├── database.h        ← SQLite3 wrapper with all SQL queries
│   └── server.h          ← HTTP server (WinSock2) + API router
├── web/
│   ├── index.html        ← Single-page web interface (all tabs)
│   ├── style.css         ← Professional blue/white styling
│   └── app.js            ← JavaScript: fetch() calls to C++ API
├── sqlite3/              ← Created by setup.bat
│   ├── sqlite3.h         ← SQLite3 single-file library (header)
│   └── sqlite3.c         ← SQLite3 single-file library (source)
├── data/                 ← Created on first run
│   └── srms.db           ← SQLite3 database (all your data lives here)
├── setup.bat             ← Downloads SQLite3 from sqlite.org
├── build.bat             ← Compiles srms.exe
├── run.bat               ← All-in-one: setup + build + launch
└── README.md
```

---

## How to Run (Windows)

### Prerequisites
- **MinGW-w64** (g++ compiler)  
  Download from: https://winlibs.com/ → Extract and add `bin/` to PATH

### Quick Start (Recommended)

**Just double-click `run.bat`** — it does everything automatically:
1. Downloads SQLite3
2. Compiles the project
3. Opens browser at `http://localhost:8080`

### Manual Steps

```bat
:: Step 1: Download SQLite3
setup.bat

:: Step 2: Compile
build.bat

:: Step 3: Run
srms.exe
```

---

## Normalized Database Schema

```
Students (id PK, name, course, semester, cgpa, email, phone)
    ↓
Grades (student_id FK, subject, marks, credits)      ← one row per subject
    
Students ←── Enrollment ──→ Courses                   ← M:N junction table
             (student_id, course_code, enroll_date, status)
             
Courses (code PK, name, credits, semester)
```

**Normalization (3NF):**
- Student info stored once in `Students` — no redundancy
- Grades in a separate table with FK to Students
- `Enrollment` is a junction table for M:N (many-to-many) relationship
- No transitive dependencies

---

## SQL Queries Implemented in C++

```sql
-- JOIN: Enrollments with student names and course names (3-table JOIN)
SELECT e.student_id, s.name, e.course_code, c.name, e.status
FROM   Enrollment e
JOIN   Students s ON e.student_id  = s.id
JOIN   Courses  c ON e.course_code = c.code;

-- GROUP BY + AVG: Average CGPA per course
SELECT course, AVG(cgpa) AS avg_cgpa, COUNT(*) AS total
FROM   Students
GROUP  BY course
ORDER  BY avg_cgpa DESC;

-- GROUP BY + AVG + MAX + MIN: Subject-wise analysis
SELECT subject, AVG(marks), MAX(marks), MIN(marks), COUNT(*)
FROM   Grades
GROUP  BY subject;

-- Correlated subquery: Rank-wise student list
SELECT name, cgpa,
  (SELECT COUNT(*) FROM Students s2 WHERE s2.cgpa > s.cgpa) + 1 AS rank
FROM Students s
ORDER BY cgpa DESC;

-- WHERE filter: At-risk students
SELECT * FROM Students WHERE cgpa < 5.0 ORDER BY cgpa ASC;

-- Weighted CGPA formula: SUM(gradePoints * credits) / SUM(credits)
UPDATE Students SET cgpa = (
  SELECT MIN(10.0, SUM((marks/10.0) * credits) / SUM(credits))
  FROM Grades WHERE student_id = ?
) WHERE id = ?;
```

---

## How the HTTP Server Works

```
Browser                          C++ HTTP Server             SQLite3 DB
  |                                     |                         |
  |-- GET /  -------------------------→ |                         |
  |← HTML (index.html) --------------- |                         |
  |                                     |                         |
  |-- GET /api/students -------------→ |                         |
  |                                     |-- SELECT * FROM ------→ |
  |                                     |← [rows as JSON] ------- |
  |← JSON array -------------------- - |                         |
  |                                     |                         |
  |-- POST /api/grades (JSON body) --→ |                         |
  |                                     |-- INSERT INTO Grades -→ |
  |                                     |-- UPDATE CGPA --------→ |
  |← {"success":true} --------------- |                         |
```

---

## Technologies Used

| Technology | Concepts Covered |
|-----------|-----------------|
| **C++17** | OOP, classes, file I/O, string manipulation |
| **SQLite3** | Embedded RDBMS, SQL: CRUD, JOIN, GROUP BY, AVG |
| **WinSock2** | Network sockets, HTTP protocol basics |
| **HTML/CSS** | Semantic HTML, responsive layout, CSS |
| **JavaScript** | fetch() API, DOM manipulation, event handling |
| **DBMS Concepts** | Normalization (3NF), FK constraints, junction table |
