// PocketCatcher 本体のプログラム(Arduino IDE + arduino-pico)
//
// どこを直せばよいか(詳しくは firmware/README.md)
//   - 爪の強さ・確率・待ち時間 … プログラムを直さず、メンテナンスの操作で変えて保存できる
//   - ピン・モーターの向き・LED の色・調整値の初期値 … settings.cpp
//   - 遊び方(ボタンの役割、動く順番など) … game.cpp
//   - 部品ごとの動かし方 … src/ の中(ふつうは触らなくてよい)
//
// 動き
//   - 普通に電源を入れると、Z を上端まで上げてその位置で爪を開閉し、X・Y を原点へ戻してから、ボタンで遊べる状態になる(game.cpp)
//   - 2 つのボタンを押したまま電源を入れると、メンテナンスの操作(USB シリアルの調整モード)に入る(maintenance.cpp)
//   - メンテナンスで保存した調整値があれば、settings.cpp の初期値の代わりにそれを使う
//

#include "game.h"
#include "maintenance.h"
#include "settings.h"
#include "src/Crane_ArmUnit/Crane_ArmUnit.h"
#include "src/Crane_Axis/Crane_Axis.h"
#include "src/Crane_Button/Crane_Button.h"
#include "src/Crane_Settings/Crane_Settings.h"
#include "src/Crane_StatusLED/Crane_StatusLED.h"

// プログラムが止まったときに自動でやり直すまでの時間(ウォッチドッグ)。
// loop() が 2 秒以上戻らなければマイコンが再起動し、全部の出力が L(モーター停止・サーボの信号なし)に戻る
#define WATCHDOG_MS 2000

static tuning_t tuning;           // 今使っている調整値
static bool in_maintenance;       // メンテナンスの操作中なら true

void setup() {
    Serial.begin(115200);  // USB シリアル(メンテナンスの操作で使う)
    randomSeed(rp2040.hwrand32());  // 弱めの判定などの乱数を、起動のたびに変える

    // 保存した調整値がなければ初期値を使う
    if (!Crane_Settings_load(&tuning, sizeof tuning, TUNING_VERSION)) {
        tuning = DEFAULT_TUNING;
    }

    Crane_Axis_setup(&AXIS_CONFIG);
    Crane_ArmUnit_setup(ARM_LEFT_GPIO, ARM_RIGHT_GPIO, &tuning.arm);
    Crane_Button_setup(&BUTTON_CONFIG);
    Crane_StatusLED_setup(LED_GPIO, LED_COUNT, LED_MAX_LEVEL);

    in_maintenance = Crane_Button_is_pressed(BUTTON_1) && Crane_Button_is_pressed(BUTTON_2);
    if (in_maintenance) {
        maintenance_setup(&tuning, millis());
    } else {
        game_setup(&tuning.game, millis());
    }
    rp2040.wdt_begin(WATCHDOG_MS);
}

void loop() {
    rp2040.wdt_reset();  // 正常に回っていることをウォッチドッグに知らせる

    // 部品ごとの処理(端のスイッチで止める・爪を少しずつ動かす・ボタンを読む)。毎回呼ぶ
    Crane_Button_loop();
    Crane_Axis_loop();
    Crane_ArmUnit_loop();

    if (in_maintenance) {
        maintenance_loop(millis());
    } else {
        game_loop(millis());
    }
}
