# samp-python-bridge

SA:MP ↔ Python bridge plugin — ZeroMQ + AMX API.

Based on the [samp-plugin-boilerplate](https://github.com/Southclaws/samp-plugin-boilerplate) structure by Southclaws.

## Architecture

```
Pawn (gamemode)
    │  PY_SendEvent("OnPlayerConnect", "[1]")
    ▼
C++ Plugin  ←──── ZMQ ROUTER/DEALER (tcp://127.0.0.1:7172) ────→  Python
(ProcessTick drains call queue on main thread)                      server.py
```

## Quick Start

### 1. Submodules
```bash
git submodule update --init --recursive
```

### 2. Build — Windows
```bat
vcpkg install zeromq:x86-windows
set ZMQ_ROOT=C:\vcpkg\installed\x86-windows
mkdir build && cd build
cmake -G "Visual Studio 17 2022" -A Win32 ..
cmake --build . --config Release
```

### 3. Build — Linux
```bash
sudo apt-get install libzmq3-dev:i386
mkdir build && cd build && cmake .. && make
```
Output: `test/plugins/samp-python-bridge.dll` / `.so`

### 4. SA:MP server.cfg
```
plugins samp-python-bridge
```

### 5. Pawn gamemode
```pawn
#include <python>

public OnPlayerConnect(playerid) {
    new args[16];
    format(args, sizeof(args), "[%d]", playerid);
    PY_SendEvent("OnPlayerConnect", args);
    return 1;
}

// Called by Python via: await samp.call("OnPythonMessage", "hello")
public OnPythonMessage(const msg[]) {
    SendClientMessageToAll(-1, msg);
    return 1;
}
```

### 6. Python
```bash
pip install -r python/requirements.txt
python python/server.py
```

## Message Protocol

| Direction | JSON |
|-----------|------|
| Plugin → Python | `{"type":"event","name":"OnPlayerConnect","args":[1]}` |
| Python → Plugin | `{"type":"call","name":"OnPythonMessage","args":["hi"]}` |

## Natives

| Native | Description |
|--------|-------------|
| `PY_SendEvent(name[], args[]="[]")` | Send event to Python |
| `PY_IsConnected()` | Returns 1 if Python is connected |

## Python API

```python
from samp import SAMPBridge

samp = SAMPBridge("tcp://127.0.0.1:7172")

@samp.on("OnPlayerConnect")
async def on_connect(playerid):
    await samp.call("OnPythonMessage", f"Player {playerid} joined!")

async def main():
    await samp.connect()
    await samp.run()
```
