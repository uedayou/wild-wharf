// 試合の流れ。ラウンドの始まり → 対戦 → 決着 →（次のラウンド）→ 結果
#include "game.h"

#define SECOND 61       // 1秒のフレーム数

u8 mchLimit;
u8 mchState, mchRound, mchWins[2], mchTime, mchPause;
u8 mchTimeDue;          // 残り時間の数字を、まだ書き換えていない
u8 mchSub, mchWinner;   // mchWinner: 0、1、2 = 引き分け
u16 mchWait;
s16 mchBar[2];          // 画面に出ている体力

void mchBars(void) // 相打ちでは2人とも減る。重いので1フレームに1人分
{
    u8 i;
    if (fgtSparkT == SPARK_TIME) return; // 当たったフレームは処理が重い（相打ちで処理落ちする）ので、体力の棒は次のフレームに書く
    for (i = 0; i < 2; i++)
        if (mchBar[i] != fgtHp[i]) { mchBar[i] = fgtHp[i]; hudBar(i, fgtHp[i]); return; }
}

void mchNewRound(void)
{
    fgtInit();
    mchRound++;
    mchState = M_INTRO; mchWait = 0; mchTime = mchLimit; mchSub = 0; mchPause = 0; mchTimeDue = 0; scoHp = MAXHP; datReset();
    mchBar[0] = MAXHP; mchBar[1] = MAXHP;
}

void mchIntroHud(void) // 表示の書き換えは重いので、1フレームに1つずつ
{
    switch (mchWait) {
    case 1: hudBar(0, MAXHP); break;
    case 2: hudBar(1, MAXHP); break;
    case 3: hudTime(mchTime); break;
    case 4: hudMarks(mchRound < 4); break;
    case 5:
        sndMusic(SONG_BATTLE);
        if (scrWatch && mchRound == 1) hudText(10, 26, "SELECT  QUIT", 0x2800);
        if (mchRound == 1) hudBig("ROUND 1");
        else if (mchRound == 2) hudBig("ROUND 2");
        else if (mchRound == 3) hudBig("ROUND 3");
        else hudBig("FINAL ROUND");
        break;
    case 6: scoHud(0); break;
    case 7: scoHud(1); break;
    case 60: hudBig("FIGHT!"); sndPlay(SFX_BELL); break;
    case 80: if (scrWatch && mchRound == 1) hudText(10, 26, "            ", 0); break;
    }
}

u8 mchHits[2], mchHitT[2]; // 表示している連続ヒット数（受けた側の番号）、消えるまで

void mchInit(void)
{
    mchHits[0] = 0; mchHits[1] = 0; mchHitT[0] = 0; mchHitT[1] = 0;
    mchWins[0] = 0; mchWins[1] = 0; mchRound = 0;
    mchNewRound();
}

void mchFinish(void) // 勝者を決める
{
    mchState = M_END; mchWait = 0;
    if (fgtDead[0] || fgtDead[1]) {
        mchWinner = fgtDead[0] ? (fgtDead[1] ? 2 : 1) : 0;
        hudBig("K.O.");
        sndPlay(SFX_KO);
    } else {
        mchWinner = fgtHp[0] > fgtHp[1] ? 0 : fgtHp[0] < fgtHp[1] ? 1 : 2;
        hudBig("TIME UP");
        sndPlay(SFX_BELL);
    }
    if (mchWinner < 2) mchWins[mchWinner]++;
    recRound();
}


void mchCombos(void) // 2回以上続けて当てたら、当てた側に「3 HITS」と出す
{
    u8 i, n, c, r = optData ? 7 : 5; // HIT DATA を出しているときは、1行空けてその下
    for (i = 0; i < 2; i++) {
        n = fgtCombo[i];
        c = i ? 2 : 22;
        if (n != mchHits[i]) {
            mchHits[i] = n;
            if (n >= 2) {
                hudGlyph(c, r, n >= 10 ? '0' + n / 10 : ' ', 0x2800);
                hudGlyph(c + 2, r, '0' + n % 10, 0x2800);
                if (mchHitT[i] == 0) hudText(c + 4, r + 1, "HITS", 0x2800);
                mchHitT[i] = 70;
                if (i && scoOn) scoPend += n;
                return; // 文字は1フレームに1人分
            }
        }
        if (mchHitT[i]) {
            mchHitT[i]--;
            if (mchHitT[i] == 0) { hudGlyph(c, r, ' ', 0); hudGlyph(c + 2, r, ' ', 0); hudText(c + 4, r + 1, "    ", 0); return; }
        }
    }
}

