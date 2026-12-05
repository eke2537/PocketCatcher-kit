#include "Crane_Button.h"

#include <Arduino.h>

typedef struct {
    bool pressed;         // チャタリングを取り除いた後の状態
    bool raw_last;        // 前に読んだ端子の状態(押されていれば true)
    uint32_t changed_at;  // 端子の状態が最後に変わった時刻(ミリ秒)
    bool pressed_event;
    bool released_event;
} button_state_t;

static Crane_Button_config_t s_cfg;
static button_state_t s_button[CRANE_BUTTON_MAX];

static bool read_raw(uint8_t i) {
    bool high = digitalRead(s_cfg.gpio[i]) == HIGH;
    return high != s_cfg.pressed_is_low;
}

void Crane_Button_setup(const Crane_Button_config_t *config) {
    s_cfg = *config;
    if (s_cfg.count > CRANE_BUTTON_MAX) s_cfg.count = CRANE_BUTTON_MAX;
    for (uint8_t i = 0; i < s_cfg.count; i++) {
        uint8_t gpio = s_cfg.gpio[i];
        switch (s_cfg.pull) {
            case CRANE_BUTTON_PULL_UP: pinMode(gpio, INPUT_PULLUP); break;
            case CRANE_BUTTON_PULL_DOWN: pinMode(gpio, INPUT_PULLDOWN); break;
            default: pinMode(gpio, INPUT); break;  // プルなし(外付けの抵抗)
        }
    }
    // 端子を入力にした直後は値が落ち着かないことがあるため、少し待ってから読む
    delayMicroseconds(100);
    uint32_t now = millis();
    for (uint8_t i = 0; i < s_cfg.count; i++) {
        bool raw = read_raw(i);
        s_button[i] = button_state_t{raw, raw, now, false, false};
    }
}

void Crane_Button_loop(void) {
    uint32_t now = millis();
    for (uint8_t i = 0; i < s_cfg.count; i++) {
        button_state_t *b = &s_button[i];
        bool raw = read_raw(i);
        if (raw != b->raw_last) {
            b->raw_last = raw;
            b->changed_at = now;
            continue;
        }
        if (raw != b->pressed && now - b->changed_at >= s_cfg.debounce_ms) {
            b->pressed = raw;
            if (raw) {
                b->pressed_event = true;
            } else {
                b->released_event = true;
            }
        }
    }
}

bool Crane_Button_is_pressed(uint8_t button) {
    if (button >= s_cfg.count) return false;
    return s_button[button].pressed;
}

bool Crane_Button_was_pressed(uint8_t button) {
    if (button >= s_cfg.count) return false;
    bool event = s_button[button].pressed_event;
    s_button[button].pressed_event = false;
    return event;
}

bool Crane_Button_was_released(uint8_t button) {
    if (button >= s_cfg.count) return false;
    bool event = s_button[button].released_event;
    s_button[button].released_event = false;
    return event;
}

void Crane_Button_clear(void) {
    for (uint8_t i = 0; i < s_cfg.count; i++) {
        s_button[i].pressed_event = false;
        s_button[i].released_event = false;
    }
}
