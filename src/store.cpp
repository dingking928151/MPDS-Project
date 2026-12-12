#include "store.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <fstream>
#include <set>
#include <tuple>

namespace mpds {
namespace {
const string userHeader = "username,salt,pbkdf2_sha256_600000";
const string entryHeader = "id,owner,date,type,category,amount,note,occurrence,deleted";
const string budgetHeader = "owner,month,category,limit";
const string ruleHeader = "id,owner,day,type,category,amount,note,active";
const size_t maxRows = 100000;

string safeCell(const string& s) {
    // Neutralise user-supplied spreadsheet formulas on external export only.
    return !s.empty() && string("=+-@").find(s.front()) != string::npos ? "'" + s : s;
}

template<class F>
void readTable(const fs::path& file, const string& header, F accept) {
    std::ifstream input(file, std::ios::binary);
    string line;
    size_t lineNo = 0;
    const auto width = parseLine(header).size();
    try {
        while (std::getline(input, line)) {
            ++lineNo;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (lineNo == 1) {
                if (line != header) throw Error("Unexpected header.");
                continue;
            }
            if (lineNo > maxRows + 1 || line.size() > 2048) throw Error("Table exceeds size limits.");
            Row r = parseLine(line);
            if (r.size() != width) throw Error("Unexpected column count.");
            accept(r);
        }
        if (!lineNo || input.bad() || !input.eof()) throw Error("Missing, empty or unreadable data file.");
    } catch (const Error& e) {
        throw Error(file.filename().string() + " line " + std::to_string(lineNo) + ": " + e.what());
    }
}

template<class T, class F>
void writeTable(const fs::path& file, const string& header, const vector<T>& rows, F encode) {
    if (rows.size() > maxRows) throw Error("Table limit reached (100000 records).");
    string out = header + "\n";
    for (const auto& row : rows) out += csvLine(encode(row));
    writeFile(file, out);
}

bool flag(const string& s) {
    if (s != "0" && s != "1") throw Error("Expected 0 or 1.");
    return s == "1";
}

int id(const string& s) { return number(s, 1, 999999999); }
} // namespace

string csvLine(const Row& fields) {
    string out;
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i) out += ',';
        const auto& s = fields[i];
        if (s.find_first_of(",\"\r\n") == string::npos) { out += s; continue; }
        out += '"';
        for (char c : s) {
            if (c == '"') out += '"';
            out += c;
        }
        out += '"';
    }
    return out + "\n";
}

Row parseLine(const string& line) {
    Row result;
    size_t pos = 0;
    for (;;) {
        string part;
        if (pos < line.size() && line[pos] == '"') {
            ++pos;
            for (;;) {
                if (pos == line.size()) throw Error("Unclosed CSV quote.");
                char c = line[pos++];
                if (c != '"') part += c;
                else if (pos < line.size() && line[pos] == '"') { part += '"'; ++pos; }
                else break;
            }
        } else {
            while (pos < line.size() && line[pos] != ',') {
                if (line[pos] == '"') throw Error("Unexpected CSV quote.");
                part += line[pos++];
            }
        }
        result.push_back(part);
        if (pos == line.size()) return result;
        if (line[pos++] != ',') throw Error("Expected CSV delimiter.");
    }
}

string exportCsv(const vector<Entry>& rows) {
    string out = "\xef\xbb\xbfid,date,type,category,amount,note\r\n";
    for (const auto& e : rows) {
        string line = csvLine({std::to_string(e.id), e.date, e.type, safeCell(e.category),
                               decimal(e.amount), safeCell(e.note)});
        line.insert(line.size() - 1, 1, '\r');
        out += line;
    }
    return out;
}

void writeFile(const fs::path& path, const string& content) {
    fs::path temp = path;
    temp += ".tmp";
    std::ofstream output(temp, std::ios::binary | std::ios::trunc);
    if (!output) throw Error("Cannot start writing " + path.filename().string() + ". Check folder permissions.");
    output.write(content.data(), std::streamsize(content.size()));
    output.close();
    if (!output || !MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::error_code ignored;
        fs::remove(temp, ignored);
        throw Error("Save failed. Close spreadsheets and check disk space. Original data retained.");
    }
}

