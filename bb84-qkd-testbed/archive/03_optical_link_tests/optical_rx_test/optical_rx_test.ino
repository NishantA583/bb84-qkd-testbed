/*
 * OPTICAL LINK TEST -- RECEIVER.
 * Reads lines arriving over Serial2 (RX2 = GPIO16) from the phototransistor and
 * prints each one to USB serial. Matching "HELLO_OPTICAL_1, 2, 3..." lines on
 * both boards confirm the optical link works.
 *
 * Receiver wiring (phototransistor: LONGER leg = emitter, SHORTER leg = collector):
 *   collector (short leg) -> 3V3
 *   emitter   (long leg)  -> RX2 (GPIO16)  AND  -> 10k ohm -> this board's GND
 * (Light -> phototransistor conducts -> RX2 goes HIGH, matching the sender.)
 *
 * Serial2 baud: 600 (must match the transmitter).
 * USB Serial: 115200.
 * NOTE: no ground wire between the two boards -- the optical link isolates them.
 */

void setup() {
  Serial.begin(115200);
  Serial2.begin(600, SERIAL_8N1, 16, 17);   // RX2=16 reads the phototransistor
  delay(500);
  Serial.println("Optical receiver ready -- waiting for light...");
}

void loop() {
  if (Serial2.available()) {
    String line = Serial2.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) Serial.println("got: " + line);
  }
}
