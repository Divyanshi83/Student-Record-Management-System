/*
 * ============================================================
 *  database.h  —  SQLite3 Database Wrapper for SRMS
 *
 *  SOFT DELETE: Records are never physically deleted.
 *  They are marked is_deleted=1 and filtered from all queries.
 *  Migrations automatically add the is_deleted column to
 *  existing databases on startup.
 * ============================================================
 */
#ifndef DATABASE_H
#define DATABASE_H

#include "../sqlite3/sqlite3.h"
#include <string>
#include <vector>
#include <sstream>
#include <iostream>
using namespace std;

class Database {
private:
    sqlite3* db;

public:
    Database(const string& path) : db(nullptr) {
        int rc = sqlite3_open(path.c_str(), &db);
        if (rc != SQLITE_OK) {
            cerr << "[DB ERROR] Cannot open database: " << sqlite3_errmsg(db) << "\n";
            db = nullptr;
        } else {
            exec("PRAGMA foreign_keys = ON;");
            exec("PRAGMA journal_mode = WAL;");   // Better concurrency
            cout << "  [DB] Database opened: " << path << "\n";
        }
    }

    ~Database() {
        if (db) { sqlite3_close(db); db = nullptr; }
    }

    // ============================================================
    //  initialize() — Create tables + run migrations
    // ============================================================
    void initialize() {
        // Create the 4 normalized tables (if they don't exist)
        exec(R"SQL(
            CREATE TABLE IF NOT EXISTS Students (
                id       INTEGER PRIMARY KEY,
                name     TEXT    NOT NULL,
                course   TEXT    NOT NULL,
                semester INTEGER NOT NULL CHECK(semester BETWEEN 1 AND 8),
                cgpa     REAL    DEFAULT 0.0,
                email    TEXT    DEFAULT '',
                phone    TEXT    DEFAULT '',
                is_deleted INTEGER DEFAULT 0
            );
        )SQL");

        exec(R"SQL(
            CREATE TABLE IF NOT EXISTS Courses (
                code      TEXT    PRIMARY KEY,
                name      TEXT    NOT NULL,
                credits   INTEGER NOT NULL DEFAULT 4,
                semester  TEXT    DEFAULT '',
                is_deleted INTEGER DEFAULT 0
            );
        )SQL");

        exec(R"SQL(
            CREATE TABLE IF NOT EXISTS Enrollment (
                student_id  INTEGER NOT NULL,
                course_code TEXT    NOT NULL,
                enroll_date TEXT    DEFAULT (date('now')),
                status      TEXT    DEFAULT 'Active',
                is_deleted  INTEGER DEFAULT 0,
                PRIMARY KEY (student_id, course_code),
                FOREIGN KEY (student_id)  REFERENCES Students(id)  ON DELETE CASCADE,
                FOREIGN KEY (course_code) REFERENCES Courses(code)  ON DELETE CASCADE
            );
        )SQL");

        exec(R"SQL(
            CREATE TABLE IF NOT EXISTS Grades (
                student_id INTEGER NOT NULL,
                subject    TEXT    NOT NULL,
                marks      REAL    NOT NULL CHECK(marks BETWEEN 0 AND 100),
                credits    INTEGER DEFAULT 4,
                is_deleted INTEGER DEFAULT 0,
                PRIMARY KEY (student_id, subject),
                FOREIGN KEY (student_id) REFERENCES Students(id) ON DELETE CASCADE
            );
        )SQL");

        // Run migrations to add is_deleted to existing databases that lack it
        addMigrations();

        cout << "  [DB] Tables ready: Students, Courses, Enrollment, Grades\n";
    }

