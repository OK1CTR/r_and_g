#!/usr/bin/env python3
"""
TestEltz002 - character scan: for every code in CODE_FIRST..CODE_LAST send
AddAlphaFrame, a 1-character text, RefreshScreen, then wait for the next period.

Port, listen time and separator are taken from TestEltz001.py.
The character is sent as the raw byte with the given code (latin-1 1:1 mapping),
so the code printed on the console is exactly the byte the panel gets.

    python TestEltz002.py            # uses PORT from TestEltz001.py
    python TestEltz002.py COM5       # overrides the port
    python TestEltz002.py loop://    # dry run without hardware

Ctrl+C stops the scan and prints the last code sent (to resume via CODE_FIRST).
"""

import sys
import time

from EltzCom import EltzCom, STX, ETX, CR, NUL
from TestEltz001 import PORT, LISTEN, SEP

# ------------------------------------------------------------ settings -------
CODE_FIRST = 0x80     # first character code (inclusive)
CODE_LAST = 0xFF      # last character code (inclusive)
PERIOD = 2.0          # s between two characters
FIELD = "Linia"       # same field as in TestEltz001.py
SKIP = {STX, ETX, CR, NUL}   # codes that would break the frame; set() = send all
VERBOSE = False       # True = also print full TX/RX frames from EltzCom
# -----------------------------------------------------------------------------


def show(p: EltzCom, code: int) -> bytes:
    """One step: AddAlphaFrame, text with one character, RefreshScreen.
    Returns everything the panel answered (usually b"")."""
    rx = p.add_alpha_frame()
    time.sleep(0.1)
    rx += p.send_text([(FIELD, chr(code))], sep=SEP, encoding="latin-1")
    time.sleep(0.1)
    rx += p.refresh_screen()
    return rx


def main() -> None:
    port = sys.argv[1] if len(sys.argv) > 1 else PORT
    codes = [c for c in range(CODE_FIRST, CODE_LAST + 1) if c not in SKIP]
    print(f"Scanning {len(codes)} codes 0x{CODE_FIRST:02X}..0x{CODE_LAST:02X}, "
          f"field {FIELD!r}, period {PERIOD} s (~{len(codes) * PERIOD / 60:.1f} min)\n")

    last = None
    with EltzCom(port, listen=LISTEN, verbose=VERBOSE) as panel:
        t0 = time.monotonic()
        try:
            for n, code in enumerate(codes):
                last = code
                ch = chr(code)
                shown = ch if ch.isprintable() else "."
                rx = show(panel, code)
                print(f"0x{code:02X}  {code:3d}  '{shown}'  (cp1250: "
                      f"{bytes([code]).decode('cp1250', 'replace')!r})"
                      + (f"   RX: {rx.hex(' ').upper()}" if rx else ""))
                # fixed raster: next character exactly PERIOD after the previous one
                time.sleep(max(0.0, t0 + (n + 1) * PERIOD - time.monotonic()))
        except KeyboardInterrupt:
            if last is None:
                print("\nStopped before the first code.")
                return
            print(f"\nStopped after 0x{last:02X} ({last}). "
                  f"Resume with CODE_FIRST = 0x{last + 1:02X}")


if __name__ == "__main__":
    main()
