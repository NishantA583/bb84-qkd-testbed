/*
 * BOB — two-chip BB84 over the UART link.
 * Receives Alice's qubit states, measures each in a random basis (modeling
 * collapse), and replies with his bases + measured bits.
 *
 * Link: Serial2  RX2 = GPIO16, TX2 = GPIO17  (crossed to Alice, shared GND).
 *
 * Measurement: if Bob's basis matches the qubit's basis he reads the true
 * bit; otherwise the result is random -- the "collapse."
 */

const int N = 32;

int randBit() { return (int)(esp_random() & 1u); }

// Blocks until a line tagged "<tag>:" arrives; returns its payload.
String waitFor(char tag) {
  String line = "";
  while (true) {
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
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  delay(800);
  Serial.println("Bob ready (two-chip BB84).");
}

void loop() {
  // 1) Receive Alice's qubit states.
  String q = waitFor('Q');
  if (q.length() < N) return;        // incomplete; wait for the next round

  // 2) Measure each qubit in a randomly chosen basis.
  String bases = "", results = "";
  for (int i = 0; i < N; i++) {
    int v = q[i] - '0';
    int symBasis = v / 2;
    int symBit   = v % 2;
    int myBasis  = randBit();
    int result   = (myBasis == symBasis) ? symBit : randBit();   // collapse if mismatched
    bases   += (char)('0' + myBasis);
    results += (char)('0' + result);
  }

  // 3) Reply with bases followed by measured bits.
  Serial2.print("R:");
  Serial2.print(bases);
  Serial2.println(results);

  Serial.printf("Round: measured %d qubits, replied.\n", N);
}
