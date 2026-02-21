# Architecture Overview

UnsignedLoud follows a modular DSP pipeline:

Voice
 ├─ Oscillator (wavetable)
 ├─ LFO
 ├─ ADSR
 ├─ Filter
 └─ Gain

↓ Mixer
↓ Soft Clip
↓ PCM 16-bit
↓ I2S (external handle)

## Design Decisions

- No heap allocation
- No hidden hardware initialization
- Fixed internal buffer
- Embedded deterministic behavior