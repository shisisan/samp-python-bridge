#include "bridge.hpp"
#include <amx/amx.h>
#include <plugincommon.h>
#include <cstring>
#include <cstdio>
#include <algorithm>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef int socklen_t;
    #define SOCK_CLOSE(s) closesocket(s)
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #define SOCK_CLOSE(s) close(s)
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR   -1
    typedef int SOCKET;
#endif

// ── Protocol ─────────────────────────────────────────────────────────────────
// Setiap pesan diawali 4 byte (little-endian uint32) = panjang payload,
// lalu payload JSON string.
// Contoh: [0x0E 0x00 0x00 0x00]{"type":"ping"}

static bool SendAll(int sock, const char* buf, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(sock, buf + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

static bool RecvAll(int sock, char* buf, int len) {
    int recvd = 0;
    while (recvd < len) {
        int n = recv(sock, buf + recvd, len - recvd, 0);
        if (n <= 0) return false;
        recvd += n;
    }
    return true;
}

static bool SendMsg(int sock, const std::string& msg) {
    uint32_t len = (uint32_t)msg.size();
    // header little-endian
    char hdr[4];
    hdr[0] = (len)       & 0xFF;
    hdr[1] = (len >> 8)  & 0xFF;
    hdr[2] = (len >> 16) & 0xFF;
    hdr[3] = (len >> 24) & 0xFF;
    if (!SendAll(sock, hdr, 4)) return false;
    return SendAll(sock, msg.data(), (int)len);
}

static bool RecvMsg(int sock, std::string& out) {
    char hdr[4];
    if (!RecvAll(sock, hdr, 4)) return false;
    uint32_t len = ((uint8_t)hdr[0])
                 | ((uint8_t)hdr[1] << 8)
                 | ((uint8_t)hdr[2] << 16)
                 | ((uint8_t)hdr[3] << 24);
    if (len == 0 || len > 1024 * 1024) return false; // sanity check max 1MB
    out.resize(len);
    return RecvAll(sock, &out[0], (int)len);
}

// ── Tiny JSON helpers ─────────────────────────────────────────────────────────

static std::string JsonString(const std::string& s) {
    std::string out;
    out += '"';
    for (char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    out += '"';
    return out;
}

static std::string BuildEventMsg(const std::string& name, const std::string& args) {
    return std::string(R"({"type":"event","name":)") + JsonString(name) + R"(,"args":)" + args + "}";
}

static std::string JsonGetStr(const std::string& json, const std::string& key) {
    std::string needle = "\"" + key + "\":";
    auto pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos += needle.size();
    while (pos < json.size() && json[pos] == ' ') ++pos;
    if (json[pos] == '"') {
        ++pos;
        std::string val;
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos] == '\\') ++pos;
            val += json[pos++];
        }
        return val;
    }
    std::string val;
    while (pos < json.size() && json[pos] != ',' && json[pos] != '}')
        val += json[pos++];
    return val;
}

static std::string JsonGetArgs(const std::string& json) {
    auto pos = json.find("\"args\":");
    if (pos == std::string::npos) return "[]";
    pos += 7;
    while (pos < json.size() && json[pos] == ' ') ++pos;
    if (json[pos] != '[') return "[]";
    int depth = 0;
    std::string val;
    while (pos < json.size()) {
        char c = json[pos++];
        if (c == '[') ++depth;
        else if (c == ']') { val += c; if (--depth == 0) break; continue; }
        val += c;
    }
    return val;
}

// ── Singleton ─────────────────────────────────────────────────────────────────

Bridge& Bridge::Get() {
    static Bridge instance;
    return instance;
}

bool Bridge::Init(const std::string& host, int port) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("[python-bridge] WSAStartup failed\n");
        return false;
    }
