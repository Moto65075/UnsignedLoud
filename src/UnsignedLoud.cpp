#include "UnsignedLoud.h"
#include <math.h>
#include <string.h>

using namespace UnsignedLoud;

/* ============================================================
   INTERNAL TABLES
============================================================ */

static float sineTable[UL_WAVETABLE_SIZE];

static void initSineTable() {
    for (int i = 0; i < UL_WAVETABLE_SIZE; i++) {
        sineTable[i] = sinf(2.0f * UL_PI * i / UL_WAVETABLE_SIZE);
    }
}

/* ============================================================
   CONSTRUCTOR
============================================================ */

Engine::Engine() {
    _sampleRate = UL_DEFAULT_SAMPLE_RATE;
    _masterVolume = 0.8f;
    _activeVoices = 4;
    _i2sHandle = nullptr;
    _running = false;
    _sequencerEnabled = false;

    memset(_voices, 0, sizeof(_voices));
    memset(_dmaBuffer, 0, sizeof(_dmaBuffer));
}

/* ============================================================
   BEGIN / END
============================================================ */

void Engine::begin(i2s_chan_handle_t handle,
                   uint32_t sampleRate,
                   uint8_t maxVoices) {

    _i2sHandle = handle;
    _sampleRate = sampleRate;
    _activeVoices = maxVoices;
    _masterVolume = 0.8f;

    initSineTable();
    _running = true;
}

void Engine::end() {
    _running = false;
}

/* ============================================================
   GLOBAL SETTINGS
============================================================ */

void Engine::setMasterVolume(float volume) {
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    _masterVolume = volume;
}

void Engine::setSampleRate(uint32_t rate) {
    _sampleRate = rate;
}

/* ============================================================
   VOICE CONFIG
============================================================ */

void Engine::setWave(uint8_t voice, WaveType type) {
    if (voice >= _activeVoices) return;
    _voices[voice].wave = type;
}

void Engine::setADSR(uint8_t voice,
                     float a, float d, float s, float r) {

    if (voice >= _activeVoices) return;

    _voices[voice].env.attack = a;
    _voices[voice].env.decay = d;
    _voices[voice].env.sustain = s;
    _voices[voice].env.release = r;
}

void Engine::setLFO(uint8_t voice,
                    float freq, float depth) {

    if (voice >= _activeVoices) return;

    _voices[voice].lfo.frequency = freq;
    _voices[voice].lfo.depth = depth;
}

void Engine::setFilter(uint8_t voice,
                       float cutoff, float resonance) {

    if (voice >= _activeVoices) return;

    _voices[voice].filter.cutoff = cutoff;
    _voices[voice].filter.resonance = resonance;
}

/* ============================================================
   NOTE CONTROL
============================================================ */

void Engine::noteOn(uint8_t voice,
                    float frequency,
                    float velocity) {

    if (voice >= _activeVoices) return;

    Voice& v = _voices[voice];
    v.active = true;
    v.frequency = frequency;
    v.amplitude = velocity;
    v.phase = 0.0f;

    v.env.level = 0.0f;
    v.env.state = UL_ENV_ATTACK;
}

void Engine::noteOff(uint8_t voice) {
    if (voice >= _activeVoices) return;
    _voices[voice].env.state = UL_ENV_RELEASE;
}

void Engine::allNotesOff() {
    for (int i = 0; i < _activeVoices; i++)
        _voices[i].env.state = UL_ENV_RELEASE;
}

/* ============================================================
   AUDIO UPDATE
============================================================ */

void Engine::update() {

    if (!_running || !_i2sHandle) return;

    mixVoices(_dmaBuffer, UL_BUFFER_SAMPLES);

    size_t written = 0;

    esp_err_t err = i2s_channel_write(
        _i2sHandle,
        _dmaBuffer,
        sizeof(_dmaBuffer),
        &written,
        0
    );

    // Se falhou ou não escreveu tudo, limpa buffer
    if (err != ESP_OK || written != sizeof(_dmaBuffer)) {
        memset(_dmaBuffer, 0, sizeof(_dmaBuffer));
    }
}

