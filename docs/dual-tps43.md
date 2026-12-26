# Nickey44A-PAD: 左右TPS43

## ジェスチャの割り当て

両手でのドラッグや指の本数別の操作は、[ジェスチャガイド](gestures.md)をご覧ください。

## 配線

右central／左peripheral。左右とも以下の配線・アドレスを使用する。

| J9 (TPS43) | 信号 | U2 (XIAO nRF52840 Plus) | GPIO |
|---|---|---|---|
| 1 | SDA | 18 / D14 | P0.09 (NFC1) |
| 2 | SCL | 17 / D13 | P1.01 |
| 3 | 3.3V | 12 / 3V3 | — |
| 4 | GND | 13 / GND | — |
| 5 | NRST | 16 / D12 | P0.19 |
| 6 | RDY | 15 / D11 | P0.15 |

v2 基板の TPS43 用コネクタは左右とも J9。J10 は別配線。
I2C アドレスは両側とも 0x74。D14 は nfct-pins-as-gpios で GPIO として使用する。
[Seeed 公式ピン表](https://wiki.seeedstudio.com/XIAO_BLE/)の Plus 版を参照。

各MCUに独立したI2Cバスがあるため、アドレスは同じでよい。
ピン配置は[`nickey44a_l.overlay`](../boards/shields/nickey44a/nickey44a_l.overlay)と
[`nickey44a_r.overlay`](../boards/shields/nickey44a/nickey44a_r.overlay)の定義に合わせている。
依存先のコミットは [config/west.yml](../config/west.yml) で固定する。

## v2 右側の動作確認

以下の手順でビルドする診断版は、
通常版と同じピンを使い、動作中の SDA と SCL に内部プルアップを追加する。
USB シリアルはログに使うため、この版では Studio を無効にしている。
通常版に戻すには nickey44a_r.uf2 を書き込む。

USB シリアルで起動ログを取得できた場合は、Device configuration error なら
J9 の電源、SDA、SCL、NRST と FPC の接触を確認する。
TPS43 driver successfully initialized と RDY interrupt configured が出ても
動かなければ、J9 の 6 番から U2 の 15 番までの RDY の導通を確認する。
起動後に接続すると初期化ログを取り逃がす場合がある。

診断版の再ビルドでは通常の右側ビルドから Studio 用の snippet と
CONFIG_ZMK_STUDIO=y を外し、次の CMake 引数を追加する。

    -DSNIPPET=zmk-usb-logging
    -DCONFIG_INPUT_LOG_LEVEL_INF=y
    -DEXTRA_DTC_OVERLAY_FILE=<v2リポジトリの絶対パス>/diagnostics/tps43_r.overlay

## 入力処理の変更先

- [zmk-input-processor-nickey](https://github.com/nixiy/zmk-input-processor-nickey) にスワイプ判定、任意の慣性処理、各 Devicetree バインディングをまとめている。v2 ではスワイプだけを有効にする。
- 左右の overlay で配線、座標の向き、スワイプの閾値とキー割り当て、ZMK 標準のスクロール倍率を指定する。センサーの読み取りは [zmk_driver_azoteq](https://github.com/nixiy/zmk_driver_azoteq/tree/540d4ff91420db9fe36a28ecbb033b9f71024bda) が担当する。
- モジュール更新時は `config/west.yml` の `revision` を更新し、ローカルではそのマニフェストを使うワークスペースで `west update zmk_driver_azoteq zmk-input-processor-nickey` を実行して再ビルドする。以前の同梱版と重複して登録しない。

## スクロールの調整

[v1.0](../firmware/v1.0/) の左用 `nickey44a_l.uf2` と右用
`nickey44a_r.uf2` をセットで書き込む。旧版とは左右間で送る値の単位が異なる。
右の縦スクロールと左の水平スクロールの両方で、指を離した後に慣性を加えない。

TPS43 の `scroll-sensitivity` を左右とも 100 にし、従来の 5% 変換で
サンプルごとに切り捨てていた小さな動きを右側へ渡す。スワイプ判定後に
`zip_scroll_scaler` で端数を繰り越す。高分解能版は 5 カウントで 1 単位を出力し、
HID の分解能倍率が 16 のとき 80 カウントでホイール 1 ノッチ相当になる。
旧設定の公称 20 カウントに対して移動量は約 25% だが、アプリや指の速度で体感は変わる。

速すぎる場合やホストが高分解能に対応しない場合は、右だけ互換版をビルドして書き込む。互換版は 80 カウントで通常の
ホイール 1 単位を出力する。右の通常ビルドに次の CMake 引数を加えて生成する。

    -DCONFIG_ZMK_POINTING_SMOOTH_SCROLLING=n
    -DDTS_EXTRA_CPPFLAGS=-DNICKEY_SCROLL_DIVISOR=80

互換版の検証には `scripts/check_dual_tps43.py` に `--legacy-scroll` を追加する。

## イベント経路

```text
左TPS43 → 左input-splitの標準processors → BLE split (reg=0)
        → 右input-split proxy (reg=0) → 左専用input-listener → drag_modifiers → scroll scaler → 共通HID
右TPS43 → 右input-listener → Snipe（Layer 1）→ drag_modifiers → orientation → swipe → scroll scaler → 共通HID
```

左のprocessor順序は次の通り。1〜4はBLE転送前、5〜6は右central側で行う。

| 順序 | Processor | 結果 |
|---|---|---|
| 1 | `zip_xy_scaler 0 1` | REL_X/Yを0化 |
| 2 | `left_swipe_axis_mapper` | 元のREL_HWHEELをHID出力対象外のREL_DIALに変換し、上下操作による水平スクロールと分離 |
| 3 | `left_wheel_to_hwheel` | REL_WHEELをREL_HWHEELへ変換、値と符号は保持 |
| 4 | `left_middle_click_mapper` | 2本指タップはBTN_1→BTN_2、2本指保持はBTN_3→BTN_1、3本指保持はBTN_2のまま |
| 5 | `drag_modifiers` | 左のボタン保持を右TPS43のカーソル操作と連動させる |
| 6 | `zip_scroll_scaler` | 水平スクロール量を端数保持で縮小 |

左TPS43の`invert-scroll-y`でWHEELの符号を反転してからHWHEELへ変換する。
上下スワイプによる水平スクロール方向は、初期のデュアルTPS43設定と逆になる。

BTN_0は変換しない。左はsingle-tapを有効にせず、press-and-hold、
two-finger-tap、scrollを有効にする。複数の指を置くときの誤入力対策として
1本指の保持開始を`hold-time = <70>`に設定した。

左の2本指・3本指の保持判定は200ms。保持中に左の指の本数が変わると解除する。
保持の前にスクロールを開始した場合や移動量の合計が16以上の場合は保持しない。
右の3本指タップは最初の接触から全指を離すまで250ms以内とし、移動量が16以上、スクロール開始、4本以上の接触で無効になる。

外部ドライバーが指の本数とハードウェアジェスチャーを同じフレームで処理する。
左の`multi-hold-ms`、
右の`three-tap-ms`は各overlayで変更できる。左のボタン変換は分割転送前に行う。

標準scalerはイベントを破棄せず値を0にするため、X/YのBLE通知件数は
減らない。左右スワイプの値とtouch、sync情報もそのまま転送される。

右の実測補正はXY交換と両軸反転を含む。左は上下操作をドライバーの
WHEELとして扱うため、右のコントローラー設定からswitch-xyを省き、
invert-xは維持する。左に追加のorientation processorはない。
同じ物理向きの実装を前提とした設定であり、左の取り付け向きと実機の
上下・左右判定は実機で確認する。

右TPS43はpress-and-holdを無効にし、Layer 1で左右スワイプをタブ移動へ切り替える。
通常レイヤーのスワイプ、タップ、orientation、
Layer 1 Snipe、感度、電源管理、RST/RDYは維持。
固定ZMKのHIDはボタン押下をカウントするため、右の移動イベントは左の
BTN_0保持を解除しない。

### ドラッグ中の修飾キー

右centralの [drag_modifiers](../src/input_processor_drag.c) を左右のリスナーで共有する。
左が接触中にボタンを押すと右TPS43をカーソル操作に切り替え、右のタップ・スクロール・スワイプを抑止する。
右1本指は相対移動量を使う。複数指ではスクロール判定によって相対移動が片軸になるため、
[IQS5xx-B000の仕様書](https://www.azoteq.com/images/stories/pdf/iqs5xx-b000_trackpad_datasheet.pdf)の
5.2節と8.1節に従い、同じ指の絶対座標の差分を使う。指の本数や追跡対象が変わったフレームは移動させない。

右の接触数が2本で左Shift、3本で左Ctrlに切り替わる。右手を置き直しても最大の本数を維持する。
左のボタンを離すと、マウスの解放を送信してから修飾キーを解放する。
左3本指保持では中ボタンの送信を右の移動開始まで保留し、ShiftまたはCtrl → 中ボタン → 移動の順に送信する。
右1本指の着地時は各軸の累積変位が6カウント未満の間、移動を抑える。
移動せずに左を離した場合は中クリックを送り、切断時には未送信の押下を破棄する。
左・右ボタンは従来どおり先に押下する。ボタン押下時に操作が決まるアプリでは後から修飾キーを変えても反映されない場合がある。

## 自動確認

ドライバーの作業ツリーでは `cc tests/test_contacts.c -o test_contacts` でホスト用のテストをコンパイルし、生成した実行ファイルで接触と座標の判定を検証できる。

以下はFW側の検査。左右のFWを通常のbuild.yaml設定でビルドしてから実行する。
Zephyr付属のpython-devicetreeを使い、生成されたDevicetreeと.configを検証する。

```powershell
python scripts/check_dual_tps43.py `
  --zephyr-base <Zephyrのパス> `
  --left-build <左buildディレクトリ> `
  --right-build <右buildディレクトリ>
```

確認対象はピン、RSTのActive HIGH、GPIO/pinctrl競合、gesture設定、
split reg/device/listener経路、central/peripheral、バッテリー・sleep・Studioの
有効設定、processor順序。生成されたprocessorの設定値からイベント変換を
モデル化し、負値を含むX/Y抑止、スワイプ軸と水平スクロール軸の分離、
右手のタブ移動のキー設定、WHEEL変換、BTN_1変換、BTN_0とsync保持、
左保持中の右タップを確認する。

この検証は実際のC処理・BLE通信・TPS43のgesture判定・HIDタイミングを
実行するものではない。実機動作の合格を意味しない。

### ドライバー外部化の検証

移植元は v2 の `01023a2`、ドライバーのベースは [geeksville の 66d5102](https://github.com/geeksville/zmk_driver_azoteq/commit/66d510249d139569a4060c35bd78c6a2159f83ed)。
[移植差分](https://github.com/nixiy/zmk_driver_azoteq/compare/66d510249d139569a4060c35bd78c6a2159f83ed...540d4ff91420db9fe36a28ecbb033b9f71024bda) のコミットを west で新規取得し、既存の ZMK `3931fac` 環境に外部モジュールとして渡した。
生成された `zephyr_modules.txt` と `build.ninja` で読み込み元を確認した。

| 対象 | ローカル検証結果 |
|---|---|
| 接触・座標テスト | 移植前の `scripts/test_contacts.c` と移植先の `tests/test_contacts.c` をそれぞれホストで実行し合格 |
| 現行構成 | 右（Studio有効）・左のUF2生成と `scripts/check_dual_tps43.py` に合格。Nickey固有のドラッグ処理は右だけに組み込まれた |
| 追加プロパティのない旧構成 | `92fc65b` のシールド・設定と今回のドライバーで左右UF2生成、当時の検査スクリプトに合格 |
| 移植前の現行構成との比較 | 左右それぞれ生成 `zephyr.dts` が一致。`.config` の有効な設定値の差はモジュール識別子のみ |

移植後の実機では、TPS43のタップ・保持とスクロール、PlasticityのShift＋中ドラッグ、BLE再接続、スリープ復帰を未検証。
配布済みの `firmware/v1.0` は更新していない。

### 過去の検証

2026-10-06の確認結果：左右TPS43ドライバーとinput-splitを含むFWビルド成功。
左の標準scaler/code mapperもコンパイル成功。上記自動確認はすべてPASS。
Devicetree/bindingエラーなし。非推奨設定、peripheralのZMK_USB依存、
右ZMKのcombo/event_manager配列境界についてビルド警告あり。

2026-10-07の確認結果：左手のタブ移動を追加した左右FWのビルド成功。
スワイプ軸と水平スクロール軸の分離、タブ移動のキー設定を含む自動確認は
すべてPASS。実機でのスワイプ方向とブラウザの動作確認は未実施。

Layer 1の右手タブ移動追加後も、右FWのビルドと自動確認はPASS。
通常時の進む／戻るとLayer 1のタブ移動のキー設定を検証済み。

## 実機確認（未実施）

左右それぞれ新しいUF2を書き込み、通常のBLE split接続後に確認する。
既存のペアリング情報はまず維持する。settings_resetは通常の更新では不要。

ジェスチャの動作は[ジェスチャガイド](gestures.md)と照合する。加えて、次の点を確認する。

- 左手で保持したまま右手でドラッグでき、左手の指を離すとドロップできる。
  左手の指を少し動かしても座標に影響せず、右手を止めても保持が継続する。
- 左の各ボタン保持中に右2本でShift、3本でCtrlが入り、右を置き直しても継続する。
  左を離すと修飾キーが解除され、次の右タッチで通常の操作に戻る。
- 左手の左右スワイプでタブが切り替わらず、上下操作で水平スクロールできる。
- Layer 1では右手の右スワイプで右のタブ、左スワイプで左のタブへ移動する。
  通常レイヤーに戻すと進む／戻るへ戻り、Layer 1のSnipeと縦スクロールも動作する。
- 左右のキー入力と両側のバッテリー取得が従来通りに動作する。
- 左右同時操作を繰り返しても、クラッシュ・ボタン固着・入力欠落がない。
- 両側のDeep Sleep後にキーで復帰すると、splitが再接続し、両TPS43とキーを操作できる。

必要ならホストのHIDイベント表示で、左の1本指・2本指・3本指の保持がそれぞれ
BTN_0・BTN_1・BTN_2のDOWN/UPに対応することを確認する。左の2本指タップは
BTN_2となり、上下操作では水平wheelが出る。左由来の非ゼロX/Yがないことも確認する。

Deep Sleepでは起動時の既存RST処理を利用する。新たなsleep hookはない。
左とのBLE切断を右で検出すると、入力キュー経由でドラッグを終了する。
実機では保持中の左の再起動後にボタンと修飾キーが残らないことも確認する。
