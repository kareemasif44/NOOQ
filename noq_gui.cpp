// ============================================================
//  NOQ - Event and Movie Ticket Booking with QR Verification (UOL)
//  GUI VERSION - colourful "gen z" look (Windows API, no extra libraries)
//
//  Uses: classes, inheritance, file handling, arrays, for loops, functions.
//  Features: events AND movies with show times, wallet points,
//            login rules (username letters only, strong password),
//            login lock after 3 wrong passwords, fake-ticket detection.
//  NO vectors.
//
//  HOW TO RUN IN DEV-C++:
//   1. File > New > Source File, paste this whole file, save as noq_gui.cpp
//      (or: File > New > Project > Windows Application, paste into main.cpp)
//   2. Press F11 (Compile & Run)   - no linker settings needed
//  Logins:  admin / Admin@123 (Organizer)    gate / Gate@123 (Scanner)
//
//  Files made automatically:
//    users.txt  events.txt  tickets.txt  scan_log.txt  wallet_log.txt
//    login_attempts.txt  login_log.txt  sales_report.txt  ticket_T1001.txt ...
// ============================================================
#undef UNICODE
#undef _UNICODE
#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#include <string>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <ctime>
#include <cstdlib>
#include <cctype>
using namespace std;

const int MAX_USERS    = 100;
const int MAX_EVENTS   = 100;        // events + movie shows together
const int MAX_TICKETS  = 500;
const int MAX_ATTEMPTS = 3;          // wrong passwords allowed before the account is locked

// ---------- login rules (change these if you like) ----------
const int  MIN_USERNAME_LENGTH = 3;
const int  MAX_USERNAME_LENGTH = 15;
const int  MIN_PASSWORD_LENGTH = 8;
const bool ALLOW_NUMBERS_IN_USERNAME = false;   // false = username must be letters only

// ---------- wallet rules (change these numbers if you like) ----------
const int WELCOME_POINTS = 100;      // given once when an attendee registers
const int ATTEND_POINTS  = 20;       // given when the ticket is scanned at the gate
const int RS_PER_POINT   = 10;       // every Rs 10 paid in cash earns 1 point
                                     // spending: 1 point = Rs 1 discount

// ---------- the colour palette (R, G, B) ----------
const COLORREF COL_BG       = RGB(22, 10, 46);      // deep purple window
const COLORREF COL_EDIT     = RGB(48, 30, 92);      // text boxes
const COLORREF COL_OUT      = RGB(12, 6, 28);       // big output box
const COLORREF COL_PINK     = RGB(255, 79, 163);
const COLORREF COL_CYAN     = RGB(25, 227, 255);
const COLORREF COL_LIME     = RGB(182, 255, 59);
const COLORREF COL_PURPLE   = RGB(139, 92, 255);
const COLORREF COL_ORANGE   = RGB(255, 162, 74);
const COLORREF COL_DARKPURP = RGB(80, 48, 140);
const COLORREF COL_WHITE    = RGB(255, 255, 255);
const COLORREF COL_LAVENDER = RGB(214, 200, 255);   // normal labels
const COLORREF COL_MUTED    = RGB(150, 132, 200);   // small hints
const COLORREF COL_MINT     = RGB(124, 255, 214);   // text in the output box
const COLORREF COL_GREEN    = RGB(80, 255, 140);
const COLORREF COL_RED      = RGB(255, 84, 112);

// ---------- numbers that identify each control (box, button...) on screen ----------
#define CTL_BANNER      100
#define CTL_USER        101
#define CTL_PASS        102
#define CTL_NAME        103
#define CTL_TITLE       104
#define CTL_TAGLINE     105
#define CTL_HINT        106
#define CTL_HINT_USER   107
#define CTL_HINT_PASS   108
#define CTL_LOGIN       110
#define CTL_GOREGISTER  111
#define CTL_CREATEACC   112
#define CTL_BACK        113
#define CTL_LOGOUT      114
#define CTL_OUTPUT      120
#define CTL_SHOWID      122
#define CTL_TYPE        123
#define CTL_POINTS      124
#define CTL_QR          125
#define CTL_RESULT      126
#define CTL_EVENTS      130
#define CTL_MOVIES      131
#define CTL_MYTICKETS   132
#define CTL_MYWALLET    133
#define CTL_DETAILS     134
#define CTL_BOOK        135
#define CTL_SALES       140
#define CTL_SCANLOG     141
#define CTL_LOCKED      142
#define CTL_UNLOCKNAME  143
#define CTL_UNLOCK      144
#define CTL_KIND        150
#define CTL_F_NAME      151
#define CTL_F_DATE      152
#define CTL_F_TIME      153
#define CTL_F_VENUE     154
#define CTL_F_PRICE     155
#define CTL_F_SEATS     156
#define CTL_F_GENRE     157
#define CTL_F_LANG      158
#define CTL_F_LENGTH    159
#define CTL_ADD         160
#define CTL_SCAN        161

// ---------- global variables used by the window ----------
HWND hwndMain = NULL;
HINSTANCE hInst = NULL;
HFONT fontNormal = NULL, fontBold = NULL, fontBanner = NULL;
HFONT fontTitle = NULL, fontBig = NULL, fontMono = NULL;
HBRUSH brushBg = NULL, brushEdit = NULL, brushOut = NULL;
string currentUser = "", currentName = "", currentRole = "";
string message = "";                 // text result of the last action
ostringstream display;               // text shown in the big output box
int defaultButton = 0;               // button pressed when the user hits ENTER
string scanHistory = "";             // scans done on the scanner screen
string bannerLeft = "", bannerRight = "";          // text drawn on the colourful top bar
COLORREF resultColor = COL_MUTED;                  // colour of the scan result line
COLORREF hintUserColor = COL_MUTED, hintPassColor = COL_MUTED;

// ============================================================
//  1. SMALL HELPER FUNCTIONS
// ============================================================

string toText(long number) {
    stringstream ss;
    ss << number;
    return ss.str();
}

// changes letters to capitals so "e1" works the same as "E1"
string toUpper(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        s[i] = (char)toupper((unsigned char)s[i]);
    }
    return s;
}

// our files use commas between fields, so typed commas become spaces
string removeCommas(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] == ',') s[i] = ' ';
    }
    return s;
}

// removes spaces at the start and end
string trim(string s) {
    int len = (int)s.length();
    int start = 0;
    for (start = 0; start < len && s[start] == ' '; start++) { }
    int last = len;
    for (last = len; last > start && s[last - 1] == ' '; last--) { }
    return s.substr(start, last - start);
}

// gives piece number "which" (0,1,2...) of a line like  a,b,c
string getPart(string line, int which) {
    string piece = "";
    int current = 0;
    for (int i = 0; i < (int)line.length(); i++) {
        if (line[i] == ',') {
            if (current == which) return piece;
            current++;
            piece = "";
        } else {
            piece += line[i];
        }
    }
    if (current == which) return piece;
    return "";
}

// turns typed text into a number from low to high, or gives -1 if it is not valid
int toNumber(string text, int low, int high) {
    if (text == "") return -1;
    for (int i = 0; i < (int)text.length(); i++) {
        if (!isdigit((unsigned char)text[i])) return -1;
    }
    if (text.length() > 9) return -1;
    int n = atoi(text.c_str());
    if (n < low || n > high) return -1;
    return n;
}

// is the text a date like 2026-12-20 ?
bool validDate(string d) {
    if (d.length() != 10) return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) {
            if (d[i] != '-') return false;
        } else if (!isdigit((unsigned char)d[i])) {
            return false;
        }
    }
    int month = atoi(d.substr(5, 2).c_str());
    int day = atoi(d.substr(8, 2).c_str());
    return (month >= 1 && month <= 12 && day >= 1 && day <= 31);
}

// is the text a time like 18:30 (24-hour clock) ?
bool validTime(string t) {
    if (t.length() != 5) return false;
    for (int i = 0; i < 5; i++) {
        if (i == 2) {
            if (t[i] != ':') return false;
        } else if (!isdigit((unsigned char)t[i])) {
            return false;
        }
    }
    int hours = atoi(t.substr(0, 2).c_str());
    int minutes = atoi(t.substr(3, 2).c_str());
    return (hours <= 23 && minutes <= 59);
}

// cuts long text so tables stay neat
string fit(string s, int width) {
    if ((int)s.length() <= width) return s;
    return s.substr(0, width - 2) + "..";
}

// draws a line like ------------------ in the output box
void printLine(int length) {
    for (int i = 0; i < length; i++) display << "-";
    display << "\n";
}

// ANTI-FRAUD: the security code is made from the ticket ID + a secret word.
// Nobody can create a valid fake ticket without knowing the secret.
string makeCode(string ticketId) {
    string text = ticketId + "noq_secret_2026";
    unsigned int total = 7;
    for (int i = 0; i < (int)text.length(); i++) {
        total = total * 31 + text[i];
    }
    return toText(total % 100000);           // 5 digit code
}

// this is what the QR code would contain, e.g.  T1001-48213
string makeQR(string ticketId) {
    return ticketId + "-" + makeCode(ticketId);
}

// every scan and security event is saved in scan_log.txt
void writeLog(string text) {
    ofstream out("scan_log.txt", ios::app);
    out << text << "\n";
    out.close();
}

// current date and time as text, e.g. 2026-12-14 21:03:11
string getTime() {
    time_t now = time(0);
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return string(buffer);
}

// every login / register event is saved in login_log.txt
void writeLoginLog(string text) {
    ofstream out("login_log.txt", ios::app);
    out << getTime() << " | " << text << "\n";
    out.close();
}

// ---------- LOGIN RULES ----------
bool isLetterChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

// a special character is any visible symbol (like @ # $ ! ?) - not a letter, number, space or comma
bool isSpecialChar(char c) {
    return c > 32 && c < 127 && !isLetterChar(c) && !isDigitChar(c) && c != ',';
}

bool passwordHasLetter(string p) {
    for (int i = 0; i < (int)p.length(); i++) {
        if (isLetterChar(p[i])) return true;
    }
    return false;
}

bool passwordHasNumber(string p) {
    for (int i = 0; i < (int)p.length(); i++) {
        if (isDigitChar(p[i])) return true;
    }
    return false;
}