FileLock::FileLock(const fs::path& dir) {
    fs::create_directories(dir);
    handle = CreateFileW((dir / ".lock").c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                         FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (handle == INVALID_HANDLE_VALUE) throw Error("Data folder busy or read-only. Close any other MPDS instance.");
}
FileLock::~FileLock() { CloseHandle(handle); }

Store::Store(fs::path dir, const fs::path& seed) : root(std::move(dir)), lock(root) {
    const vector<string> files{"users.csv", "transactions.csv", "budgets.csv", "recurring.csv"};
    if (std::none_of(files.begin(), files.end(), [&](const auto& f) { return fs::exists(root / f); })) {
        for (const auto& f : files)
            if (!fs::is_regular_file(seed / f)) throw Error("Missing sample files. Run from the project folder.");
        for (const auto& f : files) fs::copy_file(seed / f, root / f);
    }

    std::set<string> names, postings;
    std::set<int> entryIds, ruleIds;
    std::set<std::pair<string,int>> ownedRules;
    std::set<std::tuple<string,string,string>> keys;
    auto owner = [&](const string& name) {
        if (!names.count(name)) throw Error("Unknown owner.");
        return name;
    };
    readTable(root / "users.csv", userHeader, [&](const Row& r) {
        checkName(r[0]);
        if (!names.insert(r[0]).second) throw Error("Duplicate username.");
        if (r[1].size() != 32 || r[2].size() != 64 ||
            (r[1] + r[2]).find_first_not_of("0123456789abcdef") != string::npos)
            throw Error("Invalid password record.");
        users.push_back({r[0], r[1], r[2]});
    });
    readTable(root / "recurring.csv", ruleHeader, [&](const Row& r) {
        int key = id(r[0]);
        if (!ruleIds.insert(key).second) throw Error("Duplicate rule.");
        checkType(r[3]);
        rules.push_back({key, owner(r[1]), number(r[2], 1, 31), r[3], field(r[4], 48),
                         money(r[5]), field(r[6], 240, true), flag(r[7])});
        ownedRules.emplace(r[1], key);
    });
    readTable(root / "transactions.csv", entryHeader, [&](const Row& r) {
        int key = id(r[0]);
        if (!entryIds.insert(key).second) throw Error("Duplicate entry.");
        checkDate(r[2]);
        checkType(r[3]);
        if (!r[7].empty()) {
            auto colon = r[7].find(':');
            if (colon == string::npos) throw Error("Invalid occurrence.");
            int rule = id(r[7].substr(0, colon));
            checkMonth(r[7].substr(colon + 1));
            if (!ownedRules.count({r[1], rule}) || r[7].substr(0, colon) != std::to_string(rule)
                || !postings.insert(r[7]).second) throw Error("Unknown or duplicate occurrence.");
        }
        entries.push_back({key, owner(r[1]), r[2], r[3], field(r[4], 48), money(r[5]),
                           field(r[6], 240, true), r[7], flag(r[8])});
    });
    readTable(root / "budgets.csv", budgetHeader, [&](const Row& r) {
        checkMonth(r[1]);
        if (!keys.emplace(r[0], r[1], r[2]).second) throw Error("Duplicate budget.");
        budgets.push_back({owner(r[0]), r[1], field(r[2], 48), money(r[3])});
    });
}

void Store::save(const vector<User>& rows) const {
    writeTable(root / "users.csv", userHeader, rows, [](const User& u) {
        return Row{u.name, u.salt, u.hash};
    });
}
void Store::save(const vector<Entry>& rows) const {
    writeTable(root / "transactions.csv", entryHeader, rows, [](const Entry& e) {
        return Row{std::to_string(e.id), e.owner, e.date, e.type, e.category, decimal(e.amount),
                   e.note, e.occurrence, e.deleted ? "1" : "0"};
    });
}
void Store::save(const vector<Budget>& rows) const {
    writeTable(root / "budgets.csv", budgetHeader, rows, [](const Budget& b) {
        return Row{b.owner, b.month, b.category, decimal(b.cap)};
    });
}
void Store::save(const vector<Rule>& rows) const {
    writeTable(root / "recurring.csv", ruleHeader, rows, [](const Rule& r) {
        return Row{std::to_string(r.id), r.owner, std::to_string(r.day), r.type, r.category,
                   decimal(r.amount), r.note, r.active ? "1" : "0"};
    });
}
} // namespace mpds
