# Nickey44A-PAD v2 の作業ガイド

このリポジトリは [Nickey44A-PAD v2](https://github.com/nixiy/zmk-config-nickey44a-pad-v2) の ZMK 設定と基板固有の実装を管理する。作業開始時に `git rev-parse --show-toplevel` と `git status -sb` を確認する。隣の無印 `zmk-config-nickey44a-pad` は移植元。v2 の初期取り込みは `dddedca`（無印の `b3df4da`）。

## 変更先の選び方

- 普段の構成は `main` の左右 TPS43。J10 に接続する [4方向スイッチ](https://github.com/sekigon-gonnoc/4-direction-switch-module) と [高分解能ダイヤル](https://github.com/sekigon-gonnoc/hires-dial-module) の実験は `enable-other-module` に分けた。右の4方向と押し込みは Page Up／Down、戻る／進む、中クリック。左は Radial Controller の検証用。モジュールの押し込みと親指最内側のキーを区別する。
- 左右のピン、センサー設定、処理順、レイヤー別の割り当ては [シールド](boards/shields/nickey44a/) の `nickey44a_l.overlay` と `nickey44a_r.overlay`。機能の有効化とデバイス名は [config](config/) の左右の `.conf`。右が central（USB・Studio）、左が peripheral。
- TPS43 の指の本数、座標、タップと保持の排他は [zmk_driver_azoteq](https://github.com/nixiy/zmk_driver_azoteq/tree/540d4ff91420db9fe36a28ecbb033b9f71024bda) の `drivers/input/tps43.c`、`contacts.h`、`drag_motion.h`。両パッドの連携・修飾キー・BLE切断時の処理はこのFWの [src/input_processor_drag.c](src/input_processor_drag.c) で公開ヘッダー `<azoteq/tps43.h>` を使用する。ベースは [geeksville/zmk_driver_azoteq 66d5102](https://github.com/geeksville/zmk_driver_azoteq/tree/66d510249d139569a4060c35bd78c6a2159f83ed)。ライセンスを保持し、west から同じドライバーを二重登録しない。
- 入力イベントだけで完結する汎用スワイプと任意の慣性は [zmk-input-processor-nickey](https://github.com/nixiy/zmk-input-processor-nickey) で管理する。依存先は [config/west.yml](config/west.yml) の SHA が基準。共通モジュールを変更したら、ローカルで組み合わせを検証し、公開が承認された変更がリモートから取得可能になった後に v2 の SHA を更新する。ローカルの未公開コミットは Actions から取得できない。

## 配線と配列

- 基板は XIAO nRF52840 Plus。左右とも TPS43 は J9、I²C アドレスは各側で `0x74`。SDA=P0.09、SCL=P1.01、NRST=P0.19、RDY=P0.15。SDA の NFC ピン設定と RST の極性も確認する。[配線・診断手順](docs/dual-tps43.md) と [Seeed ピン表](https://wiki.seeedstudio.com/XIAO_BLE/) を参照。手元の KiCad 原図は兄弟リポジトリ `nickey-design/nickey44A/pcb/Nickey44A-PAD/` 配下の `Nickey44A-PAD_L` と `Nickey44A-PAD_R`。改版時は各側の回路図と PCB のネットを照合する。
- 使用中のキーマップは [config/nickey44a.keymap](config/nickey44a.keymap)。シールドにも同名の既定ファイルがある。物理配置は片側6列×3段＋親指4キー。最内側は左Win、右Delete。bindings の改行から物理位置を推測せず、`nickey44a.dtsi` の `physical_layout0` と `default_transform` で照合する。
- 配列変更時は DYA Studio の実機表示と [サムネイル](keymap-drawer/nickey44a.svg) の両方を確認する。図の入力は `config/nickey44a.json` とキーマップ。[描画ワークフロー](.github/workflows/draw.yml) の対象にシールドの dtsi は含まれない。以前の配列が出る場合は右側の書き込み先、接続名、生成 DTS を確認する。

## 入力の回帰確認

使い方は [ジェスチャガイド](docs/gestures.md)、配線・判定時間・処理順・実機テストは [開発資料](docs/dual-tps43.md) に分ける。操作変更時は両方を更新する。利用者向けの表では保持をドラッグに集約し、割り当てなしは `-`、内部の判定時間は開発資料に記載する。

- 左はカーソル移動を抑止。2本指タップは中クリック、上下操作は水平スクロール。左右スワイプは全レイヤーで割り当てなし。右は1／2／3本指タップで左／右／中クリック。右の物理左スワイプは進む、右は戻る。Layer 1 では左／右のタブへ移動し、1本指移動は通常の2/3。
- 両側の感度は `scroll-sensitivity = <100>`。右でスワイプ判定後に端数保持の `zip_scroll_scaler` で1/5にする。高分解能スクロールを有効にし、慣性は無効。小さい正負の移動、方向反転、指を離した直後を試す。
- 左1／2／3本指保持で左／右／中ボタン。保持中は右のタップ・スクロール・スワイプを抑止。右1／2／3本指で通常／Shift／Ctrl。右を置き直しても最大の本数を維持し、左を離したらボタン、修飾キーの順で解放する。物理キーで押した修飾キーの参照カウントも保つ。
- **Plasticity で確認済み**。左3本＋右2本は Shift 押下 → 中ボタン押下 → 移動の順にする。中ボタンを先に送ると通常の中ドラッグになった。中ボタンだけ移動開始まで保留し、静止したまま通常解放なら中クリック、切断なら保留を破棄する。左・右ボタンは即時押下。9通りの組み合わせ、段階的な離指、再接触、BLE 切断・再接続後の固着を確認する。
- 複数指の移動ではスクロール用の相対値が片軸に限定される。同じ指の絶対座標を追い、本数や追跡スロットが変わったときは差分を破棄する。[IQS5xx-B000 データシート](https://www.azoteq.com/images/stories/pdf/iqs5xx-b000_trackpad_datasheet.pdf) の 5.2、7、8.1 節を参照。

## ローカル検証と配布

[build.yaml](build.yaml) と [ビルドワークフロー](.github/workflows/build.yml) が配布構成の基準。以下は依存関係を取得済みの Windows 環境で、v2 ルートから兄弟リポジトリの作業ツリーを試す例。実行前に ZMK・ドライバー・processor の HEAD を west.yml と比較し、別のコピーが west に登録済みなら重複を避ける。

```powershell
$root = "$HOME/zmk-workspace-nickey" -replace '\\','/'
$repo = (Get-Location).Path -replace '\\','/'
$mod = (Resolve-Path ../zmk-input-processor-nickey).Path -replace '\\','/'
$driver = (Resolve-Path ../zmk_driver_azoteq).Path -replace '\\','/'
$env:Path = "$root/.venv/Scripts;$env:Path"
$env:ZEPHYR_BASE = "$root/workspace/zephyr"
$env:ZEPHYR_SDK_INSTALL_DIR = "$root/zephyr-sdk-0.16.3"
$out = "$root/build/nickey_check"
Push-Location "$root/workspace"
try {
    foreach ($side in 'r','l') {
        $extra = @()
        if ($side -eq 'r') {
            $extra = @('-DSNIPPET=studio-rpc-usb-uart','-DCONFIG_ZMK_STUDIO=y')
        }
        west build -s zmk/app -d "${out}_$side" -b seeeduino_xiao_ble -- `
            "-DSHIELD=nickey44a_$side rgbled_adapter" "-DZMK_CONFIG=$repo/config" `
            "-DZMK_EXTRA_MODULES=$repo;$driver;$mod" @extra
        if ($LASTEXITCODE) { throw "Build failed ($side)" }
    }
} finally {
    Pop-Location
}
& "$root/.venv/Scripts/python.exe" scripts/check_dual_tps43.py `
    --zephyr-base $env:ZEPHYR_BASE --left-build "${out}_l" --right-build "${out}_r"
```

- 構成を変えたら別のビルド先を使う。生成物は各ビルド先の `zephyr/zmk.uf2`。上のスクリプトは生成 DTS・設定とイベントモデルを検査する。ホストの C コンパイラーで ドライバー側の `tests/test_contacts.c` もビルドして実行すると、指の増減と座標差分を検査できる。HID の送信順、BLE、スリープ復帰、操作感は実機確認と区別して報告する。
- [配布版](firmware/README.md) は現在 `firmware/v1.0/` の `nickey44a_l.uf2`、`nickey44a_r.uf2`、`settings_reset.uf2`。試作は配布版と区別する。配布更新時は書き込み確認した成果物とコピー先のハッシュを照合し、リンクも確認する。通常更新で設定リセットは不要。
