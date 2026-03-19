#pragma once
#include "common.hpp"

// Declared with NATIVE macro from plugin-natives lib.
// Thin wrappers — all logic is in impl.cpp

// PY_SendEvent(const name[], const args[] = "[]")
// Sends a named event with a JSON array of args to Python.
cell AMX_NATIVE_CALL PY_SendEvent(AMX* amx, cell* params);

// PY_IsConnected()
// Returns 1 if the Python client is connected, 0 otherwise.
cell AMX_NATIVE_CALL PY_IsConnected(AMX* amx, cell* params);
