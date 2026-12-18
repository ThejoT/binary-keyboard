// Binary Keyboard
// A 3-key macro pad with a 0.91" OLED that teaches binary.
//
//   Key 1 (D2) = type a 0
//   Key 2 (D3) = type a 1
//   Key 3 (D4) = ENTER (tap)  /  back to menu (hold 1 second)
//
// Two modes:
//   GAME      - the screen shows a number; type it in binary before time runs out.
//   KEYBOARD  - type letters in binary (A = 1, B = 10, C = 11 ... Z = 11010).
//
// Wiring:
//   OLED GND -> GND, VCC -> 5V, SCK -> A5, SDA -> A4
//   Each key: one leg to its D pin, other leg to GND
//
// Libraries (Sketch > Include Library > Manage Libraries):
//   "Adafruit SSD1306" and "Adafruit GFX Library"

#include <Wire.h>
#include <EEPROM.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---- Pins ----
#define KEY_ZERO  2
#define KEY_ONE   3
#define KEY_ENTER 4

// ---- Screen ----
#define SCREEN_W 128
#define SCREEN_H 32
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

// ---- Key events ----
#define EV_NONE   -1
#define EV_ZERO    0
#define EV_ONE     1
#define EV_ENTER   2
#define EV_HOLD    3   // Enter held down for 1 second

#define DEBOUNCE_MS 30
#define HOLD_MS     1000

const byte keyPins[3] = {KEY_ZERO, KEY_ONE, KEY_ENTER};
bool keyState[3] = {HIGH, HIGH, HIGH};
unsigned long keyChanged[3] = {0, 0, 0};
unsigned long enterDownAt = 0;
bool holdFired = false;

// ---- Modes ----
#define MODE_MENU     0
#define MODE_GAME     1
#define MODE_KEYBOARD 2
byte mode = MODE_MENU;

// ---- What the player is typing ----
#define MAX_BITS 8
byte typedValue = 0;   // the number built from the bits typed so far
byte typedCount = 0;   // how many bits have been typed

// ---- Game ----
int target = 0;
byte gameBits = 3;            // the target fits in this many bits (gets harder)
int score = 0;
byte lives = 3;
int highScore = 0;
unsigned long roundStart = 0;
unsigned long timeLimit = 0;

// ---- Keyboard mode ----
#define TEXT_MAX 42           // two lines of 21 characters
char text[TEXT_MAX + 1];
byte textLen = 0;

// =====================================================================

void setup() {
  for (byte i = 0; i < 3; i++) {
    pinMode(keyPins[i], INPUT_PULLUP);   // pressed = LOW
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    // Screen not found: blink the Nano's built-in LED forever
    pinMode(LED_BUILTIN, OUTPUT);
    while (true) {
      digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
      delay(200);
    }
  }
  display.setTextColor(SSD1306_WHITE);

  EEPROM.get(0, highScore);
  if (highScore < 0 || highScore > 9999) highScore = 0;   // first run: memory is blank

  randomSeed(analogRead(A0));
  text[0] = '\0';
}

void loop() {
  int ev = readKeys();

  if (mode == MODE_MENU)          menuLoop(ev);
  else if (mode == MODE_GAME)     gameLoop(ev);
  else if (mode == MODE_KEYBOARD) keyboardLoop(ev);
}

// =====================================================================
// Keys

// Returns one event per key press (EV_ZERO, EV_ONE, EV_ENTER, EV_HOLD) or EV_NONE.
int readKeys() {
  unsigned long now = millis();
  int ev = EV_NONE;

  for (byte i = 0; i < 3; i++) {
    bool s = digitalRead(keyPins[i]);
    if (s != keyState[i] && now - keyChanged[i] > DEBOUNCE_MS) {
      keyState[i] = s;
      keyChanged[i] = now;

      if (i < 2) {
        if (s == LOW && ev == EV_NONE) ev = i;          // 0 or 1: fire on press
      } else {
        if (s == LOW) {                                   // Enter pressed
          enterDownAt = now;
          holdFired = false;
        } else if (!holdFired && ev == EV_NONE) {         // Enter released (short tap)
          ev = EV_ENTER;
        }
      }
    }
  }

  // Enter held long enough
  if (keyState[2] == LOW && !holdFired && now - enterDownAt > HOLD_MS) {
    holdFired = true;
    ev = EV_HOLD;
  }
  return ev;
}

void clearTyped() {
  typedValue = 0;
  typedCount = 0;
}

// Add one bit (0 or 1) to the end of what's been typed
void addBit(byte b) {
  if (typedCount >= MAX_BITS) return;
  typedValue = (typedValue << 1) | b;
  typedCount++;
}

// Print the typed bits, e.g. "1011_"
void printTyped() {
  for (byte i = 0; i < typedCount; i++) {
    byte bit = (typedValue >> (typedCount - 1 - i)) & 1;
    display.print(bit);
  }
  display.print('_');
}

