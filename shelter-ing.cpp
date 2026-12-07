// ~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~
// Shelter-ing - Hurricane Shelter and Evacuee Coordinator
// CIT234 Data Structures and Algorithms - Final Project
//
// Data structures used:
//   - Singly linked list  : the list of shelters, and each shelter's occupants
//   - Queue (linked)      : waiting lists (one priority queue + one normal queue per shelter)
//   - Binary Search Tree  : all evacuees, keyed by name (then ID)

// Algorithms used:
//   - BST insert / search / delete / in-order traversal (recursive)
//   - Insertion sort and selection sort (compared in the capacity report and the benchmark)
// 
// Storage: 
//   - shelter-ing.json
//
// Build:  g++ -std=c++17 -Wall shelter-ing.cpp -o shelter-ing
// Run:    ./shelter-ing
// ~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <chrono>
#include <iomanip>
using namespace std;

const string DATA_FILE = "shelter-ing.json";

namespace UI {
    const string RESET  = "\033[0m";
    const string BOLD   = "\033[1m";
    const string NAVY   = "\033[38;5;25m";
    const string TEAL   = "\033[38;5;37m";
    const string GREEN  = "\033[32m";
    const string YELLOW = "\033[33m";
    const string RED    = "\033[31m";
    const string MUTED  = "\033[90m";

    void line(char ch = '=', int width = 64) {
        cout << TEAL << string(width, ch) << RESET << "\n";
    }
    void title(const string& text) {
        line('=');
        cout << NAVY << BOLD << "  " << text << RESET << "\n";
        line('=');
    }
    void success(const string& text) { cout << GREEN << "  [SUCCESS] " << text << RESET << "\n"; }
    void warning(const string& text) { cout << YELLOW << "  [NOTICE]  " << text << RESET << "\n"; }
    void error(const string& text) { cout << RED << "  [ERROR]   " << text << RESET << "\n"; }
}


struct Evacuee {
    int id = 0;
    string name;
    int age = 0;
    bool priority = false;
    int shelterId = 0;
    bool waiting = false;
};

// ~-~-~
// QUEUE
// ~-~-~
class Queue {
    struct Node { Evacuee* e; Node* next; };
    Node* head = nullptr;
    Node* tail = nullptr;
    int count = 0;
public:
    Queue() {}
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(Evacuee* e) {
        Node* n = new Node{e, nullptr};
        if (tail) tail->next = n; else head = n;
        tail = n;
        count++;
    }

    Evacuee* dequeue() {
        if (!head) return nullptr;
        Node* n = head;
        Evacuee* e = n->e;
        head = n->next;
        if (!head) tail = nullptr;
        delete n;
        count--;
        return e;
    }
  
    bool remove(Evacuee* e) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur && cur->e != e) { prev = cur; cur = cur->next; }
        if (!cur) return false;
        if (prev) prev->next = cur->next; else head = cur->next;
        if (cur == tail) tail = prev;
        delete cur;
        count--;
        return true;
    }

    bool empty() const { return count == 0; }

    int size() const { return count; }

    void print(const string& label) const {
        Node* c = head;
        int pos = 1;
        while (c) {
            cout << "      " << label << " #" << pos++ << ": " << c->e->name
                 << " (ID " << c->e->id << ")\n";
            c = c->next;
        }
    }
    ~Queue() { while (head) dequeue(); }
};

// ~-~-~-~-~-~-~
// OCCUPANT LIST
// ~-~-~-~-~-~-~
class OccupantList {
    struct Node { Evacuee* e; Node* next; };
    Node* head = nullptr;
    int count = 0;
public:
    OccupantList() {}
    OccupantList(const OccupantList&) = delete;
    OccupantList& operator=(const OccupantList&) = delete;

    void add(Evacuee* e) { head = new Node{e, head}; count++; }
    bool remove(Evacuee* e) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur && cur->e != e) { prev = cur; cur = cur->next; }
        if (!cur) return false;
        if (prev) prev->next = cur->next; else head = cur->next;
        delete cur;
        count--;
        return true;
    }

    int size() const { return count; }
    // Print everyone currently in the shelter. O(n)
    void print() const {
        for (Node* c = head; c; c = c->next)
            cout << "      - " << c->e->name << " (ID " << c->e->id << ", age " << c->e->age << ")\n";
    }
    ~OccupantList() { while (head) remove(head->e); }
};

