.include "hdr.asm"
.accu 16
.index 16
.16bit

; void vidSendPose(void)
; キャラクターの1コマ（2560バイト）をVRAMへ送る。WaitForVBlank() の直後に呼ぶ。
; ROMには、上下の空白の段を省いた絵がある。省いた段は、同じ番地の0をくり返し送って埋める。前のコマでも空白だった段は、何も送らない
; 入力: vidPose = 全体で通しのコマ番号、vidDest = VRAMのワードアドレス（$0000 か $0080）
; 出力: vidLine = 終わったときの走査線（225〜261 なら VBlank の中）
; 幅: 入口も出口も A16 XY16。DMAはチャンネル1（ライブラリは0と7を使う）
.section ".vidsend" superfree
vidSendPose:
  php
  phb
  rep #$30
  pea $0000
  plb
  plb                   ; DB = 0。以下、レジスタは絶対アドレスで書く。A16 のまま、隣のレジスタもまとめて書く（あとで必ず書き直すもの）
  lda.l vidDest
  tay
  lda.l vidPose
  asl a
  tax
  phx
  lda.w #$0080
  sta.w $2115
  lda.l poseRows,x      ; 下位 = 上の空白の段の数、上位 = 下の空白の段の数
  bne vsGaps
  tya                   ; 空白がないコマ（大きい人など）は、10段をそのまま送る
  asl a
  xba
  asl a
  tax
  lda.w #0
  sta.l vidGap,x
  plx
  lda.w #$1801
  sta.w $4310
  lda.l poseAddr,x
  sta.w $4312
  lda.l poseBank,x
  sta.w $4314
  lda.w #10
  jsr vsRows
  plb
  plp
  jsl vidReadLine
  rtl
vsGaps:
  pha
  tya                   ; 0 = 1P、$80 = 2P → 0、2
  asl a
  xba
  asl a
  pha
  tax
  lda.l vidGap,x        ; いまVRAMにあるコマの、空白の段の数。そこはもう0なので、送らない
  pha
  ; スタック: 1 = 前の上の空白、2 = 前の下の空白、3 = 1Pか2Pか、5 = 上の空白、6 = 下の空白、7 = コマ
  sep #$20
  .accu 8
  lda 5,s
  cmp 1,s
  bcs +
  sta 1,s               ; 1 = 送らずに飛ばす段の数（小さい方）
+:
  sec
  sbc 1,s
  sta 4,s               ; 残り = 0で埋める段の数
  rep #$20
  .accu 16
  lda 1,s
  and.w #$00FF
  xba
  sta.l vidRest
  tya
  clc
  adc.l vidRest
  tay
  lda 4,s
  and.w #$00FF
  beq +
  jsr vsBlank
+:
  lda 7,s
  tax
  lda.w #$1801          ; $2118、$2119 へ、2バイトずつ
  sta.w $4310
  lda.l poseAddr,x
  sta.w $4312           ; 続きの番地はDMAが進めるので、最初の1回だけ書く
  lda.l poseBank,x      ; 下位 = バンク、上位 = 絵のある段の数
  sta.w $4314
  xba
  and.w #$00FF
  beq +
  jsr vsRows
+:
  lda 2,s
  and.w #$00FF
  sta.l vidRest
  lda 6,s
  and.w #$00FF
  sec
  sbc.l vidRest
  beq +
  bcc +
  jsr vsBlank
+:
  lda 3,s
  and.w #$0002
  tax
  lda 5,s
  sta.l vidGap,x
  pla
  pla
  pla
  plx
  plb
  plp
  jsl vidReadLine
  rtl

; A16 = 段の数（1から）。Y = VRAMの番地（進む）。X は壊れる
vsBlank:
  tax
  lda.w #$1809          ; 番地を進めずに、2バイトずつ
  sta.w $4310
  lda.w #vsZero
  sta.w $4312
  lda.w #:vsZero
  sta.w $4314
  txa
vsRows:                 ; 段の数だけ、下の同じ手順の列へ途中から入る
  asl a
  tax
  lda.l vsEntry,x
  pha
  ldx.w #256            ; 8タイル = 1段
  clc
  rts
.repeat 10 index N
vsRow{N}:
  sty.w $2116
  stx.w $4315
  lda.w #$0002          ; 上位は $420C（HDMA）。使っていないので0
  sta.w $420B
  tya
  adc.w #$0100          ; 次の段（16タイル先）。あふれないので、キャリーは0のまま
  tay
.endr
  rts
vsEntry: .dw 0, vsRow9-1, vsRow8-1, vsRow7-1, vsRow6-1, vsRow5-1, vsRow4-1, vsRow3-1, vsRow2-1, vsRow1-1, vsRow0-1
vsZero: .db 0, 0

