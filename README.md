# UnsignedLoud

> Professional low-power audio synthesis engine for ESP32  
> Deterministic. Embedded-first. Hardware-transparent.

UnsignedLoud is a real-time procedural audio synthesis engine designed for ESP32 microcontrollers using the modern `i2s_std` API (ESP-IDF 5+ compatible).

It provides polyphonic synthesis, ADSR envelopes, LFO modulation, filtering, and internal buffer management — without allocating heap memory or initializing hardware internally.

---

## Features

- Up to 8-voice polyphony
- Per-voice ADSR envelope
- Per-voice LFO modulation
- 1-pole low-pass filter
- 1024-sample wavetable oscillator
- Soft clipping output stage
- Internal PCM buffer manager
- No dynamic memory allocation
- No hidden I2S initialization
- Compatible with MAX98357A and I2S DACs
- Optimized for low-power ESP32 devices
- Optional UI sound module

---

## Design Philosophy

UnsignedLoud follows strict embedded principles:

### It does NOT:
- Allocate heap memory
- Configure I2S internally
- Use blocking delays
- Hide hardware access

### It DOES:
- Provide deterministic DSP
- Keep the user in full hardware control
- Optimize CPU usage
- Maintain predictable real-time behavior

---

## Requirements

- ESP32 (WROOM / WROVER / Classic)
- ESP-IDF 5+ or Arduino core with `i2s_std`
- I2S DAC or amplifier (e.g., MAX98357A)

---

## Quick Start

### 1️⃣ Initialize I2S (User Side)

UnsignedLoud requires a pre-configured I2S TX channel.

Example using `i2s_std`:

```cpp
i2s_chan_handle_t txHandle;

i2s_chan_config_t chan_cfg =
    I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);

i2s_new_channel(&chan_cfg, &txHandle, NULL);

i2s_std_config_t std_cfg = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(44100),
    .slot_cfg = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(
        I2S_DATA_BIT_WIDTH_16BIT,
        I2S_SLOT_MODE_MONO
    ),
    .gpio_cfg = {
        .mclk = I2S_GPIO_UNUSED,
        .bclk = GPIO_NUM_26,
        .ws   = GPIO_NUM_25,
        .dout = GPIO_NUM_22,
        .din  = I2S_GPIO_UNUSED,
    },
};

i2s_channel_init_std_mode(txHandle, &std_cfg);
i2s_channel_enable(txHandle);
```

---

### 2️⃣ Create the Engine

```cpp
#include "UnsignedLoud.h"

UnsignedLoud::Engine synth;

void setup() {
    synth.begin(txHandle, 44100, 4); // handle, sampleRate, maxVoices
}
```

---

### 3️⃣ Play a Note

```cpp
synth.setWave(0, UnsignedLoud::UL_WAVE_SINE);
synth.noteOn(0, 440.0f, 1.0f);
```

---

### 4️⃣ Run the Audio Engine

```cpp
void loop() {
    synth.update();
}
```

---

## UI Sound Module

UnsignedLoud includes a lightweight procedural UI sound module:

```cpp
UnsignedLoud::UI ui(synth);

ui.success();
ui.error();
ui.click();
ui.notification();
ui.powerOn();
```

Call `ui.update()` together with `synth.update()` inside your main loop.

---

## Audio Architecture

```
Voice
 ├─ Oscillator (wavetable)
 ├─ LFO
 ├─ ADSR
 ├─ Filter
 └─ Gain
        ↓
      Mixer
        ↓
    Soft Clip
        ↓
   PCM 16-bit
        ↓
     I2S DMA
```

---

## Performance (ESP32 @ 240MHz)

| Voices | Estimated CPU Usage |
|--------|--------------------|
| 2      | ~5% |
| 4      | ~10% |
| 8      | ~20% |

*(Approximate values depending on modulation and filtering.)*

---

## Low Power Recommendations

- Use 22050 Hz sample rate
- Limit active voices to 2–4
- Disable unused voices
- Avoid excessive LFO modulation
- Slightly reduce master gain to minimize clipping computation

---

## Roadmap

- Voice stealing system
- Fixed-point (Q15) DSP mode
- Stereo support
- Lightweight reverb
- Arpeggiator
- MIDI input
- Ultra-low-power mode

---

## License

MIT License

---

## About

UnsignedLoud is built for engineers who need expressive sound generation on constrained hardware without sacrificing control or predictability.

Embedded first. Deterministic always.