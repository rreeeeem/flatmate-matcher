#include "accounts.h"
#include "third_party/httplib.h"

static map<string, set<string>> likes;
static map<string, set<string>> groupLikes;
static map<string, set<string>> almostLikes;

// Repeatable pseudo-random variation in [-10, 10] for simulated seed swipes
int seedVariation(const string& s) {
    int v = 0;
    for (char c : s) v += c;
    return (v % 21) - 10;
}
static mutex dataMutex;
static vector<User> seeds;
static vector<Account> accounts;
static const string ACCOUNTS_FILE = "data/accounts.txt";
static const string COOKIE = "flatder_session";

// Basic rate limiting: key -> (count, time of first attempt)
static map<string, pair<int, time_t>> attempts;

bool blocked(const string& key, int limit) {
    auto it = attempts.find(key);
    if (it == attempts.end()) return false;
    if (time(nullptr) - it->second.second > 600) { attempts.erase(it); return false; }
    return it->second.first >= limit;
}

void recordAttempt(const string& key) {
    auto& a = attempts[key];
    if (a.first == 0) a.second = time(nullptr);
    a.first++;
}

string jsonEscape(const string& s) {
    string out;
    for (char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out;
}

void sendJson(httplib::Response& res, int status, const string& body) {
    res.status = status;
    res.set_content(body, "application/json");
}

void sendError(httplib::Response& res, int status, const string& msg) {
    sendJson(res, status, "{\"error\":\"" + jsonEscape(msg) + "\"}");
}

vector<User> allProfiles() {
    vector<User> all = seeds;
    for (auto& a : accounts) all.push_back(a.profile);
    return all;
}

const User* findUser(const vector<User>& v, const string& name) {
    for (auto& u : v) if (u.name == name) return &u;
    return nullptr;
}

bool isSeed(const string& name) {
    for (auto& s : seeds) if (s.name == name) return true;
    return false;
}

// Seed users are fake, so their swipes are simulated from the score
bool likesBack(const User& target, const User& me) {
    int sc = scoreMatch(target, me).score;
    int variation = 0;
    for (char c : target.name + me.name) variation += c;
    variation = (variation % 21) - 10;
    return sc + variation >= 60;
}

string cookieToken(const httplib::Request& req) {
    string c = req.get_header_value("Cookie");
    size_t p = c.find(COOKIE + "=");
    if (p == string::npos) return "";
    p += COOKIE.size() + 1;
    size_t e = c.find(';', p);
    return c.substr(p, e == string::npos ? e : e - p);
}

string currentUser(const httplib::Request& req) {
    auto it = sessions.find(cookieToken(req));
    return it == sessions.end() ? "" : it->second;
}

void startSession(httplib::Response& res, const string& username) {
    string tok = randomHex(24);
    sessions[tok] = username;
    res.set_header("Set-Cookie", COOKIE + "=" + tok +
                    "; Path=/; HttpOnly; Secure; SameSite=Lax; Max-Age=604800");
}

bool getInt(const httplib::Request& req, const string& key, int lo, int hi, int& out) {
    try {
        string s = req.get_param_value(key);
        size_t pos;
        int v = stoi(s, &pos);
        if (pos != s.size() || v < lo || v > hi) return false;
        out = v;
        return true;
    } catch (...) { return false; }
}

string profileJson(const string& username, const User& p) {
    return "{\"username\":\"" + jsonEscape(username) + "\",\"area\":\"" + jsonEscape(p.area) +
           "\",\"minB\":" + to_string(p.minB) + ",\"maxB\":" + to_string(p.maxB) +
           ",\"sleep\":" + to_string(p.sleep) + ",\"clean\":" + to_string(p.clean) +
           ",\"smoker\":" + to_string((int)p.smoker) + ",\"okSmoker\":" + to_string((int)p.okSmoker) +
           ",\"pets\":" + to_string((int)p.pets) + ",\"okPets\":" + to_string((int)p.okPets) + "}";
}

int main() {
    seeds = loadUsers("data/users.txt");
    accounts = loadAccounts(ACCOUNTS_FILE);
    httplib::Server svr;
    svr.set_payload_max_length(10000);
    svr.set_default_headers({
        {"X-Content-Type-Options", "nosniff"},
        {"X-Frame-Options", "DENY"},
        {"Referrer-Policy", "no-referrer"},
        {"Content-Security-Policy",
         "default-src 'self'; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'"}
    });
    svr.Post("/signup", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        if (blocked("signup", 20))
        return sendError(res, 429, "Too many sign-ups right now. Try again later");
        Account a;
        a.username = req.get_param_value("username");
        string password = req.get_param_value("password");
        User& p = a.profile;
        p.name = a.username;
        p.area = req.get_param_value("area");
        int sm, oks, pe, okp;

        if (!validText(a.username, 3, 20))
            return sendError(res, 400, "Username must be 3-20 letters, digits or underscores");
        if (password.size() < 6 || password.size() > 64)
            return sendError(res, 400, "Password must be 6-64 characters");
        if (!validText(p.area, 2, 30))
            return sendError(res, 400, "Area must be letters, digits or underscores (no spaces)");
        if (!getInt(req, "minB", 0, 1000000, p.minB) || !getInt(req, "maxB", 0, 1000000, p.maxB) ||
            !getInt(req, "sleep", 0, 23, p.sleep) || !getInt(req, "clean", 1, 5, p.clean) ||
            !getInt(req, "smoker", 0, 1, sm) || !getInt(req, "okSmoker", 0, 1, oks) ||
            !getInt(req, "pets", 0, 1, pe) || !getInt(req, "okPets", 0, 1, okp))
            return sendError(res, 400, "Please fill in every field with valid values");
        if (p.minB > p.maxB)
            return sendError(res, 400, "Minimum budget cannot be above maximum budget");
        if (findUser(allProfiles(), a.username))
            return sendError(res, 409, "Username already taken");

        p.smoker = sm; p.okSmoker = oks; p.pets = pe; p.okPets = okp;
        a.salt = randomHex(16);
        a.hash = hashPassword(a.salt, password);
        accounts.push_back(a);
        appendAccount(ACCOUNTS_FILE, a);
        recordAttempt("signup");
        startSession(res, a.username);
        sendJson(res, 200, "{\"ok\":true}");
    });

    svr.Post("/login", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        string username = req.get_param_value("username");
        string password = req.get_param_value("password");
        string key = "login:" + username;
        if (blocked(key, 5))
            return sendError(res, 429, "Too many attempts. Try again in 10 minutes");
        for (auto& a : accounts) {
            if (a.username == username && a.hash == hashPassword(a.salt, password)) {
                attempts.erase(key);
                startSession(res, username);
                return sendJson(res, 200, "{\"ok\":true}");
            }
        }
        recordAttempt(key);
        sendError(res, 401, "Wrong username or password");
    });

    svr.Post("/logout", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        sessions.erase(cookieToken(req));
        res.set_header("Set-Cookie", COOKIE + "=; Path=/; HttpOnly; Secure; Max-Age=0");
        sendJson(res, 200, "{\"ok\":true}");
    });

    svr.Get("/me", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        string user = currentUser(req);
        if (user.empty()) return sendError(res, 401, "Not logged in");
        for (auto& a : accounts)
            if (a.username == user) return sendJson(res, 200, profileJson(a.username, a.profile));
        sendError(res, 401, "Not logged in");
    });

    svr.Get("/matches", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        string user = currentUser(req);
        if (user.empty()) return sendError(res, 401, "Not logged in");
        vector<User> all = allProfiles();
        const User* me = findUser(all, user);
        if (!me) return sendError(res, 401, "Not logged in");

        vector<Match> ms = findMatches(all, *me);
        string j = "{\"user\":\"" + jsonEscape(me->name) + "\",\"matches\":[";
        for (size_t i = 0; i < ms.size(); i++) {
            if (i) j += ",";
            j += "{\"name\":\"" + jsonEscape(ms[i].name) + "\",\"score\":" +
                 to_string(ms[i].score) + ",\"reasons\":[";
            for (size_t k = 0; k < ms[i].reasons.size(); k++) {
                if (k) j += ",";
                j += "\"" + jsonEscape(ms[i].reasons[k]) + "\"";
            }
            j += "]}";
        }
        j += "]}";
        sendJson(res, 200, j);
    });

    svr.Get("/groups", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        string user = currentUser(req);
        if (user.empty()) return sendError(res, 401, "Not logged in");
        int size;
        if (!getInt(req, "size", 3, 4, size))
            return sendError(res, 400, "Group size must be 3 or 4");
        vector<User> all = allProfiles();
        const User* me = findUser(all, user);
        if (!me) return sendError(res, 401, "Not logged in");

        vector<Group> gs = findGroups(all, *me, size);
        string j = "{\"size\":" + to_string(size) + ",\"groups\":[";
        for (size_t i = 0; i < gs.size(); i++) {
            if (i) j += ",";
            j += "{\"members\":[";
            for (size_t k = 0; k < gs[i].members.size(); k++) {
                if (k) j += ",";
                j += "\"" + jsonEscape(gs[i].members[k]) + "\"";
            }
            j += "],\"score\":" + to_string(gs[i].score) +
                 ",\"average\":" + to_string(gs[i].average) + ",\"reasons\":[";
            for (size_t k = 0; k < gs[i].reasons.size(); k++) {
                if (k) j += ",";
                j += "\"" + jsonEscape(gs[i].reasons[k]) + "\"";
            }
            j += "]}";
        }
        j += "]}";
        sendJson(res, 200, j);
    });
    
    svr.Get("/almost", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        string user = currentUser(req);
        if (user.empty()) return sendError(res, 401, "Not logged in");
        vector<User> all = allProfiles();
        const User* me = findUser(all, user);
        if (!me) return sendError(res, 401, "Not logged in");

        vector<Almost> as = findAlmost(all, *me);
        string j = "{\"almost\":[";
        for (size_t i = 0; i < as.size(); i++) {
            if (i) j += ",";
            j += "{\"name\":\"" + jsonEscape(as[i].name) + "\",\"scoreIfFixed\":" +
                 to_string(as[i].scoreIfFixed) + ",\"blockers\":[";
            for (size_t k = 0; k < as[i].blockers.size(); k++) {
                if (k) j += ",";
                j += "\"" + jsonEscape(as[i].blockers[k]) + "\"";
            }
            j += "],\"tips\":[";
            for (size_t k = 0; k < as[i].tips.size(); k++) {
                if (k) j += ",";
                j += "\"" + jsonEscape(as[i].tips[k]) + "\"";
            }
            j += "]}";
        }
        j += "]}";
        sendJson(res, 200, j);
    });

    svr.Post("/groupswipe", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        string user = currentUser(req);
        if (user.empty()) return sendError(res, 401, "Not logged in");
        vector<User> all = allProfiles();
        const User* me = findUser(all, user);
        if (!me) return sendError(res, 401, "Not logged in");

        vector<string> names;
        string cur;
        for (char c : req.get_param_value("members")) {
            if (c == ',') { names.push_back(cur); cur.clear(); }
            else cur += c;
        }
        names.push_back(cur);

        set<string> uniq(names.begin(), names.end());
        if (names.size() < 3 || names.size() > 4 || uniq.size() != names.size() ||
            !uniq.count(me->name))
            return sendError(res, 400, "Invalid group");

        vector<const User*> mem;
        for (auto& n : names) {
            const User* u = findUser(all, n);
            if (!u) return sendError(res, 404, "User not found");
            mem.push_back(u);
        }
        for (size_t i = 0; i < mem.size(); i++)
            for (size_t j = i + 1; j < mem.size(); j++)
                if (dealbreaker(*mem[i], *mem[j])) return sendError(res, 400, "Invalid group");

        vector<string> sorted(names);
        sort(sorted.begin(), sorted.end());
        string key;
        for (auto& n : sorted) key += n + ",";

        bool matched = false;
        if (req.get_param_value("dir") == "right") {
            groupLikes[key].insert(me->name);
            int gscore = buildGroup(mem).score;
            matched = true;
            for (auto* u : mem) {
                if (u->name == me->name) continue;
                bool joined = groupLikes[key].count(u->name) > 0;
                if (!joined && isSeed(u->name))
                    joined = gscore + seedVariation(u->name + key) >= 60;
                if (!joined) { matched = false; break; }
            }
        }
        sendJson(res, 200, string("{\"match\":") + (matched ? "true" : "false") + "}");
    });

    svr.Post("/almostswipe", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        string user = currentUser(req);
        if (user.empty()) return sendError(res, 401, "Not logged in");
        vector<User> all = allProfiles();
        const User* me = findUser(all, user);
        if (!me) return sendError(res, 401, "Not logged in");

        string target = req.get_param_value("target");
        vector<Almost> as = findAlmost(all, *me, 1000);
        const Almost* hit = nullptr;
        for (auto& a : as) if (a.name == target) hit = &a;
        if (!hit) return sendError(res, 404, "Not an almost match");

        bool matched = false;
        if (req.get_param_value("dir") == "right") {
            almostLikes[me->name].insert(target);
            matched = almostLikes[target].count(me->name) > 0 ||
                      (isSeed(target) &&
                       hit->scoreIfFixed + seedVariation(target + me->name) >= 60);
        }
        sendJson(res, 200, string("{\"match\":") + (matched ? "true" : "false") + "}");
    });

    svr.Post("/swipe", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        string user = currentUser(req);
        if (user.empty()) return sendError(res, 401, "Not logged in");
        vector<User> all = allProfiles();
        const User* me = findUser(all, user);
        const User* target = findUser(all, req.get_param_value("target"));
        if (!me || !target || target->name == me->name)
            return sendError(res, 404, "User not found");

        bool matched = false;
        if (req.get_param_value("dir") == "right" && !dealbreaker(*me, *target)) {
            likes[me->name].insert(target->name);
            matched = likes[target->name].count(me->name) ||
                      (isSeed(target->name) && likesBack(*target, *me));
        }
        sendJson(res, 200, string("{\"match\":") + (matched ? "true" : "false") + "}");
    });

    svr.set_mount_point("/", "./frontend");

    const char* portEnv = getenv("PORT");
    int port = portEnv ? atoi(portEnv) : 8080;
    cout << "Server running on port " << port << "\n";
    svr.listen("0.0.0.0", port);
}