/* ============================================================
   VOICE DSP
============================================================ */

float Engine::processVoice(Voice& v) {

    if (!v.active) return 0.0f;

    float lfoMod = processLFO(v.lfo);

    float freq = v.frequency + lfoMod;

    float increment =
        (freq * UL_WAVETABLE_SIZE) / _sampleRate;

    v.phase += increment;

    if (v.phase >= UL_WAVETABLE_SIZE)
        v.phase -= UL_WAVETABLE_SIZE;

    int index = (int)v.phase;

    float sample = 0.0f;

    switch (v.wave) {
        case UL_WAVE_SINE:
            sample = sineTable[index];
            break;
        case UL_WAVE_SQUARE:
            sample = sineTable[index] > 0 ? 1.0f : -1.0f;
            break;
        case UL_WAVE_TRIANGLE:
            sample = asinf(sineTable[index]) * (2.0f / UL_PI);
            break;
        case UL_WAVE_SAW:
            sample = (2.0f * (v.phase / UL_WAVETABLE_SIZE)) - 1.0f;
            break;
        case UL_WAVE_NOISE:
            sample = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
            break;
    }

    float env = processEnvelope(v.env);

    sample *= env * v.amplitude;

    sample = processFilter(v.filter, sample);

    if (v.env.state == UL_ENV_IDLE)
        v.active = false;

    return sample;
}

/* ============================================================
   ENVELOPE
============================================================ */

float Engine::processEnvelope(Envelope& env) {

    float step;

    switch (env.state) {

        case UL_ENV_ATTACK:
            step = 1.0f / (env.attack * _sampleRate + 1);
            env.level += step;
            if (env.level >= 1.0f) {
                env.level = 1.0f;
                env.state = UL_ENV_DECAY;
            }
            break;

        case UL_ENV_DECAY:
            step = (1.0f - env.sustain)
                   / (env.decay * _sampleRate + 1);
            env.level -= step;
            if (env.level <= env.sustain) {
                env.level = env.sustain;
                env.state = UL_ENV_SUSTAIN;
            }
            break;

        case UL_ENV_RELEASE:
            step = env.sustain
                   / (env.release * _sampleRate + 1);
            env.level -= step;
            if (env.level <= 0.0f) {
                env.level = 0.0f;
                env.state = UL_ENV_IDLE;
            }
            break;

        default:
            break;
    }

    return env.level;
}

/* ============================================================
   LFO
============================================================ */

float Engine::processLFO(LFO& lfo) {

    if (lfo.depth == 0.0f) return 0.0f;

    lfo.phase += (lfo.frequency * UL_WAVETABLE_SIZE) / _sampleRate;

    if (lfo.phase >= UL_WAVETABLE_SIZE)
        lfo.phase -= UL_WAVETABLE_SIZE;

    int idx = (int)lfo.phase;

    return sineTable[idx] * lfo.depth;
}

/* ============================================================
   FILTER (1-POLE LOWPASS)
============================================================ */

float Engine::processFilter(Filter& filter, float input) {

    float c = filter.cutoff;

    filter.z1 = filter.z1 + c * (input - filter.z1);

    return filter.z1;
}

/* ============================================================
   MIXER
============================================================ */

void Engine::mixVoices(int16_t* buffer, size_t samples) {

    bool anyActive = false;

    for (size_t i = 0; i < samples; i++) {

        float mix = 0.0f;

        for (int v = 0; v < _activeVoices; v++) {
            float s = processVoice(_voices[v]);
            mix += s;
            if (_voices[v].active)
                anyActive = true;
        }

        mix *= _masterVolume;

        softClip(mix);

        buffer[i] = (int16_t)(mix * 32767.0f);
    }

    // Se nenhuma voz ativa, limpa completamente
    if (!anyActive) {
        memset(buffer, 0, samples * sizeof(int16_t));
    }
}

/* ============================================================
   SOFT CLIP
============================================================ */

void Engine::softClip(float& x) {
    x = x / (1.0f + fabsf(x));
}