#pragma once
#include "matcher.h"
#include "third_party/picosha2.h"

struct Account {
    string username, salt, hash, emailHash;
    User profile;
};

inline string randomHex(int bytes) {
    static random_device rd;
    const char* hex = "0123456789abcdef";
    string out;
    for (int i = 0; i < bytes; i++) {
        unsigned v = rd() & 0xFF;
        out += hex[v >> 4];
        out += hex[v & 15];
    }
    return out;
}

inline string hashPassword(const string& salt, const string& password) {
    return picosha2::hash256_hex_string(salt + password);
}

// One-way hash of an email, only used to stop duplicate accounts
inline string hashEmail(const string& email) {
    return picosha2::hash256_hex_string("flatder-email:" + email);
}

// Letters, digits and underscore only, within a length range
inline bool validText(const string& s, size_t minLen, size_t maxLen) {
    if (s.size() < minLen || s.size() > maxLen) return false;
    for (char c : s)
        if (!isalnum((unsigned char)c) && c != '_') return false;
    return true;
}

inline vector<Account> loadAccounts(const string& file) {
    vector<Account> v;
    ifstream in(file);
    Account a;
    while (in >> a.username >> a.salt >> a.hash >> a.emailHash
              >> a.profile.area >> a.profile.minB >> a.profile.maxB
              >> a.profile.sleep >> a.profile.clean
              >> a.profile.smoker >> a.profile.okSmoker
              >> a.profile.pets >> a.profile.okPets) {
        a.profile.name = a.username;
        v.push_back(a);
    }
    return v;
}

inline void appendAccount(const string& file, const Account& a) {
    ofstream out(file, ios::app);
    out << a.username << " " << a.salt << " " << a.hash << " " << a.emailHash << " "
        << a.profile.area << " " << a.profile.minB << " " << a.profile.maxB << " "
        << a.profile.sleep << " " << a.profile.clean << " "
        << a.profile.smoker << " " << a.profile.okSmoker << " "
        << a.profile.pets << " " << a.profile.okPets << "\n";
}

// Login sessions: random token -> username (kept in memory)
inline map<string, string> sessions;
inline mutex sessionsMutex;