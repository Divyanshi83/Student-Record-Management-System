/*
 * ============================================================
 *  main.cpp  —  Entry Point for SRMS
 *  Student Record Management System
 *  B.Tech CSE | 4th Semester | MLSU Udaipur
 *  Developed by: Divyanshi Rathore
 *
 *  How it works:
 *    1. Creates the data/ directory for the database file
 *    2. Opens SQLite3 database (data/srms.db)
 *    3. Creates 4 normalized tables (Students, Courses, Enrollment, Grades)
 *    4. Loads sample data if DB is empty
 *    5. Opens browser at http://localhost:8080
 *    6. Starts HTTP server (runs until Ctrl+C)
 *
 *  Compile command (Windows with MinGW):
 *    g++ -std=c++17 -O2 -o srms.exe main.cpp sqlite3/sqlite3.c -lws2_32
 * ============================================================
 */

#include "src/server.h"   // Includes database.h and student.h
#include <iostream>
#include <cstdlib>        // for system()
using namespace std;

int main() {
    cout << "\n";
    cout << "============================================================\n";
    cout << "   STUDENT RECORD MANAGEMENT SYSTEM (SRMS)\n";
    cout << "   B.Tech CSE | 4th Semester | MLSU Udaipur\n";
    cout << "   SQLite3 + HTTP Server + Web Interface\n";
    cout << "============================================================\n\n";

    // Step 1: Create data/ directory (where the .db file lives)
    //         "if not exist" avoids error if it already exists
    system("if not exist data mkdir data");

    // Step 2: Open the SQLite3 database
    cout << "  [1/3] Opening database: data/srms.db\n";
    Database db("data/srms.db");

    // Step 3: Create tables and seed sample data
    cout << "  [2/3] Setting up database tables...\n";
    db.initialize();
    db.seedData();

    // Step 4: Open the browser
    //         system("start URL") opens the default browser on Windows
    cout << "  [3/3] Opening http://localhost:8080 in browser...\n\n";
    system("start http://localhost:8080");

    // Step 5: Start the HTTP server (this blocks until Ctrl+C)
    HttpServer server(db, 8080);
    server.start();

    return 0;
}
