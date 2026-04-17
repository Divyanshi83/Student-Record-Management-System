/*
 * ============================================================
 *  server.h  —  Simple HTTP Server + API Router for SRMS
 *
 *  Uses WinSock2 (built into Windows — no install needed).
 *  Handles:
 *    GET  — serve web files (index.html, style.css, app.js)
 *    GET  — /api/* endpoints (return JSON)
 *    POST — /api/* endpoints (parse JSON body, call DB)
 *    PUT  — /api/students/:id
 *    DELETE — /api/* endpoints
 *    OPTIONS — CORS preflight (needed by browser for PUT/DELETE)
 * ============================================================
 */
#ifndef SERVER_H
#define SERVER_H

// Must define version BEFORE including winsock2.h
#define _WIN32_WINNT 0x0601
#define WIN32_LEAN_AND_MEAN

#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")  // Link with WinSock library

#include "database.h"
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
using namespace std;

// ============================================================
//  Helper: Parse a JSON string value by key
//  Works for flat JSON: {"key":"value","key2":123}
// ============================================================
static string jsonGet(const string& json, const string& key) {
    // Search for "key":
    string search = "\"" + key + "\"";
    size_t pos = json.find(search);
    if (pos == string::npos) return "";

    // Skip to the colon
    pos = json.find(':', pos + search.size());
    if (pos == string::npos) return "";
    pos++;

    // Skip whitespace
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) pos++;
    if (pos >= json.size()) return "";

    if (json[pos] == '"') {
        // String value — read until closing quote
        pos++;  // skip opening "
        string val;
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos] == '\\' && pos + 1 < json.size()) {
                pos++;   // handle escaped characters like \"
                val += json[pos];
            } else {
                val += json[pos];
            }
            pos++;
        }
        return val;
    } else {
        // Number or boolean — read until , or } or whitespace
        size_t end = pos;
        while (end < json.size() && json[end] != ',' && json[end] != '}' && json[end] != ']')
            end++;
        string val = json.substr(pos, end - pos);
        // Trim trailing whitespace
        while (!val.empty() && (val.back() == ' ' || val.back() == '\r' || val.back() == '\n'))
            val.pop_back();
        return val;
    }
}

// ============================================================
//  Helper: URL-decode a string (%20 → space, %2F → /)
// ============================================================
static string urlDecode(const string& s) {
    string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int hex = 0;
            sscanf(s.substr(i + 1, 2).c_str(), "%x", &hex);
            out += (char)hex;
            i += 2;
        } else if (s[i] == '+') {
            out += ' ';
        } else {
            out += s[i];
        }
    }
    return out;
}

// ============================================================
//  Helper: Split a URL path into segments
//  "/api/students/1001" → {"api", "students", "1001"}
// ============================================================
static vector<string> splitPath(const string& fullPath) {
    // Remove query string (?key=value)
    string path = fullPath;
    size_t q = path.find('?');
    if (q != string::npos) path = path.substr(0, q);

    vector<string> parts;
    istringstream ss(path);
    string token;
    while (getline(ss, token, '/'))
        if (!token.empty()) parts.push_back(urlDecode(token));
    return parts;
}

// ============================================================
//  Helper: Get a query parameter from URL
//  "/api/grades?student_id=1001" + key="student_id" → "1001"
// ============================================================
static string getQueryParam(const string& fullPath, const string& key) {
    size_t q = fullPath.find('?');
    if (q == string::npos) return "";
    string query = fullPath.substr(q + 1);
    string search = key + "=";
    size_t pos = query.find(search);
    if (pos == string::npos) return "";
    pos += search.size();
    size_t end = query.find('&', pos);
    string val = (end == string::npos) ? query.substr(pos) : query.substr(pos, end - pos);
    return urlDecode(val);
}

// ============================================================
//  Helper: Read a file from disk into a string
// ============================================================
static string readFile(const string& filepath) {
    ifstream file(filepath, ios::binary);
    if (!file.is_open()) return "";
    ostringstream oss;
    oss << file.rdbuf();
    return oss.str();
}

