#!/usr/bin/env python3
"""
EltzCom - communication with R&G (Mielec) ETLZ / ETL LED information panels
over an RS-485 line (USB-RS485 adapter).

Frame format (all bytes printable ASCII except STX / ETX / separators):

    STX  TYPE(2)  LEN(2)  PAYLOAD  CHK(2)  ETX

    STX      0x02
    TYPE     "7F" = command / format, "7E" = data (text)
    LEN      2 ASCII hex digits = number of PAYLOAD bytes
    PAYLOAD  command: 2 ASCII hex digits, e.g. "0A" = AddAlphaFrame
             text:    FIELD sep TEXT sep [FIELD sep TEXT sep ...]
    CHK      2 ASCII hex digits = (sum of all bytes from TYPE to the end
             of PAYLOAD) & 0xFF   (same as in .preliminary/rg_panel_test.py)
    ETX      0x03

Known messages (.preliminary/matyas.txt):
    7F 02 0A                                  AddAlphaFrame (clears the panel)
    7E LL KierL1 sep top sep KierL2 sep bottom sep   content
    7F 02 08                                  RefreshScreen

Open questions to be found by experiments:
    * text separator - CR (0x0D, captured from a real controller with "Kier")
      or NUL (0x00, matyas.txt for the two-line variant),
    * whether both lines go in one 7E frame or one frame per field,
    * whether the command code is sent as ASCII "0A" (assumed here, it fits
      LEN = 02) or as a raw byte,
    * whether / what the panel answers.

Requires: pip install pyserial
"""

from __future__ import annotations

import time
from typing import Iterable, Sequence

import serial

# ------------------------------------------------------------ line settings --
BAUDRATE = 9600
BYTESIZE = serial.EIGHTBITS
PARITY = serial.PARITY_NONE
STOPBITS = serial.STOPBITS_ONE
READ_TIMEOUT = 0.05          # s, timeout of one low-level read

# ------------------------------------------------------------ protocol -------
STX = 0x02
ETX = 0x03
CR = 0x0D
NUL = 0x00

TYPE_COMMAND = "7F"
TYPE_TEXT = "7E"

CMD_ADD_ALPHA_FRAME = "0A"
CMD_REFRESH_SCREEN = "08"

FIELD_SINGLE = "Kier"        # single-line panel (centred text)
FIELD_LINE1 = "KierL1"       # two-line panel, top line
FIELD_LINE2 = "KierL2"       # two-line panel, bottom line

SEP_CR = bytes([CR])
SEP_NUL = bytes([NUL])

TEXT_ENCODING = "cp1250"

DEFAULT_LISTEN = 0.3         # s, how long to wait for a possible response


# ------------------------------------------------------------ helpers --------

def checksum(core: bytes) -> int:
    """Sum of all bytes between STX and CHK, low byte."""
    return sum(core) & 0xFF


def build_frame(msg_type: str, payload: bytes) -> bytes:
    """Generic frame: STX TYPE LEN PAYLOAD CHK ETX."""
    if len(payload) > 0xFF:
        raise ValueError(f"payload too long ({len(payload)} B, max 255)")
    core = msg_type.encode("ascii") + b"%02X" % len(payload) + payload
    return bytes([STX]) + core + b"%02X" % checksum(core) + bytes([ETX])


def build_command(code: str | bytes) -> bytes:
    """Command frame (type 7F). `code` as str is sent as ASCII ("0A" -> '0''A'),
    as bytes it is sent raw (for experiments, e.g. b"\\x0A")."""
    payload = code.encode("ascii") if isinstance(code, str) else bytes(code)
    return build_frame(TYPE_COMMAND, payload)


def build_text(fields: Sequence[tuple[str, str]], sep: bytes = SEP_CR,
               encoding: str = TEXT_ENCODING) -> bytes:
    """Text frame (type 7E) with one or more (field, text) pairs,
    each item terminated by `sep`: FIELD sep TEXT sep ..."""
    payload = b""
    for field, text in fields:
        payload += field.encode("ascii") + sep + text.encode(encoding, "replace") + sep
    return build_frame(TYPE_TEXT, payload)


def parse_frame(frame: bytes) -> dict:
    """Decode one STX..ETX frame (e.g. a panel response). Never raises."""
    res: dict = {"raw": frame, "ok": False}
    if len(frame) < 8 or frame[0] != STX or frame[-1] != ETX:
        res["error"] = "not an STX..ETX frame"
        return res
    core, chk_txt = frame[1:-3], frame[-3:-1]
    res["type"] = core[:2].decode("latin-1")
    payload = core[4:]
    res["payload"] = payload
    try:
        res["len_ok"] = int(core[2:4], 16) == len(payload)
        res["chk_ok"] = int(chk_txt, 16) == checksum(core)
    except ValueError:
        res["error"] = "non-hex LEN/CHK"
        return res
    res["ok"] = res["len_ok"] and res["chk_ok"]
    return res


def split_frames(data: bytes) -> list[bytes]:
    """Extract all complete STX..ETX frames from a byte stream."""
    frames, pos = [], 0
    while True:
        s = data.find(bytes([STX]), pos)
        e = data.find(bytes([ETX]), s + 1) if s >= 0 else -1
        if s < 0 or e < 0:
            return frames
        frames.append(data[s:e + 1])
        pos = e + 1


def pretty(data: bytes) -> str:
    """Human-readable form: <STX>7F020A..<ETX>."""
    names = {STX: "<STX>", ETX: "<ETX>", CR: "<CR>", NUL: "<NUL>"}
    return "".join(names.get(b, chr(b) if 32 <= b < 127 else f"<{b:02X}>") for b in data)


