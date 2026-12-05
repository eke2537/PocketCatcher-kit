// Crane_Button: 操作ボタン(最大 4 個)のライブラリ。チャタリングを取り除き、押した・離したを知らせる
// 端子は setup で渡す(本機は GPIO26(ボタン 1・横)・GPIO27(ボタン 2・縦))。
//
// 使い方
//   1. Crane_Button_setup() を最初に 1 回呼ぶ
//   2. 主ループで Crane_Button_loop() を呼び続ける(1ms 程度に 1 回)
//   3. Crane_Button_is_pressed() で今押されているか、Crane_Button_was_pressed() で押された瞬間があったかを調べる
//   ボタンは setup で渡した順に 0, 1, 2 … の番号で指定する

#ifndef CRANE_BUTTON_H
#define CRANE_BUTTON_H

#include <stdbool.h>
#include <stdint.h>

#define CRANE_BUTTON_MAX 4

typedef enum {
    CRANE_BUTTON_PULL_NONE,  // 外付けの抵抗でプルアップ・プルダウンしている(本機)
    CRANE_BUTTON_PULL_UP,    // マイコンの内部プルアップを使う
    CRANE_BUTTON_PULL_DOWN,  // マイコンの内部プルダウンを使う
} Crane_Button_pull_t;

typedef struct {
    uint8_t count;                    // ボタンの数(1〜CRANE_BUTTON_MAX)
    uint8_t gpio[CRANE_BUTTON_MAX];   // 端子
    bool pressed_is_low;              // true: 押すと L(本機はプルアップなので true)
    Crane_Button_pull_t pull;         // 端子のプル設定
    uint32_t debounce_ms;             // 押した・離したと認めるまでに、同じ状態が続く必要のある時間
} Crane_Button_config_t;

// 最初に 1 回呼ぶ。この時点で押されているボタンは「押されている」状態から始まる(押された瞬間としては数えない)
void Crane_Button_setup(const Crane_Button_config_t *config);

// 主ループで呼び続ける
void Crane_Button_loop(void);

// 今押されていれば true(チャタリングを取り除いた後の状態)
bool Crane_Button_is_pressed(uint8_t button);

// 前に呼んでから押された・離された瞬間があれば true。呼ぶと記録は消える
bool Crane_Button_was_pressed(uint8_t button);
bool Crane_Button_was_released(uint8_t button);

// 押された・離された記録を全部消す(前のプレイ中に押されたものを、次の操作として扱わないため)
void Crane_Button_clear(void);

#endif