bool passwordHasSpecial(string p) {
    for (int i = 0; i < (int)p.length(); i++) {
        if (isSpecialChar(p[i])) return true;
    }
    return false;
}

// gives "" if the username is fine, otherwise the reason it is not allowed
string usernameProblem(string u) {
    if (u == "") return "Username cannot be empty.";
    bool hasLetter = false;
    for (int i = 0; i < (int)u.length(); i++) {
        if (isLetterChar(u[i])) {
            hasLetter = true;
        } else if (isDigitChar(u[i])) {
            if (!ALLOW_NUMBERS_IN_USERNAME) return "Numbers are not allowed in the username - letters only!";
        } else {
            return "Username can only have letters (no spaces or symbols).";
        }
    }
    if (!hasLetter) return "Username must have letters.";
    if ((int)u.length() < MIN_USERNAME_LENGTH) return "Username needs at least " + toText(MIN_USERNAME_LENGTH) + " letters.";
    if ((int)u.length() > MAX_USERNAME_LENGTH) return "Username can have at most " + toText(MAX_USERNAME_LENGTH) + " letters.";
    return "";
}

// gives "" if the password is fine, otherwise what is missing
string passwordProblem(string p) {
    if (p == "") return "Password cannot be empty.";
    for (int i = 0; i < (int)p.length(); i++) {
        if (p[i] == ' ' || p[i] == ',') return "Password cannot have spaces or commas.";
    }
    string needs = "";
    if ((int)p.length() < MIN_PASSWORD_LENGTH) needs = needs + " at least " + toText(MIN_PASSWORD_LENGTH) + " characters;";
    if (!passwordHasLetter(p)) needs = needs + " a letter;";
    if (!passwordHasNumber(p)) needs = needs + " a number;";
    if (!passwordHasSpecial(p)) needs = needs + " a special character (like @ # $ !);";
    if (needs == "") return "";
    return "Password needs:" + needs.substr(0, needs.length() - 1) + ".";
}

// a little checklist shown while the user types, e.g. [x] 8+ chars  [ ] letter ...
string passwordChecklist(string p) {
    string text = "";
    if ((int)p.length() >= MIN_PASSWORD_LENGTH) text += "[x] " + toText(MIN_PASSWORD_LENGTH) + "+ chars   ";
    else text += "[ ] " + toText(MIN_PASSWORD_LENGTH) + "+ chars   ";
    if (passwordHasLetter(p)) text += "[x] letter   ";
    else text += "[ ] letter   ";
    if (passwordHasNumber(p)) text += "[x] number   ";
    else text += "[ ] number   ";
    if (passwordHasSpecial(p)) text += "[x] special";
    else text += "[ ] special";
    return text;
}

// ============================================================
//  2. EVENTS AND MOVIE SHOWS  (saved in events.txt)
//  kind is "Event" or "Movie". A movie show is one movie at one time.
//  one line: id,name,date,venue,price,seats,sold,kind,showTime,genre,language,duration
// ============================================================
struct Event {
    string id, kind, name, date, showTime, venue, genre, language;
    double price;
    int seats;
    int sold;
    int duration;                // movie length in minutes (0 for events)
};

Event events[MAX_EVENTS];
int eventCount = 0;

void loadEvents() {
    ifstream in("events.txt");
    string price, seats, rest;
    for (eventCount = 0; eventCount < MAX_EVENTS && getline(in, events[eventCount].id, ','); eventCount++) {
        getline(in, events[eventCount].name, ',');
        getline(in, events[eventCount].date, ',');
        getline(in, events[eventCount].venue, ',');
        getline(in, price, ',');
        getline(in, seats, ',');
        getline(in, rest);                    // looks like  sold,kind,time,genre,language,minutes
        events[eventCount].price = atof(price.c_str());
        events[eventCount].seats = atoi(seats.c_str());
        events[eventCount].sold = atoi(getPart(rest, 0).c_str());
        events[eventCount].kind = getPart(rest, 1);
        if (events[eventCount].kind == "") events[eventCount].kind = "Event";   // old files
        events[eventCount].showTime = getPart(rest, 2);
        events[eventCount].genre = getPart(rest, 3);
        events[eventCount].language = getPart(rest, 4);
        events[eventCount].duration = atoi(getPart(rest, 5).c_str());
    }
    in.close();
}

void saveEvents() {
    ofstream out("events.txt");
    for (int i = 0; i < eventCount; i++) {
        out << events[i].id << "," << events[i].name << "," << events[i].date << ","
            << events[i].venue << "," << events[i].price << "," << events[i].seats << ","
            << events[i].sold << "," << events[i].kind << "," << events[i].showTime << ","
            << events[i].genre << "," << events[i].language << "," << events[i].duration << "\n";
    }
    out.close();
}

// gives the position of an event/movie in the array (or -1 if it does not exist)
int findEvent(string id) {
    for (int i = 0; i < eventCount; i++) {
        if (events[i].id == id) return i;
    }
    return -1;
}

// how many items of this kind exist ("Event" or "Movie")
int countKind(string kind) {
    int count = 0;
    for (int i = 0; i < eventCount; i++) {
        if (events[i].kind == kind) count++;
    }
    return count;
}

// true if something is already scheduled at the same place, date and time
bool venueBusy(string venue, string date, string showTime) {
    for (int i = 0; i < eventCount; i++) {
        if (events[i].venue == venue && events[i].date == date && events[i].showTime == showTime) {
            return true;
        }
    }
    return false;
}

// ---- writes the EVENTS table into the output text ----
void buildEventsTable() {
    loadEvents();
    printLine(79);
    display << "                              UOL EVENTS\n";
    printLine(79);
    if (countKind("Event") == 0) {
        display << "No events yet.\n";
        printLine(79);
        return;
    }
    display << left << setw(4) << "ID" << setw(25) << "EVENT" << setw(12) << "DATE" << setw(7) << "TIME"
            << setw(17) << "VENUE" << setw(9) << "PRICE" << "SEATS" << "\n";
    printLine(79);
    for (int i = 0; i < eventCount; i++) {
        if (events[i].kind != "Event") continue;
        int seatsLeft = events[i].seats - events[i].sold;
        string leftText = toText(seatsLeft);
        if (seatsLeft <= 0) leftText = "FULL";
        string timeText = events[i].showTime;
        if (timeText == "") timeText = "--";
        display << left << setw(4) << events[i].id
                << setw(25) << fit(events[i].name, 24)
                << setw(12) << events[i].date
                << setw(7) << timeText
                << setw(17) << fit(events[i].venue, 15)
                << setw(9) << ("Rs " + toText((long)events[i].price))
                << leftText << "\n";
    }
    printLine(79);
}

// ---- writes the MOVIE SHOWS table into the output text ----
void buildMoviesTable() {
    loadEvents();
    printLine(79);
    display << "                         UOL CINEMA - NOW SHOWING\n";
    printLine(79);
    if (countKind("Movie") == 0) {
        display << "No movie shows yet.\n";
        printLine(79);
        return;
    }
    display << left << setw(4) << "ID" << setw(23) << "MOVIE" << setw(9) << "GENRE" << setw(10) << "LANG"
            << setw(12) << "DATE" << setw(7) << "SHOW" << setw(9) << "PRICE" << "SEATS" << "\n";
    printLine(79);
    for (int i = 0; i < eventCount; i++) {
        if (events[i].kind != "Movie") continue;
        int seatsLeft = events[i].seats - events[i].sold;
        string leftText = toText(seatsLeft);
        if (seatsLeft <= 0) leftText = "FULL";
        display << left << setw(4) << events[i].id
                << setw(23) << fit(events[i].name, 21)
                << setw(9) << fit(events[i].genre, 8)
                << setw(10) << fit(events[i].language, 8)
                << setw(12) << events[i].date
                << setw(7) << events[i].showTime
                << setw(9) << ("Rs " + toText((long)events[i].price))
                << leftText << "\n";
    }
    printLine(79);
}

// ============================================================
//  3. TICKETS - INHERITANCE  (saved in tickets.txt)
//  Parent class: Ticket     Child classes: StudentTicket, VIPTicket
//  one line per ticket: id,eventId,owner,type,price,status,pointsUsed
//  (eventId can be an event like E1 or a movie show like M3)
// ============================================================
class Ticket {
public:
    string id, eventId, owner, type;
    double basePrice;
    bool used;
    int pointsUsed;              // wallet points spent when booking

    Ticket() {
        type = "Standard";
        basePrice = 0;
        used = false;
        pointsUsed = 0;
    }
    virtual double finalPrice() { return basePrice; }     // normal ticket: full price
};

class StudentTicket : public Ticket {
public:
    StudentTicket() { type = "Student"; }
    double finalPrice() { return basePrice * 0.8; }       // 20% off
};

class VIPTicket : public Ticket {
public:
    VIPTicket() { type = "VIP"; }
    double finalPrice() { return basePrice * 2; }         // double price
};

Ticket tickets[MAX_TICKETS];
int ticketCount = 0;

// finds the price by using the correct child class
double priceOf(Ticket t) {
    if (t.type == "Student") {
        StudentTicket s;
        s.basePrice = t.basePrice;
        return s.finalPrice();
    }
    if (t.type == "VIP") {
        VIPTicket v;
        v.basePrice = t.basePrice;
        return v.finalPrice();
    }
    return t.finalPrice();
}

void loadTickets() {
    ifstream in("tickets.txt");
    string price, rest;
    for (ticketCount = 0; ticketCount < MAX_TICKETS && getline(in, tickets[ticketCount].id, ','); ticketCount++) {
        getline(in, tickets[ticketCount].eventId, ',');
        getline(in, tickets[ticketCount].owner, ',');
        getline(in, tickets[ticketCount].type, ',');
        getline(in, price, ',');
        getline(in, rest);                        // looks like  unused,50
        string status = rest;
        tickets[ticketCount].pointsUsed = 0;
        int comma = rest.find(',');
        if (comma != -1) {                        // new format has points at the end
            status = rest.substr(0, comma);
            tickets[ticketCount].pointsUsed = atoi(rest.substr(comma + 1).c_str());
        }
        tickets[ticketCount].basePrice = atof(price.c_str());
        tickets[ticketCount].used = (status == "used");
    }
    in.close();
}

