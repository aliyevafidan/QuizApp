#pragma once
#include "quiz.h"
#include "ui.h"
#include <algorithm>
#include <vector>
#include <string>
#include <sstream>

using namespace std;


class Student {
private:
    string username;
    string password;

public:
    Student() = default;
    Student(const string& u, const string& p) : username(u), password(p) {}


    string getUsername() const { return username; }
    string getPassword() const { return password; }


    void setUsername(const string& u) { username = u; }
    void setPassword(const string& p) { password = p; }
};


class StudentManager {
private:
    vector<Student> students;
    string currentStudent;


    void loadStudents() {
        students.clear();
        string raw = JsonParser::readFile("students.json");
        if (raw.empty()) return;

        size_t i = 0; JsonParser::skipWS(raw, i);
        if (i >= raw.size() || raw[i] != '[') return;
        i++;

        while (i < raw.size()) {
            JsonParser::skipWS(raw, i);
            if (i >= raw.size() || raw[i] == ']') break;
            if (raw[i] != '{') { i++; continue; }

            string obj = JsonParser::extractObject(raw, i);
            Student s;
            s.setUsername(JsonParser::jsonGet(obj, "username"));
            s.setPassword(JsonParser::jsonGet(obj, "password"));

            if (!s.getUsername().empty()) students.push_back(s);
            JsonParser::skipWS(raw, i);
            if (i < raw.size() && raw[i] == ',') i++;
        }
    }

    void saveStudents() const {
        ostringstream ss;
        ss << "[\n";
        for (size_t i = 0; i < students.size(); i++) {
            ss << "  { \"username\": " << JsonParser::jsonStr(students[i].getUsername())
                << ", \"password\": " << JsonParser::jsonStr(students[i].getPassword()) << " }";
            if (i + 1 < students.size()) ss << ",";
            ss << "\n";
        }
        ss << "]\n";
        JsonParser::writeFile("students.json", ss.str());
    }

    bool studentExists(const string& username) const {
        for (const auto& s : students) {
            if (s.getUsername() == username) return true;
        }
        return false;
    }

    const Student* findStudent(const string& username, const string& password) const {
        for (const auto& s : students) {
            if (s.getUsername() == username && s.getPassword() == password) return &s;
        }
        return nullptr;
    }


    void takeQuiz() {
        auto quizzes = QuizDatabase::loadQuizzes();
        UIManager::clearScreen();
        UIManager::printBox("AVAILABLE QUIZZES", COL_CYAN);
        UIManager::printLn();
        if (quizzes.empty()) {
            UIManager::printInfo("No quizzes available yet.");
            UIManager::waitEnter();
            return;
        }

        vector<string> menuItems;
        for (auto& q : quizzes)
            menuItems.push_back(q.getTitle() + "  (" + to_string(q.getQuestions().size()) + " questions)");
        menuItems.push_back("Back");

        int sel = UIManager::arrowMenu(menuItems);
        if (sel == (int)quizzes.size()) return;

        const Quiz& quiz = quizzes[sel];
        int score = 0;
        vector<Question> quizQuestions = quiz.getQuestions();

        for (size_t qi = 0; qi < quizQuestions.size(); qi++) {
            const Question& qn = quizQuestions[qi];
            UIManager::clearScreen();
            UIManager::setColor(COL_CYAN);
            UIManager::printLn("  " + quiz.getTitle());
            UIManager::resetColor();
            UIManager::printSep();
            UIManager::setColor(COL_YELLOW);
            cout << "  Q" << (qi + 1) << "/" << quizQuestions.size() << "  ";
            UIManager::setColor(COL_WHITE);
            UIManager::printLn(qn.getText());
            UIManager::printLn();

            vector<string> options = qn.getOptions();
            int ans = UIManager::arrowMenu(vector<string>(options.begin(), options.end()));

            if (ans == qn.getCorrectIndex()) {
                UIManager::printOk("Correct!");
                score++;
            }
            else {
                UIManager::printErr("Wrong!  Correct answer: " + options[qn.getCorrectIndex()]);
            }
            UIManager::waitEnter();
        }

        UIManager::clearScreen();
        UIManager::printBox("QUIZ COMPLETE", COL_MAGENTA);
        UIManager::printLn();
        int pct = quizQuestions.empty() ? 0 : (int)(100.0 * score / quizQuestions.size());

        UIManager::setColor(COL_WHITE);
        UIManager::printLn("  Score: " + to_string(score) + " / " + to_string(quizQuestions.size())
            + "  (" + to_string(pct) + "%)");
        UIManager::printLn();
        UIManager::resetColor();

        if (pct >= 90) UIManager::printOk("Excellent!");
        else if (pct >= 70) UIManager::printOk("Good job!");
        else if (pct >= 50) UIManager::printInfo("Keep practicing.");
        else                UIManager::printErr("Better luck next time.");

        UIManager::printLn();

        Result r;
        r.setUsername(getCurrentStudent());
        r.setQuizTitle(quiz.getTitle());
        r.setScore(score);
        r.setTotal((int)quizQuestions.size());
        r.setDate(UIManager::currentDate());

        QuizDatabase::appendResult(r);
        UIManager::printOk("Result saved.");
        UIManager::waitEnter();
    }

