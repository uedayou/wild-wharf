// 得点、ハイスコア、名前の入力。記録と OPTION の設定は、電池で残す（SRAM）
// 得点は100点が1。けたを1つずつ持ち、1フレームに1回だけ足すので、割り算をしない
// 下の2けたは得点では動かないので、コンティニューした回数を出す
#include "game.h"

#define RANKS 5
#define DIGITS 6
#define SV_NAME 4      // 保存する並び: 印4、名前3x5、得点6x5（下のけたから）、使った人5、難易度、ボタン12（1P、2P）、コンティニューの回数5、確かめる値2
#define SV_DIG 19
#define SV_WHO 49
#define SV_HARD 54
#define SV_PAD 55
#define SV_CONT 67
#define SV_SUM 72
#define SV_SIZE 74
#define SV_OLD 67      // 前の版（印の最後が 2 か 3）の、確かめる値の場所
#define NAME_WAIT 1800 // 名前の入力で、何もしなければ決まる
#define RANK_TIME 360  // 一覧を出す長さ
#define RANK_FADE 80   // 試合の後の一覧は、終わりに曲を消してから次へ進む

const u8 scoFirst[SV_HARD] = {'W', 'W', '0', '4', 'M', 'K', 'D', 'B', 'L', 'D', 'K', 'A', 'J', 'K', 'A', 'I', 'D', 'G', 'N',
    0, 0, 0, 3, 0, 0,  0, 0, 0, 2, 0, 0,  0, 0, 0, 1, 0, 0,  0, 0, 5, 0, 0, 0,  0, 1, 0, 0, 0, 0,
    C_MIKADO, C_BALDUR, C_KAJI, C_KAI, C_DOGAN}; // 最初の記録
u8 scoSave[SV_SIZE];
u8 scoDig[DIGITS];     // 下のけたから
u8 scoCont;            // コンティニューした回数（99まで）
u16 scoPend;           // まだ足していない分
s16 scoHp;             // 前に見た相手の体力
u8 scoOn;              // 得点を数える試合
u8 scoPos, scoCur;     // 入る順位（RANKS = 入らない）、入力中の文字
u8 scoNext;            // 一覧の後の場面
u8 scoOut;             // 曲を消している残り

void scoSum(u8 n, u8 *a, u8 *b) // 先頭から n バイトの、確かめる値
{
    u8 i, s = 0x5A, x = 0;
    for (i = 0; i < n; i++) { s += scoSave[i]; x ^= scoSave[i] + i; }
    *a = s; *b = x;
}

void scoStore(void) // 書き込む。画面の動きが止まっていてよい所で呼ぶ
{
    u8 i;
    scoSave[SV_HARD] = optHard;
    for (i = 0; i < 12; i++) scoSave[SV_PAD + i] = optPad[i];
    scoSum(SV_SUM, &scoSave[SV_SUM], &scoSave[SV_SUM + 1]);
    consoleCopySram(scoSave, SV_SIZE);
}

void scoLoad(void) // 起動のとき。壊れていれば、最初の記録に戻す
{
    u8 i, a, b, n, ok = 1;
    scoOn = 0; scoCont = 0; scoPend = 0; scoHp = MAXHP; scoPos = RANKS; scoCur = 0; scoNext = S_TITLE; scoOut = 0;
    for (i = 0; i < DIGITS; i++) scoDig[i] = 0;
    consoleLoadSram(scoSave, SV_SIZE);
    n = scoSave[SV_NAME - 1] == '4' ? SV_SUM : SV_OLD;
    scoSum(n, &a, &b);
    if (a != scoSave[n] || b != scoSave[n + 1]) ok = 0;
    for (i = 0; i < SV_NAME - 1; i++) if (scoSave[i] != scoFirst[i]) ok = 0;
    i = scoSave[SV_NAME - 1];
    if (i < '2' || i > '4') ok = 0;
    if (ok == 0 || i != '4') for (n = 0; n < RANKS; n++) scoSave[SV_CONT + n] = 0; // 前の版の記録には、回数がない
    if (ok) { optHard = scoSave[SV_HARD]; optSet(&scoSave[SV_PAD], i == '2'); scoSave[SV_NAME - 1] = '4'; return; }
    for (i = 0; i < SV_HARD; i++) scoSave[i] = scoFirst[i];
}

