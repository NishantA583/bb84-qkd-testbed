/*
 * ALICE — interactive BB84 + typed encrypted message + status LEDs.
 * A message typed into the Serial Monitor (line ending "New Line") starts a
 * round. Alice runs a BB84 round with Bob (through Eve), checks the
 * QBER, lights GREEN (secure) or RED (eavesdropper), and sends the message
 * encrypted with the shared key. Bob shows whether it arrived intact.
 *
 * Serial Monitor: 115200 baud, line ending = New Line.
 * Link: Serial2  RX2=GPIO16 (Bob's replies), TX2=GPIO17 (to Eve -> Bob).
 * LEDs: GREEN=GPIO25, RED=GPIO26 (each via 220Ohm to GND).
 *
 * Note: Bob also returns his measured bits so Alice can show the QBER, and the
 * message is sent even when an eavesdropper is detected, so the scrambling is
 * visible. A fully secure system would reveal only bases + a sacrificed
 * sample and would abort on a high QBER.
 */

const int   N = 500;                 // qubits per round (~250 sifted bits)
const int   MAX_MSG = 25;            // max characters per message
const float THRESHOLD = 0.11f;

const int LED_GREEN = 25;
const int LED_RED   = 26;

int randBit() { return (int)(esp_random() & 1u); }

String waitFor(char tag, unsigned long timeoutMs) {
  unsigned long start = millis();
  String line = "";
  while (millis() - start < timeoutMs) {
    if (Serial2.available()) {
      char c = Serial2.read();
      if (c == '\n') {
        if (line.length() >= 2 && line[0]==tag && line[1]==':') return line.substring(2);
        line = "";
      } else if (c != '\r') line += c;
    }
  }
  return "";
}

// Runs one BB84 round and sends `msg` encrypted (plus a checksum byte).
void sendSecure(String msg) {
  while (Serial2.available()) Serial2.read();          // clear stale bytes

  // 1) Generate qubits, send to Bob (through Eve).
  uint8_t aBit[N], aBasis[N];
  String q = "";
  for (int i = 0; i < N; i++) {
    aBit[i]   = randBit();
    aBasis[i] = randBit();
    q += (char)('0' + (aBasis[i]*2 + aBit[i]));
  }
  Serial2.print("Q:"); Serial2.println(q);

  // 2) Receive Bob's bases + results.
  String r = waitFor('R', 5000);
  if ((int)r.length() < 2*N) { Serial.println("(no reply from Bob -- try again)\n"); return; }

  // 3) Send Alice's bases so Bob can derive the same key.
  String ab = "";
  for (int i = 0; i < N; i++) ab += (char)('0' + aBasis[i]);
  Serial2.print("A:"); Serial2.println(ab);

  // 4) Sift, build key bits, measure QBER.
  String keyBits = "";
  int errors = 0, sifted = 0;
  for (int i = 0; i < N; i++) {
    uint8_t bBasis  = r[i] - '0';
    uint8_t bResult = r[N + i] - '0';
    if (bBasis == aBasis[i]) {
      sifted++;
      keyBits += (char)('0' + aBit[i]);
      if (bResult != aBit[i]) errors++;
    }
  }
  float qber = (sifted > 0) ? (float)errors/(float)sifted : 0.0f;
  bool secure = (qber <= THRESHOLD);
  digitalWrite(LED_GREEN, secure ? HIGH : LOW);
  digitalWrite(LED_RED,   secure ? LOW  : HIGH);

  // 5) Build plaintext = message bytes + 1 XOR-checksum byte, encrypt, send as hex.
  int maxBytes = keyBits.length() / 8;
  int sendLen  = min((int)msg.length(), maxBytes - 1);   // reserve 1 byte for checksum
  if (sendLen < 0) sendLen = 0;
  uint8_t plain[64];
  uint8_t chk = 0;
  for (int b = 0; b < sendLen; b++) { plain[b] = (uint8_t)msg[b]; chk ^= plain[b]; }
  plain[sendLen] = chk;
  int total = sendLen + 1;

  String cipherHex = "";
  for (int b = 0; b < total; b++) {
    uint8_t kbyte = 0;
    for (int j = 0; j < 8; j++) kbyte = (kbyte << 1) | (keyBits[b*8 + j] - '0');
    uint8_t cb = plain[b] ^ kbyte;
    char hx[3]; sprintf(hx, "%02X", cb); cipherHex += hx;
  }
  Serial2.print("M:"); Serial2.println(cipherHex);

  // 6) Report on Alice's side.
  Serial.printf("QBER: %.1f%%  (sifted key %d bits)\n", qber*100.0f, sifted);
  if (secure) Serial.printf(">>> SECURE (green): sent \"%s\"\n\n", msg.c_str());
  else        Serial.println(">>> EAVESDROPPER (red): sent, but Bob's copy will be scrambled.\n");
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  delay(800);
  Serial.println("Alice ready.");
  Serial.printf("Type a message (up to %d chars) and press Enter.\n\n", MAX_MSG);
}

void loop() {
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();                              // drop trailing CR / whitespace
    if (msg.length() == 0) return;
    if ((int)msg.length() > MAX_MSG) {
      msg = msg.substring(0, MAX_MSG);
      Serial.printf("(trimmed to %d chars)\n", MAX_MSG);
    }
    Serial.printf("Sending: \"%s\"\n", msg.c_str());
    sendSecure(msg);
    Serial.println("Type another message and press Enter.");
  }
}
