// プレイの流れ。遊び方を変えたいときはこのファイルを直す。
//
// 読み方
//   game_loop() の switch に、状態(待機・X 移動・下降 …)ごとの処理が上から順に並んでいる。
//   各状態は「条件がそろったら、次の動きを始めて enter(次の状態) を呼ぶ」という形になっている。
//   よく使う関数の例(詳しくは src/ の中の .h)
//     Crane_Axis_move(AXIS_Z, CRANE_AXIS_MINUS)     Z を下げ始める(+ は上、− は下)
//     Crane_Axis_is_at_end(AXIS_X, CRANE_AXIS_PLUS) X 最大のスイッチが入っていれば true
//     Crane_Button_is_pressed(BUTTON_1)             ボタン 1 を押していれば true
//     Crane_ArmUnit_open_arm() / close_arm()        爪を開く / 閉じる
//   時間を待つときは delay() を使わず、s_now(今の時刻、ミリ秒)と比べる(待っている間もスイッチを見続けるため)。
//   何をしたかを log_line() でシリアルモニタに 1 行ずつ出す(日本語)。

#include "game.h"

#include <Arduino.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "settings.h"
#include "src/Crane_ArmUnit/Crane_ArmUnit.h"
#include "src/Crane_Axis/Crane_Axis.h"
#include "src/Crane_Button/Crane_Button.h"
#include "src/Crane_StatusLED/Crane_StatusLED.h"

static game_settings_t s_set;
static game_state_t s_state;
static uint32_t s_now;
static uint32_t s_last_loop;
static uint32_t s_state_since;  // 今の状態に入った時刻
static uint32_t s_wait_since;   // 待ちを始めた時刻(爪が動き終えた時刻)
static bool s_waiting;          // 爪が動き終えて待っている最中なら true

// ボタンで動かしたときに X・Y のモーターが回っていた時間(移動中の弱めの判定の時点の見積もりに使う)
static uint32_t s_x_run_ms, s_y_run_ms;
static bool s_weaken_pending;
static uint32_t s_weaken_at;
static bool s_end_logged;  // ボタンで動かしている軸が端で止まったことを表示したら true
static bool s_rise_judged;  // このプレイで上昇中の弱めの判定をしたら true

// 時間を「1.23秒」の形で表示するための書式と引数
#define SEC_FMT "%lu.%02lu秒"
#define SEC(ms) (unsigned long)((ms) / 1000), (unsigned long)((ms) % 1000 / 10)

// シリアルモニタに 1 行出す(起動からの時間つき)。USB をつないでいないときと、送信の空きが足りないときは捨てる。
// 空きがないと Serial は最大 1 秒待つため、待たずに捨てて、ウォッチドッグ(2 秒)にかからないようにする
static void log_line(const char *fmt, ...) {
    char buf[200];
    int head = snprintf(buf, sizeof buf, "[" SEC_FMT "] ", SEC(s_now));
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf + head, sizeof buf - head - 2, fmt, ap);
    va_end(ap);
    size_t len = strlen(buf);
    buf[len++] = '\r';
    buf[len++] = '\n';
    if (!Serial || Serial.availableForWrite() < (int)len) return;
    Serial.write((const uint8_t *)buf, len);
}

static uint8_t grip_power(void) {
    return Crane_ArmUnit_get_config()->grip_power;
}

// 弱めの判定をして、結果を表示する(which は「上昇中」「上端」「移動中」)
static void weaken_and_log(const char *which) {
    const Crane_ArmUnit_config_t *c = Crane_ArmUnit_get_config();
    bool hit = Crane_ArmUnit_maybe_weaken();
    int roll = Crane_ArmUnit_get_last_roll();
    if (hit) {
        log_line("%s弱め判定: 乱数%d < 確率%u → 当たり。パワー%u→%u", which, roll, c->weaken_percent, c->grip_power,
                 c->carry_power);
    } else if (roll >= 0) {
        log_line("%s弱め判定: 乱数%d ≥ 確率%u → 外れ。パワー%u維持", which, roll, c->weaken_percent, c->grip_power);
    } else {
        log_line("%s弱め判定: なし(弱め済み)", which);
    }
}

