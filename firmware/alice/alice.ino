/*
 * BB84 -- 3-BOARD VERSION: ALICE (transmitter).  Split-edge pin layout.
 *
 * Eve is a physical relay board in the beam path, so Alice just sends qubits
 * and reconciles with Bob.
 *
 * Quantum channel : laser, Serial2 TX = GPIO13 (D13), 600 baud -> Eve's sensor.
 * Classical channel: ESP-NOW broadcast (Alice <-> Bob).
 *
 * PIN LAYOUT (split across the two edges so the laser faces the receiver and
 * the controls face the operator):
 *   VIN-side edge : LASER -- D13 drive + PN2222, powered from VIN (5V), GND.
 *   3V3-side edge : BUTTON D4 (start/stop)  +  OLED SDA=D18, SCL=D19, VCC=3V3.
 *   (GND is on both edges.)
 *
 * Timeouts are longer than the 2-board version because the relay roughly
 * doubles the optical transit time (Alice -> Eve -> Bob).
 */
#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define N 64
#define LASER_TX 13        // VIN-side edge (drive; laser powered from VIN/5V)
#define BTN_RUN 4          // 3V3-side edge
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(128, 64, &Wire, -1);

uint8_t bcast[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
int aBasis[N], aBit[N];
bool running = false; int lastRun = HIGH; unsigned long tRun = 0;
enum { IDLE, WAIT_BASES }; int state = IDLE; unsigned long tState = 0, lastRound = 0;
long roundNum = 0;

volatile bool rxFlag = false; uint8_t rxBuf[260]; volatile int rxLen = 0;
void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (rxFlag) return;
  int l = (len < 259) ? len : 259; memcpy(rxBuf, data, l); rxLen = l; rxFlag = true;
}

void setLaser(bool on) {
  if (on) Serial2.begin(600, SERIAL_8N1, -1, LASER_TX);
  else { Serial2.end(); pinMode(LASER_TX, OUTPUT); digitalWrite(LASER_TX, LOW); }
}

void showStatus(const char *s) {
  display.clearDisplay(); display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2); display.setCursor(0, 0); display.println("ALICE");
  display.setTextSize(1); display.setCursor(0, 24);
  display.print("Status: ");  display.println(s);
  display.print("Round: ");   display.println(roundNum);
  display.print("Qubits/rnd: "); display.println(N);
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_RUN, INPUT_PULLUP);
  pinMode(LASER_TX, OUTPUT); digitalWrite(LASER_TX, LOW);
  Wire.begin(18, 19);
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);
  randomSeed(esp_random());
  WiFi.mode(WIFI_STA); esp_now_init(); esp_now_register_recv_cb(onRecv);
  esp_now_peer_info_t p = {}; memcpy(p.peer_addr, bcast, 6); p.channel = 0; p.encrypt = false; esp_now_add_peer(&p);
  showStatus("stopped");
  Serial.println("Alice (3-board, split layout) ready. D4 = start/stop.");
}

void buttons() {
  int r = digitalRead(BTN_RUN);
  if (r == LOW && lastRun == HIGH && millis() - tRun > 250) {
    tRun = millis(); running = !running;
    if (running) { setLaser(true); state = IDLE; lastRound = 0; showStatus("RUNNING"); Serial.println(">> RUNNING"); }
    else         { setLaser(false); showStatus("stopped"); Serial.println(">> STOPPED"); }
  }
  lastRun = r;
}

void sendQubits() {
  String f = "Q";
  for (int i = 0; i < N; i++) { aBasis[i] = random(2); aBit[i] = random(2); f += (char)('0' + (aBasis[i] * 2 + aBit[i])); }
  Serial2.println(f);
  state = WAIT_BASES; tState = millis();
}

void handleBases() {
  int m = rxLen - 1; if (m > N) m = N;
  String ab = "", as = "";
  for (int i = 0; i < N; i++) ab += (char)('0' + aBasis[i]);
  for (int i = 0; i < m; i++) { int bb = rxBuf[1 + i] - '0'; if (bb == aBasis[i]) as += (char)('0' + aBit[i]); }
  String reply = "A" + ab + "|" + as;
  esp_now_send(bcast, (uint8_t *)reply.c_str(), reply.length());
  roundNum++; showStatus("RUNNING");
  Serial.print("round "); Serial.print(roundNum); Serial.print(" sent, sifted "); Serial.println(as.length());
  state = IDLE; lastRound = millis();
}

void loop() {
  buttons();
  if (!running) { rxFlag = false; return; }
  if (rxFlag) { if (state == WAIT_BASES && rxLen >= 1 && rxBuf[0] == 'B') handleBases(); rxFlag = false; }
  if (state == IDLE && millis() - lastRound > 2000) sendQubits();
  if (state == WAIT_BASES && millis() - tState > 4000) { state = IDLE; lastRound = millis(); }
}
