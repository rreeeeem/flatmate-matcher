#pragma once
#include <bits/stdc++.h>
using namespace std;

struct User {
    string name, area;
    int minB, maxB, sleep, clean;
    bool smoker, okSmoker, pets, okPets;
};

struct Match { string name; int score; vector<string> reasons; };

inline vector<User> loadUsers(const string& file) {
    vector<User> v; ifstream in(file); User u;
    while (in >> u.name >> u.area >> u.minB >> u.maxB >> u.sleep >> u.clean
              >> u.smoker >> u.okSmoker >> u.pets >> u.okPets) v.push_back(u);
    return v;
}

inline bool dealbreaker(const User& a, const User& b) {
    if (a.area != b.area) return true;
    if (max(a.minB, b.minB) > min(a.maxB, b.maxB)) return true;
    if ((b.smoker && !a.okSmoker) || (a.smoker && !b.okSmoker)) return true;
    if ((b.pets && !a.okPets) || (a.pets && !b.okPets)) return true;
    if (abs(a.clean - b.clean) > 3) return true;
    return false;
}

inline Match scoreMatch(const User& a, const User& b) {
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

inline vector<Match> findMatches(const vector<User>& users, const User& me) {
    vector<Match> res;
    for (auto& u : users) {
        if (u.name == me.name || dealbreaker(me, u)) continue;
        res.push_back(scoreMatch(me, u));
    }
    sort(res.begin(), res.end(), [](auto& x, auto& y) { return x.score > y.score; });
    return res;
}
struct Group {
    vector<string> members;   // includes the user themself
    int score = 0;            // weakest pair
    int average = 0;          // average over all pairs
    string weakA, weakB;
    vector<string> reasons;
};

inline Group buildGroup(const vector<const User*>& mem) {
    Group g;
    int n = mem.size(), sum = 0, cnt = 0, mn = 101, maxSleepGap = 0;
    for (auto* u : mem) g.members.push_back(u->name);

    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++) {
            int s = scoreMatch(*mem[i], *mem[j]).score;
            sum += s; cnt++;
            if (s < mn) { mn = s; g.weakA = mem[i]->name; g.weakB = mem[j]->name; }
            int d = abs(mem[i]->sleep - mem[j]->sleep);
            maxSleepGap = max(maxSleepGap, min(d, 24 - d));
        }
    g.score = mn;
    g.average = (int)round((double)sum / cnt);

    int lo = 0, hi = INT_MAX, cmin = 5, cmax = 1;
    int smokers = 0, petOwners = 0;
    for (auto* u : mem) {
        lo = max(lo, u->minB); hi = min(hi, u->maxB);
        cmin = min(cmin, u->clean); cmax = max(cmax, u->clean);
        smokers += u->smoker; petOwners += u->pets;
    }

    g.reasons.push_back("Weakest pair: " + g.weakA + " and " + g.weakB +
                        " (" + to_string(g.score) + "%)");
    g.reasons.push_back("Shared budget: Rs. " + to_string(lo) + " to " + to_string(hi));
    g.reasons.push_back("Bedtimes within " + to_string(maxSleepGap) + " hr of each other");
    g.reasons.push_back("Cleanliness ranges from " + to_string(cmin) + " to " + to_string(cmax));
    if (smokers == 0) g.reasons.push_back("Nobody smokes");
    else g.reasons.push_back(to_string(smokers) + " smoker(s), and everyone is fine with it");
    if (petOwners == 0) g.reasons.push_back("No pets");
    else g.reasons.push_back(to_string(petOwners) + " pet owner(s), and everyone is fine with it");
    return g;
}

