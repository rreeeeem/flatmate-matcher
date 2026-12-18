#include <bits/stdc++.h>
using namespace std;

struct User {
    string name, area;
    int minB, maxB, sleep, clean;
    bool smoker, okSmoker, pets, okPets;
};

struct Match { string name; int score; vector<string> reasons; };

vector<User> loadUsers(const string& file) {
    vector<User> v; ifstream in(file); User u;
    while (in >> u.name >> u.area >> u.minB >> u.maxB >> u.sleep >> u.clean
              >> u.smoker >> u.okSmoker >> u.pets >> u.okPets) v.push_back(u);
    return v;
}

bool dealbreaker(const User& a, const User& b) {
    if (a.area != b.area) return true;
    if (max(a.minB, b.minB) > min(a.maxB, b.maxB)) return true;
    if ((b.smoker && !a.okSmoker) || (a.smoker && !b.okSmoker)) return true;
    if ((b.pets && !a.okPets) || (a.pets && !b.okPets)) return true;
    if (abs(a.clean - b.clean) > 3) return true;
    return false;
}

Match scoreMatch(const User& a, const User& b) {
    Match m; m.name = b.name; double s = 0;

    int overlap = min(a.maxB, b.maxB) - max(a.minB, b.minB);
    int narrow = min(a.maxB - a.minB, b.maxB - b.minB);
    double bp = narrow > 0 ? min(1.0, (double)overlap / narrow) : 1.0;
    s += 25 * bp;
    m.reasons.push_back("Budget overlap: " + to_string((int)(bp * 100)) + "%");

    int d = abs(a.sleep - b.sleep); d = min(d, 24 - d);
    s += 35 * max(0.0, 1.0 - d / 4.0);
    m.reasons.push_back("Sleep times " + to_string(d) + " hr apart");

    int cd = abs(a.clean - b.clean);
    s += 20 * (1.0 - cd / 4.0);
    m.reasons.push_back("Cleanliness differs by " + to_string(cd));

    if (a.smoker == b.smoker) { s += 10; m.reasons.push_back("Same smoking habit"); }
    if (a.pets == b.pets) { s += 10; m.reasons.push_back("Same pet situation"); }

    m.score = (int)round(s);
    return m;
}

int main(int argc, char** argv) {
    if (argc < 2) { cout << "Usage: ./app <name>\n"; return 0; }
    vector<User> users = loadUsers("data/users.txt");

    const User* me = nullptr;
    for (auto& u : users) if (u.name == argv[1]) me = &u;
    if (!me) { cout << "User not found\n"; return 0; }

    vector<Match> res;
    for (auto& u : users) {
        if (u.name == me->name || dealbreaker(*me, u)) continue;
        res.push_back(scoreMatch(*me, u));
    }
    sort(res.begin(), res.end(), [](auto& x, auto& y) { return x.score > y.score; });

    cout << "Top matches for " << me->name << ":\n";
    if (res.empty()) cout << "No compatible flatmates found.\n";
    for (int i = 0; i < (int)res.size() && i < 5; i++) {
        cout << i + 1 << ". " << res[i].name << " - " << res[i].score << "%\n";
        for (auto& r : res[i].reasons) cout << "     - " << r << "\n";
    }
}
