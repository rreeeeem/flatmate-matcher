#include "matcher.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        cout << "Usage: ./app <name> [group size 3-4]\n";
        return 0;
    }
    vector<User> users = loadUsers("data/users.txt");

    const User* me = nullptr;
    for (auto& u : users) if (u.name == argv[1]) me = &u;
    if (!me) { cout << "User not found\n"; return 0; }

        if (argc >= 3 && string(argv[2]) == "almost") {
        vector<Almost> as = findAlmost(users, *me);
        cout << "Almost matches for " << me->name << ":\n";
        if (as.empty()) cout << "None found.\n";
        for (int i = 0; i < (int)as.size(); i++) {
            cout << i + 1 << ". " << as[i].name << " - would score "
                 << as[i].scoreIfFixed << "% if adjusted\n";
            for (auto& b : as[i].blockers) cout << "     blocked by: " << b << "\n";
            for (auto& t : as[i].tips) cout << "     to fix: " << t << "\n";
        }
        return 0;
    }
    
    int size = argc >= 3 ? atoi(argv[2]) : 0;

    if (size >= 3 && size <= 4) {
        vector<Group> gs = findGroups(users, *me, size);
        cout << "Best groups of " << size << " for " << me->name << ":\n";
        if (gs.empty()) cout << "No compatible group of that size.\n";
        for (int i = 0; i < (int)gs.size(); i++) {
            cout << i + 1 << ". ";
            for (size_t k = 0; k < gs[i].members.size(); k++)
                cout << (k ? " + " : "") << gs[i].members[k];
            cout << " - weakest pair " << gs[i].score << "%, average "
                 << gs[i].average << "%\n";
            for (auto& r : gs[i].reasons) cout << "     - " << r << "\n";
        }
        return 0;
    }

    vector<Match> res = findMatches(users, *me);
    cout << "Top matches for " << me->name << ":\n";
    if (res.empty()) cout << "No compatible flatmates found.\n";
    for (int i = 0; i < (int)res.size() && i < 5; i++) {
        cout << i + 1 << ". " << res[i].name << " - " << res[i].score << "%\n";
        for (auto& r : res[i].reasons) cout << "     - " << r << "\n";
    }
}