// Best groups of `size` people (including `me`), best first
inline vector<Group> findGroups(const vector<User>& users, const User& me,
                                int size, int topK = 5) {
    vector<Match> ms = findMatches(users, me);
    if ((int)ms.size() > 25) ms.resize(25);

    vector<const User*> cand;
    for (auto& m : ms)
        for (auto& u : users)
            if (u.name == m.name) { cand.push_back(&u); break; }

    int m = cand.size();
    int need = size - 1;
    if (need < 1 || m < need) return {};

    // Pairwise scores between candidates; -1 means a dealbreaker
    vector<vector<int>> pairScore(m, vector<int>(m, -1));
    for (int i = 0; i < m; i++)
        for (int j = i + 1; j < m; j++)
            if (!dealbreaker(*cand[i], *cand[j]))
                pairScore[i][j] = pairScore[j][i] = scoreMatch(*cand[i], *cand[j]).score;

    vector<int> withMe(m);
    for (int i = 0; i < m; i++) withMe[i] = ms[i].score;

    vector<Group> best;
    vector<int> chosen;

    function<void(int, int)> go = [&](int start, int curMin) {
        if ((int)chosen.size() == need) {
            vector<const User*> mem = { &me };
            for (int i : chosen) mem.push_back(cand[i]);
            best.push_back(buildGroup(mem));
            sort(best.begin(), best.end(), [](const Group& x, const Group& y) {
                if (x.score != y.score) return x.score > y.score;
                return x.average > y.average;
            });
            if ((int)best.size() > topK) best.resize(topK);
            return;
        }
        for (int i = start; i < m; i++) {
            int mn = min(curMin, withMe[i]);
            bool ok = true;
            for (int j : chosen) {
                if (pairScore[j][i] < 0) { ok = false; break; }
                mn = min(mn, pairScore[j][i]);
            }
            if (!ok) continue;
            // The weakest pair can only get weaker, so prune hopeless branches
            if ((int)best.size() == topK && mn < best.back().score) continue;
            chosen.push_back(i);
            go(i + 1, mn);
            chosen.pop_back();
        }
    };
    go(0, 100);
    return best;
}

struct Almost {
    string name;
    int scoreIfFixed = 0;
    vector<string> blockers;
    vector<string> tips;
};

// People who were filtered out, but only because of negotiable preferences.
// For each one: what blocked it, the smallest change that fixes it,
// and the score you would get after that change.
inline vector<Almost> findAlmost(const vector<User>& users, const User& me, int topK = 5) {
    vector<Almost> out;
    for (auto& u : users) {
        if (u.name == me.name || !dealbreaker(me, u)) continue;

        // Area, smoking and pets are not things to "adjust", so skip those people
        if (u.area != me.area) continue;
        if ((u.smoker && !me.okSmoker) || (me.smoker && !u.okSmoker)) continue;
        if ((u.pets && !me.okPets) || (me.pets && !u.okPets)) continue;

        Almost a;
        a.name = u.name;
        User fixed = me;   // a copy of your profile with the change applied

        if (max(me.minB, u.minB) > min(me.maxB, u.maxB)) {
            if (me.maxB < u.minB) {
                int gap = u.minB - me.maxB;
                a.blockers.push_back("No budget overlap: your maximum is Rs. " + to_string(me.maxB) +
                                     ", their minimum is Rs. " + to_string(u.minB));
                a.tips.push_back("Raise your maximum budget by Rs. " + to_string(gap) +
                                 " (to Rs. " + to_string(u.minB) + ")");
                fixed.maxB = u.minB;
            } else {
                int gap = me.minB - u.maxB;
                a.blockers.push_back("No budget overlap: your minimum is Rs. " + to_string(me.minB) +
                                     ", their maximum is Rs. " + to_string(u.maxB));
                a.tips.push_back("Lower your minimum budget by Rs. " + to_string(gap) +
                                 " (to Rs. " + to_string(u.maxB) + ")");
                fixed.minB = u.maxB;
            }
        }

        if (abs(me.clean - u.clean) > 3) {
            a.blockers.push_back("Cleanliness differs by " + to_string(abs(me.clean - u.clean)) +
                                 " (flatmates more than 3 apart are filtered out)");
            a.tips.push_back("If you can be flexible by 1 point on cleanliness, this becomes possible");
            fixed.clean += (u.clean > me.clean) ? 1 : -1;
        }

        if (dealbreaker(fixed, u)) continue;
        a.scoreIfFixed = scoreMatch(fixed, u).score;
        if (a.scoreIfFixed < 40) continue;
        out.push_back(a);
    }
    sort(out.begin(), out.end(), [](const Almost& x, const Almost& y) {
        return x.scoreIfFixed > y.scoreIfFixed;
    });
    if ((int)out.size() > topK) out.resize(topK);
    return out;
}