// ============================================================
//  Helper: Build a complete HTTP response
// ============================================================
static string makeResponse(int code, const string& contentType, const string& body) {
    string status;
    if      (code == 200) status = "200 OK";
    else if (code == 201) status = "201 Created";
    else if (code == 400) status = "400 Bad Request";
    else if (code == 404) status = "404 Not Found";
    else                  status = "500 Internal Server Error";

    string resp  = "HTTP/1.1 " + status + "\r\n";
    resp += "Content-Type: " + contentType + "\r\n";
    // CORS headers — allow fetch() from the browser
    resp += "Access-Control-Allow-Origin: *\r\n";
    resp += "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
    resp += "Access-Control-Allow-Headers: Content-Type\r\n";
    resp += "Content-Length: " + to_string(body.size()) + "\r\n";
    resp += "Connection: close\r\n";
    resp += "\r\n";
    resp += body;
    return resp;
}

// Shortcut for JSON responses
static string jsonResp(const string& json, int code = 200) {
    return makeResponse(code, "application/json", json);
}

// Serve a file from disk
static string fileResp(const string& path, const string& mimeType) {
    string content = readFile(path);
    if (content.empty())
        return makeResponse(404, "text/plain", "File not found: " + path);
    return makeResponse(200, mimeType, content);
}

// ============================================================
//  HttpServer class
// ============================================================
class HttpServer {
private:
    Database& db;
    int       port;

public:
    HttpServer(Database& database, int port = 8080)
        : db(database), port(port) {}

    // ---- Start the server (runs forever — press Ctrl+C to stop) ----
    void start() {
        // Step 1: Initialize WinSock2
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            cerr << "[ERROR] WSAStartup failed\n";
            return;
        }

        // Step 2: Create a TCP socket
        SOCKET serverSock = socket(AF_INET, SOCK_STREAM, 0);
        if (serverSock == INVALID_SOCKET) {
            cerr << "[ERROR] Cannot create socket\n";
            WSACleanup();
            return;
        }

        // Allow port reuse (helpful when restarting quickly)
        int opt = 1;
        setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

        // Step 3: Bind socket to port
        sockaddr_in addr;
        addr.sin_family      = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;   // listen on all network interfaces
        addr.sin_port        = htons((u_short)port);

        if (bind(serverSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            cerr << "[ERROR] Cannot bind to port " << port
                 << ". Is another program using it?\n";
            closesocket(serverSock);
            WSACleanup();
            return;
        }

        // Step 4: Start listening (queue up to 10 connections)
        listen(serverSock, 10);
        cout << "\n  [SERVER] Listening at http://localhost:" << port << "\n";
        cout << "  [SERVER] Press Ctrl+C to stop.\n\n";

        // Step 5: Accept and handle clients in a loop
        while (true) {
            SOCKET clientSock = accept(serverSock, nullptr, nullptr);
            if (clientSock == INVALID_SOCKET) continue;
            handleClient(clientSock);
            closesocket(clientSock);
        }

        closesocket(serverSock);
        WSACleanup();
    }

private:

    // ---- Handle one client connection ----
    void handleClient(SOCKET clientSock) {
        // Read the HTTP request from the socket (max 65535 bytes)
        char buffer[65536];
        int received = recv(clientSock, buffer, sizeof(buffer) - 1, 0);
        if (received <= 0) return;
        buffer[received] = '\0';
        string request(buffer, received);

        // Parse the first line: "GET /path HTTP/1.1"
        string method, fullPath;
        {
            istringstream ss(request);
            ss >> method >> fullPath;
        }

        // Handle CORS preflight (browser sends OPTIONS before POST/PUT/DELETE)
        if (method == "OPTIONS") {
            string resp = makeResponse(200, "text/plain", "");
            send(clientSock, resp.c_str(), (int)resp.size(), 0);
            return;
        }

        // Extract request body (everything after the blank line "\r\n\r\n")
        string body;
        size_t headerEnd = request.find("\r\n\r\n");
        if (headerEnd != string::npos)
            body = request.substr(headerEnd + 4);

        // Route the request and get the response
        string response = route(method, fullPath, body);

        // Send the response back to the browser
        send(clientSock, response.c_str(), (int)response.size(), 0);
    }

