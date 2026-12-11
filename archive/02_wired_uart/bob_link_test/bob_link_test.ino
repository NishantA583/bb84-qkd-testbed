/*
 * BOB — UART link test (echo)
 * Repeats back everything it receives on the link, so Alice can
 * confirm the connection works in both directions.
 *
 * Link uses Serial2:  RX2 = GPIO16,  TX2 = GPIO17
 * Wiring (crossed):  Bob RX2 <- Alice TX2,  Bob TX2 -> Alice RX2,  GND <-> GND
 */

void setup() {
  Serial.begin(115200);                      // USB monitor
  Serial2.begin(9600, SERIAL_8N1, 16, 17);   // link: RX=16, TX=17
  Serial.println("Bob ready: echoing link traffic.");
}

void loop() {
  while (Serial2.available()) {
    char c = Serial2.read();
    Serial2.write(c);   // send it straight back to Alice
    Serial.write(c);    // also echo to Bob's USB (optional, for debugging)
  }
}