void scoReset(void)
{
    u8 i;
    for (i = 0; i < DIGITS; i++) scoDig[i] = 0;
    scoPend = 0;
}

void scoPut(u8 c, u8 r, const u8 *d, u8 n, u16 a) // 8けたで書く。n = コンティニューした回数
{
    u8 i;
    for (i = 0; i < DIGITS; i++) hudCell(c + 5 - i, r, (d[i] + 16) | a);
    hudCell(c + 6, r, (n / 10 + 16) | a); hudCell(c + 7, r, (n % 10 + 16) | a);
}

void scoHud(u8 hi) // 対戦の画面の上。重いので2回に分けて呼ぶ
{
    if (scoOn == 0) return;
    if (hi) { hudText(19, 1, "HI", 0x2C00); scoPut(22, 1, &scoSave[SV_DIG], scoSave[SV_CONT], 0x2C00); }
    else scoPut(3, 1, scoDig, scoCont, 0x2800);
}

void scoStep(void) // 毎フレーム1回
{
    u8 i;
    if (scoOn == 0 || fgtSparkT == SPARK_TIME) return; // 当たったフレームは処理が重い
    if (fgtHp[1] < scoHp) scoPend += scoHp - fgtHp[1];
    scoHp = fgtHp[1];
    if (scoPend == 0) return;
    if (scoPend >= 100) { i = 2; scoPend -= 100; }
    else if (scoPend >= 10) { i = 1; scoPend -= 10; }
    else { i = 0; scoPend--; }
    for (; i < DIGITS; i++) {
        if (scoDig[i] < 9) { scoDig[i]++; hudCell(8 - i, 1, (scoDig[i] + 16) | 0x2800); return; }
        scoDig[i] = 0; hudCell(8 - i, 1, 16 | 0x2800);
    }
}

void scoTwo(u8 c, u8 r, u8 v) // 2けたの数と「00」。右寄せで、頭の0は書かない
{
    if (v >= 10) hudCell(c, r, (v / 10 + 16) | 0x2C00);
    if (v) hudCell(c + 1, r, (v % 10 + 16) | 0x2C00);
    hudText(c + 2, r, v ? "00" : " 0", 0x2C00);
}

void scoBonus(u8 t) // 自分がラウンドに勝った後。t は決着からのフレーム
{
    if (scoOn == 0 || mchWinner) return;
    if (t == 80) { hudText(9, 13, "TIME BONUS", 0x2800); scoTwo(20, 13, mchTime); scoPend += mchTime; }
    if (t == 95) { hudText(9, 15, "LIFE BONUS", 0x2800); scoTwo(20, 15, fgtHp[0]); scoPend += fgtHp[0]; }
    if (t == 110 && fgtHp[0] == MAXHP) { // 無傷。ボスは2万点、最後のボスは3万点、隠しボスは4万点
        u8 c = fgtChar[1], n = c == C_YAMATO ? 4 : c == C_MIKADO ? 3 : c == C_KAJI || c == C_BALDUR ? 2 : 1;
        hudText(9, 17, "PERFECT   10000", 0x2C00); hudCell(19, 17, (n + 16) | 0x2C00);
        for (; n; n--) scoPend += 100;
    }
    if (t == 174) hudText(9, 13, "               ", 0);
    if (t == 175) hudText(9, 15, "               ", 0);
    if (t == 176) hudText(9, 17, "               ", 0);
}

void scoFlush(void) // 残りを全部足す。試合が終わったとき
{
    u8 i;
    while (scoPend) {
        if (scoPend >= 100) { i = 2; scoPend -= 100; } else if (scoPend >= 10) { i = 1; scoPend -= 10; } else { i = 0; scoPend--; }
        for (; i < DIGITS; i++) { if (scoDig[i] < 9) { scoDig[i]++; break; } scoDig[i] = 0; }
    }
}

