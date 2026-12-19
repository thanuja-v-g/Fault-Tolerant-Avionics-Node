#!/usr/bin/env python3
"""Ground tool: drives the host node over stdin/stdout pipes and injects faults.

    python tools/ground_tool.py --exe build/node_host

Runs five scenarios against fresh node processes and exits non-zero if any fails.
The Python CRC is an independent implementation, cross-checked against the standard
CRC-16/CCITT-FALSE check value, so it also guards the C code's framing.
"""
from __future__ import annotations

import argparse
import queue
import subprocess
import sys
import threading
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Optional

SYNC = bytes([0xA5, 0x5A])
MSG_CMD_PING, MSG_CMD_RESET = 0x01, 0x02
MSG_TLM_HEARTBEAT, MSG_TLM_ACK = 0x81, 0x82
STATES = {0: "INIT", 1: "NOMINAL", 2: "DEGRADED", 3: "SAFE"}
ACK_OK, ACK_REJECTED = 0, 1


def crc16_ccitt_false(data: bytes, crc: int = 0xFFFF) -> int:
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


assert crc16_ccitt_false(b"123456789") == 0x29B1, "CRC implementation self-check failed"


def build_frame(msg_id: int, seq: int, payload: bytes = b"", corrupt_crc: bool = False) -> bytes:
    body = bytes([len(payload), msg_id, seq]) + payload
    crc = crc16_ccitt_false(body)
    if corrupt_crc:
        crc ^= 0x0001
    return SYNC + body + bytes([crc >> 8, crc & 0xFF])


@dataclass
class Frame:
    msg_id: int
    seq: int
    payload: bytes


class FrameReader:
    """Incremental frame parser for the node's replies."""

    def __init__(self) -> None:
        self.buf = bytearray()

    def feed(self, data: bytes) -> list[Frame]:
        self.buf += data
        frames: list[Frame] = []
        while True:
            i = self.buf.find(SYNC)
            if i < 0:
                keep = self.buf[-1:] if self.buf[-1:] == SYNC[:1] else b""
                self.buf.clear()
                self.buf += keep   # a lone 0xA5 may be the start of a sync pair
                break
            del self.buf[:i]
            if len(self.buf) < 5:
                break
            length = self.buf[2]
            total = 7 + length
            if len(self.buf) < total:
                break
            body = bytes(self.buf[2:5 + length])
            crc = (self.buf[5 + length] << 8) | self.buf[6 + length]
            if crc == crc16_ccitt_false(body):
                frames.append(Frame(self.buf[3], self.buf[4], bytes(self.buf[5:5 + length])))
                del self.buf[:total]
            else:
                del self.buf[:2]
        return frames


class NodeProcess:
    def __init__(self, exe: Path) -> None:
        self.proc = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)
        self.q: "queue.Queue[Frame]" = queue.Queue()
        self.reader = FrameReader()
        self.seq = 0
        threading.Thread(target=self._pump, daemon=True).start()

    def _pump(self) -> None:
        assert self.proc.stdout is not None
        while True:
            chunk = self.proc.stdout.read(1)
            if not chunk:
                return
            for f in self.reader.feed(chunk):
                self.q.put(f)

    def send(self, msg_id: int, payload: bytes = b"", corrupt_crc: bool = False) -> None:
        assert self.proc.stdin is not None
        self.seq = (self.seq + 1) & 0xFF
        self.proc.stdin.write(build_frame(msg_id, self.seq, payload, corrupt_crc))
        self.proc.stdin.flush()

    def expect(self, msg_id: int, timeout: float = 2.0) -> Optional[Frame]:
        try:
            f = self.q.get(timeout=timeout)
        except queue.Empty:
            return None
        return f if f.msg_id == msg_id else None

    def heartbeat(self) -> dict:
        self.send(MSG_CMD_PING)
        f = self.expect(MSG_TLM_HEARTBEAT)
        if f is None or len(f.payload) != 8:
            raise AssertionError("no valid heartbeat received")
        p = f.payload
        return {
            "state": STATES.get(p[0], "?"),
            "consecutive_bad": p[1],
            "crc_errors": (p[2] << 8) | p[3],
            "frames_ok": (p[4] << 8) | p[5],
            "timeouts": (p[6] << 8) | p[7],
        }

    def close(self) -> None:
        if self.proc.stdin:
            self.proc.stdin.close()
        self.proc.wait(timeout=3)