#endif

    serverSock_ = (int)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSock_ == INVALID_SOCKET) {
        printf("[python-bridge] socket() failed\n");
        return false;
    }

    // Allow reuse
    int yes = 1;
    setsockopt(serverSock_, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons((uint16_t)port);
    addr.sin_addr.s_addr = inet_addr(host.c_str());

    if (bind(serverSock_, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        printf("[python-bridge] bind() failed on %s:%d\n", host.c_str(), port);
        return false;
    }

    listen(serverSock_, 1);
    running_ = true;

    acceptThread_ = std::thread(&Bridge::AcceptLoop, this);
    printf("[python-bridge] Listening on %s:%d\n", host.c_str(), port);
    return true;
}

void Bridge::Shutdown() {
    if (!running_) return;
    running_ = false;

    if (serverSock_ != -1) { SOCK_CLOSE(serverSock_); serverSock_ = -1; }
    {
        std::lock_guard<std::mutex> lk(clientMutex_);
        if (clientSock_ != -1) { SOCK_CLOSE(clientSock_); clientSock_ = -1; }
    }
    if (acceptThread_.joinable()) acceptThread_.join();
    if (recvThread_.joinable())   recvThread_.join();

#ifdef _WIN32
    WSACleanup();
#endif
    printf("[python-bridge] Shutdown.\n");
}

void Bridge::RegisterAMX(AMX* amx) {
    std::lock_guard<std::mutex> lk(amxMutex_);
    amxList_.push_back(amx);
}

void Bridge::UnregisterAMX(AMX* amx) {
    std::lock_guard<std::mutex> lk(amxMutex_);
    amxList_.erase(std::remove(amxList_.begin(), amxList_.end(), amx), amxList_.end());
}

// ── Accept loop ───────────────────────────────────────────────────────────────

void Bridge::AcceptLoop() {
    while (running_) {
        sockaddr_in clientAddr{};
        socklen_t addrLen = sizeof(clientAddr);
        int sock = (int)accept(serverSock_, (sockaddr*)&clientAddr, &addrLen);
        if (sock == INVALID_SOCKET) break;

        printf("[python-bridge] Python connected.\n");

        {
            std::lock_guard<std::mutex> lk(clientMutex_);
            if (clientSock_ != -1) SOCK_CLOSE(clientSock_);
            clientSock_ = sock;
        }

        // Detach previous recv thread if any
        if (recvThread_.joinable()) recvThread_.detach();
        recvThread_ = std::thread(&Bridge::RecvLoop, this, sock);
    }
}

// ── Recv loop ─────────────────────────────────────────────────────────────────

void Bridge::RecvLoop(int sock) {
    while (running_) {
        std::string msg;
        if (!RecvMsg(sock, msg)) {
            printf("[python-bridge] Python disconnected.\n");
            std::lock_guard<std::mutex> lk(clientMutex_);
            if (clientSock_ == sock) clientSock_ = -1;
            break;
        }

        std::string type = JsonGetStr(msg, "type");

        if (type == "call") {
            PawnCall call;
            call.functionName = JsonGetStr(msg, "name");
            call.argsJson     = JsonGetArgs(msg);
            std::lock_guard<std::mutex> lk(queueMutex_);
            callQueue_.push(std::move(call));

        } else if (type == "ping") {
            SendMsg(sock, R"({"type":"pong"})");
        }
    }
}

// ── Send event ────────────────────────────────────────────────────────────────

void Bridge::SendEvent(const std::string& name, const std::string& argsJson) {
    std::lock_guard<std::mutex> lk(clientMutex_);
    if (clientSock_ == -1) return;
    std::string msg = BuildEventMsg(name, argsJson);
    if (!SendMsg(clientSock_, msg)) {
        printf("[python-bridge] SendEvent failed, client disconnected.\n");
        SOCK_CLOSE(clientSock_);
        clientSock_ = -1;
    }
}

// ── Tick (main thread) ────────────────────────────────────────────────────────

static void PushArgs(AMX* amx, const std::string& argsJson) {
    struct Arg { enum class T { Int, Float, Str } type; int ival; float fval; std::string sval; };
    std::vector<Arg> args;

    size_t pos = 0;
    while (pos < argsJson.size() && argsJson[pos] != '[') ++pos;
    ++pos;

    while (pos < argsJson.size() && argsJson[pos] != ']') {
        while (pos < argsJson.size() && (argsJson[pos] == ' ' || argsJson[pos] == ',')) ++pos;
        if (pos >= argsJson.size() || argsJson[pos] == ']') break;

        if (argsJson[pos] == '"') {
            ++pos;
            std::string s;
            while (pos < argsJson.size() && argsJson[pos] != '"') {
                if (argsJson[pos] == '\\') ++pos;
                s += argsJson[pos++];
            }
            ++pos;
            args.push_back({ Arg::T::Str, 0, 0.0f, s });
        } else {
            std::string num;
            bool isFloat = false;
            while (pos < argsJson.size() && argsJson[pos] != ',' && argsJson[pos] != ']') {
                if (argsJson[pos] == '.') isFloat = true;
                num += argsJson[pos++];
            }
            if (isFloat) args.push_back({ Arg::T::Float, 0, std::stof(num), {} });
            else         args.push_back({ Arg::T::Int, std::stoi(num), 0.0f, {} });
        }
    }

    for (int i = (int)args.size() - 1; i >= 0; --i) {
        auto& a = args[i];
        if      (a.type == Arg::T::Str)   amx_PushString(amx, nullptr, nullptr, a.sval.c_str(), 0, 0);
        else if (a.type == Arg::T::Float) { cell c; amx_ftoc(a.fval, c); amx_Push(amx, c); }
        else                               amx_Push(amx, (cell)a.ival);
    }
}

void Bridge::Tick() {
    std::queue<PawnCall> local;
    {
        std::lock_guard<std::mutex> lk(queueMutex_);
        std::swap(local, callQueue_);
    }

    std::lock_guard<std::mutex> amxLk(amxMutex_);
    if (amxList_.empty()) return;
    AMX* amx = amxList_.front();

    while (!local.empty()) {
        PawnCall& call = local.front();
        int idx = -1;
        if (amx_FindPublic(amx, call.functionName.c_str(), &idx) == AMX_ERR_NONE) {
            PushArgs(amx, call.argsJson);
            cell ret = 0;
            amx_Exec(amx, &ret, idx);
        } else {
            printf("[python-bridge] WARNING: public '%s' not found\n", call.functionName.c_str());
        }
        local.pop();
    }
}
