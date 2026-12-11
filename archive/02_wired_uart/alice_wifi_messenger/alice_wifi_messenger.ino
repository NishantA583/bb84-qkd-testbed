/*
 * ALICE — standalone BB84 messenger with a phone web form.
 * Alice creates her own WiFi hotspot and serves a web page. A phone on the
 * "Alice-QKD" network opens http://192.168.4.1 and submits a message.
 * Alice runs a BB84 round with Bob (through Eve), sets GREEN/RED LEDs by the
 * QBER, and sends the message encrypted with the shared key. No computer needed.
 *
 * Link: Serial2  RX2=GPIO16 (Bob's replies), TX2=GPIO17 (to Eve -> Bob).
 * LEDs: GREEN=GPIO25, RED=GPIO26 (each via 220Ohm to GND).
 */

#include <WiFi.h>
#include <WebServer.h>

const char* AP_SSID = "Alice-QKD";
const char* AP_PASS = "quantum1234";     // 8+ chars; the phone uses this to connect

const int   N = 800;                     // qubits per round (~400 sifted bits)
const int   MAX_MSG = 40;                // max characters per message
const float THRESHOLD = 0.11f;

const int LED_GREEN = 25;
const int LED_RED   = 26;

WebServer server(80);

// result of the most recent send, for the web response page
float  lastQber = 0;
bool   lastSecure = true;
String lastMsg = "";

int randBit() { return (int)(esp_random() & 1u); }

String waitFor(char tag, unsigned long timeoutMs) {
  unsigned long start = millis();
  String line = "";
  while (millis() - start < timeoutMs) {
    if (Serial2.available()) {
      char c = Serial2.read();
      if (c == '\n') {
        if (line.length() >= 2 && line[0]==tag && line[1]==':') return line.substring(2);
        line = "";
      } else if (c != '\r') line += c;
    } else {
      yield();                            // keep WiFi/system healthy while waiting
    }
  }
  return "";
}

// Runs one BB84 round and sends `msg` encrypted (plus a checksum byte).
void sendSecure(String msg) {
  while (Serial2.available()) Serial2.read();

  uint8_t aBit[N], aBasis[N];
  String q = "";
  for (int i = 0; i < N; i++) {
    aBit[i]   = randBit();
    aBasis[i] = randBit();
    q += (char)('0' + (aBasis[i]*2 + aBit[i]));
  }
  Serial2.print("Q:"); Serial2.println(q);

  String r = waitFor('R', 6000);
  if ((int)r.length() < 2*N) { lastQber = -1; lastSecure = false; return; }

  String ab = "";
  for (int i = 0; i < N; i++) ab += (char)('0' + aBasis[i]);
  Serial2.print("A:"); Serial2.println(ab);

  String keyBits = "";
  int errors = 0, sifted = 0;
  for (int i = 0; i < N; i++) {
    uint8_t bBasis  = r[i] - '0';
    uint8_t bResult = r[N + i] - '0';
    if (bBasis == aBasis[i]) {
      sifted++;
      keyBits += (char)('0' + aBit[i]);
      if (bResult != aBit[i]) errors++;
    }
  }
  float qber = (sifted > 0) ? (float)errors/(float)sifted : 0.0f;
  bool secure = (qber <= THRESHOLD);
  digitalWrite(LED_GREEN, secure ? HIGH : LOW);
  digitalWrite(LED_RED,   secure ? LOW  : HIGH);

  int maxBytes = keyBits.length() / 8;
  int sendLen  = min((int)msg.length(), maxBytes - 1);
  if (sendLen < 0) sendLen = 0;
  uint8_t plain[64];
  uint8_t chk = 0;
  for (int b = 0; b < sendLen; b++) { plain[b] = (uint8_t)msg[b]; chk ^= plain[b]; }
  plain[sendLen] = chk;
  int total = sendLen + 1;

  String cipherHex = "";
  for (int b = 0; b < total; b++) {
    uint8_t kbyte = 0;
    for (int j = 0; j < 8; j++) kbyte = (kbyte << 1) | (keyBits[b*8 + j] - '0');
    uint8_t cb = plain[b] ^ kbyte;
    char hx[3]; sprintf(hx, "%02X", cb); cipherHex += hx;
  }
  Serial2.print("M:"); Serial2.println(cipherHex);

  lastQber = qber; lastSecure = secure; lastMsg = msg.substring(0, sendLen);
}

String pageHead(String title) {
  return "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
         "<title>" + title + "</title></head>"
         "<body style='font-family:sans-serif;max-width:420px;margin:24px auto;padding:0 16px;color:#222'>";
}

void handleRoot() {
  String html = pageHead("QKD Messenger") +
    "<h2>Quantum Secure Messenger</h2>"
    "<p>Type a secret message for Bob (up to " + String(MAX_MSG) + " characters).</p>"
    "<form action='/send' method='get'>"
    "<input name='msg' maxlength='" + String(MAX_MSG) + "' autofocus "
    "style='width:100%;padding:12px;font-size:16px;box-sizing:border-box'>"
    "<button type='submit' style='margin-top:14px;padding:12px 22px;font-size:16px'>Send securely</button>"
    "</form></body></html>";
  server.send(200, "text/html", html);
}

void handleSend() {
  String msg = server.arg("msg");
  msg.trim();
  if ((int)msg.length() > MAX_MSG) msg = msg.substring(0, MAX_MSG);
  if (msg.length() > 0) sendSecure(msg);

  String body;
  if (lastQber < 0) {
    body = "<p style='color:#b00'>No reply from Bob -- check the link and try again.</p>";
  } else if (lastSecure) {
    body = "<p>Sent: \"" + lastMsg + "\"</p><p>QBER: " + String(lastQber*100, 1) + "%</p>"
           "<p style='color:#0a0;font-weight:bold'>SECURE -- delivered safely to Bob.</p>";
  } else {
    body = "<p>Sent: \"" + lastMsg + "\"</p><p>QBER: " + String(lastQber*100, 1) + "%</p>"
           "<p style='color:#c00;font-weight:bold'>EAVESDROPPER DETECTED -- Bob's copy is scrambled.</p>";
  }
  String html = pageHead("Result") + "<h2>Result</h2>" + body +
                "<p><a href='/'>Send another</a></p></body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);

  WiFi.softAP(AP_SSID, AP_PASS);
  delay(300);
  server.on("/", handleRoot);
  server.on("/send", handleSend);
  server.begin();

  Serial.println("Alice ready.");
  Serial.print("Connect a phone to WiFi '"); Serial.print(AP_SSID);
  Serial.print("' (password "); Serial.print(AP_PASS); Serial.println(")");
  Serial.print("Then open http://"); Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
}