void saveTickets() {
    ofstream out("tickets.txt");
    for (int i = 0; i < ticketCount; i++) {
        out << tickets[i].id << "," << tickets[i].eventId << "," << tickets[i].owner << ","
            << tickets[i].type << "," << tickets[i].basePrice << ",";
        if (tickets[i].used) out << "used,";
        else out << "unused,";
        out << tickets[i].pointsUsed << "\n";
    }
    out.close();
}

// ============================================================
//  4. USERS - INHERITANCE  (saved in users.txt)
//  Parent class: User     Child classes: Attendee, Organizer, Scanner
//  one line per user: username,name,password,role,points
// ============================================================
class User {
public:
    string username, name, password, role;
    int points;                  // wallet balance

    User(string u = "", string n = "", string p = "") {
        username = u;
        name = n;
        password = p;
        role = "Attendee";
        points = 0;
    }
    virtual void showScreen() {}   // every child class draws its own screen
};

User users[MAX_USERS];
int userCount = 0;

void loadUsers() {
    ifstream in("users.txt");
    string rest;
    for (userCount = 0; userCount < MAX_USERS && getline(in, users[userCount].username, ','); userCount++) {
        getline(in, users[userCount].name, ',');
        getline(in, users[userCount].password, ',');
        getline(in, rest);                        // looks like  Attendee,100
        users[userCount].role = rest;
        users[userCount].points = 0;
        int comma = rest.find(',');
        if (comma != -1) {                        // new format has points at the end
            users[userCount].role = rest.substr(0, comma);
            users[userCount].points = atoi(rest.substr(comma + 1).c_str());
        }
    }
    in.close();
}

void saveUsers() {
    ofstream out("users.txt");
    for (int i = 0; i < userCount; i++) {
        out << users[i].username << "," << users[i].name << "," << users[i].password << ","
            << users[i].role << "," << users[i].points << "\n";
    }
    out.close();
}

void addUserToFile(string u, string n, string p, string role) {
    ofstream out("users.txt", ios::app);
    out << u << "," << n << "," << p << "," << role << ",0\n";
    out.close();
}

// ============================================================
//  5. WALLET  (balance is in users.txt, history is in wallet_log.txt)
//  wallet_log.txt line: username,change,reason,balanceAfter
// ============================================================

int getPoints(string username) {
    loadUsers();
    for (int i = 0; i < userCount; i++) {
        if (users[i].username == username) return users[i].points;
    }
    return 0;
}

// adds points (change > 0) or takes points away (change < 0) and records it
void changePoints(string username, int change, string reason) {
    loadUsers();
    for (int i = 0; i < userCount; i++) {
        if (users[i].username == username) {
            users[i].points = users[i].points + change;
            if (users[i].points < 0) users[i].points = 0;
            saveUsers();

            ofstream out("wallet_log.txt", ios::app);
            out << username << ",";
            if (change > 0) out << "+";
            out << change << "," << reason << "," << users[i].points << "\n";
            out.close();
            return;
        }
    }
}

void buildWallet(string username) {
    int balance = getPoints(username);
    display << "---------- MY WALLET ----------\n";
    display << "Balance: " << balance << " points   (1 point = Rs 1 off a ticket)\n\n";
    display << "How to earn points:\n";
    display << "  - " << WELCOME_POINTS << " points welcome bonus when you register\n";
    display << "  - 1 point for every Rs " << RS_PER_POINT << " you pay when booking\n";
    display << "  - " << ATTEND_POINTS << " points when your ticket is scanned at the gate\n\n";
    display << "History:\n";

    ifstream in("wallet_log.txt");
    string user, change, reason, after;
    int count = 0;
    for (count = 0; getline(in, user, ','); ) {
        getline(in, change, ',');
        getline(in, reason, ',');
        getline(in, after);
        if (user == username) {
            display << "  " << left << setw(7) << change << setw(26) << reason << "balance " << after << "\n";
            count++;
        }
    }
    in.close();
    if (count == 0) display << "  No wallet activity yet.\n";
}

// ============================================================
//  LOGIN ATTEMPTS  (saved in login_attempts.txt)
//  one line per user who typed a wrong password: username,wrongCount
//  When wrongCount reaches MAX_ATTEMPTS the account is locked.
// ============================================================
string attemptNames[MAX_USERS];
int attemptCounts[MAX_USERS];
int attemptCount = 0;

void loadAttempts() {
    ifstream in("login_attempts.txt");
    string number;
    for (attemptCount = 0; attemptCount < MAX_USERS && getline(in, attemptNames[attemptCount], ','); attemptCount++) {
        getline(in, number);
        attemptCounts[attemptCount] = atoi(number.c_str());
    }
    in.close();
}

void saveAttempts() {
    ofstream out("login_attempts.txt");
    for (int i = 0; i < attemptCount; i++) {
        if (attemptCounts[i] > 0) out << attemptNames[i] << "," << attemptCounts[i] << "\n";
    }
    out.close();
}

// how many wrong passwords this user has typed in a row
int getFailedAttempts(string username) {
    loadAttempts();
    for (int i = 0; i < attemptCount; i++) {
        if (attemptNames[i] == username) return attemptCounts[i];
    }
    return 0;
}

void setFailedAttempts(string username, int count) {
    loadAttempts();
    for (int i = 0; i < attemptCount; i++) {
        if (attemptNames[i] == username) {
            attemptCounts[i] = count;
            saveAttempts();
            return;
        }
    }
    if (attemptCount < MAX_USERS) {
        attemptNames[attemptCount] = username;
        attemptCounts[attemptCount] = count;
        attemptCount++;
        saveAttempts();
    }
}

// ============================================================
//  6. MAIN FEATURES (each one fills "message" or the output text)
// ============================================================

// writes everything about one event or movie show into the output text
bool buildDetails(string eid) {
    loadEvents();
    int e = findEvent(eid);
    if (e == -1) {
        message = "Nothing found with ID " + eid + ". Look at the lists for the correct ID.";
        return false;
    }
    Ticket base;
    base.basePrice = events[e].price;
    Ticket student;
    student.basePrice = events[e].price;
    student.type = "Student";
    Ticket vip;
    vip.basePrice = events[e].price;
    vip.type = "VIP";

    bool isMovie = (events[e].kind == "Movie");
    display << "---------- DETAILS ----------\n";
    display << "ID          : " << events[e].id << "\n";
    display << "Type        : " << events[e].kind << "\n";
    if (isMovie) display << "Movie       : " << events[e].name << "\n";
    else display << "Event       : " << events[e].name << "\n";
    if (isMovie) {
        display << "Genre       : " << events[e].genre << "\n";
        display << "Language    : " << events[e].language << "\n";
        display << "Length      : " << events[e].duration << " minutes\n";
    }
    display << "Date        : " << events[e].date << "\n";
    if (isMovie) display << "Show time   : " << events[e].showTime << "\n";
    else display << "Start time  : " << events[e].showTime << "\n";
    if (isMovie) display << "Hall        : " << events[e].venue << "\n";
    else display << "Venue       : " << events[e].venue << "\n";
    display << "Prices      : Standard Rs " << priceOf(base) << " | Student Rs " << priceOf(student)
            << " | VIP Rs " << priceOf(vip) << "\n";
    display << "Seats left  : " << events[e].seats - events[e].sold << " of " << events[e].seats << "\n";
    return true;
}

// books a ticket. choice: 1 Standard, 2 Student, 3 VIP. pointsWanted: wallet points to spend
bool bookTicket(string username, string eid, int choice, int pointsWanted) {
    loadEvents();
    int e = findEvent(eid);
    if (e == -1) {
        message = "Nothing found with ID " + eid + ". Type an ID from the lists (example E1 or M2).";
        return false;
    }
    if (events[e].sold >= events[e].seats) {
        message = "Sorry, this one is sold out.";
        return false;
    }
    loadTickets();
    if (ticketCount >= MAX_TICKETS) {
        message = "No more tickets can be saved.";
        return false;
    }

    Ticket t;
    t.id = "T" + toText(1001 + ticketCount);
    t.eventId = eid;
    t.owner = username;
    t.basePrice = events[e].price;
    if (choice == 2) t.type = "Student";
    if (choice == 3) t.type = "VIP";
    double price = priceOf(t);

    // wallet: the user can pay part of the price with points
    int balance = getPoints(username);
    int maxUse = balance;
    if (maxUse > (int)price) maxUse = (int)price;
    if (pointsWanted > maxUse) {
        message = "You can use at most " + toText(maxUse) + " points on this ticket.";
        return false;
    }
    double cash = price - pointsWanted;
    int earned = (int)(cash / RS_PER_POINT);        // reward for paying cash
    t.pointsUsed = pointsWanted;

    // add the ticket at the end of tickets.txt
    ofstream out("tickets.txt", ios::app);
    out << t.id << "," << t.eventId << "," << t.owner << ","
        << t.type << "," << t.basePrice << ",unused," << t.pointsUsed << "\n";
    out.close();

    events[e].sold = events[e].sold + 1;
    saveEvents();

    if (pointsWanted > 0) changePoints(username, -pointsWanted, "Used on " + t.id);
    if (earned > 0) changePoints(username, earned, "Reward for " + t.id);

    ostringstream text;
    text << "*** BOOKING CONFIRMED ***\n\n";
    text << "Ticket ID     : " << t.id << "\n";
    if (events[e].kind == "Movie") {
        text << "Movie         : " << events[e].name << " (" << events[e].genre << ", " << events[e].language << ")\n";
        text << "Show          : " << events[e].date << " at " << events[e].showTime << "\n";
        text << "Hall          : " << events[e].venue << "\n";
    } else {
        text << "Event         : " << events[e].name << "\n";
        text << "When          : " << events[e].date << " at " << events[e].showTime << "\n";
        text << "Venue         : " << events[e].venue << "\n";
    }
    text << "Ticket type   : " << t.type << "\n";
    text << "Ticket price  : Rs " << price << "\n";
    text << "Points used   : " << pointsWanted << "\n";
    text << "You pay (cash): Rs " << cash << "\n";
    text << "Points earned : " << earned << "\n";
    text << "Wallet balance: " << getPoints(username) << " points\n";
    text << "QR code       : " << makeQR(t.id) << "\n";

    // save a receipt file for this ticket, e.g. ticket_T1001.txt
    string receiptName = "ticket_" + t.id + ".txt";
    ofstream receipt(receiptName.c_str());
    receipt << "NOQ TICKET RECEIPT\n";
    receipt << "==================\n";
    receipt << text.str();
    receipt << "Holder        : " << username << "\n";
    receipt << "Booked at     : " << getTime() << "\n";
    receipt.close();
    text << "Receipt file  : " << receiptName << "\n";

    message = text.str();
    return true;
}

