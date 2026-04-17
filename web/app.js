/* ============================================================
   SRMS — app.js
   Frontend JavaScript: uses fetch() to call the C++ HTTP API
   ============================================================ */

/* ===== Utility Helpers ===== */

function showToast(msg, type = 'success') {
    const t = document.getElementById('toast');
    t.textContent = msg;
    t.className = `toast ${type} show`;
    setTimeout(() => { t.className = 'toast'; }, 3200);
}

function openModal(id)  { document.getElementById(id).classList.add('open'); }
function closeModal(id) { document.getElementById(id).classList.remove('open'); }

// Close modal when clicking the dark overlay background
document.addEventListener('click', (e) => {
    if (e.target.classList.contains('modal-overlay')) {
        e.target.classList.remove('open');
    }
});

/* ============================================================
   Custom Confirm Dialog
   window.confirm() is often silently blocked by modern browsers
   (returns false without showing any dialog), which makes delete
   buttons appear broken. This custom modal is never blocked.
   ============================================================ */
let _confirmCallback = null;

function showConfirm(message, onYes, yesLabel = 'Yes, Remove') {
    document.getElementById('confirm-message').textContent = message;
    document.getElementById('confirm-yes-btn').textContent = yesLabel;
    _confirmCallback = onYes;
    openModal('confirm-modal');
}

function confirmOK() {
    closeModal('confirm-modal');
    if (_confirmCallback) {
        const fn = _confirmCallback;
        _confirmCallback = null;
        fn();
    }
}

function confirmCancel() {
    closeModal('confirm-modal');
    _confirmCallback = null;
}

// Switch tabs and load the relevant data
function showTab(tabName, element) {
    document.querySelectorAll('.tab-content').forEach(el => el.classList.remove('active'));
    document.querySelectorAll('.tab-btn').forEach(el => el.classList.remove('active'));
    document.getElementById('tab-' + tabName).classList.add('active');
    element.classList.add('active');

    if (tabName === 'dashboard')   loadDashboard();
    if (tabName === 'students')    loadStudents();
    if (tabName === 'courses')     loadCourses();
    if (tabName === 'grades')      loadGrades();
    if (tabName === 'enrollments') loadEnrollments();
    if (tabName === 'reports')     showReport('rank', document.getElementById('rbtn-rank'));
}

// Marks (0-100) → letter grade
function marksToGrade(marks) {
    if (marks >= 90) return 'A+';
    if (marks >= 80) return 'A';
    if (marks >= 70) return 'B';
    if (marks >= 60) return 'C';
    if (marks >= 50) return 'D';
    return 'F';
}

// Marks → grade points (10-pt scale)
function marksToGradePoints(marks) {
    if (marks >= 90) return 10;
    if (marks >= 80) return 9;
    if (marks >= 70) return 8;
    if (marks >= 60) return 7;
    if (marks >= 50) return 6;
    return 0;
}

function cgpaBadge(cgpa) {
    const v = parseFloat(cgpa);
    const cls = v >= 7 ? 'cgpa-high' : v >= 5 ? 'cgpa-mid' : 'cgpa-low';
    return `<span class="cgpa-badge ${cls}">${v.toFixed(2)}</span>`;
}

function gradeBadge(marks) {
    const g = marksToGrade(marks);
    const extra = g === 'F' ? ' grade-F' : '';
    return `<span class="grade-letter${extra}">${g}</span>`;
}

function statusBadge(status) {
    const cls = status === 'Active' ? 'status-active'
              : status === 'Completed' ? 'status-completed' : 'status-dropped';
    return `<span class="status-badge ${cls}">${status}</span>`;
}

