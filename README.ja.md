# WILD WHARF: FISTS AT DAWN

[![WILD WHARF: FISTS AT DAWN の題字と夕暮れの港、12人の登場人物](web/assets/og.jpg)](https://uedayou.github.io/wild-wharf/)

[![Build and test](../../actions/workflows/test.yml/badge.svg)](../../actions/workflows/test.yml)

[English](README.md) | 日本語

スーパーファミコン（SNES）用の、2ライン制の対戦格闘ゲームです。港町の波止場を舞台に、12人と、隠しキャラクター1人が戦います。C言語と [PVSnesLib](https://github.com/alekmaul/pvsneslib) で作っています。

**[ブラウザで遊ぶ](https://uedayou.github.io/wild-wharf/)** | [プレイ動画を見る](https://youtu.be/qXk0cN0V_D4)（YouTube）

![カイ、ドウガン、ライガ、アケビ、カジの超必殺技](web/assets/moves.gif)

- 勝ち抜き戦（ARCADE）と、1試合だけの対戦（FREE MATCH。CPU戦、CPU同士の観戦、2人対戦）
- 難易度4段階、ボタンの割り当て、ハイスコアの保存
- 全員分の技表（題名の MOVES）

## 登場人物

<table>
  <tr>
    <td align="center" valign="top" width="16%"><img src="web/assets/kai.png" width="96" alt=""><br><b>KAI</b><br><sub>波止場の風</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/dogan.png" width="96" alt=""><br><b>DOGAN</b><br><sub>石を砕く男</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/misaki.png" width="96" alt=""><br><b>MISAKI</b><br><sub>港の火花</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/akebi.png" width="96" alt=""><br><b>AKEBI</b><br><sub>夕闇の炎</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/soma.png" width="96" alt=""><br><b>SOMA</b><br><sub>静かな水面の月</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/raiga.png" width="96" alt=""><br><b>RAIGA</b><br><sub>リングの雷</sub></td>
  </tr>
  <tr>
    <td align="center" valign="top" width="16%"><img src="web/assets/hanul.png" width="96" alt=""><br><b>HANUL</b><br><sub>高嶺の蹴り</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/jig.png" width="96" alt=""><br><b>JIG</b><br><sub>夜の街のビート</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/gensai.png" width="96" alt=""><br><b>GENSAI</b><br><sub>茶屋の主</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/kaji.png" width="96" alt=""><br><b>KAJI</b><br><sub>最後の渡し守</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/baldur.png" width="96" alt=""><br><b>BALDUR</b><br><sub>凍てつく城の主</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/mikado.png" width="96" alt=""><br><b>MIKADO</b><br><sub>港の支配者</sub></td>
  </tr>
</table>

## 遊び方

`WILD WHARF Fists At Dawn.sfc` を、SNES のエミュレーターで開きます。

- 動作を確認したのは **Snes9x**（libretro 版）だけです。実機と、ほかのエミュレーターでは、まだ試していません。
- ROM は 8MB の ExLoROM です。この形式に対応していないエミュレーターやカートリッジでは動きません。
- ハイスコアと設定は、電池で残す領域（SRAM、2KB）に保存します。

### 操作

最初の割り当てです。対戦中のボタンは OPTION で変えられます。

| 入力 | 動き |
|---|---|
| ← → / ↓ / ↑ | 歩く / しゃがむ / 跳ぶ |
| B / A | 弱パンチ / 強パンチ |
| Y / X | 弱キック / 強キック |
| L（または Y+B） | もう1本のラインへ移る |
| R（または X+A） | 相手をもう1本のラインへ飛ばす |
| 相手と反対の方向 | ガード（↙ でしゃがみガード） |
| 近くで ← か → + 強パンチ | 投げ |
| ← ← | 後ろへ跳びのく |
| ガードの姿勢から → + 弱パンチ | 避け攻撃 |
| START | 決定、一時停止 |

方向は、右を向いているときのものです。相手とラインが違うときは、どの攻撃ボタンも、相手のラインへ跳び込む攻撃になります。

**必殺技**のコマンドは、題名の **MOVES** で見られます（← → でページを替えます）。**超必殺技**は、体力が3分の1以下になり、体力の棒が点滅している間だけ出せます。

## ビルドのしかた

ビルドには `gcc`、`make`、Python 3 が必要です。

1. [PVSnesLib 4.8.0 の Linux 版](https://github.com/alekmaul/pvsneslib/releases/tag/4.8.0) を `tools/pvsneslib-4.8.0/` に展開します。
2. プロジェクトのフォルダで、次を実行します。

   ```bash
   export PVSNESLIB_HOME=$PWD/tools/pvsneslib-4.8.0/pvsneslib
   make -C game
   ```

3. `game/WILD WHARF Fists At Dawn.sfc` ができます。同じ場所の `link.sfc` は途中のファイルで、遊べません。

`game/exrom.py` が、PVSnesLib の音源プログラムの一部を書き換えます。ほかの版のライブラリでは、そのままでは動きません。

### 入っているもの

| 場所 | 内容 |
|---|---|
| `game/src/` | ゲームのコード（C言語）と、画面へ速く送るための `vidsend.asm` |
| `game/data/` | SNES 用に変換した絵と表 |
| `game/res/` | 曲と効果音（Impulse Tracker 形式）、声 |
| `game/data.asm`、`game/voxsend.asm` | ROM に置くデータの並びと、声の転送 |
| `game/exrom.py` | 8MB の ROM に仕上げる |
| `web/` | ブラウザで遊べるページ |
| `tests/` | 基本の自動テスト。ビルドの後、Snes9x の libretro コアを用意して `python3 tests/run.py --core snes9x_libretro.so` で実行 |

`game/data/`、`game/res/`、`game/src/gen_*` は変換済みのデータなので、直接編集しないでください。

## 制作について

コード、画像、音声の生成AIの技術検証を目的として制作しました。

- **コード、曲、文章**は、生成AIによる支援により開発・作成しました。
- キャラクター、背景、題字などの**絵**の多くは、画像生成AI（FLUX.3 Image Klein）で作りました。
- **キャラクターの声**は、音声合成AI（Irodori-TTS）で作ったものです。実在の人の声をまねたものではありません。
- このゲームは、80〜90年代を中心とした、過去のさまざまな対戦格闘ゲームから着想を得て作りました。登場人物や技にも、その影響があります。名前、絵、曲、声はこのゲームのために作ったもので、既存の作品やその権利者とは関係ありません。

## ライセンス

コード、絵、曲、声は、作者が権利を持つ範囲で [MIT License](LICENSE) として公開します。

- 絵は FLUX.3 Image Klein、声は Irodori-TTS で作りました。作者が生成物を使える範囲は、それぞれのモデルの条件に従います。また、国によっては、生成した素材が著作権で保護されないことがあります。絵を商用に使うときや、ほかのモデルの学習に使うときは、モデルの条件をご自身で確かめてください。
- ROM にはライブラリのコードが入っています。ROM を再配布するときは、[THIRD_PARTY.md](THIRD_PARTY.md) を一緒に付けてください。

Super Nintendo Entertainment System とスーパーファミコンは、任天堂の商標です。このゲームは任天堂の公認や協力を受けたものではありません。