void buildMyTickets(string username) {
    loadTickets();
    loadEvents();
    int found = 0;
    printLine(77);
    display << "                              MY TICKETS\n";
    printLine(77);
    display << left << setw(8) << "TICKET" << setw(22) << "EVENT / MOVIE" << setw(10) << "TYPE"
            << setw(10) << "PAID" << setw(7) << "POINTS" << setw(8) << "STATUS" << "QR CODE" << "\n";
    printLine(77);
    for (int i = 0; i < ticketCount; i++) {
        if (tickets[i].owner == username) {
            double cash = priceOf(tickets[i]) - tickets[i].pointsUsed;
            string status = "valid";
            if (tickets[i].used) status = "USED";
            string title = tickets[i].eventId;
            int e = findEvent(tickets[i].eventId);
            if (e != -1) title = events[e].name;
            display << left << setw(8) << tickets[i].id
                    << setw(22) << fit(title, 20)
                    << setw(10) << tickets[i].type
                    << setw(10) << ("Rs " + toText((long)cash))
                    << setw(7) << tickets[i].pointsUsed
                    << setw(8) << status
                    << makeQR(tickets[i].id) << "\n";
            found++;
        }
    }
    if (found == 0) display << "You have no tickets yet.\n";
    printLine(77);
}

// checks one QR code at the gate of event/movie "gate". true = let them in
bool checkTicket(string qr, string gate) {
    // step 1: the QR must look like  T1001-48213
    int dash = qr.find('-');
    if (dash == -1) {
        message = "INVALID - wrong QR format";
        writeLog("REJECTED (wrong format): " + qr);
        return false;
    }
    string id = qr.substr(0, dash);
    string code = qr.substr(dash + 1);

    // step 2: is the security code correct? (stops fake tickets)
    if (makeCode(id) != code) {
        message = "FAKE TICKET - security code does not match!";
        writeLog("REJECTED (fake code): " + qr);
        return false;
    }

    // step 3: find the ticket in the file
    loadTickets();
    int t = -1;
    for (int i = 0; i < ticketCount; i++) {
        if (tickets[i].id == id) t = i;
    }

    if (t == -1) {
        message = "INVALID - ticket not found";
        writeLog("REJECTED (not found): " + id);
        return false;
    }
    if (tickets[t].eventId != gate) {
        message = "WRONG EVENT/SHOW - this ticket is for " + tickets[t].eventId;
        writeLog("REJECTED (wrong event or show): " + id);
        return false;
    }
    if (tickets[t].used) {
        message = "ALREADY USED - entry denied!";
        writeLog("REJECTED (already used): " + id);
        return false;
    }

    tickets[t].used = true;                  // can never be used again
    saveTickets();
    string owner = tickets[t].owner;
    message = "VALID - entry allowed (" + tickets[t].type + " ticket, owner: " + owner + ", +"
              + toText(ATTEND_POINTS) + " points)";
    writeLog("ACCEPTED: " + id + " owner " + owner);
    changePoints(owner, ATTEND_POINTS, "Attended " + gate);       // attendance bonus
    return true;
}

// adds an event or a movie show from the organizer form
bool addEntry(string kind, string name, string date, string showTime, string venue,
              string priceText, string seatsText, string genre, string language, string lengthText) {
    bool isMovie = (kind == "Movie");
    if (name == "" || date == "" || showTime == "" || venue == "") {
        message = "Please fill in name, date, time and venue/hall.";
        return false;
    }
    if (!validDate(date)) {
        message = "Date must look like 2026-12-20";
        return false;
    }
    if (!validTime(showTime)) {
        message = "Time must look like 18:30 (24-hour clock)";
        return false;
    }
    int price = toNumber(priceText, 1, 100000);
    int seats = toNumber(seatsText, 1, 100000);
    if (price == -1) {
        message = "Price must be a number from 1 to 100000.";
        return false;
    }
    if (seats == -1) {
        message = "Seats must be a number from 1 to 100000.";
        return false;
    }
    int length = 0;
    if (isMovie) {
        if (genre == "" || language == "") {
            message = "For a movie, please fill in genre and language.";
            return false;
        }
        length = toNumber(lengthText, 30, 300);
        if (length == -1) {
            message = "Movie length must be a number from 30 to 300 minutes.";
            return false;
        }
    }

    loadEvents();
    if (eventCount >= MAX_EVENTS) {
        message = "No more events or shows can be saved.";
        return false;
    }
    if (venueBusy(venue, date, showTime)) {
        message = "Sorry, that venue/hall is already booked at that date and time.";
        return false;
    }

    int n = eventCount;
    if (isMovie) events[n].id = "M" + toText(countKind("Movie") + 1);
    else events[n].id = "E" + toText(countKind("Event") + 1);
    events[n].kind = kind;
    events[n].name = name;
    events[n].date = date;
    events[n].showTime = showTime;
    events[n].venue = venue;
    events[n].price = price;
    events[n].seats = seats;
    events[n].sold = 0;
    events[n].genre = "";
    events[n].language = "";
    events[n].duration = 0;
    if (isMovie) {
        events[n].genre = genre;
        events[n].language = language;
        events[n].duration = length;
    }
    eventCount++;
    saveEvents();
    message = kind + " added! Its ID is " + events[n].id;
    return true;
}

void buildSales() {
    loadEvents();
    loadTickets();
    printLine(79);
    display << "                    SALES REPORT - EVENTS AND MOVIES\n";
    printLine(79);
    display << left << setw(5) << "ID" << setw(28) << "EVENT / MOVIE" << setw(11) << "SOLD"
            << setw(10) << "ENTERED" << setw(12) << "CASH" << "POINTS USED" << "\n";
    printLine(79);
    if (eventCount == 0) display << "Nothing yet.\n";
    for (int i = 0; i < eventCount; i++) {
        double cash = 0;
        int sold = 0, entered = 0, pointsTotal = 0;
        for (int j = 0; j < ticketCount; j++) {
            if (tickets[j].eventId == events[i].id) {
                cash = cash + priceOf(tickets[j]) - tickets[j].pointsUsed;
                pointsTotal = pointsTotal + tickets[j].pointsUsed;
                sold++;
                if (tickets[j].used) entered++;
            }
        }
        string title = events[i].name;
        if (events[i].kind == "Movie") title = title + " " + events[i].showTime;   // tells shows apart
        display << left << setw(5) << events[i].id
                << setw(28) << fit(title, 26)
                << setw(11) << (toText(sold) + "/" + toText(events[i].seats))
                << setw(10) << entered
                << setw(12) << ("Rs " + toText((long)cash))
                << pointsTotal << "\n";
    }
    printLine(79);
}

// saves the sales report text into sales_report.txt
void saveSalesFile(string tableText) {
    ofstream out("sales_report.txt");
    out << "NOQ SALES REPORT - saved " << getTime() << "\n";
    out << tableText;
    out.close();
}

void buildLog() {
    string line;
    int count = 0;

    ifstream scan("scan_log.txt");
    display << "---------- SCAN AND SECURITY LOG ----------\n";
    for (count = 0; getline(scan, line); count++) {
        display << line << "\n";
    }
    if (count == 0) display << "No scans yet.\n";
    scan.close();

    ifstream login("login_log.txt");
    display << "\n---------- LOGIN LOG (who logged in, wrong passwords, blocked tries) ----------\n";
    for (count = 0; getline(login, line); count++) {
        display << line << "\n";
    }
    if (count == 0) display << "No logins yet.\n";
    login.close();
}

void buildLocked() {
    loadAttempts();
    int locked = 0;
    display << "---------- LOCKED ACCOUNTS ----------\n";
    for (int i = 0; i < attemptCount; i++) {
        if (attemptCounts[i] >= MAX_ATTEMPTS) {
            display << "  " << attemptNames[i] << "\n";
            locked++;
        }
    }
    if (locked == 0) display << "No locked accounts.\n";
    else display << "\nType a username in the Unlock box and press Unlock.\n";
}

bool unlockAccount(string name) {
    loadAttempts();
    for (int i = 0; i < attemptCount; i++) {
        if (attemptNames[i] == name && attemptCounts[i] >= MAX_ATTEMPTS) {
            setFailedAttempts(name, 0);
            writeLog("SECURITY: account unlocked by organizer: " + name);
            message = "Account " + name + " is unlocked.";
            return true;
        }
    }
    message = "That account is not locked.";
    return false;
}

// ============================================================
//  7. REGISTER AND LOGIN LOGIC (with the username and password rules)
// ============================================================
bool registerUser(string u, string n, string p) {
    if (u == "" || n == "" || p == "") {
        message = "Please fill in all the boxes.";
        return false;
    }
    // rule 1: username = letters only (numbers stop the sign-up)
    string problem = usernameProblem(u);
    if (problem != "") {
        message = problem;
        return false;
    }
    // rule 2: password = letters + numbers + a special character
    problem = passwordProblem(p);
    if (problem != "") {
        message = problem;
        return false;
    }
    loadUsers();
    if (userCount >= MAX_USERS) {
        message = "No more users can be saved.";
        return false;
    }
    for (int i = 0; i < userCount; i++) {
        if (users[i].username == u) {
            message = "That username is already taken.";
            return false;
        }
    }
    addUserToFile(u, n, p, "Attendee");       // new accounts are always attendees
    changePoints(u, WELCOME_POINTS, "Welcome bonus");
    writeLoginLog("REGISTERED | " + u);
    message = "Account created! You got " + toText(WELCOME_POINTS) + " welcome points. Now you can log in.";
    return true;
}

