#include "matcher.h"
#include "third_party/httplib.h"

string jsonEscape(const string& s) {
    string out;
    for (char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out;
}

// Swipes recorded so far: likes[a] = set of people a swiped right on
static map<string, set<string>> likes;
static mutex likesMutex;

// Simulated: does `target` swipe right on `me`? Compatible people usually do.
// The small name-based variation is deterministic, so results are repeatable.
bool likesBack(const User& target, const User& me) {
    int sc = scoreMatch(target, me).score;
    int variation = 0;
    for (char c : target.name + me.name) variation += c;
    variation = (variation % 21) - 10;
    return sc + variation >= 60;
}

const User* findUser(const vector<User>& users, const string& name) {
    for (auto& u : users) if (u.name == name) return &u;
    return nullptr;
}

int main() {
    vector<User> users = loadUsers("data/users.txt");
    httplib::Server svr;

    // GET /users -> list of all user names
    svr.Get("/users", [&](const httplib::Request&, httplib::Response& res) {
        string j = "[";
        for (size_t i = 0; i < users.size(); i++) {
            if (i) j += ",";
            j += "\"" + jsonEscape(users[i].name) + "\"";
        }
        j += "]";
        res.set_content(j, "application/json");
    });

    // GET /matches?name=Aarav -> ranked matches with reasons
    svr.Get("/matches", [&](const httplib::Request& req, httplib::Response& res) {
        if (!req.has_param("name")) {
            res.status = 400;
            res.set_content("{\"error\":\"missing name\"}", "application/json");
            return;
        }
        const User* me = findUser(users, req.get_param_value("name"));
        if (!me) {
            res.status = 404;
            res.set_content("{\"error\":\"user not found\"}", "application/json");
            return;
        }

        vector<Match> ms = findMatches(users, *me);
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
        res.set_content(j, "application/json");
    });

    // GET /swipe?user=Aarav&target=Riya&dir=right -> {"match":true/false}
    svr.Get("/swipe", [&](const httplib::Request& req, httplib::Response& res) {
        if (!req.has_param("user") || !req.has_param("target") || !req.has_param("dir")) {
            res.status = 400;
            res.set_content("{\"error\":\"missing parameter\"}", "application/json");
            return;
        }
        const User* me = findUser(users, req.get_param_value("user"));
        const User* target = findUser(users, req.get_param_value("target"));
        if (!me || !target) {
            res.status = 404;
            res.set_content("{\"error\":\"user not found\"}", "application/json");
            return;
        }

        bool matched = false;
        if (req.get_param_value("dir") == "right") {
            lock_guard<mutex> lock(likesMutex);
            likes[me->name].insert(target->name);
            matched = likes[target->name].count(me->name) || likesBack(*target, *me);
        }
        res.set_content(string("{\"match\":") + (matched ? "true" : "false") + "}",
                        "application/json");
    });

    svr.set_mount_point("/", "./frontend");

    cout << "Server running on port 8080\n";
    svr.listen("0.0.0.0", 8080);
}