/*
 * OPTICAL LINK TEST -- TRANSMITTER.
 * Sends a known test line about once a second over Serial2 (TX2 = GPIO17),
 * which drives an LED aimed at the receiver's phototransistor.
 * No wire runs between the two boards -- the link is the beam of light.
 *
 * Transmitter wiring:  TX2 (GPIO17) -> 220 ohm -> LED long leg (anode);
 *                      LED short leg (cathode) -> this board's GND.
 * Serial2 baud: 600.
 * USB Serial: 115200 (echoes what is sent).
 */

long counter = 0;

void setup() {
  Serial.begin(115200);
  Serial2.begin(600, SERIAL_8N1, 16, 17);   // TX2=17 drives the LED
  delay(500);
  Serial.println("Optical transmitter ready.");
}

void loop() {
  counter++;
  String msg = "HELLO_OPTICAL_" + String(counter);
  Serial2.println(msg);            // goes out as light
  Serial.println("sent: " + msg);
  delay(1000);
}
