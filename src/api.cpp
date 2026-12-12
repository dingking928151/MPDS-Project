#include "web.hpp"
#include <algorithm>
#include <set>

namespace mpds {
string quote(const string& value) {
    string out = "\"";
    for (unsigned char ch : value) {
        if (ch == '"' || ch == '\\') out += '\\';
        if (ch == '\n') out += "\\n";
        else if (ch == '\t') out += "\\t";
        else if (ch == '\r') out += "\\r";
        else if (ch >= 32) out += char(ch);
    }
    return out + '"';
}

namespace {
using std::to_string;
string get(const Params& p, const string& key) {
    auto it = p.find(key);
    return it == p.end() ? "" : it->second;
}

template<class Range, class F>
string array(const Range& rows, F encode) {
    string result = "[";
    for (const auto& item : rows) {
        if (result.size() > 1) result += ',';
        result += encode(item);
    }
    return result + "]";
}

string entry(const Entry& e) {
    return "{\"id\":" + to_string(e.id) + ",\"date\":" + quote(e.date) +
           ",\"type\":" + quote(e.type) + ",\"category\":" + quote(e.category) +
           ",\"amount\":" + to_string(e.amount) + ",\"note\":" + quote(e.note) +
           ",\"auto\":" + (e.occurrence.empty() ? "false" : "true") + "}";
}

string rule(const Rule& r) {
    return "{\"id\":" + to_string(r.id) + ",\"day\":" + to_string(r.day) +
           ",\"type\":" + quote(r.type) + ",\"category\":" + quote(r.category) +
           ",\"amount\":" + to_string(r.amount) + ",\"note\":" + quote(r.note) +
           ",\"active\":" + (r.active ? "true" : "false") + "}";
}

string group(const Group& g) {
    return "{\"category\":" + quote(g.category) + ",\"spent\":" + to_string(g.spent) +
           ",\"cap\":" + to_string(g.cap) + ",\"level\":" + quote(level(g)) + "}";
}

string feedback(const Notice& n, const string& token = "") {
    return "{\"message\":" + quote(n.message) + ",\"alerts\":" + array(n.alerts, quote) +
           ",\"token\":" + quote(token) + "}";
}

string total(const MonthTotal& t) {
    return "{\"month\":" + quote(t.month) + ",\"income\":" + to_string(t.income)
           + ",\"expense\":" + to_string(t.expense) + "}";
}

string view(const Ledger& ledger, const string& month) {
    auto r = ledger.report(month);
    auto rows = ledger.query({month + "-01", month + "-" + to_string(daysIn(month)), "", ""});
    std::set<string> categories;
    for (const auto& e : ledger.query()) categories.insert(e.category);
    for (const auto& g : r.groups) categories.insert(g.category);
    for (const auto& rule : ledger.recurring()) categories.insert(rule.category);
    vector<Money> daily(daysIn(month), 0);
    for (const auto& e : rows) if (e.type == "expense") daily[std::stoi(e.date.substr(8)) - 1] += e.amount;
    if (rows.size() > 6) rows.resize(6);
    return "{\"user\":" + quote(ledger.owner()) + ",\"today\":" + quote(today()) +
           ",\"income\":" + to_string(r.income) + ",\"expense\":" + to_string(r.expense) +
           ",\"rate\":" + quote(rate(r)) + ",\"groups\":" + array(r.groups, group) +
           ",\"top\":" + array(r.top, entry) + ",\"recent\":" + array(rows, entry) +
           ",\"categories\":" + array(categories, quote) + ",\"rules\":" + array(ledger.recurring(), rule) +
           ",\"daily\":" + array(daily, [](Money m) { return to_string(m); }) +
           ",\"history\":" + array(ledger.history(month), total) +
           ",\"ascii\":" + quote(chart(r)) + "}";
}
} // namespace

Response Api::call(const Params& p, const string& token) {
    auto now = Clock::now();
    for (auto it = sessions.begin(); it != sessions.end();) {
        if (now - it->second.touched > std::chrono::minutes(30)) it = sessions.erase(it);
        else ++it;
    }
    const auto op = get(p, "op");
    if (op == "login" || op == "register") {
        Ledger ledger(store);
        auto name = get(p, "name"), password = get(p, "password");
        if (op == "register") ledger.signup(name, password);
        auto result = ledger.login(name, password);
        string key = randomHex(32);
        sessions.emplace(key, Session{std::move(ledger), now});
        return {feedback(result, key)};
    }
    auto session = sessions.find(token);
    if (session == sessions.end()) return {"{\"error\":\"Please sign in again.\"}", "application/json", 401};
    session->second.touched = now;
    auto& ledger = session->second.ledger;
    auto month = get(p, "month"), category = trim(get(p, "category"));
    auto type = get(p, "type"), note = trim(get(p, "note"));
    auto id = [&]{ return number(get(p, "id"), 1, 999999999); };
    auto amount = [&]{ return money(get(p, "amount")); };
    if (op == "logout") sessions.erase(session);
    else if (op == "view") return {view(ledger, month)};
    else if (op == "query" || op == "export") {
        auto rows = ledger.query({get(p,"from"), get(p,"to"), category, type, get(p,"sort"), trim(get(p,"keyword"))});
        if (op == "export") return {exportCsv(rows), "text/csv; charset=utf-8"};
        return {"{\"rows\":" + array(rows, entry) + "}"};
    } else if (op == "add" || op == "edit") {
        return {feedback(ledger.put(op == "add" ? 0 : id(), get(p,"date"), type, category, amount(), note))};
    } else if (op == "delete") ledger.erase(id());
    else if (op == "restore") return {feedback(ledger.restore(id()))};
    else if (op == "trash") return {"{\"rows\":" + array(ledger.trash(), entry) + "}"};
    else if (op == "copy") return {feedback(ledger.copyBudgets(month))};
    else if (op == "budget") return {feedback(ledger.budget(month, category, amount()))};
    else if (op == "removeBudget") ledger.removeBudget(month, category);
    else if (op == "rule") ledger.addRule(number(get(p,"day"), 1, 31), type, category, amount(), note);
    else if (op == "toggle") ledger.toggle(id());
    else throw Error("Unknown operation.");
    return {feedback({"Saved.", {}})};
}
} // namespace mpds
