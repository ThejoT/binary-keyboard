// OLED test for a 0.91" 128x32 SSD1306 screen (I2C)
// Wiring: GND -> GND, VCC -> 5V, SCK -> A5, SDA -> A4
//
// Needs two libraries (Sketch > Include Library > Manage Libraries):
//   "Adafruit SSD1306" and "Adafruit GFX Library"
//
// Open the Serial Monitor at 9600 baud to see the results.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 32, &Wire, -1);

void setup() {
  Serial.begin(9600);
  Wire.begin();
  delay(500);

  // Step 1: look for anything connected on I2C
  Serial.println("Scanning for I2C devices...");
  byte found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found device at 0x");
      Serial.println(addr, HEX);
      found = addr;
    }
  }

  if (found == 0) {
    Serial.println("NOTHING found. Check wiring (SDA->A4, SCK->A5, VCC->5V, GND->GND).");
    Serial.println("If wiring is right, the screen may be damaged.");
    return;
  }

  // Step 2: try to draw on the screen
  if (!display.begin(SSD1306_SWITCHCAPVCC, found)) {
    Serial.println("Found something, but the screen would not start.");
    return;
  }

  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 8);
  display.println("It works!");
  display.display();
  Serial.println("Screen started - you should see 'It works!'");
}

void loop() {
}
