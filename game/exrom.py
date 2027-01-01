#!/usr/bin/env python3
"""リンカーが作った4MBのROMの前に、キャラクターの絵の4MBを付けて、8MB（ExLoROM）にする。Makefile が呼ぶ。

ファイルの前半4MB = CPUのバンク $80〜$FF（data/front<N>.bin を $80+N に置く）、後半4MB = $00〜$7D（リンカーの出力そのまま）。
前半の各バンクの末尾2KBには、data/parts.bin を2KBずつ置く。
ヘッダーとベクター（$7FB0〜$7FFF）は、前半と後半の両方に置く。片方だけだと起動しない。
"""
import os, shutil, sys
MB4, BANK = 4 << 20, 0x8000
name, out = sys.argv[1] + ".sfc", sys.argv[2]; rear = bytearray(open(name, "rb").read())   # リンカーの出力、できあがりの名前（.sfc と .sym を付ける）
if len(rear) != MB4: sys.exit(f"{name}: 4MBではない（{len(rear)}バイト）")
front, n = bytearray(MB4), 0
while os.path.exists(f"data/front{n}.bin"):
    d = open(f"data/front{n}.bin", "rb").read()
    if len(d) > 0x7FB0: sys.exit(f"data/front{n}.bin が大きすぎる")
    front[n * BANK:n * BANK + len(d)] = d; n += 1
p = open("data/parts.bin", "rb").read()                                # ステージのマップなど。絵の後ろの2KBの空き（$F800〜）に、2KBずつ。先頭のバンクはヘッダーがあるので使わない
if len(p) > 127 * 2048: sys.exit("data/parts.bin が大きすぎる")
for k in range(0, len(p), 2048):
    o = (k // 2048 + 1) * BANK + 0x7800
    if any(front[o:o + 2048]): sys.exit("絵のバンクの末尾が空いていない")
    front[o:o + len(p[k:k + 2048])] = p[k:k + 2048]
v = open("res/vox_front.bin", "rb").read()                              # 声の切れ端。最後のバンクの末尾から、逆の順に
for k in range(0, len(v), 2048):
    o = (127 - k // 2048) * BANK + 0x7800
    if any(front[o:o + 2048]): sys.exit("声の切れ端を置く、前半のバンクの末尾が空いていない")
    front[o:o + 2048] = v[k:k + 2048]
if not 0 < n <= 128: sys.exit(f"data/front*.bin が{n}個")
if any(rear[0x7E * BANK:]): sys.exit("バンク 7E、7F にデータがある（本体のメモリと重なる）")
# 音源のプログラム（ライブラリの sm_spc）の、送りながら鳴らす処理を、受け取り場所を使い回す形に直す（src/snd.c の voxUpdate()）。長さは変えない
for old, new in (("8f01cb3ffa186f", "faf5cb3ffa186f"),                 # 合図の値（1 = 鳴らし始め、$FF = 先頭に戻るだけ、$40 = おしまい）を覚える
                 ("7800cbf0033f3518", "6ecb033f351802c3"),              # 1のときだけ鳴らし始める。効果音は、声と別のチャンネルに出す
                 ("8f00cb1880c28f01c3", "8fffcb1880c28f01c3"),         # 鳴らし始めたら、最上位のビットを立てておく
                 ("e4f6280f1c1c1cc4c9487fc4c8", "e4f6280fe87f00c4c90000c4c8"),  # 左右とも、音量を最大に（向きは使わない）
                 ("8f7cf2e4f3c4f344c224c2c4c26f", "e3cb0a8f7cf2e4f3c4f34ec2006f"),    # その間は、1周するたびに「鳴り終わった」と扱わない
                 ("8f64f2fa05f38f4cf28f40f31840c28f60f2", "8f14f2fa05f38f4cf28f02f31802c28f10f2")):   # 効果音の2つ目の出口を、曲の7番目でなく2番目（打楽器だけ）にする。旋律が欠けると、音が外れて聞こえる
    old, new = bytes.fromhex(old), bytes.fromhex(new)
    if rear.count(old) != 1: sys.exit("音源のプログラムの、直す場所が見つからない")
    at = rear.index(old); rear[at:at + len(old)] = new
rear[0x7FC0:0x7FD5] = rear[0x7FC0:0x7FD5].replace(b"\0", b" ")           # ゲームの題名（Makefile の ROMTITLE）。21文字に足りない分は空白で埋める
rear[0x7FD5] = 0x20                                                    # LoROM。ExLoROM に決まった値はなく、後半にあるヘッダーで見分けられる。0x32 だと圧縮チップ付きと判定され、bsnes で起動しない
rear[0x7FDC:0x7FE0] = b"\xff\xff\0\0"
front[0x7FB0:0x8000] = rear[0x7FB0:0x8000]
s = (sum(front) + sum(rear)) & 0xFFFF; c = s ^ 0xFFFF
# 前半と後半の両方に合計を書くので、2つ目の分（$FF+$FF = $1FE）も、書く前と後で合計は変わらない
for part in (front, rear): part[0x7FDC:0x7FE0] = bytes((c & 255, c >> 8, s & 255, s >> 8))
tmp = out + ".tmp"
with open(tmp, "wb") as f: f.write(front); f.write(rear)
os.replace(tmp, out + ".sfc"); shutil.copyfile(sys.argv[1] + ".sym", out + ".sym")
print(f"{out}.sfc: 8MB（前半 {n}/128 バンク）")
