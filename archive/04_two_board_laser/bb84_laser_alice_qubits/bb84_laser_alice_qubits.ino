/*
 * BB84 OVER THE LASER -- Step 1: ALICE (qubit sender) + START/STOP button.
 *
 * Sends blocks of random qubits over the laser (one-way quantum-channel analog;
 * normal light pulses, not single photons). Each qubit = random basis + bit,
 * encoded as one char: '0' + (basis*2 + bit). Block = 'Q' + chars + newline.
 *
 * Hardware:
 *   Serial2 TX = GPIO13 (D13) -> PN2222 -> KY-008 laser.   600 baud.
 *   BUTTON between D27 (GPIO27) and GND.  Press to start/stop.
 *
 * Starts STOPPED with the laser OFF. The button toggles start/stop; stopping
 * turns the laser fully off (not just idle), so it is off between runs.
 */

#define N 16
#define BTN 27
#define LASER_TX 13

int aliceBasis[N], aliceBit[N];
unsigned long lastSend = 0;
bool running = false;
int lastBtn = HIGH;
unsigned long lastBtnTime = 0;

void setLaser(bool on) {
  if (on) {
    Serial2.begin(600, SERIAL_8N1, -1, LASER_TX);   // UART drives the laser
  } else {
    Serial2.end();
    pinMode(LASER_TX, OUTPUT);
    digitalWrite(LASER_TX, LOW);                     // laser fully OFF
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  pinMode(LASER_TX, OUTPUT);
  digitalWrite(LASER_TX, LOW);                        // start with laser off
  randomSeed(esp_random());
  Serial.println("Alice ready -- press the button to start sending.");
}

void checkButton() {
  int b = digitalRead(BTN);
  if (b == LOW && lastBtn == HIGH && millis() - lastBtnTime > 250) {
    lastBtnTime = millis();
    running = !running;
    if (running) { setLaser(true);  Serial.println(">> RUNNING"); }
    else         { setLaser(false); Serial.println(">> STOPPED (laser off)"); }
  }
  lastBtn = b;
}

void loop() {
  checkButton();
  if (!running) return;
  if (millis() - lastSend < 2000) return;
  lastSend = millis();

  String frame = "Q";
  for (int i = 0; i < N; i++) {
    aliceBasis[i] = random(2);
    aliceBit[i]   = random(2);
    frame += (char)('0' + (aliceBasis[i] * 2 + aliceBit[i]));
  }
  Serial2.println(frame);
  Serial.print("sent: ");
  Serial.println(frame);
}
