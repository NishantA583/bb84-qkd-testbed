/*
 * BB84 OVER THE LASER -- Step 1: BOB (qubit receiver) + PAUSE button.
 *
 * Receives each qubit block over the laser and "measures" each qubit: Bob
 * picks a random basis; matching basis gives Alice's bit, mismatched basis
 * gives a coin flip (the simulated collapse). Step 1 just confirms qubits
 * cross intact (valid/total on the OLED).
 *
 * Hardware:
 *   Serial2 RX = GPIO16 (RX2) <- phototransistor.   600 baud.
 *   OLED SSD1306 on SDA=D18, SCL=D19.
 *   BUTTON between D4 (GPIO4) and GND.  Press to pause/resume.

 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
#define BTN 4
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

long blocks = 0;
bool active = true;
int lastBtn = HIGH;
unsigned long lastBtnTime = 0;

void bigStatus(const char* s) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 24);
  display.println(s);
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  Serial2.begin(600, SERIAL_8N1, 16, -1);
  Wire.begin(18, 19);
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);  // keep I2C on 18/19
  randomSeed(esp_random());

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Bob ready");
  display.println("waiting for qubits...");
  display.display();
  Serial.println("Bob ready -- press the button to pause/resume.");
}

void checkButton() {
  int b = digitalRead(BTN);
  if (b == LOW && lastBtn == HIGH && millis() - lastBtnTime > 250) {
    lastBtnTime = millis();
    active = !active;
    if (active) { Serial.println(">> ACTIVE");  bigStatus("Listening"); }
    else        { Serial.println(">> PAUSED");  bigStatus("Paused");
                  while (Serial2.available()) Serial2.read(); }
  }
  lastBtn = b;
}

void loop() {
  checkButton();
  if (!active) { while (Serial2.available()) Serial2.read(); return; }

  if (!Serial2.available()) return;
  String line = Serial2.readStringUntil('\n');
  line.trim();
  if (line.length() < 2 || line.charAt(0) != 'Q') return;

  String q = line.substring(1);
  int n = q.length(), valid = 0;
  String measured = "";
  for (int i = 0; i < n; i++) {
    int sym = q.charAt(i) - '0';
    if (sym < 0 || sym > 3) continue;
    valid++;
    int aBasis = sym / 2, aBit = sym % 2, bBasis = random(2);
    int result = (bBasis == aBasis) ? aBit : random(2);
    measured += String(result);
  }

  blocks++;
  Serial.print("block "); Serial.print(blocks); Serial.print(": ");
  Serial.print(valid); Serial.print("/"); Serial.print(n);
  Serial.print(" ok, measured: "); Serial.println(measured);

  display.clearDisplay();
  display.setTextSize(1); display.setCursor(0, 0);
  display.println("Qubits received:");
  display.setTextSize(2); display.setCursor(0, 18);
  display.print(valid); display.print("/"); display.println(n);
  display.setTextSize(1); display.setCursor(0, 48);
  display.print("blocks: "); display.println(blocks);
  display.display();
}
