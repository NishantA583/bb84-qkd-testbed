# Development log

Dates are when each stage's sketches were last saved (2026).

## 1. One-board simulation (May 30)

`archive/01_single_chip_simulation`. All three roles run on one ESP32 to check the protocol logic before splitting it across boards. Over 2,000 qubits it gave ~0% QBER without Eve and ~25% with full intercept-resend, which is what BB84 predicts.

## 2. Wired UART (May 30-31)

`archive/02_wired_uart`. First a ping/echo test to check the UART link between two boards (crossed TX/RX plus a shared ground). Then 2-board BB84 over the wires, then a third board as Eve in the middle with a button to switch between passthrough and intercept. I added a demo where Alice encrypts a typed message (and later one sent from a phone web page) with the sifted key, so when Eve intercepts, Bob's decrypted text comes out scrambled and the checksum fails. I also wrote a 256-qubit CSV logger and `analyze_log.py` to plot QBER.

![Wired UART link test](images/01_wired_uart_link_test.jpg)

Two boards on the UART link test.

![Wired three-board, secure](images/02_wired_three_board_secure.jpg)

Three boards, Eve in passthrough. Green LED = QBER under the threshold.

![Wired three-board, eavesdropper](images/03_wired_three_board_eavesdropper.jpg)

Same setup with Eve intercepting. Red LED = QBER over 11%, eavesdropper detected.

## 3. Optical link (Jun 1-8)

`archive/03_optical_link_tests`. Replaced the wire with light: first an LED, then a KY-008 laser, driven straight from UART TX, with a phototransistor on the receiving board's RX pin. No wire or shared ground between the boards. 600 baud was the fastest rate that came through reliably.

![LED optical link](images/04_led_optical_link.jpg)

First free-space link with an LED (left board) and phototransistor (right board).

![Laser link with serial output](images/05_laser_link_serial_output.jpg)

Laser link at 600 baud. The OLED receiver is on the right and the sender's serial log is on screen.

## 4. Two-board laser BB84 (Jun 8)

`archive/04_two_board_laser`. Full BB84 over the laser, with bases and sifting sent back over ESP-NOW and Bob's OLED showing SECURE or EAVESDROP. Eve was still simulated inside Alice at this point.

![Two-board laser BB84](images/06_two_board_laser_bb84.jpg)

Alice at the top, Bob at the bottom.

## 5. Three-board laser relay (Jun 10 - Jul 3)

`firmware/`. Eve became her own board sitting in the beam, with a button to set the interception fraction f. I moved to a split pin layout (laser on one edge, sensor and controls on the other), rotated Eve's OLED, and lengthened the timeouts since the relay adds transit time.

## Problems I ran into

- Garbled serial on the laser link: Alice's laser was wired to the wrong pin.
- Sifting got misaligned when bytes were dropped: fixed by having Bob reject any block that isn't exactly N valid symbols.
- Eve's OLED shorted 3V3 to GND on the breadboard: fixed by turning the module 90 degrees and rotating the display in software.
- Crosstalk on Eve: moved her receiver and transmitter to opposite edges of the board.