// checks a login. Gives the user's position in the array, or -1 (and sets "message")
int tryLogin(string u, string p) {
    // rule 1: the username must follow the rules, otherwise we stop right here
    string problem = usernameProblem(u);
    if (problem != "") {
        message = problem;
        writeLoginLog("BLOCKED (username rules) | " + u);
        return -1;
    }
    // rule 2: the password must follow the rules too
    problem = passwordProblem(p);
    if (problem != "") {
        message = problem;
        writeLoginLog("BLOCKED (password rules) | " + u);
        return -1;
    }

    loadUsers();
    for (int i = 0; i < userCount; i++) {
        if (users[i].username == u) {

            // 1. is this account already locked?
            if (getFailedAttempts(u) >= MAX_ATTEMPTS) {
                message = "This account is LOCKED after " + toText(MAX_ATTEMPTS)
                          + " wrong passwords. Please ask the organizer to unlock it.";
                writeLoginLog("REFUSED (account locked) | " + u);
                return -1;
            }

            // 2. correct password: clear old mistakes
            if (users[i].password == p) {
                setFailedAttempts(u, 0);
                writeLoginLog("LOGIN OK | " + u + " (" + users[i].role + ")");
                return i;
            }

            // 3. wrong password: count it, lock the account on the last chance
            int failed = getFailedAttempts(u) + 1;
            setFailedAttempts(u, failed);
            if (failed >= MAX_ATTEMPTS) {
                message = "Wrong password. This account is now LOCKED. Please ask the organizer to unlock it.";
                writeLog("SECURITY: account locked after wrong passwords: " + u);
                writeLoginLog("WRONG PASSWORD - ACCOUNT LOCKED | " + u);
            } else {
                message = "Wrong username or password. Attempts left: " + toText(MAX_ATTEMPTS - failed);
                writeLoginLog("WRONG PASSWORD | " + u);
            }
            return -1;
        }
    }
    message = "Wrong username or password.";
    writeLoginLog("UNKNOWN USER | " + u);
    return -1;
}

// ============================================================
//  8. LOOK AND FEEL (colours, fonts and drawing)
// ============================================================
// Windows' drawing functions live in gdi32.dll. We load them like this so that
// you never have to change a linker setting in Dev-C++.
typedef HBRUSH   (WINAPI *CreateSolidBrushFn)(COLORREF);
typedef BOOL     (WINAPI *DeleteObjectFn)(HGDIOBJ);
typedef COLORREF (WINAPI *SetColorFn)(HDC, COLORREF);
typedef int      (WINAPI *SetBkModeFn)(HDC, int);
typedef HFONT    (WINAPI *CreateFontFn)(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR);
typedef HGDIOBJ  (WINAPI *SelectObjectFn)(HDC, HGDIOBJ);
typedef HPEN     (WINAPI *CreatePenFn)(int, int, COLORREF);
typedef BOOL     (WINAPI *RoundRectFn)(HDC, int, int, int, int, int, int);

struct GdiTools {
    CreateSolidBrushFn createBrush;
    DeleteObjectFn deleteObject;
    SetColorFn setTextColor;
    SetColorFn setBkColor;
    SetBkModeFn setBkMode;
    CreateFontFn createFont;
    SelectObjectFn selectObject;
    CreatePenFn createPen;
    RoundRectFn roundRect;
};
GdiTools gdi;

bool loadGdi() {
    HMODULE lib = LoadLibraryA("gdi32.dll");
    if (lib == NULL) return false;
    gdi.createBrush  = (CreateSolidBrushFn)GetProcAddress(lib, "CreateSolidBrush");
    gdi.deleteObject = (DeleteObjectFn)GetProcAddress(lib, "DeleteObject");
    gdi.setTextColor = (SetColorFn)GetProcAddress(lib, "SetTextColor");
    gdi.setBkColor   = (SetColorFn)GetProcAddress(lib, "SetBkColor");
    gdi.setBkMode    = (SetBkModeFn)GetProcAddress(lib, "SetBkMode");
    gdi.createFont   = (CreateFontFn)GetProcAddress(lib, "CreateFontA");
    gdi.selectObject = (SelectObjectFn)GetProcAddress(lib, "SelectObject");
    gdi.createPen    = (CreatePenFn)GetProcAddress(lib, "CreatePen");
    gdi.roundRect    = (RoundRectFn)GetProcAddress(lib, "RoundRect");
    return (gdi.createBrush != NULL && gdi.deleteObject != NULL && gdi.setTextColor != NULL
            && gdi.setBkColor != NULL && gdi.setBkMode != NULL && gdi.createFont != NULL
            && gdi.selectObject != NULL && gdi.createPen != NULL && gdi.roundRect != NULL);
}

HFONT makeFont(int height, int weight, const char* name) {
    return gdi.createFont(height, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, name);
}

// creates the brushes (for backgrounds) and fonts used everywhere
void makeLook() {
    brushBg = gdi.createBrush(COL_BG);
    brushEdit = gdi.createBrush(COL_EDIT);
    brushOut = gdi.createBrush(COL_OUT);
    fontNormal = makeFont(-15, FW_NORMAL, "Segoe UI");
    fontBold = makeFont(-15, FW_BOLD, "Segoe UI");
    fontBanner = makeFont(-22, FW_BOLD, "Segoe UI");
    fontTitle = makeFont(-34, FW_BOLD, "Segoe UI");
    fontBig = makeFont(-54, FW_BOLD, "Segoe UI");
    fontMono = makeFont(-15, FW_NORMAL, "Consolas");
}

// blends colour a into colour b (percent 0 = all a, 100 = all b)
COLORREF mixColor(COLORREF a, COLORREF b, int percent) {
    int r = GetRValue(a) + (GetRValue(b) - GetRValue(a)) * percent / 100;
    int g = GetGValue(a) + (GetGValue(b) - GetGValue(a)) * percent / 100;
    int bl = GetBValue(a) + (GetBValue(b) - GetBValue(a)) * percent / 100;
    return RGB(r, g, bl);
}

COLORREF darker(COLORREF c) {
    return RGB(GetRValue(c) * 75 / 100, GetGValue(c) * 75 / 100, GetBValue(c) * 75 / 100);
}

// every button gets its own neon colour
COLORREF buttonColor(int id) {
    if (id == CTL_LOGIN || id == CTL_CREATEACC || id == CTL_BOOK || id == CTL_ADD || id == CTL_SCAN) return COL_PINK;
    if (id == CTL_GOREGISTER || id == CTL_EVENTS || id == CTL_DETAILS) return COL_CYAN;
    if (id == CTL_MOVIES || id == CTL_LOCKED || id == CTL_BACK) return COL_PURPLE;
    if (id == CTL_MYTICKETS || id == CTL_SALES) return COL_LIME;
    if (id == CTL_MYWALLET || id == CTL_SCANLOG || id == CTL_UNLOCK) return COL_ORANGE;
    if (id == CTL_LOGOUT) return COL_DARKPURP;
    return COL_PURPLE;
}

// bright buttons get dark text, dark buttons get white text
COLORREF buttonTextColor(int id) {
    COLORREF c = buttonColor(id);
    if (c == COL_CYAN || c == COL_LIME || c == COL_ORANGE) return COL_BG;
    return COL_WHITE;
}

// draws the colourful top bar (pink -> purple -> cyan) with a text on each side
void drawBanner(DRAWITEMSTRUCT *d) {
    RECT area = d->rcItem;
    int width = area.right - area.left;
    for (int x = 0; x < width; x += 4) {
        int percent = x * 100 / width;
        COLORREF c;
        if (percent < 50) c = mixColor(COL_PINK, COL_PURPLE, percent * 2);
        else c = mixColor(COL_PURPLE, COL_CYAN, (percent - 50) * 2);
        HBRUSH b = gdi.createBrush(c);
        RECT strip = area;
        strip.left = area.left + x;
        strip.right = area.left + x + 4;
        FillRect(d->hDC, &strip, b);
        gdi.deleteObject(b);
    }
    gdi.setBkMode(d->hDC, TRANSPARENT);

    HGDIOBJ oldFont = gdi.selectObject(d->hDC, fontBanner);
    gdi.setTextColor(d->hDC, COL_WHITE);
    RECT leftArea = area;
    leftArea.left = area.left + 18;
    DrawTextA(d->hDC, bannerLeft.c_str(), -1, &leftArea, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    gdi.selectObject(d->hDC, fontBold);
    gdi.setTextColor(d->hDC, COL_BG);
    RECT rightArea = area;
    rightArea.right = area.right - 150;
    DrawTextA(d->hDC, bannerRight.c_str(), -1, &rightArea, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    gdi.selectObject(d->hDC, oldFont);
}

// draws one rounded neon button
void drawButton(DRAWITEMSTRUCT *d) {
    int id = d->CtlID;
    COLORREF color = buttonColor(id);
    bool pressed = ((d->itemState & ODS_SELECTED) != 0);
    bool focused = ((d->itemState & ODS_FOCUS) != 0);
    if (pressed) color = darker(color);

    RECT area = d->rcItem;
    FillRect(d->hDC, &area, brushBg);                       // paint the corners with the window colour

    HBRUSH fill = gdi.createBrush(color);
    COLORREF edge = color;
    int edgeSize = 1;
    if (focused) {
        edge = COL_WHITE;
        edgeSize = 2;
    }
    HPEN pen = gdi.createPen(PS_SOLID, edgeSize, edge);
    HGDIOBJ oldBrush = gdi.selectObject(d->hDC, fill);
    HGDIOBJ oldPen = gdi.selectObject(d->hDC, pen);
    gdi.roundRect(d->hDC, area.left, area.top, area.right, area.bottom, 16, 16);
    gdi.selectObject(d->hDC, oldBrush);
    gdi.selectObject(d->hDC, oldPen);
    gdi.deleteObject(fill);
    gdi.deleteObject(pen);

    char text[100];
    GetWindowTextA(d->hwndItem, text, 100);
    if (pressed) {
        area.left = area.left + 1;
        area.top = area.top + 1;
    }
    gdi.setBkMode(d->hDC, TRANSPARENT);
    gdi.setTextColor(d->hDC, buttonTextColor(id));
    HGDIOBJ oldFont = gdi.selectObject(d->hDC, fontBold);
    DrawTextA(d->hDC, text, -1, &area, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    gdi.selectObject(d->hDC, oldFont);
}

// ============================================================
//  9. SCREEN HELPERS (create labels, boxes and buttons on the window)
// ============================================================

void setFont(HWND control, HFONT font) {
    SendMessageA(control, WM_SETFONT, (WPARAM)font, TRUE);
}

void addLabel(int id, string text, int x, int y, int w, int h, DWORD extraStyle = 0, HFONT font = NULL) {
    HWND c = CreateWindowExA(0, "STATIC", text.c_str(), WS_CHILD | WS_VISIBLE | extraStyle,
                             x, y, w, h, hwndMain, (HMENU)(UINT_PTR)id, hInst, NULL);
    if (font == NULL) font = fontNormal;
    setFont(c, font);
}

void addText(string text, int x, int y, int w, int h) {
    addLabel(0, text, x, y, w, h);
}

void addEdit(int id, int x, int y, int w, int h, bool isPassword) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL;
    if (isPassword) style = style | ES_PASSWORD;
    HWND c = CreateWindowExA(0, "EDIT", "", style,
                             x, y, w, h, hwndMain, (HMENU)(UINT_PTR)id, hInst, NULL);
    setFont(c, fontNormal);
}

// neon rounded button (drawn by drawButton above)
void addButton(int id, string text, int x, int y, int w, int h) {
    HWND c = CreateWindowExA(0, "BUTTON", text.c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                             x, y, w, h, hwndMain, (HMENU)(UINT_PTR)id, hInst, NULL);
    setFont(c, fontBold);
}

// big read-only text area used to show tables and reports
void addOutput(int x, int y, int w, int h) {
    HWND c = CreateWindowExA(0, "EDIT", "",
                             WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE
                             | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
                             x, y, w, h, hwndMain, (HMENU)(UINT_PTR)CTL_OUTPUT, hInst, NULL);
    setFont(c, fontMono);
}

// drop-down box with the given choices (choices are separated by |)
void addChoiceBox(int id, string choices, int x, int y, int w) {
    HWND c = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                             x, y, w, 140, hwndMain, (HMENU)(UINT_PTR)id, hInst, NULL);
    setFont(c, fontNormal);
    string piece = "";
    for (int i = 0; i <= (int)choices.length(); i++) {
        if (i == (int)choices.length() || choices[i] == '|') {
            SendMessageA(c, CB_ADDSTRING, 0, (LPARAM)piece.c_str());
            piece = "";
        } else {
            piece += choices[i];
        }
    }
    SendMessageA(c, CB_SETCURSEL, 0, 0);
}

// the colourful bar at the top of every screen
void addBanner() {
    CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
                    0, 0, 790, 46, hwndMain, (HMENU)(UINT_PTR)CTL_BANNER, hInst, NULL);
}

