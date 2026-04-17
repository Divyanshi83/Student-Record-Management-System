/*
 * ============================================================
 *  student.h  —  Data Structures for SRMS
 *
 *  Defines the 4 entities that match the database tables:
 *    Students, Courses, Grades, Enrollment
 *
 *  Note: In this project, data is stored in SQLite3 (see database.h).
 *  These structs are used for documentation and can be extended.
 * ============================================================
 */
#ifndef STUDENT_H
#define STUDENT_H

#include <string>
#include <vector>
using namespace std;

/*
 * Matches the Students table:
 *   id  INTEGER PRIMARY KEY
 *   name, course  TEXT
 *   semester  INTEGER
 *   cgpa  REAL  (auto-calculated from Grades)
 *   email, phone  TEXT
 */
struct Student {
    int    id;
    string name;
    string course;
    int    semester;
    float  cgpa;        // calculated from weighted grade average
    string email;
    string phone;

    Student() : id(0), semester(0), cgpa(0.0f) {}
};

/*
 * Matches the Courses table:
 *   code   TEXT PRIMARY KEY  (e.g. "CS301")
 *   name   TEXT
 *   credits INTEGER
 *   semester TEXT            (e.g. "Sem-4")
 */
struct Course {
    string code;
    string name;
    int    credits;
    string semester;

    Course() : credits(0) {}
};

/*
 * Matches the Grades table:
 *   student_id  INTEGER  FOREIGN KEY → Students.id
 *   subject     TEXT
 *   marks       REAL     (0 to 100)
 *   credits     INTEGER
 *
 *   PRIMARY KEY (student_id, subject)  — one record per subject per student
 */
struct Grade {
    int    studentId;
    string subject;
    float  marks;       // out of 100
    int    credits;

    Grade() : studentId(0), marks(0.0f), credits(4) {}

    // Convert marks to letter grade
    static string calcGrade(float marks) {
        if (marks >= 90) return "A+";
        if (marks >= 80) return "A";
        if (marks >= 70) return "B";
        if (marks >= 60) return "C";
        if (marks >= 50) return "D";
        return "F";
    }

    // Convert marks to 10-point grade points
    static float calcGradePoints(float marks) {
        if (marks >= 90) return 10.0f;
        if (marks >= 80) return 9.0f;
        if (marks >= 70) return 8.0f;
        if (marks >= 60) return 7.0f;
        if (marks >= 50) return 6.0f;
        return 0.0f;
    }
};

/*
 * Matches the Enrollment table:
 *   student_id   INTEGER  FOREIGN KEY → Students.id
 *   course_code  TEXT     FOREIGN KEY → Courses.code
 *   enroll_date  TEXT     (auto-set by SQLite to current date)
 *   status       TEXT     ("Active" | "Completed" | "Dropped")
 *
 *   PRIMARY KEY (student_id, course_code)  — no duplicate enrollments
 *   This is the junction/bridge table for the M:N relationship
 *   between Students and Courses.
 */
struct Enrollment {
    int    studentId;
    string courseCode;
    string enrollDate;
    string status;      // "Active", "Completed", "Dropped"

    Enrollment() : studentId(0), status("Active") {}
};

#endif
