# 4. プログラムの書き込み

組み立てた基板のAE-RP2040に、PCからプログラムを書き込みます。

## 4.1 使うもの

- 組み立てた基板
- PC
- USB Type-Cケーブル(データ通信ができるもの)
- プログラムのフォルダー`PocketCatcher_main`

プログラムはGitHubの[PocketCatcher-kit](https://github.com/eke2537/PocketCatcher-kit)の`firmware/PocketCatcher_main`にあります。「Code」→「Download ZIP」でダウンロードして展開します。

## 4.2 Arduino IDEの準備

この準備は初めの1回だけです。

1. Arduino IDE(2.x)を開き、「ファイル」→「基本設定」の「追加のボードマネージャのURL」に次のURLを入れます。

   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`

   ![追加のボードマネージャのURL](images/photo/fw_board_url.png)

2. 「ツール」→「ボード」→「ボードマネージャ」で「Raspberry Pi Pico/RP2040/RP2350」(作成者: Earle F. Philhower, III)を入れます。

   ![ボードマネージャ](images/photo/fw_board_manager.png)

   > **注意**: 名前の似た「Arduino Mbed OS RP2040 Boards」は別のものなので、入れないでください。

## 4.3 本体のプログラムを書き込む

1. `PocketCatcher_main`フォルダーの`PocketCatcher_main.ino`をArduino IDEで開きます。

2. 「ツール」で次のように選びます。

   | 項目 | 選ぶもの |
   |---|---|
   | ボード | Raspberry Pi Pico |
   | Flash Size | 2MB (no FS) |

   ![ツールの設定](images/photo/fw_tools.png)

3. 初めて書き込むときだけ、AE-RP2040のBOOTボタンを押したままAE-RP2040とPCをUSB Type-Cケーブルでつなぎます。

   ![BOOTボタン](images/photo/fw_bootsel.jpg)

4. 「ツール」→「ポート」でAE-RP2040のポートを選びます。

5. 「書き込み」(→のボタン)を押します。

6. Arduino IDEの下の欄にエラーが出ずに書き込みが終わったら、USB Type-Cケーブルを抜きます。

## 4.4 確かめること

- [ ] ボードに「Raspberry Pi Pico」、Flash Sizeに「2MB (no FS)」を選んで書き込んだ
- [ ] 書き込みがエラーなしで終わった

これでプログラムの書き込みは完了です。
