/*
 * OPTICAL LINK -- RECEIVER with OLED, two-board laser version.
 *
 * Reads lines arriving over Serial2 (RX2 = GPIO16) from the phototransistor,
 * prints them to USB serial, and shows the latest line on an SSD1306 OLED.
 *
 * Wiring -- all on the 3V3 side of the board:
 *   phototransistor collector -> 3V3
 *   phototransistor emitter   -> RX2 (GPIO16)  AND  -> 10k -> GND
 *   OLED VCC -> 3V3       OLED GND -> GND
 *   OLED SDA -> D18 (GPIO18)    OLED SCL -> D19 (GPIO19)
 *
 * Libraries (Arduino Library Manager): "Adafruit SSD1306" and "Adafruit GFX".
 * Screen: 128x64 SSD1306 at I2C address 0x3C.
 * Serial2 baud (600) must match the sender.
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
  Serial.begin(115200);
  Serial2.begin(600, SERIAL_8N1, 16, -1);   // RX2 (16) reads the phototransistor; no TX needed
  Wire.begin(18, 19);                         // I2C on SDA = D18, SCL = D19

  // The 'false' tells the library NOT to re-init I2C on the default pins (21/22);
  // we already started it on 18/19 just above.
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false)) {
    Serial.println("OLED not found -- check wiring / address (try 0x3D).");
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Optical RX ready");
  display.println("waiting for light...");
  display.display();

  Serial.println("Optical receiver ready -- RX on GPIO16, OLED I2C on D18/D19.");
}

void loop() {
  if (Serial2.available()) {
    String line = Serial2.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      Serial.println("got: " + line);

      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(0, 0);
      display.println("Received:");
      display.setTextSize(2);
      display.setCursor(0, 22);
      display.println(line);
      display.display();
    }
  }
}
