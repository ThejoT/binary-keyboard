# Binary Keyboard

A 3-key macro pad with a tiny OLED screen that teaches binary. It has two modes: a timed game where you convert numbers to binary, and a keyboard where you type words one binary letter at a time.

Built with an Arduino Nano, a 0.91" OLED and three mechanical key switches in a wooden case.

## Demo

_Photos coming soon._

## How it works

| Key | Tap | Hold 1 second |
|---|---|---|
| Key 1 | type a **0** | — |
| Key 2 | type a **1** | — |
| Key 3 | **Enter** | back to the menu |

The menu shows the saved high score. Key 1 starts the game, Key 2 opens the keyboard.

### Game mode

1. A number appears on the screen, for example **5**.
2. Type it in binary (`101`) and press Enter before the timer bar runs out.
3. A correct answer scores a point. A wrong answer or running out of time costs one of your 3 lives, and the screen shows the right answer.
4. Every 3 points the numbers get bigger, from 3 bits (1–7) up to 8 bits (1–255), with a little more time for each extra bit.
5. The high score is saved in the Nano's EEPROM, so it survives unplugging.

### Keyboard mode

Each letter is its position in the alphabet, typed in binary and confirmed with Enter.

| Letter | Number | Binary |
|---|---|---|
| A | 1 | `1` |
| B | 2 | `10` |
| H | 8 | `1000` |
| I | 9 | `1001` |
| Z | 26 | `11010` |

- Enter with nothing typed adds a space.
- `11011` (27) deletes the last letter.
- The bottom line previews the current letter before you press Enter.

## Hardware

| Part | Qty |
|---|---|
| Arduino Nano | 1 |
| 0.91" 128×32 OLED (SSD1306, I2C) | 1 |
| Mechanical key switches + keycaps | 3 |
| Breadboard and jumper wires | — |
| Wooden case | 1 |

## Wiring

| Component | Pin | Arduino Nano |
|---|---|---|
| OLED | GND | GND |
| OLED | VCC | 5V |
| OLED | SCK | A5 |
| OLED | SDA | A4 |
| Key 1 | one leg | D2 |
| Key 2 | one leg | D3 |
| Key 3 | one leg | D4 |
| All keys | other leg | GND |

The keys use the Nano's internal pull-up resistors (`INPUT_PULLUP`), so no extra resistors are needed. A pressed key reads `LOW`.

## Code

| Folder | What it does |
|---|---|
| `binary_keyboard/` | The full project: menu, game and keyboard modes. |
| `oled_test/` | Hardware check: scans the I2C bus for the screen and prints "It works!" on it. |

Required libraries (install from the Arduino Library Manager):
- Adafruit SSD1306
- Adafruit GFX Library

### Uploading

1. In the Arduino IDE, select **Tools → Board → Arduino Nano**.
2. Under **Tools → Processor**, choose **ATmega328P** or **ATmega328P (Old Bootloader)**. If an upload fails with "not in sync", switch to the other one.
3. Select the right **Port** and upload `oled_test` first to confirm the screen works, then `binary_keyboard`.

## What I learned

- How binary place values work, by building a game around them.
- Wiring an I2C display and debugging it with a bus scanner.
- Reading buttons reliably with debouncing and telling a tap apart from a long press.
- Fixing Nano upload errors caused by the bootloader setting.
