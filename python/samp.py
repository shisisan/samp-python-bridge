"""
samp.py — SA:MP Python Bridge
Raw TCP client (no ZMQ needed).

Protocol: setiap pesan diawali 4 byte little-endian uint32 = panjang JSON,
lalu JSON string-nya.

Requirements: tidak ada dependency eksternal, pure Python stdlib.

Usage:
    from samp import SAMPBridge

    samp = SAMPBridge()

    @samp.on("OnPlayerConnect")
    async def on_connect(playerid):
        print(f"Player {playerid} connected!")
        await samp.call("OnPythonWelcome", playerid, "Halo dari Python!")

    import asyncio
    asyncio.run(samp.run())
"""

import asyncio
import json
import struct
import logging
from typing import Callable

logger = logging.getLogger("samp-bridge")


class SAMPBridge:
    def __init__(self, host: str = "127.0.0.1", port: int = 7172):
        self.host = host
        self.port = port
        self._handlers: dict[str, list[Callable]] = {}
        self._reader: asyncio.StreamReader | None = None
        self._writer: asyncio.StreamWriter | None = None
        self._running = False

    # ── Connection ────────────────────────────────────────────────────────────

    async def connect(self):
        self._reader, self._writer = await asyncio.open_connection(self.host, self.port)
        self._running = True
        logger.info(f"Connected to SA:MP bridge at {self.host}:{self.port}")
        # Ping handshake
        await self._send({"type": "ping"})

    def disconnect(self):
        self._running = False
        if self._writer:
            self._writer.close()

    # ── Event handling ────────────────────────────────────────────────────────

    def on(self, event_name: str, handler: Callable = None):
        """Decorator atau direct register handler untuk event dari SAMP."""
        def decorator(fn):
            self._handlers.setdefault(event_name, []).append(fn)
            return fn
        if handler is not None:
            return decorator(handler)
        return decorator

    async def _dispatch(self, event_name: str, args: list):
        for h in self._handlers.get(event_name, []):
            try:
                result = h(*args)
                if asyncio.iscoroutine(result):
                    await result
            except Exception as e:
                logger.error(f"Handler error '{event_name}': {e}")

    # ── Call Pawn function ────────────────────────────────────────────────────

    async def call(self, function_name: str, *args):
        """
        Panggil public function di Pawn dari Python.
        Tipe argument yang didukung: int, float, str.

        Contoh:
            await samp.call("OnPythonWelcome", playerid, "halo!")
            await samp.call("GivePlayerMoney", playerid, 500)
        """
        await self._send({"type": "call", "name": function_name, "args": list(args)})

    # ── Main loop ─────────────────────────────────────────────────────────────

    async def run(self):
        """Connect dan mulai receive loop. Ini blocking — pakai asyncio.gather kalau mau jalankan task lain."""
        if not self._running:
            await self.connect()

        logger.info("Receive loop started.")
        while self._running:
            try:
                msg = await self._recv()
            except (asyncio.IncompleteReadError, ConnectionResetError, OSError):
                logger.warning("Disconnected from bridge. Reconnecting in 3s...")
                self._running = False
                await asyncio.sleep(3)
                try:
                    await self.connect()
                except OSError:
                    logger.error("Reconnect failed.")
                continue

            msg_type = msg.get("type")
            if msg_type == "event":
                await self._dispatch(msg.get("name", ""), msg.get("args", []))
            elif msg_type == "pong":
                logger.debug("Pong received.")

    # ── Internal ──────────────────────────────────────────────────────────────

    async def _send(self, data: dict):
        payload = json.dumps(data).encode("utf-8")
        header  = struct.pack("<I", len(payload))  # 4 byte little-endian
        self._writer.write(header + payload)
        await self._writer.drain()

    async def _recv(self) -> dict:
        header  = await self._reader.readexactly(4)
        length  = struct.unpack("<I", header)[0]
        payload = await self._reader.readexactly(length)
        return json.loads(payload.decode("utf-8"))
