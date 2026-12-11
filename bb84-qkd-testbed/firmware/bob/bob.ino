/*
 * BB84 OVER THE LASER -- Part 2: BOB (full protocol + OLED verdict).
 *
 * Quantum channel : laser, Serial2 RX = GPIO16 (RX2), 600 baud.
 * Classical channel: ESP-NOW broadcast.
 * Button D4 = pause/resume.  OLED on SDA=D18, SCL=D19.
 *
 * Per round: receive "Q<chars>" over the laser; require exactly N intact
 * qubits (drop the block otherwise so positions never misalign); measure each
 * in a random basis; send "B<bobBases>" over ESP-NOW; then on Alice's reply
 * "A<aliceBases>|<aliceSift>" compute the QBER and show SECURE vs EAVESDROPPER.
 *
 * QBER above THRESHOLD% = eavesdropper. Bob is never told whether Eve is on --
 * he detects it purely from the error rate.
 */
#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define N 64
#define OLED_ADDR 0x3C
#define BTN 4
#define THRESHOLD 11
Adafruit_SSD1306 display(128, 64, &Wire, -1);

uint8_t bcast[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
int bBasis[N], bResult[N];
bool haveQubits = false;
long roundNum = 0;
bool active = true; int lastBtn = HIGH; unsigned long tBtn = 0;

volatile bool rxFlag = false;
uint8_t rxBuf[260];
volatile int rxLen = 0;

void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (rxFlag) return;
  int l = (len < 259) ? len : 259;
  memcpy(rxBuf, data, l);
  rxLen = l;
  rxFlag = true;
}

void showResult(int sifted, int qber, bool secure) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);  display.print("Round ");     display.println(roundNum);
  display.setCursor(0, 12); display.print("Key bits: ");  display.println(sifted);
  display.setCursor(0, 24); display.print("QBER: ");      display.print(qber); display.println("%");
  display.setTextSize(2);
  display.setCursor(0, 42); display.println(secure ? "SECURE" : "EAVESDROP!");
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  Serial2.begin(600, SERIAL_8N1, 16, -1);
  Wire.begin(18, 19);
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);
  randomSeed(esp_random());
  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(onRecv);
  esp_now_peer_info_t p = {}; memcpy(p.peer_addr, bcast, 6); p.channel = 0; p.encrypt = false;
  esp_now_add_peer(&p);

  display.clearDisplay(); display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1); display.setCursor(0, 0);
  display.println("Bob ready"); display.println("waiting for qubits...");
  display.display();
  Serial.println("Bob ready.");
}

void buttons() {
  int b = digitalRead(BTN);
  if (b == LOW && lastBtn == HIGH && millis() - tBtn > 250) {
    tBtn = millis(); active = !active;
    display.clearDisplay(); display.setTextSize(2); display.setCursor(0, 24);
    display.println(active ? "Active" : "Paused"); display.display();
  }
  lastBtn = b;
}

void loop() {
  buttons();
  if (!active) { while (Serial2.available()) Serial2.read(); rxFlag = false; return; }

  // 1) qubits arrive over the laser
  if (Serial2.available()) {
    String line = Serial2.readStringUntil('\n'); line.trim();
    if (line.length() >= 1 && line.charAt(0) == 'Q') {
      String q = line.substring(1);
      int len = q.length();
      bool ok = (len == N);
      if (ok) for (int i = 0; i < N; i++) { int s = q.charAt(i) - '0'; if (s < 0 || s > 3) { ok = false; break; } }
      if (ok) {
        for (int i = 0; i < N; i++) {
          int s = q.charAt(i) - '0', aB = s / 2, aBit = s % 2;
          bBasis[i]  = random(2);
          bResult[i] = (bBasis[i] == aB) ? aBit : random(2);   // simulated collapse
        }
        haveQubits = true;
        String b = "B"; for (int i = 0; i < N; i++) b += (char)('0' + bBasis[i]);
        esp_now_send(bcast, (uint8_t *)b.c_str(), b.length());
      } else {
        haveQubits = false;
        display.clearDisplay(); display.setTextSize(1); display.setCursor(0, 0);
        display.print("block incomplete ("); display.print(len); display.print("/"); display.print(N); display.println(")");
        display.println("realigning...");
        display.display();
      }
    }
  }

  // 2) Alice's bases + sifted bits arrive over ESP-NOW
  if (rxFlag) {
    if (haveQubits && rxLen >= 1 && rxBuf[0] == 'A') {
      int sep = -1;
      for (int i = 1; i < rxLen; i++) if (rxBuf[i] == '|') { sep = i; break; }
      if (sep > 0) {
        int nb = sep - 1; if (nb > N) nb = N;
        String aliceSift = "";
        for (int i = sep + 1; i < rxLen; i++) aliceSift += (char)rxBuf[i];
        String bobSift = "";
        for (int i = 0; i < nb; i++) { int aB = rxBuf[1 + i] - '0'; if (aB == bBasis[i]) bobSift += (char)('0' + bResult[i]); }
        int sifted = bobSift.length(), al = aliceSift.length();
        int cmp = (sifted < al) ? sifted : al;
        int errs = 0; for (int i = 0; i < cmp; i++) if (bobSift[i] != aliceSift[i]) errs++;
        int qber = (cmp > 0) ? (errs * 100 / cmp) : 0;
        bool secure = (qber <= THRESHOLD);
        roundNum++;
        Serial.print("round "); Serial.print(roundNum);
        Serial.print(": sifted "); Serial.print(cmp);
        Serial.print(", QBER "); Serial.print(qber); Serial.print("% -> ");
        Serial.println(secure ? "SECURE" : "EAVESDROPPER");
        showResult(cmp, qber, secure);
        haveQubits = false;
      }
    }
    rxFlag = false;
  }
}
