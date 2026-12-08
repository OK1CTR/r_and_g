#!/usr/bin/env python3
"""
TestEltz003 - scan of unknown 7F commands.

For every code in CODE_FIRST..CODE_LAST one step() is done:
  1. baseline: AddAlphaFrame, text = the code itself (e.g. "1C"), RefreshScreen
     -> the panel shows which code is being tested,
  2. the unknown command  <STX>7F 02 <code> CHK <ETX>,
  3. optionally RefreshScreen again (some commands may need it),
  4. watch the panel for the rest of PERIOD.

Port, listen time and separator are taken from TestEltz001.py.
Every line is also appended to LOG_FILE so the results are not lost.

    python TestEltz003.py            # uses PORT from TestEltz001.py
    python TestEltz003.py COM5       # overrides the port
    python TestEltz003.py loop://    # dry run without hardware

STEP_MODE = True waits for Enter after each code; anything typed before Enter
is stored in the log as a note (e.g. "panel blinked").
Ctrl+C stops and prints the code to resume from.

WARNING: unknown commands may reconfigure the panel or write to its flash.
If the panel gets stuck, power-cycle it.
"""

import sys
import time
from pathlib import Path

from EltzCom import EltzCom
from TestEltz001 import PORT, LISTEN, SEP

# ------------------------------------------------------------ settings -------
CODE_FIRST = 0x00     # first command code (inclusive)
CODE_LAST = 0xFF      # last command code (inclusive)
SKIP = set()          # codes to leave out, e.g. {0x08, 0x0A} (already known)
RAW_BYTE = False      # False: code as 2 ASCII hex digits ("0A", works for known
                      #        commands); True: code as one raw byte
PARAM = b""           # extra bytes appended after the code (LEN adapts), e.g. b"01"
FIELD = "Linia"       # field used for the baseline text
REFRESH_AFTER = True  # send RefreshScreen after the unknown command
PERIOD = 3.0          # s per code (automatic mode)
STEP_MODE = False     # True = wait for Enter after each code (and take a note)
VERBOSE = False       # True = also print full TX/RX frames from EltzCom
LOG_FILE = Path(__file__).resolve().parent.parent / ".ai" / "scan_7F_log.txt"  # project .ai
# -----------------------------------------------------------------------------

KNOWN = {0x08: "RefreshScreen", 0x0A: "AddAlphaFrame"}


def command_payload(code: int) -> bytes:
    """Payload of the tested 7F frame."""
    head = bytes([code]) if RAW_BYTE else b"%02X" % code
    return head + PARAM


def step(p: EltzCom, code: int) -> bytes:
    """One test step. Returns everything the panel answered (usually b"")."""
    rx = p.add_alpha_frame()
    time.sleep(0.1)
    rx += p.send_text([(FIELD, f"{code:02X}")], sep=SEP)
    time.sleep(0.1)
    rx += p.refresh_screen()
    time.sleep(0.5)                       # let the baseline be visible

    rx += p.send_command(command_payload(code))   # bytes -> sent as is

    if REFRESH_AFTER:
        time.sleep(0.1)
        rx += p.refresh_screen()
    return rx


def log(line: str) -> None:
    print(line)
    LOG_FILE.parent.mkdir(exist_ok=True)
    with LOG_FILE.open("a", encoding="utf-8") as f:
        f.write(line + "\n")


def main() -> None:
    port = sys.argv[1] if len(sys.argv) > 1 else PORT
    codes = [c for c in range(CODE_FIRST, CODE_LAST + 1) if c not in SKIP]
    mode = "raw byte" if RAW_BYTE else "ASCII hex"
    log(f"\n=== {time.strftime('%Y-%m-%d %H:%M:%S')}  port {port}  7F scan "
        f"0x{CODE_FIRST:02X}..0x{CODE_LAST:02X} ({len(codes)} codes), {mode}, "
        f"param={PARAM!r}, refresh_after={REFRESH_AFTER}")
    if not STEP_MODE:
        print(f"Approx. {len(codes) * PERIOD / 60:.1f} min. Ctrl+C to stop.\n")

    last = None
    with EltzCom(port, listen=LISTEN, verbose=VERBOSE) as panel:
        try:
            for code in codes:
                t_start = time.monotonic()
                last = code
                frame_payload = command_payload(code)
                rx = step(panel, code)
                line = (f"0x{code:02X}  payload {frame_payload!r:10}"
                        f"{'  [' + KNOWN[code] + ']' if code in KNOWN else ''}"
                        + (f"  RX: {rx.hex(' ').upper()}" if rx else ""))
                if STEP_MODE:
                    print(line)
                    note = input("   note (Enter = next): ").strip()
                    log(line + (f"  NOTE: {note}" if note else ""))
                else:
                    log(line)
                    time.sleep(max(0.0, t_start + PERIOD - time.monotonic()))
        except KeyboardInterrupt:
            if last is None:
                print("\nStopped before the first code.")
            else:
                log(f"Stopped after 0x{last:02X}. Resume with CODE_FIRST = 0x{last + 1:02X}")
    print(f"\nLog: {LOG_FILE}")


if __name__ == "__main__":
    main()
