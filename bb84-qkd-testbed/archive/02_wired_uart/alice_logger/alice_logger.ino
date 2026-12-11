/*
 * ALICE — hardware data-logging mode.
 * Runs back-to-back real BB84 rounds over the wire (through Eve to Bob) and logs
 * the QBER of each round as CSV over USB. Eve's button can be toggled mid-run,
 * so the secure and eavesdropped conditions land in one continuous log.
 * Green/red LEDs track each round live.
 *
 * The protocol here is trimmed to two messages (Q, R): Alice does the sifting and
 * QBER herself, so no basis-announcement or message step is needed. That keeps
 * rounds fast, so many samples can be collected.
 *
 * Serial Monitor: 115200 baud. Any character received on USB serial resets the
 * running stats, marking the start of a new condition (e.g. after toggling Eve).
 * Link: Serial2  RX2=GPIO16 (Bob's replies), TX2=GPIO17 (to Eve -> Bob).
 * LEDs: GREEN=GPIO25, RED=GPIO26.
 */

const int   N            = 256;    // qubits per round
const float THRESHOLD    = 0.11f;
const int   ROUND_GAP_MS = 150;    // pause between rounds
const int   SUMMARY_EVERY = 25;    // running summary every N rounds (this condition)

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
    } else yield();
  }
  return "";
}

long   roundNum = 0;                  // continuous CSV row id
long   statN = 0, statDetected = 0;   // reset by sending a serial char
double statQberSum = 0;

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  delay(800);
  Serial.println("# BB84 hardware log. Send any char to reset stats / mark a new condition.");
  Serial.println("round,ms,sifted_bits,errors,qber_percent,eavesdropper");
}

void loop() {
  // Reset running stats on any serial input (mark a new condition).
  if (Serial.available()) {
    while (Serial.available()) Serial.read();
    statN = 0; statDetected = 0; statQberSum = 0;
    Serial.println("# --- stats reset (start of a new condition) ---");
  }

  while (Serial2.available()) Serial2.read();        // clear stale bytes

  // Send qubits.
  uint8_t aBit[N], aBasis[N];
  String q = "";
  for (int i = 0; i < N; i++) {
    aBit[i]   = randBit();
    aBasis[i] = randBit();
    q += (char)('0' + (aBasis[i]*2 + aBit[i]));
  }
  Serial2.print("Q:"); Serial2.println(q);

  // Receive Bob's bases + results.
  String r = waitFor('R', 4000);
  if ((int)r.length() < 2*N) {
    Serial.printf("# round %ld: no reply from Bob (skipped)\n", roundNum + 1);
    delay(ROUND_GAP_MS);
    return;
  }

  // Sift + count errors (Alice does this herself).
  int sifted = 0, errors = 0;
  for (int i = 0; i < N; i++) {
    uint8_t bBasis  = r[i] - '0';
    uint8_t bResult = r[N + i] - '0';
    if (bBasis == aBasis[i]) {
      sifted++;
      if (bResult != aBit[i]) errors++;
    }
  }
  float qber = (sifted > 0) ? (float)errors/(float)sifted : 0.0f;
  bool detected = (qber > THRESHOLD);
  digitalWrite(LED_GREEN, detected ? LOW  : HIGH);
  digitalWrite(LED_RED,   detected ? HIGH : LOW);

  roundNum++; statN++; statQberSum += qber;
  if (detected) statDetected++;

  // CSV row.
  Serial.printf("%ld,%lu,%d,%d,%.2f,%d\n",
                roundNum, millis(), sifted, errors, qber*100.0f, detected ? 1 : 0);

  // Periodic running summary for the current condition.
  if (statN % SUMMARY_EVERY == 0) {
    Serial.printf("# summary: %ld rounds this condition, mean QBER %.2f%%, flagged %.1f%%\n",
                  statN, 100.0*statQberSum/statN, 100.0*statDetected/statN);
  }

  delay(ROUND_GAP_MS);
}
