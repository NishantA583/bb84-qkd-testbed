/*
 * BOB — BB84 + message decryption with tamper check (N=800).
 * Receives qubits (relayed by Eve), measures them, derives the shared key from
 * Alice's announced bases, decrypts Alice's message, and verifies a checksum.
 * If Eve was intercepting, the key is wrong, the text is scrambled, and the
 * checksum fails -- so Bob reports the message as corrupted.
 * Serial Monitor: 115200 baud.
 *
 * Link: Serial2  RX2=GPIO16 (from Eve), TX2=GPIO17 (replies to Alice).
 */

const int N = 800;                   // must match Alice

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
    } else {
      yield();
    }
  }
}

uint8_t hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return 0;
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  delay(800);
  Serial.println("Bob ready -- waiting for messages.");
}

void loop() {
  // 1) Receive qubits, measure each in a random basis.
  String q = waitFor('Q');
  if ((int)q.length() < N) return;

  uint8_t bBasis[N], bResult[N];
  String bases = "", results = "";
  for (int i = 0; i < N; i++) {
    int v = q[i] - '0';
    int symBasis = v / 2, symBit = v % 2;
    bBasis[i]  = randBit();
    bResult[i] = (bBasis[i] == symBasis) ? symBit : randBit();
    bases   += (char)('0' + bBasis[i]);
    results += (char)('0' + bResult[i]);
  }

  // 2) Reply with bases + results (straight back to Alice).
  Serial2.print("R:"); Serial2.print(bases); Serial2.println(results);

  // 3) Receive Alice's bases, derive the same key.
  String ab = waitFor('A');
  String keyBits = "";
  for (int i = 0; i < N; i++) {
    uint8_t aBasis = ab[i] - '0';
    if (bBasis[i] == aBasis) keyBits += (char)('0' + bResult[i]);
  }

  // 4) Receive and decrypt the message, then check the checksum byte.
  String hx = waitFor('M');
  int total = hx.length() / 2;
  uint8_t plain[64];
  for (int b = 0; b < total && b < 64; b++) {
    uint8_t cb = (hexVal(hx[b*2]) << 4) | hexVal(hx[b*2 + 1]);
    uint8_t kbyte = 0;
    if ((b+1)*8 <= (int)keyBits.length())
      for (int j = 0; j < 8; j++) kbyte = (kbyte << 1) | (keyBits[b*8 + j] - '0');
    plain[b] = cb ^ kbyte;
  }
  int msgLen = (total > 0) ? total - 1 : 0;     // last byte is the checksum
  uint8_t chk = 0;
  String text = "";
  for (int b = 0; b < msgLen; b++) { chk ^= plain[b]; text += (char)plain[b]; }
  bool intact = (total > 0 && chk == plain[msgLen]);

  if (intact) {
    Serial.print(">>> Message received intact: \"");
    Serial.print(text);
    Serial.println("\"");
  } else {
    Serial.print(">>> CORRUPTED -- eavesdropper detected. Scrambled text: \"");
    Serial.print(text);
    Serial.println("\"");
  }
}