void setBanner(string leftText, string rightText) {
    bannerLeft = leftText;
    bannerRight = rightText;
    InvalidateRect(GetDlgItem(hwndMain, CTL_BANNER), NULL, TRUE);
}

// reads what the user typed in a box
string getField(int id) {
    char buffer[256];
    GetDlgItemTextA(hwndMain, id, buffer, 256);
    return trim(removeCommas(string(buffer)));
}

// which choice is picked in a drop-down box (1, 2, 3...)
int getChoice(int id) {
    return (int)SendDlgItemMessageA(hwndMain, id, CB_GETCURSEL, 0, 0) + 1;
}

void clearDisplay() {
    display.str("");
    display.clear();
}

// puts the text collected in "display" into the big box (Windows needs \r\n for a new line)
void showDisplay() {
    string text = display.str();
    string fixed = "";
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] == '\n') fixed += "\r\n";
        else fixed += text[i];
    }
    SetDlgItemTextA(hwndMain, CTL_OUTPUT, fixed.c_str());
}

void showMessage(string text, string title, UINT icon) {
    MessageBoxA(hwndMain, text.c_str(), title.c_str(), MB_OK | icon);
}

// removes every control from the window (used when changing screen)
void clearScreen() {
    HWND child;
    for (child = GetWindow(hwndMain, GW_CHILD); child != NULL; child = GetWindow(hwndMain, GW_CHILD)) {
        DestroyWindow(child);
    }
    defaultButton = 0;
}

void refreshWallet() {
    setBanner(bannerLeft, "wallet: " + toText(getPoints(currentUser)) + " pts");
}

// top bar shown on every screen after login
void addHeader(string leftText, string rightText) {
    addBanner();
    addButton(CTL_LOGOUT, "Log out", 664, 8, 100, 30);
    bannerLeft = leftText;
    bannerRight = rightText;
}

// shows live feedback under the username and password boxes while the user types
void updateHints() {
    if (GetDlgItem(hwndMain, CTL_HINT_USER) == NULL) return;      // this screen has no hints
    string u = getField(CTL_USER);
    string p = getField(CTL_PASS);

    if (u == "") {
        hintUserColor = COL_MUTED;
        SetDlgItemTextA(hwndMain, CTL_HINT_USER, "letters only - no numbers");
    } else {
        string problem = usernameProblem(u);
        if (problem == "") {
            hintUserColor = COL_GREEN;
            SetDlgItemTextA(hwndMain, CTL_HINT_USER, "username looks good");
        } else {
            hintUserColor = COL_RED;
            SetDlgItemTextA(hwndMain, CTL_HINT_USER, problem.c_str());
        }
    }

    if (p == "") {
        hintPassColor = COL_MUTED;
        SetDlgItemTextA(hwndMain, CTL_HINT_PASS, passwordChecklist("").c_str());
    } else {
        if (passwordProblem(p) == "") hintPassColor = COL_GREEN;
        else hintPassColor = COL_ORANGE;
        SetDlgItemTextA(hwndMain, CTL_HINT_PASS, passwordChecklist(p).c_str());
    }
}

// ============================================================
//  10. USER CHILD CLASSES - each one draws its own screen
// ============================================================
class Attendee : public User {
public:
    Attendee(string u, string n, string p) : User(u, n, p) { role = "Attendee"; }

    void showScreen() {
        addHeader("NOQ  //  hey, " + currentName, "wallet: " + toText(getPoints(currentUser)) + " pts");
        addButton(CTL_EVENTS, "Events", 20, 58, 110, 32);
        addButton(CTL_MOVIES, "Movies", 140, 58, 110, 32);
        addButton(CTL_MYTICKETS, "My Tickets", 260, 58, 110, 32);
        addButton(CTL_MYWALLET, "My Wallet", 380, 58, 110, 32);

        addText("ID", 20, 108, 25, 22);
        addEdit(CTL_SHOWID, 48, 104, 70, 28, false);
        addText("Ticket", 135, 108, 45, 22);
        addChoiceBox(CTL_TYPE, "Standard|Student (20% off)|VIP (double price)", 184, 104, 160);
        addText("Use points", 358, 108, 75, 22);
        addEdit(CTL_POINTS, 436, 104, 60, 28, false);
        addButton(CTL_DETAILS, "Details", 510, 102, 90, 32);
        addButton(CTL_BOOK, "Book It", 610, 102, 110, 32);

        addOutput(20, 146, 735, 390);
        defaultButton = CTL_BOOK;
        clearDisplay();
        buildEventsTable();
        display << "\n";
        buildMoviesTable();
        showDisplay();
    }
};

class Organizer : public User {
public:
    Organizer(string u, string n, string p) : User(u, n, p) { role = "Organizer"; }

    void showScreen() {
        addHeader("NOQ  //  organizer mode: " + currentName, "running the show");
        addButton(CTL_EVENTS, "Events", 20, 58, 85, 32);
        addButton(CTL_MOVIES, "Movies", 110, 58, 85, 32);
        addButton(CTL_SALES, "Sales Report", 200, 58, 105, 32);
        addButton(CTL_SCANLOG, "Logs", 310, 58, 75, 32);
        addButton(CTL_LOCKED, "Locked Accounts", 390, 58, 125, 32);
        addText("Unlock", 530, 64, 48, 22);
        addEdit(CTL_UNLOCKNAME, 580, 60, 98, 28, false);
        addButton(CTL_UNLOCK, "Unlock", 685, 58, 70, 32);

        addText("Add", 20, 108, 30, 22);
        addChoiceBox(CTL_KIND, "Event|Movie", 52, 104, 80);
        addText("Name", 145, 108, 40, 22);
        addEdit(CTL_F_NAME, 188, 104, 170, 28, false);
        addText("Date", 368, 108, 35, 22);
        addEdit(CTL_F_DATE, 405, 104, 90, 28, false);
        addText("Time", 505, 108, 35, 22);
        addEdit(CTL_F_TIME, 542, 104, 55, 28, false);

        addText("Venue/Hall", 20, 146, 72, 22);
        addEdit(CTL_F_VENUE, 94, 142, 150, 28, false);
        addText("Price", 255, 146, 40, 22);
        addEdit(CTL_F_PRICE, 298, 142, 60, 28, false);
        addText("Seats", 370, 146, 40, 22);
        addEdit(CTL_F_SEATS, 412, 142, 60, 28, false);
        addButton(CTL_ADD, "Add to list", 500, 140, 120, 32);

        addText("Movies only:", 20, 184, 78, 22);
        addText("Genre", 102, 184, 45, 22);
        addEdit(CTL_F_GENRE, 150, 180, 100, 28, false);
        addText("Language", 262, 184, 60, 22);
        addEdit(CTL_F_LANG, 326, 180, 100, 28, false);
        addText("Length (min)", 438, 184, 80, 22);
        addEdit(CTL_F_LENGTH, 520, 180, 50, 28, false);

        addOutput(20, 218, 735, 318);
        defaultButton = CTL_ADD;
        clearDisplay();
        buildEventsTable();
        display << "\n";
        buildMoviesTable();
        showDisplay();
    }
};

class Scanner : public User {
public:
    Scanner(string u, string n, string p) : User(u, n, p) { role = "Scanner"; }

