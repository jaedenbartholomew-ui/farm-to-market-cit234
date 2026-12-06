// CIT234 Final Project - Farm-to-Market Platform (buyer view)
// Buyers (shops, hotels, restaurants) browse produce loaded from produce.csv,
// search by name, filter by parish / category / price / quantity, and sort.
//
// Data structures / algorithms:
//   Array            - stores all Produce records
//   Binary search tree - indexes produce NAMES for fast searching
//   Selection sort   - sorts the results by price, quantity or parish
//
// Build:  g++ -std=c++11 main.cpp -o app
// Run:    ./app            (produce.csv must be in the same folder)

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
using namespace std;

const int MAX_PRODUCE = 1000;

struct Produce {
    int id;
    string name, category, farm, farmer, parish, unit;
    double price;
    int quantity;
};

// ---------- helpers ----------
string lower(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = tolower((unsigned char)s[i]);
    return s;
}
string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}
string cut(const string& s, size_t w) {           // fit text into a table column
    return s.size() <= w ? s : s.substr(0, w - 1) + ".";
}

// ---------- Binary search tree of produce names ----------
// One node per distinct name; it remembers every array index with that name.
struct Node {
    string key;                // lowercase name
    vector<int> items;         // indexes into the produce array
    Node *left, *right;
    Node(const string& k) : key(k), left(NULL), right(NULL) {}
};

Node* insertName(Node* root, const string& key, int index) {
    if (!root) { Node* n = new Node(key); n->items.push_back(index); return n; }
    if (key < root->key)      root->left  = insertName(root->left, key, index);
    else if (key > root->key) root->right = insertName(root->right, key, index);
    else                      root->items.push_back(index);
    return root;
}
// In-order walk (alphabetical) collecting every name containing the text.
void searchName(Node* root, const string& text, vector<int>& found) {
    if (!root) return;
    searchName(root->left, text, found);
    if (root->key.find(text) != string::npos)
        for (size_t i = 0; i < root->items.size(); i++) found.push_back(root->items[i]);
    searchName(root->right, text, found);
}

// ---------- Selection sort ----------
enum SortKey { BY_NAME, BY_PRICE, BY_QUANTITY, BY_PARISH };

bool before(const Produce& a, const Produce& b, SortKey k, bool asc) {
    int c = 0;
    if (k == BY_PRICE)         c = a.price < b.price ? -1 : (a.price > b.price ? 1 : 0);
    else if (k == BY_QUANTITY) c = a.quantity < b.quantity ? -1 : (a.quantity > b.quantity ? 1 : 0);
    else if (k == BY_PARISH)   c = a.parish.compare(b.parish);
    else                       c = lower(a.name).compare(lower(b.name));
    if (c == 0) c = lower(a.name).compare(lower(b.name));   // tie-break by name
    if (c == 0) c = a.price < b.price ? -1 : (a.price > b.price ? 1 : 0);
    return asc ? c < 0 : c > 0;
}
void selectionSort(Produce p[], int n, SortKey k, bool asc) {
    for (int i = 0; i < n - 1; i++) {
        int best = i;
        for (int j = i + 1; j < n; j++)
            if (before(p[j], p[best], k, asc)) best = j;
        if (best != i) swap(p[i], p[best]);
    }
}

// ---------- Data ----------
Produce products[MAX_PRODUCE];
int total = 0;
Node* nameTree = NULL;
vector<string> parishes, categories;

void addUnique(vector<string>& v, const string& s) {
    for (size_t i = 0; i < v.size(); i++) if (v[i] == s) return;
    v.push_back(s);
}

bool loadFile(const string& path) {
    ifstream in(path.c_str());
    if (!in) return false;
    string line;
    getline(in, line);                                    // skip header
    while (getline(in, line) && total < MAX_PRODUCE) {
        if (trim(line).empty()) continue;
        stringstream ss(line);
        string f[9];
        for (int i = 0; i < 9; i++) getline(ss, f[i], ',');
        Produce& p = products[total];
        p.id = atoi(f[0].c_str());   p.name = trim(f[1]);   p.category = trim(f[2]);
        p.farm = trim(f[3]);         p.farmer = trim(f[4]); p.parish = trim(f[5]);
        p.price = atof(f[6].c_str()); p.unit = trim(f[7]);  p.quantity = atoi(f[8].c_str());
        nameTree = insertName(nameTree, lower(p.name), total);
        addUnique(parishes, p.parish);
        addUnique(categories, p.category);
        total++;
    }
    return total > 0;
}

// ---------- Current view (filters + sort) ----------
struct View {
    string search, parish, category;
    double maxPrice;     // <0 means no limit
    int minQty;          // 0 means no limit
    SortKey key;
    bool asc;
    View() : maxPrice(-1), minQty(0), key(BY_NAME), asc(true) {}
    bool anyFilter() const {
        return !search.empty() || !parish.empty() || !category.empty() || maxPrice >= 0 || minQty > 0;
    }
};

int buildResults(const View& v, Produce out[]) {
    vector<int> candidates;
    if (!v.search.empty()) searchName(nameTree, lower(v.search), candidates);   // BST lookup
    else for (int i = 0; i < total; i++) candidates.push_back(i);

    int n = 0;
    for (size_t i = 0; i < candidates.size(); i++) {
        const Produce& p = products[candidates[i]];
        if (!v.parish.empty() && p.parish != v.parish) continue;
        if (!v.category.empty() && p.category != v.category) continue;
        if (v.maxPrice >= 0 && p.price > v.maxPrice) continue;
        if (p.quantity < v.minQty) continue;
        out[n++] = p;
    }
    selectionSort(out, n, v.key, v.asc);
    return n;
}

