# Wiring

All three boards are ESP32 DevKit-style boards. Every button is wired to GND and read with `INPUT_PULLUP`. Every OLED is a 128×64 SSD1306 at I²C address 0x3C.

## Laser transmitter (Alice and Eve), VIN-side edge

```
GPIO13 (D13) ── 1 kΩ ── PN2222 base
PN2222 emitter ──────── GND
PN2222 collector ────── KY-008 "−"
KY-008 "S" ──────────── VIN (5 V)    (KY-008 has its own series resistor)
```

The laser is driven by `Serial2` TX remapped to GPIO13. A UART idle-high line keeps the laser on between bytes, and start bits and 0-bits switch it off.

## Phototransistor receiver (Eve and Bob), 3V3-side edge

```
collector ── 3V3
emitter ──┬── GPIO16 (RX2)
          └── pulldown resistor ── GND
```

Eve uses a 20 kΩ pulldown. The original optical receiver tests used 10 kΩ.

## OLED (all boards), 3V3-side edge

```
VCC → 3V3   GND → GND   SDA → GPIO18 (D18)   SCL → GPIO19 (D19)
```

On Eve's breadboard the OLED's 4-pin header would land in one connected row and short 3V3 to GND. The module is mounted turned 90° so each pin gets its own row, and `OLED_ROTATION` in `eve.ino` rotates the drawing to match (1 or 3; 0 for a flat module).

## Buttons, 3V3-side edge

| Board | Pin | Function |
|-------|-----|----------|
| Alice | D4 | start / stop (laser fully off when stopped) |
| Eve   | D4 | step interception fraction f: 0 → 25 → 50 → 75 → 100% |
| Bob   | D4 | pause / resume |

Alice's button was moved from D27 to D4 when the boards switched to the split-edge layout.
