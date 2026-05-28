#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <limits>
#include <ctime>
#include <windows.h>
#include <conio.h>

using namespace std;

enum Color {
    COL_DEFAULT = 7,
    COL_CYAN = 11,
    COL_GREEN = 10,
    COL_RED = 12,
    COL_YELLOW = 14,
    COL_MAGENTA = 13,
    COL_WHITE = 15,
    COL_GRAY = 8,
    COL_BOLD_WHITE = 15
};


class UIManager {
private:

    static HANDLE getConsoleHandle() {
        return GetStdHandle(STD_OUTPUT_HANDLE);
    }

public:

    static void setColor(int colorCode) {
        SetConsoleTextAttribute(getConsoleHandle(), (WORD)colorCode);
    }

    static void resetColor() {
        setColor(COL_DEFAULT);
    }

    static void cprint(const string& text, int colorCode = COL_DEFAULT) {
        setColor(colorCode);
        cout << text;
        resetColor();
    }

    static void cprintln(const string& text, int colorCode = COL_DEFAULT) {
        cprint(text + "\n", colorCode);
    }

    static void printLn(const string& text = "") {
        cout << text << "\n";
    }

    static void printSep(int width = 46) {
        cprintln("  " + string(width, '-'), COL_GRAY);
    }

    static string lpad(const string& text, int width) {
        string padded = text;
        while ((int)padded.size() < width) padded += ' ';
        return padded.substr(0, width);
    }

    static string currentDate() {
        time_t timestamp = time(nullptr);
        tm timeStructure;
        localtime_s(&timeStructure, &timestamp);
        char buffer[20];
        strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &timeStructure);
        return buffer;
    }

    static char readKey() {
        int pressedChar = _getch();
        if (pressedChar == 0 || pressedChar == 224) {
            int extendedCode = _getch();
            if (extendedCode == 72) return 'U';
            if (extendedCode == 80) return 'D';
            return 0;
        }
        return (char)pressedChar;
    }

    static void clearScreen() {
        COORD topLeft = { 0, 0 };
        HANDLE handle = getConsoleHandle();
        CONSOLE_SCREEN_BUFFER_INFO screenBufferInfo;
        DWORD cellsWritten;

        GetConsoleScreenBufferInfo(handle, &screenBufferInfo);
        DWORD consoleSize = screenBufferInfo.dwSize.X * screenBufferInfo.dwSize.Y;

        FillConsoleOutputCharacterA(handle, ' ', consoleSize, topLeft, &cellsWritten);
        FillConsoleOutputAttribute(handle, FOREGROUND_GREEN | FOREGROUND_RED | FOREGROUND_BLUE,
            consoleSize, topLeft, &cellsWritten);
        SetConsoleCursorPosition(handle, topLeft);
    }


    static void printBox(const string& title, int colorCode = COL_CYAN) {
        int totalWidth = 44;
        string horizontalBorder = "+" + string(totalWidth - 2, '=') + "+";
        int leftPadding = (totalWidth - 2 - (int)title.size()) / 2;
        int rightPadding = totalWidth - 2 - (int)title.size() - leftPadding;

        cprintln("  " + horizontalBorder, colorCode);
        cprint("  |" + string(leftPadding, ' '), colorCode);
        setColor(COL_BOLD_WHITE);
        cout << title;
        cprint(string(rightPadding, ' ') + "|", colorCode);
        cout << "\n";
        cprintln("  " + horizontalBorder, colorCode);
    }


    static string readLine(const string& prompt, int colorCode = COL_YELLOW) {
        cprint(prompt, colorCode);
        string inputBuffer;
        getline(cin, inputBuffer);
        return inputBuffer;
    }

    static string readPassword(const string& prompt, int colorCode = COL_YELLOW) {
        cprint(prompt, colorCode);
        string passwordBuffer;
        char inputCharacter;

        while ((inputCharacter = (char)_getch()) != '\r') {
            if (inputCharacter == '\b') {
                if (!passwordBuffer.empty()) {
                    passwordBuffer.pop_back();
                    cout << "\b \b";
                }
            }
            else if (inputCharacter >= 32) {
                passwordBuffer += inputCharacter;
                cout << '*';
            }
        }
        cout << "\n";
        return passwordBuffer;
    }


    static int arrowMenu(const vector<string>& items, int initialSelection = 0) {
        int currentSelection = initialSelection;
        int itemCount = (int)items.size();

        HANDLE handle = getConsoleHandle();
        CONSOLE_SCREEN_BUFFER_INFO screenInfo;
        GetConsoleScreenBufferInfo(handle, &screenInfo);
        SHORT startingRow = screenInfo.dwCursorPosition.Y;


        auto refreshLayout = [&]() {
            for (int index = 0; index < itemCount; index++) {
                COORD coordinatePosition = { 0, (SHORT)(startingRow + index) };
                SetConsoleCursorPosition(handle, coordinatePosition);

                DWORD cellsWritten;
                FillConsoleOutputCharacterA(handle, ' ', screenInfo.dwSize.X, coordinatePosition, &cellsWritten);
                SetConsoleCursorPosition(handle, coordinatePosition);

                if (index == currentSelection) {
                    cprint("  ", COL_DEFAULT);
                    cprint("> ", COL_GREEN);
                    setColor(COL_WHITE);
                    cout << items[index];
                    resetColor();
                }
                else {
                    cprint("    ", COL_DEFAULT);
                    setColor(COL_GRAY);
                    cout << items[index];
                    resetColor();
                }
            }
            COORD underlyingCursorPosition = { 0, (SHORT)(startingRow + itemCount) };
            SetConsoleCursorPosition(handle, underlyingCursorPosition);
        };


        for (int index = 0; index < itemCount; index++) cout << "\n";
        refreshLayout();

        while (true) {
            char keyStroke = readKey();
            if (keyStroke == 'U') {
                currentSelection = (currentSelection - 1 + itemCount) % itemCount;
            }
            else if (keyStroke == 'D') {
                currentSelection = (currentSelection + 1) % itemCount;
            }
            else if (keyStroke == '\r' || keyStroke == '\n') {
                cout << "\n";
                return currentSelection;
            }
            else if (keyStroke >= '1' && keyStroke <= '9') {
                int numericSelection = keyStroke - '1';
                if (numericSelection < itemCount) {
                    currentSelection = numericSelection;
                }
            }
            else if (keyStroke == '0') {
                currentSelection = itemCount - 1;
            }
            refreshLayout();
        }
    }

    static void waitEnter(const string& message = "  Press ENTER to continue...") {
        cprintln(message, COL_GRAY);
        while (true) {
            char keyStroke = readKey();
            if (keyStroke == '\r' || keyStroke == '\n') break;
        }
        cout << "\n";
    }


    static void printOk(const string& message) { cprintln("  + " + message, COL_GREEN); }
    static void printErr(const string& message) { cprintln("  x " + message, COL_RED); }
    static void printInfo(const string& message) { cprintln("  ! " + message, COL_YELLOW); }
};