    // ============================================================
    //  addMigrations() — Add is_deleted to existing tables
    //  (safeExec ignores errors if column already exists)
    // ============================================================
    void addMigrations() {
        safeExec("ALTER TABLE Students   ADD COLUMN is_deleted INTEGER DEFAULT 0;");
        safeExec("ALTER TABLE Courses    ADD COLUMN is_deleted INTEGER DEFAULT 0;");
        safeExec("ALTER TABLE Enrollment ADD COLUMN is_deleted INTEGER DEFAULT 0;");
        safeExec("ALTER TABLE Grades     ADD COLUMN is_deleted INTEGER DEFAULT 0;");
        // Set any NULL values to 0 for existing rows
        safeExec("UPDATE Students   SET is_deleted=0 WHERE is_deleted IS NULL;");
        safeExec("UPDATE Courses    SET is_deleted=0 WHERE is_deleted IS NULL;");
        safeExec("UPDATE Enrollment SET is_deleted=0 WHERE is_deleted IS NULL;");
        safeExec("UPDATE Grades     SET is_deleted=0 WHERE is_deleted IS NULL;");
    }

    // ============================================================
    //  seedData() — Insert sample data when DB is empty
    // ============================================================
    void seedData() {
        int count = countRows("SELECT COUNT(*) FROM Students WHERE is_deleted=0");
        if (count > 0) return;   // Skip if data already exists

        cout << "  [DB] Loading sample data...\n";

        exec("INSERT INTO Students VALUES (1001,'Divyanshi Rathore','B.Tech CSE',4,0.0,'divyanshi@email.com','9876543210',0);");
        exec("INSERT INTO Students VALUES (1002,'Ananya Sharma',    'B.Tech CSE',4,0.0,'ananya@email.com',   '9876543211',0);");
        exec("INSERT INTO Students VALUES (1003,'Rohit Verma',      'B.Tech ECE',3,0.0,'rohit@email.com',    '9876543212',0);");
        exec("INSERT INTO Students VALUES (1004,'Priya Meena',      'B.Tech CSE',2,0.0,'priya@email.com',    '9876543213',0);");
        exec("INSERT INTO Students VALUES (1005,'Vikram Singh',     'B.Tech ME', 4,0.0,'vikram@email.com',   '9876543214',0);");
        exec("INSERT INTO Students VALUES (1006,'Sneha Gupta',      'B.Tech CSE',6,0.0,'sneha@email.com',    '9876543215',0);");

        exec("INSERT INTO Courses VALUES ('CS101','Problem Solving in C',            4,'Sem-1',0);");
        exec("INSERT INTO Courses VALUES ('CS201','Data Structures & Algorithms',    4,'Sem-3',0);");
        exec("INSERT INTO Courses VALUES ('CS301','Database Management System',      4,'Sem-4',0);");
        exec("INSERT INTO Courses VALUES ('CS302','Operating Systems',               4,'Sem-4',0);");
        exec("INSERT INTO Courses VALUES ('CS303','Computer Networks',               3,'Sem-5',0);");
        exec("INSERT INTO Courses VALUES ('MA201','Engineering Mathematics II',       4,'Sem-3',0);");

        // ---- Grades (covers ALL 6 subjects so Subject Averages is complete) ----
        exec("INSERT INTO Grades VALUES (1001,'Data Structures',   88.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1001,'DBMS',              92.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1001,'Operating Systems', 85.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1001,'Computer Networks', 79.0, 3, 0);");
        exec("INSERT INTO Grades VALUES (1001,'Problem Solving C', 91.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1001,'Engg. Maths II',    74.0, 4, 0);");

        exec("INSERT INTO Grades VALUES (1002,'Data Structures',   76.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1002,'DBMS',              80.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1002,'Operating Systems', 70.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1002,'Problem Solving C', 83.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1002,'Engg. Maths II',    67.0, 4, 0);");

        exec("INSERT INTO Grades VALUES (1003,'Operating Systems', 62.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1003,'Computer Networks', 58.0, 3, 0);");
        exec("INSERT INTO Grades VALUES (1003,'Engg. Maths II',    55.0, 4, 0);");

        exec("INSERT INTO Grades VALUES (1004,'Data Structures',   95.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1004,'DBMS',              89.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1004,'Problem Solving C', 97.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1004,'Computer Networks', 88.0, 3, 0);");

        exec("INSERT INTO Grades VALUES (1005,'Engg. Maths II',    44.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1005,'Problem Solving C', 52.0, 4, 0);");

        exec("INSERT INTO Grades VALUES (1006,'Data Structures',   82.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1006,'DBMS',              77.0, 4, 0);");
        exec("INSERT INTO Grades VALUES (1006,'Computer Networks', 73.0, 3, 0);");

        recalcAllCGPAs();

        exec("INSERT INTO Enrollment VALUES (1001,'CS301','2024-08-01','Active',0);");
        exec("INSERT INTO Enrollment VALUES (1001,'CS302','2024-08-01','Active',0);");
        exec("INSERT INTO Enrollment VALUES (1002,'CS301','2024-08-01','Active',0);");
        exec("INSERT INTO Enrollment VALUES (1003,'CS302','2024-08-01','Completed',0);");
        exec("INSERT INTO Enrollment VALUES (1004,'CS201','2024-08-01','Active',0);");
        exec("INSERT INTO Enrollment VALUES (1005,'MA201','2024-08-01','Active',0);");

        cout << "  [DB] Sample data loaded successfully!\n";
    }

