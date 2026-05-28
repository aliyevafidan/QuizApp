#pragma once
#include "ui.h"
#include "quiz.h"
#include "student.h"
#include "admin.h"

using namespace std;


static AdminManager adminMgr;
static StudentManager studentMgr;

static void roleMenu(bool isAdmin) {
    while (true) {
        UIManager::clearScreen();
        if (isAdmin)
            UIManager::printBox("ADMIN  --  Login or Register", COL_MAGENTA);
        else
            UIManager::printBox("STUDENT  --  Login or Register", COL_CYAN);
        UIManager::printLn();

        int sel = UIManager::arrowMenu({ "Login", "Register", "Back" });

        if (isAdmin) {
            if (sel == 0) {
                if (adminMgr.loginAdmin()) {
                    adminMgr.openAdminMenu();
                }
            }
            else if (sel == 1) {
                if (adminMgr.registerAdmin()) {
                    adminMgr.openAdminMenu();
                }
            }
            else break;
        }
        else {
            if (sel == 0) {
                if (studentMgr.loginStudent()) {
                    studentMgr.openStudentMenu();
                }
            }
            else if (sel == 1) {
                if (studentMgr.registerStudent()) {
                    studentMgr.openStudentMenu();
                }
            }
            else break;
        }
    }
}

int main() {

    SetConsoleOutputCP(CP_UTF8);

    while (true) {
        UIManager::clearScreen();
        UIManager::printBox("QUIZ APPLICATION", COL_CYAN);
        UIManager::printLn();
        UIManager::cprintln("  Use UP/DOWN arrows to navigate, ENTER to select.", COL_GRAY);
        UIManager::cprintln("  Number keys 1-4 also work as shortcuts.", COL_GRAY);
        UIManager::printLn();

        int sel = UIManager::arrowMenu({
            "Continue as Student",
            "Continue as Admin",
            "Exit"
            });

        if (sel == 0) {
            roleMenu(false);
        }
        else if (sel == 1) {
            roleMenu(true);
        }
        else {
            break;
        }
    }

    UIManager::clearScreen();
    UIManager::printBox("GOODBYE", COL_CYAN);
    UIManager::printLn();
    UIManager::cprintln("  Thanks for using Quiz Application.", COL_GRAY);
    UIManager::printLn();
    return 0;
}