// Crane_Settings: 調整値などの設定をフラッシュの最後の 4KB に保存し、起動時に読み出すライブラリ(arduino-pico の EEPROM ライブラリを使う)
// 保存する中身(構造体)は使う側が決める。
//
// 使い方
//   1. 起動時に Crane_Settings_load() を呼ぶ。false が返ったら(保存がない・中身が正しくない・形が違う)初期値を使う
//   2. 調整が済んだら Crane_Settings_save() で保存する
//
// 注意
//   - 保存の間(数十 ms)はほかの処理が止まる。モーターやサーボを動かしている最中には呼ばない
//   - 保存先はフラッシュの最後の 4KB(Arduino IDE のメニューで選ぶフラッシュの容量で決まる)
//   - 構造体の中身を変えたら version を上げる。古い保存は読み込まれず、初期値に戻る

#ifndef CRANE_SETTINGS_H
#define CRANE_SETTINGS_H

#include <stdbool.h>
#include <stdint.h>

// 保存できる大きさの上限(バイト)。4KB から見出しの分を引いたもの
#define CRANE_SETTINGS_MAX_SIZE 4000

// 保存されている設定を data に読み出す。保存がない・中身が正しくない・size か version が違うときは false(data は変えない)
bool Crane_Settings_load(void *data, uint32_t size, uint32_t version);

// data を保存する。size が上限を超えるときは false
bool Crane_Settings_save(const void *data, uint32_t size, uint32_t version);

// 保存を消す(次の起動から初期値になる)
void Crane_Settings_erase(void);

#endif