// ボタンで動かしている軸が端のスイッチで止まったら 1 回だけ表示する
static void log_if_stopped_at_end(uint8_t axis, uint32_t run_ms, const char *name) {
    if (!s_end_logged && run_ms > 0 && !Crane_Axis_is_running(axis) && Crane_Axis_is_at_end(axis, CRANE_AXIS_PLUS)) {
        s_end_logged = true;
        log_line("%s 端到達・停止", name);
    }
}

static void show_color(const led_color_t &color) {
    Crane_StatusLED_show(color.red, color.green, color.blue);
}

// 状態ごとの LED の色(色そのものは settings.cpp)
static void show_led(game_state_t state) {
    if (state < GAME_IDLE) {
        show_color(COLOR_STARTING);
    } else if (state == GAME_IDLE) {
        show_color(COLOR_IDLE);
    } else {
        show_color(COLOR_PLAYING);
    }
}

static void enter(game_state_t state) {
    s_state = state;
    s_state_since = s_now;
    s_waiting = false;
    s_end_logged = false;
    show_led(state);
}

static bool both_at_origin(void) {
    return Crane_Axis_is_at_end(AXIS_X, CRANE_AXIS_MINUS) && Crane_Axis_is_at_end(AXIS_Y, CRANE_AXIS_MINUS);
}

// 爪が動き終えてから wait_ms 経ったら true
static bool arm_done_and_waited(uint32_t wait_ms) {
    if (Crane_ArmUnit_is_moving()) return false;
    if (!s_waiting) {
        s_waiting = true;
        s_wait_since = s_now;
    }
    return s_now - s_wait_since >= wait_ms;
}

// 移動中(原点へ戻る途中)の弱めの判定の時点を決める
static void plan_second_weaken(void) {
    uint32_t estimate = s_x_run_ms > s_y_run_ms ? s_x_run_ms : s_y_run_ms;
    s_weaken_pending = false;
    if (Crane_ArmUnit_was_weakened()) {
        log_line("移動中弱め判定: なし(弱め済み)");
        return;
    }
    if (estimate < s_set.weaken_min_return_ms) {
        log_line("移動中弱め判定: なし(戻る時間 " SEC_FMT " < " SEC_FMT ")", SEC(estimate), SEC(s_set.weaken_min_return_ms));
        return;
    }
    uint8_t lo = s_set.weaken_ratio_min;
    uint8_t hi = s_set.weaken_ratio_max < lo ? lo : s_set.weaken_ratio_max;
    uint32_t ratio = (uint32_t)random(lo, hi + 1);  // lo〜hi(%)のどれか
    uint32_t after = (uint32_t)((uint64_t)estimate * ratio / 100);
    s_weaken_at = s_now + after;
    s_weaken_pending = true;
    log_line("移動中弱め判定予定: " SEC_FMT "後(戻る時間 " SEC_FMT " × %lu%%)", SEC(after), SEC(estimate), (unsigned long)ratio);
}

void game_setup(const game_settings_t *settings, uint32_t now_ms) {
    s_set = *settings;
    s_now = now_ms;
    s_last_loop = now_ms;
    enter(GAME_STARTING);
}

