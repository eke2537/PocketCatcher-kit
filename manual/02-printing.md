# 2. 3Dプリント部品の印刷

3Dプリント部品をSTLファイルから印刷します。STLファイルは印刷するときの向きで作ってあります。向きを変えずにスライサーに並べてください。

## 2.1 使うもの

| もの | 内容 |
|---|---|
| STLファイル | `Frame`・`GantryUnit`・`ArmUnit`・`CableCover`・`Plate&Control Panel`の5つのフォルダーに分けてあります |
| PLAフィラメント | 白・赤・黒 |

ファイル名の最後の`(x2)`などは印刷する数です。

## 2.2 プリンターの大きさ

一番大きい部品はフレームの角の部品で、150×150×150mmあります。縦・横・高さとも150mm以上を造形できるプリンターを使ってください。

## 2.3 印刷の設定

すべての部品を次の設定で印刷します。作者はBambu Lab P1Sで印刷しています。

| 項目 | 設定 |
|---|---|
| フィラメント | PLA |
| ノズル | 0.4mm |
| 積層の高さ | 0.2mm |
| 壁の数 | 2 |
| 充填率 | 20% |
| サポート材 | ツリー型。ビルドプレートの上だけでなく部品の上にも付ける |
| ブリム | スライサーの自動 |

次の部品は細くて背が高いのでブリムを必ず付けてください。

- `claw_stop_pin_LR(x2)`
- `cable_cover_bottom_frame(x1)`、`cable_cover_top_frame(x1)`、`cable_cover_topbottom_lid(x2)`

## 2.4 部品の一覧

全部で86個の部品を印刷し、合わせて約43時間かかります。時間とフィラメントの量は作者のスライサーの表示値(サポート材を含む)で、プリンターの機種と並べ方によって変わります。

並べ方の図は作者がP1Sで印刷したときのものです。プリンターの大きさに合わせて並べてください。

### Frame(白、約21.5時間・817g)

| ファイル | 色 | 数 |
|---|---|---|
| `frame_corner_bottom_front_left(x1)`、`frame_corner_bottom_front_right(x1)`、`frame_corner_bottom_rear_left(x1)`、`frame_corner_bottom_rear_right(x1)` | 白 | 各1 |
| `frame_corner_mid_front_left(x1)`、`frame_corner_mid_front_right(x1)`、`frame_corner_mid_rear_left(x1)`、`frame_corner_mid_rear_right(x1)` | 白 | 各1 |
| `frame_corner_top_front_left(x1)`、`frame_corner_top_front_right(x1)`、`frame_corner_top_rear_left(x1)`、`frame_corner_top_rear_right(x1)` | 白 | 各1 |
| `frame_coupler(x20)` | 白 | 20 |

| | |
|---|---|
| ![Frameの並べ方1](images/cad/plate_frame_1.png) | ![Frameの並べ方2](images/cad/plate_frame_2.png) |
| ![Frameの並べ方3](images/cad/plate_frame_3.png) | ![Frameの並べ方4](images/cad/plate_frame_4.png) |

### GantryUnit(黒・赤、約4.5時間・136g)

| ファイル | 色 | 数 |
|---|---|---|
| `x_beam_front(x1)`、`x_beam_rear(x1)`、`x_carriage(x1)`、`x_chain_clamp(x1)`、`z_endstop_trigger(x1)` | 黒 | 各1 |
| `x_beam_coupler(x2)`、`x_endstop_trigger(x2)`、`z_spool_flange(x2)`、`z_spool_hub(x2)`、`X_LimSW_spacer(x2)` | 黒 | 各2 |
| `y_carriage(x1)`、`y_beam_cover(x1)`、`y_chain_clamp(x1)` | 赤 | 各1 |
| `x_rail(x2)` | 赤 | 2 |

| | |
|---|---|
| ![GantryUnitの並べ方(黒)](images/cad/plate_gantry_1.png) | ![GantryUnitの並べ方(赤)](images/cad/plate_gantry_2.png) |

### ArmUnit(白・赤・黒、約4時間・123g)

| ファイル | 色 | 数 |
|---|---|---|
| `claw_arm_left(x1)`、`claw_arm_right(x1)` | 白 | 各1 |
| `claw_housing_bottom(x1)`、`claw_housing_top(x1)`、`claw_spring_left(x1)`、`claw_spring_right(x1)` | 赤 | 各1 |
| `claw_guide_stage1(x1)`、`claw_guide_stage2(x1)`、`claw_guide_stage3(x1)`、`claw_guide_adapter(x1)`、`claw_servo_mount(x1)`、`claw_spring_coupler_left(x1)`、`claw_spring_coupler_right(x1)` | 黒 | 各1 |
| `claw_stop_pin_LR(x2)` | 黒 | 2 |

| | | |
|---|---|---|
| ![ArmUnitの並べ方(白)](images/cad/plate_arm_1.png) | ![ArmUnitの並べ方(赤)](images/cad/plate_arm_2.png) | ![ArmUnitの並べ方(黒)](images/cad/plate_arm_3.png) |

### CableCover(黒、約1.5時間・22g)

| ファイル | 色 | 数 |
|---|---|---|
| `cable_cover_bottom_frame(x1)`、`cable_cover_top_frame(x1)` | 黒 | 各1 |
| `cable_cover_topbottom_lid(x2)` | 黒 | 2 |

![CableCoverの並べ方](images/cad/plate_cable_1.png)

### Plate&Control Panel(黒、約11.5時間・523g)

| ファイル | 色 | 数 |
|---|---|---|
| `deck_front_left_chute(x1)`、`chute_box(x1)`、`chute_front(x1)` | 黒 | 各1 |
| `deck_FR,RR,RL(x3)` | 黒 | 3 |
| `trim_panel_plain(x1)`、`trim_panel_control(x1)`、`trim_panel_USB Type-C(x1)` | 黒 | 各1 |
| `trim_panel_notched_front(x2)`、`trim_panel_notched_rear(x2)` | 黒 | 各2 |
| `control_panel_frame(x1)`、`control_panel_lid(x1)` | 黒 | 各1 |

| | |
|---|---|
| ![Plate&Control Panelの並べ方1](images/cad/plate_panel_1.png) | ![Plate&Control Panelの並べ方2](images/cad/plate_panel_2.png) |
| ![Plate&Control Panelの並べ方3](images/cad/plate_panel_3.png) | ![Plate&Control Panelの並べ方4](images/cad/plate_panel_4.png) |
| ![Plate&Control Panelの並べ方5](images/cad/plate_panel_5.png) | ![Plate&Control Panelの並べ方6](images/cad/plate_panel_6.png) |
| ![Plate&Control Panelの並べ方7](images/cad/plate_panel_7.png) | |

## 2.5 印刷した後

1. サポート材・ブリム・バリを取ります。
2. 部品をフォルダーごとに分けておきます。

これで3Dプリント部品がそろいました。
