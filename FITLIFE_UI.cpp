// g++ -std=c++11 FITLIFE_UI.cpp -o fitlife
// .\fitlife.exe


#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <chrono>
#include <thread>
#include <iomanip>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
#include <io.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#endif
using namespace std;


namespace term {
enum Key { NONE = 0, UP = 1000, DOWN, ENTER, ESC };

bool ansi = true;         
bool tty = false;        

inline bool init() {       
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    bool console = GetConsoleMode(h, &mode) != 0;
    if (console) ansi = SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
    DWORD inputMode = 0;
    bool inputConsole = GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &inputMode) != 0;
    tty = console && inputConsole;
    return SetConsoleOutputCP(CP_UTF8) != 0;
#else
    tty = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
    return true;
#endif
}
inline bool interactive() { return tty && ansi; }
inline void sleep(int ms) {
#ifdef _WIN32
    Sleep(ms);     
#else
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
#endif
}

inline int height() {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
        return info.srWindow.Bottom - info.srWindow.Top + 1;
#else
    winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_row > 0) return size.ws_row;
#endif
    return 30;
}

inline int readKey(int timeoutMs = -1) {
    std::cout << std::flush;
#ifdef _WIN32
    for (int waited = 0; timeoutMs >= 0 && !_kbhit(); waited += 15) {
        if (waited >= timeoutMs) return NONE;
        sleep(15);
    }
    int c = _getch();
    if (c == 0 || c == 224) {
        int code = _getch();
        return code == 72 ? UP : code == 80 ? DOWN : NONE;
    }
    if (c == 3) std::exit(0);
    if (c == 13) return ENTER;
    if (c == 27) return ESC;
    return c;
#else
    termios old{}, raw{};
    tcgetattr(STDIN_FILENO, &old);
    raw = old;
    raw.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    int key = NONE;
    fd_set set;
    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);
    timeval tv{timeoutMs / 1000, (timeoutMs % 1000) * 1000};
    if (select(STDIN_FILENO + 1, &set, nullptr, nullptr, timeoutMs < 0 ? nullptr : &tv) > 0) {
        char b[8];
        int n = (int)read(STDIN_FILENO, b, sizeof b);
        if (n <= 0) { tcsetattr(STDIN_FILENO, TCSANOW, &old); std::exit(0); }
        if (n >= 3 && b[0] == 27) key = b[2] == 'A' ? UP : b[2] == 'B' ? DOWN : NONE;
        else key = b[0] == '\n' || b[0] == '\r' ? (int)ENTER : b[0] == 27 ? (int)ESC : (int)(unsigned char)b[0];
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &old);
    return key;
#endif
}
}

