/*
 * BOB — hardware data-logging mode (matches alice_logger.ino).
 * Receives qubits (relayed by Eve), measures each in a random basis, and replies
 * with bases + results. Alice computes and logs the QBER. Trimmed to Q -> R.
 *
 * Link: Serial2  RX2=GPIO16 (from Eve), TX2=GPIO17 (replies to Alice).
 */

const int N = 256;                   // must match Alice

int randBit() { return (int)(esp_random() & 1u); }

String waitFor(char tag) {
  String line = "";
  while (true) {
    if (Serial2.available()) {
      char c = Serial2.read();
      if (c == '\n') {
        if (line.length() >= 2 && line[0]==tag && line[1]==':') return line.substring(2);
        line = "";
      } else if (c != '\r') line += c;
    } else yield();
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  delay(800);
  Serial.println("Bob logging mode ready.");
}

void loop() {
  String q = waitFor('Q');
  if ((int)q.length() < N) return;

  String bases = "", results = "";
  for (int i = 0; i < N; i++) {
    int v = q[i] - '0';
    int symBasis = v / 2, symBit = v % 2;
    int bBasis  = randBit();
    int bResult = (bBasis == symBasis) ? symBit : randBit();
    bases   += (char)('0' + bBasis);
    results += (char)('0' + bResult);
  }
  Serial2.print("R:"); Serial2.print(bases); Serial2.println(results);
}
