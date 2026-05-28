#pragma once
#include "quiz.h"
#include "ui.h"
#include <vector>
#include <string>
#include <sstream>
#include <iostream>

using namespace std;

class Admin {
private:
    string username;
    string password;

public:
    Admin() = default;
    Admin(const string& u, const string& p) : username(u), password(p) {}

    string getUsername() const { return username; }
    string getPassword() const { return password; }
    void setUsername(const string& u) { username = u; }
    void setPassword(const string& p) { password = p; }
};

class AdminManager {
private:
    vector<Admin> admins;
    string currentAdmin;

    void loadAdmins() {
        admins.clear();
        string raw = JsonParser::readFile("admins.json");
        if (raw.empty()) return;

        size_t i = 0; JsonParser::skipWS(raw, i);
        if (i >= raw.size() || raw[i] != '[') return;
        i++;

        while (i < raw.size()) {
            JsonParser::skipWS(raw, i);
            if (i >= raw.size() || raw[i] == ']') break;
            if (raw[i] != '{') { i++; continue; }

            string obj = JsonParser::extractObject(raw, i);
            Admin a;
            a.setUsername(JsonParser::jsonGet(obj, "username"));
            a.setPassword(JsonParser::jsonGet(obj, "password"));

            if (!a.getUsername().empty()) admins.push_back(a);
            JsonParser::skipWS(raw, i);
            if (i < raw.size() && raw[i] == ',') i++;
        }
    }

    void saveAdmins() const {
        ostringstream ss;
        ss << "[\n";
        for (size_t i = 0; i < admins.size(); i++) {
            ss << "  { \"username\": " << JsonParser::jsonStr(admins[i].getUsername())
                << ", \"password\": " << JsonParser::jsonStr(admins[i].getPassword()) << " }";
            if (i + 1 < admins.size()) ss << ",";
            ss << "\n";
        }
        ss << "]\n";
        JsonParser::writeFile("admins.json", ss.str());
    }

    bool adminExists(const string& username) const {
        for (const auto& a : admins) {
            if (a.getUsername() == username) return true;
        }
        return false;
    }

    const Admin* findAdmin(const string& username, const string& password) const {
        for (const auto& a : admins) {
            if (a.getUsername() == username && a.getPassword() == password) return &a;
        }
        return nullptr;
    }

    void createQuiz() {
        UIManager::clearScreen();
        UIManager::printBox("CREATE NEW QUIZ", COL_MAGENTA);
        UIManager::printLn();

        string title = UIManager::readLine("  Enter Quiz Title: ");
        if (title.empty()) {
            UIManager::printErr("Quiz title cannot be empty.");
            UIManager::waitEnter();
            return;
        }

        Quiz newQuiz(QuizDatabase::nextQuizId(), title);

        while (true) {
            UIManager::clearScreen();
            UIManager::printBox("Adding Question to: " + title, COL_MAGENTA);
            UIManager::printLn();

            string qText = UIManager::readLine("  Enter Question Text (or blank to finish): ");
            if (qText.empty()) break;

            vector<string> opts;
            for (int i = 0; i < 4; i++) {
                string opt = UIManager::readLine("    Option " + to_string(i + 1) + ": ");
                opts.push_back(opt.empty() ? "[No Option]" : opt);
            }

            UIManager::printLn();
            UIManager::printInfo("Select the correct answer option:");
            int correctIdx = UIManager::arrowMenu(opts);

            newQuiz.addQuestion(Question(qText, opts, correctIdx));
            UIManager::printOk("Question added successfully!");
            UIManager::waitEnter();
        }

        if (!newQuiz.getQuestions().empty()) {
            auto list = QuizDatabase::loadQuizzes();
            list.push_back(newQuiz);
            QuizDatabase::saveQuizzes(list);
            UIManager::printOk("Quiz \"" + title + "\" saved with " + to_string(newQuiz.getQuestions().size()) + " questions.");
        }
        else {
            UIManager::printInfo("Quiz creation cancelled (no questions added).");
        }
        UIManager::waitEnter();
    }