namespace ui {
using std::cout;

bool useColor = true;
bool useUnicode = true;
const int WIDTH = 76;
bool animations = true;

const char* const CYAN    = "\033[38;5;51m";    
const char* const GREEN   = "\033[38;5;87m";   
const char* const YELLOW  = "\033[38;5;117m";  
const char* const RED     = "\033[1;38;5;75m";  
const char* const MAGENTA = "\033[38;5;111m";  
const char* const WHITE   = "\033[38;5;195m";  
const char* const BLUE    = "\033[38;5;33m";  
const char* const BANNER  = "\033[1;38;5;231;48;5;25m";  

inline void init() {
    useUnicode = term::init();
    useColor = term::ansi;
}
inline bool animate() { return animations && term::interactive(); }
inline string paint(const string& color, const string& text) {
    return useColor ? color + text + "\033[0m" : text;
}
inline string glyph(const char* unicode, const char* ascii) { return useUnicode ? unicode : ascii; }
inline void line(const string& color, const string& text) { cout << "  " << paint(color, text) << "\n"; }
inline void info(const string& text) { line(WHITE, text); }
inline string repeat(const string& s, int n) { string r; for (int i = 0; i < n; ++i) r += s; return r; }
inline string fit(string s, std::size_t w) {          
    if (s.size() > w) s = s.substr(0, w - 2) + "..";
    return s + string(w - s.size(), ' ');
}
inline string center(const string& s, int w = WIDTH) {  
    int left = (int)s.size() < w ? (w - (int)s.size()) / 2 : 0;
    return fit(string(left, ' ') + s, w);
}
inline string horizontal(int n) { return repeat(glyph("\u2500", "-"), n); }
inline void clearScreen() { if (term::ansi) cout << "\033[2J\033[3J\033[H"; else cout << "\n\n"; }
inline void printDivider(const char* color = BLUE) { line(color, repeat(glyph("\u2501", "="), WIDTH)); }
inline void boxTop()    { line(BLUE, glyph("\u256D", "+") + horizontal(WIDTH - 2) + glyph("\u256E", "+")); }
inline void boxMiddle() { line(BLUE, glyph("\u251C", "+") + horizontal(WIDTH - 2) + glyph("\u2524", "+")); }
inline void boxBottom() { line(BLUE, glyph("\u2570", "+") + horizontal(WIDTH - 2) + glyph("\u256F", "+")); }
inline void boxRow(const string& text, const char* color) {
    string side = paint(BLUE, glyph("\u2502", "|"));
    cout << "  " << side << " " << paint(color, fit(text, WIDTH - 4)) << " " << side << "\n";
}
inline void printLogo() {
    
    const char* art[] = {
        "#####  ###  #####  #      ###  #####  #####",
        "#       #     #    #       #   #      #    ",
        "####    #     #    #       #   ####   #### ",
        "#       #     #    #       #   #      #    ",
        "#      ###    #    #####  ###  #      #####"};
    const char* shades[] = {CYAN, "\033[38;5;45m", "\033[38;5;39m", "\033[38;5;33m", "\033[38;5;27m"};
    cout << "\n";
    for (int i = 0; i < 5; ++i) {
        string row;
        for (const char* c = art[i]; *c; ++c) row += *c == '#' ? glyph("\u2588", "#") : string(1, *c);
        line(shades[i], string((WIDTH - 43) / 2, ' ') + row);
    }
    cout << "\n";
    line(BANNER, center("Your Personal Health & Fitness Companion"));
    cout << "\n";
}
inline void printHeader(const string& title) {
    clearScreen();
    cout << "\n";
    line(BANNER, center("F I T L I F E"));
    boxTop();
    boxRow(center(title, WIDTH - 4), CYAN);
    boxBottom();
    cout << "\n";
}
inline void section(const string& title) {
    cout << "\n";
    line(CYAN, glyph("\u258C ", "> ") + title);
    line(BLUE, horizontal(WIDTH));
}

vector<string> logs;
inline void log(const string& m) {
    logs.push_back(m);
    if (logs.size() > 3) logs.erase(logs.begin());
}
inline void printSuccess(const string& m) { log("[OK] " + m); line(GREEN, glyph("\u2714 ", "") + "[OK] " + m); }
inline void printError(const string& m)   { log("[ERROR] " + m); line(RED, glyph("\u2716 ", "") + "[ERROR] " + m); }
inline void printWarning(const string& m) { log("[!] " + m); line(YELLOW, glyph("\u25B2 ", "") + "[!] " + m); }

struct Row {
    string text;                         
    int width;                           
};
inline Row row(const string& color, const string& s) { return {paint(color, s), (int)s.size()}; }
inline Row barRow(const string& label, int percent, const string& note, int size = 14) {
    int p = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    int filled = p * size / 100;
    return {paint(WHITE, label) + paint(CYAN, repeat(glyph("\u2588", "#"), filled)) +
            paint(BLUE, repeat(glyph("\u2591", "."), size - filled)) + paint(WHITE, note),
            (int)label.size() + size + (int)note.size()};
}
using Panel = vector<string>;
inline Panel panel(const string& title, const vector<Row>& rows, int width, std::size_t height = 0) {
    Panel out;
    string t = title.empty() ? "" : " " + title + " ";
    out.push_back(paint(BLUE, glyph("\u256D", "+") + horizontal(1)) + paint(CYAN, t) +
                  paint(BLUE, horizontal(width - 3 - (int)t.size()) + glyph("\u256E", "+")));
    string side = paint(BLUE, glyph("\u2502", "|"));
    for (std::size_t i = 0; i < rows.size() || i < height; ++i) {
        Row r = i < rows.size() ? rows[i] : Row{"", 0};
        out.push_back(side + " " + r.text + string(width - 4 > r.width ? width - 4 - r.width : 0, ' ') + " " + side);
    }
    out.push_back(paint(BLUE, glyph("\u2570", "+") + horizontal(width - 2) + glyph("\u256F", "+")));
    return out;
}
inline Panel beside(const Panel& a, const Panel& b, int widthA) {
    Panel out;
    for (std::size_t i = 0; i < a.size() || i < b.size(); ++i)
        out.push_back((i < a.size() ? a[i] : string(widthA, ' ')) + " " + (i < b.size() ? b[i] : ""));
    return out;
}
inline void show(const Panel& p) { for (const string& l : p) cout << "  " << l << "\033[K\n"; }
inline Panel logPanel() {
    vector<Row> rows;
    for (const string& m : logs) rows.push_back(row(WHITE, fit(m, WIDTH - 4)));
    return panel("LOGS", rows, WIDTH, 3);
}

inline vector<string> wrap(string s, std::size_t w) {
    vector<string> out;
    while (s.size() > w) {
        std::size_t cut = s.rfind(' ', w);
        if (cut == string::npos || cut == 0) cut = w;
        out.push_back(s.substr(0, cut));
        s = s.substr(s[cut] == ' ' ? cut + 1 : cut);
    }
    out.push_back(s);
    return out;
}
inline void card(const string& title, const vector<string>& rows, const char* color = CYAN) {
    boxTop();
    boxRow(title, color);
    boxMiddle();
    for (const string& r : rows)
        for (const string& part : wrap(r, WIDTH - 4)) boxRow(part, WHITE);
    boxBottom();
}
inline void printProgressBar(const string& label, int percent, const string& note) {
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    int filled = (percent + 2) / 5;                
    for (int f = animate() ? 0 : filled; f <= filled; ++f) {
        cout << "\r  " << paint(WHITE, fit(label, 20))
             << paint(CYAN, repeat(glyph("\u2588", "#"), f))
             << paint(BLUE, repeat(glyph("\u2591", "."), 20 - f))
             << " " << paint(WHITE, note) << std::flush;
        if (f < filled) term::sleep(10);
    }
    cout << "\n";
}
inline void spinner(const string& text, int ms) {
    if (!animate()) return;
    const char* u[] = {"\u280B","\u2819","\u2839","\u2838","\u283C","\u2834","\u2826","\u2827"};
    const char* a[] = {"|","/","-","\\"};
    for (int t = 0; t * 60 < ms; ++t) {
        cout << "\r  " << paint(CYAN, useUnicode ? u[t % 8] : a[t % 4]) << " " << paint(WHITE, text) << std::flush;
        term::sleep(60);
    }
    cout << "\r\033[K";
    line(CYAN, glyph("\u2714 ", "* ") + text);
}
inline void splash() {
    if (!animate()) return;
    clearScreen();
    printLogo();
    const char* steps[] = {"Loading user profiles", "Building exercise tree", "Preparing decision tree", "Ready"};
    for (int i = 1; i <= 40; ++i) {
        cout << "\r  " << paint(CYAN, repeat(glyph("\u2588", "#"), i)) << paint(BLUE, repeat(glyph("\u2591", "."), 40 - i))
             << " " << paint(WHITE, fit(to_string(i * 100 / 40) + "%  " + steps[(i - 1) / 10], 32)) << std::flush;
        term::sleep(35);
    }
    term::sleep(250);
}

inline void printMenu(const vector<string>& items, const string& zero = "Back") {
    cout << "\n";
    boxTop();
    for (std::size_t i = 0; i < items.size(); ++i) {
        string number = to_string(i + 1);
        boxRow(string(number.size() < 2 ? " " : "") + "[" + number + "]  " + items[i], WHITE);
    }
    boxMiddle();
    boxRow(" [0]  " + zero, YELLOW);
    boxBottom();
    cout << "\n";
}

inline string readLine(const string& prompt) {
    cout << "  " << paint(CYAN, glyph("\u25B8 ", "> ") + prompt + ": ") << std::flush;
    string s;
    if (!std::getline(std::cin, s)) { cout << "\n"; std::exit(0); }   
    std::size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == string::npos ? "" : s.substr(a, b - a + 1);
}
inline string readText(const string& prompt, std::size_t maxLen = 60) {
    while (true) {
        string s = readLine(prompt);
        if (!s.empty() && s.size() <= maxLen && s.find('|') == string::npos) return s;
        printError("Enter 1-" + to_string(maxLen) + " characters (the '|' symbol is not allowed).");
    }
}
inline double readNumber(const string& prompt, double lo, double hi) {
    while (true) {
        string s = readLine(prompt);
        try {
            std::size_t used = 0;
            double v = std::stod(s, &used);
            if (used == s.size() && v >= lo && v <= hi) return v;
        } catch (...) {}
        printError("Enter a number from " + to_string((int)lo) + " to " + to_string((int)hi) + ".");
    }
}
inline int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        double v = readNumber(prompt, lo, hi);
        if (v == (int)v) return (int)v;
        printError("Enter a whole number.");
    }
}

