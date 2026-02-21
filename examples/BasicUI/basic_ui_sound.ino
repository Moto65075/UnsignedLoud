#include <Arduino.h>
#include <driver/i2s_std.h>
#include "UnsignedLoud.h"
#include "UnsignedLoud_UI.h"

/* ==============================
   I2S CONFIG (USER SIDE)
============================== */

i2s_chan_handle_t txHandle;

void initI2S() {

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
}

/* ==============================
   UnsignedLoud
============================== */

UnsignedLoud::Engine synth(txHandle);
UnsignedLoud::UI ui(synth);

#define BUTTON_PIN  0

void setup() {

    pinMode(BUTTON_PIN, INPUT_PULLUP);

    initI2S();

    synth.begin(txHandle, 44100, 4);

    ui.success(); // Play startup sound
}

void loop() {

    synth.update();
    ui.update();

    if (!digitalRead(BUTTON_PIN)) {
        ui.success();
        delay(200);
    }
}