    void showScreen() {
        addHeader("NOQ  //  gate mode: " + currentName, "vibe check time");
        addButton(CTL_EVENTS, "Events", 20, 58, 110, 32);
        addButton(CTL_MOVIES, "Movies", 140, 58, 110, 32);

        addText("Show ID", 20, 108, 55, 22);
        addEdit(CTL_SHOWID, 78, 104, 70, 28, false);
        addText("QR code", 165, 108, 55, 22);
        addEdit(CTL_QR, 224, 104, 200, 28, false);
        addButton(CTL_SCAN, "Scan Ticket", 442, 102, 120, 32);
        resultColor = COL_MUTED;
        addLabel(CTL_RESULT, "type the show ID + QR code, then hit Scan Ticket", 20, 142, 735, 24, 0, fontBold);

        addOutput(20, 174, 735, 362);
        scanHistory = "";
        defaultButton = CTL_SCAN;
        clearDisplay();
        buildEventsTable();
        display << "\n";
        buildMoviesTable();
        showDisplay();
    }
};

// takes any kind of user and shows ITS OWN screen (polymorphism)
void runScreen(User &u) {
    u.showScreen();
}

// ============================================================
//  11. SCREENS AND BUTTON ACTIONS
// ============================================================

void showLoginScreen() {
    clearScreen();
    currentUser = ""; currentName = ""; currentRole = "";
    SetWindowTextA(hwndMain, "NOQ - no queue, just vibes");
    bannerLeft = "NOQ  //  no queue, just vibes";
    bannerRight = "";
    addBanner();
    addLabel(CTL_TITLE, "NOQ", 0, 62, 774, 66, SS_CENTER, fontBig);
    addLabel(CTL_TAGLINE, "events + movies. zero queue. maximum vibes.", 0, 130, 774, 24, SS_CENTER, fontBold);

    addText("Username", 240, 182, 100, 22);
    addEdit(CTL_USER, 345, 178, 230, 28, false);
    addLabel(CTL_HINT_USER, "letters only - no numbers", 345, 209, 400, 18);
    addText("Password", 240, 238, 100, 22);
    addEdit(CTL_PASS, 345, 234, 230, 28, true);
    addLabel(CTL_HINT_PASS, passwordChecklist(""), 345, 265, 420, 18);

    addButton(CTL_LOGIN, "Log In", 345, 300, 110, 38);
    addButton(CTL_GOREGISTER, "Join the Squad", 465, 300, 140, 38);
    addLabel(CTL_HINT, "demo logins:   admin / Admin@123      gate / Gate@123", 0, 370, 774, 20, SS_CENTER);
    hintUserColor = COL_MUTED;
    hintPassColor = COL_MUTED;
    defaultButton = CTL_LOGIN;
    SetFocus(GetDlgItem(hwndMain, CTL_USER));
}

void showRegisterScreen() {
    clearScreen();
    bannerLeft = "NOQ  //  new here? welcome";
    bannerRight = "";
    addBanner();
    addLabel(CTL_TITLE, "join the squad", 0, 64, 774, 46, SS_CENTER, fontTitle);
    addLabel(CTL_TAGLINE, "sign up and get 100 welcome points in your wallet", 0, 112, 774, 24, SS_CENTER, fontBold);

    addText("Full name", 220, 164, 120, 22);
    addEdit(CTL_NAME, 345, 160, 260, 28, false);
    addText("Username", 220, 212, 120, 22);
    addEdit(CTL_USER, 345, 208, 260, 28, false);
    addLabel(CTL_HINT_USER, "letters only - no numbers", 345, 239, 400, 18);
    addText("Password", 220, 262, 120, 22);
    addEdit(CTL_PASS, 345, 258, 260, 28, true);
    addLabel(CTL_HINT_PASS, passwordChecklist(""), 345, 289, 420, 18);

    addButton(CTL_CREATEACC, "Create Account", 345, 326, 150, 38);
    addButton(CTL_BACK, "Back", 505, 326, 100, 38);
    addLabel(CTL_HINT, "username = letters only (3-15)    |    password = 8+ chars with a letter, a number and a special character", 0, 392, 774, 20, SS_CENTER);
    hintUserColor = COL_MUTED;
    hintPassColor = COL_MUTED;
    defaultButton = CTL_CREATEACC;
    SetFocus(GetDlgItem(hwndMain, CTL_NAME));
}

void doLogin() {
    string u = getField(CTL_USER);
    string p = getField(CTL_PASS);
    int i = tryLogin(u, p);
    if (i == -1) {
        showMessage(message, "Login failed", MB_ICONERROR);
        return;
    }
    currentUser = users[i].username;
    currentName = users[i].name;
    currentRole = users[i].role;
    clearScreen();
    SetWindowTextA(hwndMain, ("NOQ - " + currentRole + ": " + currentName).c_str());
    if (currentRole == "Organizer") {
        Organizer o(currentUser, currentName, users[i].password);
        runScreen(o);
    } else if (currentRole == "Scanner") {
        Scanner s(currentUser, currentName, users[i].password);
        runScreen(s);
    } else {
        Attendee a(currentUser, currentName, users[i].password);
        runScreen(a);
    }
}

void doRegister() {
    string n = getField(CTL_NAME);
    string u = getField(CTL_USER);
    string p = getField(CTL_PASS);
    if (registerUser(u, n, p)) {
        showMessage(message, "Welcome to the squad", MB_ICONINFORMATION);
        showLoginScreen();
    } else {
        showMessage(message, "Could not register", MB_ICONWARNING);
    }
}

void doDetails() {
    string id = toUpper(getField(CTL_SHOWID));
    if (id == "") {
        showMessage("Type the ID (example E1 or M2) in the ID box first.", "Details", MB_ICONWARNING);
        return;
    }
    clearDisplay();
    if (buildDetails(id)) {
        showDisplay();
    } else {
        showMessage(message, "Details", MB_ICONWARNING);
    }
}

void doBook() {
    string id = toUpper(getField(CTL_SHOWID));
    if (id == "") {
        showMessage("Type the ID (example E1 or M2) in the ID box first.", "Book ticket", MB_ICONWARNING);
        return;
    }
    string pointsText = getField(CTL_POINTS);
    int points = 0;
    if (pointsText != "") points = toNumber(pointsText, 0, 1000000);
    if (points == -1) {
        showMessage("Points must be a whole number (or leave the box empty).", "Book ticket", MB_ICONWARNING);
        return;
    }
    if (bookTicket(currentUser, id, getChoice(CTL_TYPE), points)) {
        clearDisplay();
        display << message;
        showDisplay();
        refreshWallet();
        SetDlgItemTextA(hwndMain, CTL_POINTS, "");
        showMessage("Ticket booked! Your receipt is in the big box.", "Booked", MB_ICONINFORMATION);
    } else {
        showMessage(message, "Booking failed", MB_ICONWARNING);
    }
}

void doAdd() {
    string kind = "Event";
    if (getChoice(CTL_KIND) == 2) kind = "Movie";
    bool ok = addEntry(kind, getField(CTL_F_NAME), getField(CTL_F_DATE), getField(CTL_F_TIME),
                       getField(CTL_F_VENUE), getField(CTL_F_PRICE), getField(CTL_F_SEATS),
                       getField(CTL_F_GENRE), getField(CTL_F_LANG), getField(CTL_F_LENGTH));
    if (ok) {
        SetDlgItemTextA(hwndMain, CTL_F_NAME, "");
        SetDlgItemTextA(hwndMain, CTL_F_DATE, "");
        SetDlgItemTextA(hwndMain, CTL_F_TIME, "");
        SetDlgItemTextA(hwndMain, CTL_F_VENUE, "");
        SetDlgItemTextA(hwndMain, CTL_F_PRICE, "");
        SetDlgItemTextA(hwndMain, CTL_F_SEATS, "");
        SetDlgItemTextA(hwndMain, CTL_F_GENRE, "");
        SetDlgItemTextA(hwndMain, CTL_F_LANG, "");
        SetDlgItemTextA(hwndMain, CTL_F_LENGTH, "");
        clearDisplay();
        if (kind == "Movie") buildMoviesTable();
        else buildEventsTable();
        showDisplay();
        showMessage(message, "Added", MB_ICONINFORMATION);
    } else {
        showMessage(message, "Could not add", MB_ICONWARNING);
    }
}

void doUnlock() {
    string name = getField(CTL_UNLOCKNAME);
    if (name == "") {
        showMessage("Type the username to unlock.", "Unlock", MB_ICONWARNING);
        return;
    }
    bool ok = unlockAccount(name);
    clearDisplay();
    buildLocked();
    showDisplay();
    if (ok) {
        SetDlgItemTextA(hwndMain, CTL_UNLOCKNAME, "");
        showMessage(message, "Unlocked", MB_ICONINFORMATION);
    } else {
        showMessage(message, "Unlock", MB_ICONWARNING);
    }
}

void doSales() {
    clearDisplay();
    buildSales();
    string report = display.str();
    saveSalesFile(report);
    display << "\nA copy of this report was saved to sales_report.txt\n";
    showDisplay();
}

void doScan() {
    string gate = toUpper(getField(CTL_SHOWID));
    string qr = toUpper(getField(CTL_QR));
    if (gate == "" || qr == "") {
        showMessage("Enter both the Show ID and the QR code.", "Scan ticket", MB_ICONWARNING);
        return;
    }
    loadEvents();
    if (findEvent(gate) == -1) {
        showMessage("Nothing found with ID " + gate + ". Check the lists for the correct ID.", "Scan ticket", MB_ICONWARNING);
        return;
    }
    bool ok = checkTicket(qr, gate);
    string shown = "";
    if (ok) {
        shown = "[ ALLOW ]  " + message;
        resultColor = COL_GREEN;
        MessageBeep(MB_OK);                      // normal beep = let them in
    } else {
        shown = "[ DENY ]  " + message;
        resultColor = COL_RED;
        MessageBeep(MB_ICONHAND);                // error sound = reject
    }
    SetDlgItemTextA(hwndMain, CTL_RESULT, shown.c_str());
    InvalidateRect(GetDlgItem(hwndMain, CTL_RESULT), NULL, TRUE);
    scanHistory = qr + "   " + shown + "\n" + scanHistory;
    clearDisplay();
    display << "Scans in this session (newest first):\n";
    printLine(79);
    display << scanHistory;
    showDisplay();
    SetDlgItemTextA(hwndMain, CTL_QR, "");
    SetFocus(GetDlgItem(hwndMain, CTL_QR));
}

