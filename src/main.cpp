#include "common.hpp"
#include "natives.hpp"
#include "impl.hpp"

void*       pAMXFunctions = nullptr;
logprintf_t logprintf     = nullptr;

PLUGIN_EXPORT unsigned int PLUGIN_CALL Supports() {
    return SUPPORTS_VERSION | SUPPORTS_AMX_NATIVES | SUPPORTS_PROCESS_TICK;
}

PLUGIN_EXPORT bool PLUGIN_CALL Load(void** ppData) {
    pAMXFunctions = ppData[PLUGIN_DATA_AMX_EXPORTS];
    logprintf     = (logprintf_t)ppData[PLUGIN_DATA_LOGPRINTF];

    if (!Impl::Initialise()) {
        logprintf("[python-bridge] ERROR: Failed to start bridge.");
        return false;
    }

    logprintf("[python-bridge] Loaded. Listening on 127.0.0.1:7172");
    return true;
}

PLUGIN_EXPORT void PLUGIN_CALL Unload() {
    Impl::Shutdown();
    logprintf("[python-bridge] Unloaded.");
}

PLUGIN_EXPORT int PLUGIN_CALL AmxLoad(AMX* amx) {
    static AMX_NATIVE_INFO natives[] = {
        { "PY_SendEvent",   PY_SendEvent   },
        { "PY_IsConnected", PY_IsConnected },
        { nullptr, nullptr }
    };
    Impl::AmxLoad(amx);
    return amx_Register(amx, natives, -1);
}

PLUGIN_EXPORT int PLUGIN_CALL AmxUnload(AMX* amx) {
    Impl::AmxUnload(amx);
    return AMX_ERR_NONE;
}

PLUGIN_EXPORT void PLUGIN_CALL ProcessTick() {
    Impl::Tick();
}
