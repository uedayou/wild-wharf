// OPTION の画面と、その設定（難易度、ボタンの割り当て、判定の箱、当たったときの数値）
#include "game.h"

#define O_HARD 0      // 行の番号。1〜6 はボタン
#define O_KEYS 7      // ボタンの行の終わり
#if HIT_ROWS
#define O_DATA 7
#define O_BOX 8
#define O_RESET 9
#define O_ROWS 10
#else
#define O_RESET 7
#define O_ROWS 8
#define O_DATA 8      // 出ない行
#define O_BOX 9
#endif
#define BUTTONS (KEY_Y | KEY_B | KEY_X | KEY_A | KEY_L | KEY_R)

const u16 optDo[6] = {KEY_Y, KEY_B, KEY_X, KEY_A, KEY_L, KEY_R}; // 技の側から見たボタン（弱P、弱K、強P、強K、ライン移動、ライン飛ばし）
const u8 optFirst[6] = {1, 0, 3, 2, 4, 5}; // 最初の割り当て。B、A がパンチ、Y、X がキック（optDo の添字）
const char optMark[] = "YBXALR";
const u8 optRow[10] = {6, 8, 10, 12, 14, 16, 18, HIT_ROWS ? 20 : 22, 22, 24};
u8 optHard;
u8 optPad[12];        // 技ごとの、割り当てたボタンの番号（optDo の添字）。前の6つが1P、後ろが2P
u8 optSame[2];        // 割り当てが optDo の並びのまま（置き換えなくてよい）
u8 optCur;
u8 optBox;            // 1 = 対戦を、判定の箱を出して始める
u8 optData;           // 1 = 当たったときの数値を出す

// 当たったときの数値。名前と連続ヒットの下に、威力、続けて当たった合計、有利フレーム（当てた側が先に動ける長さ）を出す
#define DAT_ROW 5     // 名前（3行目）の下を1行空ける（4行目では、名前の下の縁が隠れる）。出している間、連続ヒット数は2行下げて、間を空ける（match.c の mchCombos()）
u8 datOn;             // 測っている途中
u8 datTo;             // 受けた人
u8 datFree;           // もう動ける人（1 = 当てた側、2 = 受けた側）
u8 datDown;           // 倒れた
s8 datAdv;
u8 datDmg, datAll;
s16 datHp[2];
u8 datDraw;           // 書き残し（ビット0 = 威力、1 = 合計、2 = 有利、3 = 前の有利を消す）

void datReset(void) // ラウンドの始まり
{
    datOn = 0; datDraw = 0; datDmg = 0; datAll = 0; datAdv = 0; datDown = 0; datFree = 0; datTo = 0; datHp[0] = MAXHP; datHp[1] = MAXHP;
}

void datTwo(u8 c, u8 v)
{
    hudCell(c, DAT_ROW, (v >= 10 ? v / 10 + 16 : 0) | 0x2C00); hudCell(c + 1, DAT_ROW, (v % 10 + 16) | 0x2C00);
}

void datStep(void) // 対戦中、毎フレーム
{
    u8 i, k;
    k = 0;
    for (i = 0; i < 2; i++) { // 当たったか、ガードしたか
        if (fgtHp[i] < datHp[i] || (fgtSparkT == SPARK_TIME && fgtSparkBlock && fgtAct[i] == A_BLOCK)) {
            if (datOn == 0 || datTo != i) datAll = 0;
            datDmg = datHp[i] - fgtHp[i]; datAll += datDmg;
            datOn = 1; datTo = i; datFree = 0; datAdv = 0; datDown = 0; datDraw = 11; k = 1;
        }
        datHp[i] = fgtHp[i];
    }
    if (k) return; // 当たったフレームは処理が重いので、書くのは次から
    if (datOn) {
        if (fgtAct[datTo ^ 1] <= A_CROUCH) datFree |= 1;
        if (fgtAct[datTo] <= A_CROUCH) datFree |= 2;
        if (fgtAct[datTo] == A_DOWN || fgtAct[datTo] == A_THROWN) datDown = 1;
        if (datFree == 1 && datAdv < 99) datAdv++;
        if (datFree == 2 && datAdv > -99) datAdv--;
        if (datFree == 3) { datOn = 0; datDraw |= 4; }
    }
    if (datDraw & 1) { datDraw ^= 1; hudText(2, DAT_ROW, "DAMAGE", 0x2800); datTwo(9, datDmg); }
    else if (datDraw & 2) { datDraw ^= 2; hudText(13, DAT_ROW, "TOTAL", 0x2800); datTwo(19, datAll); }
    else if (datDraw & 8) { datDraw ^= 8; hudText(23, DAT_ROW, "       ", 0x2800); } // 前の有利を消す
    else if (datDraw & 4) {
        datDraw ^= 4;
        if (datDown) hudText(23, DAT_ROW, "DOWN   ", 0x2800);
        else {
            hudText(23, DAT_ROW, "ADV ", 0x2800);
            datTwo(28, datAdv < 0 ? -datAdv : datAdv);
            hudCell(27, DAT_ROW, (datAdv < 0 && datAdv > -10 ? 0 : datAdv < 0 ? '-' - 32 : 0) | 0x2C00);
            if (datAdv < 0 && datAdv > -10) hudCell(28, DAT_ROW, ('-' - 32) | 0x2C00); // 1けたなら、すぐ左に付ける
        }
    }
}

