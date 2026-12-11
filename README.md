# BB84 QKD testbed (3x ESP32)

This is a hardware version of the BB84 quantum key distribution protocol that I built with three ESP32 boards, laser modules and phototransistors. Alice sends qubits over a laser beam, Eve sits in the beam path and can intercept and resend them, and Bob measures them and uses the quantum bit error rate (QBER) to decide whether someone is listening.

*Firmware developed May-July 2026; repository created December 2026 to share the project.*

I designed the system, the attack model and the experiment, built and wired the hardware, and tested and debugged it on the bench. I used an AI assistant to write the firmware and analysis code from my specifications, and I can explain and modify all of it.

## Research question

Can physical-layer signatures (timing latency and ADC pulse shape) detect an optical man-in-the-middle relay when QBER can't, meaning when Eve relays at full fidelity (f = 0) and the error rate stays near zero?

This is a classical-channel model of attacks like the detector-blinding attacks on commercial QKD systems (Lydersen et al., Nature Photonics 2010), where the attacker controls the link without raising the error rate.

## Photos

<table>
<tr>
<td width="33%"><img src="docs/images/05_laser_link_serial_output.jpg"><br><sub>Laser link test. The transmitter (left) sends HELLO_OPTICAL_n and the receiver's OLED (right) shows it.</sub></td>
<td width="33%"><img src="docs/images/06_two_board_laser_bb84.jpg"><br><sub>BB84 over the laser with two boards. Alice is at the top, Bob at the bottom.</sub></td>
<td width="33%"><img src="docs/images/02_wired_three_board_secure.jpg"><br><sub>Wired three-board version, Eve in passthrough (green = secure).</sub></td>
</tr>
</table>

More photos of each stage are in the [development log](docs/development-log.md).

## How it works

The qubits are normal light pulses carrying bytes, not single photons, so the "collapse" is simulated: if Bob picks the same basis as Alice he gets her bit, otherwise he gets a random bit.

Since the channel is classical, Eve could copy every pulse perfectly. To make her act like a real intercept-resend attacker, her firmware only uses what she would actually learn: she picks a random basis, only keeps the bit if her basis matches, and resends in her own basis. At f = 100% this gives the expected ~25% QBER.

I chose a classical channel on purpose. It makes a relay attack cheap to build and repeat, which is what I need to study the f = 0 case.

One round (N = 64):

1. Alice sends `Q` + 64 symbols over the laser. Each symbol is `'0' + 2*basis + bit`.
2. Eve attacks each symbol with probability f (her button cycles 0/25/50/75/100%), otherwise passes it through.
3. Bob throws out any block that isn't exactly 64 valid symbols, measures the rest in random bases, and sends his bases over ESP-NOW.
4. Alice sends her bases and her sifted bits over ESP-NOW.
5. Bob computes the QBER and shows SECURE or EAVESDROP! (threshold 11%).

Expected QBER is about 0.25 x f. More detail, and the shortcuts I took, are in [docs/protocol.md](docs/protocol.md).

## Hardware

- 3x ESP32 DevKit boards
- KY-008 laser modules driven from GPIO13 through a PN2222
- Phototransistors on GPIO16 (UART RX) with a pulldown resistor
- An SSD1306 OLED (I2C on pins 18/19) and a button on D4 on each board

The laser is on the VIN side of each board and the sensor and controls are on the 3V3 side, so on Eve the receiver and transmitter face opposite ways to cut down on crosstalk. Wiring is in [docs/wiring.md](docs/wiring.md).

## Files

- `firmware/` - current alice, bob and eve sketches
- `archive/` - earlier versions, from a one-board simulation to wired UART to the first laser links
- `analysis/analyze_log.py` - QBER stats and plots (right now it reads the CSV from the wired logger in `archive/02_wired_uart/alice_logger`)
- `docs/` - protocol, wiring, development log with photos, roadmap

## Running it

You need Arduino IDE 2 with ESP32 core 3.x and the Adafruit SSD1306 and GFX libraries. Flash `firmware/alice`, `firmware/eve` and `firmware/bob`, line the boards up Alice -> Eve -> Bob, open Bob's Serial Monitor at 115200 baud and press Alice's button. Eve's button changes f.

## Status

Done:
- One-board simulation (QBER ~0% without Eve, ~25% with Eve)
- Wired 3-board version with an eavesdropper toggle, encrypted message demo and CSV logger
- LED and laser free-space links at 600 baud
- ESP-NOW back-channel
- BB84 over the laser with 2 boards, then 3 boards with a physical Eve
- Eve at f = 0 (full-fidelity relay) over the laser: QBER ~0% across 100 rounds (October 2026, boards on loose breadboards)

Next:
- Build a rigid optical bench
- Timing and ADC pulse-shape measurements for detecting the relay
- QBER vs. f sweeps and ROC curves
- Hardware QRNG to replace `esp_random()`

## References

- C. H. Bennett and G. Brassard, "Quantum cryptography: Public key distribution and coin tossing," Proc. IEEE Int. Conf. on Computers, Systems and Signal Processing, 175-179 (1984).
- L. Lydersen et al., "Hacking commercial quantum cryptography systems by tailored bright illumination," Nature Photonics 4, 686-689 (2010).

Nishant, Yorba Linda High School. MIT license, see [LICENSE](LICENSE).
