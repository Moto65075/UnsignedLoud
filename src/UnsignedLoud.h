#ifndef UNSIGNED_LOUD_H
#define UNSIGNED_LOUD_H

#include <Arduino.h>
#include <driver/i2s_std.h>

/*
==============================================================
UnsignedLoud PRO
Professional Audio Synthesis Engine for ESP32
- Low power optimized
- i2s_std compatible (external handle)
- No dynamic allocation
- Internal buffer manager
==============================================================
*/

#define UL_MAX_VOICES        8
#define UL_WAVETABLE_SIZE    1024
#define UL_BUFFER_SAMPLES    256
#define UL_DEFAULT_SR        44100
#define UL_PI                3.14159265358979323846f

namespace UnsignedLoud {

/* ============================================================
   Wave Types
============================================================ */
enum WaveType {
    UL_WAVE_SINE,
    UL_WAVE_SQUARE,
    UL_WAVE_TRIANGLE,
    UL_WAVE_SAW,
    UL_WAVE_NOISE
};

/* ============================================================
   Envelope
============================================================ */
enum EnvState {
    UL_ENV_IDLE,
    UL_ENV_ATTACK,
    UL_ENV_DECAY,
    UL_ENV_SUSTAIN,
    UL_ENV_RELEASE
};

struct Envelope {
    float attack  = 0.01f;
    float decay   = 0.05f;
    float sustain = 0.7f;
    float release = 0.1f;

    float level   = 0.0f;
    EnvState state = UL_ENV_IDLE;
};

/* ============================================================
   LFO
============================================================ */
struct LFO {
    float frequency = 0.0f;
    float depth     = 0.0f;
    float phase     = 0.0f;
};

/* ============================================================
   1-Pole Lowpass Filter
============================================================ */
struct Filter {
    float cutoff     = 0.2f;   // 0.0 - 1.0
    float resonance  = 0.0f;   // reserved
    float z1         = 0.0f;
};

/* ============================================================
   Voice
============================================================ */
struct Voice {

    bool active      = false;

    float frequency  = 440.0f;
    float phase      = 0.0f;
    float amplitude  = 1.0f;

    WaveType wave    = UL_WAVE_SINE;

    Envelope env;
    LFO lfo;
    Filter filter;
};

/* ============================================================
   Engine
============================================================ */
class Engine {

public:

    /* ===== Constructor ===== */
    Engine();

    /* ===== Initialization =====
       Receives external i2s_std TX handle
    */
    void begin(
        i2s_chan_handle_t txHandle,
        uint32_t sampleRate = UL_DEFAULT_SR,
        uint8_t maxVoices = 4
    );

    void end();

    /* ===== Real-time Update =====
       Must be called frequently in loop()
    */
    void update();

    /* ===== Global Controls ===== */
    void setMasterVolume(float volume);
    void setSampleRate(uint32_t rate);

    uint32_t getSampleRate() const { return _sampleRate; }
    uint8_t  getVoiceCount() const { return _activeVoices; }

    /* ===== Note Control ===== */
    void noteOn(uint8_t voice, float frequency, float velocity = 1.0f);
    void noteOff(uint8_t voice);
    void allNotesOff();

    /* ===== Voice Configuration ===== */
    void setWave(uint8_t voice, WaveType type);

    void setADSR(uint8_t voice,
                 float attack,
                 float decay,
                 float sustain,
                 float release);

    void setLFO(uint8_t voice,
                float frequency,
                float depth);

    void setFilter(uint8_t voice,
                   float cutoff,
                   float resonance = 0.0f);

    /* ===== Percussion ===== */
    void kick(float velocity = 1.0f);
    void snare(float velocity = 1.0f);
    void hiHat(float velocity = 1.0f);

    /* ===== Utility ===== */
    bool isRunning() const { return _running; }

private:

    /* ===== Internal DSP ===== */
    float processVoice(Voice& v);
    float processEnvelope(Envelope& env);
    float processLFO(LFO& lfo);
    float processFilter(Filter& filter, float input);
    void  mixVoices(int16_t* buffer, size_t samples);
    void  softClip(float& sample);

    /* ===== Internal Buffer Manager ===== */
    void  clearBuffer();
    bool  hasActiveVoices() const;

private:

    i2s_chan_handle_t _i2sHandle = nullptr;

    Voice _voices[UL_MAX_VOICES];

    uint8_t  _activeVoices = 4;
    uint32_t _sampleRate   = UL_DEFAULT_SR;
    float    _masterVolume = 0.8f;

    int16_t  _dmaBuffer[UL_BUFFER_SAMPLES];

    bool _running = false;
};

} // namespace UnsignedLoud

#endif