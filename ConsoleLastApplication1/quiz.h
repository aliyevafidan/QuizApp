#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>

using namespace std;


class JsonParser {
public:
    static void skipWS(const string& s, size_t& i) {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) {
            i++;
        }
    }

    static string extractObject(const string& s, size_t& i) {
        skipWS(s, i);
        if (i >= s.size() || s[i] != '{') return "";
        size_t start = i;
        int braceCount = 0;
        while (i < s.size()) {
            if (s[i] == '{') braceCount++;
            else if (s[i] == '}') {
                braceCount--;
                if (braceCount == 0) {
                    i++;
                    return s.substr(start, i - start);
                }
            }
            i++;
        }
        return "";
    }

    static string jsonGet(const string& objStr, const string& key) {
        size_t pos = objStr.find("\"" + key + "\"");
        if (pos == string::npos) return "";
        pos = objStr.find(":", pos);
        if (pos == string::npos) return "";
        pos++;

        size_t i = pos;
        skipWS(objStr, i);
        if (i >= objStr.size()) return "";

        if (objStr[i] == '"') {
            i++;
            size_t start = i;
            while (i < objStr.size() && objStr[i] != '"') i++;
            return objStr.substr(start, i - start);
        }
        else {
            size_t start = i;
            while (i < objStr.size() && objStr[i] != ',' && objStr[i] != '}' && objStr[i] != '\n' && objStr[i] != ' ') i++;
            return objStr.substr(start, i - start);
        }
    }

    static string jsonStr(const string& s) {
        return "\"" + s + "\"";
    }

    static string readFile(const string& filename) {
        ifstream f(filename);
        if (!f.is_open()) return "";
        stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    }

    static void writeFile(const string& filename, const string& content) {
        ofstream f(filename);
        if (f.is_open()) {
            f << content;
        }
    }
};


class Question {
private:
    string text;
    vector<string> options;
    int correctIndex;

public:
    Question() : correctIndex(0) {}
    Question(const string& t, const vector<string>& opts, int cIdx)
        : text(t), options(opts), correctIndex(cIdx) {}

    string getText() const { return text; }
    vector<string> getOptions() const { return options; }
    int getCorrectIndex() const { return correctIndex; }
};

class Quiz {
private:
    int id;
    string title;
    vector<Question> questions;

public:
    Quiz() : id(0) {}
    Quiz(int qId, const string& t) : id(qId), title(t) {}

    int getId() const { return id; }
    string getTitle() const { return title; }
    vector<Question> getQuestions() const { return questions; }

    void addQuestion(const Question& q) { questions.push_back(q); }
};

class Result {
private:
    string username;
    string quizTitle;
    int score;
    int total;
    string date;

public:
    Result() : score(0), total(0) {}


    string getUsername() const { return username; }
    void setUsername(const string& u) { username = u; }

    string getQuizTitle() const { return quizTitle; }
    void setQuizTitle(const string& t) { quizTitle = t; }

    int getScore() const { return score; }
    void setScore(int s) { score = s; }

    int getTotal() const { return total; }
    void setTotal(int t) { total = t; }

    string getDate() const { return date; }
    void setDate(const string& d) { date = d; }
};


class QuizDatabase {
public:
    static vector<Quiz> loadQuizzes() {
        vector<Quiz> list;
        string raw = JsonParser::readFile("quizzes.json");
        if (raw.empty()) return list;

        size_t i = 0; JsonParser::skipWS(raw, i);
        if (i >= raw.size() || raw[i] != '[') return list;
        i++;

        while (i < raw.size()) {
            JsonParser::skipWS(raw, i);
            if (i >= raw.size() || raw[i] == ']') break;
            if (raw[i] != '{') { i++; continue; }

            string obj = JsonParser::extractObject(raw, i);
            string idStr = JsonParser::jsonGet(obj, "id");
            string title = JsonParser::jsonGet(obj, "title");
            if (idStr.empty()) continue;

            Quiz q(stoi(idStr), title);


            size_t qPos = obj.find("\"questions\"");
            if (qPos != string::npos) {
                size_t arrStart = obj.find("[", qPos);
                if (arrStart != string::npos) {
                    size_t qi = arrStart + 1;
                    while (qi < obj.size()) {
                        JsonParser::skipWS(obj, qi);
                        if (qi >= obj.size() || obj[qi] == ']') break;
                        if (obj[qi] != '{') { qi++; continue; }

                        string qObj = JsonParser::extractObject(obj, qi);
                        string qText = JsonParser::jsonGet(qObj, "text");
                        string cIdxStr = JsonParser::jsonGet(qObj, "correctIndex");

                        vector<string> opts;
                        for (int o = 0; o < 4; o++) {
                            string opt = JsonParser::jsonGet(qObj, "option" + to_string(o));
                            if (!opt.empty()) opts.push_back(opt);
                        }

                        if (!qText.empty() && !cIdxStr.empty()) {
                            q.addQuestion(Question(qText, opts, stoi(cIdxStr)));
                        }

                        JsonParser::skipWS(obj, qi);
                        if (qi < obj.size() && obj[qi] == ',') qi++;
                    }
                }
            }
            list.push_back(q);
            JsonParser::skipWS(raw, i);
            if (i < raw.size() && raw[raw[i] == ',']) i++;
        }
        return list;
    }

