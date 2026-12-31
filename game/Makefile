ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "PVSNESLIB_HOME がありません。README を見て設定してください")
endif

# できあがりのファイル名（.sfc と .sym）。ビルドの道具は名前の空白を扱えないので、途中は link.sfc で作り、exrom.py がこの名前で書き出す
ROMFILE := WILD WHARF Fists At Dawn
export ROMNAME  := link
export ROMTITLE := WILD WHARF
# リンカーが作るのは後半の4MB。前半の4MB（キャラクターの絵）は exrom.py が付けて、8MB（ExLoROM）にする
export ROMBANKS := 128
export ROMSIZE  := 0D

# 音。効果音のITを先頭に、題名、1人ずつの曲（game.h の C_… の順）を続ける。
AUDIOFILES := res/sfx.it res/title.it res/bgm_kai.it res/bgm_dogan.it res/bgm_misaki.it res/bgm_akebi.it res/bgm_soma.it res/bgm_raiga.it res/bgm_hanul.it res/bgm_jig.it res/bgm_gensai.it res/bgm_yamato.it res/bgm_kaji.it res/bgm_baldur.it res/bgm_mikado.it res/ending.it
export SOUNDBANK := res/soundbank

# 電池で残す保存の領域（2KB。得点と設定。src/score.c）
export CARTRIDGETYPE := 02
export SRAMSIZE := 01
include ${PVSNESLIB_HOME}/devkitsnes/snes_rules

.PHONY: all clean
SMCONVFLAGS := -s -o $(SOUNDBANK) -V -b 30 -f
all: $(ROMNAME).sfc
	@python3 -B exrom.py $(ROMNAME) "$(ROMFILE)"
clean: cleanBuildRes cleanRom
	@rm -f "$(ROMFILE).sfc" "$(ROMFILE).sym"
data.obj: $(wildcard data/*) res/vox.inc res/vox.bin
$(patsubst %.c,%.obj,$(wildcard src/*.c)): $(wildcard src/*.h)
