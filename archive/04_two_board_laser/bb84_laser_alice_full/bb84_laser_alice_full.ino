/*
 * BB84 OVER THE LASER -- Part 2: ALICE (full protocol).
 *
 * Quantum channel : laser, Serial2 TX = GPIO13 (D13), 600 baud, Alice -> Bob.
 * Classical channel: ESP-NOW broadcast (two-way, wireless).
 *
 * Buttons:
 *   D27 -> start/stop  (turns the laser + protocol on and off)
 *   D25 -> EVE toggle  (simulate an eavesdropper tapping the line)
 *
 * Each round:
 *   1. Alice makes N qubits and sends "Q<chars>" over the laser.
 *      If EVE is ON, every transmitted qubit is Eve's intercept-resend version,
 *      but Alice still records her ORIGINAL basis + bit.
 *   2. Bob measures and sends "B<bobBases>" back over ESP-NOW.
 *   3. Alice keeps the matching-basis positions and sends
 *      "A<aliceBases>|<aliceSiftedBits>" over ESP-NOW; Bob computes the QBER.
 *
 * Note: a classical ANALOG of BB84 -- the "qubits" are ordinary
 * light-pulse bytes (not single photons), and the measurement collapse and the
 * eavesdropper are simulated in software. The behavior it shows (wrong-basis
 * interception -> ~25% error rate -> detection) is real BB84 physics.
 */
#include <WiFi.h>
#include <esp_now.h>

#define N 64
#define LASER_TX 13
#define BTN_RUN  27
#define BTN_EVE  25

uint8_t bcast[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
int aBasis[N], aBit[N];
bool running = false, eve = false;
int lastRun = HIGH, lastEve = HIGH;
unsigned long tRun = 0, tEve = 0;

enum { IDLE, WAIT_BASES };
int state = IDLE;
unsigned long tState = 0, lastRound = 0;

volatile bool rxFlag = false;
uint8_t rxBuf[260];
volatile int rxLen = 0;

void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (rxFlag) return;                       // keep the callback light: buffer + flag
  int l = (len < 259) ? len : 259;
  memcpy(rxBuf, data, l);
  rxLen = l;
  rxFlag = true;
}

void setLaser(bool on) {
  if (on) Serial2.begin(600, SERIAL_8N1, -1, LASER_TX);
  else { Serial2.end(); pinMode(LASER_TX, OUTPUT); digitalWrite(LASER_TX, LOW); }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_RUN, INPUT_PULLUP);
  pinMode(BTN_EVE, INPUT_PULLUP);
  pinMode(LASER_TX, OUTPUT); digitalWrite(LASER_TX, LOW);
  randomSeed(esp_random());
  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(onRecv);
  esp_now_peer_info_t p = {}; memcpy(p.peer_addr, bcast, 6); p.channel = 0; p.encrypt = false;
  esp_now_add_peer(&p);
  Serial.println("Alice ready.  D27 = start/stop,  D25 = Eve toggle.");
}

void buttons() {
  int r = digitalRead(BTN_RUN);
  if (r == LOW && lastRun == HIGH && millis() - tRun > 250) {
    tRun = millis(); running = !running;
    if (running) { setLaser(true); state = IDLE; lastRound = 0; Serial.println(">> RUNNING"); }
    else         { setLaser(false); Serial.println(">> STOPPED (laser off)"); }
  }
  lastRun = r;

  int e = digitalRead(BTN_EVE);
  if (e == LOW && lastEve == HIGH && millis() - tEve > 250) {
    tEve = millis(); eve = !eve;
    Serial.println(eve ? ">> EVE ON  (line tapped)" : ">> EVE OFF");
  }
  lastEve = e;
}

void sendQubits() {
  String frame = "Q";
  for (int i = 0; i < N; i++) {
    aBasis[i] = random(2);
    aBit[i]   = random(2);
    int txBasis = aBasis[i], txBit = aBit[i];
    if (eve) {                              // simulated intercept-resend
      int eBasis = random(2);
      int eBit = (eBasis == aBasis[i]) ? aBit[i] : random(2);
      txBasis = eBasis; txBit = eBit;       // Eve resends in HER basis with HER result
    }
    frame += (char)('0' + (txBasis * 2 + txBit));
  }
  Serial2.println(frame);
  state = WAIT_BASES; tState = millis();
}

void handleBases() {                         // rxBuf = "B<bobBases>"
  int m = rxLen - 1; if (m > N) m = N;
  String aliceBases = "", aliceSift = "";
  for (int i = 0; i < N; i++) aliceBases += (char)('0' + aBasis[i]);
  for (int i = 0; i < m; i++) {
    int bb = rxBuf[1 + i] - '0';
    if (bb == aBasis[i]) aliceSift += (char)('0' + aBit[i]);   // matching basis -> keep
  }
  String reply = "A" + aliceBases + "|" + aliceSift;
  esp_now_send(bcast, (uint8_t *)reply.c_str(), reply.length());
  Serial.print("round sent, sifted "); Serial.print(aliceSift.length());
  Serial.print(" bits (eve "); Serial.print(eve ? "ON" : "OFF"); Serial.println(")");
  state = IDLE; lastRound = millis();
}

void loop() {
  buttons();
  if (!running) { rxFlag = false; return; }

  if (rxFlag) {
    if (state == WAIT_BASES && rxLen >= 1 && rxBuf[0] == 'B') handleBases();
    rxFlag = false;
  }

  if (state == IDLE && millis() - lastRound > 2500) sendQubits();
  if (state == WAIT_BASES && millis() - tState > 1500) { state = IDLE; lastRound = millis(); }  // retry
}
