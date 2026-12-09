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

### Special characters

Codes below the 0x20 ASCII except special control characters needed are used for graphical symbols. Extended ASCII above the 0x80 are almost empty except 0x9C, the stroked L `U+0141` &#x0141;.

| Code (hex) | Code (dec) | Description | Unicode | Overview |
| :--- | :--- | :--- | :--- | :--- |
| `0x01` | 1 | smiling face (not filled) | `U+263A` | &#x263A; |
| `0x04` | 4 | diamond (card suit) | `U+2666` | &#x2666; |
| `0x05` | 5 | club (card suit) | `U+2663` | &#x2663; |
| `0x06` | 6 | spade (card suit) | `U+2660` | &#x2660; |
| `0x07` | 7 | bullet filled | `U+2022` | &#x2022; |
| `0x08` | 8 | bullet empty on filled square | `U+25D8` | &#x25D8; |
| `0x09` | 9 | bullet empty | `U+25CB` | &#x25CB; |
| `0x0A` | 10 | empty | `U+0020` | &#x0020; |
| `0x0B` | 11 | male (gender symbol) | `U+2642` | &#x2642; |
| `0x0C` | 12 | female (gender symbol) | `U+2640` | &#x2640; |
| `0x0E` | 14 | note (two bullets filled joined with a beam) | `U+266B` | &#x266B; |
| `0x0F` | 15 | chip | `U+263C` | &#x263C; |
| `0x10` | 16 | arrow down filled, no line | `U+25BC` | &#x25BC; |
| `0x11` | 17 | arrow up filled, no line | `U+25B2` | &#x25B2; |
| `0x12` | 18 | double arrow filled up and down, joined by line | `U+2195` | &#x2195; |
| `0x13` | 19 | double big exclamation | `U+203C` | &#x203C; |
| `0x14` | 20 | pilcrow sign | `U+00B6` | &#x00B6; |
| `0x15` | 21 | section sign | `U+00A7` | &#x00A7; |
| `0x16` | 22 | thick dash | `U+25AC` | &#x25AC; |
| `0x17` | 23 | double arrow filled up and down, joined by line, underlined | `U+21A8` | &#x21A8; |
| `0x18` | 24 | arrow up filled | `U+2191` | &#x2191; |
| `0x19` | 25 | arrow down filled | `U+2193` | &#x2193; |
| `0x1A` | 26 | arrow right filled | `U+2192` | &#x2192; |
| `0x1B` | 27 | arrow left filled | `U+2190` | &#x2190; |
| `0x1C` | 28 | turned not sign | `U+2319` | &#x2319; |
| `0x1D` | 29 | double arrow filled left and right, joined by line | `U+2194` | &#x2194; |
| `0x1E` | 30 | arrow up filled, no line, small | `U+25B4` | &#x25B4; |
| `0x1F` | 31 | arrow down filled, no line, small | `U+25BE` | &#x25BE; |