inline int select(const vector<string>& items, const string& zero, const Panel& side = Panel(),
                  const string& title = "MENU", bool showLogs = true) {
    const int n = (int)items.size();
    const bool back = !zero.empty();
    const bool bKey = zero == "Back" || zero == "Cancel" || zero == "Stop session";
    if (!term::interactive()) {            
        show(side);
        for (int i = 0; i < n; ++i) info("[" + to_string(i + 1) + "] " + items[i]);
        if (back) info("[0] " + zero);
        while (true) {
            string typed = readLine(bKey ? "Select (B = back)" : "Select");
            if (bKey && (typed == "b" || typed == "B")) return 0;
            try {
                std::size_t used = 0;
                int v = std::stoi(typed, &used);
                if (used == typed.size() && v >= (back ? 0 : 1) && v <= n) return v;
            } catch (...) {}
            printError("Enter a number from " + to_string(back ? 0 : 1) + " to " + to_string(n) + ".");
        }
    }
    const string keys = "123456789abcdefg";
    const int w = side.empty() ? WIDTH : 40;
    int at = 0, drawn = 0;
    cout << "\033[?25l";                 
    while (true) {
        vector<Row> rows;
        const int total = n + (back ? 1 : 0);
        for (int i = 0; i < total; ++i) {
            string key = i < n ? string(1, keys[i]) : (bKey ? "b" : "q");
            string text = fit((i == at ? "> " : "  ") + key + "  " + (i < n ? items[i] : zero), w - 4);
            rows.push_back(row(i == at ? BANNER : i < n ? WHITE : YELLOW, text));
        }
        Panel block = panel(title, rows, w);
        if (!side.empty()) block = beside(block, side, w);
        block.push_back(paint(BLUE, (bKey ? "up/down move   enter select   B = back   or press the key shown" : "up/down move   enter select   or press the key shown")));
        if (showLogs) for (const string& l : logPanel()) block.push_back(l);
        if (drawn) cout << "\033[" << drawn << "A";
        show(block);
        drawn = (int)block.size();
        int k = term::readKey();
        int pick = -1;
        if (k == term::UP) at = (at + total - 1) % total;
        else if (k == term::DOWN) at = (at + 1) % total;
        else if (k == term::ENTER || k == ' ') pick = at < n ? at + 1 : 0;
        else if (back && (k == 'q' || k == '0' || k == term::ESC || (bKey && (k == 'b' || k == 'B')))) pick = 0;
        else if (k > 0 && k < 128 && keys.find((char)k) < (std::size_t)n) pick = (int)keys.find((char)k) + 1;
        if (pick >= 0) { cout << "\033[?25h"; return pick; }
    }
}
inline int choose(const string& title, const vector<string>& options) {  
    return select(options, "", Panel(), title, false) - 1;
}
inline int menu(const string& title, const vector<string>& items, const string& zero = "Back") {
    printHeader(title);
    return select(items, zero);
}
inline bool confirm(const string& prompt) { string s = readLine(prompt + " (y/n)"); return s == "y" || s == "Y"; }
inline void pauseScreen() {
    cout << "\n";
    if (!term::interactive()) { readLine("Press ENTER to continue"); return; }
    line(BANNER, " Press any key to continue ");
    term::readKey();
}
}

