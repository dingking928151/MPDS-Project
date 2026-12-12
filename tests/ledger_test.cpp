#include "ledger.hpp"
#include <fstream>
#include <iostream>
#include <iterator>

using namespace mpds;
namespace {
int count = 0;
void expect(const string& scenario, const string& wanted, const string& got) {
    ++count;
    std::cout << csvLine({"T" + std::to_string(count), scenario, wanted, got, wanted == got ? "PASS" : "FAIL"});
    if (wanted != got) throw Error("Failed: " + scenario);
}
template<class F>
void rejected(const string& scenario, F fn) {
    try { fn(); }
    catch (const Error&) { expect(scenario, "rejected", "rejected"); return; }
    expect(scenario, "rejected", "accepted");
}
string read(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
string yes(bool ok) { return ok ? "yes" : "no"; }
string num(size_t n) { return std::to_string(n); }
void cases(const fs::path& root) {
    expect("0.10 plus 0.20", "0.30", decimal(money("0.1") + money("0.20")));
    expect("Largest permitted amount", "99999999.99", decimal(money("99999999.99")));
    for (auto s : {"0", "-1", "1.999", "1e3", "100000000", "nan", "2."})
        rejected(string("Amount ") + s, [=]{ money(s); });
    checkDate("2000-02-29");
    expect("Leap century 2000", "29", num(daysIn("2000-02")));
    rejected("1900-02-29", []{ checkDate("1900-02-29"); });
    rejected("2026-04-31", []{ checkDate("2026-04-31"); });
    rejected("Non-padded day", []{ checkDate("2026-12-1"); });
    rejected("CSV quote left open", []{ parseLine("\"abc"); });
    string pass = "Test-only-46";
    {
        Store db(root);
        Ledger a(db), b(db);
        rejected("Concurrent file access", [&]{ Store locked(root); });
        rejected("Anonymous query", [&]{ a.query(); });
        rejected("Short password", [&]{ a.signup("tiny", "abc"); });
        a.signup("alice", pass);
        b.signup("bobby", pass);
        rejected("Duplicate user", [&]{ a.signup("alice", pass); });
        rejected("Wrong password", [&]{ a.login("alice", "wrong"); });
        string file = read(root / "users.csv");
        expect("No plaintext password", "yes", yes(file.find(pass) == string::npos));
        expect("Distinct salts", "yes", yes(file.substr(file.find("alice,") + 6, 32) !=
                                           file.substr(file.find("bobby,") + 6, 32)));
        a.login("alice", pass, "2024-02-01");
        b.login("bobby", pass, "2024-02-01");
        a.budget("2024-02", "Food", 10000);
        a.budget("2024-03", "Food", 30000);
        expect("March independent budget", "300.00", decimal(a.report("2024-03").groups.at(0).cap));
        string note = "Cafe, \"A\"";
        auto n = a.put(0, "2024-02-01", "expense", "Food", 7999, note);
        expect("At 79.99 percent", "0", num(n.alerts.size()));
        int id = a.query().at(0).id;
        n = a.put(id, "2024-02-01", "expense", "Food", 8000, note);
        expect("At 80 percent", "Food >= 80% (80.00 / 100.00)", n.alerts.at(0));
        n = a.put(0, "2024-02-29", "expense", "Food", 2000, "=1+2");
        expect("At 100 percent", "Food >= 100% (100.00 / 100.00)", n.alerts.at(0));
        expect("No income", "N/A", rate(a.report("2024-02")));
        expect("Second account sees no rows", "0", num(b.query().size()));
        rejected("Foreign ID update", [&]{ b.put(id, "2024-02-29", "income", "X", 12, ""); });
        rejected("Foreign ID delete", [&]{ b.erase(id); });
        rejected("Reversed interval", [&]{ a.query({"2024-03-01","2024-02-29","",""}); });
        a.put(0, "2024-02-12", "income", "Pay", 25000, "Job");
        a.put(0, "2024-03-01", "expense", "Food", 1200, "Next month");
        expect("February savings", "60.0%", rate(a.report("2024-02")));
        auto rows = a.query({"2024-02-01","2024-02-29","Food","expense","amount-asc"});
        expect("Inclusive range + category + type", "2", num(rows.size()));
        expect("Smallest first", "20.00", decimal(rows.front().amount));
        string csv = exportCsv(rows);
        expect("Export quotes and formula guard", "yes",
               yes(csv.find("\"Cafe, \"\"A\"\"\"") != string::npos && csv.find("'=1+2") != string::npos));
        expect("Export excludes non-matches", "yes", yes(csv.find("Next month") == string::npos));
        a.addRule(31, "expense", "Rent", 5000, "Room");
        a.login("alice", pass, "2024-02-04");
        expect("February day 31 clamp", "2024-02-29", a.query({"","","Rent",""}).at(0).date);
        a.login("alice", pass, "2024-02-28");
        expect("Second login, same month", "1", num(a.query({"","","Rent",""}).size()));
        a.erase(a.query({"","","Rent",""}).at(0).id);
        a.login("alice", pass, "2024-02-29");
        expect("Deleted occurrence stays deleted", "0", num(a.query({"","","Rent",""}).size()));
        a.login("alice", pass, "2024-03-01");
        expect("March login posts once", "2024-03-31", a.query({"","","Rent",""}).at(0).date);
        a.toggle(a.recurring().at(0).id);
        a.login("alice", pass, "2024-04-01");
        expect("Paused rule posts nothing", "1", num(a.query({"","","Rent",""}).size()));
        for (int v = 1; v <= 6; ++v) a.put(0, "2024-04-01", "expense", "Extras", v * 100, "");
        auto r = a.report("2024-04");
        expect("Top five of six", "5", num(r.top.size()));
        expect("Fifth largest", "2.00", decimal(r.top.at(4).amount));
        expect("ASCII bars", "yes", yes(chart(r).find(string(24, '#')) != string::npos));
        auto old = read(root / "transactions.csv");
        fs::create_directory(root / "transactions.csv.tmp");
        rejected("Blocked temporary file", [&]{ a.erase(id); });
        expect("Failed write leaves disk intact", "yes", yes(old == read(root / "transactions.csv")));
        expect("Failed write leaves memory intact", "100.00", decimal(a.report("2024-02").expense));
        fs::remove(root / "transactions.csv.tmp");
        a.removeBudget("2024-03", "Food");
        expect("Remove budget keeps spending", "62.00", decimal(a.report("2024-03").expense));
    }
    {
        Store db(root);
        Ledger a(db);
        a.login("alice", pass, "2024-02-29");
        expect("Reload with escaped quotes", "Cafe, \"A\"", a.query({"","","Food","","date-asc"}).at(0).note);
        expect("Reopen February total", "100.00", decimal(a.report("2024-02").expense));
        a.login("demo", "demo2026", "2026-12-12");
        expect("Seeded December income", "8760.00", decimal(a.report("2026-12").income));
        expect("Seeded December spending", "3961.50", decimal(a.report("2026-12").expense));
    }
    {
        Store db(root);
        Ledger a(db), b(db);
        a.login("demo", "demo2026", "2026-12-12");
        b.login("alice", pass, "2024-02-01");
        expect("January rollover", "2026-12", previousMonth("2027-01"));
        expect("Lower bound", "1", num(a.history("1900-01").size()));
        expect("History months", "6", num(a.history("2026-12").size()));
        expect("History and report agree", "3961.50", decimal(a.history("2026-12").back().expense));
        expect("Combined case-insensitive keyword", "1",
               num(a.query({"2026-12-01","","Food","expense","date-desc","CAFE"}).size()));
        a.budget("2027-01", "Food", 10000);
        expect("Copy only missing categories", "Budgets copied: 5", a.copyBudgets("2027-01").message);
        expect("Copy is idempotent", "Budgets copied: 0", a.copyBudgets("2027-01").message);
        for (const auto& g : a.report("2027-01").groups)
            if (g.category == "Food") expect("Existing cap preserved", "100.00", decimal(g.cap));
        auto first = a.query().front();
        a.erase(first.id);
        expect("One deleted item", "1", num(a.trash().size()));
        rejected("Foreign restore", [&]{ b.restore(first.id); });
        a.restore(first.id);
        expect("Restored amount", "3961.50", decimal(a.report("2026-12").expense));
        rejected("Second restore", [&]{ a.restore(first.id); });
    }
    std::ofstream(root / "transactions.csv", std::ios::app) << "bad,line\n";
    rejected("Malformed data at startup", [&]{ Store invalid(root); });
}
} // namespace

int main() {
    std::cout << "Case,Scenario,Expected,Actual,Result\n";
    try {
        fs::path root = fs::path("test-scratch") / randomHex(12);
        fs::create_directories(root);
        cases(root);
        fs::remove_all(root);
        std::cerr << count << " cases passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
