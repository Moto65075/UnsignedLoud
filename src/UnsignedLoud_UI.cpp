#include "UnsignedLoud_UI.h"

using namespace UnsignedLoud;

UI::UI(Engine& engine) : _engine(engine) {
    _event.active = false;
}

void UI::startEvent(float f0, float f1, uint32_t duration) {

    _event.active = true;
    _event.startTime = millis();
    _event.duration = duration;
    _event.f0 = f0;
    _event.f1 = f1;
    _event.stage = 0;

    _engine.setWave(0, UL_WAVE_TRIANGLE);
    _engine.setADSR(0, 0.01f, 0.08f, 0.4f, 0.12f);
}

void UI::update() {

    if (!_event.active) return;

    uint32_t now = millis();
    uint32_t elapsed = now - _event.startTime;

    if (elapsed >= _event.duration) {
        _engine.noteOff(0);
        _event.active = false;
        return;
    }

    float t = (float)elapsed / _event.duration;
    float freq = _event.f0 + (_event.f1 - _event.f0) * t;

    _engine.noteOn(0, freq, 0.9f);
}

/* ============================================================
   UI SOUNDS
============================================================ */

void UI::success() {
    startEvent(523.25f, 659.25f, 220); // C5 → E5
}

void UI::error() {
    startEvent(659.25f, 392.00f, 260); // E5 → G4 descendo
}

void UI::click() {
    startEvent(1200.0f, 1000.0f, 60);
}

void UI::toggleOn() {
    startEvent(440.0f, 660.0f, 120);
}

void UI::toggleOff() {
    startEvent(660.0f, 440.0f, 120);
}

void UI::notification() {
    startEvent(784.0f, 1046.5f, 180);
}

void UI::confirm() {

    _engine.setWave(0, UL_WAVE_SINE);
    _engine.setADSR(0, 0.01f, 0.05f, 0.6f, 0.15f);

    _engine.noteOn(0, 523.25f, 0.8f);
    _engine.noteOn(1, 1046.5f, 0.3f);
}

void UI::powerOn() {
    startEvent(220.0f, 880.0f, 400);
}

void UI::powerOff() {
    startEvent(880.0f, 220.0f, 400);
}