// ============================================================
//  12. WINDOW PROCEDURE - Windows calls this when something happens
// ============================================================
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {

    // draw the colourful bar and the neon buttons
    if (msg == WM_DRAWITEM) {
        DRAWITEMSTRUCT *d = (DRAWITEMSTRUCT*)lParam;
        if (d->CtlID == CTL_BANNER) drawBanner(d);
        else drawButton(d);
        return TRUE;
    }

    // colours for text boxes and drop-down lists
    if (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX) {
        gdi.setTextColor((HDC)wParam, COL_WHITE);
        gdi.setBkColor((HDC)wParam, COL_EDIT);
        return (LRESULT)brushEdit;
    }

    // colours for labels (and the read-only big box)
    if (msg == WM_CTLCOLORSTATIC) {
        int id = GetDlgCtrlID((HWND)lParam);
        HDC hdc = (HDC)wParam;
        if (id == CTL_OUTPUT) {
            gdi.setTextColor(hdc, COL_MINT);
            gdi.setBkColor(hdc, COL_OUT);
            return (LRESULT)brushOut;
        }
        COLORREF c = COL_LAVENDER;
        if (id == CTL_TITLE) c = COL_PINK;
        else if (id == CTL_TAGLINE) c = COL_CYAN;
        else if (id == CTL_HINT) c = COL_MUTED;
        else if (id == CTL_HINT_USER) c = hintUserColor;
        else if (id == CTL_HINT_PASS) c = hintPassColor;
        else if (id == CTL_RESULT) c = resultColor;
        gdi.setTextColor(hdc, c);
        gdi.setBkMode(hdc, TRANSPARENT);
        return (LRESULT)brushBg;
    }

    // the user is typing in a box: update the live username / password hints
    if (msg == WM_COMMAND && HIWORD(wParam) == EN_CHANGE) {
        int box = LOWORD(wParam);
        if (box == CTL_USER || box == CTL_PASS) updateHints();
        return 0;
    }

    if (msg == WM_COMMAND && HIWORD(wParam) == 0) {      // a button was clicked (or ENTER pressed)
        int id = LOWORD(wParam);
        if (id == IDOK) {                                // ENTER was pressed inside a box
            int focusId = GetDlgCtrlID(GetFocus());
            if (focusId == CTL_OUTPUT) return 0;         // ENTER inside the big text box does nothing
            if (focusId == CTL_UNLOCKNAME) id = CTL_UNLOCK;
            else id = defaultButton;                     // otherwise: the screen's main button
        }

        if (id == CTL_LOGIN) doLogin();
        else if (id == CTL_GOREGISTER) showRegisterScreen();
        else if (id == CTL_CREATEACC) doRegister();
        else if (id == CTL_BACK) showLoginScreen();
        else if (id == CTL_LOGOUT) showLoginScreen();
        else if (id == CTL_EVENTS) { clearDisplay(); buildEventsTable(); showDisplay(); }
        else if (id == CTL_MOVIES) { clearDisplay(); buildMoviesTable(); showDisplay(); }
        else if (id == CTL_MYTICKETS) { clearDisplay(); buildMyTickets(currentUser); showDisplay(); }
        else if (id == CTL_MYWALLET) { clearDisplay(); buildWallet(currentUser); showDisplay(); refreshWallet(); }
        else if (id == CTL_DETAILS) doDetails();
        else if (id == CTL_BOOK) doBook();
        else if (id == CTL_SALES) doSales();
        else if (id == CTL_SCANLOG) { clearDisplay(); buildLog(); showDisplay(); }
        else if (id == CTL_LOCKED) { clearDisplay(); buildLocked(); showDisplay(); }
        else if (id == CTL_UNLOCK) doUnlock();
        else if (id == CTL_ADD) doAdd();
        else if (id == CTL_SCAN) doScan();
        return 0;
    }

    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ============================================================
//  13. STARTING DATA
// ============================================================

// first run only: fill events.txt with ready-made events
void makeStartingEvents() {
    loadEvents();
    if (eventCount > 0) return;              // something exists already, do nothing

    string names[10] = {
        "Qawali Night", "DJ Night", "Bonfire Night", "International Conference",
        "Mushaira Evening", "Food Festival", "Cricket Tournament Final",
        "Career Fair and Job Expo", "Stand-up Comedy Night", "Spring Fest Concert"
    };
    string dates[10] = {
        "2026-12-18", "2026-12-20", "2026-12-23", "2027-01-10", "2027-01-15",
        "2027-01-22", "2027-01-30", "2027-02-05", "2027-02-12", "2027-03-01"
    };
    string times[10] = {
        "20:00", "21:00", "19:30", "09:00", "19:00",
        "12:00", "14:00", "10:00", "20:00", "18:00"
    };
    string venues[10] = {
        "Main Auditorium", "Open Air Ground", "Lawn", "Conference Hall",
        "Main Auditorium", "Central Grounds", "Cricket Ground",
        "Exhibition Hall", "Main Auditorium", "Open Air Ground"
    };
    double prices[10] = { 500, 800, 300, 1500, 200, 150, 100, 100, 700, 1000 };
    int seats[10]     = { 400, 600, 150, 300, 250, 1000, 800, 500, 350, 700 };

    for (int i = 0; i < 10; i++) {
        events[i].id = "E" + toText(i + 1);
        events[i].kind = "Event";
        events[i].name = names[i];
        events[i].date = dates[i];
        events[i].showTime = times[i];
        events[i].venue = venues[i];
        events[i].genre = "";
        events[i].language = "";
        events[i].duration = 0;
        events[i].price = prices[i];
        events[i].seats = seats[i];
        events[i].sold = 0;
    }
    eventCount = 10;
    saveEvents();
}

// runs when there are no movie shows yet: adds ready-made movie shows
void makeStartingMovies() {
    loadEvents();
    if (countKind("Movie") > 0) return;      // movies exist already, do nothing
    if (eventCount + 8 > MAX_EVENTS) return;

    string names[8] = {
        "Inception", "Inception", "Interstellar", "The Dark Knight",
        "Avengers: Endgame", "Maula Jatt", "Maula Jatt", "Interstellar"
    };
    string genres[8] = {
        "Sci-Fi", "Sci-Fi", "Sci-Fi", "Action", "Action", "Action", "Action", "Sci-Fi"
    };
    string languages[8] = {
        "English", "English", "English", "English", "English", "Punjabi", "Punjabi", "English"
    };
    int lengths[8] = { 148, 148, 169, 152, 181, 153, 153, 169 };
    string dates[8] = {
        "2026-12-12", "2026-12-12", "2026-12-13", "2026-12-13",
        "2026-12-14", "2026-12-15", "2026-12-16", "2026-12-17"
    };
    string times[8] = {
        "18:00", "21:30", "17:00", "20:00", "16:00", "19:00", "22:00", "21:00"
    };
    string halls[8] = {
        "Cinema Hall 1", "Cinema Hall 1", "Cinema Hall 1", "Cinema Hall 2",
        "Cinema Hall 2", "Cinema Hall 3", "Cinema Hall 3", "Cinema Hall 1"
    };
    double prices[8] = { 600, 700, 600, 600, 800, 500, 500, 600 };
    int seats[8]     = { 120, 120, 120, 100, 100, 80, 80, 120 };

    for (int i = 0; i < 8; i++) {
        int n = eventCount + i;
        events[n].id = "M" + toText(i + 1);
        events[n].kind = "Movie";
        events[n].name = names[i];
        events[n].genre = genres[i];
        events[n].language = languages[i];
        events[n].duration = lengths[i];
        events[n].date = dates[i];
        events[n].showTime = times[i];
        events[n].venue = halls[i];
        events[n].price = prices[i];
        events[n].seats = seats[i];
        events[n].sold = 0;
    }
    eventCount = eventCount + 8;
    saveEvents();
}

// first run only: make an organizer and a scanner account.
// Their passwords follow the password rules (letters + number + special character).
void makeStartingUsers() {
    loadUsers();
    if (userCount == 0) {
        addUserToFile("admin", "Event Organizer", "Admin@123", "Organizer");
        addUserToFile("gate", "Gate Staff", "Gate@123", "Scanner");
        return;
    }
    // older files had the weak demo passwords, so upgrade them to follow the new rules
    bool changed = false;
    for (int i = 0; i < userCount; i++) {
        if (users[i].username == "admin" && users[i].password == "admin123") {
            users[i].password = "Admin@123";
            changed = true;
        }
        if (users[i].username == "gate" && users[i].password == "gate123") {
            users[i].password = "Gate@123";
            changed = true;
        }
    }
    if (changed) saveUsers();
}

// ============================================================
//  14. PROGRAM START
// ============================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    hInst = hInstance;
    if (!loadGdi()) {
        MessageBoxA(NULL, "Could not load the Windows graphics library (gdi32.dll).", "NOQ", MB_OK | MB_ICONERROR);
        return 1;
    }
    makeLook();
    makeStartingUsers();
    makeStartingEvents();
    makeStartingMovies();

    WNDCLASSA wc;
    wc.style = 0;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = brushBg;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "NOQWindow";
    RegisterClassA(&wc);

    hwndMain = CreateWindowExA(0, "NOQWindow", "NOQ - no queue, just vibes",
                               WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                               CW_USEDEFAULT, CW_USEDEFAULT, 790, 600,
                               NULL, NULL, hInstance, NULL);
    showLoginScreen();
    ShowWindow(hwndMain, nCmdShow);
    UpdateWindow(hwndMain);

    // message loop: keeps the window alive and handles clicks and typing
    MSG msg;
    for (; GetMessageA(&msg, NULL, 0, 0); ) {
        if (!IsDialogMessageA(hwndMain, &msg)) {         // lets TAB and ENTER work
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return (int)msg.wParam;
}

// ============================================================
//  Extra starter: lets the program also run if Dev-C++ created a
//  "Console Application" project instead of a "Windows Application"
// ============================================================
int main() {
    return WinMain(GetModuleHandleA(NULL), NULL, GetCommandLineA(), SW_SHOWDEFAULT);
}
