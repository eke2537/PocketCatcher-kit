// プレイの流れ(起動時のスイッチの確認 → ボタンで移動 → 下降 → つかむ → 戻る → 放す → 閉じる)
// 動作の流れは firmware/README.md の 2 章。ハードウェアには Crane_ 系のライブラリを通して触る。

#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

// 軸とボタンの番号(Crane_Axis・Crane_Button の setup に渡す順番。settings.h)
enum { AXIS_X = 0, AXIS_Y = 1, AXIS_Z = 2 };
enum { BUTTON_1 = 0, BUTTON_2 = 1 };

typedef enum {
    GAME_STARTING,    // 電源が落ち着くのを待つ(STBY は L)
    // 起動時の確認: Z 上端・X 最小・Y 最小のスイッチと爪を 1 回ずつ動かす(待ちは GAME_STARTING だけ)
    GAME_HOMING_Z,        // Z を上端まで巻き上げ、着いたら爪の信号を出して開く
    GAME_CHECK_OPEN,      // 爪が開き終えるのを待つ
    GAME_CHECK_GRIP,      // つかむパワーで閉じる
    GAME_CHECK_RETURN,    // 爪の力を抜き(rest)、X・Y を原点へ戻し、爪の信号を止めて待機へ
    // ここから 1 プレイ(GAME_IDLE より前は起動中として LED を黄にする)
    GAME_IDLE,        // 待機。ボタン 1 を待つ
    GAME_MOVING_X,    // ボタン 1 を押している間 X+ へ動く
    GAME_WAITING_Y,   // ボタン 2 を待つ
    GAME_MOVING_Y,    // ボタン 2 を押している間 Y+(奥)へ動く
    GAME_BEFORE_OPEN,  // ボタン 2 を離してから少し待つ
    GAME_OPENING,     // 爪を開き、少し待つ
    GAME_LOWERING,    // 糸のたるみスイッチが入るまで Z を下げる
    GAME_LANDED,      // 糸がたるんでから少し待つ
    GAME_GRABBING,    // 爪を閉じ、少し待つ
    GAME_RAISING,     // Z を上端まで巻き上げる(途中で上昇中の弱めの判定)
    GAME_AT_TOP,      // 上端で弱めの判定をしてから少し待つ
    GAME_RETURNING,   // X・Y を同時に原点へ戻す
    GAME_ARRIVED,     // 原点に着いてから少し待つ
    GAME_RELEASING,   // 爪を開き、少し待つ
    GAME_CLOSING,     // 爪を「閉じきる角度」まで閉じ、信号を止める
} game_state_t;

typedef struct {
    uint32_t driver_wait_ms;        // 起動してから STBY を H にするまでの時間
    uint32_t open_wait_ms;          // ボタン 2 を離してから爪を開き始めるまでの時間
    uint32_t lower_wait_ms;         // 爪を開き終えてから Z を下げ始めるまでの時間
    uint32_t close_wait_ms;         // 糸がたるんで Z が止まってから爪を閉じ始めるまでの時間
    uint32_t grab_wait_ms;          // 爪を閉じ終えてから Z を上げ始めるまでの時間
    uint32_t rise_weaken_ms;        // Z を上げ始めてから上昇中の弱めの判定をするまでの時間
    uint32_t return_wait_ms;        // 上端に着いて弱めの判定をしてから X・Y を戻し始めるまでの時間
    uint32_t drop_wait_ms;          // 原点に着いてから爪を開き始めるまでの時間
    uint32_t release_wait_ms;       // 獲得口の上で爪を開き終えてから閉じ始めるまでの時間
    uint8_t weaken_ratio_min;       // 移動中の弱めの判定の時点: 見積もった戻る時間に掛ける割合の下限(%)
    uint8_t weaken_ratio_max;       // 同じく上限(%)
    uint32_t weaken_min_return_ms;  // 見積もった戻る時間がこれより短いときは移動中の判定をしない
} game_settings_t;

// 最初に 1 回呼ぶ。ライブラリの setup を済ませてから呼ぶ
void game_setup(const game_settings_t *settings, uint32_t now_ms);

// 主ループで呼び続ける。now_ms は起動からの経過時間(ミリ秒)
void game_loop(uint32_t now_ms);

game_state_t game_get_state(void);

#endif
