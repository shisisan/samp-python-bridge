#pragma once
#include "common.hpp"

// impl.hpp / impl.cpp is where the actual plugin logic lives.
// natives.cpp calls into these functions.
// This follows the boilerplate pattern: natives are thin wrappers over impl.

namespace Impl {

// Called once on plugin load — starts the ZMQ bridge
bool Initialise(const std::string& bindAddr = "tcp://127.0.0.1:7172");

// Called on plugin unload
void Shutdown();

// Register/unregister AMX instances
void AmxLoad(AMX* amx);
void AmxUnload(AMX* amx);

// Called every server tick (ProcessTick) — drains Python→Pawn call queue
void Tick();

// Send a named event from Pawn → Python
// argsJson must be a valid JSON array string, e.g. "[1, \"hello\"]"
bool SendEvent(const std::string& name, const std::string& argsJson);

// Returns true if the ZMQ bridge is running
bool IsRunning();

} // namespace Impl
