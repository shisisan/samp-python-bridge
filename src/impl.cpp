#include "impl.hpp"
#include "bridge.hpp"

namespace Impl {

bool Initialise(const std::string& bindAddr) {
    return Bridge::Get().Init(bindAddr);
}

void Shutdown() {
    Bridge::Get().Shutdown();
}

void AmxLoad(AMX* amx) {
    Bridge::Get().RegisterAMX(amx);
}

void AmxUnload(AMX* amx) {
    Bridge::Get().UnregisterAMX(amx);
}

void Tick() {
    Bridge::Get().Tick();
}

bool SendEvent(const std::string& name, const std::string& argsJson) {
    Bridge::Get().SendEvent(name, argsJson);
    return true;
}

bool IsRunning() {
    return Bridge::Get().IsRunning();
}

} // namespace Impl
