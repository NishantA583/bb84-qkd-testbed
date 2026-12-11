# Development log

Reconstructed from the sketches in `archive/`. Dates are when each stage's files were last saved.

| Stage | Dates (2026) | What was built | What it showed |
|-------|--------------|----------------|----------------|
| 1. Single-chip simulation | May 30 | All three roles on one ESP32 (`bb84_simulation`) | Protocol logic is correct: ~0% QBER without Eve, ~25% with full intercept-resend over 2,000 qubits |
| 2. Wired UART | May 30–31 | Ping/echo link test; 2-board BB84 over crossed UART wires; Eve as a wired man-in-the-middle with a passthrough/intercept button; typed and phone-web-form messages encrypted with the sifted key, with a checksum showing tampering; 256-qubit CSV logger + `analyze_log.py` | The three-node architecture works end-to-end; Eve's attack scrambles the decrypted message; QBER can be logged and analysed |
| 3. Optical link | Jun 1–8 | LED and then KY-008 laser driven by UART TX, phototransistor receiver, OLED readout | Data crosses free space with no wire or shared ground between boards; 600 baud is reliable |
| 4. Two-board laser BB84 | Jun 8 | Qubits over the laser, ESP-NOW broadcast back-channel for bases and sifting, OLED SECURE/EAVESDROP verdict; Eve simulated inside Alice | Full protocol runs with the quantum and classical channels physically separated |
| 5. Three-board laser relay | Jun 10 – Jul 3 | Eve becomes a physical relay in the beam with variable interception fraction f; split-edge pin layout; rotated OLED; longer timeouts for the relay's added transit time | Current system (`firmware/`) |

## Photos

| | |
|---|---|
| ![Wired UART link test](images/01_wired_uart_link_test.jpg) | ![LED optical link](images/04_led_optical_link.jpg) |
| **Stage 2:** two boards on the crossed TX/RX/GND UART link test. | **Stage 3:** first free-space link, with an LED transmitter (left board) and a phototransistor receiver (right board). |
| ![Wired three-board, secure](images/02_wired_three_board_secure.jpg) | ![Wired three-board, eavesdropper](images/03_wired_three_board_eavesdropper.jpg) |
| **Stage 2:** three-board wired BB84 with Eve in passthrough. The green LED means QBER is under the threshold. | **Stage 2:** same setup with Eve intercepting. The red LED means QBER is over the 11% threshold and the eavesdropper is detected. |
| ![Laser link with serial output](images/05_laser_link_serial_output.jpg) | ![Two-board laser BB84](images/06_two_board_laser_bb84.jpg) |
| **Stage 3:** laser link at 600 baud, with the OLED receiver on the right and the sender's serial log on screen. | **Stage 4:** two-board BB84 over the laser, with Alice at the top and Bob at the bottom. |

## Debugging notes

- **Garbled serial on the laser link:** traced to Alice's laser wired to the wrong pin, then rewired.
- **Misaligned sifting after dropped bytes:** fixed by having Bob reject any block that isn't exactly N valid symbols.
- **OLED shorting 3V3 to GND on Eve's breadboard:** fixed by rotating the module 90° and rotating the display in software.
- **Optical crosstalk on Eve:** receiver and transmitter moved to opposite board edges.
