/*
 * Classical back-channel over WiFi (ESP-NOW) -- TEST.
 *
 * The same sketch runs on both boards. No router, no wiring between boards,
 * no MAC-address setup (it uses broadcast). Each board sends a PING once a
 * second and prints any PING it hears from the other board.
 *
 * Both boards printing "got: PING n" confirms the wireless channel works in
 * both directions.
 *
 * Written for ESP32 Arduino core 3.x. On core 2.x the receive callback's first
 * parameter is "const uint8_t *mac" instead of "const esp_now_recv_info_t *info".
 */
#include <WiFi.h>
#include <esp_now.h>

uint8_t broadcast[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
long n = 0;
unsigned long last = 0;

void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  char buf[64];
  int l = (len < 63) ? len : 63;
  memcpy(buf, data, l);
  buf[l] = '\0';
  Serial.print("got: ");
  Serial.println(buf);
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }
  esp_now_register_recv_cb(onRecv);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcast, 6);
  peer.channel = 0;          // use current WiFi channel (both boards default to the same)
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  Serial.println("ESP-NOW ready (broadcast). Sending PINGs...");
}

void loop() {
  if (millis() - last > 1000) {
    last = millis();
    char msg[32];
    sprintf(msg, "PING %ld", n++);
    esp_now_send(broadcast, (uint8_t *)msg, strlen(msg) + 1);
    Serial.print("sent ");
    Serial.println(msg);
  }
}