void mchUpdate(u16 pressed) // fgtIn[] を入れてから呼ぶ
{
    hudStep();
    if (mchPause == 0) { mchCombos(); if (scoOn) scoStep(); }
    switch (mchState) {
    case M_INTRO:
        fgtIn[0] = 0; fgtIn[1] = 0;
        fgtUpdate();
        mchWait++;
        mchIntroHud();
        if (mchWait == 90) { mchState = M_FIGHT; mchWait = 0; }
        break;
    case M_FIGHT:
        if (pressed & KEY_START) { mchPause ^= 1; sndPause(mchPause); hudBig(mchPause ? "PAUSE" : ""); }
        if (mchPause) break;
        if (mchWait < 20) { mchWait++; if (mchWait == 20) hudBig(""); }
        mchBars(); // 当たった次のフレーム（止まっていて軽い）に描く
        fgtUpdate();
        if (optData && scrState != S_DEMO && scrState != S_PLAY) datStep();
        if (fgtDead[0] || fgtDead[1]) { mchFinish(); break; }
        mchSub++;
        if (mchSub == SECOND) { // 表示が00の間も1秒続く
            mchSub = 0;
            if (mchTime == 0) { mchFinish(); break; }
            mchTime--;
            mchTimeDue = 1;
        }
        // 技が当たったフレームは処理が重いので、数字の書き換えを次に回す
        if (mchTimeDue && fgtSparkT != SPARK_TIME) { hudTime(mchTime); mchTimeDue = 0; }
        break;
    case M_END:
        fgtIn[0] = 0; fgtIn[1] = 0;
        fgtUpdate();
        mchBars(); // 最後の一撃で後回しにした分
        mchWait++;
        if (mchWait == 70) {
            if (mchWinner == 2) hudBig("DRAW");
            else { fgtWin[mchWinner] = 1; hudBig(chrWins(fgtChar[mchWinner])); }
        }
        if (scoOn) scoBonus(mchWait);
        if (mchWait == 72) hudMarks(mchRound < 4);
        if (mchWait == 180) {
            if (mchRound == 4 || (mchWinner < 2 && mchWins[mchWinner] == 2)) {
                mchState = M_RESULT;
                mchWait = 0;
                sndMusic(mchWinner == 0 || (mchWinner == 1 && (scrState == S_PRACTICE || scrWatch || scrDuel)) ? SONG_WIN : SONG_LOSE);
                if (scrWatch) hudBig(mchWinner == 2 ? "DRAW" : chrWins(fgtChar[mchWinner]));
                else if (scrDuel) { hudBig(mchWinner == 2 ? "DRAW" : mchWinner ? "2P WINS" : "1P WINS"); hudText(4, 25, "START AGAIN  SELECT TITLE", 0x2800); }
                else if (scrState == S_FIGHT) hudBig(mchWinner == 0 ? "YOU WIN" : scrFree ? "GAME OVER" : "YOU LOSE");
                else hudBig(mchWinner == 2 ? "GAME OVER" : chrWins(fgtChar[mchWinner]));
            } else mchNewRound();
        }
        break;
    case M_RESULT: // START で題名へ（練習モードは最初から）
        fgtIn[0] = 0; fgtIn[1] = 0;
        fgtUpdate();
        mchWait++;
        if (scrState == S_FIGHT && scrFree == 0) { // 勝ち抜き戦: 勝ち台詞か、コンティニューへ
            if (((pressed & KEY_START) && mchWait > 8) || mchWait == 200) { if (mchWinner == 0) scrWon(); else scrGo(S_CONT); }
        } else if (scrDuel && (pressed & KEY_START) && mchWait > 30) scrGo(S_SELECT); // もう一度、2人とも選び直す
        else if (scrDuel && (pressed & KEY_START)) break;
        else if (scrDuel && (pressed & KEY_SELECT)) scrGo(S_TITLE);
        else if (scrState == S_FIGHT) { if ((pressed & KEY_START) || mchWait == 900) scrGo(S_TITLE); }
        else if (pressed & KEY_START) mchInit();
        break;
    }
}
