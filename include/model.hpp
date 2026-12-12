#pragma once
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace mpds {
using std::string;
using std::vector;
using Money = std::int64_t; // cents
struct Error : std::runtime_error { using std::runtime_error::runtime_error; };

struct User { string name, salt, hash; };
struct Entry {
    int id;
    string owner, date, type, category;
    Money amount;
    string note, occurrence; // stable rule ID + posting month, even after edits
    bool deleted = false;
};
struct Budget { string owner, month, category; Money cap; };
struct Rule {
    int id;
    string owner;
    int day;
    string type, category;
    Money amount;
    string note;
    bool active;
};
struct Filter {
    string from, to, category, type, sort = "date-desc", keyword = "";
};
struct MonthTotal { string month; Money income = 0, expense = 0; };
string previousMonth(const string& month);
struct Group { string category; Money spent = 0, cap = 0; };
struct Report {
    Money income = 0, expense = 0;
    vector<Group> groups;
    vector<Entry> top;
};
struct Notice {
    string message;
    vector<string> alerts;
};
string trim(const string& s);
string field(const string& s, size_t maxBytes, bool optional = false);
void checkName(const string& s);
int number(const string& s, int low, int high);
Money money(const string& s);
string decimal(Money amount);
void checkMonth(const string& s);
int daysIn(const string& month);
void checkDate(const string& s);
void checkType(const string& s);
string today();
string rate(const Report& report);
string chart(const Report& report);
string level(const Group& group);
string randomHex(int bytes);
string derive(const string& password, const string& salt);
bool matches(const string& a, const string& b);
} // namespace mpds
