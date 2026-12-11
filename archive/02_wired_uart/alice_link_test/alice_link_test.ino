/*
 * ALICE — UART link test (ping)
 * Sends "PING" over the link every 2 seconds and checks what comes back.
 * Results print to USB serial at 115200 baud.
 *
 * Link uses Serial2:  RX2 = GPIO16,  TX2 = GPIO17
 * Wiring (crossed):  Alice TX2 -> Bob RX2,  Alice RX2 <- Bob TX2,  GND <-> GND
 * Prints the echoed reply, or reports that nothing came back.
 */

void setup() {
  Serial.begin(115200);                      // USB monitor
  Serial2.begin(9600, SERIAL_8N1, 16, 17);   // link: RX=16, TX=17
  delay(500);
  Serial.println("Alice ready: testing link...\n");
}

void loop() {
  while (Serial2.available()) Serial2.read();  // clear any stale bytes

  const char* msg = "PING";
  Serial.print("Sent: ");
  Serial.println(msg);

  Serial2.print(msg);                          // send to Bob over the link

  String reply = "";
  unsigned long start = millis();
  while (millis() - start < 1000) {            // wait up to 1 second for the echo
    while (Serial2.available()) reply += (char)Serial2.read();
    if (reply.length() >= 4) break;
  }

  if (reply == "PING") {
    Serial.println("Got back: PING  -->  LINK WORKS in both directions!");
  } else if (reply.length() == 0) {
    Serial.println("Got back: nothing  (check the GND wire and that TX goes to RX)");
  } else {
    Serial.print("Got back: \"");
    Serial.print(reply);
    Serial.println("\"  (garbled -- check wiring/baud)");
  }

  Serial.println("---");
  delay(2000);
}