// ~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~
// SHELTER and the linked list of shelters
// ~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~-~
struct Shelter {
    int id = 0;
    string name;
    string parish;
    int capacity = 0;
    OccupantList occupants;
    Queue priorityQ;
    Queue normalQ;
    Shelter* next = nullptr;
};

Shelter* shelterHead = nullptr;
int nextShelterId = 1;
int nextEvacueeId = 1;

Shelter* addShelter(int id, const string& name, const string& parish, int capacity) {
    Shelter* s = new Shelter();
    s->id = id; s->name = name; s->parish = parish; s->capacity = capacity;
    if (!shelterHead) shelterHead = s;
    else {
        Shelter* c = shelterHead;
        while (c->next) c = c->next;
        c->next = s;
    }
    return s;
}

Shelter* findShelter(int id) {
    for (Shelter* s = shelterHead; s; s = s->next)
        if (s->id == id) return s;
    return nullptr;
}

int remaining(const Shelter* s) { return s->capacity - s->occupants.size(); }

// ~-~-~-~-~-~-~-~-~-~
// BINARY SEARCH TREE
// ~-~-~-~-~-~-~-~-~-~
struct BNode {
    Evacuee* e;
    BNode* left;
    BNode* right;
};
BNode* root = nullptr;

string toLower(string s) {
    for (char& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

int compareEvacuees(const Evacuee* a, const Evacuee* b) {
    string x = toLower(a->name), y = toLower(b->name);
    if (x < y) return -1;
    if (x > y) return 1;
    if (a->id < b->id) return -1;
    if (a->id > b->id) return 1;
    return 0;
}

// BST insert
BNode* bstInsert(BNode* node, Evacuee* e) {
    if (!node) return new BNode{e, nullptr, nullptr};
    if (compareEvacuees(e, node->e) < 0) node->left = bstInsert(node->left, e);
    else node->right = bstInsert(node->right, e);
    return node;
}

// BST prefix search
void bstSearchPrefix(BNode* node, const string& key, vector<Evacuee*>& out) {
    if (!node) return;
    string nm = toLower(node->e->name);
    string prefix = nm.substr(0, key.size());
    if (key < prefix) {
        bstSearchPrefix(node->left, key, out);
    } else if (key > prefix) {
        bstSearchPrefix(node->right, key, out);
    } else {
        bstSearchPrefix(node->left, key, out);
        out.push_back(node->e);
        bstSearchPrefix(node->right, key, out);
    }
}

// In-order traversal
void bstInorder(BNode* node, vector<Evacuee*>& out) {
    if (!node) return;
    bstInorder(node->left, out);
    out.push_back(node->e);
    bstInorder(node->right, out);
}

Evacuee* findById(BNode* node, int id) {
    if (!node) return nullptr;
    if (node->e->id == id) return node->e;
    Evacuee* found = findById(node->left, id);
    return found ? found : findById(node->right, id);
}

// BST delete
BNode* bstRemove(BNode* node, Evacuee* e) {
    if (!node) return nullptr;
    int c = compareEvacuees(e, node->e);
    if (c < 0) node->left = bstRemove(node->left, e);
    else if (c > 0) node->right = bstRemove(node->right, e);
    else {
        if (!node->left) { BNode* r = node->right; delete node; return r; }    // 0 or 1 child
        if (!node->right) { BNode* l = node->left; delete node; return l; }
        // Two children: replace with the smallest person in the right subtree
        BNode* m = node->right;
        while (m->left) m = m->left;
        Evacuee* successor = m->e;
        node->e = successor;
        node->right = bstRemove(node->right, successor);   // remove the old successor node
    }
    return node;
}

// Height of the tree
int bstHeight(BNode* node) {
    if (!node) return 0;
    return 1 + max(bstHeight(node->left), bstHeight(node->right));
}

// ~-~-~-~-~-~-~-~-~-~
// SORTING ALGORITHMS
// ~-~-~-~-~-~-~-~-~-~

void insertionSortShelters(vector<Shelter*>& a, long& comparisons, long& moves) {
    for (int i = 1; i < (int)a.size(); i++) {
        Shelter* key = a[i];
        int j = i - 1;
        while (j >= 0) {
            comparisons++;
            if (remaining(a[j]) < remaining(key)) {
                a[j + 1] = a[j];
                moves++;
                j--;
            } else break;
        }
        a[j + 1] = key;
    }
}

// Selection sort
void selectionSortShelters(vector<Shelter*>& a, long& comparisons, long& moves) {
    for (int i = 0; i < (int)a.size() - 1; i++) {
        int best = i;
        for (int j = i + 1; j < (int)a.size(); j++) {
            comparisons++;
            if (remaining(a[j]) > remaining(a[best])) best = j;
        }
        if (best != i) { swap(a[i], a[best]); moves++; }
    }
}

// ~-~-~-~-~-~-~-~
// PLACEMENT LOGIC
// ~-~-~-~-~-~-~-~

string describe(const Evacuee* e) {
    if (e->shelterId == 0) return "not placed";
    Shelter* s = findShelter(e->shelterId);
    string where = s ? s->name : "unknown shelter";
    return (e->waiting ? "WAITING for " : "placed at ") + where;
}

void placeEvacuee(Evacuee* e, Shelter* s) {
    e->shelterId = s->id;
    if (remaining(s) > 0) {
        s->occupants.add(e);
        e->waiting = false;
        cout << "  -> " << e->name << " placed at " << s->name << ".\n";
    } else {
        e->waiting = true;
        if (e->priority) s->priorityQ.enqueue(e); else s->normalQ.enqueue(e);
        cout << "  -> " << s->name << " is FULL. " << e->name << " added to the "
             << (e->priority ? "PRIORITY" : "normal") << " waiting list.\n";
    }
}

void promoteWaiting(Shelter* s) {
    while (remaining(s) > 0 && (!s->priorityQ.empty() || !s->normalQ.empty())) {
        Evacuee* n = !s->priorityQ.empty() ? s->priorityQ.dequeue() : s->normalQ.dequeue();
        n->waiting = false;
        s->occupants.add(n);
        cout << "  -> Space opened: " << n->name << " (ID " << n->id << ") moved from the waiting list into "
             << s->name << ".\n";
    }
}

void detachEvacuee(Evacuee* e) {
    Shelter* s = findShelter(e->shelterId);
    if (!s) return;
    if (e->waiting) {
        if (e->priority) s->priorityQ.remove(e); else s->normalQ.remove(e);
    } else {
        s->occupants.remove(e);
    }
    e->shelterId = 0;
    e->waiting = false;
    promoteWaiting(s);
}

// ~-~-~-~-~-~
// JSON READER
// ~-~-~-~-~-~

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t");
    return s.substr(a, b - a + 1);
}

string sanitize(const string& s) {
    string out;
    for (char c : s)
        if (string("\"\\{}[]").find(c) == string::npos) out += c;
    return trim(out);
}

string getStr(const string& obj, const string& key) {
    size_t p = obj.find("\"" + key + "\"");
    if (p == string::npos) return "";
    p = obj.find(':', p);
    p = obj.find('"', p);
    size_t q = obj.find('"', p + 1);
    if (p == string::npos || q == string::npos) return "";
    return obj.substr(p + 1, q - p - 1);
}

int getInt(const string& obj, const string& key) {
    size_t p = obj.find("\"" + key + "\"");
    if (p == string::npos) return 0;
    p = obj.find(':', p) + 1;
    try { return stoi(obj.substr(p)); } catch (...) { return 0; }
}

bool getBool(const string& obj, const string& key) {
    size_t p = obj.find("\"" + key + "\"");
    if (p == string::npos) return false;
    p = obj.find(':', p) + 1;
    return obj.find("true", p) == obj.find_first_not_of(' ', p);
}

vector<string> objectsIn(const string& text, const string& key) {
    vector<string> res;
    size_t k = text.find("\"" + key + "\"");
    if (k == string::npos) return res;
    size_t lb = text.find('[', k);
    size_t rb = text.find(']', lb);
    if (lb == string::npos || rb == string::npos) return res;
    size_t pos = lb;
    while (true) {
        size_t o = text.find('{', pos);
        if (o == string::npos || o > rb) break;
        size_t c = text.find('}', o);
        if (c == string::npos) break;
        res.push_back(text.substr(o, c - o + 1));
        pos = c + 1;
    }
    return res;
}

void saveData() {
    ofstream out(DATA_FILE);
    if (!out) { cout << "  (warning: could not write " << DATA_FILE << ")\n"; return; }
    vector<Evacuee*> all;
    bstInorder(root, all);

    sort(all.begin(), all.end(), [](Evacuee* a, Evacuee* b) { return a->id < b->id; });

    out << "{\n  \"shelters\": [\n";
    for (Shelter* s = shelterHead; s; s = s->next) {
        out << "    {\"id\": " << s->id << ", \"name\": \"" << s->name << "\", \"parish\": \""
            << s->parish << "\", \"capacity\": " << s->capacity << "}" << (s->next ? "," : "") << "\n";
    }
    out << "  ],\n  \"evacuees\": [\n";
    for (size_t i = 0; i < all.size(); i++) {
        Evacuee* e = all[i];
        string status = e->shelterId == 0 ? "none" : (e->waiting ? "waiting" : "placed");
        out << "    {\"id\": " << e->id << ", \"name\": \"" << e->name << "\", \"age\": " << e->age
            << ", \"priority\": " << (e->priority ? "true" : "false")
            << ", \"shelterId\": " << e->shelterId << ", \"status\": \"" << status << "\"}"
            << (i + 1 < all.size() ? "," : "") << "\n";
    }
    out << "  ]\n}\n";
}

bool loadData() {
    ifstream in(DATA_FILE);
    if (!in) return false;
    stringstream ss;
    ss << in.rdbuf();
    string text = ss.str();

    for (const string& o : objectsIn(text, "shelters")) {
        int id = getInt(o, "id");
        addShelter(id, getStr(o, "name"), getStr(o, "parish"), getInt(o, "capacity"));
        nextShelterId = max(nextShelterId, id + 1);
    }

    struct Loaded { Evacuee* e; string status; };
    vector<Loaded> people;
    for (const string& o : objectsIn(text, "evacuees")) {
        Evacuee* e = new Evacuee();
        e->id = getInt(o, "id");
        e->name = getStr(o, "name");
        e->age = getInt(o, "age");
        e->priority = getBool(o, "priority");
        e->shelterId = getInt(o, "shelterId");
        people.push_back({e, getStr(o, "status")});
        nextEvacueeId = max(nextEvacueeId, e->id + 1);
    }

    sort(people.begin(), people.end(), [](const Loaded& a, const Loaded& b) { return a.e->id < b.e->id; });
    for (Loaded& p : people) {
        root = bstInsert(root, p.e);
        Shelter* s = findShelter(p.e->shelterId);
        if (s && p.status == "placed") {
            s->occupants.add(p.e);
        } else if (s && p.status == "waiting") {
            p.e->waiting = true;
            if (p.e->priority) s->priorityQ.enqueue(p.e); else s->normalQ.enqueue(p.e);
        } else {
            p.e->shelterId = 0;
        }
    }
    return true;
}

// ~-~-~-~-~-~-~
// INPUT HELPER
// ~-~-~-~-~-~-~
// Show a prompt and read one line. If input ends, save and exit cleanly.
string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) { saveData(); cout << "\n"; exit(0); }
    return line;
}

