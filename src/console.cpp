#include "console.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>

namespace mpds {
namespace {
struct End {};
string ask(const string& prompt, const string& fallback = "") {
    std::cout << prompt;
    if (!fallback.empty()) std::cout << " [" << fallback << "]";
    std::cout << ": " << std::flush;
    string line;
    if (!std::getline(std::cin, line)) throw End{};
    return trim(line).empty() ? fallback : trim(line);
}
string password() {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    bool hidden = GetConsoleMode(input, &mode) && SetConsoleMode(input, mode & ~ENABLE_ECHO_INPUT);
    std::cout << "Password: " << std::flush;
    string line;
    bool ok = bool(std::getline(std::cin, line));
    if (hidden) {
        SetConsoleMode(input, mode);
        std::cout << '\n';
    }
    if (!ok) throw End{};
    return line;
}
int askId() { return number(ask("ID"), 1, 999999999); }
void show(const Notice& n) {
    std::cout << n.message << '\n';
    for (const auto& s : n.alerts) std::cout << "Budget warning: " << s << '\n';
}
void row(const Entry& e) {
    std::cout << "#" << e.id << "  " << e.date << "  " << e.type << "  " << e.category
              << "  " << decimal(e.amount) << "  " << e.note << '\n';
}
void search(Ledger& ledger) {
    std::cout << "Blank filter = any. Dates are inclusive.\n";
    Filter f;
    f.from = ask("From YYYY-MM-DD");
    f.to = ask("To YYYY-MM-DD");
    f.category = ask("Exact category");
    f.type = ask("income / expense");
    f.sort = ask("date-asc / date-desc / amount-asc / amount-desc", "date-desc");
    f.keyword = ask("Search note or category");
    auto rows = ledger.query(f);
    for (const auto& e : rows) row(e);
    std::cout << rows.size() << " matching entries\n";
    if (ask("Export this selection? y/N") == "y") {
        fs::create_directories("exports");
        fs::path path = fs::path("exports") / ("entries-" + randomHex(5) + ".csv");
        writeFile(path, exportCsv(rows));
        std::cout << "Saved " << path.string() << '\n';
    }
}
void edit(Ledger& ledger, int action) {
    Entry original{};
    if (action != 1) {
        int id = askId();
        for (const auto& e : ledger.query()) if (e.id == id) original = e;
        if (!original.id) throw Error("Entry not found.");
        row(original);
        if (action == 3) {
            if (ask("Delete this entry? y/N") == "y") {
                ledger.erase(id);
                std::cout << "Deleted.\n";
            } else std::cout << "Cancelled.\n";
            return;
        }
    }
    string date = ask("Date YYYY-MM-DD", original.id ? original.date : today());
    string type = ask("income / expense", original.id ? original.type : "expense");
    string category = ask("Category", original.category);
    Money amount = money(ask("Amount", original.id ? decimal(original.amount) : ""));
    string note = ask("Note (use - to clear)", original.note);
    show(ledger.put(original.id, date, type, category, amount, note == "-" ? "" : note));
}
void schedule(Ledger& ledger) {
    for (const auto& r : ledger.recurring())
        std::cout << "#" << r.id << "  day " << r.day << "  " << r.type << "  " << r.category
                  << "  " << decimal(r.amount) << "  " << r.note << (r.active ? "  active\n" : "  paused\n");
    string choice = ask("1 Add rule   2 Pause/resume   0 Back");
    if (choice == "1") {
        int day = number(ask("Day"), 1, 31);
        string type = ask("income / expense");
        string category = ask("Category");
        Money amount = money(ask("Amount"));
        ledger.addRule(day, type, category, amount, ask("Note"));
        std::cout << "Rule saved. Posts at next login for that month.\n";
    } else if (choice == "2") {
        ledger.toggle(askId());
        std::cout << "Rule status changed.\n";
    } else if (choice != "0") throw Error("Choose 0, 1 or 2.");
}
} // namespace

void console(Ledger& ledger) {
    std::cout << "\nMPDS Project  /  Personal Finance   (CNY)\n"
              << "Sample: demo / demo2026   |   Explore 2026-12\n";
    for (;;) {
        try {
            if (ledger.owner().empty()) {
                int choice = number(ask("\n1 Login   2 Register   0 Exit\nChoose"), 0, 2);
                if (!choice) return;
                string name = ask("Username");
                string pass = password();
                if (choice == 2) {
                    ledger.signup(name, pass);
                    std::cout << "Registered. Sign in to continue.\n";
                } else show(ledger.login(name, pass));
                continue;
            }
            std::cout << "\n" << ledger.owner() << "  /  1 Add   2 Edit   3 Delete   4 Find & export\n"
                      << "5 Set budget   6 Report   7 Recurring   8 Sign out   9 Remove budget\n10 Restore deleted   11 Copy previous budgets   0 Exit\n";
            int action = number(ask("Choose"), 0, 11);
            if (!action) return;
            if (action <= 3) edit(ledger, action);
            else if (action == 4) search(ledger);
            else if (action == 7) schedule(ledger);
            else if (action == 8) ledger.logout();
            else if (action == 10) {
                auto deleted = ledger.trash();
                if (deleted.empty()) std::cout << "Trash is empty.\n";
                else {
                    for (const auto& e : deleted) row(e);
                    int id = number(ask("Restore ID (0 cancels)"), 0, 999999999);
                    if (id) show(ledger.restore(id));
                }
            }
            else {
                string month = ask("Month YYYY-MM", today().substr(0, 7));
                if (action == 11) show(ledger.copyBudgets(month));
                else if (action == 6) {
                    std::cout << chart(ledger.report(month)) << "Recent months (income / expenses)\n";
                    for (const auto& t : ledger.history(month))
                        std::cout << t.month << "  " << decimal(t.income) << " / " << decimal(t.expense) << '\n';
                }
                else {
                    string category = ask("Category");
                    if (action == 5) show(ledger.budget(month, category, money(ask("Limit"))));
                    else if (ask("Remove budget? y/N") == "y") {
                        ledger.removeBudget(month, category);
                        std::cout << "Budget removed.\n";
                    }
                }
            }
        } catch (const End&) { return; }
          catch (const std::exception& e) { std::cout << "Error: " << e.what() << '\n'; }
    }
}
} // namespace mpds
