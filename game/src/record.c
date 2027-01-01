// エンディングの対戦の間、相手ごとの勝敗（ラウンドの数）を、戦った順に1人ずつ流す
// 文字は BG3 の帯だけを HDMA で横へずらし、右の端に入る列だけを書く。顔は 32x32 のスプライトで、ガードの火花の絵の場所と、3番の色を借りる
#include "game.h"

#define STEP 320       // 次の人までの幅（ドット）。前の顔が消えてから、次の顔が入る
#define SPEED 5        // 1フレームに動く長さ
#define FACE_X 56
#define FACE_Y 44
#define TEXT_COL 12    // 名前と勝敗の始まる列
#define ROW 6          // 名前の行。勝敗は2行下
#define BAND 40        // ずらす帯の最初の走査線と、高さ
#define BAND_H 40
#define REST 40        // 暗くなり始める前に残す長さ
void vidSpr(s16 x, s16 y, u8 tile, u8 attr, u8 big);
extern u8 vidTitle;
extern char sel_til[], sel_pal[], fx_til[];

u8 recWin[CHARS], recLose[CHARS]; // 相手ごとの、取ったラウンドと落としたラウンド（99まで）
u8 recOn;              // 流している
u8 recN, recK;         // 相手の人数、止める人の番号
u8 recFace, recNew;    // 顔を出す人の番号、絵を送る（1）
u8 recDma;             // $420C に書く値。コマの転送が HDMA を止めるので、vidSync() が毎回入れ直す
u8 recItem, recLoc, recCol; // 右の端の列にいる人の番号、その人の中での列、画面の左の端の列
u16 recS, recGoal;     // ずらした長さ、止める所。n 人目は STEP * (n + 1) で止まる
s16 recX;              // 顔の横の位置
u16 recTime, recLen;   // 次へ進む時刻、1人の長さ
char recText[2][20];   // 右の端にいる人の、名前と勝敗
u8 recTab[10];         // HDMA の表

void recReset(void)
{
    u8 i;
    for (i = 0; i < CHARS; i++) { recWin[i] = 0; recLose[i] = 0; }
}

void recRound(void) // ラウンドが決まった。勝ち抜き戦だけ数える
{
    u8 c = fgtChar[1];
    if (scoOn == 0) return;
    if (mchWinner == 0 && recWin[c] < 99) recWin[c]++;
    if (mchWinner == 1 && recLose[c] < 99) recLose[c]++;
}

u8 recNum(u8 p, u8 v, const char *s) // 数と、WIN か LOSS
{
    if (v >= 10) { recText[1][p] = '0' + v / 10; p++; }
    recText[1][p] = '0' + v % 10; p++;
    p++;
    while (*s) { recText[1][p] = *s; p++; s++; }
    return p + 1;
}

void recLine(u8 n) // n 人目の文字を用意する
{
    u8 i, c;
    const char *s;
    for (i = 0; i < 20; i++) { recText[0][i] = 0; recText[1][i] = 0; }
    if (n >= recN) return;
    c = scrOrder[n];
    s = chrName(c);
    for (i = 0; s[i]; i++) recText[0][i] = s[i];
    i = recNum(0, recWin[c], recWin[c] == 1 ? "WIN" : "WINS");
    recNum(i, recLose[c], recLose[c] == 1 ? "LOSS" : "LOSSES");
}

void recStart(void) // 画面を消している間に呼ぶ
{
    recOn = 1; vidTitle = 2; recN = scrFoes; recK = 0; recFace = 0; recNew = 1;
    recX = FACE_X + 210;
    recS = STEP - 210; recGoal = STEP; recLen = 0;
    recCol = recS >> 3; recItem = 0; recLoc = recCol + 31 - (STEP >> 3);
    recLine(0);
    recTab[0] = BAND; recTab[1] = 0; recTab[2] = 0;
    recTab[3] = BAND_H; recTab[4] = recS; recTab[5] = recS >> 8;
    recTab[6] = 1; recTab[7] = 0; recTab[8] = 0; recTab[9] = 0;
    *(vuint8 *)0x4360 = 2; *(vuint8 *)0x4361 = 0x11;             // $2111 に2回ずつ書く
    *(vuint8 *)0x4362 = (u16)recTab; *(vuint8 *)0x4363 = (u16)recTab >> 8; *(vuint8 *)0x4364 = 0x7E;
    recDma = 0x40; *(vuint8 *)0x420C = 0x40;
    *(vuint8 *)0x2125 = 2; *(vuint8 *)0x2126 = 248; *(vuint8 *)0x2127 = 255; *(vuint8 *)0x212E = 4; // 右の端の1列は隠す（左へ出かかった文字が、反対の端に出ないように）
}

void recStop(void) // 画面を消している間に呼ぶ。借りた物を戻す
{
    u8 r;
    if (recOn == 0) return;
    recOn = 0; vidTitle = 0;
    recDma = 0; *(vuint8 *)0x420C = 0; *(vuint8 *)0x212E = 0; *(vuint8 *)0x2125 = 0;
    *(vuint8 *)0x2111 = 0; *(vuint8 *)0x2111 = 0;
    for (r = 0; r < 4; r++) dmaCopyVram((u8 *)fx_til + ((T_BLOCK - T_SHADOW) << 5) + ((u16)r << 9), (T_BLOCK << 4) + ((u16)r << 8), 128);
}

void recSend(void) // 顔の絵と色を送る。VBlank の中の、コマを送らないフレームだけ（必殺技の出始めは、転送の時間に余裕がない）
{
    u8 r, c;
    u8 *p;
    if (recNew == 0 || recFace >= recN) return;
    recNew = 0;
    c = scrOrder[recFace];
    p = (u8 *)sel_til + (34 << 5) + ((u16)c << 9);
    for (r = 0; r < 4; r++) { dmaCopyVram(p, (T_BLOCK << 4) + ((u16)r << 8), 128); p += 128; }
    c = c == CHARS - 1 ? 5 : c >> 1;
    dmaCopyCGram((u8 *)sel_pal + ((u16)c << 5), 176, 32);
}

void recDraw(void)
{
    if (recFace < recN && recNew == 0) vidSpr(recX, FACE_Y, T_BLOCK, 0x36, 1); // 優先順3、色3
}

void recUpdate(u16 t, u16 last) // t = 曲の始まりから、last = 暗くなり始める時刻
{
    u8 c;
    recTab[4] = recS; recTab[5] = recS >> 8;    // いま出ているスプライトと同じ位置。帯まで描かれる前に書く
    if (t >= last) return;
    if (recLen == 0) { recLen = (last - REST - STEP / SPEED - t) / recN; recTime = t + recLen; }
    if (recK < recN && t >= recTime) { recK++; recTime += recLen; recGoal += STEP; }
    if (recS == recGoal) return;
    recS += SPEED; recX -= SPEED;
    if (recX < -32) { recFace++; recNew = recFace < recN; recX += STEP; } // 前の顔が左へ出た
    c = recS >> 3;
    if (c == recCol) return;
    recCol = c;
    recLoc++;
    if (recLoc == STEP >> 3) { recLoc = 0; recItem++; recLine(recItem); }
    t = 0; c = (c + 31) & 31;
    if (recLoc >= TEXT_COL && recLoc < TEXT_COL + 20) t = recText[0][recLoc - TEXT_COL];
    hudCell(c, ROW, t ? (t - 32) | 0x2800 : 0);
    t = 0;
    if (recLoc >= TEXT_COL && recLoc < TEXT_COL + 20) t = recText[1][recLoc - TEXT_COL];
    hudCell(c, ROW + 2, t ? (t - 32) | 0x2C00 : 0);
}