int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string line = readLine(prompt);
        try {
            size_t used = 0;
            int v = stoi(line, &used);
            if (used == line.size() && v >= lo && v <= hi) return v;
        } catch (...) {}
        cout << "  Please enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

// ~-~-~-~-~-~-~
// MENU ACTIONS
// ~-~-~-~-~-~-~

void showShelters() {
    if (!shelterHead) { cout << "  (no shelters registered yet)\n"; return; }
    for (Shelter* s = shelterHead; s; s = s->next) {
        cout << "  [" << s->id << "] " << s->name << " - " << s->parish << ": "
             << s->occupants.size() << "/" << s->capacity << " occupied, "
             << (s->priorityQ.size() + s->normalQ.size()) << " waiting\n";
    }
}

Shelter* chooseShelter(const string& prompt) {
    showShelters();
    int id = readInt(prompt, 1, 1000000);
    Shelter* s = findShelter(id);
    if (!s) cout << "  No shelter with ID " << id << ".\n";
    return s;
}

void actionAddShelter() {
    string name = sanitize(readLine("  Shelter name: "));
    string parish = sanitize(readLine("  Parish: "));
    if (name.empty()) { cout << "  Name cannot be empty.\n"; return; }
    int cap = readInt("  Capacity (1-5000): ", 1, 5000);
    addShelter(nextShelterId++, name, parish, cap);
    cout << "  Shelter added.\n";
    saveData();
}

