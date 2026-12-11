# BB84 QKD Testbed on Three ESP32s

A three-node hardware testbed for the BB84 quantum key distribution protocol, built from ESP32 microcontrollers, laser modules, and phototransistors. **Alice** sends qubit states over a free-space laser link, **Eve** sits physically in the beam path as an intercept-resend relay, and **Bob** measures, sifts, and decides whether the channel is secure from the quantum bit error rate (QBER).

The testbed is the platform for my research question:

> **Can physical-layer signatures (timing latency and ADC pulse fingerprints) detect an optical man-in-the-middle relay in the regime where QBER cannot: when Eve relays at full fidelity (f = 0) and the error rate stays near zero?**

This models, on a classical channel, the class of attacks where an adversary controls the link without raising the error rate, such as the detector-blinding attacks demonstrated against commercial QKD systems (Lydersen et al., *Nature Photonics* 4, 686, 2010).

![architecture](docs/architecture.svg)

## Build photos

<table>
<tr>
<td width="33%"><img src="docs/images/05_laser_link_serial_output.jpg"><br><sub>Free-space laser link: the transmitter (left) sends <code>HELLO_OPTICAL_n</code> and the receiver's OLED (right) shows it. The sender's serial log is on screen.</sub></td>
<td width="33%"><img src="docs/images/06_two_board_laser_bb84.jpg"><br><sub>Two-board BB84 over the laser: Alice (top, laser module at right edge) and Bob (bottom, phototransistor), each with an OLED and button.</sub></td>
<td width="33%"><img src="docs/images/02_wired_three_board_secure.jpg"><br><sub>Wired three-board version with Eve in passthrough: green LED, channel secure.</sub></td>
</tr>
</table>

More photos of each stage are in the [development log](docs/development-log.md).

## What this is, and what it isn't

The "qubits" here are ordinary light pulses carrying bytes, not single photons. The measurement collapse is modeled in software: if Bob's basis matches Alice's he gets her bit, otherwise he gets a random bit. That one rule is where all the quantum behaviour lives, and every sketch says so in its header.

Because the channel is classical, there is no no-cloning guarantee. Eve *could* read every pulse perfectly. To model a quantum eavesdropper, Eve's firmware throws that knowledge away when she attacks a qubit: she picks a random basis, only learns the bit if her basis matches, and re-emits in her basis. That reproduces the ~25% QBER signature of a full intercept-resend attack.

I treat the classical channel as a deliberate choice rather than a shortcoming. It makes a relay attack cheap to build and repeat. That makes it possible to study the f = 0 case, where QBER is blind and only the physical layer can give the attacker away. Doing that systematically with single-photon hardware would be impractical.

## Hardware

| Role  | Board | Quantum channel | Classical channel | UI |
|-------|-------|-----------------|-------------------|----|
| Alice | ESP32 | KY-008 laser on GPIO13 (UART TX, 600 baud) via PN2222 | ESP-NOW broadcast | OLED (I²C 18/19), start/stop button D4 |
| Eve   | ESP32 | Phototransistor in on GPIO16, laser out on GPIO13 | not used yet | OLED (rotatable), button D4 steps f |
| Bob   | ESP32 | Phototransistor on GPIO16 (UART RX) + pulldown | ESP-NOW broadcast | OLED shows QBER + SECURE / EAVESDROP!, pause button D4 |

Each board uses a split-edge layout: the laser is on the VIN edge facing the next station, and the sensor and controls are on the 3V3 edge. On Eve this points her receiver and transmitter off opposite edges to limit optical crosstalk. Full wiring is in [`docs/wiring.md`](docs/wiring.md).

## Protocol (one round, N = 64 qubits)

1. **Alice → (laser) → Eve → (laser) → Bob:** `Q` + 64 symbols, each `'0' + 2·basis + bit`.
2. **Eve:** for each symbol, with probability *f* performs intercept-resend in a random basis, otherwise relays it unchanged. Her button steps *f* through 0, 25, 50, 75, 100%.
3. **Bob:** rejects any block that isn't exactly 64 valid symbols (so positions never misalign), measures each in a random basis, broadcasts `B` + his bases over ESP-NOW.
4. **Alice:** broadcasts `A` + her bases + `|` + her sifted bits.
5. **Bob:** sifts, compares, computes QBER, and flags an eavesdropper above 11%.

Expected QBER ≈ 0.25·*f*. Details and known simplifications are in [`docs/protocol.md`](docs/protocol.md).

## Repository layout

```
firmware/        current 3-board system (flash one sketch per board)
  alice/  bob/  eve/
archive/         how the project got here, kept on purpose
  01_single_chip_simulation/  all three roles on one ESP32
  02_wired_uart/              2- and 3-board BB84 over UART wires, encrypted
                              messaging demo, CSV data logger
  03_optical_link_tests/      first LED and laser free-space links
  04_two_board_laser/         BB84 over the laser + ESP-NOW back-channel
analysis/
  analyze_log.py   QBER statistics, detection / false-alarm rates, plots
docs/
  protocol.md  wiring.md  development-log.md  roadmap.md
```

## Building

1. Arduino IDE 2.x with the **ESP32 Arduino core 3.x** (the ESP-NOW receive callback uses the 3.x signature; see the note in `espnow_backchannel_test` for 2.x).
2. Libraries: **Adafruit SSD1306** and **Adafruit GFX**.
3. Flash `firmware/alice`, `firmware/eve`, `firmware/bob` to three boards. Line them up Alice → Eve → Bob and align the beams.
4. Open Bob's Serial Monitor at 115200 baud and press Alice's button to start. Use Eve's button to change *f*.

For analysis: `pip install numpy matplotlib`, then `python analysis/analyze_log.py`. The script currently reads the CSV format from the wired-UART logger in `archive/02_wired_uart/alice_logger`.

## Status

- [x] Single-chip simulation: QBER ≈ 0% without Eve and ≈ 25% with full intercept-resend
- [x] Wired 3-board BB84 with eavesdropper toggle, encrypted-message demo, CSV logger
- [x] Free-space optical link (LED, then laser) at 600 baud
- [x] ESP-NOW classical back-channel
- [x] Full BB84 over the laser, 2 boards
- [x] 3-board laser system with physical Eve relay and variable *f*
- [ ] **Validation gate:** Eve relaying at f = 0 with Bob reporting QBER ≈ 0
- [ ] Rigid optical bench (stability measured before and after mounting)
- [ ] Physical-layer detection: relay timing latency and ADC pulse-shape capture
- [ ] Data campaign: QBER vs. *f* sweeps, ROC curves for the physical-layer detector
- [ ] Hardware QRNG (avalanche + Zener noise sources) replacing `esp_random()`

See [`docs/roadmap.md`](docs/roadmap.md).

## Reference

L. Lydersen, C. Wiechers, C. Wittmann, D. Elser, J. Skaar, V. Makarov, "Hacking commercial quantum cryptography systems by tailored bright illumination," *Nature Photonics* 4, 686–689 (2010).

C. H. Bennett and G. Brassard, "Quantum cryptography: Public key distribution and coin tossing," *Proc. IEEE Int. Conf. on Computers, Systems and Signal Processing*, 175–179 (1984).

## Author

Nishant, Yorba Linda High School. Built for science fair (OCSEF / California State Science Fair pathway).

## License

MIT. See [LICENSE](LICENSE).
