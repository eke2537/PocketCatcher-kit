# 4. プログラムの書き込み

組み立てた基板のAE-RP2040に、PCからプログラムを書き込みます。

## 4.1 使うもの

- 組み立てた基板(AE-RP2040とモータードライバーを付けたもの)
- PC
- USB-Cケーブル(データ通信ができるもの)
- プログラムのフォルダ`PocketCatcher_main`(データに同梱。最新版はGitHubで公開)

## 4.2 Arduino IDEの準備

この準備は初めの1回だけです。

1. Arduino IDE(2.x)を開き、「ファイル」→「基本設定」の「追加のボードマネージャのURL」に次のURLを入れます。

   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`

   ![追加のボードマネージャのURL](images/photo/fw_board_url.png)

2. 「ツール」→「ボード」→「ボードマネージャ」で「Raspberry Pi Pico/RP2040/RP2350」(作者Earle F. Philhower, III)を入れます。

   ![ボードマネージャ](images/photo/fw_board_manager.png)

   > **注意**: 名前の似た「Arduino Mbed OS RP2040 Boards」は別のものなので、入れないでください。

## 4.3 本体のプログラムを書き込む

1. `PocketCatcher_main`フォルダの`PocketCatcher_main.ino`をArduino IDEで開きます。

2. 「ツール」で次のように選びます。

   | 項目 | 選ぶもの |
   |---|---|
   | ボード | Raspberry Pi Pico |
   | Flash Size | 2MB (no FS) |

   ![ツールの設定](images/photo/fw_tools.png)

3. 初めて書き込むときだけ、AE-RP2040のBOOTボタンを押したままAE-RP2040とPCをUSB-Cケーブルでつなぎます。

   ![BOOTボタン](images/photo/fw_bootsel.jpg)

4. 「ツール」→「ポート」でAE-RP2040のポートを選びます。

5. 「書き込み」(→のボタン)を押します。

これでプログラムの書き込みは完了です。
