/*
 * BB84 Quantum Key Distribution — Single-Chip Simulation (ESP32 / Arduino)
 * ------------------------------------------------------------------------
 * This sketch simulates the full BB84 protocol on ONE ESP32, playing all
 * three roles (Alice, Bob, and optionally Eve) to validate the protocol
 * logic before splitting it across real chips + an optical link.
 *
 * HONESTY NOTE: A real ESP32 has no single photons, so the quantum
 * measurement collapse cannot happen physically. It is modeled in software
 * by the single rule below:
 *     bases match    -> Bob receives Alice's true bit
 *     bases mismatch -> Bob receives a RANDOM bit (the "collapse")
 * That one line is where all the quantum physics lives.
 *
 * Bases:  0 = "+" (rectilinear)   1 = "x" (diagonal)
 *
 * Expected results:
 *   No eavesdropper -> QBER ~0%   (ideal channel, no noise modeled)
 *   Eve present     -> QBER ~25%  (intercept-resend disturbs the key)
 *
 * esp_random() is provided by the ESP32 core. WiFi.mode(WIFI_STA) in setup()
 * turns on the RF subsystem, so esp_random() draws on physical RF noise.
 */

// BB84 security threshold. Intercept-resend produces ~25% QBER; the
// theoretical BB84 security bound is ~11%. Anything above this -> discard.
#include <WiFi.h>
const float THRESHOLD = 0.11f;

// One hardware-random bit.
int randBit() {
  return (int)(esp_random() & 1u);
}

/*
 * Runs one complete BB84 exchange of `n` raw qubits.
 * Returns the QBER (fraction of sifted-key bits that disagree).
 * Computed in a single streaming pass — no arrays, so any n is memory-safe.
 */
float runProtocol(long n, bool evePresent, bool verbose) {
  long sifted = 0;   // positions kept (Alice & Bob chose the same basis)
  long errors = 0;   // sifted positions where their bits disagree

  if (verbose) {
    Serial.println("idx  aBit  aBase  bBase  ->  bBit   kept?");
  }

  for (long i = 0; i < n; i++) {
    int aBit  = randBit();   // Alice's random bit
    int aBase = randBit();   // Alice's random basis
    int bBase = randBit();   // Bob's random basis (he must guess)

    int received;            // the bit Bob actually measures

    if (!evePresent) {
      // No eavesdropper: matched basis -> true bit, else collapse to random.
      received = (bBase == aBase) ? aBit : randBit();
    } else {
      // Eve intercepts, measures in her own random basis, then re-sends.
      int eBase = randBit();
      int eBit  = (eBase == aBase) ? aBit : randBit();   // Eve's measurement
      // Eve re-transmits (eBit, eBase); Bob measures THAT qubit.
      received  = (bBase == eBase) ? eBit : randBit();
    }

    bool kept = (aBase == bBase);   // sifting: keep only matched bases
    if (kept) {
      sifted++;
      if (received != aBit) errors++;
    }

    if (verbose && i < 40) {        // cap printed rows so serial isn't flooded
      Serial.printf("%3ld   %d     %c      %c    ->   %d     %s\n",
                    i, aBit, aBase ? 'x' : '+', bBase ? 'x' : '+',
                    received, kept ? "keep" : "drop");
    }
  }

  float qber = (sifted > 0) ? (float)errors / (float)sifted : 0.0f;

  if (verbose) {
    Serial.printf("Sifted key length: %ld of %ld raw bits\n", sifted, n);
    Serial.printf("Errors in sifted key: %ld\n", errors);
    Serial.printf("QBER: %.1f%%\n", qber * 100.0f);
  }
  return qber;
}

// Prints the security verdict for a given QBER.
void verdict(float qber) {
  if (qber > THRESHOLD) {
    Serial.printf(">>> QBER %.1f%% exceeds %.0f%% threshold: "
                  "EAVESDROPPER DETECTED -- discard key.\n",
                  qber * 100.0f, THRESHOLD * 100.0f);
  } else {
    Serial.printf(">>> QBER %.1f%% within %.0f%% threshold: "
                  "channel SECURE -- keep key.\n",
                  qber * 100.0f, THRESHOLD * 100.0f);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  WiFi.mode(WIFI_STA);
  Serial.println("\n=== BB84 Quantum Key Distribution Simulation (ESP32) ===\n");

  // RUN 1: detailed exchange, no eavesdropper.
  Serial.println("--- RUN 1: No eavesdropper (64 qubits, first 40 shown) ---");
  float q1 = runProtocol(64, false, true);
  verdict(q1);
  Serial.println();

  // RUN 2: detailed exchange, Eve performing intercept-resend.
  Serial.println("--- RUN 2: Eve intercept-resend attack (64 qubits, first 40 shown) ---");
  float q2 = runProtocol(64, true, true);
  verdict(q2);
  Serial.println();

  // STATISTICS: average QBER over many qubits for a clean comparison.
  Serial.println("--- STATISTICS: 2000 qubits each ---");
  float qNoEve = runProtocol(2000, false, false);
  float qEve   = runProtocol(2000, true,  false);
  Serial.printf("Average QBER without Eve: %.1f%%  (expected ~0%%)\n",  qNoEve * 100.0f);
  Serial.printf("Average QBER with Eve:    %.1f%%  (expected ~25%%)\n", qEve   * 100.0f);

  Serial.println("\nDone. Press the reset button to run again.");
}

void loop() {
  // Everything runs once in setup(). Nothing to do here.
}
