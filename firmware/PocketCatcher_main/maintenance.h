// メンテナンスの操作(USB シリアルの調整モード)
// 起動時に 2 つのボタンを押したままにすると入る。

#ifndef MAINTENANCE_H
#define MAINTENANCE_H

#include <stdint.h>

#include "settings.h"

// 最初に 1 回呼ぶ。tuning は今使っている調整値(このモードで書き換え、save で保存する)
void maintenance_setup(tuning_t *tuning, uint32_t now_ms);

// 主ループで呼び続ける
void maintenance_loop(uint32_t now_ms);

#endif