    // ---- Main Router: decides what to return based on method + path ----
    string route(const string& method, const string& fullPath, const string& body) {
        vector<string> parts = splitPath(fullPath);

        // ---- Serve static web files ----
        if (method == "GET") {
            if (parts.empty() || parts[0] == "index.html")
                return fileResp("web/index.html", "text/html; charset=utf-8");
            if (parts[0] == "style.css")
                return fileResp("web/style.css", "text/css");
            if (parts[0] == "app.js")
                return fileResp("web/app.js", "application/javascript");
            if (parts[0] == "favicon.ico")
                return makeResponse(204, "text/plain", "");   // No favicon needed
        }

        // ---- All API routes start with /api ----
        if (parts.empty() || parts[0] != "api")
            return makeResponse(404, "text/plain", "Not Found");

        // ---- /api/students ----
        if (parts.size() == 2 && parts[1] == "students") {
            if (method == "GET")  return jsonResp(db.getStudentsJSON());
            if (method == "POST") return handleAddStudent(body);
        }

        // ---- /api/students/:id ----
        if (parts.size() == 3 && parts[1] == "students") {
            try {
                int id = stoi(parts[2]);
                if (method == "PUT")    return handleUpdateStudent(id, body);
                if (method == "DELETE") return jsonResp(db.deleteStudent(id));
            } catch (...) { return jsonResp(R"({"success":false,"error":"Invalid ID"})"); }
        }

        // ---- /api/courses ----
        if (parts.size() == 2 && parts[1] == "courses") {
            if (method == "GET")  return jsonResp(db.getCoursesJSON());
            if (method == "POST") return handleAddCourse(body);
        }

        // ---- /api/courses/:code ----
        if (parts.size() == 3 && parts[1] == "courses") {
            if (method == "PUT")    return handleUpdateCourse(parts[2], body);
            if (method == "DELETE") return jsonResp(db.deleteCourse(parts[2]));
        }

        // ---- /api/grades ----
        if (parts.size() == 2 && parts[1] == "grades") {
            if (method == "GET") {
                string sid = getQueryParam(fullPath, "student_id");
                int id = sid.empty() ? -1 : stoi(sid);
                return jsonResp(db.getGradesJSON(id));
            }
            if (method == "POST") return handleAddGrade(body);
        }

        // ---- /api/grades/:studentId/:subject ----
        if (parts.size() == 4 && parts[1] == "grades") {
            if (method == "DELETE") {
                try {
                    int sid = stoi(parts[2]);
                    return jsonResp(db.deleteGrade(sid, parts[3]));
                } catch (...) {}
            }
        }

        // ---- /api/enrollments ----
        if (parts.size() == 2 && parts[1] == "enrollments") {
            if (method == "GET")  return jsonResp(db.getEnrollmentsJSON());
            if (method == "POST") return handleAddEnrollment(body);
        }

        // ---- /api/enrollments/:studentId/:courseCode ----
        if (parts.size() == 4 && parts[1] == "enrollments") {
            if (method == "DELETE") {
                try {
                    int sid = stoi(parts[2]);
                    return jsonResp(db.deleteEnrollment(sid, parts[3]));
                } catch (...) {}
            }
        }

        // ---- /api/reports/:type ----
        if (parts.size() == 3 && parts[1] == "reports" && method == "GET") {
            const string& rtype = parts[2];
            if (rtype == "summary")     return jsonResp(db.getSummaryJSON());
            if (rtype == "top")         return jsonResp(db.getTopStudentsJSON());
            if (rtype == "rank")        return jsonResp(db.getRankListJSON());
            if (rtype == "atrisk")      return jsonResp(db.getAtRiskJSON());
            if (rtype == "course-avg")  return jsonResp(db.getCourseAvgJSON());
            if (rtype == "subject-avg") return jsonResp(db.getSubjectAvgJSON());
        }

        return jsonResp(R"({"error":"Route not found"})", 404);
    }

