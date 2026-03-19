"""
server.py — SA:MP Python Bridge Server
Example bot/server that connects to your SA:MP server via the plugin.

Run: python server.py
"""

import asyncio
import logging
from samp import SAMPBridge

logging.basicConfig(
    level=logging.INFO,
    format="[%(asctime)s] %(levelname)s %(name)s: %(message)s",
    datefmt="%H:%M:%S"
)

samp = SAMPBridge(addr="tcp://127.0.0.1:7172")


# ── Register event handlers ──────────────────────────────────────────────────

@samp.on("OnPlayerConnect")
async def on_connect(playerid):
    print(f"[SAMP] Player {playerid} connected")
    # Call a public Pawn function to send them a welcome message
    await samp.call("OnPythonWelcome", playerid, "Welcome! Python bridge is active.")


@samp.on("OnPlayerDisconnect")
async def on_disconnect(playerid, reason):
    reasons = {0: "Timeout", 1: "Quit", 2: "Kick/Ban"}
    r = reasons.get(int(reason), "Unknown")
    print(f"[SAMP] Player {playerid} disconnected ({r})")


@samp.on("OnPlayerText")
async def on_text(playerid, text):
    print(f"[SAMP] Player {playerid} said: {text}")

    # Example: simple command handler
    if text.startswith("!py"):
        await samp.call("OnPythonMessage", playerid, "Python says hi!")


# ── Example: periodic task ───────────────────────────────────────────────────

async def heartbeat():
    """Broadcast a message from Python every 60 seconds."""
    await asyncio.sleep(10)  # wait for connection to settle
    while True:
        await asyncio.sleep(60)
        print("[Heartbeat] Sending broadcast...")
        await samp.call("OnPythonBroadcast", "Python bridge is alive!")


# ── Entry point ──────────────────────────────────────────────────────────────

async def main():
    await samp.connect()

    # Run bridge loop + heartbeat concurrently
    await asyncio.gather(
        samp.run(),
        heartbeat(),
    )


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\nShutting down...")
        samp.disconnect()
