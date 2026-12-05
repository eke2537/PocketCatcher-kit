#include "Crane_Axis.h"

#include <Arduino.h>

typedef struct {
    Crane_Axis_direction_t wanted;    // 指示された向き
    Crane_Axis_direction_t output;    // 今モーターにかけている向き(STOP はブレーキか、STBY が L)
    Crane_Axis_direction_t last_run;  // 最後に回した向き(逆転の前の待ちに使う)
    uint32_t braked_at_ms;            // ブレーキをかけ始めた時刻
} axis_state_t;

// 端のスイッチ 1 個の状態(雑音を取り除いた後)
typedef struct {
    int8_t gpio;          // なければ CRANE_AXIS_NO_PIN
    bool at_end;          // 雑音を取り除いた後の状態
    bool raw_last;        // 前に読んだ状態
    uint32_t changed_ms;  // 読んだ状態が最後に変わった時刻
} end_switch_t;

static Crane_Axis_config_t s_cfg;
static end_switch_t s_plus_end[CRANE_AXIS_MAX], s_minus_end[CRANE_AXIS_MAX];
static axis_state_t s_axis[CRANE_AXIS_MAX];
static bool s_driver_on;

static void write_pins(uint8_t axis, bool in1, bool in2) {
    digitalWrite(s_cfg.axis[axis].in1_gpio, in1 ? HIGH : LOW);
    digitalWrite(s_cfg.axis[axis].in2_gpio, in2 ? HIGH : LOW);
}

// ショートブレーキ(IN1=IN2=H)。逆起電力の電流を電源へ戻さないため、止めるときは必ずこれを使う
static void brake(uint8_t axis) {
    write_pins(axis, true, true);
    if (s_axis[axis].output != CRANE_AXIS_STOP) {
        s_axis[axis].braked_at_ms = millis();
    }
    s_axis[axis].output = CRANE_AXIS_STOP;
}

static void drive(uint8_t axis, Crane_Axis_direction_t direction) {
    bool forward = (direction == CRANE_AXIS_PLUS) != s_cfg.axis[axis].reverse;
    write_pins(axis, forward, !forward);
    s_axis[axis].output = direction;
    s_axis[axis].last_run = direction;
}

// 電源投入直後の端子はプルダウンで L のため、出力にした瞬間も L のまま
static void setup_output(uint8_t gpio) {
    pinMode(gpio, OUTPUT);
    digitalWrite(gpio, LOW);
}

static bool read_end(int8_t gpio) {
    return (digitalRead(gpio) == HIGH) == s_cfg.end_is_high;
}

// 一定時間続いた状態だけを採る(ボタンのチャタリング除去と同じ考え方)
static void update_end(end_switch_t *e, uint32_t now) {
    if (e->gpio < 0) return;
    bool raw = read_end(e->gpio);
    if (raw != e->raw_last) {
        e->raw_last = raw;
        e->changed_ms = now;
    }
    if (raw != e->at_end && now - e->changed_ms >= s_cfg.end_debounce_ms) {
        e->at_end = raw;
    }
}

static void setup_switch(end_switch_t *e, int8_t gpio) {
    e->gpio = gpio;
    e->at_end = false;
    e->raw_last = false;
    e->changed_ms = millis();
    if (gpio < 0) return;
    switch (s_cfg.end_pull) {
        case CRANE_AXIS_PULL_UP: pinMode(gpio, INPUT_PULLUP); break;
        case CRANE_AXIS_PULL_DOWN: pinMode(gpio, INPUT_PULLDOWN); break;
        default: pinMode(gpio, INPUT); break;  // プルなし(外付けの抵抗)
    }
    delayMicroseconds(100);  // 入力にした直後は値が落ち着かないことがあるため
    e->at_end = e->raw_last = read_end(gpio);
}