    // ---- Parse body and add a student ----
    string handleAddStudent(const string& body) {
        try {
            string sid     = jsonGet(body, "id");
            string name    = jsonGet(body, "name");
            string course  = jsonGet(body, "course");
            string sem     = jsonGet(body, "semester");
            string cgpa    = jsonGet(body, "cgpa");
            string email   = jsonGet(body, "email");
            string phone   = jsonGet(body, "phone");

            if (sid.empty() || name.empty() || course.empty() || sem.empty())
                return jsonResp(R"({"success":false,"error":"ID, name, course, semester are required"})");

            return jsonResp(db.addStudent(
                stoi(sid), name, course, stoi(sem),
                cgpa.empty() ? 0.0f : stof(cgpa),
                email, phone
            ));
        } catch (...) {
            return jsonResp(R"({"success":false,"error":"Invalid input data"})");
        }
    }

    // ---- Parse body and update a student ----
    string handleUpdateStudent(int id, const string& body) {
        try {
            string name   = jsonGet(body, "name");
            string course = jsonGet(body, "course");
            string sem    = jsonGet(body, "semester");
            string cgpa   = jsonGet(body, "cgpa");
            string email  = jsonGet(body, "email");
            string phone  = jsonGet(body, "phone");

            if (name.empty() || course.empty() || sem.empty())
                return jsonResp(R"({"success":false,"error":"Name, course, semester required"})");

            return jsonResp(db.updateStudent(
                id, name, course, stoi(sem),
                cgpa.empty() ? 0.0f : stof(cgpa),
                email, phone
            ));
        } catch (...) {
            return jsonResp(R"({"success":false,"error":"Invalid input data"})");
        }
    }

    // ---- Parse body and add a course ----
    string handleAddCourse(const string& body) {
        try {
            string code     = jsonGet(body, "code");
            string name     = jsonGet(body, "name");
            string credits  = jsonGet(body, "credits");
            string semester = jsonGet(body, "semester");

            if (code.empty() || name.empty())
                return jsonResp(R"({"success":false,"error":"Code and name are required"})");

            return jsonResp(db.addCourse(
                code, name,
                credits.empty() ? 4 : stoi(credits),
                semester
            ));
        } catch (...) {
            return jsonResp(R"({"success":false,"error":"Invalid input data"})");
        }
    }

    // ---- Parse body and update an existing course ----
    string handleUpdateCourse(const string& code, const string& body) {
        try {
            string name     = jsonGet(body, "name");
            string credits  = jsonGet(body, "credits");
            string semester = jsonGet(body, "semester");

            if (name.empty())
                return jsonResp(R"({"success":false,"error":"Course name is required"})");

            return jsonResp(db.updateCourse(
                code, name,
                credits.empty() ? 4 : stoi(credits),
                semester
            ));
        } catch (...) {
            return jsonResp(R"({"success":false,"error":"Invalid input data"})");
        }
    }

    // ---- Parse body and add a grade ----
    string handleAddGrade(const string& body) {
        try {
            string sid     = jsonGet(body, "student_id");
            string subject = jsonGet(body, "subject");
            string marks   = jsonGet(body, "marks");
            string credits = jsonGet(body, "credits");

            if (sid.empty() || subject.empty() || marks.empty())
                return jsonResp(R"({"success":false,"error":"student_id, subject, marks required"})");

            float m = stof(marks);
            if (m < 0 || m > 100)
                return jsonResp(R"({"success":false,"error":"Marks must be between 0 and 100"})");

            return jsonResp(db.addGrade(
                stoi(sid), subject, m,
                credits.empty() ? 4 : stoi(credits)
            ));
        } catch (...) {
            return jsonResp(R"({"success":false,"error":"Invalid input data"})");
        }
    }

    // ---- Parse body and add an enrollment ----
    string handleAddEnrollment(const string& body) {
        try {
            string sid    = jsonGet(body, "student_id");
            string code   = jsonGet(body, "course_code");
            string status = jsonGet(body, "status");

            if (sid.empty() || code.empty())
                return jsonResp(R"({"success":false,"error":"student_id and course_code required"})");

            return jsonResp(db.addEnrollment(
                stoi(sid), code,
                status.empty() ? "Active" : status
            ));
        } catch (...) {
            return jsonResp(R"({"success":false,"error":"Invalid input data"})");
        }
    }
};

#endif
