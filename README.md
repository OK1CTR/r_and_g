# R&G LED panels

Support for (vintage) LED information panel(s) by R&G company widely used in public transport vehicles. Just my hobby project.

> **Note:** All information was obtained using the R&G panel type ELTZ 216028-01,
> software version 39p, production 09/2005. Other panel types or firmware
> versions may behave differently.

## Commissioning

Scripts for the first communication with an R&G ETLZ panel and for finding out
its protocol. They are in the [`Commissioning`](Commissioning) folder.

Requirements: Python 3, `pip install pyserial`, a USB-RS485 adapter and a 24 V
supply for the panel. The line runs at 9600 Bd, 8 bits, no parity, 1 stop bit.
Run the scripts from the `Commissioning` folder (they import `EltzCom`).
Every test script takes the port as an optional argument: `COM5`, or `loop://`
for a dry run without hardware.

| Script | Purpose |
| --- | --- |
| [`EltzCom.py`](Commissioning/EltzCom.py) | Communication module: the `EltzCom` class opens and closes the RS-485 line, sends command (`7F`) and text (`7E`) frames, and captures any response. Running it directly checks the frame builder against frames captured from a real controller. |
| [`TestEltz001.py`](Commissioning/TestEltz001.py) | Basic test: `AddAlphaFrame`, a text message, `RefreshScreen`. It holds the shared settings (port, listen time, separator) used by the other tests. |
| [`TestEltz002.py`](Commissioning/TestEltz002.py) | Character scan: sends 1-character texts from a code range every 2 s and prints each character code. |
| [`TestEltz003.py`](Commissioning/TestEltz003.py) | Command scan: tries unknown `7F` command codes, shows the tested code on the panel and logs the results and any replies. |

### Frame format

```
<STX> TYPE LEN PAYLOAD CHK <ETX>
```

- `TYPE`: `7F` = command, `7E` = text.
- `LEN`: payload length as 2 ASCII hex digits.
- `PAYLOAD`: for a command, the code as 2 ASCII hex digits (`0A` = AddAlphaFrame, `08` = RefreshScreen); for text, `field <CR> text <CR>`.
- `CHK`: the low byte of the sum of all bytes from `TYPE` to the end of the payload, as 2 ASCII hex digits.

Known fields: `Kier`, `KierL1`, `KierL2`, `Linia`.
