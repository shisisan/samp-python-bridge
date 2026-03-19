// test.pwn — samp-python-bridge test gamemode
#include <a_samp>
#include <python>   // our plugin include

main() {}

public OnGameModeInit() {
    print("--- samp-python-bridge test ---");
    printf("  PY_IsConnected: %d", PY_IsConnected());

    // Forward a test event to Python on startup
    PY_SendEvent("OnGameModeInit", "[]");

    SetTimer("SendTestEvent", 3000, false);
    return 1;
}

// Called from Python via: samp.call("OnPythonReady")
public OnPythonReady() {
    print("[Python] Bridge is ready!");
    return 1;
}

// Called from Python via: samp.call("OnPythonMessage", "hello")
public OnPythonMessage(const msg[]) {
    printf("[Python] %s", msg);
    return 1;
}

// Called from Python via: samp.call("OnPythonBroadcast", "hello")
public OnPythonBroadcast(const msg[]) {
    SendClientMessageToAll(0xFF8800FF, msg);
    return 1;
}

// Called from Python via: samp.call("OnPythonWelcome", playerid, "welcome!")
public OnPythonWelcome(playerid, const msg[]) {
    SendClientMessage(playerid, 0x00FF00FF, msg);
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

public OnPlayerDisconnect(playerid, reason) {
    new args[32];
    format(args, sizeof(args), "[%d, %d]", playerid, reason);
    PY_SendEvent("OnPlayerDisconnect", args);
    return 1;
}

public OnPlayerText(playerid, text[]) {
    new args[144];
    format(args, sizeof(args), "[%d, \"%s\"]", playerid, text);
    PY_SendEvent("OnPlayerText", args);
    return 1;
}
