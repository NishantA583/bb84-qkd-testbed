# Roadmap

1. **Validate f = 0.** With Eve relaying untouched, Bob must report QBER ≈ 0 over many rounds. Nothing after this means anything until it holds.
2. **Optical bench.** A single-plank bench with an index-hole fence, identical station plates, and shrouds against stray light. Stability is measured, not assumed: run f = 0 on loose breadboards under tapping stress, repeat on the bench, and compare.
3. **Premise tests for physical-layer detection.**
   - *Timing:* the relay adds receive-decode-re-transmit latency. Measure round-trip and inter-block timing with and without Eve.
   - *Pulse shape:* capture Bob's phototransistor signal on ADC1 (GPIO34) and compare rise time, amplitude, and shape for direct vs. relayed light.
4. **Data campaign.** QBER vs. f sweeps (0–100%) against the 0.25·f prediction. ROC curves for the physical-layer detector at f = 0.
5. **Strengtheners.** Cross-validate the QBER model on IBM Quantum hardware. Replace `esp_random()` with the dual-source hardware QRNG (2N3904 avalanche + 3.3 V Zener, two-stage MCP6292 amplifier into GPIO34).
6. **PCB.** Move from perfboard to KiCad PCBs once pin assignments stop changing.