def scenario_nominal(n: NodeProcess) -> None:
    hb = n.heartbeat()
    assert hb["state"] == "NOMINAL" and hb["crc_errors"] == 0, hb


def scenario_bad_crc_degrades_then_recovers(n: NodeProcess) -> None:
    n.heartbeat()                                   # NOMINAL
    for _ in range(3):
        n.send(MSG_CMD_PING, corrupt_crc=True)      # 3 consecutive bad frames
    hb = n.heartbeat()
    assert hb["state"] == "DEGRADED" and hb["crc_errors"] == 3, hb
    n.heartbeat()
    hb = n.heartbeat()                              # 3rd consecutive good frame
    assert hb["state"] == "NOMINAL", hb


def scenario_safe_latches_until_reset(n: NodeProcess) -> None:
    n.heartbeat()
    for _ in range(6):
        n.send(MSG_CMD_PING, corrupt_crc=True)
    hb = n.heartbeat()
    assert hb["state"] == "SAFE", hb
    hb = n.heartbeat()
    assert hb["state"] == "SAFE", "SAFE must stay latched on good frames"
    n.send(MSG_CMD_RESET)
    ack = n.expect(MSG_TLM_ACK)
    assert ack is not None and ack.payload == bytes([MSG_CMD_RESET, ACK_OK]), ack
    hb = n.heartbeat()
    assert hb["state"] == "NOMINAL", hb


def scenario_reset_rejected_when_not_safe(n: NodeProcess) -> None:
    n.heartbeat()
    n.send(MSG_CMD_RESET)
    ack = n.expect(MSG_TLM_ACK)
    assert ack is not None and ack.payload == bytes([MSG_CMD_RESET, ACK_REJECTED]), ack


def scenario_silence_degrades_then_safe(n: NodeProcess) -> None:
    n.heartbeat()
    time.sleep(0.8)                                 # > 500 ms silence
    hb = n.heartbeat()
    assert hb["state"] == "DEGRADED" and hb["timeouts"] == 1, hb
    time.sleep(2.3)                                 # > 2000 ms silence
    hb = n.heartbeat()
    assert hb["state"] == "SAFE", hb


SCENARIOS = [
    ("nominal heartbeat", scenario_nominal),
    ("bad CRC degrades, good frames recover", scenario_bad_crc_degrades_then_recovers),
    ("SAFE latches until reset", scenario_safe_latches_until_reset),
    ("reset rejected outside SAFE", scenario_reset_rejected_when_not_safe),
    ("silence -> DEGRADED -> SAFE", scenario_silence_degrades_then_safe),
]


def main() -> int:
    ap = argparse.ArgumentParser()
    default = Path(__file__).resolve().parent.parent / "build" / "node_host"
    ap.add_argument("--exe", type=Path, default=default)
    args = ap.parse_args()
    exe = args.exe if args.exe.exists() else args.exe.with_suffix(".exe")
    if not exe.exists():
        print(f"node executable not found: {args.exe} (build first)")
        return 2

    failed = 0
    for name, fn in SCENARIOS:
        node = NodeProcess(exe)
        try:
            fn(node)
            print(f"PASS  {name}")
        except AssertionError as e:
            failed += 1
            print(f"FAIL  {name}: {e}")
        finally:
            node.close()
    print(f"\n{len(SCENARIOS) - failed}/{len(SCENARIOS)} scenarios passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
