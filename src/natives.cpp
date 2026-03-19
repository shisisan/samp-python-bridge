#include "natives.hpp"
#include "impl.hpp"

cell AMX_NATIVE_CALL PY_SendEvent(AMX* amx, cell* params) {
    if (params[0] < 2 * (cell)sizeof(cell)) return 0;

    char* name = nullptr;
    char* args = nullptr;
    amx_StrParam(amx, params[1], name);
    amx_StrParam(amx, params[2], args);

    if (!name || !args) return 0;

    return Impl::SendEvent(std::string(name), std::string(args)) ? 1 : 0;
}

cell AMX_NATIVE_CALL PY_IsConnected(AMX* amx, cell* params) {
    return Impl::IsRunning() ? 1 : 0;
}