    // ============================================================
    //  STUDENTS
    // ============================================================

    // GET all non-deleted students
    string getStudentsJSON() {
        const char* sql =
            "SELECT id, name, course, semester, cgpa, email, phone "
            "FROM Students WHERE is_deleted=0 ORDER BY name;";
        return toJSONArray(sql);
    }

    // POST — add new student
    string addStudent(int id, const string& name, const string& course,
                      int semester, float cgpa, const string& email, const string& phone) {
        // Check if soft-deleted student with same ID exists — if so, reactivate
        sqlite3_stmt* chk;
        sqlite3_prepare_v2(db,
            "SELECT COUNT(*) FROM Students WHERE id=? AND is_deleted=1;", -1, &chk, nullptr);
        sqlite3_bind_int(chk, 1, id);
        sqlite3_step(chk);
        int softDeleted = sqlite3_column_int(chk, 0);
        sqlite3_finalize(chk);

        if (softDeleted > 0) {
            // Reactivate the soft-deleted student with new info
            sqlite3_stmt* stmt;
            const char* sql =
                "UPDATE Students SET name=?,course=?,semester=?,cgpa=?,email=?,phone=?,is_deleted=0 WHERE id=?;";
            sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
            sqlite3_bind_text  (stmt,1,name.c_str(),  -1,SQLITE_TRANSIENT);
            sqlite3_bind_text  (stmt,2,course.c_str(),-1,SQLITE_TRANSIENT);
            sqlite3_bind_int   (stmt,3,semester);
            sqlite3_bind_double(stmt,4,cgpa);
            sqlite3_bind_text  (stmt,5,email.c_str(), -1,SQLITE_TRANSIENT);
            sqlite3_bind_text  (stmt,6,phone.c_str(), -1,SQLITE_TRANSIENT);
            sqlite3_bind_int   (stmt,7,id);
            sqlite3_step(stmt); sqlite3_finalize(stmt);
            return okJSON("Student record restored and updated");
        }

        // Normal INSERT
        sqlite3_stmt* stmt;
        const char* sql =
            "INSERT INTO Students(id,name,course,semester,cgpa,email,phone,is_deleted) "
            "VALUES (?,?,?,?,?,?,?,0);";
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return errJSON("Prepare failed");

        sqlite3_bind_int   (stmt,1,id);
        sqlite3_bind_text  (stmt,2,name.c_str(),  -1,SQLITE_TRANSIENT);
        sqlite3_bind_text  (stmt,3,course.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_int   (stmt,4,semester);
        sqlite3_bind_double(stmt,5,cgpa);
        sqlite3_bind_text  (stmt,6,email.c_str(), -1,SQLITE_TRANSIENT);
        sqlite3_bind_text  (stmt,7,phone.c_str(), -1,SQLITE_TRANSIENT);

        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc == SQLITE_DONE) return okJSON("Student added successfully");
        return errJSON("Student ID already exists");
    }

