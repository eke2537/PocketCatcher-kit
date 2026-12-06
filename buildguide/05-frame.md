# 5. フレーム

機体の骨組みになるフレームを組み立てます。下段・中段・上段に分けてそれぞれ組み立てた後、積み重ねてつなぎます。

※この章から後の写真では、電線を編んでまとめています。編まなくても構いません。編み方は本数で変えています。

- 2本: ねじる
- 3本: 三つ編み
- 4本: 四つ編み

## 5.1 使うもの

### 3Dプリント部品

| 名前 | ファイル名 | 数 | 色 |
|---|---|---|---|
| フレーム(下段) | `frame_corner_bottom_front_left`・`_front_right`・`_rear_left`・`_rear_right` | 各1 | 色① |
| フレーム(中段) | `frame_corner_mid_front_left`・`_front_right`・`_rear_left`・`_rear_right` | 各1 | 色① |
| フレーム(上段) | `frame_corner_top_front_left`・`_front_right`・`_rear_left`・`_rear_right` | 各1 | 色① |
| フレーム連結ジョイント | `frame_coupler` | 20 | 色① |
| 景品獲得口ボックス | `chute_box`(Plate&Control Panelのフォルダー) | 1 | 色③ |
| ケーブルカバーの枠(下・上) | `cable_cover_bottom_frame`・`cable_cover_top_frame` | 各1 | 色③ |
| Xリミットスイッチのスペーサー | `X_LimSW_spacer`(GantryUnitのフォルダー) | 2 | 色③ |

### そのほかの部品

| 名前 | 数 | 使う場所 |
|---|---|---|
| ギヤボックス(タミヤ70189) | 1 | Xのモーター |
| ラダーチェーン&スプロケットセット(タミヤ70142)の部品 | ステーF1、スプロケットF4・F5・F7、3×50mm六角シャフト、M3×8mmタッピングビス | Xのスプロケット |
| マイクロスイッチSS-10GL13 | 2 | X最小・X最大のリミットスイッチ |
| 基板(プログラムを書き込んだもの) | 1 | フレーム(下段)の左奥 |
| なべ小ねじM3×8mm | 52 | フレーム連結ジョイント40、ケーブルカバーの枠4、Xのモーターとスプロケット4、基板4 |
| なべ小ねじM2×15mm | 4 | Xのリミットスイッチ |
| 電線(赤・黒・白) | | [電線の一覧](wiring-lengths.md)のNo.1・2、11〜14 |
| 熱収縮チューブ | 少し | はんだ付けしたところの絶縁 |

### 道具

- ドライバー(M2・M3のねじを回せるもの)
- はんだごて、はんだ
- マスキングテープ、ペン

## 5.2 インサートナットを入れる

次の部品にインサートナットを熱圧入します。入れる場所は写真で確かめてください。

1. フレーム連結ジョイント(`frame_coupler`)16個に、2個のナットを同じ面から入れます。

   ![同じ向きに入れたフレーム連結ジョイント](images/photo/nut_frame_coupler_same.jpg)

2. 残りの4個には、表の面と裏の面から1個ずつ入れます。この4個は下段と中段をつなぐときに使います。

   ![互い違いに入れたフレーム連結ジョイント](images/photo/nut_frame_coupler_alt.jpg)

3. フレーム(上段)の右奥(`frame_corner_top_rear_right`)にM3を4個とM2を2個入れます。

   ![フレーム(上段)の右奥のナット](images/photo/nut_frame_corner_top_rear_right.jpg)

4. フレーム(上段)の左奥(`frame_corner_top_rear_left`)にM3を6個とM2を2個入れます。

   ![フレーム(上段)の左奥のナット](images/photo/nut_frame_corner_top_rear_left.jpg)

5. フレーム(中段)の左手前(`frame_corner_mid_front_left`)に、M3を6個入れます。

   ![フレーム(中段)の左手前のナット](images/photo/nut_frame_corner_mid_front_left.jpg)

6. フレーム(中段)の右手前(`frame_corner_mid_front_right`)に、M3を6個入れます。

   ![フレーム(中段)の右手前のナット](images/photo/nut_frame_corner_mid_front_right.jpg)

