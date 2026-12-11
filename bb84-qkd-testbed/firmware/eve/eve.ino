/*
 * BB84 -- 3-BOARD VERSION: EVE (physical intercept-resend relay).
 * Split-edge layout + ROTATABLE OLED.
 *
 * OLED ON THE BREADBOARD, ROTATED 90 DEGREES:
 *   Plugged in flat, the OLED's 4-pin header would land in one connected
 *   breadboard row and short 3V3 to GND. The module is mounted sideways so
 *   each pin gets its own row, and OLED_ROTATION rotates everything drawn so
 *   the text reads upright.
 *     OLED_ROTATION 1  -> module rotated 90 deg clockwise
 *     OLED_ROTATION 3  -> module rotated 90 deg counter-clockwise
 *     OLED_ROTATION 0  -> normal horizontal module
 *
 * OLED wiring (each pin in its own row, then jumpers):
 *   VCC -> 3V3   GND -> GND   SDA -> D18   SCL -> D19
 *
 * PIN LAYOUT (split across the two edges -- keeps the laser and the
 * phototransistor pointing off OPPOSITE edges = anti-crosstalk):
 *   VIN-side edge : LASER to Bob -- TX=D13 + PN2222, powered from VIN (5V), GND.
 *   3V3-side edge : PHOTOTRANSISTOR from Alice -- RX=GPIO16 (RX2) + 20k pulldown,
 *                   collector to 3V3;  OLED;  BUTTON D4.
 *
 * Button D4 = step interception fraction f: 0 -> 25 -> 50 -> 75 -> 100 %.
 *
 * MODELING NOTE:
 *   Eve physically receives a classical byte, so she COULD read it perfectly --
 *   a classical relay has no no-cloning limit. To faithfully MODEL a quantum
 *   eavesdropper, when Eve "attacks" a qubit she throws that unfair knowledge
 *   away: she picks a random basis, only learns the bit if her basis matches,
 *   and re-emits in HER basis with HER result. That self-imposed rule is what
 *   regenerates the ~25%-per-fully-tapped-qubit disturbance -- the real
 *   signature of intercept-resend.
 *
 *   With probability f she attacks; with probability (1 - f) she relays the
 *   pulse untouched. So induced QBER ~ 0.25 * f.
 */
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define RX_PIN 16          // 3V3-side edge: phototransistor (from Alice)
#define TX_PIN 13          // VIN-side edge: laser (to Bob)
#define BTN 4              // 3V3-side edge
#define OLED_ADDR 0x3C
#define OLED_ROTATION 3    // 1 / 3 = module rotated 90 deg (CW / CCW); 0 = flat
Adafruit_SSD1306 display(128, 64, &Wire, -1);

int fSteps[] = {0, 25, 50, 75, 100};
int fIdx = 4;              // start at 100% so the disturbance is obvious
int f() { return fSteps[fIdx]; }
int lastBtn = HIGH; unsigned long tBtn = 0;
long roundNum = 0; int lastAttacked = 0, lastLen = 0;

void showStatus() {
  display.clearDisplay(); display.setTextColor(SSD1306_WHITE);
  if (OLED_ROTATION == 1 || OLED_ROTATION == 3) {
    // ---- portrait layout: 64 wide x 128 tall ----
    display.setTextSize(2); display.setCursor(2, 0);  display.println("EVE");
    display.setTextSize(1);
    display.setCursor(0, 26); display.print("f: "); display.print(f()); display.println("%");
    display.setCursor(0, 44); display.print("Rnd "); display.println(roundNum);
    display.setCursor(0, 62); display.println("Attacked:");
    display.setCursor(0, 74); display.print(" "); display.print(lastAttacked);
    display.print("/"); display.println(lastLen);
    display.setCursor(0, 100); display.println(f() == 0 ? "passive" : "disturb");
  } else {
    // ---- landscape layout: 128 wide x 64 tall ----
    display.setTextSize(2); display.setCursor(0, 0); display.println("EVE");
    display.setTextSize(1); display.setCursor(0, 22);
    display.print("Intercept: "); display.print(f()); display.println("%");
    display.print("Round: ");     display.println(roundNum);
    display.print("Attacked: ");  display.print(lastAttacked); display.print("/"); display.println(lastLen);
    display.setCursor(0, 56); display.print(f() == 0 ? "(passive relay)" : "(disturbing)");
  }
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  pinMode(TX_PIN, OUTPUT);
  Serial2.begin(600, SERIAL_8N1, RX_PIN, TX_PIN);   // RX from Alice, TX to Bob
  Wire.begin(18, 19);
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);
  display.setRotation(OLED_ROTATION);
  randomSeed(esp_random());
  showStatus();
  Serial.println("Eve relay ready. D4 = step interception fraction.");
}

void buttons() {
  int b = digitalRead(BTN);
  if (b == LOW && lastBtn == HIGH && millis() - tBtn > 250) {
    tBtn = millis(); fIdx = (fIdx + 1) % 5;
    Serial.print("intercept f = "); Serial.print(f()); Serial.println("%");
    showStatus();
  }
  lastBtn = b;
}

void loop() {
  buttons();
  if (Serial2.available()) {
    String line = Serial2.readStringUntil('\n'); line.trim();
    if (line.length() >= 1 && line.charAt(0) == 'Q') {
      String q = line.substring(1);
      String out = "Q"; int attacked = 0, ff = f();
      for (int i = 0; i < q.length(); i++) {
        int s = q.charAt(i) - '0';
        if (s < 0 || s > 3) { out += q.charAt(i); continue; }     // pass odd bytes through
        if ((int)random(100) < ff) {                              // ATTACK this qubit
          int inB = s / 2, inBit = s % 2;
          int eB = random(2);
          int eBit = (eB == inB) ? inBit : random(2);             // quantum-rule measurement
          out += (char)('0' + (eB * 2 + eBit));                   // re-emit in Eve's basis/result
          attacked++;
        } else {
          out += (char)('0' + s);                                 // faithful relay
        }
      }
      Serial2.println(out);                                       // forward to Bob
      roundNum++; lastAttacked = attacked; lastLen = q.length();
      showStatus();
      Serial.print("relayed round "); Serial.print(roundNum);
      Serial.print(", attacked "); Serial.print(attacked); Serial.print("/"); Serial.println(q.length());
    }
  }
}