#include "FITLIFE_DSA.cpp"

void showLine(const string& text, int style) {
    const char* color = style == STYLE_GOOD ? ui::GREEN
                      : style == STYLE_WARN ? ui::YELLOW
                      : style == STYLE_TITLE ? ui::CYAN
                      : style == STYLE_ACCENT ? ui::MAGENTA : ui::WHITE;
    for (const string& part : ui::wrap(text, ui::WIDTH - 4)) ui::line(color, part);
}

void uiHeader(const string& title) { ui::printHeader(title); }
void uiSection(const string& title) { ui::section(title); }
void uiSuccess(const string& message) { ui::printSuccess(message); }
void uiError(const string& message) { ui::printError(message); }
void uiWarning(const string& message) { ui::printWarning(message); }
void uiInfo(const string& message) { ui::info(message); }
void uiCard(const string& title, const vector<string>& rows, int style) {
    ui::card(title, rows, style == STYLE_GOOD ? ui::GREEN : style == STYLE_ACCENT ? ui::MAGENTA : ui::CYAN);
}
int uiMenu(const string& title, const vector<string>& items) { return ui::menu(title, items); }
int uiSelect(const vector<string>& items, const string& zero, const string& title, bool showLogs) {
    return ui::select(items, zero, ui::Panel(), title, showLogs);
}
string uiReadLine(const string& prompt) { return ui::readLine(prompt); }
string uiReadText(const string& prompt, int maxLen) { return ui::readText(prompt, maxLen); }
int uiReadInt(const string& prompt, int lo, int hi) { return ui::readInt(prompt, lo, hi); }
void uiPause() { ui::pauseScreen(); }

