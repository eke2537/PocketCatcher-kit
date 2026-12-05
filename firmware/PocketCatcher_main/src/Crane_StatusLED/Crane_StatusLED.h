// Crane_StatusLED: シリアル制御のフルカラー LED(SK6812・WS2812 系、最大 16 個を数珠つなぎ)のライブラリ
// 端子と個数は setup で渡す(本機は GPIO28 に SK6812MINI-E ×1)。
// データは PIO で送る(Low が 20µs を超えるとデータが途切れるため)。PIO0 のステートマシンを 1 つ使う。
//
// 使い方
//   1. Crane_StatusLED_setup() を最初に 1 回呼ぶ(全部消灯)
//   2. 全部同じ色にするなら Crane_StatusLED_show()。
//      1 個ずつ色を変えるなら Crane_StatusLED_set_color() で決めてから Crane_StatusLED_update() で送る
//   色が前と同じなら送り直さない

#ifndef CRANE_STATUSLED_H
#define CRANE_STATUSLED_H

#include <stdint.h>

#define CRANE_STATUSLED_MAX 16

// 最初に 1 回呼ぶ。count は LED の数(1〜CRANE_STATUSLED_MAX)。
// max_level(0〜255)は明るさの上限で、指定した色をこの割合に縮める(最大の明るさで点け続けると熱くなるため)
void Crane_StatusLED_setup(uint8_t gpio, uint8_t count, uint8_t max_level);

// 全部の LED を同じ色にして送る(赤・緑・青 各 0〜255)。0,0,0 で消灯
void Crane_StatusLED_show(uint8_t red, uint8_t green, uint8_t blue);

// index 番目(0 から)の色を決める。送るのは Crane_StatusLED_update() を呼んだとき
void Crane_StatusLED_set_color(uint8_t index, uint8_t red, uint8_t green, uint8_t blue);
void Crane_StatusLED_update(void);

#endif
