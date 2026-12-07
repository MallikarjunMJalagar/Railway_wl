// Railway Waiting List System - DSA Capstone (C++): Queue implemented with a Linked List
// Build:  g++ -std=c++11 -O2 railway_wl.cpp -o railway_wl
// Run:    ./railway_wl          (Windows: railway_wl.exe)     Self-test: ./railway_wl --test
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

const string DATA_FILE = "data.txt";

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

struct Passenger {
    string pnr, name, trainNo;
    int age = 0;
    int seat = 0;  // 0 while on the waiting list
};

// ---------- Queue using a singly linked list ----------
struct QNode {
    Passenger data;
    QNode* next;
    explicit QNode(const Passenger& p) : data(p), next(nullptr) {}
};

class LinkedQueue {
    QNode *head, *tail;
    int count;

public:
    LinkedQueue() : head(nullptr), tail(nullptr), count(0) {}
    ~LinkedQueue() { while (head) { QNode* n = head; head = head->next; delete n; } }
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    int size() const { return count; }
    bool empty() const { return head == nullptr; }

    // O(1): add at the tail
    void enqueue(const Passenger& p) {
        QNode* n = new QNode(p);
        if (!tail) head = tail = n;
        else { tail->next = n; tail = n; }
        count++;
    }

    // O(1): remove from the head (first come, first promoted)
    bool dequeue(Passenger& out) {
        if (!head) return false;
        QNode* n = head;
        out = n->data;
        head = n->next;
        if (!head) tail = nullptr;
        delete n;
        count--;
        return true;
    }

    // O(n): remove a cancelled WL ticket from anywhere in the list
    bool remove(const string& pnr, Passenger& out) {
        QNode *prev = nullptr, *cur = head;
        while (cur && cur->data.pnr != pnr) { prev = cur; cur = cur->next; }
        if (!cur) return false;
        out = cur->data;
        if (!prev) head = cur->next;
        else prev->next = cur->next;
        if (cur == tail) tail = prev;
        delete cur;
        count--;
        return true;
    }

    // 1-based WL position, 0 if not present
    int position(const string& pnr) const {
        int pos = 1;
        for (QNode* c = head; c; c = c->next, pos++)
            if (c->data.pnr == pnr) return pos;
        return 0;
    }

    vector<Passenger> toVector() const {
        vector<Passenger> v;
        for (QNode* c = head; c; c = c->next) v.push_back(c->data);
        return v;
    }
};

// ---------- Train ----------
struct Train {
    string number, name, route;
    int capacity, wlLimit;
    map<string, Passenger> confirmed;  // pnr -> passenger
    set<int> freeSeats;
    LinkedQueue waiting;

    Train(const string& no, const string& nm, const string& rt, int cap, int wl)
        : number(no), name(nm), route(rt), capacity(cap), wlLimit(wl) {
        for (int i = 1; i <= cap; i++) freeSeats.insert(i);
    }

    int available() const { return (int)freeSeats.size(); }

    // returns "CNF", "WL" or "FULL"
    string book(Passenger& p) {
        if (!freeSeats.empty()) {
            p.seat = *freeSeats.begin();
            freeSeats.erase(freeSeats.begin());
            confirmed[p.pnr] = p;
            return "CNF";
        }
        if (waiting.size() < wlLimit) {
            p.seat = 0;
            waiting.enqueue(p);
            return "WL";
        }
        return "FULL";
    }

    // cancels a ticket; if a confirmed seat was freed, the WL head is promoted
    bool cancel(const string& pnr, Passenger& cancelled, bool& wasPromoted, Passenger& promoted) {
        wasPromoted = false;
        map<string, Passenger>::iterator it = confirmed.find(pnr);
        if (it != confirmed.end()) {
            cancelled = it->second;
            int seat = cancelled.seat;
            confirmed.erase(it);
            Passenger next;
            if (waiting.dequeue(next)) {
                next.seat = seat;
                confirmed[next.pnr] = next;
                promoted = next;
                wasPromoted = true;
            } else {
                freeSeats.insert(seat);
            }
            return true;
        }
        return waiting.remove(pnr, cancelled);
    }

    // "CNF / Seat 2", "WL / 3" or "" if unknown
    string status(const string& pnr) const {
        map<string, Passenger>::const_iterator it = confirmed.find(pnr);
        if (it != confirmed.end()) return "CNF / Seat " + to_string(it->second.seat);
        int pos = waiting.position(pnr);
        return pos ? "WL / " + to_string(pos) : "";
    }
};

// ---------- Reservation system ----------
class ReservationSystem {
public:
    map<string, unique_ptr<Train> > trains;
    map<string, string> pnrIndex;  // pnr -> train number
    long long nextPnr = 2400000001LL;

