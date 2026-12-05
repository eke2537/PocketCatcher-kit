#include "Crane_ArmUnit.h"

#include <Arduino.h>
// arduino-pico に付属する Servo ライブラリ(PIO で 20ms 周期のパルスを出す)。
// 幅を変えると次の周期から効き、信号を止めるときはパルスを出し終えてから止まる(途中で切れた短いパルスを出さない)
#include <Servo.h>
#include <math.h>

// サーボの周期。指令はこの間隔で 1 回だけ更新する(ServoEasing と同じ)
#define UPDATE_INTERVAL_US 20000

typedef enum {
    POSE_REST,  // 信号を出し始めた直後か rest_arm の後(爪が閉じきる角度)。メンテナンスで直接動かした後もここ
    POSE_OPEN,
    POSE_CLOSED,
} pose_t;

typedef struct {
    int32_t from_us;
    int32_t to_us;
    int32_t now_us;
} side_motion_t;

static Crane_ArmUnit_config_t s_cfg;
static uint8_t s_left_gpio, s_right_gpio;
static Servo s_left_servo, s_right_servo;
static uint32_t s_last_update_us;
static bool s_signal_on;
static pose_t s_pose;
static bool s_weakened;
static int s_last_roll = -1;  // 直前の弱めの判定で引いた乱数(0〜99)。判定しなかったら -1
static side_motion_t s_left, s_right;
static uint32_t s_move_start_us;
static uint32_t s_move_ms;
static bool s_moving;

static uint16_t clamp_pulse(uint16_t us) {
    if (us < CRANE_ARMUNIT_PULSE_MIN_US) return CRANE_ARMUNIT_PULSE_MIN_US;
    if (us > CRANE_ARMUNIT_PULSE_MAX_US) return CRANE_ARMUNIT_PULSE_MAX_US;
    return us;
}

static uint8_t clamp_100(uint8_t v) {
    return v > 100 ? 100 : v;
}

// つかむ力 0〜100 を「爪が閉じきる角度」〜「最大の角度」へ直線で割り当てる
static int32_t power_to_us(const Crane_ArmUnit_arm_angle_t *cal, uint8_t power) {
    int32_t closed = cal->rest_pulse;
    int32_t span = (int32_t)cal->max_pulse - closed;
    return closed + span * clamp_100(power) / 100;
}

// 0〜1 の経過の割合を、始めと終わりの速さが 0 になる進み具合に変える。
// ServoEasing(ArminJo)の SINE の IN_OUT と同じ (1 − cos(πt)) / 2。途中の最高速度は一定の速さの場合の約 1.57 倍
static float ease_sine_in_out(float t) {
    return (1.0f - cosf((float)M_PI * t)) / 2.0f;
}

static void write_outputs(void) {
    s_left_servo.writeMicroseconds(s_left.now_us);
    s_right_servo.writeMicroseconds(s_right.now_us);
}

static void start_move(int32_t left_to, int32_t right_to, uint32_t ms) {
    s_left.from_us = s_left.now_us;
    s_left.to_us = left_to;
    s_right.from_us = s_right.now_us;
    s_right.to_us = right_to;
    s_move_start_us = micros();
    s_move_ms = ms;
    s_moving = true;
    // 次の更新は loop() で、前の更新から 20ms 経ったとき
}

static void move_to_power(uint8_t power, uint32_t ms) {
    start_move(power_to_us(&s_cfg.left, power), power_to_us(&s_cfg.right, power), ms);
}

static void store_config(const Crane_ArmUnit_config_t *config) {
    s_cfg = *config;
    Crane_ArmUnit_arm_angle_t *cals[] = {&s_cfg.left, &s_cfg.right};
    for (int i = 0; i < 2; i++) {
        cals[i]->open_pulse = clamp_pulse(cals[i]->open_pulse);
        cals[i]->rest_pulse = clamp_pulse(cals[i]->rest_pulse);
        cals[i]->max_pulse = clamp_pulse(cals[i]->max_pulse);
    }
    s_cfg.grip_power = clamp_100(s_cfg.grip_power);
    s_cfg.carry_power = clamp_100(s_cfg.carry_power);
    s_cfg.weaken_percent = clamp_100(s_cfg.weaken_percent);
}

void Crane_ArmUnit_setup(uint8_t left_gpio, uint8_t right_gpio, const Crane_ArmUnit_config_t *config) {
    store_config(config);
    s_left_gpio = left_gpio;
    s_right_gpio = right_gpio;
    // 信号を出すまでは端子を L にしておく
    pinMode(s_left_gpio, OUTPUT);
    digitalWrite(s_left_gpio, LOW);
    pinMode(s_right_gpio, OUTPUT);
    digitalWrite(s_right_gpio, LOW);

    s_signal_on = false;
    s_pose = POSE_REST;
    s_weakened = false;
    s_moving = false;
}

