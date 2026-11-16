#ifndef INPUTHELPER_H
#define INPUTHELPER_H

#include <iostream>
#include <string>
#include <cstdlib>
#include <conio.h>

using namespace std;

namespace ui {
    void clearScreen();
    void pause();
    string trim(const string& s);
    string toUpper(string s);
    bool isAllDigits(const string& s);
    bool isValidMonth(const string& s);
    bool isValidDate(const string& s);

    string readLine(const string& prompt);
    string readText(const string& prompt, bool allowEmpty);
    int readInt(const string& prompt);
    int readPositiveInt(const string& prompt);
    double readDouble(const string& prompt, double minValue, bool strictlyGreater);
    double readPositiveDouble(const string& prompt);
    double readNonNegativeDouble(const string& prompt);
    double readOptionalPositiveDouble(const string& prompt, double current);
    double readOptionalDouble(const string& prompt, double current, double minValue);
    string readDigits(const string& prompt, size_t length, bool allowEmpty);
    string readDate(const string& prompt);
    string readMonth(const string& prompt);
    bool confirm(const string& prompt);
    string readPassword(const string& prompt);
}

inline void ui::clearScreen() {
    system("cls");
}

inline void ui::pause() {
    cout << "\nNhan Enter de tiep tuc...";
    string s;
    getline(cin, s);
}

inline string ui::trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

inline string ui::toUpper(string s) {
    for (size_t i = 0; i < s.size(); i++) {
        s[i] = (char)toupper((unsigned char)s[i]);
    }
    return s;
}

inline bool ui::isAllDigits(const string& s) {
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); i++) {
        if (!isdigit((unsigned char)s[i])) return false;
    }
    return true;
}

inline bool ui::isValidMonth(const string& s) {
    if (s.size() != 7 || s[4] != '-') return false;
    if (!isAllDigits(s.substr(0, 4)) || !isAllDigits(s.substr(5, 2))) return false;
    int m = stoi(s.substr(5, 2));
    return m >= 1 && m <= 12;
}

inline bool ui::isValidDate(const string& s) {
    if (s.size() != 10 || s[7] != '-') return false;
    if (!isValidMonth(s.substr(0, 7))) return false;
    if (!isAllDigits(s.substr(8, 2))) return false;
    int d = stoi(s.substr(8, 2));
    return d >= 1 && d <= 31;
}

inline string ui::readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        cout << "\nKhong doc duoc du lieu nhap. Thoat chuong trinh." << endl;
        exit(0);
    }
    return s;
}

inline string ui::readText(const string& prompt, bool allowEmpty) {
    while (true) {
        string s = trim(readLine(prompt));
        if (s.find('|') != string::npos) {
            cout << "Khong duoc nhap ky tu '|'!" << endl;
        } else if (s.empty() && !allowEmpty) {
            cout << "Khong duoc de trong!" << endl;
        } else {
            return s;
        }
    }
}

inline int ui::readInt(const string& prompt) {
    while (true) {
        string s = trim(readLine(prompt));
        try {
            size_t pos = 0;
            int v = stoi(s, &pos);
            if (pos == s.size()) return v;
        } catch (...) {
        }
        cout << "Vui long nhap so nguyen!" << endl;
    }
}

inline int ui::readPositiveInt(const string& prompt) {
    while (true) {
        int v = readInt(prompt);
        if (v > 0) return v;
        cout << "Gia tri phai lon hon 0!" << endl;
    }
}

inline double ui::readDouble(const string& prompt, double minValue, bool strictlyGreater) {
    while (true) {
        string s = trim(readLine(prompt));
        try {
            size_t pos = 0;
            double v = stod(s, &pos);
            if (pos == s.size()) {
                if (strictlyGreater ? (v > minValue) : (v >= minValue)) return v;
                cout << "Gia tri phai " << (strictlyGreater ? "lon hon " : "tu ") << minValue << " tro len!" << endl;
                continue;
            }
        } catch (...) {
        }
        cout << "Vui long nhap mot so!" << endl;
    }
}

inline double ui::readPositiveDouble(const string& prompt) {
    return readDouble(prompt, 0, true);
}

inline double ui::readNonNegativeDouble(const string& prompt) {
    return readDouble(prompt, 0, false);
}

inline double ui::readOptionalPositiveDouble(const string& prompt, double current) {
    while (true) {
        string s = trim(readLine(prompt));
        if (s.empty()) return current;
        try {
            size_t pos = 0;
            double v = stod(s, &pos);
            if (pos == s.size() && v > 0) return v;
        } catch (...) {
        }
        cout << "Vui long nhap so lon hon 0 (hoac Enter de giu nguyen)!" << endl;
    }
}

inline double ui::readOptionalDouble(const string& prompt, double current, double minValue) {
    while (true) {
        string s = trim(readLine(prompt));
        if (s.empty()) return current;
        try {
            size_t pos = 0;
            double v = stod(s, &pos);
            if (pos == s.size()) {
                if (v >= minValue) return v;
                cout << "Gia tri phai tu " << minValue << " tro len!" << endl;
                continue;
            }
        } catch (...) {
        }
        cout << "Vui long nhap mot so (hoac Enter de giu nguyen)!" << endl;
    }
}

inline string ui::readDigits(const string& prompt, size_t length, bool allowEmpty) {
    while (true) {
        string s = trim(readLine(prompt));
        if (s.empty() && allowEmpty) return s;
        if (isAllDigits(s) && s.size() == length) return s;
        cout << "Phai gom dung " << length << " chu so!" << endl;
    }
}

inline string ui::readDate(const string& prompt) {
    while (true) {
        string s = trim(readLine(prompt));
        if (isValidDate(s)) return s;
        cout << "Ngay khong hop le (dinh dang YYYY-MM-DD, VD: 2026-10-24)!" << endl;
    }
}

inline string ui::readMonth(const string& prompt) {
    while (true) {
        string s = trim(readLine(prompt));
        if (isValidMonth(s)) return s;
        cout << "Thang khong hop le (dinh dang YYYY-MM, VD: 2026-10)!" << endl;
    }
}

inline bool ui::confirm(const string& prompt) {
    string s = trim(readLine(prompt + " (y/n): "));
    return s == "y" || s == "Y";
}

inline string ui::readPassword(const string& prompt) {
    cout << prompt;
    string pw;
    char c;
    while ((c = _getch()) != '\r') {
        if (c == '\b') {
            if (!pw.empty()) {
                pw.pop_back();
                cout << "\b \b";
            }
        } else {
            pw += c;
            cout << '*';
        }
    }
    cout << endl;
    return pw;
}

#endif