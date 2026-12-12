#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <shellapi.h>
#include "web.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>

namespace mpds {
namespace {
struct Network {
    Network() {
        WSADATA data{};
        if (WSAStartup(MAKEWORD(2, 2), &data)) throw Error("Windows networking unavailable.");
    }
    ~Network() { WSACleanup(); }
};

struct Socket {
    SOCKET id;
    explicit Socket(SOCKET socket) : id(socket) {}
    ~Socket() { if (id != INVALID_SOCKET) closesocket(id); }
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
};

string decode(const string& encoded) {
    string out;
    auto digit = [](unsigned char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        throw Error("Invalid encoding.");
    };
    for (size_t i = 0; i < encoded.size(); ++i) {
        if (encoded[i] == '+') out += ' ';
        else if (encoded[i] == '%') {
            if (i + 2 >= encoded.size()) throw Error("Incomplete encoding.");
            out += char(digit(encoded[i + 1]) * 16 + digit(encoded[i + 2]));
            i += 2;
        } else out += encoded[i];
    }
    return out;
}

Params parseForm(const string& body) {
    Params fields;
    std::istringstream input(body);
    string pair;
    while (std::getline(input, pair, '&')) {
        auto equal = pair.find('=');
        if (equal == string::npos || !fields.emplace(decode(pair.substr(0, equal)),
                                                     decode(pair.substr(equal + 1))).second)
            throw Error("Invalid form.");
    }
    return fields;
}

Response resource(const string& path) {
    static const std::map<string, string> allowed{
        {"/index.html", "text/html; charset=utf-8"}, {"/app.css", "text/css; charset=utf-8"},
        {"/app.js", "text/javascript; charset=utf-8"}, {"/landscape.svg", "image/svg+xml"},
        {"/mark.svg", "image/svg+xml"}
    };
    auto type = allowed.find(path);
    if (type == allowed.end()) return {"Not found", "text/plain", 404};
    std::ifstream file("web" + path, std::ios::binary);
    if (!file) throw Error("Missing web resources. Check the launch folder.");
    std::ostringstream body;
    body << file.rdbuf();
    return {body.str(), type->second};
}

Response handle(SOCKET client, Api& api, const string& host) {
    string raw;
    auto more = [&] {
        char bytes[4096];
        int n = recv(client, bytes, sizeof bytes, 0);
        if (n <= 0) throw Error("Incomplete request.");
        raw.append(bytes, size_t(n));
    };
    size_t end;
    while ((end = raw.find("\r\n\r\n")) == string::npos) {
        if (raw.size() >= 16384) throw Error("Headers too large.");
        more();
    }
    std::istringstream head(raw.substr(0, end));
    string method, path, version, line;
    head >> method >> path >> version;
    std::getline(head, line);
    Params headers;
    while (std::getline(head, line)) {
        auto colon = line.find(':');
        if (colon == string::npos) throw Error("Invalid header.");
        string name = line.substr(0, colon);
        for (char& c : name) c = char(std::tolower(static_cast<unsigned char>(c)));
        if (!headers.emplace(name, trim(line.substr(colon + 1))).second) throw Error("Duplicate header.");
    }
    if (headers["host"] != host || headers.count("transfer-encoding")) throw Error("Invalid local request.");
    if (method == "GET") return resource(path == "/" ? "/index.html" : path);
    if (method != "POST" || path != "/api" || headers["origin"] != "http://" + host ||
        headers["x-mpds"] != "1" || headers["content-type"].find("application/x-www-form-urlencoded") != 0)
        return {"Forbidden", "text/plain", 403};
    auto length = size_t(number(headers["content-length"], 1, 16384));
    while (raw.size() < end + 4 + length) more();
    return api.call(parseForm(raw.substr(end + 4, length)), headers["x-session"]);
}

void respond(SOCKET client, const Response& r) {
    string headers = "HTTP/1.1 " + std::to_string(r.code) + (r.code == 200 ? " OK" : " Error") +
        "\r\nContent-Type: " + r.type + "\r\nContent-Length: " + std::to_string(r.body.size()) +
        "\r\nConnection: close\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff"
        "\r\nReferrer-Policy: no-referrer\r\nX-Frame-Options: DENY"
        "\r\nContent-Security-Policy: default-src 'self'; style-src 'self' 'unsafe-inline'; "
        "object-src 'none'; base-uri 'none'; frame-ancestors 'none'; form-action 'self'\r\n\r\n";
    for (const string* block : {static_cast<const string*>(&headers), &r.body}) {
        for (size_t sent = 0; sent < block->size();) {
            int n = send(client, block->data() + sent, int(std::min<size_t>(65536, block->size() - sent)), 0);
            if (n <= 0) return;
            sent += size_t(n);
        }
    }
}

void process(SOCKET client, Api& api, const string& host) {
    Socket closeAfter(client);
    DWORD timeout = 3000;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof timeout);
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof timeout);
    try { respond(client, handle(client, api, host)); }
    catch (const Error& e) { respond(client, {"{\"error\":" + quote(e.what()) + "}", "application/json", 400}); }
    catch (const std::exception&) {
        respond(client, {"{\"error\":\"Unable to process request.\"}", "application/json", 500});
    }
}
} // namespace

void serve(Store& store, bool openBrowser) {
    Network network;
    Socket listener(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int length = sizeof address;
    auto* ptr = reinterpret_cast<sockaddr*>(&address);
    if (listener.id == INVALID_SOCKET || bind(listener.id, ptr, length) ||
        getsockname(listener.id, ptr, &length) || listen(listener.id, SOMAXCONN))
        throw Error("Unable to start local interface.");
    resource("/index.html");
    string host = "127.0.0.1:" + std::to_string(ntohs(address.sin_port));
    string url = "http://" + host + "/";
    std::cout << "MPDS Project | Local browser interface\n" << url
              << "\nKeep this window open. Press Ctrl+C to stop." << std::endl;
    if (openBrowser) ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    Api api(store);
    // Browsers can preconnect without sending data. Wait for readable clients
    // before parsing so an idle preconnection never holds up a real request.
    using Clock = std::chrono::steady_clock;
    std::map<SOCKET, Clock::time_point> waiting;
    for (;;) {
        fd_set ready;
        FD_ZERO(&ready);
        FD_SET(listener.id, &ready);
        for (auto& pair : waiting) FD_SET(pair.first, &ready);
        timeval timeout{1, 0};
        if (select(0, &ready, nullptr, nullptr, &timeout) == SOCKET_ERROR) throw Error("Local network stopped.");
        for (auto it = waiting.begin(); it != waiting.end();) {
            if (FD_ISSET(it->first, &ready)) process(it->first, api, host);
            else if (Clock::now() - it->second > std::chrono::seconds(10)) closesocket(it->first);
            else { ++it; continue; }
            it = waiting.erase(it);
        }
        if (FD_ISSET(listener.id, &ready)) {
            SOCKET client = accept(listener.id, nullptr, nullptr);
            if (client == INVALID_SOCKET) continue;
            if (waiting.size() >= FD_SETSIZE - 1) closesocket(client);
            else waiting[client] = Clock::now();
        }
    }
}
} // namespace mpds
