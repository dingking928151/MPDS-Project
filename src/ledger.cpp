#include "ledger.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <tuple>

namespace mpds {
namespace {
template<class T>
int nextId(const vector<T>& rows) {
    int highest = 0;
    for (const auto& r : rows) highest = std::max(highest, r.id);
    if (highest >= 999999999) throw Error("Record IDs exhausted.");
    return highest + 1;
}
void checkAmount(Money n) {
    if (n < 1 || n > 9999999999LL) throw Error("Amount outside 0.01 to 99999999.99.");
}
} // namespace

void Ledger::requireLogin() const {
    if (user.empty()) throw Error("Sign in first.");
}

void Ledger::signup(const string& name, const string& password) {
    checkName(name);
    if (password.size() < 8 || password.size() > 128)
        throw Error("Use a password of 8-128 UTF-8 bytes.");
    field(password, 128);
    for (const auto& u : db.users)
        if (u.name == name) throw Error("Username already taken.");
    string salt = randomHex(16);
    auto next = db.users;
    next.push_back({name, salt, derive(password, salt)});
    commit(db.users, next);
}

Notice Ledger::login(const string& name, const string& password, const string& now) {
    logout();
    checkDate(now);
    checkName(name);
    field(password, 128);
    for (const auto& u : db.users) {
        if (u.name == name && matches(u.hash, derive(password, u.salt))) {
            user = name;
            try {
                string month = now.substr(0, 7);
                int count = post(month);
                return notice("Signed in. Recurring entries posted: " + std::to_string(count), month);
            } catch (...) {
                logout();
                throw;
            }
        }
    }
    throw Error("Incorrect username or password.");
}

int Ledger::post(const string& month) {
    // Occurrence identity survives moving or deleting a previously posted entry.
    std::set<string> posted;
    for (const auto& e : db.entries)
        if (e.owner == user && !e.occurrence.empty()) posted.insert(e.occurrence);
    auto next = db.entries;
    int count = 0, key = 0;
    for (const auto& r : db.rules) {
        if (r.owner != user || !r.active) continue;
        string tag = std::to_string(r.id) + ":" + month;
        if (posted.count(tag)) continue;
        if (count == 0) key = nextId(next);
        if (key > 999999999) throw Error("Record IDs exhausted.");
        int day = std::min(r.day, daysIn(month));
        string date = month + "-" + std::to_string(100 + day).substr(1);
        next.push_back({key++, user, date, r.type, r.category, r.amount, r.note, tag});
        ++count;
    }
    if (count) commit(db.entries, next);
    return count;
}

Notice Ledger::notice(string message, const string& month, const string& category) const {
    Notice n{std::move(message), {}};
    for (const auto& g : report(month).groups) {
        if (!category.empty() && category != g.category) continue;
        auto status = level(g);
        if (status == "limit" || status == "watch")
            n.alerts.push_back(g.category + (status == "limit" ? " >= 100% " : " >= 80% ") +
                               "(" + decimal(g.spent) + " / " + decimal(g.cap) + ")");
    }
    return n;
}

Notice Ledger::put(int id, string date, string type, string category, Money amount, string note) {
    requireLogin();
    checkDate(date);
    checkType(type);
    checkAmount(amount);
    Entry entry{id, user, date, type, field(category, 48), amount, field(note, 240, true), ""};
    auto next = db.entries;
    if (!id) {
        entry.id = nextId(next);
        next.push_back(entry);
    } else {
        auto pos = std::find_if(next.begin(), next.end(), [&](const Entry& e) {
            return !e.deleted && e.id == id && e.owner == user;
        });
        if (pos == next.end()) throw Error("Entry not found.");
        entry.occurrence = pos->occurrence;
        *pos = entry;
    }
    commit(db.entries, next);
    string message = (id ? "Updated #" : "Added #") + std::to_string(entry.id);
    if (type == "income") return {message, {}};
    return notice(message, date.substr(0, 7), category);
}

void Ledger::erase(int id) {
    requireLogin();
    auto next = db.entries;
    for (auto it = next.begin(); it != next.end(); ++it) {
        if (it->id == id && it->owner == user && !it->deleted) {
            if (it->occurrence.empty()) next.erase(it);
            else it->deleted = true;
            commit(db.entries, next);
            return;
        }
    }
    throw Error("Entry not found.");
}

Notice Ledger::budget(string month, string category, Money cap) {
    requireLogin();
    checkMonth(month);
    field(category, 48);
    checkAmount(cap);
    auto next = db.budgets;
    auto it = std::find_if(next.begin(), next.end(), [&](const Budget& b) {
        return b.owner == user && b.month == month && b.category == category;
    });
    if (it == next.end()) next.push_back({user, month, category, cap});
    else it->cap = cap;
    commit(db.budgets, next);
    return notice("Budget saved.", month, category);
}

void Ledger::removeBudget(const string& month, const string& category) {
    requireLogin();
    checkMonth(month);
    field(category, 48);
    auto next = db.budgets;
    for (auto it = next.begin(); it != next.end(); ++it) {
        if (it->owner == user && it->month == month && it->category == category) {
            next.erase(it);
            commit(db.budgets, next);
            return;
        }
    }
    throw Error("Budget not found.");
}

void Ledger::addRule(int day, string type, string category, Money amount, string note) {
    requireLogin();
    if (day < 1 || day > 31) throw Error("Choose a day from 1 to 31.");
    checkType(type);
    checkAmount(amount);
    auto next = db.rules;
    next.push_back({nextId(next), user, day, type, field(category, 48), amount, field(note, 240, true), true});
    commit(db.rules, next);
}

void Ledger::toggle(int id) {
    requireLogin();
    auto next = db.rules;
    for (auto& r : next) {
        if (r.owner == user && r.id == id) {
            r.active = !r.active;
            commit(db.rules, next);
            return;
        }
    }
    throw Error("Rule not found.");
}

vector<Rule> Ledger::recurring() const {
    requireLogin();
    vector<Rule> rows;
    for (const auto& r : db.rules) if (r.owner == user) rows.push_back(r);
    return rows;
}

vector<Entry> Ledger::query(const Filter& f) const {
    requireLogin();
    if (!f.from.empty()) checkDate(f.from);
    if (!f.to.empty()) checkDate(f.to);
    if (!f.from.empty() && !f.to.empty() && f.from > f.to) throw Error("End date precedes start date.");
    if (!f.type.empty()) checkType(f.type);
    field(f.category, 48, true);
    if (f.sort != "date-asc" && f.sort != "date-desc" && f.sort != "amount-asc" && f.sort != "amount-desc")
        throw Error("Invalid sort order.");
    vector<Entry> rows;
    for (const auto& e : db.entries) {
        if (e.owner != user || e.deleted) continue;
        if ((!f.from.empty() && e.date < f.from) || (!f.to.empty() && e.date > f.to)) continue;
        if (!f.category.empty() && e.category != f.category) continue;
        if (!f.type.empty() && e.type != f.type) continue;
        rows.push_back(e);
    }
    bool ascending = f.sort == "date-asc" || f.sort == "amount-asc";
    bool byAmount = f.sort == "amount-asc" || f.sort == "amount-desc";
    std::sort(rows.begin(), rows.end(), [&](const Entry& a, const Entry& b) {
        auto less = [&](const Entry& x, const Entry& y) {
            if (byAmount) return std::tie(x.amount, x.id) < std::tie(y.amount, y.id);
            return std::tie(x.date, x.id) < std::tie(y.date, y.id);
        };
        return ascending ? less(a, b) : less(b, a);
    });
    return rows;
}

Report Ledger::report(const string& month) const {
    requireLogin();
    checkMonth(month);
    Report result;
    std::map<string, Group> groups;
    for (const auto& b : db.budgets)
        if (b.owner == user && b.month == month) groups[b.category].cap = b.cap;
    for (const auto& e : db.entries) {
        if (e.owner != user || e.deleted || e.date.compare(0, 7, month) != 0) continue;
        if (e.type == "income") result.income += e.amount;
        else {
            result.expense += e.amount;
            groups[e.category].spent += e.amount;
            result.top.push_back(e);
        }
    }
    for (auto& pair : groups) {
        pair.second.category = pair.first;
        result.groups.push_back(pair.second);
    }
    std::stable_sort(result.groups.begin(), result.groups.end(), [](const Group& a, const Group& b) {
        return a.spent > b.spent;
    });
    size_t count = std::min<size_t>(5, result.top.size());
    std::partial_sort(result.top.begin(), result.top.begin() + count, result.top.end(),
                      [](const Entry& a, const Entry& b) {
        return std::tie(a.amount, a.id) > std::tie(b.amount, b.id);
    });
    result.top.resize(count);
    return result;
}
} // namespace mpds