def hexdump(data: bytes) -> str:
    return data.hex(" ").upper()


# ------------------------------------------------------------ class ----------

class EltzCom:
    """RS-485 link to ETLZ panel(s).

    Usage:
        with EltzCom("COM12") as panel:
            panel.add_alpha_frame()
            panel.send_text([(FIELD_LINE1, "LINKA 5"), (FIELD_LINE2, "CENTRUM")])
            panel.refresh_screen()
    """

    def __init__(self, port: str, baudrate: int = BAUDRATE, listen: float = DEFAULT_LISTEN,
                 strip_echo: bool = True, verbose: bool = True):
        self.port = port
        self.baudrate = baudrate
        self.listen = listen            # default wait for a response after each frame
        self.strip_echo = strip_echo    # drop own frame if the adapter echoes TX
        self.verbose = verbose
        self.ser: serial.Serial | None = None
        self.log: list[tuple[float, str, bytes]] = []   # (time, "TX"/"RX", data)

    # --- line ---------------------------------------------------------------
    def open(self) -> "EltzCom":
        # serial_for_url also accepts "loop://" (tests) and "socket://ip:port"
        self.ser = serial.serial_for_url(
            self.port, baudrate=self.baudrate, bytesize=BYTESIZE,
            parity=PARITY, stopbits=STOPBITS, timeout=READ_TIMEOUT)
        self._say(f"Opened {self.port} at {self.baudrate} Bd 8N1")
        return self

    def close(self) -> None:
        if self.ser is not None:
            self.ser.close()
            self.ser = None
            self._say(f"Closed {self.port}")

    @property
    def is_open(self) -> bool:
        return self.ser is not None and self.ser.is_open

    def __enter__(self) -> "EltzCom":
        return self.open()

    def __exit__(self, *exc) -> None:
        self.close()

    # --- low level ----------------------------------------------------------
    def send_raw(self, frame: bytes, listen: float | None = None) -> bytes:
        """Send any bytes, then listen for `listen` seconds.
        Returns the received bytes (b"" if the panel does not answer)."""
        if not self.is_open:
            raise RuntimeError("line is not open - call open() first")
        self.ser.reset_input_buffer()
        self.ser.write(frame)
        self.ser.flush()
        self.log.append((time.time(), "TX", frame))
        self._say(f"TX {pretty(frame)}\n   {hexdump(frame)}")
        reply = self.receive(self.listen if listen is None else listen, echo=frame)
        return reply

    def receive(self, seconds: float, echo: bytes = b"") -> bytes:
        """Read everything arriving within `seconds`. Leading `echo` is removed."""
        buf = bytearray()
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            buf += self.ser.read(256)
        reply = bytes(buf)
        if self.strip_echo and echo and reply.startswith(echo):
            reply = reply[len(echo):]
        if reply:
            self.log.append((time.time(), "RX", reply))
            self._say(f"RX {pretty(reply)}\n   {hexdump(reply)}")
            for f in split_frames(reply):
                p = parse_frame(f)
                self._say(f"   frame type={p.get('type')} ok={p['ok']} payload={p.get('payload')!r}")
        elif seconds > 0:
            self._say("   (no response)")
        return reply

    # --- messages -----------------------------------------------------------
    def send_command(self, code: str | bytes, listen: float | None = None) -> bytes:
        return self.send_raw(build_command(code), listen)

    def add_alpha_frame(self, listen: float | None = None) -> bytes:
        """7F 02 0A - AddAlphaFrame (clears the panel)."""
        return self.send_command(CMD_ADD_ALPHA_FRAME, listen)

    def refresh_screen(self, listen: float | None = None) -> bytes:
        """7F 02 08 - RefreshScreen."""
        return self.send_command(CMD_REFRESH_SCREEN, listen)

    def send_text(self, fields: Sequence[tuple[str, str]] | str, sep: bytes = SEP_CR,
                  encoding: str = TEXT_ENCODING, listen: float | None = None) -> bytes:
        """7E text message. `fields` is a list of (field, text) pairs, or a plain
        string which is sent as single-line field "Kier"."""
        if isinstance(fields, str):
            fields = [(FIELD_SINGLE, fields)]
        return self.send_raw(build_text(fields, sep, encoding), listen)

    # --- misc ---------------------------------------------------------------
    def _say(self, msg: str) -> None:
        if self.verbose:
            print(msg)


# ------------------------------------------------------------ self test ------

def selftest() -> bool:
    """Check the builder against frames captured from a real R&G controller."""
    captured = {
        "": "\x027E06Kier\r\r87\x03",
        "0": "\x027E07Kier\r0\rB8\x03",
        "0000": "\x027E0AKier\r0000\r52\x03",
        "0000000000": "\x027E10Kier\r0000000000\r62\x03",
        "0000000000000": "\x027E13Kier\r0000000000000\rF5\x03",
    }
    ok = True
    for text, exp in captured.items():
        got = build_text([(FIELD_SINGLE, text)])
        good = got == exp.encode("latin-1") and parse_frame(got)["ok"]
        ok &= good
        print(f"{'OK  ' if good else 'FAIL'} {pretty(got)}")
    for name, code in (("AddAlphaFrame", CMD_ADD_ALPHA_FRAME), ("RefreshScreen", CMD_REFRESH_SCREEN)):
        print(f"     {name:14} {pretty(build_command(code))}   {hexdump(build_command(code))}")
    return ok


if __name__ == "__main__":
    raise SystemExit(0 if selftest() else 1)
