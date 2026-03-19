// test/gamemodes/test.pwn
// This file is compiled by sampctl during testing
#include <a_samp>
#include <python>

main() {}

public OnGameModeInit() {
    print("--- samp-python-bridge test ---");
    printf("  PY_IsConnected: %d", PY_IsConnected());
    PY_SendEvent("OnGameModeInit", "[]");
    SetTimer("SendTestEvent", 3000, false);
    return 1;
}

public OnPythonReady() {
    print("[Python] Bridge ready!");
    return 1;
}

public OnPythonMessage(const msg[]) {
    printf("[Python] %s", msg);
    return 1;
}

forward SendTestEvent();
public SendTestEvent() {
    PY_SendEvent("OnTestEvent", "[42, \"hello from pawn\"]");
    return 1;
}

public OnPlayerConnect(playerid) {
    new args[16];
    format(args, sizeof(args), "[%d]", playerid);
    PY_SendEvent("OnPlayerConnect", args);
    return 1;
}
