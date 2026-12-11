# Protocol details

## Symbol encoding

Each qubit is one ASCII character: `'0' + 2·basis + bit`.

| char | basis | bit |
|------|-------|-----|
| `0`  | + (rectilinear) | 0 |
| `1`  | +               | 1 |
| `2`  | × (diagonal)    | 0 |
| `3`  | ×               | 1 |

A block is `Q` + N symbols + newline, sent as 600-baud 8N1 UART over the laser. 600 baud was the highest rate that crossed the free-space link reliably during the optical tests.

## Messages

| From → To | Channel | Format | Meaning |
|-----------|---------|--------|---------|
| Alice → Eve → Bob | laser | `Q<N symbols>` | qubit block |
| Bob → all | ESP-NOW broadcast | `B<N bases>` | Bob's measurement bases |
| Alice → all | ESP-NOW broadcast | `A<N bases>\|<sifted bits>` | Alice's bases and her sifted key |

## Measurement model

There are no single photons, so collapse is modeled in Bob's firmware:

```c
bResult[i] = (bBasis[i] == aliceBasis) ? aliceBit : random(2);
```

## Eve's attack model

For each incoming symbol, Eve attacks with probability *f*:

```c
if (random(100) < f) {
    eB   = random(2);
    eBit = (eB == inBasis) ? inBit : random(2);   // quantum-rule measurement
    emit(eB, eBit);                               // re-send in Eve's basis
} else {
    emit(inBasis, inBit);                         // faithful relay
}
```

Eve receives a classical byte and could copy it perfectly. The rule above makes her discard that advantage so she behaves like a quantum intercept-resend attacker. When she attacks a sifted position, she picks the wrong basis half the time, and Bob then gets the wrong bit half of those times. Expected QBER is therefore 0.5 × 0.5 × *f* = 0.25·*f*.

At *f* = 0, Eve is a perfect relay and QBER carries no information about her. That is the regime the research question targets.

## Robustness choices

- Bob accepts a block only if it has exactly N valid symbols. A dropped or corrupted byte would otherwise shift every later position and inflate QBER with errors that aren't Eve's.
- Alice waits up to 4 s for Bob's bases (the relay roughly doubles optical transit time) and starts a new round every ~2 s.
- Alice's start/stop button actually shuts off the UART and drives the laser pin low, so the laser is off between runs.

## Known simplifications (vs. real BB84)

These keep the testbed simple and are deliberate. Listing them is part of the honest framing.

1. **Alice broadcasts her whole sifted key.** A real implementation reveals only a random sample for QBER estimation and keeps the rest secret. Here QBER is computed over the full sifted key, which gives a cleaner measurement but means the key itself is public.
2. **No error correction or privacy amplification.** The testbed stops at the QBER decision.
3. **The classical channel is unauthenticated.** BB84 assumes an authenticated classical channel. ESP-NOW broadcast is neither authenticated nor encrypted.
4. **Collapse and Eve's limits are software rules,** as described above.
5. **Randomness comes from `esp_random()`** (RF-noise-seeded when the radio is on). A dedicated hardware QRNG is on the roadmap.
6. **QBER is shown as an integer percent** (integer division) on Bob's display. The 11% threshold is the standard BB84 security bound.
