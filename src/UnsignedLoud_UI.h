#ifndef UNSIGNED_LOUD_UI_H
#define UNSIGNED_LOUD_UI_H

#include "UnsignedLoud.h"

namespace UnsignedLoud {

class UI {
public:
    UI(Engine& engine);

    void success();
    void error();
    void click();
    void toggleOn();
    void toggleOff();
    void notification();
    void confirm();
    void powerOn();
    void powerOff();

    void update();

private:
    Engine& _engine;

    struct Event {
        bool active;
        uint8_t stage;
        uint32_t startTime;
        uint32_t duration;
        float f0;
        float f1;
    };

    Event _event;

    void startEvent(float f0, float f1, uint32_t duration);
};

}

#endif