7. フレーム(中段)の左奥(`frame_corner_mid_rear_left`)に、M3を8個入れます。

   ![フレーム(中段)の左奥のナット1](images/photo/nut_frame_corner_mid_rear_left.jpg)
   ![フレーム(中段)の左奥のナット2](images/photo/nut_frame_corner_mid_rear_cablecover_left.jpg)

8. フレーム(中段)の右奥(`frame_corner_mid_rear_right`)に、M3を6個入れます。

   ![フレーム(中段)の右奥のナット](images/photo/nut_frame_corner_mid_rear_right.jpg)

9. フレーム(下段)の左手前(`frame_corner_bottom_front_left`)に、M3を4個入れます。

   ![フレーム(下段)の左手前のナット](images/photo/nut_frame_corner_bottom_front_left.jpg)

10. フレーム(下段)の右手前(`frame_corner_bottom_front_right`)に、M3を4個入れます。

    ![フレーム(下段)の右手前のナット](images/photo/nut_frame_corner_bottom_front_right.jpg)

11. フレーム(下段)の左奥(`frame_corner_bottom_rear_left`)に、M3を8個入れます。

    ![フレーム(下段)の左奥のナット](images/photo/nut_frame_corner_bottom_rear_left.jpg)

12. フレーム(下段)の右奥(`frame_corner_bottom_rear_right`)に、M3を4個入れます。

    ![フレーム(下段)の右奥のナット](images/photo/nut_frame_corner_bottom_rear_right.jpg)

## 5.3 フレーム連結ジョイントの使い方

1. つなぐ2つのフレームの筒に、フレーム連結ジョイントを半分ずつ差し込みます。

   ![フレーム連結ジョイントを差し込むところ](images/photo/frame_coupler_insert.jpg)

2. 両方のフレームの穴からM3×8mmのねじを1本ずつ入れて留めます。

   ![ねじで留めたところ](images/photo/frame_coupler_screw.jpg)

## 5.4 下段を組む

1. フレーム(下段)の4個をファイル名の向きに並べます。`front_left`は手前の左、`rear_right`は奥の右です。

   ![下段の並べ方](images/photo/frame_bottom_layout.png)

2. となり合うフレームをフレーム連結ジョイント4個でつなぎ、四角にします。

   ![下段を組んだところ](images/photo/frame_bottom_done.jpg)

## 5.5 中段を組む

1. フレーム(中段)の4個を下段と同じように並べ、フレーム連結ジョイント4個でつないで四角にします。

   ![中段を組んだところ](images/photo/frame_mid_done.jpg)

## 5.6 上段を組む

1. フレーム(上段)の4個を下段と同じように並べ、フレーム連結ジョイント4個でつないで四角にします。

   ![上段を組んだところ](images/photo/frame_top_done.jpg)

## 5.7 段を積む

1. 下段の4本の柱に、ナットを表と裏から入れたフレーム連結ジョイントを1個ずつ差し込みます。

2. 景品獲得口ボックス(`chute_box`)を下段の左手前に置きます。ボックスはねじで留めず、下段と中段の間に挟みます。

   ![景品獲得口ボックスを置いたところ](images/photo/frame_chute_box.jpg)

   > **注意**: 中段を載せた後は、景品獲得口ボックスを入れられません。入れ忘れると中段を外すことになります。

3. 中段を上から載せて柱どうしをつなぎ、ねじで留めます。

   ![下段と中段を積んだところ](images/photo/frame_stack_mid.jpg)

4. 中段の4本の柱にフレーム連結ジョイントを差し込み、上段を載せて同じように留めます。

   ![3段を積んだところ](images/photo/frame_stack_top.jpg)

## 5.8 ケーブルカバーの枠を付ける

1. 下の枠(`cable_cover_bottom_frame`)を左奥のフレーム(中段)に当て、M3×8mmのねじ2本で留めます。

2. 上の枠(`cable_cover_top_frame`)を左奥のフレーム(上段)に当て、M3×8mmのねじ2本で留めます。

   ![上下の枠を付けたところ](images/photo/frame_cable_cover_topbottom.jpg)

