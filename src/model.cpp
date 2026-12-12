#include "model.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace mpds {
string trim(const string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    return first == string::npos ? "" : s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}

string field(const string& s, size_t maxBytes, bool optional) {
    if (s.size() > maxBytes) throw Error("Text is too long. Limit: " + std::to_string(maxBytes) + " UTF-8 bytes.");
    if (s.empty()) {
        if (optional) return s;
        throw Error("A required field is empty.");
    }
    if (trim(s) != s || std::any_of(s.begin(), s.end(), [](unsigned char c) { return c < 32 || c == 127; })
        || !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), int(s.size()), nullptr, 0))
        throw Error("Use valid single-line UTF-8 text without outer spaces.");
    return s;
}

void checkName(const string& s) {
    if (s.size() < 3 || s.size() > 24 ||
        s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != string::npos)
        throw Error("Use 3-24 letters (A-Z, a-z), digits, underscores or hyphens.");
}

int number(const string& s, int low, int high) {
    if (s.empty() || s.size() > 9 || s.find_first_not_of("0123456789") != string::npos)
        throw Error("Enter a whole number.");
    int n = std::stoi(s);
    if (n < low || n > high)
        throw Error("Expected " + std::to_string(low) + " to " + std::to_string(high) + ".");
    return n;
}

Money money(const string& s) {
    auto dot = s.find('.');
    string whole = s.substr(0, dot), fraction = dot == string::npos ? "00" : s.substr(dot + 1);
    if (whole.empty() || whole.size() > 8 || fraction.empty() || fraction.size() > 2 ||
        (whole + fraction).find_first_not_of("0123456789") != string::npos)
        throw Error("Enter a positive amount up to 99999999.99 with at most two decimals.");
    if (fraction.size() == 1) fraction += '0';
    Money cents = std::stoll(whole + fraction);
    if (!cents) throw Error("Amount must be greater than zero.");
    return cents;
}

string decimal(Money amount) {
    Money magnitude = amount < 0 ? -amount : amount;
    return (amount < 0 ? "-" : "") + std::to_string(magnitude / 100) + "." +
           std::to_string(100 + magnitude % 100).substr(1);
}

void checkMonth(const string& s) {
    if (s.size() != 7 || s[4] != '-') throw Error("Use YYYY-MM.");
    number(s.substr(0, 4), 1900, 9999);
    number(s.substr(5), 1, 12);
}

int daysIn(const string& month) {
    checkMonth(month);
    int y = std::stoi(month.substr(0, 4)), m = std::stoi(month.substr(5));
    static const int lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    return lengths[m - 1] + (m == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
}

string previousMonth(const string& month) {
    checkMonth(month);
    if (month == "1900-01") return "";
    int year = std::stoi(month.substr(0, 4)), m = std::stoi(month.substr(5));
    if (--m == 0) { --year; m = 12; }
    return std::to_string(year) + "-" + std::to_string(100 + m).substr(1);
}

void checkDate(const string& s) {
    if (s.size() != 10 || s[7] != '-') throw Error("Use YYYY-MM-DD.");
    number(s.substr(8), 1, daysIn(s.substr(0, 7)));
}

void checkType(const string& s) {
    if (s != "income" && s != "expense") throw Error("Choose income or expense.");
}

string today() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
    if (localtime_s(&local, &now)) throw Error("Local clock unavailable.");
    std::ostringstream out;
    out << std::put_time(&local, "%Y-%m-%d");
    return out.str();
}

string rate(const Report& r) {
    if (!r.income) return "N/A";
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << 100.0 * (r.income - r.expense) / r.income << '%';
    return out.str();
}

string level(const Group& g) {
    if (!g.cap) return "unbudgeted";
    if (g.spent >= g.cap) return "limit";
    if (g.spent * 5 >= g.cap * 4) return "watch";
    return "safe";
}

string chart(const Report& r) {
    std::ostringstream out;
    out << "Income " << decimal(r.income) << " | Expenses " << decimal(r.expense)
        << " | Net " << decimal(r.income - r.expense) << " | Savings " << rate(r)
        << "\nExpense breakdown (# relative to largest category)\n";
    Money maximum = 1;
    for (const auto& g : r.groups) maximum = std::max(maximum, g.spent);
    for (const auto& g : r.groups) {
        size_t width = g.spent ? std::max<Money>(1, 24 * g.spent / maximum) : 0;
        out << "[" << string(width, '#') << string(24 - width, ' ') << "] " << g.category
            << " " << decimal(g.spent);
        if (g.cap) out << " / " << decimal(g.cap) << " " << level(g);
        out << '\n';
    }
    out << "Top five expenses\n";
    for (const auto& e : r.top)
        out << e.date << "  " << decimal(e.amount) << "  " << e.category << "  " << e.note << '\n';
    return out.str();
}

static string hex(const vector<unsigned char>& bytes) {
    const char* alphabet = "0123456789abcdef";
    string result;
    for (auto b : bytes) {
        result += alphabet[b >> 4];
        result += alphabet[b & 15];
    }
    return result;
}

string randomHex(int bytes) {
    vector<unsigned char> buffer(bytes);
    if (BCryptGenRandom(nullptr, buffer.data(), bytes, BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0)
        throw Error("System random generator failed.");
    return hex(buffer);
}

string derive(const string& password, const string& salt) {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    vector<unsigned char> digest(32);
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr,
                                    BCRYPT_ALG_HANDLE_HMAC_FLAG) < 0)
        throw Error("System hash provider unavailable.");
    auto bytes = [](const string& s) { return reinterpret_cast<PUCHAR>(const_cast<char*>(s.data())); };
    auto status = BCryptDeriveKeyPBKDF2(algorithm, bytes(password), ULONG(password.size()),
                                        bytes(salt), ULONG(salt.size()), 600000,
                                        digest.data(), ULONG(digest.size()), 0);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    if (status < 0) throw Error("Password derivation failed.");
    return hex(digest);
}

bool matches(const string& a, const string& b) {
    if (a.size() != b.size()) return false;
    unsigned difference = 0;
    for (size_t i = 0; i < a.size(); ++i) difference |= a[i] ^ b[i];
    return difference == 0;
}
} // namespace mpds
