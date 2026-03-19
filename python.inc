// python.inc — samp-python-bridge
// Copy this to your SA:MP includes folder (pawno/include/ or dependencies/)
// Then: #include <python>

#if defined _python_bridge_included
    #endinput
#endif
#define _python_bridge_included

// ── Natives ───────────────────────────────────────────────────────────────────

/// Send a named event to Python with a JSON array of arguments.
/// @param name     Event name (e.g. "OnPlayerChat")
/// @param args     JSON array string (e.g. "[1, \"hello\"]"), default "[]"
/// @return         1 on success, 0 if bridge not running
native PY_SendEvent(const name[], const args[] = "[]");

/// Returns 1 if the Python client is connected, 0 otherwise.
native PY_IsConnected();

// ── Convenience ───────────────────────────────────────────────────────────────

/// Send an event with no arguments
#define PY_Emit(%1) PY_SendEvent(%1, "[]")
