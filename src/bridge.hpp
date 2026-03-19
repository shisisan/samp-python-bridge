#pragma once
#include <string>
#include <thread>
#include <atomic>
#include <queue>
#include <mutex>
#include <vector>

struct tagAMX;
typedef tagAMX AMX;

struct PawnCall {
    std::string functionName;
    std::string argsJson;
};

class Bridge {
public:
    static Bridge& Get();

    bool Init(const std::string& bindAddr = "127.0.0.1", int port = 7172);
    void Shutdown();

    void RegisterAMX(AMX* amx);
    void UnregisterAMX(AMX* amx);

    void SendEvent(const std::string& eventName, const std::string& argsJson);
    void Tick();

    bool IsRunning() const { return running_; }

private:
    Bridge() = default;
    ~Bridge() { Shutdown(); }
    Bridge(const Bridge&) = delete;
    Bridge& operator=(const Bridge&) = delete;

    void AcceptLoop();
    void RecvLoop(int clientSock);

    int serverSock_ = -1;
    int clientSock_ = -1;
    std::mutex clientMutex_;

    std::thread acceptThread_;
    std::thread recvThread_;
    std::atomic<bool> running_{ false };

    std::queue<PawnCall> callQueue_;
    std::mutex queueMutex_;

    std::vector<AMX*> amxList_;
    std::mutex amxMutex_;
};