void Crane_ArmUnit_signal_on(void) {
    if (s_signal_on) return;
    s_left.now_us = s_left.from_us = s_left.to_us = s_cfg.left.rest_pulse;
    s_right.now_us = s_right.from_us = s_right.to_us = s_cfg.right.rest_pulse;
    s_pose = POSE_REST;
    s_weakened = false;
    s_moving = false;
    s_signal_on = true;
    // 最初のパルスから「爪が閉じきる角度」を出す(attach に初めの幅を渡す。ServoEasing の注意と同じく、始めの位置を決めずに出すと急に動くため)
    s_left_servo.attach(s_left_gpio, CRANE_ARMUNIT_PULSE_MIN_US, CRANE_ARMUNIT_PULSE_MAX_US, s_left.now_us);
    s_right_servo.attach(s_right_gpio, CRANE_ARMUNIT_PULSE_MIN_US, CRANE_ARMUNIT_PULSE_MAX_US, s_right.now_us);
    s_last_update_us = micros();
}

void Crane_ArmUnit_signal_off(void) {
    s_signal_on = false;
    s_moving = false;
    // 出しているパルスを出し終えてから止める。止めている間、端子は L
    s_left_servo.detach();
    s_right_servo.detach();
}

void Crane_ArmUnit_open_arm(void) {
    if (!s_signal_on) return;
    s_pose = POSE_OPEN;
    start_move(s_cfg.left.open_pulse, s_cfg.right.open_pulse, s_cfg.open_time_ms);
}

void Crane_ArmUnit_close_arm(void) {
    if (!s_signal_on) return;
    s_pose = POSE_CLOSED;
    s_weakened = false;
    move_to_power(s_cfg.grip_power, s_cfg.close_time_ms);
}

void Crane_ArmUnit_rest_arm(void) {
    if (!s_signal_on) return;
    s_pose = POSE_REST;
    move_to_power(0, s_cfg.close_time_ms);
}

void Crane_ArmUnit_move_to_pulse(uint16_t left_us, uint16_t right_us) {
    if (!s_signal_on) return;
    s_pose = POSE_REST;
    start_move(clamp_pulse(left_us), clamp_pulse(right_us), s_cfg.close_time_ms);
}

void Crane_ArmUnit_update_config(const Crane_ArmUnit_config_t *config) {
    store_config(config);
}

void Crane_ArmUnit_set_grip_power(uint8_t power) {
    s_cfg.grip_power = clamp_100(power);
    if (s_signal_on && s_pose == POSE_CLOSED && !s_weakened) {
        move_to_power(s_cfg.grip_power, s_cfg.close_time_ms);
    }
}

bool Crane_ArmUnit_maybe_weaken(void) {
    s_last_roll = -1;
    if (!s_signal_on || s_pose != POSE_CLOSED || s_weakened) return false;
    s_last_roll = (int)random(100);
    if (s_last_roll >= s_cfg.weaken_percent) return false;
    s_weakened = true;
    move_to_power(s_cfg.carry_power, s_cfg.weaken_time_ms);
    return true;
}

void Crane_ArmUnit_loop(void) {
    if (!s_signal_on || !s_moving) return;
    // サーボは 20ms に 1 回しか幅を読まないため、それより細かく書き換えない
    uint32_t now = micros();
    if (now - s_last_update_us < UPDATE_INTERVAL_US) return;
    s_last_update_us = now;
    uint32_t elapsed_us = now - s_move_start_us;
    uint32_t total_us = s_move_ms * 1000;
    if (elapsed_us >= total_us) {
        s_left.now_us = s_left.to_us;
        s_right.now_us = s_right.to_us;
        s_moving = false;
    } else {
        // 経過時間で割り当てるので、loop を呼ぶ間隔がぶれても全体の時間は変わらない
        float t = (float)elapsed_us / (float)total_us;
        float s = ease_sine_in_out(t);
        s_left.now_us = s_left.from_us + (int32_t)lroundf((float)(s_left.to_us - s_left.from_us) * s);
        s_right.now_us = s_right.from_us + (int32_t)lroundf((float)(s_right.to_us - s_right.from_us) * s);
    }
    write_outputs();
}

bool Crane_ArmUnit_is_moving(void) {
    return s_moving;
}

bool Crane_ArmUnit_was_weakened(void) {
    return s_weakened;
}

void Crane_ArmUnit_get_position(uint16_t *left_us, uint16_t *right_us) {
    *left_us = s_signal_on ? (uint16_t)s_left.now_us : 0;
    *right_us = s_signal_on ? (uint16_t)s_right.now_us : 0;
}

int Crane_ArmUnit_get_last_roll(void) {
    return s_last_roll;
}

const Crane_ArmUnit_config_t *Crane_ArmUnit_get_config(void) {
    return &s_cfg;
}