void Crane_Axis_setup(const Crane_Axis_config_t *config) {
    s_cfg = *config;
    if (s_cfg.count > CRANE_AXIS_MAX) s_cfg.count = CRANE_AXIS_MAX;

    if (s_cfg.standby_gpio >= 0) setup_output((uint8_t)s_cfg.standby_gpio);
    for (uint8_t i = 0; i < s_cfg.count; i++) {
        setup_output(s_cfg.axis[i].in1_gpio);
        setup_output(s_cfg.axis[i].in2_gpio);
        setup_switch(&s_plus_end[i], s_cfg.axis[i].plus_end_gpio);
        setup_switch(&s_minus_end[i], s_cfg.axis[i].minus_end_gpio);
        s_axis[i] = axis_state_t{};
    }
    s_driver_on = false;
}

void Crane_Axis_driver_on(void) {
    for (uint8_t i = 0; i < s_cfg.count; i++) {
        s_axis[i].wanted = CRANE_AXIS_STOP;
        brake(i);
    }
    if (s_cfg.standby_gpio >= 0) digitalWrite(s_cfg.standby_gpio, HIGH);
    s_driver_on = true;
}

void Crane_Axis_driver_off(void) {
    if (s_cfg.standby_gpio >= 0) digitalWrite(s_cfg.standby_gpio, LOW);
    for (uint8_t i = 0; i < s_cfg.count; i++) {
        write_pins(i, false, false);
        s_axis[i].wanted = CRANE_AXIS_STOP;
        s_axis[i].output = CRANE_AXIS_STOP;
    }
    s_driver_on = false;
}

void Crane_Axis_move(uint8_t axis, Crane_Axis_direction_t direction) {
    if (axis >= s_cfg.count) return;
    s_axis[axis].wanted = direction;
    Crane_Axis_loop();
}

void Crane_Axis_stop(uint8_t axis) {
    Crane_Axis_move(axis, CRANE_AXIS_STOP);
}

void Crane_Axis_stop_all(void) {
    for (uint8_t i = 0; i < s_cfg.count; i++) {
        s_axis[i].wanted = CRANE_AXIS_STOP;
    }
    Crane_Axis_loop();
}

void Crane_Axis_loop(void) {
    uint32_t now = millis();
    for (uint8_t i = 0; i < s_cfg.count; i++) {
        update_end(&s_plus_end[i], now);
        update_end(&s_minus_end[i], now);
    }
    if (!s_driver_on) return;
    for (uint8_t i = 0; i < s_cfg.count; i++) {
        axis_state_t *a = &s_axis[i];

        // 端に着いたら止め、指示も取り消す(スイッチがばたついても動き直さないため)
        if (a->wanted != CRANE_AXIS_STOP && Crane_Axis_is_at_end(i, a->wanted)) {
            a->wanted = CRANE_AXIS_STOP;
        }
        if (a->wanted == a->output) continue;

        if (a->output != CRANE_AXIS_STOP) {
            // 止める、または逆の向きへ変える。どちらもまずブレーキ
            brake(i);
        } else if (a->wanted != CRANE_AXIS_STOP) {
            // 前と逆の向きへ回すときは、ブレーキの後に待ってから回す
            bool reversing = a->last_run != CRANE_AXIS_STOP && a->last_run != a->wanted;
            if (!reversing || now - a->braked_at_ms >= s_cfg.reverse_wait_ms) {
                drive(i, a->wanted);
            }
        }
    }
}

bool Crane_Axis_is_running(uint8_t axis) {
    if (axis >= s_cfg.count) return false;
    return s_axis[axis].output != CRANE_AXIS_STOP;
}

bool Crane_Axis_is_at_end(uint8_t axis, Crane_Axis_direction_t direction) {
    if (axis >= s_cfg.count) return false;
    if (direction == CRANE_AXIS_PLUS) return s_plus_end[axis].at_end;
    if (direction == CRANE_AXIS_MINUS) return s_minus_end[axis].at_end;
    return false;
}