int uiAskChoice(const string& heading, int step, int total,
                const string& question, const vector<string>& options) {
    ui::printHeader(heading + "  " + to_string(step) + "/" + to_string(total));
    ui::printProgressBar("Progress", (step - 1) * 100 / total, "");

    return ui::select(options, "Cancel", ui::Panel(), question, false);
}

string memberTag(int number) {
    static const char* names[] = {"", "", "", "", ""};
    string tag = "Member " + to_string(number);
    if (number >= 1 && number <= 4 && names[number][0] != '\0')
        tag += string(" (") + names[number] + ")";
    return tag;
}

vector<string> toList(const string items[], int n) {
    vector<string> v;
    for (int i = 0; i < n; i++) v.push_back(items[i]);
    return v;
}

int askChoice(int step, int total, const string& question, const vector<string>& options) {
    ui::printHeader("PROFILE SETUP " + to_string(step) + "/" + to_string(total));
    ui::printProgressBar("Progress", (step - 1) * 100 / total, "");
    return ui::choose(question, options);
}

vector<string> profileRows(const UserProfile& u) {
    return {"User ID      : " + to_string(u.id),
            "Name         : " + u.name,
            "Age          : " + to_string(u.age),
            "Height/Weight: " + to_string((int)u.height) + " cm / " + to_string((int)u.weight) + " kg",
            "Goal         : " + goals[u.choice[0]],
            "Experience   : " + levels[u.choice[1]],
            "Environment  : " + places[u.choice[2]],
            "Equipment    : " + equipmentNames[u.choice[3]],
            "Workout days : " + dayNames[u.choice[4]],
            "Duration     : " + durationNames[u.choice[5]],
            "Style        : " + styles[u.choice[6]],
            "Limitation   : " + limits[u.limitation]};
}

void profileSetup(UserProfile &u) {
    ui::printHeader("PROFILE SETUP");
    u.name = ui::readText("Name", 30);
    u.id = nextUserId++;
    u.age = ui::readInt("Age (10-100)", 10, 100);
    u.height = ui::readNumber("Height in cm", 100, 250);
    u.weight = ui::readNumber("Weight in kg", 30, 300);
    u.choice[0] = askChoice(1, 8, "Fitness goal", toList(goals, 5));
    u.choice[1] = askChoice(2, 8, "Experience", toList(levels, 3));
    u.choice[2] = askChoice(3, 8, "Environment", toList(places, 2));
    u.choice[3] = askChoice(4, 8, "Equipment", toList(equipmentNames, 4));
    u.choice[4] = askChoice(5, 8, "Workout days", toList(dayNames, 5));
    u.choice[5] = askChoice(6, 8, "Duration", toList(durationNames, 4));
    u.choice[6] = askChoice(7, 8, "Workout style", toList(styles, 4));
    u.limitation = askChoice(8, 8, "Physical limitation", toList(limits, 5));
    u.preferences = "Saved";
    u.plan = "Not generated";
}

