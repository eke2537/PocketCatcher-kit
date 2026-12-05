// Crane_ArmUnit: 爪(SG90 ×2)の動作ライブラリ
// 端子は setup で渡す(本機は GPIO22(左)・GPIO23(右)、PWM3 の A・B)。
// 信号は arduino-pico 付属の Servo ライブラリ(PIO)で出す。PIO のステートマシンを 2 つ使う。
//
// 使い方
//   1. Crane_ArmUnit_setup() を最初に 1 回呼ぶ
//   2. プレイを始めるとき Crane_ArmUnit_signal_on()、終わったら Crane_ArmUnit_signal_off()
//   3. Crane_ArmUnit_open_arm() / Crane_ArmUnit_close_arm() で開閉する(呼んだらすぐ戻る)
//   4. 主ループで Crane_ArmUnit_loop() を呼び続ける(何度呼んでもよい。指令の更新は 20ms に 1 回)。これを呼ばないと爪が動かない

#ifndef CRANE_ARMUNIT_H
#define CRANE_ARMUNIT_H

#include <stdbool.h>
#include <stdint.h>

// パルス幅の範囲。爪の角度はこの範囲に丸める
#define CRANE_ARMUNIT_PULSE_MIN_US 500
#define CRANE_ARMUNIT_PULSE_MAX_US 2400

// 片側の爪の角度(サーボのパルス幅、マイクロ秒)。左右でサーボの向きが逆でもよい(大小は問わない)
typedef struct {
    uint16_t open_pulse;  // 開いた角度(µs)。open で動く
    uint16_t rest_pulse;  // 爪が閉じきる角度(µs)。rest で動く(つかむ力 0)。信号を出し始めたときもこの角度
    uint16_t max_pulse;   // 最大の角度(µs)。つかむ力 100 のときの角度で、ばねが巻き切られる手前に置く
} Crane_ArmUnit_arm_angle_t;

typedef struct {
    Crane_ArmUnit_arm_angle_t left, right;
    uint8_t  grip_power;      // つかむ力 0〜100
    uint8_t  carry_power;     // 運ぶ力 0〜100(弱めが当たったときの力)
    uint8_t  weaken_percent;  // 弱める確率 0〜100(%)
    uint32_t open_time_ms;    // 開くのにかける時間(0 ならすぐ)
    uint32_t close_time_ms;   // 閉じるのにかける時間
    uint32_t weaken_time_ms;  // 弱めるのにかける時間
} Crane_ArmUnit_config_t;

// 最初に 1 回呼ぶ。左右のサーボの端子と設定を受け取り、PWM を用意する。信号はまだ出さない(出力は L のまま)
void Crane_ArmUnit_setup(uint8_t left_gpio, uint8_t right_gpio, const Crane_ArmUnit_config_t *config);

// サーボに信号を出し始める。左右とも「爪が閉じきる角度」から始める(最初のパルスでは時間の指定が効かない)
void Crane_ArmUnit_signal_on(void);

// サーボの信号を止める(出力は L)。動きの途中でも止める
void Crane_ArmUnit_signal_off(void);

// 爪を開く・閉じる。信号を止めている間に呼んでも何もしない
void Crane_ArmUnit_open_arm(void);
void Crane_ArmUnit_close_arm(void);  // つかむ力で閉じ、弱めの状態を戻す
void Crane_ArmUnit_rest_arm(void);   // 「爪が閉じきる角度」(つかむ力 0)まで閉じる。プレイの終わりに使う。ばねを巻いたまま信号を止めないため

// つかむ力を変える(0〜100)。閉じていて弱めていないときは、閉じる時間をかけてその場で反映する
void Crane_ArmUnit_set_grip_power(uint8_t power);

// 確率で弱める。閉じていて、まだ弱めていないときだけ判定し、当たれば運ぶ力へ緩めて true を返す
bool Crane_ArmUnit_maybe_weaken(void);

// メンテナンス用。左右のパルス幅を直接指定して動かす(閉じる時間をかける)。調整値を探すときに使う
void Crane_ArmUnit_move_to_pulse(uint16_t left_us, uint16_t right_us);

// メンテナンス用。調整値・力・確率・時間を差し替える。信号と今の位置はそのまま(次に動かすときから効く)
void Crane_ArmUnit_update_config(const Crane_ArmUnit_config_t *config);

// 主ループで呼び続ける。20ms ごとに指令を少しずつ動かす
void Crane_ArmUnit_loop(void);

bool Crane_ArmUnit_is_moving(void);     // 動いている途中なら true
bool Crane_ArmUnit_was_weakened(void);  // このプレイで弱めが当たったら true
void Crane_ArmUnit_get_position(uint16_t *left_us, uint16_t *right_us);  // 今の位置(パルス幅)。信号を止めている間は 0
int Crane_ArmUnit_get_last_roll(void);  // 直前の maybe_weaken で引いた乱数(0〜99。weaken_percent 未満なら当たり)。判定しなかったら -1
const Crane_ArmUnit_config_t *Crane_ArmUnit_get_config(void);  // 今使っている設定(力・確率など。表示用)

#endif