void scoEnd(u8 next) // 勝ち抜き戦が終わった。5位までに入れば名前の入力へ
{
    u8 n, *p;
    s8 i;
    scoFlush();
    scoNext = next; scoPos = RANKS;
    if (mainCheat == 0) for (n = 0; n < RANKS && scoPos == RANKS; n++) {
        p = &scoSave[SV_DIG + n * DIGITS];
        for (i = DIGITS - 1; i >= 0 && scoDig[i] == p[i]; i--);
        if (i >= 0 && scoDig[i] > p[i]) scoPos = n;
    }
    if (scoPos == RANKS) { scrGo(next); return; }
    for (n = RANKS - 1; n > scoPos; n--) { // 下へずらす
        for (i = 0; i < 3; i++) scoSave[SV_NAME + n * 3 + i] = scoSave[SV_NAME + n * 3 + i - 3];
        for (i = 0; i < DIGITS; i++) scoSave[SV_DIG + n * DIGITS + i] = scoSave[SV_DIG + n * DIGITS + i - DIGITS];
        scoSave[SV_WHO + n] = scoSave[SV_WHO + n - 1];
        scoSave[SV_CONT + n] = scoSave[SV_CONT + n - 1];
    }
    for (i = 0; i < 3; i++) scoSave[SV_NAME + n * 3 + i] = 'A';
    for (i = 0; i < DIGITS; i++) scoSave[SV_DIG + n * DIGITS + i] = scoDig[i];
    scoSave[SV_WHO + n] = fgtChar[0];
    scoSave[SV_CONT + n] = scoCont;
    scoCur = 0;
    scrGo(S_NAME);
}

void scoName(void) // 3文字。選んでいる文字は炎の色
{
    u8 i;
    for (i = 0; i < 3; i++) hudGlyph(11 + i * 4, 13, scoSave[SV_NAME + scoPos * 3 + i], i == scoCur ? 0x2C00 : 0x2800);
}

void scoGoName(void)
{
    scrBig(2, "HIGH SCORE");
    scoPut(12, 8, scoDig, scoCont, 0x2C00);
    hudText(10, 10, "RANK", 0x2800); hudCell(15, 10, (scoPos + 17) | 0x2800);
    scoName();
    hudText(4, 21, "UP DOWN  LETTER", 0x2800);
    hudText(4, 23, "A NEXT  B BACK  START END", 0x2800);
}

void scoUpName(u16 down, u16 t)
{
    u8 *p = &scoSave[SV_NAME + scoPos * 3 + scoCur];
    if (t < 10) return;
    if ((down & KEY_START) || t == NAME_WAIT || ((down & KEY_A) && scoCur == 2)) { sndPlay(SFX_DECIDE); scoStore(); scrGo(S_RANK); return; }
    if (down & (KEY_UP | KEY_DOWN)) { // A〜Z、点、空白
        if (down & KEY_UP) *p = *p == 'Z' ? '.' : *p == '.' ? ' ' : *p == ' ' ? 'A' : *p + 1;
        else *p = *p == 'A' ? ' ' : *p == ' ' ? '.' : *p == '.' ? 'Z' : *p - 1;
    } else if (down & (KEY_A | KEY_RIGHT)) { if (scoCur == 2) return; scoCur++; }
    else if (down & (KEY_B | KEY_LEFT)) { if (scoCur == 0) return; scoCur--; }
    else return;
    sndPlay(SFX_CURSOR);
    scoName();
}

void scoGoRank(void) // 一覧。今回入った行は黄色
{
    u8 n, i, r = 8;
    u16 a;
    scrBig(2, "HIGH SCORES");
    for (n = 0; n < RANKS; n++) {
        a = n == scoPos ? 0x2C00 : 0x2800;
        hudCell(4, r, (n + 17) | a);
        for (i = 0; i < 3; i++) hudCell(7 + i, r, (scoSave[SV_NAME + n * 3 + i] - 32) | a);
        scoPut(12, r, &scoSave[SV_DIG + n * DIGITS], scoSave[SV_CONT + n], a);
        hudText(22, r, chrName(scoSave[SV_WHO + n]), a);
        r += 3;
    }
}

void scoUpRank(u16 down, u16 t)
{
    if (scoPos < RANKS) { // 試合の後。曲が消えてから進み、次の場面の曲は最初から鳴る
        if (scoOut) { scoOut--; if (scoOut == 0) { scoPos = RANKS; scrGo(scoNext); } }
        else if (t >= RANK_TIME - RANK_FADE || (down && t > 10)) { scoOut = RANK_FADE; sndFade(); }
        return;
    }
    if (t == RANK_TIME || (down && t > 10)) {
        scrGo(down && sndFaded ? S_TITLE : scoNext); // 曲が消えている = プレイデモの後
    }
}
