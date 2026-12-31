; 声のデータを音源へ送る。ライブラリの spcProcessStream と同じやりとり。合図と数を、こちらで決める
.include "hdr.asm"
.section ".voxsend" superfree
.accu 16
.index 16
.16bit
; void voxSend(void): voxBank:voxSrc から voxN ブロック（9バイトずつ、1〜27）。voxFlag は 0、1（鳴らし始め）、$FF（受け取り場所の先頭に戻る）、$40（おしまい）
voxSend:
    php
    phb
    rep #$30
    phx
    phy
    lda.l voxSrc
    sta.b tcc__r0
    sep #$20
    lda.l voxBank
    sta.b tcc__r0h
    lda #0
    pha
    plb
    lda.w spc_pr
    ora #128
    sta.w $2140
    ldx #$FFFF
-   bit.w $2140             ; 音源の返事を待つ
    bmi +
    dex
    bne -
    brl _end
+   lda.l voxFlag
    sta.w $2141
    lda #$F8                ; 音量15、中央
    sta.w $2142
    lda.l voxPitch
    sta.w $2143
    lda.l voxN
    sta.w $2140
    sta.b tcc__r1           ; 送る3バイト組の数 = ブロック数 x 3
    asl a
    clc
    adc.b tcc__r1
    sta.b tcc__r1
    lda.l voxN
    sta.b tcc__r1h          ; やりとりの番号
    ldy #0
_next:
    ldx #$4000
    lda.b tcc__r1h
-   cmp.w $2140
    beq +
    dex
    bne -
    bra _end
+   inc a
    sta.b tcc__r1h
    rep #$20
    lda.b [tcc__r0], y
    sta.w $2142
    iny
    iny
    sep #$20
    lda.b [tcc__r0], y
    sta.w $2141
    iny
    lda.b tcc__r1h
    sta.w $2140
    dec.b tcc__r1
    bne _next
    ldx #$4000
-   cmp.w $2140
    beq _end
    dex
    bne -
_end:
    rep #$20                ; ライブラリの分の値を戻す
    lda.w spc_pr+2
    sta.w $2142
    sep #$20
    lda.w spc_pr+1
    sta.w $2141
    lda.w spc_pr
    sta.w $2140
    rep #$30
    ply
    plx
    plb
    plp
    rtl
.ends
