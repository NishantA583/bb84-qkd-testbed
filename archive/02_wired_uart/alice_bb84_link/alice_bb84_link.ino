/*
 * ALICE — two-chip BB84 over the UART link.
 * Generates random bits + bases, sends the qubit states to Bob, receives
 * Bob's bases + measurements, then sifts and computes the QBER.
 * Results print to USB serial at 115200 baud.
 *
 * Link: Serial2  RX2 = GPIO16, TX2 = GPIO17  (crossed to Bob, shared GND).
 * No eavesdropper + clean wire  ->  QBER ~0% and a shared key every round.
 *
 * NOTE: for simplicity, Bob reports his bases
 * AND his measured bits, and Alice computes everything. A fully secure
 * version would publish only the bases plus a small sacrificed sample of
 * bits -- never the whole measured string.
 *
 * Symbol per qubit:  char = '0' + (basis*2 + bit)
 *   '0'=(+,0)  '1'=(+,1)  '2'=(x,0)  '3'=(x,1)
 */

const int N = 32;
const float THRESHOLD = 0.11f;

int randBit() { return (int)(esp_random() & 1u); }

// Waits up to timeoutMs for a line tagged "<tag>:"; returns its payload, or "" on timeout.
String waitFor(char tag, unsigned long timeoutMs) {
  unsigned long start = millis();
  String line = "";
  while (millis() - start < timeoutMs) {
    if (Serial2.available()) {
      char c = Serial2.read();
      if (c == '\n') {
        if (line.length() >= 2 && line[0] == tag && line[1] == ':') return line.substring(2);
        line = "";
      } else if (c != '\r') {
        line += c;
      }
    }
  }
  return "";
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  delay(800);
  Serial.println("Alice ready (two-chip BB84).\n");
}

void loop() {
  while (Serial2.available()) Serial2.read();   // clear stale bytes

  // 1) Generate qubits and send their states to Bob.
  uint8_t aBit[N], aBasis[N];
  String q = "";
  for (int i = 0; i < N; i++) {
    aBit[i]   = randBit();
    aBasis[i] = randBit();
    q += (char)('0' + (aBasis[i] * 2 + aBit[i]));
  }
  Serial2.print("Q:");
  Serial2.println(q);

  // 2) Wait for Bob's reply: bases (N chars) followed by results (N chars).
  String r = waitFor('R', 3000);
  if (r.length() < 2 * N) {          // timed out / incomplete -> retry next loop
    Serial.println("(waiting for Bob...)");
    delay(300);
    return;
  }

  // 3) Sift (keep matched bases) and compute the QBER.
  int errors = 0, sifted = 0;
  String key = "";
  for (int i = 0; i < N; i++) {
    uint8_t bBasis  = r[i] - '0';
    uint8_t bResult = r[N + i] - '0';
    if (bBasis == aBasis[i]) {
      sifted++;
      key += (char)('0' + aBit[i]);
      if (bResult != aBit[i]) errors++;
    }
  }
  float qber = (sifted > 0) ? (float)errors / (float)sifted : 0.0f;

  // 4) Report.
  Serial.println("=== BB84 round ===");
  Serial.printf("Qubits: %d   Sifted key length: %d\n", N, sifted);
  Serial.printf("QBER: %.1f%%\n", qber * 100.0f);
  if (qber > THRESHOLD) Serial.println(">>> EAVESDROPPER likely -- discard key.");
  else                  Serial.printf(">>> SECURE -- shared key: %s\n", key.c_str());
  Serial.println();

  delay(2500);
}
