<p align="center">
  <img src="nickey44a-logo.png" alt="nickey44a logo" width="720">
</p>

# zmk-config-nickey44a

分割40%ワイヤレス自作キーボード **「Nickey44A」** のZMK Firmware設定リポジトリです。

## Nickey44Aについて

- 44キーのオーソリニア配列を採用した左右分割キーボード
- Bluetooth対応の完全ワイヤレス設計
- Choc v2スイッチ対応のロープロファイル設計
- 単4電池で動作
- ボトムからトッププレートまで6.5mmの薄型設計
- 電池、キースイッチキャップ込で222gの軽量仕上げ

BOOTHでは、キット版と完成品を取り扱っています。

- [Nickey44A キット版](https://potamega.booth.pm/items/8744351)
- [Nickey44A 完成品](https://potamega.booth.pm/items/8744204)

セットアップ、ファームウェアの書き込み、Bluetoothペアリングなどの詳しい手順は、[Nickey44A ビルドガイド](https://nixiy.github.io/nickey-docs/nickey44a/)を参照してください。

---

## 現在のキーマップ

![Nickey44A Keymap](keymap-drawer/nickey44a.svg)

### 左手の高分解能ダイヤル＋右手の4方向スイッチ（v2）

[Radial Controller テスト用の左右のUF2](firmware/v2-dial-4way/)を両側に書き込み、右側を Windows に USB 接続してください。左手の[高分解能ダイヤル](https://github.com/sekigon-gonnoc/hires-dial-module)は左基板の J10 に同一面接点の6ピンFFCで接続します。モジュール側のコネクタは左下です。左右の TPS43 は J9 のままです。

全レイヤーで回転と押し込みを Windows の Radial Controller として送信します。ダイヤルを長押しして円形メニューを開き、回して項目を選び、押して決定します。まず音量を選び、回転で音量が変わるか、短押しでミュートを切り替えられるか確認します。[選択できる操作](https://support.microsoft.com/ja-jp/surface/accessories/dial/meet-surface-dial)はアプリによって変わります。

左側は I2C1（SDA D19、SCL D18、内部プルアップ）、MOTION D15、PUSH D17 を使用します。押し込みはキー位置49です。回転はセンサーイベントとして右側に転送します。[ドライバーの説明](https://github.com/sekigon-gonnoc/zmk-driver-hires-dial)によると、Bluetooth で使用する場合は再ペアリングが必要になることがあります。

### 右手の4方向スイッチ（v2）

右基板の J10 に[4方向スイッチモジュール](https://github.com/sekigon-gonnoc/4-direction-switch-module)を同一面接点の6ピンFFCで接続し、モジュール側コネクタを左下に配置する想定です。TPS43 は J9 に接続します。

| 操作 | 初期割り当て | J10 で Low になるピン |
|---|---|---|
| 上 | Page Up | 2 と 4 |
| 下 | Page Down | 3 |
| 左 | ブラウザの戻る | 2 |
| 右 | ブラウザの進む | 4 |
| 押し込み | マウス中クリック | 5 |

左ダイヤルを使わない場合は[4方向スイッチ用の左右のUF2](firmware/v2-4way/)を使用してください。DYA Studio と配列図では、1つのノブを十字形の5キーとして表示します。既存のキー番号はそのままで、追加位置は 44〜48（上・下・左・右・押し込み）です。レイヤー1〜3ではレイヤー0の割り当てを引き継ぎます。

---

## ⌨️ キーマップの変更方法 (Keymap Editor)

Web GUIツール **[Keymap Editor](https://nickcoutsos.github.io/keymap-editor/)** を使うと、コードを直接編集せずにブラウザ上でキーマップを変更できます。

1. 本リポジトリを自身のGitHubアカウントに Fork します。
2. [Keymap Editor](https://nickcoutsos.github.io/keymap-editor/)でForkしたリポジトリを選択し、キーマップを編集して保存します。
3. Commit / Push 後、GitHub Actions がファームウェアを自動ビルドします。

Forkの初回設定や詳しい編集手順は、[キーマップの変更方法](https://nixiy.github.io/nickey-docs/guides/keymap/)を参照してください。

> 💡 **コードを直接編集する場合:**  
> リポジトリ内の `config/nickey44a.keymap` を直接編集して Commit / Push することでも変更可能です。

---

## 🛠️ ファームウェアのビルドと書き込み方法 (Flashing)

Keymap Editorでの変更をCommit（または `main` ブランチへPush）すると、GitHub Actions がファームウェアを自動ビルドします。完了後、Actions の最新ワークフローから `firmware` をダウンロードしてください。

書き込みの詳しい手順は、[Firmwareの書き込み方法](https://nixiy.github.io/nickey-docs/guides/firmware/)を参照してください。左右のペアリングや設定リセットについては、[Nickey44A ビルドガイド](https://nixiy.github.io/nickey-docs/nickey44a/)を確認してください。

---

## 📄 ライセンス

This repository is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

### 第三者ライセンス

Nickey44A の昇圧回路は、cormoran 氏が [DYA Dash の回路設計解説](https://note.com/cormoran/n/n1e45fe7471d8) で紹介している、各種保護機能付き昇圧回路を参考にしています。DYA Dash の回路図（`*.kicad_sch`）は MIT License で提供されています。

- Copyright (c) 2025 cormoran
- ライセンス全文: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)