void actionRegisterEvacuee() {
    if (!shelterHead) { cout << "  Add a shelter first.\n"; return; }
    string name = sanitize(readLine("  Evacuee full name: "));
    if (name.empty()) { cout << "  Name cannot be empty.\n"; return; }
    int age = readInt("  Age (0-120): ", 0, 120);
    int med = readInt("  Medical or disability need? (1 = yes, 0 = no): ", 0, 1);
    Shelter* s = chooseShelter("  Shelter ID to place them in: ");
    if (!s) return;
    Evacuee* e = new Evacuee();
    e->id = nextEvacueeId++;
    e->name = name;
    e->age = age;

    e->priority = (age >= 65 || age <= 12 || med == 1);
    root = bstInsert(root, e);
    cout << "  Registered " << e->name << " with ID " << e->id << (e->priority ? " (priority)" : "") << ".\n";
    placeEvacuee(e, s);
    saveData();
}

void actionSearch() {
    string key = toLower(sanitize(readLine("  Search by name (start of name is fine): ")));
    if (key.empty()) { cout << "  Enter at least one letter.\n"; return; }
    vector<Evacuee*> found;
    bstSearchPrefix(root, key, found);
    if (found.empty()) { cout << "  No evacuee found.\n"; return; }
    for (Evacuee* e : found)
        cout << "  ID " << e->id << ": " << e->name << ", age " << e->age
             << (e->priority ? " [priority]" : "") << " - " << describe(e) << "\n";
}