    // PUT — update existing student
    string updateStudent(int id, const string& name, const string& course,
                         int semester, float cgpa, const string& email, const string& phone) {
        sqlite3_stmt* stmt;
        const char* sql =
            "UPDATE Students SET name=?,course=?,semester=?,cgpa=?,email=?,phone=? "
            "WHERE id=? AND is_deleted=0;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_text  (stmt,1,name.c_str(),  -1,SQLITE_TRANSIENT);
        sqlite3_bind_text  (stmt,2,course.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_int   (stmt,3,semester);
        sqlite3_bind_double(stmt,4,cgpa);
        sqlite3_bind_text  (stmt,5,email.c_str(), -1,SQLITE_TRANSIENT);
        sqlite3_bind_text  (stmt,6,phone.c_str(), -1,SQLITE_TRANSIENT);
        sqlite3_bind_int   (stmt,7,id);

        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) return okJSON("Student updated");
        return errJSON("Student not found");
    }

    // DELETE — SOFT DELETE (mark is_deleted=1, cascade to grades + enrollments)
    string deleteStudent(int id) {
        sqlite3_stmt* stmt;

        // Soft delete the student
        sqlite3_prepare_v2(db,
            "UPDATE Students SET is_deleted=1 WHERE id=? AND is_deleted=0;",
            -1, &stmt, nullptr);
        sqlite3_bind_int(stmt, 1, id);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);

        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) {
            // Cascade soft delete — grades
            sqlite3_prepare_v2(db,
                "UPDATE Grades SET is_deleted=1 WHERE student_id=?;",
                -1, &stmt, nullptr);
            sqlite3_bind_int(stmt, 1, id);
            sqlite3_step(stmt); sqlite3_finalize(stmt);

            // Cascade soft delete — enrollments
            sqlite3_prepare_v2(db,
                "UPDATE Enrollment SET is_deleted=1 WHERE student_id=?;",
                -1, &stmt, nullptr);
            sqlite3_bind_int(stmt, 1, id);
            sqlite3_step(stmt); sqlite3_finalize(stmt);

            return okJSON("Student removed successfully");
        }
        return errJSON("Student not found");
    }

    // ============================================================
    //  COURSES
    // ============================================================

    string getCoursesJSON() {
        return toJSONArray(
            "SELECT code,name,credits,semester FROM Courses WHERE is_deleted=0 ORDER BY code;");
    }

    string addCourse(const string& code, const string& name, int credits, const string& semester) {
        // Check if a soft-deleted course with same code exists — reactivate it
        sqlite3_stmt* chk;
        sqlite3_prepare_v2(db,
            "SELECT COUNT(*) FROM Courses WHERE code=? AND is_deleted=1;", -1, &chk, nullptr);
        sqlite3_bind_text(chk, 1, code.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(chk);
        int softDeleted = sqlite3_column_int(chk, 0);
        sqlite3_finalize(chk);

        if (softDeleted > 0) {
            sqlite3_stmt* stmt;
            sqlite3_prepare_v2(db,
                "UPDATE Courses SET name=?,credits=?,semester=?,is_deleted=0 WHERE code=?;",
                -1, &stmt, nullptr);
            sqlite3_bind_text(stmt,1,name.c_str(),    -1,SQLITE_TRANSIENT);
            sqlite3_bind_int (stmt,2,credits);
            sqlite3_bind_text(stmt,3,semester.c_str(),-1,SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt,4,code.c_str(),    -1,SQLITE_TRANSIENT);
            sqlite3_step(stmt); sqlite3_finalize(stmt);
            return okJSON("Course restored and updated");
        }

        sqlite3_stmt* stmt;
        const char* sql =
            "INSERT INTO Courses(code,name,credits,semester,is_deleted) VALUES(?,?,?,?,0);";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_text(stmt,1,code.c_str(),    -1,SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt,2,name.c_str(),    -1,SQLITE_TRANSIENT);
        sqlite3_bind_int (stmt,3,credits);
        sqlite3_bind_text(stmt,4,semester.c_str(),-1,SQLITE_TRANSIENT);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc == SQLITE_DONE) return okJSON("Course added");
        return errJSON("Course code already exists");
    }

    // SOFT DELETE course + cascade enrollments
    string deleteCourse(const string& code) {
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db,
            "UPDATE Courses SET is_deleted=1 WHERE code=? AND is_deleted=0;",
            -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, code.c_str(), -1, SQLITE_TRANSIENT);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);

        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) {
            // Cascade soft delete enrollments for this course
            sqlite3_prepare_v2(db,
                "UPDATE Enrollment SET is_deleted=1 WHERE course_code=?;",
                -1, &stmt, nullptr);
            sqlite3_bind_text(stmt, 1, code.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt); sqlite3_finalize(stmt);
            return okJSON("Course removed successfully");
        }
        return errJSON("Course not found");
    }

    // UPDATE course name / credits / semester (code is the PK — cannot change)
    string updateCourse(const string& code, const string& name, int credits, const string& semester) {
        sqlite3_stmt* stmt;
        const char* sql =
            "UPDATE Courses SET name=?,credits=?,semester=? WHERE code=? AND is_deleted=0;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_text(stmt,1,name.c_str(),    -1,SQLITE_TRANSIENT);
        sqlite3_bind_int (stmt,2,credits);
        sqlite3_bind_text(stmt,3,semester.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt,4,code.c_str(),    -1,SQLITE_TRANSIENT);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) return okJSON("Course updated successfully");
        return errJSON("Course not found");
    }

    // ============================================================
    //  GRADES
    // ============================================================

    // GET grades with JOIN to student name — filter soft-deleted
    string getGradesJSON(int studentId = -1) {
        string sql =
            "SELECT g.student_id, s.name AS student_name, g.subject, g.marks, g.credits "
            "FROM Grades g "
            "JOIN Students s ON g.student_id = s.id "
            "WHERE g.is_deleted=0 AND s.is_deleted=0 ";
        if (studentId != -1)
            sql += "AND g.student_id=" + to_string(studentId) + " ";
        sql += "ORDER BY s.name, g.subject;";
        return toJSONArray(sql);
    }

    // POST — add/update grade + recalc CGPA
    // INSERT OR REPLACE: if (student_id, subject) exists → replaces it
    // is_deleted=0 ensures even soft-deleted grades are reactivated on re-add
    string addGrade(int studentId, const string& subject, float marks, int credits) {
        // First verify student exists and is not deleted
        sqlite3_stmt* chk;
        sqlite3_prepare_v2(db,
            "SELECT COUNT(*) FROM Students WHERE id=? AND is_deleted=0;",
            -1, &chk, nullptr);
        sqlite3_bind_int(chk, 1, studentId);
        sqlite3_step(chk);
        int found = sqlite3_column_int(chk, 0);
        sqlite3_finalize(chk);
        if (!found) return errJSON("Student not found or was removed");

        sqlite3_stmt* stmt;
        const char* sql =
            "INSERT OR REPLACE INTO Grades(student_id,subject,marks,credits,is_deleted) "
            "VALUES(?,?,?,?,0);";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int   (stmt,1,studentId);
        sqlite3_bind_text  (stmt,2,subject.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt,3,marks);
        sqlite3_bind_int   (stmt,4,credits);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);

        if (rc == SQLITE_DONE) {
            recalcCGPA(studentId);
            return okJSON("Grade saved. CGPA updated.");
        }
        return errJSON("Failed — check student ID");
    }

    // SOFT DELETE a grade + recalc CGPA
    string deleteGrade(int studentId, const string& subject) {
        sqlite3_stmt* stmt;
        const char* sql =
            "UPDATE Grades SET is_deleted=1 "
            "WHERE student_id=? AND subject=? AND is_deleted=0;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int (stmt,1,studentId);
        sqlite3_bind_text(stmt,2,subject.c_str(),-1,SQLITE_TRANSIENT);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);

        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) {
            recalcCGPA(studentId);
            return okJSON("Grade removed. CGPA updated.");
        }
        return errJSON("Grade not found");
    }

    // ============================================================
    //  ENROLLMENT — 3-table JOIN (Students × Courses)
    // ============================================================

    // GET all active (non-soft-deleted) enrollments using 3-table JOIN
    string getEnrollmentsJSON() {
        const char* sql =
            "SELECT e.student_id, "
            "       s.name        AS student_name, "
            "       e.course_code, "
            "       c.name        AS course_name, "
            "       c.credits, "
            "       e.enroll_date, "
            "       e.status "
            "FROM   Enrollment e "
            "JOIN   Students s ON e.student_id  = s.id "
            "JOIN   Courses  c ON e.course_code = c.code "
            "WHERE  e.is_deleted=0 AND s.is_deleted=0 AND c.is_deleted=0 "
            "ORDER  BY s.name;";
        return toJSONArray(sql);
    }

    // POST — enroll a student in a course
    // Handles re-enrollment of soft-deleted enrollments
    string addEnrollment(int studentId, const string& courseCode, const string& status) {
        // Check if soft-deleted enrollment exists for this pair
        sqlite3_stmt* chk;
        const char* checkSql =
            "SELECT COUNT(*) FROM Enrollment "
            "WHERE student_id=? AND course_code=? AND is_deleted=1;";
        sqlite3_prepare_v2(db, checkSql, -1, &chk, nullptr);
        sqlite3_bind_int (chk,1,studentId);
        sqlite3_bind_text(chk,2,courseCode.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_step(chk);
        int softDeleted = sqlite3_column_int(chk, 0);
        sqlite3_finalize(chk);

        if (softDeleted > 0) {
            // Re-activate the soft-deleted enrollment
            sqlite3_stmt* stmt;
            sqlite3_prepare_v2(db,
                "UPDATE Enrollment SET is_deleted=0, status=?, enroll_date=date('now') "
                "WHERE student_id=? AND course_code=?;",
                -1, &stmt, nullptr);
            sqlite3_bind_text(stmt,1,status.c_str(),-1,SQLITE_TRANSIENT);
            sqlite3_bind_int (stmt,2,studentId);
            sqlite3_bind_text(stmt,3,courseCode.c_str(),-1,SQLITE_TRANSIENT);
            sqlite3_step(stmt); sqlite3_finalize(stmt);
            return okJSON("Student re-enrolled successfully");
        }

        // Normal INSERT
        sqlite3_stmt* stmt;
        const char* sql =
            "INSERT INTO Enrollment(student_id,course_code,enroll_date,status,is_deleted) "
            "VALUES(?,?,date('now'),?,0);";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int (stmt,1,studentId);
        sqlite3_bind_text(stmt,2,courseCode.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt,3,status.c_str(),    -1,SQLITE_TRANSIENT);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);

        if (rc == SQLITE_DONE) return okJSON("Enrolled successfully");

        // Provide a more useful error message
        int errCode = sqlite3_extended_errcode(db);
        if (errCode == SQLITE_CONSTRAINT_UNIQUE || errCode == SQLITE_CONSTRAINT_PRIMARYKEY)
            return errJSON("Already enrolled in this course");
        return errJSON("Student or course not found — check IDs and try again");
    }

    // SOFT DELETE enrollment (unenroll)
    string deleteEnrollment(int studentId, const string& courseCode) {
        sqlite3_stmt* stmt;
        const char* sql =
            "UPDATE Enrollment SET is_deleted=1 "
            "WHERE student_id=? AND course_code=? AND is_deleted=0;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int (stmt,1,studentId);
        sqlite3_bind_text(stmt,2,courseCode.c_str(),-1,SQLITE_TRANSIENT);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);

        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) return okJSON("Enrollment removed");
        return errJSON("Enrollment not found");
    }

    // ============================================================
    //  REPORTS
    // ============================================================

    // Summary stats — dashboard cards
    string getSummaryJSON() {
        int    ts  = countRows("SELECT COUNT(*) FROM Students   WHERE is_deleted=0");
        int    tc  = countRows("SELECT COUNT(*) FROM Courses    WHERE is_deleted=0");
        int    tg  = countRows("SELECT COUNT(*) FROM Grades     WHERE is_deleted=0");
        double avg = getAverage("SELECT AVG(cgpa) FROM Students WHERE is_deleted=0");
        ostringstream oss; oss << fixed; oss.precision(2);
        oss << "{\"total_students\":" << ts
            << ",\"total_courses\":"  << tc
            << ",\"total_grades\":"   << tg
            << ",\"avg_cgpa\":"       << avg << "}";
        return oss.str();
    }

    // Top N students by CGPA (non-deleted only)
    string getTopStudentsJSON(int n = 5) {
        string sql =
            "SELECT id,name,course,semester,cgpa FROM Students "
            "WHERE is_deleted=0 ORDER BY cgpa DESC LIMIT " + to_string(n) + ";";
        return toJSONArray(sql);
    }

    // Rank-wise list with correlated subquery (non-deleted students only)
    string getRankListJSON() {
        const char* sql =
            "SELECT id, name, course, semester, cgpa, "
            "  (SELECT COUNT(*) FROM Students s2 "
            "   WHERE s2.cgpa > s.cgpa AND s2.is_deleted=0) + 1 AS rank "
            "FROM Students s "
            "WHERE s.is_deleted=0 "
            "ORDER BY cgpa DESC;";
        return toJSONArray(sql);
    }

    // At-risk students (CGPA < 5.0, not deleted)
    string getAtRiskJSON() {
        const char* sql =
            "SELECT id,name,course,semester,cgpa,email "
            "FROM Students WHERE cgpa < 5.0 AND is_deleted=0 ORDER BY cgpa ASC;";
        return toJSONArray(sql);
    }

    // Average CGPA by course — SQL GROUP BY + AVG (non-deleted)
    string getCourseAvgJSON() {
        const char* sql =
            "SELECT course, "
            "       ROUND(AVG(cgpa),2)  AS avg_cgpa, "
            "       COUNT(*)            AS total_students "
            "FROM   Students "
            "WHERE  is_deleted=0 "
            "GROUP  BY course "
            "ORDER  BY avg_cgpa DESC;";
        return toJSONArray(sql);
    }

    // Subject averages — SQL GROUP BY + AVG + MAX + MIN (non-deleted grades)
    string getSubjectAvgJSON() {
        const char* sql =
            "SELECT subject, "
            "       ROUND(AVG(marks),2) AS avg_marks, "
            "       ROUND(MAX(marks),2) AS highest, "
            "       ROUND(MIN(marks),2) AS lowest, "
            "       COUNT(*)            AS total "
            "FROM   Grades "
            "WHERE  is_deleted=0 "
            "GROUP  BY subject "
            "ORDER  BY avg_marks DESC;";
        return toJSONArray(sql);
    }

    // ============================================================
    //  Private Helpers
    // ============================================================