void registerUser() {
    ui::printHeader("CREATE ACCOUNT");
    if (userCount >= MAX_USERS) {
        ui::printError("User storage full.");
        ui::pauseScreen();
        return;
    }
    UserProfile u;
    profileSetup(u);
    users[userCount++] = u;
    currentUser = u;
    loggedIn = 1;
    saveUsers();
    ui::printHeader("ACCOUNT CREATED");
    ui::card("WELCOME, " + u.name, {"Your User ID is: " + to_string(u.id),
                                    "Remember it. You need it to log in next time."}, ui::GREEN);
    ui::pauseScreen();
}

int loginUser() {
    ui::printHeader("LOG IN");
    ui::info("Demo user ID: 1");
    int id = ui::readInt("Enter your User ID", 1, 999999);
    int idx = findUser(id);
    if (idx < 0) {
        ui::printError("Account not found.");
        ui::pauseScreen();
        return 0;
    }
    currentUser = users[idx];
    loggedIn = 1;
    ui::printSuccess("Welcome, " + currentUser.name + "!");
    ui::pauseScreen();
    return 1;
}

void updateProfile() {
    if (loggedIn == 0) return;
    int ch = ui::select({"Update age and body measurements", "Re-enter all preferences"}, "Cancel",
                        ui::Panel(), "UPDATE PROFILE", false);
    if (ch == 0) return;
    if (ch == 1) {
        currentUser.age = ui::readInt("Age (10-100)", 10, 100);
        currentUser.height = ui::readNumber("Height in cm", 100, 250);
        currentUser.weight = ui::readNumber("Weight in kg", 30, 300);
    } else {
        int savedId = currentUser.id;
        profileSetup(currentUser);
        currentUser.id = savedId;
    }
    int idx = findUser(currentUser.id);
    if (idx >= 0) users[idx] = currentUser;
    saveUsers();
    ui::printSuccess("Profile updated.");
}

void displayOptionsMenu() {
    while (true) {
        int c = ui::menu("DISPLAY OPTIONS", {string("Colors: ") + (ui::useColor ? "ON" : "OFF"),
                                             string("Unicode symbols: ") + (ui::useUnicode ? "ON" : "OFF"),
                                             string("Animations: ") + (ui::animations ? "ON" : "OFF")});
        if (c == 0) return;
        if (c == 1) ui::useColor = !ui::useColor;
        else if (c == 2) ui::useUnicode = !ui::useUnicode;
        else ui::animations = !ui::animations;
    }
}

void profileMenu() {
    ui::printHeader("USER PROFILE");
    ui::card("YOUR PROFILE", profileRows(currentUser));
    ui::pauseScreen();
}

void settingsMenu() {
    while (loggedIn == 1) {
        int ch = ui::menu("SETTINGS", {"Update profile", "Delete account", "Logout", "Display options"});
        if (ch == 0) break;
        if (ch == 1) {
            updateProfile();
            ui::pauseScreen();
        } else if (ch == 2) {
            if (ui::confirm("Delete your account permanently")) {
                deleteAccount();
                ui::printSuccess("Account deleted.");
                ui::pauseScreen();
                break;
            }
        } else if (ch == 3) {
            loggedIn = 0;
            ui::log("[OK] Logged out.");
            break;
        } else if (ch == 4) {
            displayOptionsMenu();
        }
    }
}