void actionDischarge() {
    int id = readInt("  Evacuee ID to discharge: ", 1, 1000000);
    Evacuee* e = findById(root, id);
    if (!e) { cout << "  No evacuee with ID " << id << ".\n"; return; }
    string name = e->name;
    detachEvacuee(e);
    root = bstRemove(root, e);
    delete e;
    cout << "  " << name << " has been discharged.\n";
    saveData();
}

void actionTransfer() {
    int id = readInt("  Evacuee ID to transfer: ", 1, 1000000);
    Evacuee* e = findById(root, id);
    if (!e) { cout << "  No evacuee with ID " << id << ".\n"; return; }
    Shelter* target = chooseShelter("  Move to shelter ID: ");
    if (!target) return;
    if (target->id == e->shelterId) { cout << "  They are already assigned to that shelter.\n"; return; }
    detachEvacuee(e);
    placeEvacuee(e, target);
    saveData();
}

void actionListAll() {
    vector<Evacuee*> all;
    bstInorder(root, all);
    if (all.empty()) { cout << "  (no evacuees registered)\n"; return; }
    for (Evacuee* e : all)
        cout << "  ID " << e->id << ": " << e->name << ", age " << e->age
             << (e->priority ? " [priority]" : "") << " - " << describe(e) << "\n";
    cout << "  Total: " << all.size() << "\n";
}

void actionWaiting() {
    bool any = false;
    for (Shelter* s = shelterHead; s; s = s->next) {
        if (s->priorityQ.empty() && s->normalQ.empty()) continue;
        any = true;
        cout << "  " << s->name << ":\n";
        s->priorityQ.print("PRIORITY");
        s->normalQ.print("normal  ");
    }
    if (!any) cout << "  No one is on a waiting list.\n";
}

