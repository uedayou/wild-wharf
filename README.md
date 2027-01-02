# WILD WHARF: FISTS AT DAWN

[![WILD WHARF: FISTS AT DAWN. The title logo over a harbor at dusk, with the twelve fighters below](web/assets/og.jpg)](https://uedayou.github.io/wild-wharf/)

[![Build and test](../../actions/workflows/test.yml/badge.svg)](../../actions/workflows/test.yml)

English | [日本語](README.ja.md)

A two-lane versus fighting game for the Super Nintendo / Super Famicom. Twelve fighters, plus one hidden character, meet on the waterfront of a harbor town. It is written in C with [PVSnesLib](https://github.com/alekmaul/pvsneslib).

**[Play it in your browser](https://uedayou.github.io/wild-wharf/)** | [Watch the gameplay video](https://youtu.be/qXk0cN0V_D4) (YouTube)

![Super moves by Kai, Dogan, Raiga, Akebi, and Kaji](web/assets/moves.gif)

- ARCADE mode, and FREE MATCH for single matches: 1P vs CPU, CPU vs CPU, or 1P vs 2P
- Four difficulty levels, button mapping, and saved high scores
- An in-game move list for every fighter (MOVES on the title screen)

## Fighters

<table>
  <tr>
    <td align="center" valign="top" width="16%"><img src="web/assets/kai.png" width="96" alt=""><br><b>KAI</b><br><sub>Wind of the docks</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/dogan.png" width="96" alt=""><br><b>DOGAN</b><br><sub>Breaker of stone</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/misaki.png" width="96" alt=""><br><b>MISAKI</b><br><sub>Spark of the harbor</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/akebi.png" width="96" alt=""><br><b>AKEBI</b><br><sub>Flame in the dusk</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/soma.png" width="96" alt=""><br><b>SOMA</b><br><sub>Moon on still water</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/raiga.png" width="96" alt=""><br><b>RAIGA</b><br><sub>Thunder of the ring</sub></td>
  </tr>
  <tr>
    <td align="center" valign="top" width="16%"><img src="web/assets/hanul.png" width="96" alt=""><br><b>HANUL</b><br><sub>Kick of the high peak</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/jig.png" width="96" alt=""><br><b>JIG</b><br><sub>Beat of the night street</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/gensai.png" width="96" alt=""><br><b>GENSAI</b><br><sub>Master of the tea house</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/kaji.png" width="96" alt=""><br><b>KAJI</b><br><sub>Keeper of the last ferry</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/baldur.png" width="96" alt=""><br><b>BALDUR</b><br><sub>Lord of the frozen castle</sub></td>
    <td align="center" valign="top" width="16%"><img src="web/assets/mikado.png" width="96" alt=""><br><b>MIKADO</b><br><sub>Master of the harbor</sub></td>
  </tr>
</table>

## How to play

Open `WILD WHARF Fists At Dawn.sfc` in a SNES emulator.

- The game has only been tested on **Snes9x** (the libretro core). It has not been tried on real hardware or on other emulators.
- The ROM is an 8 MB ExLoROM image. It will not run on emulators or cartridges that do not support that format.
- High scores and settings are stored in battery-backed SRAM (2 KB).

### Controls

These are the defaults. You can remap the buttons used in matches from the OPTION screen.

| Input | Action |
|---|---|
| ← → / ↓ / ↑ | Walk / crouch / jump |
| B / A | Light punch / heavy punch |
| Y / X | Light kick / heavy kick |
| L (or Y+B) | Move to the other lane |
| R (or X+A) | Knock the opponent into the other lane |
| Hold away from the opponent | Guard (hold ↙ to guard low) |
| Near the opponent, ← or → + heavy punch | Throw |
| ← ← | Back step |
| From a guard stance, → + light punch | Dodge attack |
| START | Confirm, pause |

Directions assume your fighter is facing right. When the two fighters are in different lanes, every attack button becomes a leaping attack into the opponent's lane.

**Special moves** are listed under **MOVES** on the title screen; press ← → to change pages. **Super moves** are only available when your health is down to one third or less and your health bar is flashing.

## Building

Building requires `gcc`, `make`, and Python 3.

1. Extract the [Linux release of PVSnesLib 4.8.0](https://github.com/alekmaul/pvsneslib/releases/tag/4.8.0) into `tools/pvsneslib-4.8.0/`.
2. From the project folder, run:

   ```bash
   export PVSNESLIB_HOME=$PWD/tools/pvsneslib-4.8.0/pvsneslib
   make -C game
   ```

3. The result is `game/WILD WHARF Fists At Dawn.sfc`. The `link.sfc` file next to it is an intermediate file and is not playable.

`game/exrom.py` patches part of the PVSnesLib sound driver, so other versions of the library will not work as is.

### What is in this repository

| Path | Contents |
|---|---|
| `game/src/` | The game code in C, plus `vidsend.asm` for fast video transfers |
| `game/data/` | Graphics and tables, already converted for the SNES |
| `game/res/` | Music, sound effects (Impulse Tracker modules), and voices |
| `game/data.asm`, `game/voxsend.asm` | ROM data layout and voice streaming |
| `game/exrom.py` | Assembles the final 8 MB ROM |
| `web/` | A web page that runs the game in the browser |
| `tests/` | Basic automated tests. After building, run `python3 tests/run.py --core snes9x_libretro.so` with a Snes9x libretro core |

The files in `game/data/`, `game/res/`, and `game/src/gen_*` are converted data and are not meant to be edited by hand. Code comments are in Japanese.

## How it was made

This is a technology evaluation project: it was made to explore what generative AI can do for code, images, and audio.

- The **code, music, and text** were developed and written with the assistance of generative AI.
- Most of the **art**, including the fighters, backgrounds, and title logo, was generated with an image model (FLUX.3 Image Klein).
- The **character voices** are synthetic, made with a text-to-speech model (Irodori-TTS). They are not imitations of real people.
- This game is inspired by many fighting games of the past, especially those of the 1980s and 1990s, and the fighters and their moves show that influence. The names, art, music, and voices were made for this game, which is not affiliated with any existing series or its owners.

## License

The code, art, music, and voices in this repository are released under the [MIT License](LICENSE), to the extent that the author holds rights in them.

- The art was generated with FLUX.3 Image Klein and the voices with Irodori-TTS. The terms of those models still apply to how the author may use their output, and in some countries generated material may not be protected by copyright. Check the model terms yourself before reusing the images commercially or as training data for other models.
- The ROM contains third-party library code. If you redistribute the ROM, include [THIRD_PARTY.md](THIRD_PARTY.md) with it.

Super Nintendo Entertainment System and Super Famicom are trademarks of Nintendo. This project is not endorsed by or affiliated with Nintendo.
