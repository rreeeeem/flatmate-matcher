#include "matcher.h"

int main(int argc, char** argv) {
    if (argc < 2) { cout << "Usage: ./app <name>\n"; return 0; }
    vector<User> users = loadUsers("data/users.txt");

    const User* me = nullptr;
    for (auto& u : users) if (u.name == argv[1]) me = &u;
    if (!me) { cout << "User not found\n"; return 0; }

    vector<Match> res = findMatches(users, *me);

    cout << "Top matches for " << me->name << ":\n";
    if (res.empty()) cout << "No compatible flatmates found.\n";
    for (int i = 0; i < (int)res.size() && i < 5; i++) {
        cout << i + 1 << ". " << res[i].name << " - " << res[i].score << "%\n";
        for (auto& r : res[i].reasons) cout << "     - " << r << "\n";
    }
}