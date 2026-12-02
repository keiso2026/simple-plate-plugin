# Simple Plate ― プレートリバーブ

JUCE 8 で作った、クラシックなプレートリバーブ（EMT 140 タイプ）を目指したエフェクトプラグインです。

## このプラグインについて

- **名前**: Simple Plate（メーカー名: keiso、プラグインコード: SPlt）
- **形式**: VST3 と AU（Audio Unit）の両方をビルドします（＋ Standalone）
- **対応チャンネル**: モノラル入力／ステレオ入力対応、出力はステレオ
- **動作環境**: macOS 10.13（High Sierra）以降（Intel Mac）／ macOS 11（Big Sur）以降（Apple Silicon Mac）。ユニバーサルバイナリです。最低バージョンはビルド設定で 10.13 に固定しています（`CMAKE_OSX_DEPLOYMENT_TARGET=10.13`）

## プレートリバーブの原理

EMT 140 は、バネで吊った約 2m × 1m の鋼板を入力トランスデューサーで振動させ、2つのピックアップで拾うリバーブです。残響は最初から密度が高く、ホール系のような「初期反射と後期残響の分かれ」がありません。残響時間はフェルト製ダンパーパッドと鋼板の距離で変えます（実機で約 0.8〜5 秒）。本プラグインではこのダンパー操作を **Decay** ノブ1本に対応させています。

## アルゴリズムについて（出典）

タンクのトポロジーは、プレートリバーブの標準的な設計として知られる Dattorro 型を採用しています。

- J. Dattorro, "Effect Design, Part 1: Reverberator and Other Filters", *Journal of the Audio Engineering Society*, Vol. 45, Issue 9, pp. 660-684, September 1997.

実装はこの論文で公開されたトポロジーをもとに独自に書いたもので、論文の文章・図・コードを転載したものではありません。

## 商標について

本プラグインは、クラシックな EMT 140 プレートリバーブに着想を得た**独自の作品**です。EMT と提携・公認の関係はなく、EMT の製品でもありません。「EMT 140 タイプ」などの表現は音の傾向を説明するための記述的な表現です。

## パラメーター

全パラメーターとも DAW からオートメーションできます。変更時は全てスムージングされ、鳴らしながら動かしてもジッパーノイズやクリックは出ません。

| パラメーター | 範囲 | 初期値 | 説明 |
|---|---|---|---|
| ON/OFF | ON / OFF | ON | OFF のときはバイパス（ドライがそのまま出ます）。切り替えは約40msのクロスフェードで、バイパス中もリバーブ回路は回り続けるので、ON に戻した瞬間から残響が生きています |
| Pre-Delay | 0〜200 ms | 20 ms | リバーブが始まるまでの遅れ |
| Decay | 0.3〜6.0 秒（対数） | 2.0 秒 | 残響時間。実機のダンパーパッド相当のメインコントロール |
| Damping | 2〜16 kHz | 8 kHz | 高域の減衰の速さ。下げると暗くヴィンテージ寄り、長く残すと自然に暗くなります |
| Low Cut | 20〜500 Hz | 80 Hz | 入力側のローカット。残響の濁り防止 |
| High Cut | 4〜20 kHz | 18 kHz | 出力側のハイカット |
| Bass Decay | 0.5〜1.5 倍 | 1.0 倍 | 低域だけの残響時間の倍率 |
| Width | 0〜100 % | 100 % | 残響のステレオ幅 |
| Mix | 0〜100 % | 30 % | ドライ／ウェットのバランス。センドで使うときは 100 % に |
| Output | -24〜+12 dB | 0 dB | 最終音量 |
| Preset | 下表の5種 | Init | 選んだときにだけ各パラメーターへ反映されます |

## プリセット（Preset）

| Preset | 変更される値 | 想定 |
|---|---|---|
| Init | 全パラメーターを初期値にリセット |  |
| Vocal Plate | Decay 2.4 秒 / Pre-Delay 35 ms / Damping 9 kHz | 定番の歌プレート |
| Snare Plate | Decay 1.4 秒 / Pre-Delay 5 ms / Damping 12 kHz | 明るく短く |
| Long Plate | Decay 4.5 秒 / Pre-Delay 50 ms / Damping 6 kHz | バラード用 |
| Dark Vintage | Decay 2.8 秒 / High Cut 8 kHz / Damping 4 kHz | 落ち着いた質感 |

- Preset を選んだ後は各ノブは自由に動かせます。別の Preset に切り替えたときにだけ値が再設定されます。
- プロジェクトを読み込んだときに、保存されていたノブ位置がプリセットで上書きされることはありません。

## ライセンス（Licence）

本プロジェクトは **GNU Affero General Public License v3.0（AGPL-3.0）** の下で公開されています。全文はリポジトリ直下の `LICENSE` ファイルをご覧ください。

- 本プロジェクトは JUCE 8 を使用しており、その利用形態は JUCE の AGPLv3 オープンソースライセンスです。
- 本プラグインに対応するソースコード（Corresponding Source）は、このリポジトリそのものです。

## ビルドの仕組み

このプロジェクトを GitHub に置くと、`.github/workflows/build-mac.yml` により GitHub の Mac（macos-15-intel ランナー、ユニバーサルバイナリ）が自動でビルドします。JUCE 本体はビルド時に自動でダウンロードされます。ワークフローには、ビルド後に `vtool` で最低 macOS バージョン（minos）を Intel／Apple Silicon 別に確認し、読めなかった場合（空欄・解析不能）も含めて上限（Intel 10.13／Apple Silicon 11.0）を超えたら失敗させるステップが含まれています。

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」
- 緑色のチェックマークが付けば成功です

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `SimplePlate-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `Simple Plate.vst3`
   - `Simple Plate.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `Simple Plate.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `Simple Plate.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

ターミナルで次の2行を実行してください。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Simple Plate.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Simple Plate.component"
```

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **Simple Plate**（keiso 製）が表示されれば成功です
3. ボーカルやスネアで Decay／Damping の効き、Preset の切り替え、ON/OFF でプチノイズが出ないかを確認してください

## プロジェクト構成

```
.
├── CMakeLists.txt            ビルド設定（JUCE 8.0.10 を自動取得、最低macOS 10.13）
├── LICENSE                   AGPL-3.0 全文
├── SPEC.md                   確定仕様書 v1.0
├── Source/
│   ├── DattorroPlate.h         Dattorro型プレート本体（DSP）
│   ├── PluginProcessor.h/.cpp  パラメーター／プリセット／入出力処理
│   └── PluginEditor.h/.cpp     画面（ロータリー9つ＋Presetコンボ＋ON/OFF＋バージョン表示）
├── Test/
│   └── TestMain.cpp            DSPサニティテスト（任意ビルド、製品には含まれません）
└── .github/workflows/
    └── build-mac.yml         GitHub Actions の自動ビルド設定（minos確認ステップ付き）
```

## 修正履歴

### v1.0.0（2026-12-02）初版