    void deleteQuiz() {
        auto list = QuizDatabase::loadQuizzes();
        UIManager::clearScreen();
        UIManager::printBox("DELETE A QUIZ", COL_RED);
        UIManager::printLn();

        if (list.empty()) {
            UIManager::printInfo("No quizzes available to delete.");
            UIManager::waitEnter();
            return;
        }

        vector<string> items;
        for (const auto& q : list) items.push_back(q.getTitle());
        items.push_back("Cancel");

        int sel = UIManager::arrowMenu(items);
        if (sel == (int)list.size()) return;

        string deletedTitle = list[sel].getTitle();
        list.erase(list.begin() + sel);
        QuizDatabase::saveQuizzes(list);

        UIManager::printOk("Quiz \"" + deletedTitle + "\" deleted successfully.");
        UIManager::waitEnter();
    }

    void updateQuiz() {
        auto list = QuizDatabase::loadQuizzes();
        UIManager::clearScreen();
        UIManager::printBox("UPDATE EXISTING QUIZ", COL_MAGENTA);
        UIManager::printLn();

        if (list.empty()) {
            UIManager::printInfo("No quizzes available to update.");
            UIManager::waitEnter();
            return;
        }


        vector<string> items;
        for (const auto& q : list) items.push_back(q.getTitle());
        items.push_back("Cancel");

        int sel = UIManager::arrowMenu(items);
        if (sel == (int)list.size()) return;


        Quiz& targetQuiz = list[sel];

        while (true) {
            UIManager::clearScreen();
            UIManager::printBox("Editing: " + targetQuiz.getTitle(), COL_MAGENTA);
            UIManager::printLn();

            int action = UIManager::arrowMenu({
                "Change Quiz Title",
                "Clear All Questions & Add New Ones",
                "Save & Back"
                });

            if (action == 0) {

                string newTitle = UIManager::readLine("  Enter New Quiz Title: ");
                if (!newTitle.empty()) {

                    Quiz updatedQuiz(targetQuiz.getId(), newTitle);
                    for (const auto& qn : targetQuiz.getQuestions()) {
                        updatedQuiz.addQuestion(qn);
                    }
                    targetQuiz = updatedQuiz;
                    UIManager::printOk("Title updated successfully!");
                }
                else {
                    UIManager::printErr("Title cannot be empty.");
                }
                UIManager::waitEnter();
            }
            else if (action == 1) {

                UIManager::printInfo("This will clear existing questions. Proceed?");
                int confirm = UIManager::arrowMenu({ "Yes, Clear and Re-create", "No, Cancel" });
                if (confirm == 0) {

                    Quiz clearedQuiz(targetQuiz.getId(), targetQuiz.getTitle());

                    while (true) {
                        UIManager::clearScreen();
                        UIManager::printBox("Adding New Questions to: " + targetQuiz.getTitle(), COL_MAGENTA);
                        UIManager::printLn();

                        string qText = UIManager::readLine("  Enter Question Text (or blank to finish): ");
                        if (qText.empty()) break;

                        vector<string> opts;
                        for (int i = 0; i < 4; i++) {
                            string opt = UIManager::readLine("    Option " + to_string(i + 1) + ": ");
                            opts.push_back(opt.empty() ? "[No Option]" : opt);
                        }

                        UIManager::printLn();
                        UIManager::printInfo("Select the correct answer option:");
                        int correctIdx = UIManager::arrowMenu(opts);

                        clearedQuiz.addQuestion(Question(qText, opts, correctIdx));
                        UIManager::printOk("Question added successfully!");
                        UIManager::waitEnter();
                    }

                    if (!clearedQuiz.getQuestions().empty()) {
                        targetQuiz = clearedQuiz;
                        UIManager::printOk("Questions updated successfully!");
                    }
                    else {
                        UIManager::printInfo("No new questions added. Old questions were kept.");
                    }
                    UIManager::waitEnter();
                }
            }
            else {

                break;
            }
        }


        QuizDatabase::saveQuizzes(list);
        UIManager::printOk("Quiz changes saved permanently.");
        UIManager::waitEnter();
    }

