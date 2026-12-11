/*
 * OPTICAL LINK -- SENDER (transmitter), two-board laser version.
 *
 * Sends "HELLO_OPTICAL_<n>" about once per second over Serial2.
 * Serial2's TX is mapped to GPIO13 (silk "D13"), which drives the
 * KY-008 laser through the PN2222 transistor.  No OLED on this board.
 *
 * Wiring -- all on the VIN side of the board:
 *   D13              -> 1k -> PN2222 base
 *   PN2222 emitter   -> GND
 *   PN2222 collector -> laser "-"
 *   laser "S"        -> VIN (5V)      (no 220 ohm; KY-008 has its own resistor)
 *
 * Serial2 baud (600) must match the receiver.
 */

unsigned long lastSend = 0;
long counter = 0;

void setup() {
  Serial.begin(115200);
  // (baud, format, RX pin, TX pin).  -1 = no RX -- this board only sends.
  Serial2.begin(600, SERIAL_8N1, -1, 13);
  Serial.println("Optical sender ready -- laser driven by Serial2 TX on D13 (GPIO13).");
}

void loop() {
  if (millis() - lastSend >= 1000) {
    lastSend = millis();
    Serial2.print("HELLO_OPTICAL_");
    Serial2.println(counter);
    Serial.print("sent: HELLO_OPTICAL_");
    Serial.println(counter);
    counter++;
  }
}