## 5.9 Xのモーターとスプロケットを付ける

モーターはフレーム(上段)の左奥に、スプロケットは右奥に付けます。

1. タミヤの説明書に従ってギヤボックス(70189)をギヤ比149.9:1で組み立てます。

   ![組み立てたギヤボックス](images/photo/gantry_y_gearbox.jpg)

   ギヤボックスに付いているグリスは、余った分を捨てずに取っておいてください。「8. 全体の組み合わせ」でXレールに塗ります。

2. スプロケットF5とF7を重ね、セットに付いているM3×8mmのタッピングビスで留めます。

   ![F5とF7を留めたところ](images/photo/frame_x_sprocket_f5f7.jpg)

3. 2で作ったスプロケットをギヤボックスの六角シャフトに差し込みます。

   ![スプロケットを差し込んだところ](images/photo/frame_x_sprocket_motor.jpg)

4. 延長の電線(赤・黒)に熱収縮チューブを通しておきます。長さは[電線の一覧](wiring-lengths.md#モーター)のNo.1・2です。

5. モーターの赤の線に赤の電線を、黒の線に黒の電線をはんだ付けします。はんだ付けしたところに熱収縮チューブをかぶせて絶縁します。

6. ギヤボックスをフレーム(上段)の左奥にM3×8mmのねじ2本で留めます。

   ![モーターを付けたところ](images/photo/frame_x_motor.jpg)

7. ステーF1をフレーム(上段)の右奥にM3×8mmのねじ2本で留めます。

   ![ステーを付けたところ](images/photo/frame_x_sprocket.jpg)

8. スプロケットF4を3×50mmの六角シャフトでステーF1に付けます。

   ![ステーにスプロケットを付けたところ](images/photo/frame_x_stay.jpg)

## 5.10 Xのリミットスイッチを付ける

1. X最小のスイッチを、スペーサー(`X_LimSW_spacer`)を挟んでフレーム(上段)の左奥にM2×15mmのねじ2本で留めます。

   ![X最小のスイッチを付けたところ](images/photo/frame_x_switch_min.jpg)

2. X最大のスイッチも同じように右奥に留めます。

   ![X最大のスイッチを付けたところ](images/photo/frame_x_switch_max.jpg)

3. スイッチに付ける電線の端に熱収縮チューブを1本ずつ通しておきます。X最小のCOMに付ける2本は、1本のチューブにまとめて通します。

4. 次の表のとおりに電線をはんだ付けします。長さは[電線の一覧](wiring-lengths.md#x軸x-limit)のNo.11〜14です。

   | スイッチ | COMの端子 | NCの端子 |
   |---|---|---|
   | X最小(左奥) | GNDの渡り線(No.11)と、基板へ行くGND(No.12)の2本。どちらも黒 | 信号(No.13)。白 |
   | X最大(右奥) | GNDの渡り線(No.11)のもう一方の端。黒 | 信号(No.14)。赤 |

5. はんだ付けした端子に熱収縮チューブをかぶせて絶縁します。

   ![スイッチに電線を付けたところ](images/photo/frame_x_switch_wire1.jpg)
   ![スイッチに電線を付けたところ](images/photo/frame_x_switch_wire2.jpg)

6. 写真のように電線を通します。

   ![電線をまとめたところ](images/photo/frame_x_motorlimsw.jpg)

   電線の端にマスキングテープを巻き、つなぐ部品の名前(例: X MOTOR、X LIM SW)を書いておきます。

## 5.11 基板を付ける

1. 基板をフレーム(下段)の左奥にM3×8mmのねじ4本で留めます。

   ![基板を付けたところ](images/photo/frame_pcb.jpg)

## 5.12 確かめること

- [ ] 景品獲得口ボックスが下段と中段の間の左手前に挟まっている
- [ ] Xのモーターが左奥、ステーとスプロケットが右奥に付いている
- [ ] X最小とX最大のスイッチに電線が付き、はんだ付けしたところが熱収縮チューブで覆われている
- [ ] 電線の端に、つなぐ部品の名前を書いたマスキングテープが巻いてある
- [ ] 基板が下段の左奥に付いている

これでフレームは完成です。