void optFresh(u8 *p) // 1人分のボタンを、最初の割り当てにする
{
    u8 i;
    for (i = 0; i < 6; i++) p[i] = optFirst[i];
}

void optInit(void) // 最初の設定
{
    optHard = 1; optSame[0] = 0; optSame[1] = 0; optCur = 0; optBox = 0; optData = 0; datOn = 0; datDraw = 0;
    optFresh(optPad); optFresh(optPad + 6);
}

void optCheck(void) // 置き換えが要るかを調べる。おかしな値は最初に戻す
{
    u8 i, k;
    optSame[0] = 1; optSame[1] = 1;
    for (i = 0; i < 12; i++) {
        k = i < 6 ? i : i - 6;
        if (optPad[i] > 5) optPad[i] = optFirst[k];
        if (optPad[i] != k) optSame[i >= 6] = 0;
    }
}

void optSet(u8 *p, u8 old) // 保存した設定を読む。old = Y、X がパンチだったころの記録
{
    u8 i;
    if (optHard > 3) optHard = 1;
    for (i = 0; i < 12; i++) optPad[i] = p[i];
    optCheck();
    if (old == 0) return;
    if (optSame[0]) optFresh(optPad); // 変えていなかった人だけ、新しい配置にする
    if (optSame[1]) optFresh(optPad + 6);
    optCheck();
}

u16 optKeys(u8 who, u16 b)
{
    u8 i, *p = optPad;
    u16 r;
    if (optSame[who] || (b & BUTTONS) == 0) return b;
    r = b & ~BUTTONS;
    if (who) p += 6;
    for (i = 0; i < 6; i++) if (b & optDo[p[i]]) r |= optDo[i];
    return r;
}

const char *optName(u8 n)
{
    switch (n) {
    case O_HARD: return "DIFFICULTY";
    case 1: return "LIGHT PUNCH";
    case 2: return "LIGHT KICK";
    case 3: return "HEAVY PUNCH";
    case 4: return "HEAVY KICK";
    case 5: return "LINE MOVE";
    case 6: return "LINE BLAST";
    case O_DATA: return "HIT DATA";
    case O_BOX: return "HIT BOXES";
    }
    return "RESET TO DEFAULT";
}

void optShow(u8 n) // 1行を書く。選んでいる行は黄色
{
    u16 a = n == optCur ? 0x2C00 : 0x2800;
    u8 r = optRow[n];
    hudText(4, r, n == optCur ? ">" : " ", a);
    hudText(6, r, optName(n), a);
    if (n == O_HARD) hudText(21, r, optHard == 0 ? "EASY  " : optHard == 1 ? "NORMAL" : optHard == 2 ? "ARCADE" : "EXPERT", a);
    else if (n == O_DATA) hudText(21, r, optData ? "ON " : "OFF", a);
    else if (n == O_BOX) hudText(21, r, optBox ? "ON " : "OFF", a);
    else if (n < O_KEYS) { hudText(19, r, "1P   2P", a); hudCell(22, r, (optMark[optPad[n - 1]] - 32) | a); hudCell(27, r, (optMark[optPad[n + 5]] - 32) | a); }
}

void optHelp(void) // 下の1行の説明
{
    hudText(3, 26, optCur && optCur < O_KEYS ? "PRESS A BUTTON   START EXIT" : optCur == O_RESET ? "A RESET          START EXIT" : "< > CHANGE       START EXIT", 0x2800);
}

void optGo(void)
{
    u8 i;
    optCur = 0;
    scrBig(2, "OPTION");
    for (i = 0; i < O_ROWS; i++) optShow(i);
    optHelp();
}

void optUpdate(u16 down)
{
    u8 i, k, old = optCur, *p = optPad;
    u16 two = padsDown(1); // 2Pは、自分のボタンを割り当てるだけ
    if (down & KEY_START) { sndPlay(SFX_DECIDE); scoStore(); scrGo(S_TITLE); return; }
    if (down & (KEY_UP | KEY_DOWN)) {
        if (down & KEY_UP) optCur = optCur ? optCur - 1 : O_ROWS - 1; else optCur = optCur == O_ROWS - 1 ? 0 : optCur + 1;
        sndPlay(SFX_CURSOR);
        optShow(old); optShow(optCur); optHelp();
        return;
    }
    if (optCur && optCur < O_KEYS) { // 押したボタンを割り当てる。使っていた技とは入れ替える
        if ((down & BUTTONS) == 0) { down = two; p += 6; }
        for (k = 0; k < 6; k++) if (down & optDo[k]) break;
        if (k == 6) return;
        for (i = 0; p[i] != k; i++);
        p[i] = p[optCur - 1]; p[optCur - 1] = k;
        optCheck();
        optShow(i + 1);
    } else if (optCur == O_RESET) {
        if ((down & (KEY_Y | KEY_B | KEY_X | KEY_A)) == 0) return;
        optInit();
        optCur = O_RESET;
        for (i = 0; i < O_RESET; i++) optShow(i);
    } else {
        if ((down & (KEY_LEFT | KEY_RIGHT | KEY_Y | KEY_B | KEY_X | KEY_A)) == 0) return;
        if (optCur == O_BOX) optBox ^= 1;
        else if (optCur == O_DATA) optData ^= 1;
        else if (down & KEY_LEFT) { if (optHard == 0) return; optHard--; }
        else { if (optHard == 3) { if (down & KEY_RIGHT) return; optHard = 0; } else optHard++; }
    }
    sndPlay(SFX_DECIDE);
    optShow(optCur);
}