private:

    // Execute SQL — prints error if fails
    void exec(const string& sql) {
        char* errMsg = nullptr;
        int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (rc != SQLITE_OK) {
            cerr << "[SQL ERROR] " << errMsg
                 << "\n  SQL: " << sql.substr(0, 100) << "\n";
            sqlite3_free(errMsg);
        }
    }

    // Execute SQL — silently ignores errors (for migrations/ALTER TABLE)
    void safeExec(const string& sql) {
        char* errMsg = nullptr;
        sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (errMsg) sqlite3_free(errMsg);  // Ignore error (e.g. column already exists)
    }

    // Get a COUNT(*) from a scalar query
    int countRows(const string& sql) {
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        int val = 0;
        if (sqlite3_step(stmt) == SQLITE_ROW) val = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
        return val;
    }

    // Get a single REAL from a scalar query (e.g. AVG)
    double getAverage(const string& sql) {
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        double val = 0.0;
        if (sqlite3_step(stmt) == SQLITE_ROW) val = sqlite3_column_double(stmt, 0);
        sqlite3_finalize(stmt);
        return val;
    }

    // Recalculate weighted CGPA for one student using their non-deleted grades
    // Formula: CGPA = SUM((marks/10) * credits) / SUM(credits),  capped at 10.0
    void recalcCGPA(int studentId) {
        sqlite3_stmt* stmt;
        const char* sql =
            "UPDATE Students SET cgpa = COALESCE(("
            "  SELECT MIN(10.0, SUM((marks/10.0) * credits) / SUM(credits)) "
            "  FROM Grades WHERE student_id=? AND is_deleted=0"
            "), 0.0) WHERE id=?;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int(stmt,1,studentId);
        sqlite3_bind_int(stmt,2,studentId);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }

    // Recalculate CGPA for every non-deleted student
    void recalcAllCGPAs() {
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db,
            "SELECT id FROM Students WHERE is_deleted=0;",
            -1, &stmt, nullptr);
        vector<int> ids;
        while (sqlite3_step(stmt) == SQLITE_ROW) ids.push_back(sqlite3_column_int(stmt, 0));
        sqlite3_finalize(stmt);
        for (int id : ids) recalcCGPA(id);
    }

    // Safely escape a raw C string for JSON output
    string jsonEscape(const char* raw) {
        if (!raw) return "";
        string out;
        for (const char* p = raw; *p; ++p) {
            if      (*p == '"')  out += "\\\"";
            else if (*p == '\\') out += "\\\\";
            else if (*p == '\n') out += "\\n";
            else if (*p == '\r') out += "\\r";
            else                 out += *p;
        }
        return out;
    }

    // Execute a SELECT and serialize all rows to a JSON array.
    // Type-aware: handles INTEGER, REAL, TEXT, NULL automatically.
    string toJSONArray(const string& sql) {
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
            cerr << "[SQL ERROR] " << sqlite3_errmsg(db) << "\nSQL: " << sql << "\n";
            return "[]";
        }
        int colCount = sqlite3_column_count(stmt);
        string result = "[";
        bool firstRow = true;

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            if (!firstRow) result += ",";
            firstRow = false;
            result += "{";
            for (int i = 0; i < colCount; i++) {
                if (i > 0) result += ",";
                result += "\"";
                result += sqlite3_column_name(stmt, i);
                result += "\":";
                int colType = sqlite3_column_type(stmt, i);
                if (colType == SQLITE_NULL) {
                    result += "null";
                } else if (colType == SQLITE_INTEGER) {
                    result += to_string(sqlite3_column_int(stmt, i));
                } else if (colType == SQLITE_FLOAT) {
                    ostringstream oss; oss << fixed; oss.precision(2);
                    oss << sqlite3_column_double(stmt, i);
                    result += oss.str();
                } else {
                    result += "\"";
                    result += jsonEscape((const char*)sqlite3_column_text(stmt, i));
                    result += "\"";
                }
            }
            result += "}";
        }
        sqlite3_finalize(stmt);
        return result + "]";
    }

    string okJSON(const string& msg) {
        return "{\"success\":true,\"message\":\"" + msg + "\"}";
    }

    string errJSON(const string& msg) {
        return "{\"success\":false,\"error\":\"" + msg + "\"}";
    }
};

#endif
