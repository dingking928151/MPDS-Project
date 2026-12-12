#pragma once
#include "ledger.hpp"
#include <chrono>
#include <map>

namespace mpds {
using Params = std::map<string, string>;
struct Response {
    string body;
    string type = "application/json; charset=utf-8";
    int code = 200;
};
string quote(const string& value);
class Api {
    using Clock = std::chrono::steady_clock;
    struct Session { Ledger ledger; Clock::time_point touched; };
    Store& store;
    std::map<string, Session> sessions;
public:
    explicit Api(Store& db) : store(db) {}
    Response call(const Params& params, const string& token);
};
void serve(Store& store, bool openBrowser);
} // namespace mpds
