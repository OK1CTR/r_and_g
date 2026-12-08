#!/usr/bin/env python3
"""
TestEltz001 - first test of an ETLZ panel: AddAlphaFrame, text, RefreshScreen.

Edit the SETTINGS and the sequence in run(). Each line of run() is one step,
so commands can be commented out, duplicated, reordered or delayed freely.

    python TestEltz001.py            # uses PORT below
    python TestEltz001.py COM5       # overrides the port
    python TestEltz001.py loop://    # dry run without hardware (shows echo)
"""

import sys
import time

from EltzCom import (EltzCom, FIELD_SINGLE, FIELD_LINE1, FIELD_LINE2,
                     SEP_CR, SEP_NUL)

# ------------------------------------------------------------ settings -------
PORT = "COM12"
LISTEN = 0.3          # s to wait for a panel response after each frame

SINGLE = "5"
LINE1 = "LINKA 5"
LINE2 = "HLAVNI NADRAZI"
SEP = SEP_CR          # try SEP_NUL as in matyas.txt (SEP_CR)
# -----------------------------------------------------------------------------


def run(p: EltzCom) -> None:
    p.add_alpha_frame()
    time.sleep(0.1)

    # Variant A: both lines in one message (matyas.txt)
    # p.send_text([(FIELD_LINE1, LINE1), (FIELD_LINE2, LINE2)], sep=SEP)

    # Variant B: one message per line
    # p.send_text([(FIELD_LINE1, LINE1)], sep=SEP)
    # p.send_text([(FIELD_LINE2, LINE2)], sep=SEP)

    # Variant C: single-line panel
    p.send_text([("Linia", "\x01\x01\x01")], sep=SEP)

    time.sleep(0.1)
    p.refresh_screen()

    # Other experiments:
    # p.send_command("0A")          # any 7F command, sent as ASCII hex digits
    # p.send_command(b"\x0A")       # ... or as a raw byte
    # p.send_raw(b"\x02...\x03")    # completely hand-made frame
    # p.receive(2.0)                # just listen for 2 s


def main() -> None:
    port = sys.argv[1] if len(sys.argv) > 1 else PORT
    with EltzCom(port, listen=LISTEN) as panel:
        run(panel)
        rx = [d for _, kind, d in panel.log if kind == "RX"]
        print(f"\nDone: {sum(k == 'TX' for _, k, _ in panel.log)} frames sent, "
              f"{len(rx)} responses received.")


if __name__ == "__main__":
    main()