    void viewAllResults() const {
        UIManager::clearScreen();
        UIManager::printBox("GLOBAL STUDENT RESULTS", COL_MAGENTA);
        UIManager::printLn();

        auto results = QuizDatabase::loadResults();
        if (results.empty()) {
            UIManager::printInfo("No student history found.");
        }
        else {
            UIManager::cprintln("  " + UIManager::lpad("User", 14) + UIManager::lpad("Quiz", 20) + UIManager::lpad("Score", 8) + "Date", COL_GRAY);
            UIManager::printSep();
            for (auto& r : results) {
                UIManager::setColor(COL_WHITE);  cout << "  " << UIManager::lpad(r.getUsername(), 14);
                UIManager::setColor(COL_CYAN);   cout << UIManager::lpad(r.getQuizTitle(), 20);
                UIManager::setColor(COL_YELLOW); cout << UIManager::lpad(to_string(r.getScore()) + "/" + to_string(r.getTotal()), 8);
                UIManager::setColor(COL_GRAY);   cout << r.getDate();
                UIManager::resetColor();         cout << "\n";
            }
        }
        UIManager::printLn();
        UIManager::waitEnter();
    }

public:
    AdminManager() {
        loadAdmins();
    }

    string getCurrentAdmin() const { return currentAdmin; }
    void setCurrentAdmin(const string& username) { currentAdmin = username; }

    bool registerAdmin() {
        UIManager::clearScreen();
        UIManager::printBox("ADMIN REGISTRATION", COL_GREEN);
        UIManager::printLn();

        string username = UIManager::readLine("  Username: ");
        if (username.empty()) { UIManager::printErr("Username cannot be empty."); UIManager::waitEnter(); return false; }
        if (adminExists(username)) {
            UIManager::printErr("Admin username already exists.");
            UIManager::waitEnter(); return false;
        }

        string pw1 = UIManager::readPassword("  Password: ");
        string pw2 = UIManager::readPassword("  Confirm Password: ");
        if (pw1 != pw2 || pw1.empty()) {
            UIManager::printErr("Passwords match error or empty string.");
            UIManager::waitEnter(); return false;
        }

        admins.push_back(Admin(username, pw1));
        saveAdmins();
        UIManager::printOk("Admin registered successfully.");
        UIManager::waitEnter();
        setCurrentAdmin(username);
        return true;
    }

    bool loginAdmin() {
        UIManager::clearScreen();
        UIManager::printBox("ADMIN LOGIN", COL_MAGENTA);
        UIManager::printLn();

        string username = UIManager::readLine("  Username: ");
        string password = UIManager::readPassword("  Password: ");

        if (findAdmin(username, password)) {
            UIManager::printOk("Access granted. Welcome Master Admin!");
            UIManager::waitEnter();
            setCurrentAdmin(username);
            return true;
        }

        UIManager::printErr("Invalid credentials matrix sequence.");
        UIManager::waitEnter();
        return false;
    }

    void openAdminMenu() {
        if (getCurrentAdmin().empty()) return;

        while (true) {
            UIManager::clearScreen();
            UIManager::printBox("ADMIN CONSOLE [" + getCurrentAdmin() + "]", COL_MAGENTA);
            UIManager::printLn();

            int sel = UIManager::arrowMenu({
                "Create a new quiz",
                "Update a quiz",
                "Delete a quiz",
                "View student results",
                "Logout"
                });

            if (sel == 0) createQuiz();
            else if (sel == 1) updateQuiz();
            else if (sel == 2) deleteQuiz();
            else if (sel == 3) viewAllResults();
            else {
                setCurrentAdmin("");
                break;
            }
        }
    }
};