// Print a number in binary using a fixed number of digits, e.g. 5 in 4 bits = "0101"
void printBinary(int value, byte digits) {
  for (int i = digits - 1; i >= 0; i--) {
    display.print((value >> i) & 1);
  }
}

// =====================================================================
// Menu

void menuLoop(int ev) {
  if (ev == EV_ZERO) startGame();
  if (ev == EV_ONE)  startKeyboard();

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(22, 0);
  display.print("BINARY KEYBOARD");
  display.setCursor(0, 12);
  display.print("Key 1: Game");
  display.setCursor(0, 22);
  display.print("Key 2: Keyboard");
  display.setCursor(98, 22);
  display.print("HI");
  display.print(highScore);
  display.display();
}

// =====================================================================
// Game

void startGame() {
  mode = MODE_GAME;
  score = 0;
  lives = 3;
  gameBits = 3;
  newRound();
}

void newRound() {
  clearTyped();
  target = random(1, 1 << gameBits);        // 1 .. (2^bits - 1)
  timeLimit = 4000 + gameBits * 1500UL;     // more bits = more time
  roundStart = millis();
}

void gameLoop(int ev) {
  if (ev == EV_HOLD) { mode = MODE_MENU; return; }
  if (ev == EV_ZERO) addBit(0);
  if (ev == EV_ONE)  addBit(1);

  unsigned long elapsed = millis() - roundStart;

  if (ev == EV_ENTER) {
    if (typedCount > 0 && typedValue == target) {
      score++;
      if (score % 3 == 0 && gameBits < MAX_BITS) gameBits++;   // level up every 3 points
      showMessage("CORRECT!", target, true);
      newRound();
    } else {
      loseLife("WRONG");
    }
    return;
  }

  if (elapsed >= timeLimit) {
    loseLife("TIME UP");
    return;
  }

  drawGame(elapsed);
}

void loseLife(const char* why) {
  lives--;
  showMessage(why, target, false);
  if (lives == 0) {
    gameOver();
  } else {
    newRound();
  }
}

void drawGame(unsigned long elapsed) {
  display.clearDisplay();

  // Top line: score and lives
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("Score ");
  display.print(score);
  display.setCursor(80, 0);
  display.print("Lives ");
  display.print(lives);

  // Big target number
  display.setTextSize(2);
  display.setCursor(0, 10);
  display.print(target);

  // What the player has typed so far
  display.setTextSize(1);
  display.setCursor(56, 14);
  printTyped();

  // Timer bar along the bottom (shrinks as time runs out)
  int barW = map(timeLimit - elapsed, 0, timeLimit, 0, SCREEN_W);
  display.fillRect(0, 29, barW, 3, SSD1306_WHITE);

  display.display();
}

// Show a result for a moment, with the correct answer in binary
void showMessage(const char* msg, int value, bool good) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(msg);
  display.setTextSize(1);
  display.setCursor(0, 22);
  display.print(value);
  display.print(" = ");
  printBinary(value, gameBits);
  display.display();
  delay(good ? 900 : 1600);
}

void gameOver() {
  bool newBest = score > highScore;
  if (newBest) {
    highScore = score;
    EEPROM.put(0, highScore);
  }

  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print("GAME OVER");
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.print("Score ");
  display.print(score);
  display.print(newBest ? "  NEW BEST!" : "");
  display.display();
  delay(2500);

  mode = MODE_MENU;
}

// =====================================================================
// Keyboard mode
//   Type a letter's number in binary, then tap Enter:
//     1 = A, 2 = B ... 26 = Z
//     Enter with nothing typed (or 0) = space
//     27 (11011) = delete last letter
//   Hold Enter = back to menu

char letterFor(byte v) {
  if (v >= 1 && v <= 26) return 'A' + v - 1;
  if (v == 0) return ' ';
  return '?';
}

void startKeyboard() {
  mode = MODE_KEYBOARD;
  clearTyped();
}

void keyboardLoop(int ev) {
  if (ev == EV_HOLD) { mode = MODE_MENU; return; }
  if (ev == EV_ZERO) addBit(0);
  if (ev == EV_ONE)  addBit(1);

  if (ev == EV_ENTER) {
    if (typedValue == 27) {                      // delete
      if (textLen > 0) textLen--;
    } else if (typedValue <= 26) {               // letter or space
      if (textLen == TEXT_MAX) {                 // screen full: scroll left
        memmove(text, text + 1, TEXT_MAX - 1);
        textLen--;
      }
      text[textLen++] = letterFor(typedValue);
    }
    text[textLen] = '\0';
    clearTyped();
  }

  drawKeyboard();
}

void drawKeyboard() {
  display.clearDisplay();
  display.setTextSize(1);

  // The typed text (wraps onto the second line automatically)
  display.setCursor(0, 0);
  display.print(text);

  // Bottom line: bits typed so far and what they mean
  display.setCursor(0, 24);
  printTyped();
  display.print(" = ");
  display.print(typedValue);
  display.print(" ");
  if (typedValue == 27)      display.print("DEL");
  else if (typedValue <= 26) display.print(letterFor(typedValue));
  else                       display.print("?");

  display.display();
}
