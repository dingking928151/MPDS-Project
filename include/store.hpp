#pragma once
#include "model.hpp"
#include <filesystem>

namespace mpds {
namespace fs = std::filesystem;
using Row = vector<string>;
string csvLine(const Row& fields);
Row parseLine(const string& line);
string exportCsv(const vector<Entry>& rows);
void writeFile(const fs::path& path, const string& content);

class FileLock {
    void* handle;
public:
    explicit FileLock(const fs::path& dir);
    ~FileLock();
    FileLock(const FileLock&) = delete;
    FileLock& operator=(const FileLock&) = delete;
};

class Store {
    fs::path root;
    FileLock lock;
    vector<User> users;
    vector<Entry> entries;
    vector<Budget> budgets;
    vector<Rule> rules;
    void save(const vector<User>& rows) const;
    void save(const vector<Entry>& rows) const;
    void save(const vector<Budget>& rows) const;
    void save(const vector<Rule>& rows) const;
    friend class Ledger;
public:
    explicit Store(fs::path dir = "data", const fs::path& seed = "samples");
};
} // namespace mpds