void game_loop(uint32_t now_ms) {
    s_now = now_ms;
    uint32_t dt = now_ms - s_last_loop;
    s_last_loop = now_ms;

    switch (s_state) {
        // ---- 起動時: 電源が落ち着くのを待ち、Z 上端・X 最小・Y 最小のスイッチと爪を 1 回ずつ動かして待機へ ----
        // Z 上端 → その位置で爪を開いて閉じる → 力を抜いて X・Y 最小(原点)→ 爪の信号を止めて待機。
        // 待つのは最初の driver_wait_ms だけで、ほかは動き終えたらすぐ次へ進む
        case GAME_STARTING:
            if (s_now - s_state_since >= s_set.driver_wait_ms) {
                log_line("起動時の確認開始: Z 上昇");
                Crane_Axis_driver_on();
                Crane_Axis_move(AXIS_Z, CRANE_AXIS_PLUS);
                enter(GAME_HOMING_Z);
            }
            break;

        case GAME_HOMING_Z:
            if (Crane_Axis_is_at_end(AXIS_Z, CRANE_AXIS_PLUS)) {
                log_line("Z 上端到達 → 爪 開");
                Crane_ArmUnit_signal_on();
                Crane_ArmUnit_open_arm();
                enter(GAME_CHECK_OPEN);
            }
            break;

        case GAME_CHECK_OPEN:
            if (!Crane_ArmUnit_is_moving()) {
                log_line("爪 閉(パワー%u)", grip_power());
                Crane_ArmUnit_close_arm();  // つかむ力(grip_power)で閉じる
                enter(GAME_CHECK_GRIP);
            }
            break;

        case GAME_CHECK_GRIP:
            if (!Crane_ArmUnit_is_moving()) {
                log_line("爪 脱力(パワー0) → X・Y 原点へ移動開始");
                Crane_ArmUnit_rest_arm();  // 力を抜く(力 0)。待機に入る前に信号を止めるので、ばねを巻かない角度で閉じておく
                Crane_Axis_move(AXIS_X, CRANE_AXIS_MINUS);
                Crane_Axis_move(AXIS_Y, CRANE_AXIS_MINUS);
                enter(GAME_CHECK_RETURN);
            }
            break;

        case GAME_CHECK_RETURN:
            if (both_at_origin() && !Crane_ArmUnit_is_moving()) {
                log_line("原点到達 → 起動時の確認終了 → 待機(ボタン1で開始)");
                Crane_ArmUnit_signal_off();
                Crane_Button_clear();
                enter(GAME_IDLE);
            }
            break;

        // ---- 待機: ボタン 1 でプレイを始める ----
        case GAME_IDLE:
            Crane_Button_was_pressed(BUTTON_2);  // ボタン 2 を先に押しても始めない(押した記録を捨てる)
            if (Crane_Button_was_pressed(BUTTON_1)) {
                log_line("ボタン1 押下 → X 右へ移動開始");
                s_x_run_ms = 0;
                s_y_run_ms = 0;
                Crane_ArmUnit_signal_on();  // ここからプレイの終わりまで爪の信号を出す
                Crane_Axis_move(AXIS_X, CRANE_AXIS_PLUS);
                enter(GAME_MOVING_X);
            }
            break;

        // ---- ボタン 1 を押している間 X+ へ。離したら止めてボタン 2 を待つ ----
        case GAME_MOVING_X:
            if (Crane_Axis_is_running(AXIS_X)) s_x_run_ms += dt;
            log_if_stopped_at_end(AXIS_X, s_x_run_ms, "X");
            if (!Crane_Button_is_pressed(BUTTON_1)) {
                log_line("ボタン1 解放 → X 停止(移動時間 " SEC_FMT ")", SEC(s_x_run_ms));
                Crane_Axis_stop(AXIS_X);
                Crane_Button_clear();
                enter(GAME_WAITING_Y);
            }
            break;

        // ---- ボタン 2 を押している間 Y+(奥)へ。離したら爪を開く ----
        case GAME_WAITING_Y:
            Crane_Button_was_pressed(BUTTON_1);  // ボタン 1 は 1 プレイに 1 回なので、もう一度押しても捨てる
            if (Crane_Button_was_pressed(BUTTON_2)) {
                log_line("ボタン2 押下 → Y 奥へ移動開始");
                Crane_Axis_move(AXIS_Y, CRANE_AXIS_PLUS);
                enter(GAME_MOVING_Y);
            }
            break;

        case GAME_MOVING_Y:
            if (Crane_Axis_is_running(AXIS_Y)) s_y_run_ms += dt;
            log_if_stopped_at_end(AXIS_Y, s_y_run_ms, "Y");
            if (!Crane_Button_is_pressed(BUTTON_2)) {
                log_line("ボタン2 解放 → Y 停止(移動時間 " SEC_FMT ")", SEC(s_y_run_ms));
                Crane_Axis_stop(AXIS_Y);
                enter(GAME_BEFORE_OPEN);
            }
            break;

        // ---- 少し待って開き、開き終えて少し待ったら下げ、糸がたるんだ(景品か床に着いた)ら閉じる ----
        case GAME_BEFORE_OPEN:
            if (s_now - s_state_since >= s_set.open_wait_ms) {
                log_line("爪 開");
                Crane_ArmUnit_open_arm();
                enter(GAME_OPENING);
            }
            break;

        case GAME_OPENING:
            if (arm_done_and_waited(s_set.lower_wait_ms)) {
                log_line("Z 下降開始");
                Crane_Axis_move(AXIS_Z, CRANE_AXIS_MINUS);
                enter(GAME_LOWERING);
            }
            break;

        case GAME_LOWERING:
            // 糸のたるみスイッチが入ると Crane_Axis が Z を止める
            if (Crane_Axis_is_at_end(AXIS_Z, CRANE_AXIS_MINUS)) {
                log_line("糸たるみ検出 → Z 停止(下降時間 " SEC_FMT ")", SEC(s_now - s_state_since));
                enter(GAME_LANDED);
            }
            break;

        case GAME_LANDED:
            if (s_now - s_state_since >= s_set.close_wait_ms) {
                log_line("爪 閉(パワー%u)", grip_power());
                Crane_ArmUnit_close_arm();
                enter(GAME_GRABBING);
            }
            break;

        // ---- 閉じて少し待ってから上げ、上昇中と上端で弱めの判定をし、少し待って原点へ戻る ----
        case GAME_GRABBING:
            if (arm_done_and_waited(s_set.grab_wait_ms)) {
                log_line("Z 上昇開始");
                s_rise_judged = false;
                Crane_Axis_move(AXIS_Z, CRANE_AXIS_PLUS);
                enter(GAME_RAISING);
            }
            break;

        // 上昇を始めて rise_weaken_ms 経ったら上昇中の判定をする。その前に上端に着いたら、上昇中の判定はしない
        case GAME_RAISING:
            if (Crane_Axis_is_at_end(AXIS_Z, CRANE_AXIS_PLUS)) {
                log_line("Z 上端到達(上昇時間 " SEC_FMT ")", SEC(s_now - s_state_since));
                if (!s_rise_judged) log_line("上昇中弱め判定: なし(判定前に上端到達)");
                weaken_and_log("上端");
                enter(GAME_AT_TOP);
            } else if (!s_rise_judged && s_now - s_state_since >= s_set.rise_weaken_ms) {
                s_rise_judged = true;
                weaken_and_log("上昇中");
            }
            break;

        case GAME_AT_TOP:
            if (s_now - s_state_since >= s_set.return_wait_ms) {
                log_line("X・Y 原点へ移動開始");
                plan_second_weaken();  // 移動中の判定の時点は戻り始めた時刻から数える
                Crane_Axis_move(AXIS_X, CRANE_AXIS_MINUS);
                Crane_Axis_move(AXIS_Y, CRANE_AXIS_MINUS);
                enter(GAME_RETURNING);
            }
            break;

        // ---- 原点(獲得口の上)へ戻る途中で移動中の弱めの判定。着いたら少し待って開く ----
        case GAME_RETURNING:
            if (both_at_origin()) {
                // 判定の前に着いたら判定しない(獲得口の上では開くため)
                if (s_weaken_pending) log_line("移動中弱め判定: なし(判定前に原点到達)");
                s_weaken_pending = false;
                log_line("原点到達(移動時間 " SEC_FMT ")", SEC(s_now - s_state_since));
                enter(GAME_ARRIVED);
            } else if (s_weaken_pending && (int32_t)(s_now - s_weaken_at) >= 0) {
                s_weaken_pending = false;
                weaken_and_log("移動中");  // それまでに弱めていれば何もしない
            }
            break;

        case GAME_ARRIVED:
            if (s_now - s_state_since >= s_set.drop_wait_ms) {
                log_line("爪 開(景品投下)");
                Crane_ArmUnit_open_arm();
                enter(GAME_RELEASING);
            }
            break;

        // ---- 開いて少し待ち、閉じきる角度まで閉じてから爪の信号を止め、待機へ ----
        case GAME_RELEASING:
            if (arm_done_and_waited(s_set.release_wait_ms)) {
                log_line("爪 閉(パワー0)");
                Crane_ArmUnit_rest_arm();
                enter(GAME_CLOSING);
            }
            break;

        case GAME_CLOSING:
            if (!Crane_ArmUnit_is_moving()) {
                log_line("爪 信号停止 → 待機(ボタン1で開始)");
                Crane_ArmUnit_signal_off();
                Crane_Button_clear();
                enter(GAME_IDLE);
            }
            break;
    }
}

game_state_t game_get_state(void) {
    return s_state;
}