void actionOccupants() {
    Shelter* s = chooseShelter("  Shelter ID to view: ");
    if (!s) return;
    cout << "  " << s->name << " (" << s->occupants.size() << "/" << s->capacity << "):\n";
    s->occupants.print();
}

void actionReport() {
    vector<Shelter*> base;
    for (Shelter* s = shelterHead; s; s = s->next) base.push_back(s);
    if (base.empty()) { cout << "  No shelters registered.\n"; return; }

    vector<Shelter*> a = base, b = base;
    long insComps = 0, insMoves = 0, selComps = 0, selMoves = 0;
    insertionSortShelters(a, insComps, insMoves);
    selectionSortShelters(b, selComps, selMoves);

    cout << "  Shelters by remaining space (most room first):\n";
    for (Shelter* s : a)
        cout << "    " << s->name << " (" << s->parish << "): " << remaining(s) << " spaces left, "
             << s->occupants.size() << "/" << s->capacity << "\n";
    cout << "\n  Sort comparison on " << base.size() << " shelters:\n";
    cout << "    Insertion sort: " << insComps << " comparisons, " << insMoves << " shifts\n";
    cout << "    Selection sort: " << selComps << " comparisons, " << selMoves << " swaps\n";
}

void benchmarkCase(const string& label, int n, bool alreadySorted) {
    vector<Shelter*> base;
    for (int i = 0; i < n; i++) {
        Shelter* s = new Shelter();
        s->capacity = alreadySorted ? (n - i) : (rand() % 5000 + 1);   // nobody inside, so remaining = capacity
        base.push_back(s);
    }
    vector<Shelter*> a = base, b = base;
    long insComps = 0, insMoves = 0, selComps = 0, selMoves = 0;
    auto t0 = chrono::steady_clock::now();
    insertionSortShelters(a, insComps, insMoves);
    auto t1 = chrono::steady_clock::now();
    selectionSortShelters(b, selComps, selMoves);
    auto t2 = chrono::steady_clock::now();
    long insUs = (long)chrono::duration_cast<chrono::microseconds>(t1 - t0).count();
    long selUs = (long)chrono::duration_cast<chrono::microseconds>(t2 - t1).count();
    cout << "  n = " << n << " (" << label << ")\n";
    cout << "    Insertion: " << insComps << " comparisons, " << insMoves << " shifts, " << insUs << " microseconds\n";
    cout << "    Selection: " << selComps << " comparisons, " << selMoves << " swaps,  " << selUs << " microseconds\n";
    for (Shelter* s : base) delete s;
}

void actionBenchmark() {
    srand(42);
    cout << "  Sort benchmark:\n";
    int sizes[3] = {100, 1000, 5000};
    for (int n : sizes) {
        benchmarkCase("random order", n, false);
        benchmarkCase("already sorted", n, true);
    }
}

void printBanner() {
    cout << "\n";
    UI::line('=', 68);
    cout << UI::TEAL << UI::BOLD
         << "  S H E L T E R - I N G\n"
         << "  HURRICANE SHELTER & EVACUEE COORDINATOR\n"
         << UI::RESET;
    cout << UI::MUTED << "  CIT234 | DATA STRUCTURES AND ALGORITHMS\n" << UI::RESET;
    UI::line('=', 68);
}