    void addTrain(const string& no, const string& nm, const string& rt, int cap, int wl) {
        trains[no] = unique_ptr<Train>(new Train(no, nm, rt, cap, wl));
    }

    // result: "CNF", "WL", "FULL" or "NO_TRAIN"
    bool book(const string& trainNo, const string& name, int age, Passenger& p, string& result) {
        map<string, unique_ptr<Train> >::iterator it = trains.find(trainNo);
        if (it == trains.end()) { result = "NO_TRAIN"; return false; }
        p.pnr = to_string(nextPnr);
        p.name = name;
        p.age = age;
        p.trainNo = trainNo;
        result = it->second->book(p);
        if (result == "FULL") return false;
        nextPnr++;
        pnrIndex[p.pnr] = trainNo;
        return true;
    }

    // fills passenger + train + status; false if PNR unknown
    bool status(const string& pnr, Passenger& p, Train*& train, string& st) {
        map<string, string>::iterator it = pnrIndex.find(pnr);
        if (it == pnrIndex.end()) return false;
        train = trains[it->second].get();
        st = train->status(pnr);
        map<string, Passenger>::iterator c = train->confirmed.find(pnr);
        if (c != train->confirmed.end()) p = c->second;
        else for (const Passenger& w : train->waiting.toVector()) if (w.pnr == pnr) p = w;
        return true;
    }

    bool cancel(const string& pnr, Passenger& cancelled, bool& wasPromoted, Passenger& promoted, Train*& train) {
        map<string, string>::iterator it = pnrIndex.find(pnr);
        if (it == pnrIndex.end()) return false;
        train = trains[it->second].get();
        train->cancel(pnr, cancelled, wasPromoted, promoted);
        pnrIndex.erase(it);
        return true;
    }

    // ----- save / load (plain text, waiting-list order preserved) -----
    void save(const string& path) const {
        ofstream f(path);
        f << "NEXT_PNR|" << nextPnr << "\n";
        for (map<string, unique_ptr<Train> >::const_iterator it = trains.begin(); it != trains.end(); ++it) {
            const Train& t = *it->second;
            f << "TRAIN|" << t.number << "|" << t.name << "|" << t.route << "|" << t.capacity << "|" << t.wlLimit << "\n";
            for (map<string, Passenger>::const_iterator c = t.confirmed.begin(); c != t.confirmed.end(); ++c)
                f << "C|" << c->second.pnr << "|" << c->second.name << "|" << c->second.age << "|" << c->second.seat << "\n";
            for (const Passenger& w : t.waiting.toVector())
                f << "W|" << w.pnr << "|" << w.name << "|" << w.age << "\n";
        }
    }

    bool load(const string& path) {
        ifstream f(path);
        if (!f) return false;
        trains.clear();
        pnrIndex.clear();
        string line;
        Train* cur = nullptr;
        while (getline(f, line)) {
            vector<string> p;
            stringstream ss(line);
            string tok;
            while (getline(ss, tok, '|')) p.push_back(tok);
            if (p.empty()) continue;
            try {
                if (p[0] == "NEXT_PNR" && p.size() >= 2) nextPnr = stoll(p[1]);
                else if (p[0] == "TRAIN" && p.size() >= 6) {
                    addTrain(p[1], p[2], p[3], stoi(p[4]), stoi(p[5]));
                    cur = trains[p[1]].get();
                } else if (p[0] == "C" && cur && p.size() >= 5) {
                    Passenger x; x.pnr = p[1]; x.name = p[2]; x.age = stoi(p[3]); x.seat = stoi(p[4]); x.trainNo = cur->number;
                    cur->confirmed[x.pnr] = x;
                    cur->freeSeats.erase(x.seat);
                    pnrIndex[x.pnr] = cur->number;
                } else if (p[0] == "W" && cur && p.size() >= 4) {
                    Passenger x; x.pnr = p[1]; x.name = p[2]; x.age = stoi(p[3]); x.trainNo = cur->number;
                    cur->waiting.enqueue(x);
                    pnrIndex[x.pnr] = cur->number;
                }
            } catch (...) { return false; }
        }
        return !trains.empty();
    }
};

void defaultTrains(ReservationSystem& rs) {
    rs.addTrain("12628", "Karnataka Express", "Bengaluru - New Delhi", 4, 5);
    rs.addTrain("12007", "Shatabdi Express", "Bengaluru - Chennai", 3, 3);
    rs.addTrain("16524", "Mysuru Express", "Bengaluru - Mysuru", 5, 4);
}

// ---------- menu actions ----------
string readLine(const string& prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return trim(s);
}

