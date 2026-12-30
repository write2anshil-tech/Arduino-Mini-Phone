# Arduino 2.4" Touchscreen Pocket OS

An unlicensed, editable feature-phone-style UI for **Arduino Uno R3** and a **2.4-inch MCUFRIEND resistive touchscreen** (ILI9341, `0x9341`, 240x320).

- **Author:** Anshil Rao
- **Code assistance:** Gemini AI
- **License:** Free to edit (no copyright notice in source)

## Hardware & Pins

- **MCU:** Arduino Uno R3
- **Display:** 2.4" TFT LCD shield (`MCUFRIEND_kbv`, `TFT_ID 0x9341`)
- **Touchscreen (shared bus):**
  - `XP`: `7`
  - `XM`: `A1`
  - `YP`: `A2`
  - `YM`: `6`
  - Calibration bounds: `TS_LEFT = 906`, `TS_RT = 201`, `TS_TOP = 938`, `TS_BOT = 208`
  - Pressure range: `MIN_P = 120`, `MAX_P = 950`

## Libraries

- `MCUFRIEND_kbv.h`
- `Adafruit_GFX.h`
- `TouchScreen.h`
- `EEPROM.h`
- `avr/pgmspace.h`
- `ctype.h`

## Screens & Features

- **LOCK:** 4-digit PIN entry with clear and error states.
- **HOME:** Two-page launcher (`PHONE`, `CONT`, `MSG`, `CALC`, `TIMER`, `SET`, `NOTE`, `TASK`), plus a `PAINT` shortcut, preview box, and clear action.
- **PHONE:** Dialpad with call/end toggle.
- **CONT:** 3 editable contacts (name QWERTY/symbol editor + numeric keypad) with direct-call handoff to `PHONE`.
- **MSG:** 3 canned message rows (`MOM`, `BANK`, `HOME`) with selection highlighting.
- **CALC:** Integer calculator (`+`, `-`, `*`, `/`, `C`, `=`).
- **TIMER:** Countdown timer with keypad entry, `ACK`, `PAUS`, `RST`, and `GO`.
- **NOTE:** 100-character notepad with QWERTY/symbol input, shift toggle, space, backspace, and save.
- **TASK:** Power mode selectors (`PERF`, `BAL`, `SAVE`), signal bar cycling, network generation (`2G`–`5G`), and VoLTE toggle.
- **SET:** Wallpapers (`FLAT`, `GRID`, `DOTS`, `BAND`), accent colors, custom/advanced wallpaper composer (`ADV WALL`), 12h/24h toggle, clock editor, and PIN settings.
- **PAINT:** 30x36 nibble-packed canvas (`540` bytes) with a 7-color palette bar.

## EEPROM Layout

Guarded by `EE_MAGIC` (`0x64`):

| Address | Size / Notes | Purpose |
| :--- | :--- | :--- |
| `0` (`EE_MAGIC`) | 1 byte | Initialization marker (`0x64`) |
| `1` (`EE_PIN`) | 4 bytes | 4-digit PIN |
| `5` (`EE_12H`) | 1 byte | 12-hour clock flag |
| `6` (`EE_WALL`) | 1 byte | Wallpaper index & accent |
| `7` (`EE_NOTE`) | 100 bytes | Saved note buffer |
| `108` (`EE_NET`) | 1 byte | Signal, generation, VoLTE |
| `109` (`EE_CLK`) | 3 bytes | Clock storage (`+1` hr, `+2` min) |
| `112` (`EE_CWALL`) | 1 byte | Custom wallpaper flags/pattern |
| `124` (`EE_PAINT`) | 540 bytes | Packed 30x36 paint canvas |
| `664` (`EE_CONT`) | 3 x 22 bytes | Contact names and numbers |

## Known Gaps in Pasted Snippet

- The file is truncated inside `SUB_PIN` (`savePi...`).
- `newPinBuf` is not visibly written during `SUB_PIN` digit presses, so verify PIN entry populates `newPinBuf` before saving.
- `setup()` and `loop()` are outside the pasted excerpt.