void printDashboard() {
    vector<Evacuee*> all;
    bstInorder(root, all);

    int totalCapacity = 0, occupied = 0, waiting = 0, priority = 0;
    int shelterCount = 0;
    for (Shelter* s = shelterHead; s; s = s->next) {
        shelterCount++;
        totalCapacity += s->capacity;
        occupied += s->occupants.size();
        waiting += s->priorityQ.size() + s->normalQ.size();
    }
    for (Evacuee* e : all) if (e->priority) priority++;

    UI::title("SYSTEM DASHBOARD");
    cout << "  " << UI::BOLD << "Shelters registered : " << UI::TEAL << shelterCount << UI::RESET << "\n";
    cout << "  " << UI::BOLD << "Registered evacuees : " << UI::TEAL << all.size() << UI::RESET << "\n";
    cout << "  " << UI::BOLD << "Currently sheltered  : " << UI::GREEN << occupied << UI::RESET << "\n";
    cout << "  " << UI::BOLD << "Waiting for placement: " << UI::YELLOW << waiting << UI::RESET << "\n";
    cout << "  " << UI::BOLD << "Priority evacuees    : " << UI::TEAL << priority << UI::RESET << "\n";
    cout << "  " << UI::BOLD << "Available capacity   : " << UI::GREEN
         << max(0, totalCapacity - occupied) << UI::RESET << " / " << totalCapacity << "\n";
    UI::line('-', 68);
    if (shelterCount == 0) {
        UI::warning("No shelters have been registered yet. Add a shelter to get started.");
    } else {
        cout << "  " << UI::BOLD << "SHELTER STATUS" << UI::RESET << "\n";
        cout << "  " << left << setw(22) << "Shelter" << setw(16) << "Parish"
             << right << setw(12) << "Occupied" << setw(10) << "Free" << setw(9) << "Waiting" << "\n";
        UI::line('-', 68);
        for (Shelter* s = shelterHead; s; s = s->next) {
            cout << "  " << left << setw(22) << s->name.substr(0, 21)
                 << setw(16) << s->parish.substr(0, 15)
                 << right << setw(7) << s->occupants.size() << "/" << setw(4) << s->capacity
                 << setw(10) << remaining(s)
                 << setw(9) << (s->priorityQ.size() + s->normalQ.size()) << "\n";
        }
    }
    UI::line('=', 68);
}

void actionTreeHeight() {
    vector<Evacuee*> all;
    bstInorder(root, all);
    cout << "  Evacuees in tree: " << all.size() << ", tree height: " << bstHeight(root) << "\n";
    cout << "  (a perfectly balanced tree would be about log2(n)+1 tall)\n";
}

void printMenu() {
    cout << "\n";
    UI::title("MAIN MENU");
    cout << UI::TEAL << UI::BOLD << "  SHELTER MANAGEMENT\n" << UI::RESET
         << "   1. Add a shelter\n"
         << "   8. View all shelters\n"
         << "   9. View shelter occupants\n\n"
         << UI::TEAL << UI::BOLD << "  EVACUEE MANAGEMENT\n" << UI::RESET
         << "   2. Register an evacuee\n"
         << "   3. Search evacuee by name\n"
         << "   4. Discharge an evacuee\n"
         << "   5. Transfer an evacuee\n"
         << "   6. List all evacuees (A-Z)\n\n"
         << UI::TEAL << UI::BOLD << "  WAITING LIST & REPORTS\n" << UI::RESET
         << "   7. View waiting lists\n"
         << "  10. Capacity report / sorting comparison\n"
         << "  11. Binary Search Tree analysis\n"
         << "  12. Sorting benchmark\n\n"
         << UI::MUTED << "   0. Save and exit\n" << UI::RESET;
    UI::line('-', 68);
}

int main() {
    printBanner();
    if (loadData()) UI::success("Loaded saved data from " + DATA_FILE + ".");
    else UI::warning("No saved data found. Starting with an empty system.");
    printDashboard();

    while (true) {
        printMenu();
        int choice = readInt("  Select an option (0-12): ", 0, 12);
        cout << "\n";
        switch (choice) {
            case 1: actionAddShelter(); break;
            case 2: actionRegisterEvacuee(); break;
            case 3: actionSearch(); break;
            case 4: actionDischarge(); break;
            case 5: actionTransfer(); break;
            case 6: actionListAll(); break;
            case 7: actionWaiting(); break;
            case 8: showShelters(); break;
            case 9: actionOccupants(); break;
            case 10: actionReport(); break;
            case 11: actionTreeHeight(); break;
            case 12: actionBenchmark(); break;
            case 0:
                saveData();
                UI::success("Data saved. Thank you for using Shelter-ing. Stay safe!");
                return 0;
        }
    }
}