void listTrains(ReservationSystem& rs) {
    cout << "\nNo     Train               Route                   Seats   WL\n";
    for (map<string, unique_ptr<Train> >::iterator it = rs.trains.begin(); it != rs.trains.end(); ++it) {
        Train& t = *it->second;
        string a = t.number + string(7 - min<size_t>(6, t.number.size()), ' ');
        string b = t.name + string(20 - min<size_t>(19, t.name.size()), ' ');
        string c = t.route + string(24 - min<size_t>(23, t.route.size()), ' ');
        string d = to_string(t.available());
        d += string(8 - min<size_t>(7, d.size()), ' ');
        cout << a << b << c << d << t.waiting.size() << "/" << t.wlLimit << "\n";
    }
}

string pickTrain(ReservationSystem& rs) {
    listTrains(rs);
    string no = readLine("Train number: ");
    return rs.trains.count(no) ? no : "";
}

void bookTicket(ReservationSystem& rs) {
    string no = pickTrain(rs);
    if (no.empty()) { cout << "  Invalid train number.\n"; return; }
    string name = readLine("Passenger name: ");
    for (size_t i = 0; i < name.size(); i++) if (name[i] == '|') name[i] = ' ';
    if (name.empty()) { cout << "  Name cannot be empty.\n"; return; }
    int age = 0;
    try { age = stoi(readLine("Age: ")); } catch (...) { age = 0; }
    if (age <= 0 || age >= 120) { cout << "  Invalid age.\n"; return; }
    Passenger p;
    string result;
    if (rs.book(no, name, age, p, result)) {
        if (result == "CNF") cout << "  CONFIRMED! PNR " << p.pnr << ", Seat " << p.seat << "\n";
        else cout << "  Train full. Added to WAITING LIST: WL/" << rs.trains[no]->waiting.position(p.pnr)
                  << ", PNR " << p.pnr << "\n";
    } else {
        cout << "  Sorry, waiting list is also full (REGRET). Try another train.\n";
    }
}

void pnrStatus(ReservationSystem& rs) {
    Passenger p; Train* t = nullptr; string st;
    if (!rs.status(readLine("PNR: "), p, t, st)) { cout << "  PNR not found.\n"; return; }
    cout << "  " << p.name << " (" << p.age << ") | " << t->number << " " << t->name << " | Status: " << st << "\n";
}

void cancelTicket(ReservationSystem& rs) {
    Passenger c, pr; bool promoted = false; Train* t = nullptr;
    if (!rs.cancel(readLine("PNR to cancel: "), c, promoted, pr, t)) { cout << "  PNR not found.\n"; return; }
    cout << "  Cancelled ticket of " << c.name << ".\n";
    if (promoted)
        cout << "  PROMOTED: " << pr.name << " (PNR " << pr.pnr << ") WL -> CNF, Seat " << pr.seat << "\n";
    if (t->waiting.size()) cout << "  Waiting list positions updated.\n";
}

void trainChart(ReservationSystem& rs) {
    string no = pickTrain(rs);
    if (no.empty()) { cout << "  Invalid train number.\n"; return; }
    Train& t = *rs.trains[no];
    cout << "\n  " << t.name << " (" << t.number << ") - " << t.route << "\n  CONFIRMED:\n";
    map<int, string> seats;
    for (map<string, Passenger>::iterator it = t.confirmed.begin(); it != t.confirmed.end(); ++it)
        seats[it->second.seat] = it->second.name + "  PNR " + it->second.pnr;
    for (int s = 1; s <= t.capacity; s++)
        cout << "    Seat " << s << "  " << (seats.count(s) ? seats[s] : "(empty)") << "\n";
    cout << "  WAITING LIST (queue front -> back):\n";
    vector<Passenger> wl = t.waiting.toVector();
    if (wl.empty()) { cout << "    (empty)\n"; return; }
    cout << "    HEAD -> ";
    for (size_t i = 0; i < wl.size(); i++)
        cout << "[WL" << i + 1 << " " << wl[i].name.substr(0, wl[i].name.find(' ')) << "] -> ";
    cout << "NULL\n";
}

void demo() {
    ReservationSystem rs;
    rs.addTrain("T1", "Demo Express", "A - B", 2, 3);
    cout << "Train has 2 seats and room for 3 on the waiting list.\n\n";
    map<string, string> pnrs;
    const char* names[] = {"Asha", "Bharath", "Chitra", "Deepak", "Esha"};
    for (const char* n : names) {
        Passenger p; string r;
        rs.book("T1", n, 20, p, r);
        pnrs[n] = p.pnr;
        Passenger q; Train* t; string st;
        rs.status(p.pnr, q, t, st);
        cout << "  Book " << n << " -> " << st << "\n";
    }
    Passenger f; string r;
    rs.book("T1", "Farhan", 20, f, r);
    cout << "  Book Farhan -> " << (r == "FULL" ? "REGRET (WL full)" : r) << "\n";

    cout << "\nAsha cancels her confirmed ticket:\n";
    Passenger c, pr; bool promoted; Train* t;
    rs.cancel(pnrs["Asha"], c, promoted, pr, t);
    cout << "  " << pr.name << " promoted WL -> CNF, Seat " << pr.seat << "\n  New positions: ";
    vector<Passenger> wl = t->waiting.toVector();
    for (size_t i = 0; i < wl.size(); i++) cout << (i ? ", " : "") << wl[i].name << "=WL/" << i + 1;
    cout << "\n\nEsha (last in queue) cancels her waiting ticket:\n";
    rs.cancel(pnrs["Esha"], c, promoted, pr, t);
    cout << "  Deepak still at WL/" << t->waiting.position(pnrs["Deepak"]) << "\n";
}