// ---------- Display ----------
const int PAGE = 12;
const string LINE(100, '-');

string sortLabel(const View& v) {
    string k = v.key == BY_PRICE ? "Price" : v.key == BY_QUANTITY ? "Quantity" :
               v.key == BY_PARISH ? "Parish" : "Name";
    return k + (v.asc ? " (low to high)" : " (high to low)");
}

void showScreen(const View& v, Produce r[], int n, int page, int pages) {
    cout << "\n\n" << string(100, '=') << "\n";
    cout << "  FARM-TO-MARKET GRENADA  |  Find fresh local produce\n";
    cout << string(100, '=') << "\n";
    cout << "  Filters : ";
    if (!v.anyFilter()) cout << "none (showing everything)";
    else {
        if (!v.search.empty())   cout << "Name has \"" << v.search << "\"   ";
        if (!v.parish.empty())   cout << "Parish: " << v.parish << "   ";
        if (!v.category.empty()) cout << "Type: " << v.category << "   ";
        if (v.maxPrice >= 0)     cout << "Price <= $" << fixed << setprecision(2) << v.maxPrice << "   ";
        if (v.minQty > 0)        cout << "Qty >= " << v.minQty << "   ";
    }
    cout << "\n  Sorted  : " << sortLabel(v) << "\n" << LINE << "\n";
    cout << left << setw(4) << " #" << setw(21) << "Produce" << setw(11) << "Type"
         << setw(13) << "Price" << setw(13) << "Available" << setw(18) << "Parish"
         << "Farm" << "\n" << LINE << "\n";

    if (n == 0) {
        cout << "\n  No produce matches your filters. Try [7] to clear them.\n\n";
    }
    int start = page * PAGE, end = min(n, start + PAGE);
    for (int i = start; i < end; i++) {
        ostringstream price, qty;
        price << "$" << fixed << setprecision(2) << r[i].price << "/" << r[i].unit;
        qty << r[i].quantity << " " << r[i].unit;
        cout << left << setw(4) << (i + 1) << setw(21) << cut(r[i].name, 20)
             << setw(11) << cut(r[i].category, 10) << setw(13) << price.str()
             << setw(13) << qty.str() << setw(18) << cut(r[i].parish, 17)
             << r[i].farm << "\n";
    }
    cout << LINE << "\n  " << n << " listing" << (n == 1 ? "" : "s") << " found";
    if (n > 0) cout << "  -  page " << page + 1 << " of " << pages;
    cout << "   (prices in EC$)\n" << LINE << "\n";
    cout << "  [1] Search by name      [2] Parish      [3] Type (fruit, vegetable...)\n";
    cout << "  [4] Max price          [5] Min quantity [6] Sort   [7] Clear filters\n";
    cout << "  [N] Next page  [P] Previous page        [0] Exit\n";
}

string ask(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) exit(0);
    return trim(s);
}

// Pick one item from a numbered list. Returns "" if cancelled / "any".
string pickFromList(const string& title, const vector<string>& items) {
    cout << "\n  " << title << "\n";
    for (size_t i = 0; i < items.size(); i++) cout << "    [" << i + 1 << "] " << items[i] << "\n";
    cout << "    [0] Show all\n";
    string s = ask("  Choose a number: ");
    int c = atoi(s.c_str());
    if (c >= 1 && c <= (int)items.size()) return items[c - 1];
    return "";
}

int main() {
    if (!loadFile("produce.csv")) {
        cout << "Could not read produce.csv. Place it in the same folder as the program.\n";
        return 1;
    }
    View v;
    static Produce results[MAX_PRODUCE];
    int page = 0;

    while (true) {
        int n = buildResults(v, results);
        int pages = n == 0 ? 1 : (n + PAGE - 1) / PAGE;
        if (page >= pages) page = pages - 1;
        showScreen(v, results, n, page, pages);

        string c = lower(ask("\n  What would you like to do? "));
        if (c == "0" || c == "q" || c == "exit") break;
        else if (c == "n") { if (page < pages - 1) page++; }
        else if (c == "p") { if (page > 0) page--; }
        else if (c == "1") { v.search = ask("  Type a produce name (e.g. tomato, ban): "); page = 0; }
        else if (c == "2") { v.parish = pickFromList("Choose a parish:", parishes); page = 0; }
        else if (c == "3") { v.category = pickFromList("Choose a type:", categories); page = 0; }
        else if (c == "4") {
            string s = ask("  Maximum price in EC$ (blank = no limit): ");
            v.maxPrice = s.empty() ? -1 : atof(s.c_str());
            if (v.maxPrice < 0 && !s.empty()) v.maxPrice = -1;
            page = 0;
        }
        else if (c == "5") {
            string s = ask("  Minimum quantity available (blank = no minimum): ");
            v.minQty = s.empty() ? 0 : max(0, atoi(s.c_str()));
            page = 0;
        }
        else if (c == "6") {
            cout << "\n  Sort by:\n    [1] Name   [2] Price   [3] Quantity   [4] Parish\n";
            string k = ask("  Choose: ");
            if (k == "1") v.key = BY_NAME;
            else if (k == "2") v.key = BY_PRICE;
            else if (k == "3") v.key = BY_QUANTITY;
            else if (k == "4") v.key = BY_PARISH;
            string d = ask("  [1] Low to high   [2] High to low: ");
            v.asc = (d != "2");
            page = 0;
        }
        else if (c == "7") { v = View(); page = 0; }
        else cout << "\n  Please type one of the numbers or letters shown in the menu.\n";
    }
    cout << "\n  Thank you for supporting local farmers!\n\n";
    return 0;
}
