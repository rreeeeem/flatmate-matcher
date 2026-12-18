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
        string name = req.get_param_value("name");
        const User* me = nullptr;
        for (auto& u : users) if (u.name == name) me = &u;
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
    svr.set_mount_point("/", "./frontend");
    cout << "Server running on port 8080\n";
    svr.listen("0.0.0.0", 8080);
}