// ---------- self-test ----------
void runTests() {
    // queue FIFO + removal from head / middle / tail
    LinkedQueue q;
    for (int i = 1; i <= 4; i++) { Passenger p; p.pnr = to_string(i); q.enqueue(p); }
    Passenger x;
    assert(q.remove("2", x) && x.pnr == "2");
    assert(q.remove("1", x) && x.pnr == "1");
    assert(q.remove("4", x) && x.pnr == "4");
    assert(!q.remove("99", x) && q.size() == 1);
    Passenger p5; p5.pnr = "5"; q.enqueue(p5);
    assert(q.dequeue(x) && x.pnr == "3");
    assert(q.dequeue(x) && x.pnr == "5" && q.empty() && !q.dequeue(x));

    // booking flow: 2 seats, 2 WL slots
    ReservationSystem rs;
    rs.addTrain("T", "Test", "A-B", 2, 2);
    Passenger ps[5]; string res[5];
    const char* nm[] = {"a", "b", "c", "d", "e"};
    for (int i = 0; i < 5; i++) rs.book("T", nm[i], 30, ps[i], res[i]);
    assert(res[0] == "CNF" && res[1] == "CNF" && res[2] == "WL" && res[3] == "WL" && res[4] == "FULL");

    // save / load keeps WL order
    rs.save("_test.txt");
    ReservationSystem rs2;
    assert(rs2.load("_test.txt"));
    remove("_test.txt");
    Passenger q2; Train* t; string st;
    rs2.status(ps[3].pnr, q2, t, st);
    assert(st == "WL / 2");

    // cancel confirmed -> head promoted into the freed seat
    Passenger c, pr; bool promoted;
    assert(rs.cancel(ps[0].pnr, c, promoted, pr, t));
    assert(promoted && pr.pnr == ps[2].pnr && pr.seat == 1);
    rs.status(ps[3].pnr, q2, t, st);
    assert(st == "WL / 1");

    // cancel a waiting ticket -> nobody promoted, positions shift
    ReservationSystem r3;
    r3.addTrain("T", "Test", "A-B", 1, 3);
    Passenger a, b, d; string r;
    r3.book("T", "a", 20, a, r); r3.book("T", "b", 20, b, r); r3.book("T", "d", 20, d, r);
    assert(r3.cancel(b.pnr, c, promoted, pr, t) && !promoted);
    r3.status(d.pnr, q2, t, st);
    assert(st == "WL / 1");

    // seat freed when nobody is waiting
    ReservationSystem r4;
    r4.addTrain("T", "Test", "A-B", 2, 2);
    Passenger e; r4.book("T", "e", 20, e, r);
    r4.cancel(e.pnr, c, promoted, pr, t);
    assert(t->available() == 2 && !r4.status(e.pnr, q2, t, st));
    cout << "All tests passed.\n";
}

// ---------- main ----------
const char* MENU =
    "\n===== RAILWAY WAITING LIST SYSTEM =====\n"
    " 1. View trains & availability\n 2. Book ticket\n 3. Check PNR status\n"
    " 4. Cancel ticket\n 5. View train chart (confirmed + waiting list)\n"
    " 6. Run demo walkthrough\n 7. Save & Exit\n";

int main(int argc, char** argv) {
    if (argc > 1 && string(argv[1]) == "--test") { runTests(); return 0; }
    ReservationSystem rs;
    if (!rs.load(DATA_FILE)) defaultTrains(rs);
    while (true) {
        cout << MENU;
        string c = readLine("Choose (1-7): ");
        if (!cin) break;
        if (c == "1") listTrains(rs);
        else if (c == "2") bookTicket(rs);
        else if (c == "3") pnrStatus(rs);
        else if (c == "4") cancelTicket(rs);
        else if (c == "5") trainChart(rs);
        else if (c == "6") demo();
        else if (c == "7") { rs.save(DATA_FILE); cout << "Saved. Happy journey!\n"; break; }
        else cout << "  Invalid choice.\n";
    }
    return 0;
}
