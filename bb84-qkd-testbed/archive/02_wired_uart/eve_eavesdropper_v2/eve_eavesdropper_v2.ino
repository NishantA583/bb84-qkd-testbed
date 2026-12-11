/*
 * EVE — man-in-the-middle on the quantum channel.
 * Sits between Alice and Bob. A button toggles two modes:
 *   PASSTHROUGH (LED off) -- forwards everything untouched, like a plain wire
 *   INTERCEPT  (LED on)   -- measures each qubit in a random basis and re-sends
 *                            it, disturbing the key (QBER jumps to ~25%).
 * Non-qubit lines (Alice's bases, the encrypted message) are ALWAYS forwarded
 * unchanged -- Eve attacks only the quantum channel.
 *
 * Link: Serial2  RX2=GPIO16 (from Alice), TX2=GPIO17 (to Bob).
 * Button: GPIO4 to GND (uses internal pull-up).  LED: GPIO25 via 220Ohm to GND.
 */

const int BTN = 4;
const int LED = 25;

bool intercept = false;
bool lastBtn   = HIGH;
unsigned long lastToggle = 0;

int randBit() { return (int)(esp_random() & 1u); }

void checkButton() {
  bool b = digitalRead(BTN);
  // Toggle only on a fresh press, and lock out repeats for 250 ms so contact
  // bounce -- on press OR release -- can't sneak in a second toggle.
  if (lastBtn == HIGH && b == LOW && millis() - lastToggle > 250) {
    intercept = !intercept;
    digitalWrite(LED, intercept ? HIGH : LOW);
    lastToggle = millis();
  }
  lastBtn = b;
}

// Reads one full line from Alice; stays responsive to the button while idle.
String readLine2() {
  String line = "";
  while (true) {
    if (Serial2.available()) {
      char c = Serial2.read();
      if (c == '\n') return line;
      if (c != '\r') line += c;
    } else {
      checkButton();
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  pinMode(BTN, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW);
  delay(500);
  Serial.println("Eve ready. Button toggles intercept. (starting in PASSTHROUGH)");
}

void loop() {
  String line = readLine2();              // a full line from Alice

  if (intercept && line.length() >= 2 && line[0]=='Q' && line[1]==':') {
    // Intercept-resend on the qubits.
    String payload = line.substring(2);
    String out = "";
    for (int i = 0; i < (int)payload.length(); i++) {
      int v = payload[i] - '0';
      int symBasis = v / 2, symBit = v % 2;
      int eBasis = randBit();
      int eBit   = (eBasis == symBasis) ? symBit : randBit();   // Eve's measurement
      out += (char)('0' + (eBasis*2 + eBit));                   // Eve re-encodes
    }
    Serial2.print("Q:"); Serial2.println(out);
  } else {
    // Passthrough: forward the line unchanged (passive qubits, or any
    // classical message such as A: and M:).
    Serial2.println(line);
  }
}