// Escape single quotes for inline onclick attributes
function esc(s) { return String(s).replace(/'/g, "\\'"); }

/* ============================================================
   Browser fallback API
   Vercel can serve this static frontend, but it cannot run the
   Windows C++ WinSock server. If /api is unavailable, keep the
   deployed app usable with localStorage-backed demo data.
   ============================================================ */

const SRMS_DEMO_KEY = 'srms-browser-demo-v1';
let usingBrowserDemo = false;

function createDemoState() {
    const students = [
        { id: 1001, name: 'Divyanshi Rathore', course: 'B.Tech CSE', semester: 4, cgpa: 0, email: 'divyanshi@email.com', phone: '9876543210' },
        { id: 1002, name: 'Ananya Sharma', course: 'B.Tech CSE', semester: 4, cgpa: 0, email: 'ananya@email.com', phone: '9876543211' },
        { id: 1003, name: 'Rohit Verma', course: 'B.Tech ECE', semester: 3, cgpa: 0, email: 'rohit@email.com', phone: '9876543212' },
        { id: 1004, name: 'Priya Meena', course: 'B.Tech CSE', semester: 2, cgpa: 0, email: 'priya@email.com', phone: '9876543213' },
        { id: 1005, name: 'Vikram Singh', course: 'B.Tech ME', semester: 4, cgpa: 0, email: 'vikram@email.com', phone: '9876543214' },
        { id: 1006, name: 'Sneha Gupta', course: 'B.Tech CSE', semester: 6, cgpa: 0, email: 'sneha@email.com', phone: '9876543215' }
    ];

    const courses = [
        { code: 'CS101', name: 'Problem Solving in C', credits: 4, semester: 'Sem-1' },
        { code: 'CS201', name: 'Data Structures & Algorithms', credits: 4, semester: 'Sem-3' },
        { code: 'CS301', name: 'Database Management System', credits: 4, semester: 'Sem-4' },
        { code: 'CS302', name: 'Operating Systems', credits: 4, semester: 'Sem-4' },
        { code: 'CS303', name: 'Computer Networks', credits: 3, semester: 'Sem-5' },
        { code: 'MA201', name: 'Engineering Mathematics II', credits: 4, semester: 'Sem-3' }
    ];

    const grades = [
        { student_id: 1001, subject: 'Data Structures', marks: 88, credits: 4 },
        { student_id: 1001, subject: 'DBMS', marks: 92, credits: 4 },
        { student_id: 1001, subject: 'Operating Systems', marks: 85, credits: 4 },
        { student_id: 1001, subject: 'Computer Networks', marks: 79, credits: 3 },
        { student_id: 1001, subject: 'Problem Solving C', marks: 91, credits: 4 },
        { student_id: 1001, subject: 'Engg. Maths II', marks: 74, credits: 4 },
        { student_id: 1002, subject: 'Data Structures', marks: 76, credits: 4 },
        { student_id: 1002, subject: 'DBMS', marks: 80, credits: 4 },
        { student_id: 1002, subject: 'Operating Systems', marks: 70, credits: 4 },
        { student_id: 1002, subject: 'Problem Solving C', marks: 83, credits: 4 },
        { student_id: 1002, subject: 'Engg. Maths II', marks: 67, credits: 4 },
        { student_id: 1003, subject: 'Operating Systems', marks: 62, credits: 4 },
        { student_id: 1003, subject: 'Computer Networks', marks: 58, credits: 3 },
        { student_id: 1003, subject: 'Engg. Maths II', marks: 55, credits: 4 },
        { student_id: 1004, subject: 'Data Structures', marks: 95, credits: 4 },
        { student_id: 1004, subject: 'DBMS', marks: 89, credits: 4 },
        { student_id: 1004, subject: 'Problem Solving C', marks: 97, credits: 4 },
        { student_id: 1004, subject: 'Computer Networks', marks: 88, credits: 3 },
        { student_id: 1005, subject: 'Engg. Maths II', marks: 44, credits: 4 },
        { student_id: 1005, subject: 'Problem Solving C', marks: 52, credits: 4 },
        { student_id: 1006, subject: 'Data Structures', marks: 82, credits: 4 },
        { student_id: 1006, subject: 'DBMS', marks: 77, credits: 4 },
        { student_id: 1006, subject: 'Computer Networks', marks: 73, credits: 3 }
    ];

    const enrollments = [
        { student_id: 1001, course_code: 'CS301', enroll_date: '2024-08-01', status: 'Active' },
        { student_id: 1001, course_code: 'CS302', enroll_date: '2024-08-01', status: 'Active' },
        { student_id: 1002, course_code: 'CS301', enroll_date: '2024-08-01', status: 'Active' },
        { student_id: 1003, course_code: 'CS302', enroll_date: '2024-08-01', status: 'Completed' },
        { student_id: 1004, course_code: 'CS201', enroll_date: '2024-08-01', status: 'Active' },
        { student_id: 1005, course_code: 'MA201', enroll_date: '2024-08-01', status: 'Active' }
    ];

    const state = { students, courses, grades, enrollments };
    recalcDemoCGPAs(state);
    return state;
}

function loadDemoState() {
    try {
        const saved = localStorage.getItem(SRMS_DEMO_KEY);
        if (saved) return JSON.parse(saved);
    } catch (e) {}
    const state = createDemoState();
    saveDemoState(state);
    return state;
}

function saveDemoState(state) {
    localStorage.setItem(SRMS_DEMO_KEY, JSON.stringify(state));
}

function recalcDemoCGPAs(state) {
    state.students.forEach(s => {
        const grades = state.grades.filter(g => g.student_id == s.id);
        const totalCredits = grades.reduce((sum, g) => sum + (parseInt(g.credits) || 4), 0);
        if (!totalCredits) {
            s.cgpa = 0;
            return;
        }
        const weighted = grades.reduce((sum, g) => {
            return sum + ((parseFloat(g.marks) / 10) * (parseInt(g.credits) || 4));
        }, 0);
        s.cgpa = Math.min(10, weighted / totalCredits);
    });
}

function withStudentNames(state, grades) {
    return grades.map(g => {
        const student = state.students.find(s => s.id == g.student_id) || {};
        return { ...g, student_name: student.name || '' };
    }).sort((a, b) => (a.student_name + a.subject).localeCompare(b.student_name + b.subject));
}

function withEnrollmentNames(state) {
    return state.enrollments.map(e => {
        const student = state.students.find(s => s.id == e.student_id) || {};
        const course = state.courses.find(c => c.code === e.course_code) || {};
        return {
            ...e,
            student_name: student.name || '',
            course_name: course.name || '',
            credits: course.credits || 0
        };
    }).sort((a, b) => a.student_name.localeCompare(b.student_name));
}

function average(values) {
    return values.length ? values.reduce((sum, v) => sum + parseFloat(v || 0), 0) / values.length : 0;
}

function demoResponse(success, message) {
    return success ? { success: true, message } : { success: false, error: message };
}

async function localApi(method, rawUrl, data) {
    usingBrowserDemo = true;
    const state = loadDemoState();
    const url = new URL(rawUrl, window.location.origin);
    const path = url.pathname;
    const parts = path.split('/').filter(Boolean).map(decodeURIComponent);
    let result;

    if (method === 'GET' && path === '/api/students') {
        result = [...state.students].sort((a, b) => a.name.localeCompare(b.name));
    } else if (method === 'POST' && path === '/api/students') {
        if (state.students.some(s => s.id == data.id)) return demoResponse(false, 'Student ID already exists');
        state.students.push({ ...data, cgpa: parseFloat(data.cgpa || 0) });
        result = demoResponse(true, 'Student added successfully');
    } else if (parts[0] === 'api' && parts[1] === 'students' && parts[2]) {
        const id = parseInt(parts[2]);
        const index = state.students.findIndex(s => s.id == id);
        if (index === -1) return demoResponse(false, 'Student not found');
        if (method === 'PUT') {
            state.students[index] = { ...state.students[index], ...data, id };
            result = demoResponse(true, 'Student updated');
        } else if (method === 'DELETE') {
            state.students.splice(index, 1);
            state.grades = state.grades.filter(g => g.student_id != id);
            state.enrollments = state.enrollments.filter(e => e.student_id != id);
            result = demoResponse(true, 'Student removed successfully');
        }
    } else if (method === 'GET' && path === '/api/courses') {
        result = [...state.courses].sort((a, b) => a.code.localeCompare(b.code));
    } else if (method === 'POST' && path === '/api/courses') {
        if (state.courses.some(c => c.code === data.code)) return demoResponse(false, 'Course code already exists');
        state.courses.push({ ...data, credits: parseInt(data.credits || 4) });
        result = demoResponse(true, 'Course added');
    } else if (parts[0] === 'api' && parts[1] === 'courses' && parts[2]) {
        const code = parts[2];
        const index = state.courses.findIndex(c => c.code === code);
        if (index === -1) return demoResponse(false, 'Course not found');
        if (method === 'PUT') {
            state.courses[index] = { ...state.courses[index], ...data, code };
            result = demoResponse(true, 'Course updated successfully');
        } else if (method === 'DELETE') {
            state.courses.splice(index, 1);
            state.enrollments = state.enrollments.filter(e => e.course_code !== code);
            result = demoResponse(true, 'Course removed successfully');
        }
    } else if (method === 'GET' && path === '/api/grades') {
        const studentId = url.searchParams.get('student_id');
        const grades = studentId ? state.grades.filter(g => g.student_id == studentId) : state.grades;
        result = withStudentNames(state, grades);
    } else if (method === 'POST' && path === '/api/grades') {
        if (!state.students.some(s => s.id == data.student_id)) return demoResponse(false, 'Student not found or was removed');
        const index = state.grades.findIndex(g => g.student_id == data.student_id && g.subject === data.subject);
        const grade = {
            student_id: parseInt(data.student_id),
            subject: data.subject,
            marks: parseFloat(data.marks),
            credits: parseInt(data.credits || 4)
        };
        if (index === -1) state.grades.push(grade);
        else state.grades[index] = grade;
        recalcDemoCGPAs(state);
        result = demoResponse(true, 'Grade saved. CGPA updated.');
    } else if (parts[0] === 'api' && parts[1] === 'grades' && parts[2] && parts[3] && method === 'DELETE') {
        const studentId = parseInt(parts[2]);
        const subject = parts[3];
        const before = state.grades.length;
        state.grades = state.grades.filter(g => !(g.student_id == studentId && g.subject === subject));
        recalcDemoCGPAs(state);
        result = before === state.grades.length ? demoResponse(false, 'Grade not found') : demoResponse(true, 'Grade removed. CGPA updated.');
    } else if (method === 'GET' && path === '/api/enrollments') {
        result = withEnrollmentNames(state);
    } else if (method === 'POST' && path === '/api/enrollments') {
        if (state.enrollments.some(e => e.student_id == data.student_id && e.course_code === data.course_code)) {
            return demoResponse(false, 'Already enrolled in this course');
        }
        if (!state.students.some(s => s.id == data.student_id) || !state.courses.some(c => c.code === data.course_code)) {
            return demoResponse(false, 'Student or course not found - check IDs and try again');
        }
        state.enrollments.push({
            student_id: parseInt(data.student_id),
            course_code: data.course_code,
            enroll_date: new Date().toISOString().slice(0, 10),
            status: data.status || 'Active'
        });
        result = demoResponse(true, 'Enrolled successfully');
    } else if (parts[0] === 'api' && parts[1] === 'enrollments' && parts[2] && parts[3] && method === 'DELETE') {
        const studentId = parseInt(parts[2]);
        const courseCode = parts[3];
        const before = state.enrollments.length;
        state.enrollments = state.enrollments.filter(e => !(e.student_id == studentId && e.course_code === courseCode));
        result = before === state.enrollments.length ? demoResponse(false, 'Enrollment not found') : demoResponse(true, 'Enrollment removed');
    } else if (method === 'GET' && path === '/api/reports/summary') {
        result = {
            total_students: state.students.length,
            total_courses: state.courses.length,
            total_grades: state.grades.length,
            avg_cgpa: average(state.students.map(s => s.cgpa)).toFixed(2)
        };
    } else if (method === 'GET' && path === '/api/reports/top') {
        result = [...state.students].sort((a, b) => b.cgpa - a.cgpa).slice(0, 5);
    } else if (method === 'GET' && path === '/api/reports/rank') {
        result = [...state.students]
            .sort((a, b) => b.cgpa - a.cgpa)
            .map(s => ({ ...s, rank: state.students.filter(other => other.cgpa > s.cgpa).length + 1 }));
    } else if (method === 'GET' && path === '/api/reports/atrisk') {
        result = state.students.filter(s => s.cgpa < 5).sort((a, b) => a.cgpa - b.cgpa);
    } else if (method === 'GET' && path === '/api/reports/course-avg') {
        const courses = [...new Set(state.students.map(s => s.course))];
        result = courses.map(course => {
            const list = state.students.filter(s => s.course === course);
            return { course, avg_cgpa: average(list.map(s => s.cgpa)).toFixed(2), total_students: list.length };
        }).sort((a, b) => b.avg_cgpa - a.avg_cgpa);
    } else if (method === 'GET' && path === '/api/reports/subject-avg') {
        const subjects = [...new Set(state.grades.map(g => g.subject))];
        result = subjects.map(subject => {
            const list = state.grades.filter(g => g.subject === subject);
            const marks = list.map(g => parseFloat(g.marks));
            return {
                subject,
                avg_marks: average(marks).toFixed(2),
                highest: Math.max(...marks).toFixed(2),
                lowest: Math.min(...marks).toFixed(2),
                total: list.length
            };
        }).sort((a, b) => b.avg_marks - a.avg_marks);
    }

    if (result === undefined) throw new Error('Demo route not found: ' + method + ' ' + path);
    saveDemoState(state);
    return result;
}

async function fetchJsonOrFallback(method, url, data) {
    try {
        const options = { method };
        if (data !== undefined) {
            options.headers = { 'Content-Type': 'application/json' };
            options.body = JSON.stringify(data);
        }
        const res = await fetch(url, options);
        const contentType = res.headers.get('content-type') || '';
        if (!res.ok || !contentType.includes('application/json')) {
            throw new Error('API unavailable');
        }
        return await res.json();
    } catch (e) {
        return localApi(method, url, data);
    }
}

/* ===== API Fetch Helpers ===== */

async function apiGet(url) {
    return fetchJsonOrFallback('GET', url);
}

async function apiPost(url, data) {
    return fetchJsonOrFallback('POST', url, data);
}

async function apiPut(url, data) {
    return fetchJsonOrFallback('PUT', url, data);
}

async function apiDelete(url) {
    return fetchJsonOrFallback('DELETE', url);
}

/* ============================================================
   DASHBOARD
   ============================================================ */

async function loadDashboard() {
    try {
        const stats = await apiGet('/api/reports/summary');
        document.getElementById('stat-students').textContent = stats.total_students ?? '0';
        document.getElementById('stat-courses').textContent  = stats.total_courses  ?? '0';
        document.getElementById('stat-grades').textContent   = stats.total_grades   ?? '0';
        document.getElementById('stat-cgpa').textContent     = parseFloat(stats.avg_cgpa || 0).toFixed(2);

        const top = await apiGet('/api/reports/top');
        let rows = '';
        top.forEach((s, i) => {
            const medal = i === 0 ? '🥇' : i === 1 ? '🥈' : i === 2 ? '🥉' : `${i+1}.`;
            rows += `<tr>
                <td><strong>${medal}</strong></td>
                <td><strong>${s.name}</strong></td>
                <td>${s.course}</td>
                <td>Sem ${s.semester}</td>
                <td>${cgpaBadge(s.cgpa)}</td>
            </tr>`;
        });

        document.getElementById('top-students-list').innerHTML = `
            <div class="table-wrapper"><table>
                <thead><tr>
                    <th>Rank</th><th>Student Name</th><th>Course</th><th>Semester</th><th>CGPA</th>
                </tr></thead>
                <tbody>${rows || '<tr><td colspan="5" class="empty-state">No students yet.</td></tr>'}</tbody>
            </table></div>`;

    } catch (e) {
        showToast('Error loading dashboard. Is the server running?', 'error');
    }
}

/* ============================================================
   STUDENTS
   ============================================================ */

let allStudents = [];

async function loadStudents() {
    try {
        allStudents = await apiGet('/api/students');
        renderStudentsTable(allStudents);
    } catch (e) {
        document.getElementById('students-table').innerHTML =
            '<p class="empty-state">Could not load students. Is the server running?</p>';
    }
}

function renderStudentsTable(list) {
    if (!list.length) {
        document.getElementById('students-table').innerHTML =
            '<p class="empty-state">No students found. Click "+ Add Student" to get started.</p>';
        return;
    }
    const rows = list.map(s => `<tr>
        <td><strong>${s.id}</strong></td>
        <td>${s.name}</td>
        <td>${s.course}</td>
        <td>Sem ${s.semester}</td>
        <td>${cgpaBadge(s.cgpa)}</td>
        <td>${s.email || '—'}</td>
        <td>${s.phone || '—'}</td>
        <td class="actions">
            <button class="btn-view"   onclick="showGradeCard(${s.id}, '${esc(s.name)}')">📋 Grades</button>
            <button class="btn-edit"   onclick="editStudent(${s.id})">Edit</button>
            <button class="btn-delete" onclick="deleteStudent(${s.id}, '${esc(s.name)}')">🗑 Remove</button>
        </td>
    </tr>`).join('');

    document.getElementById('students-table').innerHTML = `
        <div class="table-wrapper"><table>
            <thead><tr>
                <th>ID</th><th>Name</th><th>Course</th><th>Semester</th>
                <th>CGPA</th><th>Email</th><th>Phone</th><th>Actions</th>
            </tr></thead>
            <tbody>${rows}</tbody>
        </table></div>`;
}

function filterStudents() {
    const q = document.getElementById('student-search').value.toLowerCase();
    renderStudentsTable(allStudents.filter(s =>
        s.name.toLowerCase().includes(q) || s.course.toLowerCase().includes(q)
    ));
}

let editingStudentId = null;

function showAddStudentModal() {
    editingStudentId = null;
    document.getElementById('student-modal-title').textContent = 'Add New Student';
    document.getElementById('student-form').reset();
    document.getElementById('s-id').disabled = false;
    openModal('student-modal');
}

function editStudent(id) {
    const s = allStudents.find(x => x.id == id);
    if (!s) return;
    editingStudentId = id;
    document.getElementById('student-modal-title').textContent = `Edit Student — ${s.name}`;
    document.getElementById('s-id').value       = s.id;
    document.getElementById('s-id').disabled    = true;
    document.getElementById('s-name').value     = s.name;
    document.getElementById('s-course').value   = s.course;
    document.getElementById('s-semester').value = s.semester;
    document.getElementById('s-cgpa').value     = s.cgpa;
    document.getElementById('s-email').value    = s.email || '';
    document.getElementById('s-phone').value    = s.phone || '';
    openModal('student-modal');
}

async function saveStudent(e) {
    e.preventDefault();
    const data = {
        id:       parseInt(document.getElementById('s-id').value),
        name:     document.getElementById('s-name').value.trim(),
        course:   document.getElementById('s-course').value.trim(),
        semester: parseInt(document.getElementById('s-semester').value),
        cgpa:     parseFloat(document.getElementById('s-cgpa').value) || 0.0,
        email:    document.getElementById('s-email').value.trim(),
        phone:    document.getElementById('s-phone').value.trim()
    };

    try {
        const result = editingStudentId
            ? await apiPut('/api/students/' + editingStudentId, data)
            : await apiPost('/api/students', data);

        if (result.success) {
            showToast(result.message, 'success');
            closeModal('student-modal');
            loadStudents();
            loadDashboard();
        } else {
            showToast(result.error || 'Operation failed', 'error');
        }
    } catch (err) {
        showToast('Network error. Is the server running?', 'error');
    }
}

function deleteStudent(id, name) {
    showConfirm(
        `Remove student "${name}" (ID: ${id})? Their grades and enrollments will also be archived.`,
        async () => {
            try {
                const r = await apiDelete('/api/students/' + id);
                if (r.success) {
                    showToast('Student removed ✓', 'success');
                    loadStudents();
                    loadDashboard();
                } else {
                    showToast(r.error || 'Remove failed', 'error');
                }
            } catch (err) { showToast('Network error', 'error'); }
        }
    );
}

/* ============================================================
   GRADE CARD (popup for a single student)
   ============================================================ */

async function showGradeCard(id, name) {
    try {
        const grades = await apiGet('/api/grades?student_id=' + id);

        let weightedSum = 0, totalCredits = 0;
        grades.forEach(g => {
            const gp = marksToGradePoints(g.marks);
            weightedSum  += gp * (g.credits || 4);
            totalCredits += (g.credits || 4);
        });
        const cgpa = totalCredits > 0 ? (weightedSum / totalCredits).toFixed(2) : '0.00';

        let rows = grades.map(g => {
            const gp = marksToGradePoints(g.marks);
            return `<tr>
                <td>${g.subject}</td>
                <td style="text-align:center">${g.credits || 4}</td>
                <td style="text-align:center">${parseFloat(g.marks).toFixed(1)}</td>
                <td style="text-align:center">${gradeBadge(g.marks)}</td>
                <td style="text-align:center">${gp.toFixed(1)}</td>
            </tr>`;
        }).join('');

        document.getElementById('gradecard-title').textContent = `Grade Card — ${name}`;
        document.getElementById('gradecard-content').innerHTML = `
            <div class="cgpa-highlight">
                <div class="big-cgpa">${cgpa} / 10.00</div>
                <div class="cgpa-lbl">Cumulative Grade Point Average (CGPA)</div>
            </div>
            <div class="grade-card-info">
                <div class="info-row">Student: <span>${name}</span></div>
                <div class="info-row">ID: <span>${id}</span></div>
                <div class="info-row">Total Subjects: <span>${grades.length}</span></div>
                <div class="info-row">Total Credits: <span>${totalCredits}</span></div>
            </div>
            <div class="table-wrapper"><table>
                <thead><tr>
                    <th>Subject</th><th style="text-align:center">Credits</th>
                    <th style="text-align:center">Marks (/100)</th>
                    <th style="text-align:center">Grade</th>
                    <th style="text-align:center">Grade Points</th>
                </tr></thead>
                <tbody>${rows || '<tr><td colspan="5" class="empty-state">No grades recorded yet.</td></tr>'}</tbody>
            </table></div>`;

        openModal('gradecard-modal');
    } catch (e) { showToast('Error loading grade card', 'error'); }
}

/* ============================================================
   COURSES
   ============================================================ */

// ---- allCourses cache + editing state ----
let allCourses      = [];
let editingCourseCode = null;

async function loadCourses() {
    try {
        allCourses = await apiGet('/api/courses');
        if (!allCourses.length) {
            document.getElementById('courses-table').innerHTML =
                '<p class="empty-state">No courses found. Click "+ Add Course" to add one.</p>';
            return;
        }
        const rows = allCourses.map(c => `<tr>
            <td><strong>${c.code}</strong></td>
            <td>${c.name}</td>
            <td style="text-align:center">${c.credits}</td>
            <td>${c.semester || '—'}</td>
            <td class="actions">
                <button class="btn-edit"   onclick="editCourse('${c.code}')">Edit</button>
                <button class="btn-delete" onclick="deleteCourse('${c.code}', '${esc(c.name)}')">🗑 Remove</button>
            </td>
        </tr>`).join('');

        document.getElementById('courses-table').innerHTML = `
            <div class="table-wrapper"><table>
                <thead><tr>
                    <th>Code</th><th>Course Name</th><th style="text-align:center">Credits</th><th>Semester</th><th>Actions</th>
                </tr></thead>
                <tbody>${rows}</tbody>
            </table></div>`;
    } catch (e) { showToast('Error loading courses', 'error'); }
}

// ---- Open course modal to ADD a new course ----
function showAddCourseModal() {
    editingCourseCode = null;
    document.getElementById('course-modal-title').textContent = 'Add New Course';
    document.getElementById('course-form').reset();
    document.getElementById('c-code').readOnly = false;
    document.getElementById('c-code').style.background = '';
    document.querySelector('#course-modal .modal-footer .btn-primary').textContent = 'Add Course';
    openModal('course-modal');
}

// ---- Open course modal PRE-FILLED to EDIT an existing course ----
function editCourse(code) {
    const c = allCourses.find(x => x.code === code);
    if (!c) { showToast('Course not found — reload the page', 'error'); return; }

    editingCourseCode = code;
    document.getElementById('course-modal-title').textContent = `Edit Course — ${code}`;
    document.getElementById('c-code').value      = c.code;
    document.getElementById('c-code').readOnly   = true;   // Code is the PK — cannot change
    document.getElementById('c-code').style.background = '#f0f4ff';
    document.getElementById('c-name').value      = c.name;
    document.getElementById('c-credits').value   = c.credits;
    document.getElementById('c-semester').value  = c.semester || '';
    document.querySelector('#course-modal .modal-footer .btn-primary').textContent = 'Update Course';
    openModal('course-modal');
}

async function saveCourse(e) {
    e.preventDefault();
    const data = {
        code:     document.getElementById('c-code').value.toUpperCase().trim(),
        name:     document.getElementById('c-name').value.trim(),
        credits:  parseInt(document.getElementById('c-credits').value),
        semester: document.getElementById('c-semester').value.trim()
    };
    try {
        // Edit mode: PUT /api/courses/:code — Add mode: POST /api/courses
        const r = editingCourseCode
            ? await apiPut('/api/courses/' + encodeURIComponent(editingCourseCode), data)
            : await apiPost('/api/courses', data);

        if (r.success) {
            showToast(r.message || (editingCourseCode ? 'Course updated!' : 'Course added!'), 'success');
            // Reset edit state
            editingCourseCode = null;
            document.getElementById('c-code').readOnly = false;
            document.getElementById('c-code').style.background = '';
            closeModal('course-modal');
            loadCourses();
        } else {
            showToast(r.error || 'Failed', 'error');
        }
    } catch (err) { showToast('Network error', 'error'); }
}

function deleteCourse(code, name) {
    showConfirm(
        `Remove course "${name}" (${code})? Related enrollments will also be archived.`,
        async () => {
            try {
                const r = await apiDelete('/api/courses/' + encodeURIComponent(code));
                if (r.success) {
                    showToast('Course removed ✓', 'success');
                    loadCourses();
                } else {
                    showToast(r.error || 'Remove failed', 'error');
                }
            } catch (err) { showToast('Network error', 'error'); }
        }
    );
}

/* ============================================================
   GRADES  (with Edit + Delete buttons)
   ============================================================ */

let allGrades       = [];  // Cache for current grade list
let editingGrade    = null; // { studentId, subject } when editing an existing grade

async function loadGrades() {
    try {
        const grades = await apiGet('/api/grades');
        renderGradesTable(grades);
    } catch (e) { showToast('Error loading grades', 'error'); }
}

async function filterGrades() {
    const id = document.getElementById('grade-filter-id').value.trim();
    if (!id) { loadGrades(); return; }
    try {
        const grades = await apiGet('/api/grades?student_id=' + id);
        renderGradesTable(grades);
    } catch (e) { showToast('Error filtering grades', 'error'); }
}

function renderGradesTable(grades) {
    allGrades = grades;  // Store for edit lookup
    if (!grades.length) {
        document.getElementById('grades-table').innerHTML =
            '<p class="empty-state">No grades found.</p>';
        return;
    }
    const rows = grades.map(g => `<tr>
        <td><strong>${g.student_id}</strong></td>
        <td>${g.student_name}</td>
        <td>${g.subject}</td>
        <td style="text-align:center">${parseFloat(g.marks).toFixed(1)}</td>
        <td style="text-align:center">${gradeBadge(g.marks)}</td>
        <td style="text-align:center">${g.credits || 4}</td>
        <td class="actions">
            <button class="btn-edit"   onclick="editGrade(${g.student_id}, '${esc(g.subject)}')">Edit</button>
            <button class="btn-delete" onclick="deleteGrade(${g.student_id}, '${esc(g.subject)}')">🗑 Remove</button>
        </td>
    </tr>`).join('');

    document.getElementById('grades-table').innerHTML = `
        <div class="table-wrapper"><table>
            <thead><tr>
                <th>Student ID</th><th>Student Name</th><th>Subject</th>
                <th style="text-align:center">Marks (/100)</th>
                <th style="text-align:center">Grade</th>
                <th style="text-align:center">Credits</th>
                <th>Actions</th>
            </tr></thead>
            <tbody>${rows}</tbody>
        </table></div>`;
}

// Open grade modal for adding a new grade
function showAddGradeModal() {
    editingGrade = null;
    document.getElementById('grade-form').reset();
    // Make all fields editable
    document.getElementById('g-student-id').readOnly = false;
    document.getElementById('g-subject').readOnly    = false;
    document.getElementById('g-student-id').style.background = '';
    document.getElementById('g-subject').style.background    = '';
    // Reset modal title + button
    document.querySelector('#grade-modal .modal-header h3').textContent = 'Add / Update Grade';
    document.querySelector('#grade-modal .modal-footer .btn-primary').textContent = 'Save Grade';
    openModal('grade-modal');
}

// Open grade modal PRE-FILLED with existing data for editing
function editGrade(studentId, subject) {
    const g = allGrades.find(x => x.student_id == studentId && x.subject === subject);
    if (!g) { showToast('Grade not found in cache — reload page', 'error'); return; }

    editingGrade = { studentId: g.student_id, subject: g.subject };

    // Pre-fill form fields
    document.getElementById('g-student-id').value = g.student_id;
    document.getElementById('g-subject').value    = g.subject;
    document.getElementById('g-marks').value      = parseFloat(g.marks).toFixed(1);
    document.getElementById('g-credits').value    = g.credits || 4;

    // Make ID and subject read-only (they are primary key — cannot change)
    document.getElementById('g-student-id').readOnly = true;
    document.getElementById('g-subject').readOnly    = true;
    document.getElementById('g-student-id').style.background = '#f0f4ff';
    document.getElementById('g-subject').style.background    = '#f0f4ff';

    // Update modal title and submit button text
    document.querySelector('#grade-modal .modal-header h3').textContent = `Edit Grade — ${g.subject}`;
    document.querySelector('#grade-modal .modal-footer .btn-primary').textContent = 'Update Grade';

    openModal('grade-modal');
}

async function saveGrade(e) {
    e.preventDefault();
    const marks = parseFloat(document.getElementById('g-marks').value);
    if (isNaN(marks) || marks < 0 || marks > 100) {
        showToast('Marks must be between 0 and 100', 'error');
        return;
    }
    const data = {
        student_id: parseInt(document.getElementById('g-student-id').value),
        subject:    document.getElementById('g-subject').value.trim(),
        marks:      marks,
        credits:    parseInt(document.getElementById('g-credits').value) || 4
    };

    if (!data.student_id || !data.subject) {
        showToast('Student ID and Subject are required', 'error');
        return;
    }

    try {
        const r = await apiPost('/api/grades', data);
        if (r.success) {
            const msg = editingGrade ? 'Grade updated! CGPA recalculated.' : 'Grade saved! CGPA updated.';
            showToast(msg, 'success');
            // Reset editing state
            editingGrade = null;
            document.getElementById('g-student-id').readOnly = false;
            document.getElementById('g-subject').readOnly    = false;
            document.getElementById('g-student-id').style.background = '';
            document.getElementById('g-subject').style.background    = '';
            closeModal('grade-modal');
            loadGrades();
            loadStudents();   // Refresh CGPA column
            loadDashboard();
        } else {
            showToast(r.error || 'Failed to save grade', 'error');
        }
    } catch (err) { showToast('Network error', 'error'); }
}

function deleteGrade(studentId, subject) {
    showConfirm(
        `Remove the grade for "${subject}" by student ID ${studentId}? CGPA will be recalculated automatically.`,
        async () => {
            try {
                const r = await apiDelete(`/api/grades/${studentId}/${encodeURIComponent(subject)}`);
                if (r.success) {
                    showToast('Grade removed. CGPA updated ✓', 'success');
                    loadGrades();
                    loadStudents();
                    loadDashboard();
                } else {
                    showToast(r.error || 'Remove failed', 'error');
                }
            } catch (err) { showToast('Network error', 'error'); }
        }
    );
}

/* ============================================================
   ENROLLMENTS  (SQL JOIN: Enrollment → Students → Courses)
   ============================================================ */

async function loadEnrollments() {
    try {
        const enrollments = await apiGet('/api/enrollments');
        if (!enrollments.length) {
            document.getElementById('enrollments-table').innerHTML =
                '<p class="empty-state">No enrollments yet. Click "+ Enroll Student" to add one.</p>';
            return;
        }
        const rows = enrollments.map(e => `<tr>
            <td><strong>${e.student_id}</strong></td>
            <td>${e.student_name}</td>
            <td><strong>${e.course_code}</strong></td>
            <td>${e.course_name}</td>
            <td style="text-align:center">${e.credits}</td>
            <td>${e.enroll_date || '—'}</td>
            <td>${statusBadge(e.status)}</td>
            <td class="actions">
                <button class="btn-delete" onclick="deleteEnrollment(${e.student_id}, '${e.course_code}')">🗑 Unenroll</button>
            </td>
        </tr>`).join('');

        document.getElementById('enrollments-table').innerHTML = `
            <div class="table-wrapper"><table>
                <thead><tr>
                    <th>Stud. ID</th><th>Student Name</th>
                    <th>Course Code</th><th>Course Name</th>
                    <th style="text-align:center">Credits</th><th>Enrolled On</th>
                    <th>Status</th><th>Action</th>
                </tr></thead>
                <tbody>${rows}</tbody>
            </table></div>`;
    } catch (e) { showToast('Error loading enrollments', 'error'); }
}

// Open enrollment modal and populate student + course dropdowns from API
async function showAddEnrollmentModal() {
    document.getElementById('enrollment-form').reset();

    // Populate Students dropdown
    const studentSel = document.getElementById('e-student-id');
    const courseSel  = document.getElementById('e-course-code');
    studentSel.innerHTML = '<option value="">Loading...</option>';
    courseSel.innerHTML  = '<option value="">Loading...</option>';
    openModal('enrollment-modal');

    try {
        const students = await apiGet('/api/students');
        studentSel.innerHTML = '<option value="">— Select a student —</option>';
        students.forEach(s => {
            const opt = document.createElement('option');
            opt.value = s.id;
            opt.textContent = `${s.id} — ${s.name} (Sem ${s.semester})`;
            studentSel.appendChild(opt);
        });
    } catch (e) {
        studentSel.innerHTML = '<option value="">Error loading students</option>';
    }

    // Populate Courses dropdown
    try {
        const courses = await apiGet('/api/courses');
        courseSel.innerHTML = '<option value="">— Select a course —</option>';
        courses.forEach(c => {
            const opt = document.createElement('option');
            opt.value = c.code;
            opt.textContent = `${c.code} — ${c.name} (${c.credits} cr)`;
            courseSel.appendChild(opt);
        });
    } catch (e) {
        courseSel.innerHTML = '<option value="">Error loading courses</option>';
    }
}

async function saveEnrollment(e) {
    e.preventDefault();
    const sid  = document.getElementById('e-student-id').value;
    const code = document.getElementById('e-course-code').value;

    if (!sid || !code) {
        showToast('Please select both a student and a course', 'error');
        return;
    }

    const data = {
        student_id:  parseInt(sid),
        course_code: code,
        status:      document.getElementById('e-status').value
    };
    try {
        const r = await apiPost('/api/enrollments', data);
        if (r.success) {
            showToast(r.message || 'Enrolled successfully!', 'success');
            closeModal('enrollment-modal');
            loadEnrollments();
        } else {
            showToast(r.error || 'Failed to enroll', 'error');
        }
    } catch (err) { showToast('Network error', 'error'); }
}

function deleteEnrollment(studentId, courseCode) {
    showConfirm(
        `Unenroll student ID ${studentId} from course ${courseCode}? The student can be re-enrolled later.`,
        async () => {
            try {
                const r = await apiDelete(`/api/enrollments/${studentId}/${encodeURIComponent(courseCode)}`);
                if (r.success) {
                    showToast('Enrollment removed ✓', 'success');
                    loadEnrollments();
                } else {
                    showToast(r.error || 'Remove failed', 'error');
                }
            } catch (err) { showToast('Network error', 'error'); }
        },
        'Yes, Unenroll'
    );
}

/* ============================================================
   REPORTS  — (SQL hints removed as per user request)
   ============================================================ */

async function showReport(type, element) {
    document.querySelectorAll('.report-btn').forEach(b => b.classList.remove('active'));
    if (element) element.classList.add('active');

    const container = document.getElementById('report-content');
    container.innerHTML = '<p class="empty-state">Loading report...</p>';

    try {
        if (type === 'rank') {
            // Correlated subquery: (SELECT COUNT(*) FROM Students s2 WHERE s2.cgpa > s.cgpa)+1 AS rank
            const data = await apiGet('/api/reports/rank');
            const rows = data.map(s => {
                const cls = s.rank == 1 ? 'rank-1' : s.rank == 2 ? 'rank-2' : s.rank == 3 ? 'rank-3' : '';
                return `<tr>
                    <td><span class="rank-badge ${cls}">#${s.rank}</span></td>
                    <td><strong>${s.name}</strong></td>
                    <td>${s.course}</td>
                    <td>Sem ${s.semester}</td>
                    <td>${cgpaBadge(s.cgpa)}</td>
                </tr>`;
            }).join('');
            container.innerHTML = `
                <h2 style="margin-bottom:16px">🏅 Rank-wise Student List</h2>
                <div class="table-wrapper"><table>
                    <thead><tr><th>Rank</th><th>Name</th><th>Course</th><th>Semester</th><th>CGPA</th></tr></thead>
                    <tbody>${rows || '<tr><td colspan="5" class="empty-state">No students found</td></tr>'}</tbody>
                </table></div>`;

        } else if (type === 'atrisk') {
            // WHERE cgpa < 5.0
            const data = await apiGet('/api/reports/atrisk');
            if (!data.length) {
                container.innerHTML = `
                    <h2 style="margin-bottom:16px">⚠️ At-Risk Students (CGPA &lt; 5.0)</h2>
                    <p style="color:#2e7d32;font-weight:600;padding:28px;text-align:center;font-size:1.05rem">
                        ✅ Great news! No at-risk students — everyone is performing well (CGPA ≥ 5.0).
                    </p>`;
                return;
            }
            const rows = data.map(s => `<tr>
                <td><strong>${s.id}</strong></td>
                <td style="color:#c62828;font-weight:600">${s.name}</td>
                <td>${s.course}</td>
                <td>Sem ${s.semester}</td>
                <td>${cgpaBadge(s.cgpa)}</td>
                <td>${s.email || '—'}</td>
            </tr>`).join('');
            container.innerHTML = `
                <h2 style="margin-bottom:16px">⚠️ At-Risk Students (CGPA &lt; 5.0)</h2>
                <div class="table-wrapper"><table>
                    <thead><tr><th>ID</th><th>Name</th><th>Course</th><th>Semester</th><th>CGPA</th><th>Email</th></tr></thead>
                    <tbody>${rows}</tbody>
                </table></div>`;

        } else if (type === 'course-avg') {
            // GROUP BY course, AVG(cgpa), COUNT(*)
            const data = await apiGet('/api/reports/course-avg');
            const rows = data.map(c => `<tr>
                <td><strong>${c.course}</strong></td>
                <td>${cgpaBadge(c.avg_cgpa)}</td>
                <td style="text-align:center">${c.total_students}</td>
            </tr>`).join('');
            container.innerHTML = `
                <h2 style="margin-bottom:16px">📊 Average CGPA by Course</h2>
                <div class="table-wrapper"><table>
                    <thead><tr><th>Course</th><th>Average CGPA</th><th style="text-align:center">Total Students</th></tr></thead>
                    <tbody>${rows || '<tr><td colspan="3" class="empty-state">No data</td></tr>'}</tbody>
                </table></div>`;

        } else if (type === 'subject-avg') {
            // GROUP BY subject, AVG(marks), MAX(marks), MIN(marks), COUNT(*)
            const data = await apiGet('/api/reports/subject-avg');
            const rows = data.map(s => `<tr>
                <td><strong>${s.subject}</strong></td>
                <td>${parseFloat(s.avg_marks).toFixed(1)}</td>
                <td>${gradeBadge(s.avg_marks)}</td>
                <td>${parseFloat(s.highest).toFixed(1)}</td>
                <td>${parseFloat(s.lowest).toFixed(1)}</td>
                <td style="text-align:center">${s.total}</td>
            </tr>`).join('');
            container.innerHTML = `
                <h2 style="margin-bottom:16px">📈 Subject-wise Average Marks</h2>
                <div class="table-wrapper"><table>
                    <thead><tr>
                        <th>Subject</th><th>Avg Marks</th><th>Grade</th>
                        <th>Highest</th><th>Lowest</th><th style="text-align:center">Students</th>
                    </tr></thead>
                    <tbody>${rows || '<tr><td colspan="6" class="empty-state">No grade data</td></tr>'}</tbody>
                </table></div>`;
        }
    } catch (e) {
        container.innerHTML = '<p class="empty-state">Error loading report. Is the server running?</p>';
    }
}

/* ===== Initialize on page load ===== */
window.addEventListener('load', () => {
    loadDashboard();
    loadStudents();
});
