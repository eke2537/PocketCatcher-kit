// 本機の端子・部品の設定と、調整値の初期値。中身は settings.c に書いてある

#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdint.h>

#include "src/Crane_ArmUnit/Crane_ArmUnit.h"
#include "src/Crane_Axis/Crane_Axis.h"
#include "src/Crane_Button/Crane_Button.h"
#include "game.h"

// メンテナンスで変えられ、フラッシュに保存する値
typedef struct {
    Crane_ArmUnit_config_t arm;
    game_settings_t game;
} tuning_t;

// tuning_t の中身を変えたら 1 つ上げる(古い保存は読み込まれず、初期値に戻る)
#define TUNING_VERSION 4  // 2: 2026-10-16 に open_wait_ms・lower_wait_ms・drop_wait_ms、3: 2026-10-17 に close_wait_ms・return_wait_ms、4: 2026-10-17 に rise_weaken_ms を追加

extern const tuning_t DEFAULT_TUNING;

// LED の色(赤・緑・青 各 0〜255)
typedef struct {
    uint8_t red, green, blue;
} led_color_t;

extern const led_color_t COLOR_STARTING;     // 起動中(原点に戻している間)
extern const led_color_t COLOR_IDLE;         // 待機
extern const led_color_t COLOR_PLAYING;      // プレイ中
extern const led_color_t COLOR_MAINTENANCE;  // メンテナンスの操作中

// 端子・部品(フラッシュには保存しない。変えるときは settings.c を直してビルドし直す)
extern const uint8_t ARM_LEFT_GPIO;
extern const uint8_t ARM_RIGHT_GPIO;
extern const Crane_Axis_config_t AXIS_CONFIG;
extern const Crane_Button_config_t BUTTON_CONFIG;
extern const uint8_t LED_GPIO;
extern const uint8_t LED_COUNT;
extern const uint8_t LED_MAX_LEVEL;

#endif