    void viewMyResults() const {
        UIManager::clearScreen();
        UIManager::printBox("MY RESULTS", COL_CYAN);
        UIManager::printLn();
        auto results = QuizDatabase::loadResults();
        bool found = false;

        for (auto& r : results) {
            if (r.getUsername() == getCurrentStudent()) {
                int pct = r.getTotal() ? (int)(100.0 * r.getScore() / r.getTotal()) : 0;
                UIManager::setColor(COL_WHITE);  cout << "  " << UIManager::lpad(r.getQuizTitle(), 24);
                UIManager::setColor(COL_CYAN);   cout << UIManager::lpad(to_string(r.getScore()) + "/" + to_string(r.getTotal()), 8);
                UIManager::setColor(COL_YELLOW); cout << "(" << pct << "%)";
                UIManager::setColor(COL_GRAY);   cout << "  " << r.getDate();
                UIManager::resetColor();         cout << "\n";
                found = true;
            }
        }
        if (!found) UIManager::printInfo("No results yet.");
        UIManager::printLn();
        UIManager::waitEnter();
    }

    void showGlobalScoreboard() const {
        UIManager::clearScreen();
        UIManager::printBox("SCOREBOARD", COL_MAGENTA);
        UIManager::printLn();
        auto results = QuizDatabase::loadResults();
        if (results.empty()) {
            UIManager::printInfo("No records yet.");
        }
        else {
            auto sortedResults = results;
            sort(sortedResults.begin(), sortedResults.end(), [](const Result& a, const Result& b) {
                double pa = a.getTotal() ? 1.0 * a.getScore() / a.getTotal() : 0;
                double pb = b.getTotal() ? 1.0 * b.getScore() / b.getTotal() : 0;
                return pa > pb;
                });

            UIManager::cprintln("  " + UIManager::lpad("User", 16) + UIManager::lpad("Quiz", 24) + UIManager::lpad("Score", 8) + "%", COL_GRAY);
            UIManager::printSep();
            for (auto& r : sortedResults) {
                int pct = r.getTotal() ? (int)(100.0 * r.getScore() / r.getTotal()) : 0;
                UIManager::setColor(COL_WHITE);  cout << "  " << UIManager::lpad(r.getUsername(), 16);
                UIManager::setColor(COL_CYAN);   cout << UIManager::lpad(r.getQuizTitle(), 24);
                UIManager::setColor(COL_YELLOW); cout << UIManager::lpad(to_string(r.getScore()) + "/" + to_string(r.getTotal()), 8);
                UIManager::setColor(COL_GREEN);  cout << pct << "%";
                UIManager::resetColor();         cout << "\n";
            }
        }
        UIManager::printLn();
        UIManager::waitEnter();
    }

public:
    StudentManager() {
        loadStudents();
    }

    string getCurrentStudent() const { return currentStudent; }
    void setCurrentStudent(const string& username) { currentStudent = username; }

    bool registerStudent() {
        UIManager::clearScreen();
        UIManager::printBox("STUDENT REGISTRATION", COL_GREEN);
        UIManager::printLn();
        UIManager::cprintln("  Note: usernames and passwords are case-sensitive.", COL_GRAY);
        UIManager::printLn();

        string username = UIManager::readLine("  Username: ");
        if (username.empty()) { UIManager::printErr("Username cannot be empty."); UIManager::waitEnter(); return false; }
        if (studentExists(username)) {
            UIManager::printErr("Username \"" + username + "\" is already taken.");
            UIManager::waitEnter(); return false;
        }

        string pw1 = UIManager::readPassword("  Password: ");
        if (pw1.empty()) { UIManager::printErr("Password cannot be empty."); UIManager::waitEnter(); return false; }

        string pw2 = UIManager::readPassword("  Confirm password: ");
        if (pw1 != pw2) { UIManager::printErr("Passwords do not match."); UIManager::waitEnter(); return false; }

        students.push_back(Student(username, pw1));
        saveStudents();
        UIManager::printOk("Account created! Welcome, " + username + ".");
        UIManager::waitEnter();
        setCurrentStudent(username);
        return true;
    }

    bool loginStudent() {
        UIManager::clearScreen();
        UIManager::printBox("STUDENT LOGIN", COL_CYAN);
        UIManager::printLn();

        if (students.empty()) {
            UIManager::printInfo("No student accounts exist yet. Please register first.");
            UIManager::waitEnter(); return false;
        }

        for (int attempt = 1; attempt <= 3; attempt++) {
            string username = UIManager::readLine("  Username: ");
            string password = UIManager::readPassword("  Password: ");

            if (findStudent(username, password)) {
                UIManager::printOk("Welcome back, " + username + "!");
                UIManager::waitEnter();
                setCurrentStudent(username);
                return true;
            }

            int rem = 3 - attempt;
            if (rem > 0) {
                UIManager::printErr("Invalid credentials. " + to_string(rem) + " attempt(s) remaining.");
                UIManager::printLn();
            }
            else {
                UIManager::clearScreen();
                UIManager::printBox("ACCESS DENIED", COL_RED);
                UIManager::printLn();
                UIManager::setColor(COL_RED);
                UIManager::printLn("  Too many failed login attempts.");
                UIManager::printLn("  For security reasons the application will now exit.");
                UIManager::printLn();
                UIManager::printLn("  If you forgot your credentials, ask an administrator.");
                UIManager::resetColor();
                UIManager::printLn();
                exit(1);
            }
        }
        return false;
    }

    void openStudentMenu() {
        if (getCurrentStudent().empty()) return;

        while (true) {
            UIManager::clearScreen();
            UIManager::printBox("STUDENT PANEL  [" + getCurrentStudent() + "]", COL_CYAN);
            UIManager::printLn();
            int sel = UIManager::arrowMenu({
                "Take a quiz",
                "My results",
                "Scoreboard",
                "Logout"
                });

            if (sel == 0) takeQuiz();
            else if (sel == 1) viewMyResults();
            else if (sel == 2) showGlobalScoreboard();
            else {
                setCurrentStudent("");
                break;
            }
        }
    }
};