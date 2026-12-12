#pragma once
#include "store.hpp"

namespace mpds {
class Ledger {
    Store& db;
    string user;
    void requireLogin() const;
    Notice notice(string message, const string& month, const string& category = "") const;
    int post(const string& month);
    template<class T>
    void commit(vector<T>& current, vector<T>& next) {
        db.save(next);
        current.swap(next);
    }
public:
    explicit Ledger(Store& store) : db(store) {}
    const string& owner() const { return user; }
    void signup(const string& name, const string& password);
    Notice login(const string& name, const string& password, const string& now = today());
    void logout() { user.clear(); }

    Notice put(int id, string date, string type, string category, Money amount, string note);
    void erase(int id);
    Notice restore(int id);
    vector<Entry> trash() const;
    Notice copyBudgets(const string& month);
    vector<MonthTotal> history(const string& month) const;
    Notice budget(string month, string category, Money cap);
    void removeBudget(const string& month, const string& category);
    void addRule(int day, string type, string category, Money amount, string note);
    void toggle(int id);
    vector<Rule> recurring() const;
    vector<Entry> query(const Filter& f = {}) const;
    Report report(const string& month) const;
};
} // namespace mpds
