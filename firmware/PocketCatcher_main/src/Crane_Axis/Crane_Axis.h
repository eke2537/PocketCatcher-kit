// Crane_Axis: 移動軸(DC モーター+両端のリミットスイッチ)のライブラリ。軸は最大 4 本
// 本機の回路に合わせて、止めるときは必ずブレーキをかけ、逆の向きへ回す前には一度止めて待つ。
// STBY は、電源が落ち着いてから Crane_Axis_driver_on() で H にする。
//
// 対象のモータードライバー: IN1・IN2 の 2 本で動かし、IN1=H・IN2=L で正転、IN1=L・IN2=H で逆転、
// IN1=IN2=H でショートブレーキになるもの(本機の TC78H653FTG など)。全軸共通の STBY(H で動作)があってもなくてもよい。
//
// 向き: 「+」と「−」の意味は使う側が決める(本機は X・Y の + が最大側、Z の + が上)。
//
// 使い方
//   1. Crane_Axis_setup() を最初に 1 回呼ぶ(STBY は L のまま。モーターは動かない)
//   2. 電源が落ち着いてから Crane_Axis_driver_on() でモーターを動かせる状態にする
//   3. Crane_Axis_move() で動かし始め、Crane_Axis_stop() で止める(呼んだらすぐ戻る)
//   4. 主ループで Crane_Axis_loop() を呼び続ける。端のスイッチで止める処理と、逆転の前の待ちはここで行う

#ifndef CRANE_AXIS_H
#define CRANE_AXIS_H

#include <stdbool.h>
#include <stdint.h>

#define CRANE_AXIS_MAX 4
#define CRANE_AXIS_NO_PIN (-1)  // スイッチ・STBY がないとき

typedef enum {
    CRANE_AXIS_STOP,
    CRANE_AXIS_PLUS,
    CRANE_AXIS_MINUS,
} Crane_Axis_direction_t;

typedef enum {
    CRANE_AXIS_PULL_NONE,  // 外付けの抵抗でプルアップ・プルダウンしている(本機)
    CRANE_AXIS_PULL_UP,    // マイコンの内部プルアップを使う
    CRANE_AXIS_PULL_DOWN,  // マイコンの内部プルダウンを使う
} Crane_Axis_pull_t;

// 1 本の軸の端子
typedef struct {
    uint8_t in1_gpio, in2_gpio;  // モータードライバーの IN1・IN2
    int8_t plus_end_gpio;        // + 側の端のスイッチ(なければ CRANE_AXIS_NO_PIN。その向きは端で止まらない)
    int8_t minus_end_gpio;       // − 側の端のスイッチ
    bool reverse;                // モーターの配線の向きが逆のとき true(+ を指示したのに − へ動く場合)
} Crane_Axis_axis_config_t;

typedef struct {
    uint8_t count;                               // 軸の数(1〜CRANE_AXIS_MAX)
    Crane_Axis_axis_config_t axis[CRANE_AXIS_MAX];
    int8_t standby_gpio;                         // 全軸共通の STBY(なければ CRANE_AXIS_NO_PIN)
    bool end_is_high;                            // true: スイッチの端子が H のとき「端」(本機は NC 配線+プルアップなので true)
    Crane_Axis_pull_t end_pull;                  // スイッチの端子のプル設定
    uint32_t reverse_wait_ms;                    // 逆の向きへ動かす前に、ブレーキで止めておく時間(ミリ秒)
    uint32_t end_debounce_ms;                    // スイッチがこの時間続けて「端」の状態なら端とみなす(雑音で止まらないため。0 ならすぐ)
} Crane_Axis_config_t;

// 最初に 1 回呼ぶ。端子を用意し、モーターは止めたまま(IN1・IN2・STBY とも L)
void Crane_Axis_setup(const Crane_Axis_config_t *config);

// モーターを動かせる状態にする(全軸ブレーキにしてから STBY を H)/ 全部止める(STBY を L、IN1・IN2 も L)
void Crane_Axis_driver_on(void);
void Crane_Axis_driver_off(void);

// 指定の向きへ動かし始める。その向きの端のスイッチが入っているときは動かない。
// 端に着くと自動で止まり、指示も取り消される(スイッチが戻っても動き出さない)
void Crane_Axis_move(uint8_t axis, Crane_Axis_direction_t direction);

// ブレーキで止める
void Crane_Axis_stop(uint8_t axis);
void Crane_Axis_stop_all(void);

// 主ループで呼び続ける(1ms 程度に 1 回)。端のスイッチを見て止め、逆転の前の待ちを済ませてから動かす
void Crane_Axis_loop(void);

// モーターに電圧をかけて回している最中なら true(止まっている間・逆転の前の待ちの間は false)
bool Crane_Axis_is_running(uint8_t axis);

// その向きの端のスイッチが入っていれば true(NC 配線なら、押された・接触不良・断線のどれでも true)。
// end_debounce_ms の間続いたものだけを数える(loop() で読む)
bool Crane_Axis_is_at_end(uint8_t axis, Crane_Axis_direction_t direction);

#endif