    static void saveQuizzes(const vector<Quiz>& list) {
        ostringstream ss;
        ss << "[\n";
        for (size_t i = 0; i < list.size(); i++) {
            ss << "  {\n";
            ss << "    \"id\": " << list[i].getId() << ",\n";
            ss << "    \"title\": " << JsonParser::jsonStr(list[i].getTitle()) << ",\n";
            ss << "    \"questions\": [\n";
            auto qns = list[i].getQuestions();
            for (size_t j = 0; j < qns.size(); j++) {
                ss << "      {\n";
                ss << "        \"text\": " << JsonParser::jsonStr(qns[j].getText()) << ",\n";
                ss << "        \"correctIndex\": " << qns[j].getCorrectIndex();
                auto opts = qns[j].getOptions();
                for (size_t o = 0; o < opts.size(); o++) {
                    ss << ",\n        \"option" << o << "\": " << JsonParser::jsonStr(opts[o]);
                }
                ss << "\n      }";
                if (j + 1 < qns.size()) ss << ",";
                ss << "\n";
            }
            ss << "    ]\n  }";
            if (i + 1 < list.size()) ss << ",";
            ss << "\n";
        }
        ss << "]\n";
        JsonParser::writeFile("quizzes.json", ss.str());
    }

    static int nextQuizId() {
        auto list = loadQuizzes();
        int maxId = 0;
        for (const auto& q : list) {
            if (q.getId() > maxId) maxId = q.getId();
        }
        return maxId + 1;
    }

    static vector<Result> loadResults() {
        vector<Result> list;
        string raw = JsonParser::readFile("results.json");
        if (raw.empty()) return list;

        size_t i = 0; JsonParser::skipWS(raw, i);
        if (i >= raw.size() || raw[i] != '[') return list;
        i++;

        while (i < raw.size()) {
            JsonParser::skipWS(raw, i);
            if (i >= raw.size() || raw[i] == ']') break;
            if (raw[i] != '{') { i++; continue; }

            string obj = JsonParser::extractObject(raw, i);
            Result r;
            r.setUsername(JsonParser::jsonGet(obj, "username"));
            r.setQuizTitle(JsonParser::jsonGet(obj, "quizTitle"));

            string sStr = JsonParser::jsonGet(obj, "score");
            string tStr = JsonParser::jsonGet(obj, "total");
            if (!sStr.empty()) r.setScore(stoi(sStr));
            if (!tStr.empty()) r.setTotal(stoi(tStr));

            r.setDate(JsonParser::jsonGet(obj, "date"));

            if (!r.getUsername().empty()) list.push_back(r);
            JsonParser::skipWS(raw, i);
            if (i < raw.size() && raw[i] == ',') i++;
        }
        return list;
    }

    static void appendResult(const Result& r) {
        auto list = loadResults();
        list.push_back(r);

        ostringstream ss;
        ss << "[\n";
        for (size_t i = 0; i < list.size(); i++) {
            ss << "  { \"username\": " << JsonParser::jsonStr(list[i].getUsername())
                << ", \"quizTitle\": " << JsonParser::jsonStr(list[i].getQuizTitle())
                << ", \"score\": " << list[i].getScore()
                << ", \"total\": " << list[i].getTotal()
                << ", \"date\": " << JsonParser::jsonStr(list[i].getDate()) << " }";
            if (i + 1 < list.size()) ss << ",";
            ss << "\n";
        }
        ss << "]\n";
        JsonParser::writeFile("results.json", ss.str());
    }
};