; void vidSendCells(void)
; 予約された hudAddr[]、hudVal[] を、最大24マスまでVRAMへ書く。WaitForVBlank() の直後に呼ぶ。
; hudOut から hudIn の手前まで（128個の輪）。幅: 入口も出口も A16 XY16
vidSendCells:
  php
  rep #$30
  sep #$20
  .accu 8
  lda.b #$80
  sta.l $002115
  rep #$20
  .accu 16
  ldy.w #24
-:
  lda.l hudOut
  cmp.l hudIn
  beq +
  asl a
  tax
  lda.l hudAddr,x
  sta.l $002116
  lda.l hudVal,x
  sta.l $002118
  lda.l hudOut
  inc a
  and.w #127
  sta.l hudOut
  dey
  bne -
+:
  plp
  rtl

; void vidReadLine(void)   vidLine = 今の走査線
vidReadLine:
  php
  sep #$20
  .accu 8
  lda.l $00213F         ; 上位、下位の順番を初期化
  lda.l $002137         ; 今の位置を記録
  lda.l $00213D
  sta.l vidLine
  lda.l $00213D
  and.b #$01
  sta.l vidLine+1
  plp
  .accu 16
  rtl
.ends

; void vidBlocks(void)
; 大きい人の1コマを、16x16のスプライトで並べる。表は data/body.blk
; 入力: blkIdx = 表の番号（1から）、blkX、blkY = 体の中心と足の裏の画面座標、blkTile = 左上のタイル（0 か 8）、blkAttr = 属性（$40 なら左右反転）
; 変更: vidPos、vidHi、oamMemory。幅: 入口も出口も A16 XY16
.section ".vidblocks" superfree
vidBlocks:
  php
  phb
  sep #$20
  .accu 8
  lda.b #$7E
  pha
  plb                   ; DB = $7E。変数と oamMemory は、どれもここにある
  rep #$30
  .accu 16
  .index 16
  lda.w blkIdx
  dec a
  asl a
  tax
  lda.l bodyBlk,x
  tax
  lda.l bodyBlk,x
  and.w #$00FF
  sta.w blkN
  inx
  stz.w blkK
vbLoop:
  ldy.w vidPos
  cpy.w #512
  bcc +
  jmp vbEnd
+:
  lda.l bodyBlk,x       ; 横: 8ビットの符号付きを広げる
  and.w #$00FF
  eor.w #$0080
  sec
  sbc.w #$0080
  bit.w blkFlip
  bpl +
  eor.w #$FFFF          ; 反転: -横 - 16
  sec
  sbc.w #15
+:
  clc
  adc.w blkX
  sta.w blkPx
  clc
  adc.w #15
  cmp.w #271            ; -15〜255 だけ描く
  bcs vbSkip
  lda.l bodyBlk+1,x
  and.w #$00FF
  eor.w #$0080
  sec
  sbc.w #$0080
  clc
  adc.w blkY
  sta.w blkPy
  clc
  adc.w #15
  cmp.w #239            ; -15〜223
  bcs vbSkip
  sep #$20
  .accu 8
  lda.w blkPx
  sta.w oamMemory,y
  lda.w blkPy
  sta.w oamMemory+1,y
  lda.w blkTile
  sta.w oamMemory+2,y
  lda.w blkAttr
  sta.w oamMemory+3,y
  rep #$20
  .accu 16
  tya                   ; 上位の表の、何番目の2ビットか
  lsr a
  lsr a
  and.w #$0003
  tay
  sep #$20
  .accu 8
  lda.w blkPx+1
  bpl +
  lda.w vidHi
  ora.w blkBit,y
  sta.w vidHi
+:
  cpy.w #3
  bne +
  rep #$20
  .accu 16
  lda.w vidPos
  lsr a
  lsr a
  lsr a
  lsr a
  tay
  sep #$20
  .accu 8
  lda.w vidHi
  sta.w oamMemory+512,y
  stz.w vidHi
+:
  rep #$20
  .accu 16
  lda.w vidPos
  clc
  adc.w #4
  sta.w vidPos
vbSkip:
  .accu 16
  inx
  inx
  inc.w blkK
  lda.w blkK
  and.w #3
  beq +
  lda.w #2
  bra ++
+:
  lda.w #26             ; 4つごとに、2段下の左端へ（2 + 24）
++:
  sep #$20
  .accu 8
  clc
  adc.w blkTile
  sta.w blkTile
  rep #$20
  .accu 16
  lda.w blkK
  cmp.w blkN
  bcs vbEnd
  jmp vbLoop
vbEnd:
  plb
  plp
  rtl
.ends
