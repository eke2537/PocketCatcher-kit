// Crane_Console: USB シリアルで 1 行ずつ命令を受け取り、登録した処理を呼ぶライブラリ
// メンテナンスの操作と、将来の外部機器(Raspberry Pi 5 など)からの操作で使う。
//
// 命令の形: 「名前 引数1 引数2 …」を空白で区切って 1 行で送る(改行で確定)。
// 「help」は組み込みで、登録した命令の一覧を表示する。表示は ASCII だけにする(端末の文字コードで化けないため)。
//
// 使い方
//   1. 命令の一覧(名前・使い方・呼ぶ関数)を配列で用意し、Crane_Console_setup() に渡す
//   2. 主ループで Crane_Console_loop() を呼び続ける。届いた文字をためて、改行が来たら命令を実行する
//   USB シリアル(Arduino の Serial)を使う。表示も Serial.printf で行う

#ifndef CRANE_CONSOLE_H
#define CRANE_CONSOLE_H

#include <stdbool.h>
#include <stdint.h>

#define CRANE_CONSOLE_MAX_LINE 80  // 1 行の最大の文字数
#define CRANE_CONSOLE_MAX_ARGS 8   // 名前を含めた区切りの最大数

// argv[0] が命令の名前、argv[1] 以降が引数。argc はその数
typedef void (*Crane_Console_handler_t)(int argc, char **argv);

typedef struct {
    const char *name;               // 命令の名前
    const char *usage;              // help で表示する使い方(ASCII)
    Crane_Console_handler_t run;    // 呼ぶ関数
} Crane_Console_command_t;

// 最初に 1 回呼ぶ。commands は呼び出し側で持ち続けること(コピーしない)
void Crane_Console_setup(const Crane_Console_command_t *commands, uint8_t count, const char *prompt);

// 主ループで呼び続ける。届いている文字を読み、改行が来たら命令を実行する
void Crane_Console_loop(void);

// 文字列を数値に読む。読めなければ false
bool Crane_Console_read_int(const char *text, int32_t *value);

#endif