void demoMenu() {
    while (true) {
        int c = ui::menu("DSA DEMONSTRATIONS", {
            memberTag(1) + " - Decision Tree",
            memberTag(1) + " - Stack",
            memberTag(2) + " - Binary Search Tree",
            memberTag(2) + " - Queue",
            memberTag(3) + " - General Tree",
            memberTag(3) + " - Doubly Linked List"});
        if (c == 0) return;
        if (c == 1) decisionTreeScreen();
        if (c == 2) stackScreen();
        if (c == 3) exerciseLibraryMenu();
        if (c == 4) workoutMenu();
        if (c == 5) treeMenu();
        if (c == 6) historyMenu();
    }
}

ui::Panel statusPanel() {
    if (!loggedIn)
        return ui::panel("GET STARTED", {ui::row(ui::CYAN, "Welcome to FitLife!"), ui::row(ui::WHITE, ""),
                         ui::row(ui::WHITE, "1. Register or log in"), ui::row(ui::WHITE, "2. Get your plan"),
                         ui::row(ui::WHITE, "3. Do your workout"), ui::row(ui::WHITE, "4. Track progress")}, 35, 11);
    Stats s = userStats(currentUser.id);
    int rate = s.total ? s.done * 100 / s.total : 0;
    return ui::panel("DASHBOARD", {ui::row(ui::CYAN, ui::fit("Hi, " + currentUser.name, 31)),
                     ui::row(ui::WHITE, ui::fit("Goal : " + goals[currentUser.choice[0]], 31)),
                     ui::row(ui::WHITE, ui::fit("Level: " + levels[currentUser.choice[1]], 31)),
                     ui::row(ui::WHITE, ui::fit("Plan : " + currentUser.plan, 31)),
                     ui::row(ui::WHITE, ""),
                     ui::barRow("Rate  ", rate, " " + to_string(rate) + "%", 18),
                     ui::row(ui::WHITE, ""),
                     ui::row(ui::WHITE, "Sessions : " + to_string(s.sessions)),
                     ui::row(ui::WHITE, "Minutes  : " + to_string(s.minutes)),
                     ui::row(ui::WHITE, "Calories : " + to_string(s.calories) + " (est.)")}, 35, 11);
}

void mainMenu() {
    while (loggedIn == 1) {
        ui::clearScreen();
        cout << "\n";
        ui::line(ui::BANNER, ui::center("F I T L I F E   -   Your Personal Health & Fitness Companion"));
        cout << "\n";
        int ch = ui::select({"Fitness Recommendations", "Workout Manager", "Exercise Library", "Workout History",
                             "Fitness Categories", "User Profile", "Settings",
                             "DSA Demonstrations"}, "Logout", statusPanel(), "MAIN MENU");
        if (ch == 1) recommendationMenu();
        else if (ch == 2) workoutMenu();
        else if (ch == 3) exerciseLibraryMenu();
        else if (ch == 4) historyMenu();
        else if (ch == 5) treeMenu();
        else if (ch == 6) profileMenu();
        else if (ch == 7) settingsMenu();
        else if (ch == 8) demoMenu();
        else if (ch == 0) {
            loggedIn = 0;
            ui::log("[OK] Logged out.");
        }
    }
}

int main() {
    ui::init();
#ifdef _WIN32
    system("if not exist data mkdir data");
#else
    system("mkdir -p data");
#endif

    loadUsers();
    loadExercises();
    loadHistory();
    buildFitnessTree();
    buildDecisionTree();

    ui::splash();
    ui::log("FitLife started. " + to_string(exerciseCount) + " exercises loaded.");

    while (true) {
        ui::clearScreen();
        ui::printLogo();
        int ch = ui::select({"Log in", "Register (create new account)", "Display options"}, "Exit",
                            statusPanel(), "WELCOME");
        if (ch == 1) {
            if (loginUser() == 1) mainMenu();
        } else if (ch == 2) {
            registerUser();
            if (loggedIn == 1) mainMenu();
        } else if (ch == 3) {
            displayOptionsMenu();
        } else {
            break;
        }
    }

    saveUsers();
    saveExercises();
    saveHistory();
    clearRecommendationStack();
    clearWorkoutQueue();
    deleteDecisionTree(decisionRoot);
    deleteFitnessTree(fitnessRoot);
    destroyBST(exerciseRoot);

    ui::printSuccess("Stay strong. Thank you for using FitLife!");
    return 0;
}
