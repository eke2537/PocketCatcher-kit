// 本機の設定はこのファイルにまとめてある。値を変えたら Arduino IDE で書き込み直す。
//   1. 調整値の初期値(メンテナンスの操作で変えて保存した値があれば、そちらが優先される)
//   2. LED の色
//   3. 端子・部品(配線を変えたときだけ直す)
// 調整値の初期値は、作者の試作機で遊んで決めた。

#include "settings.h"

// ---- 1. 調整値の初期値 ----
// 爪の角度(パルス幅、µs)は作者の試作機で測った値。開いた角度と閉じきる角度は、爪を目で見て合わせた。
// 最大の角度は、ばねが巻かれて固くなり始める少し手前。
// 組み立ての差で 1 台ごとに変わるので、メンテナンスの操作で測り直して保存する(ビルドガイドの 11.7)。
// 時間の単位はミリ秒。
// メンバーは、Crane_ArmUnit.h の Crane_ArmUnit_config_t と game.h の game_settings_t に書いた順に並べる(違うとビルドが通らない)。
const tuning_t DEFAULT_TUNING = {
    .arm = {
        .left = {.open_pulse = 550, .rest_pulse = 880, .max_pulse = 1800},
        .right = {.open_pulse = 2350, .rest_pulse = 2050, .max_pulse = 1150},
        .grip_power = 60,        // つかむ力(0〜100)
        .carry_power = 10,       // 弱めが当たった後の運ぶ力(0〜100)
        .weaken_percent = 50,    // 1 回の判定で弱める確率(%)
        .open_time_ms = 700,     // 爪を開くのにかける時間
        .close_time_ms = 800,    // 爪を閉じるのにかける時間
        .weaken_time_ms = 500,   // 力を弱めるのにかける時間
    },
    .game = {
        .driver_wait_ms = 1000,  // 電源を入れてからモーターを動かせるようにするまで
        .open_wait_ms = 500,     // ボタン 2 を離してから爪を開き始めるまで
        .lower_wait_ms = 500,    // 爪を開き終えてから Z を下げ始めるまで
        .close_wait_ms = 500,    // 糸がたるんで Z が止まってから爪を閉じ始めるまで
        .grab_wait_ms = 1000,    // 爪を閉じ終えてから Z を上げ始めるまで
        .rise_weaken_ms = 1500,  // Z を上げ始めてから上昇中の弱めの判定をするまで
        .return_wait_ms = 800,   // 上端に着いてから X・Y を原点へ戻し始めるまで
        .drop_wait_ms = 500,     // 原点に着いてから爪を開き始めるまで
        .release_wait_ms = 800,  // 爪を開き終えてから閉じ始めるまで

        // ---- 移動中の弱めの判定を、原点へ戻る途中のどこで行うか ----
        // 弱めの判定は 1 プレイで 3 回ある。上昇中(上げ始めて rise_weaken_ms 後)、上端(Z が上端に着いたとき)、
        // 移動中(原点へ戻る途中)の順。どこかで当たって弱めていれば、その後の判定は何もしない。
        // 当たる確率はどれも weaken_percent
        //
        // 移動中の時点の決め方
        //   1. ボタンで X・Y を動かしたとき、それぞれのモーターが実際に回っていた時間を記録しておく
        //      (端のスイッチで止まっていた間は数えない)
        //   2. 長いほうを「原点へ戻るのにかかる時間」とみなす(X・Y は同時に戻るため)
        //   3. 戻り始めた瞬間に weaken_ratio_min〜weaken_ratio_max(%)から 1 つを乱数で選び、
        //      「戻る時間 × その %」が経ったら判定する
        //   例: X を 2 秒・Y を 3 秒動かした → 戻る時間 3 秒 → 戻り始めてから 0.6〜1.8 秒のどこかで判定
        //
        // 範囲にしているのは、毎回同じ時点だと遊ぶ人に読まれるため。
        // min を小さくすると、戻り始めてすぐ(獲得口から遠いところ)で弱めることがある。
        // max を大きくすると、判定の前に原点に着いて判定されないことが増える(着いたら判定しない)。
        // 戻りの速さは、行きと同じとみなしている(実際に差があるかは確かめていない)。
        .weaken_ratio_min = 20,  // 判定の時点の早いほうの端(戻る時間の何 % か)
        .weaken_ratio_max = 60,  // 判定の時点の遅いほうの端(戻る時間の何 % か)
        // 戻る時間がこれより短いとき(獲得口のすぐ近くでつかんだとき)は移動中の判定をしない。
        .weaken_min_return_ms = 400,
    },
};

// ---- 2. LED の色(赤, 緑, 青。各 0〜255) ----
const led_color_t COLOR_STARTING = {255, 160, 0};     // 黄
const led_color_t COLOR_IDLE = {0, 255, 0};           // 緑
const led_color_t COLOR_PLAYING = {0, 80, 255};       // 青
const led_color_t COLOR_MAINTENANCE = {160, 0, 255};  // 紫

// ---- 3. 端子・部品 ----
const uint8_t ARM_LEFT_GPIO = 22;   // サーボ左(PWM3 A)
const uint8_t ARM_RIGHT_GPIO = 23;  // サーボ右(PWM3 B)

// 軸の並びは game.h の AXIS_X・AXIS_Y・AXIS_Z と同じ順
// reverse は、+ を指示したのに逆へ動く軸だけ true にする。
// モーターの線をつなぎ直したら確かめ直す(確かめ方はビルドガイドの 11.6)
const Crane_Axis_config_t AXIS_CONFIG = {
    .count = 3,
    .axis = {
        {.in1_gpio = 8, .in2_gpio = 9, .plus_end_gpio = 21, .minus_end_gpio = 20, .reverse = false},    // X: + 側 X 最大、− 側 X 最小
        {.in1_gpio = 10, .in2_gpio = 11, .plus_end_gpio = 19, .minus_end_gpio = 18, .reverse = false},   // Y: + 側 Y 最大(奥)、− 側 Y 最小
        {.in1_gpio = 12, .in2_gpio = 13, .plus_end_gpio = 16, .minus_end_gpio = 17, .reverse = false},  // Z: + 側 Z 上端、− 側 Z 糸のたるみ(NO 配線。たるむと H)
    },
    .standby_gpio = 14,
    .end_is_high = true,               // 押された(糸のたるみは、たるんだ)・接触不良・断線のとき H
    .end_pull = CRANE_AXIS_PULL_NONE,  // 外付けの 1kΩ でプルアップ
    .reverse_wait_ms = 50,
    .end_debounce_ms = 5,             // スイッチが 5ms 続けて入ったら端とみなす
};

// ボタンの並びは game.h の BUTTON_1・BUTTON_2 と同じ順
const Crane_Button_config_t BUTTON_CONFIG = {
    .count = 2,
    .gpio = {26, 27},                    // ボタン 1(横)、ボタン 2(縦)
    .pressed_is_low = true,              // 外付けの 1kΩ でプルアップ。押すと L
    .pull = CRANE_BUTTON_PULL_NONE,
    .debounce_ms = 20,
};

const uint8_t LED_GPIO = 28;
const uint8_t LED_COUNT = 1;
const uint8_t LED_MAX_LEVEL = 32;  // 明るさの上限(0〜255)。最大の明るさで点け続けると熱くなるため、低くしてある
