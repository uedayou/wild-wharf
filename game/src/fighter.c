// キャラクターの動き。ボタンの値 fgtIn だけを見て動かす
#include "game.h"

#define DOWN_FALL 24    // ダウン: 飛んでいる間、起き上がりにかかる長さ、全体
#define DOWN_RISE 16
#define DOWN_END 62     // 足払いの有利 +35 に合わせた長さ
#define BLAST_END 106   // ライン飛ばしの有利 +84 に合わせた長さ
#define SWAY 24
#define ROLL 29
#define CHG_TIME 50     // 灯り玉を大きくするまで、ボタンを押し続ける長さ
#define MSB_TOP 92      // 夜渡りで壁に張り付く高さ。飛び道具は、大山気弾（78）まで足の下を通る
#define BACK_SAFE 20    // バックステップ: 動いて無敵の間、全体。残りは必殺技でキャンセルできる
#define BACK_END 23
#define GUARD_KEEP 9    // 避け攻撃: ガードの姿勢をやめてから8フレームまで出せる
#define LANE_UP 5       // ライン攻撃は、ここから打撃が当たらない
#define LANE_LAND_L 31  // 着地。残り4フレームは無防備
#define LANE_LAND_H 52
#define BLAST_BACK 3
#define THROW_OUT 12    // 投げ: 手を離すまで、投げた方が動けるまで、投げられた方が起きるまで（有利 +79）
#define THROW_END 24
#define THROW_DOWN 92
#define BALL_TIME 26     // 弱の灯り玉が飛ぶ長さ
#define EASE 4          // 立つ、しゃがむの間に見せる、中腰のコマの長さ
#define WALL_TIME 36    // 大砂嵐の壁が消えるまで
#define MULTI 10        // 続けて当たる技が次に当たるまで
#define CANCEL_WIN 10   // 通常技が当たってから、必殺技でキャンセルできるフレーム数（ヒットストップを除く）
#define BUFFER 4        // 早めに押したボタンを覚えておくフレーム数
#define MASH_BUFFER 12  // 連打の技だけは、弱パンチが当たって延びた分も待つ
#define ALL_ATK (KEY_Y | KEY_B | KEY_X | KEY_A | KEY_L | KEY_R)
#define LIGHTS (KEY_Y | KEY_B)
#define HEAVIES (KEY_X | KEY_A)
// fgtTakeButton() の値。0〜3 は弱P、弱K、強P、強K
enum { B_NONE = 4, B_LINE, B_LIGHTS, B_BLAST };
s16 fgtStartHp;
u8 fgtCmd[2];           // 覚えているボタンで出る必殺技
u8 fgtHits[2], fgtNext[2]; // 残りの当たる回数、次に当たるフレーム
u8 fgtTwo[2], fgtLate[2]; // 2段の蹴り: 2段目が当たり始めるフレーム（0なら1段の技）、2段目に入った
u8 fgtNoThrow[2];       // 投げられない残り
u8 fgtGuardT[2];        // 避け攻撃を出せる残り
u8 prjOn[2], prjLine[2], prjLeft[2], prjAtk[2];
s16 prjX[2], prjH[2];
u8 fgtKick[2];
const u8 kickPow[3] = {33, 53, 73}; // 両足落とし: 12秒、20秒、40秒
u8 fgtChg[2], msbStep[2]; // 灯り玉を溜めた長さ、夜渡りの段階（0 跳ぶ、1 張り付く、2 滑空、3 降りた）
s16 msbX[2];             // 夜渡りの、前のフレームの位置。滑空の速さ
u8 prjT[2];             // 弱の灯り玉が消えるまで。0は画面の端まで
u8 fgtEase[2];          // 中腰のコマを見せる残り（しゃがんだ量。0 = 立っている、EASE = しゃがんでいる）
u8 fgtSky[2];            // 蒼天百蹴の締めの天馬蹴り。続きの技なので、威力を下げない
u8 fgtStep[2];           // 歩きから止まるときの、足をそろえる残り
u8 fgtWinT[2];          // 勝ってからの長さ

s16 fgtX[2], fgtH[2], fgtHp[2];
u8 fgtChar[2], fgtLeft[2], fgtAct[2], fgtT[2], fgtPose[2], fgtAtk[2], fgtDead[2], fgtWin[2];
u8 fgtLine[2];
s16 fgtDepth[2];
u8 fgtDz[2], fgtDzOn[2], fgtDzT[2]; // 気絶: たまった点、決まった印、時間（点が消えるまで。気絶したら、その長さ）
u8 fgtDzUp[2];          // 気絶した分だけ増えた、点の上限
u8 fgtMash[2];          // このフレームに、方向かボタンを新しく押した
u8 fgtUp[2];            // 飛ばされる勢い。立っていれば4、空中なら3
u8 fgtScale[2];         // 連続技の威力の段階（受けている側）。0 = 100%、1 = 87.5%、2 = 75%
u8 prjSoft[2];          // キャンセルで撃った飛び道具（威力が下がる）
u8 fgtCombo[2];         // 続けて当てられた回数
u16 fgtIn[2];
u8 fgtStop, fgtFront, fgtSparkT, fgtSparkBlock;
s16 fgtSparkX, fgtSparkY;
u8 fgtMid[2];               // 当たり判定の中央の高さ。火花を出す所

s16 fgtDrift[2];        // ジャンプや吹き飛びの横の速さ
u8 fgtAnim[2];
u8 fgtDone[2];          // この技はもう当たった
u8 fgtAt[2];            // 技の経過フレーム（空中技はジャンプの経過と別に数える）
u8 fgtLow[2];           // しゃがんでいる
u8 fgtHitOn[2], fgtHitOff[2], fgtEnd[2]; // 今の技の、当たり始め、当たり終わり、全体
u8 fgtDownEnd[2];
u8 fgtStun[2];          // のけぞり、ガードの長さ
u8 fgtPushT[2];         // 押し戻される残り
s16 fgtPush[2];         // 押し戻される速さ（向き付き）
u16 fgtOld[2], fgtBuf[2], fgtEarly[2]; // fgtEarly = 1フレーム前に押したボタン
u8 fgtBufT[2];
u8 fgtOver; // 渡り鳥で真上にいる。この間は、1歩動いて左右が入れ替わっても、向きを変えない（コマンドの途中で前と後ろが裏返らないように）
#define OVER (16 << 4)

const u8 fgtStandPose[4] = {P_STAND0, P_STAND1, P_STAND2, P_STAND1};
const u8 fgtRollPose[4] = {P_ROLL0, P_ROLL1, P_ROLL2, P_ROLL3};
const u8 akeFlip[16] = {P_JUMP0, P_UPPER, P_UPPER, P_UPPER, P_JUMP1, P_JUMP1, P_JUMP1, P_SP1, P_SP1, P_SP1, P_JUMP2, P_JUMP2, P_JUMP2, P_JUMP2, P_JUMP2, P_JUMP2}; // アケビの宙返り。2フレームごと。後ろへ跳ぶときは逆に回す
const u8 akeFlipBack[16] = {P_JUMP2, P_SP1, P_SP1, P_SP1, P_JUMP1, P_JUMP1, P_JUMP1, P_UPPER, P_UPPER, P_UPPER, P_JUMP0, P_JUMP0, P_JUMP0, P_JUMP2, P_JUMP2, P_JUMP2};
const u8 akeBack[11] = {P_BACKSTEP, P_BACKSTEP, P_BACKSTEP, P_RISE, P_RISE, P_RISE, P_RISE1, P_RISE1, P_RISE1, P_CROUCH, P_CROUCH}; // 後ろ跳び: 手をついて、後ろへ回る。2フレームごと
const u8 fgtCrawlPose[4] = {P_CWALK0, P_CWALK1, P_CWALK2, P_CWALK3};
const u8 fgtFlurry[8] = {P_SLK0, P_SLK, P_SHK2, P_SHK1, P_X1, P_X0, P_CHK0, P_CHK}; // 大潮乱舞の連打。蹴りが中心
const u8 fgtJabs[4] = {P_X0, P_X2, P_X3, P_X1}; // 百雷拳の連打。残像の付いた専用のコマを2フレームごとに替える
const u8 fgtKicks[4] = {P_SLK0, P_SLK, P_SHK2, P_SHK1}; // 連ね波の2回目と3回目

const u8 jigSlide[4] = {P_RUSH0, P_RUSH, P_RUSH0, P_RUSH1}; // ジグが下がるとき

void fgtInit(void) // ラウンドの始め
{
    u8 i;
    for (i = 0; i < 2; i++) {
        fgtH[i] = 0; fgtAct[i] = A_FREE; fgtT[i] = 0; fgtPose[i] = P_STAND0;
        fgtIn[i] = 0; fgtDrift[i] = 0; fgtAnim[i] = 0; fgtHp[i] = fgtStartHp;
        fgtAtk[i] = ATK_NONE; fgtDone[i] = 0; fgtAt[i] = 0; fgtLow[i] = 0; fgtStun[i] = 0;
        fgtPushT[i] = 0; fgtPush[i] = 0; fgtOld[i] = 0xFFFF; fgtBuf[i] = 0; fgtBufT[i] = 0;
        fgtDead[i] = 0; fgtWin[i] = 0; fgtCombo[i] = 0; fgtScale[i] = 0;
        fgtDz[i] = 0; fgtDzOn[i] = 0; fgtDzT[i] = 0; fgtDzUp[i] = 0; fgtMash[i] = 0; fgtUp[i] = 0;
        fgtLine[i] = 0; fgtDepth[i] = 0; fgtHitOn[i] = 0; fgtHitOff[i] = 0; fgtEnd[i] = 0; fgtDownEnd[i] = DOWN_END;
        fgtCmd[i] = ATK_NONE; fgtHits[i] = 0; fgtSky[i] = 0; fgtNext[i] = 0; fgtNoThrow[i] = 0; fgtGuardT[i] = 0;
        prjH[i] = 0; fgtChg[i] = 0; prjOn[i] = 0; prjLine[i] = 0; prjLeft[i] = 0; prjAtk[i] = 0; prjX[i] = 0; prjT[i] = 0; fgtEase[i] = 0; fgtWinT[i] = 0;
        cmdForget(i); cmdKick[i] = 0; cmdLift[i] = 0; fgtKick[i] = 0; fgtEarly[i] = 0;
    }
    fgtX[0] = 200 << 4; fgtX[1] = 312 << 4;
    fgtLeft[0] = 0; fgtLeft[1] = 1; fgtOver = 0;
    fgtMid[0] = 0; fgtMid[1] = 0;
    fgtStop = 0; fgtFront = 0; fgtSparkT = 0; fgtSparkBlock = 0; fgtSparkX = 0; fgtSparkY = 0;
}

u8 fgtTakeButton(u8 i) // 覚えているボタンを、技の種類にする
{
    u16 b = fgtBuf[i], held = fgtIn[i];
    if (fgtBufT[i] == 0) return B_NONE;
    fgtBufT[i] = 0;
    if (b & KEY_L) return B_LINE;
    if ((b & LIGHTS) && (held & LIGHTS) == LIGHTS) return B_LIGHTS;
    if ((b & KEY_R) || ((b & HEAVIES) && (held & HEAVIES) == HEAVIES)) return B_BLAST;
    if (b & KEY_Y) return 0;
    if (b & KEY_B) return 1;
    if (b & KEY_X) return 2;
    return 3;
}

void fgtFree(u8 i);
void fgtTurn(u8 i);

const u8 fgtCutHp[4] = {40, 54, 60, 80}; // 残り体力ごとの威力（80 = 100%）: 0〜11、12〜23、24〜48、49〜

u8 fgtDamage(u8 o, u8 n, u8 scale) // 補正をかけた威力（端数は切り捨て）
{
    u8 h = fgtHp[o] > 48 ? 3 : fgtHp[o] > 23 ? 2 : fgtHp[o] > 11 ? 1 : 0;
    u16 v = fgtCutHp[h];
    if (h == 3 && mchWins[o ^ 1] && mchRound < 4) v = 60; // 1本取った側は、体力の前半だけ75%
    v *= n;
    v *= 8 - scale;
    v /= 640;
    return v ? v : 1;
}

void fgtHurtBy(u8 o, u8 n) // 体力を減らす。0のときに減らされたら負け
{
    if (n == 0) return;
    if (fgtHp[o] == 0) { fgtDead[o] = 1; sndVoice(fgtChar[o], VO_KO); }
    else { fgtHp[o] -= n; if (fgtHp[o] < 0) fgtHp[o] = 0; }
}

void fgtHeight(u8 i)
{
    u8 c = fgtChar[i], t = fgtT[i];
    if (c == C_KAI) fgtH[i] = chrArcKai[t];
    else if (c == C_DOGAN) fgtH[i] = chrArcDogan[t];
    else if (c == C_SOMA || c == C_KAJI) fgtH[i] = chrArcSoma[t];
    else if (c == C_RAIGA) fgtH[i] = chrArcRaiga[t];
    else if (c == C_HANUL) fgtH[i] = chrArcHanul[t];
    else if (c == C_JIG) fgtH[i] = chrArcJig[t];
    else if (c == C_GENSAI) fgtH[i] = chrArcGensai[t];
    else if (c == C_YAMATO) fgtH[i] = chrArcYamato[t];
    else if (c == C_BALDUR) fgtH[i] = chrArcBaldur[t];
    else if (c == C_MIKADO) fgtH[i] = chrArcMikado[t];
    else fgtH[i] = c == C_MISAKI ? chrArcMisaki[t] : chrArcAkebi[t];
    fgtX[i] += fgtDrift[i];
    fgtPose[i] = t < 12 ? P_JUMP0 : t + 15 < chrAir[c] ? P_JUMP1 : P_JUMP2; // 伸び上がる、膝を抱える、足を伸ばす
    if (c == C_HANUL && fgtDrift[i] && t >= 10 && t < 29) { // 前後のジャンプは、宙返り
        t = fgtLeft[i] == (fgtDrift[i] < 0) ? t - 10 : 28 - t;
        fgtPose[i] = t < 6 ? P_X0 : t < 12 ? P_X1 : P_UPPER;
    }
    if (c == C_AKEBI && t >= 8 && t < 40) { // 垂直も前後も、宙返り
        t = (t - 8) >> 1;
        fgtPose[i] = (fgtDrift[i] && fgtLeft[i] == (fgtDrift[i] > 0)) ? akeFlipBack[t] : akeFlip[t];
    }
}

u8 fgtApart(void) // 見た目の奥行きが離れていれば1。相手が半分まで来たら、同じラインの扱いになる
{
    s16 d = fgtDepth[0] - fgtDepth[1];
    return d >= DEPTH / 2 || d <= -(DEPTH / 2);
}

void fgtBegin(u8 i, u8 k) // 技 k を始める
{
    u16 n = atkBase[fgtChar[i]] + k;
    u8 s = atkStart[n];
    fgtAtk[i] = k; fgtAt[i] = 1; fgtDone[i] = 0; fgtFront = i; cmdFrom[i] = cmdClock;
    fgtEnd[i] = atkEnd[n];
    if (k == N_BLAST && fgtLine[i]) { u8 a = fgtChar[i] == C_JIG ? 1 : BLAST_BACK; s -= a; fgtEnd[i] -= a; }
    if (k == N_BLAST && fgtLine[i] && fgtChar[i] == C_GENSAI) { s = 16; fgtEnd[i] = 33; } // 奥からは、出が遅い
    if (k == N_BLAST && fgtLine[i] && fgtChar[i] == C_YAMATO) { s = 14; fgtEnd[i] = 36; }
    if (k == N_BLAST && fgtLine[i] && fgtChar[i] == C_KAJI) { s = 16; fgtEnd[i] = 35; }
    if (k == N_BLAST && fgtLine[i] && fgtChar[i] == C_BALDUR) { s = 13; fgtEnd[i] = 31; }
    if (k == N_BLAST && fgtLine[i] && fgtChar[i] == C_MIKADO) { s = 13; fgtEnd[i] = 44; }
    fgtHits[i] = atkHits[k]; fgtSky[i] = 0;
    if (IS_SPECIAL(k)) sndVoice(fgtChar[i], IS_SUPER(k) ? VO_SP : VO_ATK); else if (atkHeavy[k]) sndVoice(fgtChar[i], VO_ATK); // 掛け声と、超必殺技の名前
    if (IS_MULTI(k)) sndPlay(SFX_STORM);
    else if (!IS_SHOT(k) && k != N_GL && k != N_GH) sndPlay(atkHeavy[k] || IS_SPECIAL(k) ? SFX_SWING2 : SFX_SWING);
    fgtHitOn[i] = s;
    fgtHitOff[i] = s + atkActive[n];
    fgtTwo[i] = fgtLate[i] = 0;
    if (fgtChar[i] == C_HANUL) fgtTwo[i] = k == N_SHP ? s + 4 : k == N_SHK ? s + 18 : k == N_NHK ? s + 5 : 0;
    else if (fgtChar[i] == C_JIG) fgtTwo[i] = k == N_CHP ? s + 3 : k == N_NHP ? s + 19 : 0;
    else if (fgtChar[i] == C_KAJI) fgtTwo[i] = k == N_SHK ? s + 13 : 0;
    else if (fgtChar[i] == C_MIKADO) fgtTwo[i] = k == N_SHK ? s + 21 : 0;
}

void fgtBeginLane(u8 i, u8 k) // ライン攻撃。方向を押していなければ相手を狙う
{
    u16 b = fgtIn[i];
    u8 o = i ^ 1;
    s16 d;
    fgtBegin(i, N_LLP + k);
    fgtAct[i] = A_LANE; fgtLow[i] = 0; fgtPose[i] = P_CROUCH;
    if (b & KEY_LEFT) { fgtDrift[i] = -24; return; }
    if (b & KEY_RIGHT) { fgtDrift[i] = 24; return; }
    d = fgtX[o] - fgtX[i];           // 相手の24ドット手前に、当たり始めるまでに着く
    if (d > (24 << 4)) d -= 24 << 4;
    else if (d < -(24 << 4)) d += 24 << 4;
    else d = 0;
    d = d / (k >= 2 ? 40 : 20);
    if (d > 96) d = 96;
    if (d < -96) d = -96;
    fgtDrift[i] = d;
}

void fgtBeginCross(u8 i, u8 act) // ライン移動、転がり
{
    fgtAct[i] = act; fgtT[i] = 1; fgtLow[i] = 0; fgtAtk[i] = ATK_NONE;
    sndPlay(SFX_JUMP);
    fgtPose[i] = act == A_SWAY ? P_SQUAT : P_ROLL0;
}

// ラインを移る途中の奥行き。p は進んだ量（DEPTH で着く）
void fgtCross(u8 i, s16 p)
{
    if (p > DEPTH) p = DEPTH;
    fgtDepth[i] = fgtLine[i] ? DEPTH - p : p;
}

u8 fgtInv(u8 o);

u8 fgtCanThrow(u8 i) // 相手を投げられるか
{
    u8 o = i ^ 1, k = fgtAtk[o];
    s16 d;
    if (fgtDead[o] || fgtNoThrow[o] || fgtApart()) return 0;
    d = fgtX[o] - fgtX[i];
    if (d < 0) d = -d;
    if (d > ((chrThrow[fgtChar[i]] + (fgtBufT[i] && (fgtCmd[i] == N_JSUP || fgtCmd[i] == N_ESUP) ? 8 : fgtBufT[i] && fgtCmd[i] == N_BOM ? 14 : 0)) << 4)) return 0; // つかむ超必殺技は、ふつうの投げより遠くへ届く
    switch (fgtAct[o]) {
    case A_SWAY: return fgtT[o] <= 5;   // ライン移動は出始めだけ
    case A_ROLL: return 1;
    case A_BACK: return fgtT[o] > BACK_SAFE;
    case A_LANE: return fgtH[o] == 0;
    case A_ATTACK:
        if (IS_NOGRAB(k)) return 0; // 突進と篝火は投げられない
        if (k == N_BL || k == N_BH) return fgtAt[o] > (k == N_BL ? 4 : 6) && fgtH[o] == 0;
        if ((k == N_UL || k == N_UH) && fgtAt[o] <= (k == N_UL ? 12 : 17)) return 0;
        if (k == N_KL || k == N_KH) return fgtAt[o] > (k == N_KL ? 22 : 31) && fgtH[o] == 0;
        if (k == N_OL || k == N_OH) return fgtAt[o] > (k == N_OL ? 4 : 6) && fgtH[o] == 0;
        if (IS_CLIMB(k) && fgtAt[o] <= (k == N_ACL ? 14 : 16)) return 0;
        if ((fgtInv(o) & INV_ALL) == INV_ALL) return 0;
        return fgtH[o] == 0;
    }
    return fgtAct[o] <= A_PREJUMP || fgtAct[o] == A_LAND || fgtAct[o] == A_DIZZY;
}

// 気絶（ピヨリ）。攻撃の種類: 弱、強、弱の必殺技、強の必殺技、投げ、避け攻撃、ライン飛ばし、超必殺技
const u8 dzPts[8] = {2, 4, 3, 6, 3, 5, 5, 4};
const u8 dzTime[CHARS * 8] = { // 受けた人ごとの長さ
    14, 26, 32, 38, 38, 38, 38, 38,
    10, 32, 38, 44, 44, 26, 44, 44,
    18, 30, 36, 42, 42, 42, 42, 42,
    14, 32, 32, 50, 38, 38, 44, 56,
    12, 22, 38, 44, 38, 32, 32, 68,
    18, 30, 36, 42, 42, 42, 42, 42,
    16, 30, 36, 42, 42, 38, 42, 44,
    14, 26, 32, 38, 38, 38, 38, 38,
    20, 32, 38, 44, 26, 44, 44, 26,
    14, 26, 32, 38, 38, 38, 38, 38,
    16, 30, 36, 42, 42, 38, 42, 44,
    16, 30, 36, 42, 42, 42, 42, 42,
    14, 26, 32, 38, 38, 38, 38, 38};

u8 fgtDizzy(u8 o, u8 kind) // 気絶の点を足す。気絶が決まったら1
{
    u16 t = fgtDzT[o];
    if (fgtDzOn[o]) return 0;
    t += dzTime[(fgtChar[o] << 3) + kind];
    fgtDzT[o] = t > 250 ? 250 : t;
    fgtDz[o] += dzPts[kind];
    if (fgtDz[o] < chrDizzy[fgtChar[o]] + fgtDzUp[o]) return 0;
    fgtDz[o] = 0; fgtDzUp[o] += 8; fgtDzOn[o] = 1; // 倒れて起きた後に気絶する
    return 1;
}

u8 dzKind(u8 k)
{
    if (k == N_DODGE) return 5;
    if (k == N_BLAST) return 6;
    if (k == N_KSUP || k == N_DSUP || k == N_MSUP || k == N_ASUP || k == N_SSUP || k == N_RSUP || k == N_HSUP || k == N_JSUP || k == N_ESUP || k == N_TSUP || k == N_BSUP || k == N_OSUP || k == N_FSUP || k == N_FRG || k == N_FBR) return 7;
    return (IS_SPECIAL(k) ? 2 : 0) + atkHeavy[k];
}

void fgtBeginThrow(u8 i) // その場で成立する。同時なら1人目が勝つ
{
    u8 o = i ^ 1;
    fgtAct[i] = A_THROW; fgtT[i] = 0; fgtLow[i] = 0; fgtPose[i] = fgtChar[i] == C_AKEBI ? P_SQUAT : P_SP1; fgtFront = o;
    if (fgtAct[o] == A_DIZZY) { fgtDzOn[o] = 0; fgtDzT[o] = 0; }
    fgtAct[o] = A_THROWN; fgtT[o] = 0; fgtLow[o] = 0; fgtPose[o] = P_HURT0; fgtAtk[o] = ATK_NONE;
    fgtLine[o] = fgtLine[i]; fgtDepth[o] = fgtDepth[i]; fgtH[o] = 0; fgtPushT[o] = 0;
}

const u8 thrFall[DOWN_FALL] = {44, 44, 43, 42, 40, 38, 36, 33, 30, 26, 22, 17, 12, 6, 0, 3, 5, 6, 6, 5, 4, 2, 1, 0}; // 投げられた後の高さ。まっすぐ落ちて、床で小さく弾む
const u8 thrTurn[CHARS] = {4, 9, 4, 99, 4, 9, 4, 99, 4, 4, 4, 4, 4}; // 投げの途中で、後ろへ向き直るフレーム（寝て足で投げる2人は向き直らない）

const u8 spiPose[4] = {P_SHKM, P_SHK1, P_RISE, P_SHKF}; // 倒立して回る4コマ
#define SPIN_BACK 26    // こま回りが当たってから動けるまで
#define SPIRAL_UP 10    // 祭り締め: 両足で蹴り上げる、落ちてきた相手を蹴り始める、最後の蹴り、動けるまで
#define SPIRAL_KICK 34
#define SPIRAL_HIT 66
#define SPIRAL_END 78
const u8 spiX[8] = {34, 31, 24, 13, 0, 13, 24, 31}; // 蹴られた相手の、ジグの向いている側への離れ方。半周で、反対側へ移る
const u8 brkPose[8] = {P_BR1, P_BR1, P_BR1, P_BR0, P_BR0, P_BR4, P_BR4, P_BR4};

void fgtSpiral(u8 i) // 祭り締め: つかんで寝ころび、両足で真上へ蹴り上げ、落ちてきた相手を回りながら蹴って左右へ4回振り、最後に大きく飛ばす
{
    u8 o = i ^ 1, t, m, q;
    fgtT[i]++;
    t = fgtT[i];
    if (t < SPIRAL_HIT) {
        if (t < SPIRAL_KICK) {
            fgtPose[i] = t < 4 ? P_THROW0 : t < SPIRAL_UP - 1 ? P_THROW : t < SPIRAL_UP + 9 ? P_BR3 : t < SPIRAL_UP + 16 ? P_BR2 : P_BR4;
            fgtFront = i;
            if (t < SPIRAL_UP) { m = 14; fgtPose[o] = t < 4 ? P_HURT0 : P_HURT; fgtH[o] = 0; }
            else {
                q = t - SPIRAL_UP; m = 8 + q;
                fgtH[o] = (q * (25 - q)) >> 1; // いちばん高い所で78ドット
                fgtPose[o] = q < 8 ? P_HURT : q < 16 ? P_FALL0 : P_FALL;
                if (q == 0) {
                    sndPlay(SFX_HIT2); fgtSparkT = SPARK_TIME; fgtSparkBlock = 0;
                    fgtSparkX = (fgtX[i] >> 4) + (fgtLeft[i] ? -8 : 8); fgtSparkY = fgtDepth[o] + 60;
                }
            }
        } else {
            q = t - SPIRAL_KICK; m = q & 7; q >>= 3;
            if (m == 0) {
                sndPlay(SFX_HIT); fgtSparkT = SPARK_TIME; fgtSparkBlock = 0;
                fgtSparkX = (fgtX[i] >> 4) + (fgtLeft[i] ? -26 : 26); fgtSparkY = fgtDepth[o] + 40;
            }
            if (m == 3) sndPlay(SFX_SWING2);
            if (m == 4) fgtLeft[i] ^= 1; // 相手が裏へ回るのに合わせて、ジグも向きを変える。4回返すので、最後は元の向き
            fgtPose[i] = brkPose[m];
            fgtPose[o] = m == 3 || m == 4 ? P_FALL0 : P_HURT;
            fgtH[o] = 20 + (m < 4 ? m : 7 - m);
            fgtFront = q & 1 ? o : i; // 奥を通って後ろへ、手前を通って前へ
            m = spiX[m];
        }
        if (fgtLine[i]) m -= m >> 3;
        fgtX[o] = fgtLeft[i] ? fgtX[i] - ((s16)m << 4) : fgtX[i] + ((s16)m << 4);
        fgtLeft[o] = fgtLeft[i] ^ 1;
        return;
    }
    if (t == SPIRAL_HIT) {
        if (mchState == M_FIGHT) fgtHurtBy(o, fgtDamage(o, atkDamage[atkBase[C_JIG] + N_JSUP], 0));
        if (!fgtDead[o]) fgtDizzy(o, 7);
        sndPlay(SFX_QUAKE); vidShake = 12;
        fgtSparkT = SPARK_TIME; fgtSparkBlock = 0; fgtSparkX = fgtX[o] >> 4; fgtSparkY = fgtDepth[o] + 40;
        fgtAct[o] = A_DOWN; fgtDownEnd[o] = THROW_DOWN - 1; fgtT[o] = o ^ 1; // 投げの落ち方でなく、蹴り飛ばされたときの弧を描く
        fgtDrift[o] = fgtLeft[i] ? -56 : 56;
    }
    if (t >= SPIRAL_END) { fgtFree(i); return; }
    fgtPose[i] = t < SPIRAL_HIT + 5 ? P_BR1 : P_SQUAT;
}

#define VALLEY_END 12   // 谷流し: 床に落としてから動けるまで
#define RUN_END 58      // 走り一本: 投げてから動けるまで

void fgtValley(u8 i) // 谷流し、大往生落とし: 組んだまま跳び、宙で回って、頭から落とす。超は高く、3回転する
{
    u8 o = i ^ 1, k = fgtAtk[i], t, top = k == N_ESUP ? 30 : 22, hit = k == N_ESUP ? 48 : 36, a;
    s16 h;
    fgtT[i]++;
    t = fgtT[i];
    if (t < hit) {
        if (t < 8) h = 0;
        else if (t < top) { a = top - t; h = k == N_ESUP ? 104 - ((a * a) >> 2) + a : 66 - ((a * a) >> 2) - a; }
        else { a = t - top; h = (k == N_ESUP ? 104 : 66) - ((a * a) >> 2) - a; }
        if (h < 0) h = 0;
        fgtH[i] = h; fgtH[o] = h + (t < 4 ? 0 : 4);
        if (t == 8 || (k == N_ESUP && (t == 18 || t == 28))) sndPlay(SFX_SWING2);
        a = ((t - 14) >> 2) & 3;
        fgtPose[i] = t < 4 ? P_THROW0 : t < 8 ? P_RISE1 : t < 14 ? P_RISE : t < top + 4 ? P_ROLL0 + a : P_UPPER;
        fgtPose[o] = t < 4 ? P_HURT0 : t < 14 ? P_HURT : t < top + 4 && a < 2 ? P_TOSS0 : P_TOSS;
        h = t < 14 ? 20 : 12;
        fgtX[o] = fgtX[i] + ((fgtLeft[i] ? -h : h) << 4);
        fgtFront = i;
        return;
    }
    if (t == hit) {
        fgtH[i] = 0; fgtH[o] = 0;
        if (mchState == M_FIGHT) fgtHurtBy(o, fgtDamage(o, atkDamage[atkBase[C_GENSAI] + k], 0));
        if (!fgtDead[o]) fgtDizzy(o, dzKind(k));
        sndPlay(SFX_QUAKE); vidShake = k == N_ESUP ? 16 : 6;
        fgtSparkT = SPARK_TIME; fgtSparkBlock = 0; fgtSparkX = fgtX[o] >> 4; fgtSparkY = fgtDepth[o] + 10;
        fgtAct[o] = A_DOWN; fgtDownEnd[o] = DOWN_FALL + VALLEY_END + 36; fgtT[o] = DOWN_FALL - 1 + (o ^ 1); // 有利 +36
    }
    if (t >= hit + VALLEY_END) { fgtFree(i); return; }
    fgtPose[i] = t < hit + 7 ? P_CROUCH : P_SQUAT;
}

#define RAN_HIT 68      // 無心連舞: 最後の一撃まで、動けるまで
#define RAN_END 126
const u8 ranPose[8] = {P_SLP, P_SLK, P_SHP1, P_BLAST, P_CHP, P_SHK1, P_SHPF, P_X1}, ranBack[8] = {P_SLPR, P_SLKR, P_SHPM, P_BLAST0, P_CHP2, P_SHKM, P_SHP2, P_X0};
u8 ranCut[2], ranLeft[2]; // 1回分の威力、残りの威力

void fgtCrack(u8 i, u8 t);

void fgtRanbu(u8 i) // 無心連舞: 触れた相手をその場にとどめて8回打ち、突き上げて飛ばす。威力の合計は表の値
{
    u8 o = i ^ 1, t, n;
    s16 h;
    fgtT[i]++;
    t = fgtT[i];
    if (t == 1) { ranLeft[i] = fgtDamage(o, atkDamage[atkBase[fgtChar[i]] + fgtAtk[i]], 0); ranCut[i] = ranLeft[i] / 12; if (ranCut[i] == 0) ranCut[i] = 1; fgtCombo[o] = 0; }
    if (t >= 64 && fgtAtk[i] == N_OSUP) { fgtCrack(i, t - 63); return; } // 八方乱れの締めは、気破
    if (t < RAN_HIT) {
        n = (t >> 3) & 7;
        fgtFront = i;
        fgtX[i] += fgtLeft[i] ? -6 : 6;
        h = 34 << 4;
        fgtX[o] = fgtX[i] + (fgtLeft[i] ? -h : h);
        if (t >= 64) { fgtPose[i] = P_RISE1; return; } // 沈み込む
        fgtPose[i] = (t & 7) < 2 || (t & 7) > 6 ? ranBack[n] : ranPose[n];
        fgtPose[o] = (t & 7) < 4 ? P_HURT0 : (n & 1) ? P_HURTC : P_HURT;
        if ((t & 7) == 4) {
            if (mchState == M_FIGHT && ranLeft[i] > ranCut[i] && fgtHp[o] > ranCut[i]) { fgtHurtBy(o, ranCut[i]); ranLeft[i] -= ranCut[i]; } // 倒すのは最後の一撃
            fgtCombo[o]++;
            sndPlay(SFX_HIT);
            fgtSparkT = SPARK_TIME; fgtSparkBlock = 0; fgtSparkX = fgtX[o] >> 4; fgtSparkX += fgtLeft[i] ? 8 : -8; fgtSparkY = fgtDepth[o] + ((n & 1) ? 58 : 44);
        }
        return;
    }
    if (t == RAN_HIT) {
        if (mchState == M_FIGHT) fgtHurtBy(o, ranLeft[i]);
        fgtCombo[o]++;
        if (!fgtDead[o]) fgtDizzy(o, 7);
        sndPlay(SFX_KO); vidShake = 12;
        fgtSparkT = SPARK_TIME; fgtSparkBlock = 0; fgtSparkX = fgtX[o] >> 4; fgtSparkY = fgtDepth[o] + 62;
        fgtAct[o] = A_DOWN; fgtDownEnd[o] = RAN_END - RAN_HIT + 68; fgtT[o] = o ^ 1; // 有利 +68
        fgtDrift[o] = fgtLeft[i] ? -36 : 36;
    }
    if (t >= RAN_END) { fgtH[i] = 0; fgtFree(i); return; }
    n = t - RAN_HIT;
    // 無心連舞の締めは、岩登り（強）と同じ高さと速さで昇る
    fgtH[i] = n < 48 ? chrArcRiseH[n] : 0;
    if (n < 48) fgtX[i] += fgtLeft[i] ? -20 : 20;
    fgtPose[i] = n < 24 ? P_UPPER : n < 33 ? P_JUMP1 : n < 48 ? P_JUMP2 : n < 54 ? P_CROUCH : P_SQUAT;
}

#define CRACK_LIFT 10   // 気破: 気で止めてから持ち上げるまで、投げ放つまで、動けるまで
#define CRACK_OUT 20
#define CRACK_END 46

void fgtCrack(u8 i, u8 t) // 気破: 手の前の気に触れた相手を、腕を振り上げて持ち上げ、前へ投げ落とす。t は始めからの時間。八方乱れの締めにも使う
{
    u8 o = i ^ 1;
    s16 d;
    fgtFront = i;
    if (t < CRACK_OUT) {
        d = 40;
        if (t < CRACK_LIFT) { fgtPose[i] = P_BLAST; fgtPose[o] = P_HURT; }
        else {
            d -= (t - CRACK_LIFT) * 2;
            fgtH[o] = (t - CRACK_LIFT) * 5; if (fgtH[o] > 44) fgtH[o] = 44;
            fgtPose[i] = P_XK0; fgtPose[o] = t < CRACK_LIFT + 5 ? P_TOSS0 : P_TOSS;
            if (t == CRACK_LIFT) sndPlay(SFX_SWING2);
        }
        fgtX[o] = fgtX[i] + ((fgtLeft[i] ? -d : d) << 4);
        return;
    }
    if (t == CRACK_OUT) {
        if (fgtAtk[i] == N_OSUP) { fgtCombo[o]++; if (mchState == M_FIGHT) fgtHurtBy(o, ranLeft[i]); }
        else if (mchState == M_FIGHT) fgtHurtBy(o, fgtDamage(o, atkDamage[atkBase[fgtChar[i]] + fgtAtk[i]], 0));
        if (!fgtDead[o]) fgtDizzy(o, dzKind(fgtAtk[i]));
        sndPlay(SFX_QUAKE); vidShake = fgtAtk[i] == N_BRL ? 4 : 8;
        fgtAct[o] = A_DOWN; fgtDownEnd[o] = THROW_DOWN; fgtT[o] = o ^ 1;
        fgtDrift[o] = fgtLeft[i] ? -112 : 112; // 1フレームに7ドット。遠くへ投げ飛ばす
    }
    if (t >= CRACK_END) { fgtFree(i); return; }
    fgtPose[i] = t < CRACK_OUT + 14 ? P_XK : t < CRACK_END - 4 ? P_SHPR : P_STAND1;
}

void fgtSlap(u8 i) // 走り平手: 襟をつかんで、平手を5回打ち、突き飛ばす
{
    u8 o = i ^ 1, t, n;
    s16 h = 30 << 4;
    fgtT[i]++;
    t = fgtT[i];
    if (t == 1) { ranLeft[i] = fgtDamage(o, atkDamage[atkBase[fgtChar[i]] + fgtAtk[i]], 0); ranCut[i] = ranLeft[i] >> 3; if (ranCut[i] == 0) ranCut[i] = 1; fgtCombo[o] = 0; }
    fgtFront = i;
    if (t < 52) {
        fgtX[o] = fgtX[i] + (fgtLeft[i] ? -h : h);
        n = t < 8 ? 0 : (t - 8) >> 3; // 0〜4 = 平手の番号
        fgtPose[i] = t < 8 || t >= 48 ? P_HB0 : (n & 1) ? P_HB2 : P_HB1;
        fgtPose[o] = t >= 10 && (t & 7) >= 2 && (t & 7) < 6 ? P_HURT : P_HURT0;
        if (t >= 8 && t < 48 && (t & 7) == 2) {
            if (mchState == M_FIGHT && ranLeft[i] > ranCut[i] && fgtHp[o] > ranCut[i]) { fgtHurtBy(o, ranCut[i]); ranLeft[i] -= ranCut[i]; } // 倒すのは最後
            fgtCombo[o]++; sndPlay(SFX_HIT);
            fgtSparkT = SPARK_TIME; fgtSparkBlock = 0; fgtSparkX = fgtX[o] >> 4; fgtSparkX += fgtLeft[i] ? 6 : -6; fgtSparkY = fgtDepth[o] + 60;
        }
        return;
    }
    if (t == 52) {
        if (mchState == M_FIGHT) fgtHurtBy(o, ranLeft[i]);
        fgtCombo[o]++;
        if (!fgtDead[o]) fgtDizzy(o, dzKind(fgtAtk[i]));
        sndPlay(SFX_HIT2);
        fgtSparkT = SPARK_TIME; fgtSparkBlock = 0; fgtSparkX = fgtX[o] >> 4; fgtSparkY = fgtDepth[o] + 50;
        fgtAct[o] = A_DOWN; fgtDownEnd[o] = DOWN_END; fgtT[o] = o ^ 1;
        fgtDrift[o] = fgtLeft[i] ? -32 : 32;
    }
    if (t >= 76) { fgtFree(i); return; }
    fgtPose[i] = t < 66 ? P_SP1 : P_STAND2;
}

#define AIRT_LAND 100   // 空中投げ: 床に着いた後の時間の始まり

void fgtAirThrow(u8 i) // 空中投げ: 相手を下に押さえ込んで、一緒に落ちる
{
    u8 o = i ^ 1, t;
    s16 h;
    fgtT[i]++;
    t = fgtT[i];
    fgtFront = i;
    if (t < AIRT_LAND) {
        h = fgtH[i];
        if (t > 6) { h -= t > 16 ? 6 : 1 + ((t - 6) >> 1); if (t == 7) sndPlay(SFX_SWING2); }
        if (h > 0) {
            fgtH[i] = h; fgtH[o] = h > 8 ? h - 8 : 0;
            fgtX[o] = fgtX[i] + (fgtLeft[i] ? -(14 << 4) : 14 << 4);
            fgtPose[i] = fgtChar[i] == C_AKEBI ? P_AS : P_AT;
            fgtPose[o] = t < 5 ? P_HURT0 : t < 10 ? P_TOSS0 : P_TOSS;
            return;
        }
        fgtT[i] = t = AIRT_LAND;
        fgtH[i] = 0; fgtH[o] = 0;
        if (mchState == M_FIGHT) fgtHurtBy(o, fgtDamage(o, atkDamage[atkBase[fgtChar[i]] + N_AIRT], 0));
        if (!fgtDead[o]) fgtDizzy(o, 4);
        sndPlay(SFX_QUAKE); vidShake = 6;
        fgtSparkT = SPARK_TIME; fgtSparkBlock = 0; fgtSparkX = fgtX[o] >> 4; fgtSparkY = fgtDepth[o] + 10;
        fgtAct[o] = A_DOWN; fgtDownEnd[o] = DOWN_FALL + 48; fgtT[o] = DOWN_FALL - 1 + (o ^ 1);
    }
    if (t >= AIRT_LAND + 18) { fgtFree(i); return; }
    fgtPose[i] = t < AIRT_LAND + 8 ? (fgtChar[i] == C_AKEBI ? P_AS : P_CROUCH) : t < AIRT_LAND + 13 ? P_CROUCH : P_SQUAT;
}

u8 fgtAirGrab(u8 i) // 空中投げができれば始める
{
    u8 o = i ^ 1;
    s16 d;
    if (fgtChar[i] != C_MISAKI && fgtChar[i] != C_AKEBI) return 0;
    if (fgtAct[o] != A_JUMP || fgtDead[o] || fgtLine[o] != fgtLine[i] || fgtH[i] < 8) return 0;
    d = (fgtX[o] - fgtX[i]) >> 4; if (d < 0) d = -d;
    if (d > 44) return 0;
    d = fgtH[o] - fgtH[i]; if (d < 0) d = -d;
    if (d > 32) return 0;
    fgtTurn(i);
    d = fgtH[o];
    fgtBeginThrow(i);
    fgtH[o] = d; fgtBufT[i] = 0;
    fgtAtk[i] = N_AIRT; fgtDone[i] = 1; fgtAt[i] = 1; fgtHitOn[i] = 0; fgtHitOff[i] = 0; fgtTwo[i] = 0;
    fgtPose[i] = P_SP1;
    return 1;
}

#define BOMB_HIT 34     // 大岩落とし: 叩きつけるまで
void fgtBomb(u8 i) // 大岩落とし: 頭の上へ持ち上げ、跳んで、体ごと叩きつける
{
    u8 o = i ^ 1, t, a;
    s16 h = 0;
    fgtT[i]++;
    t = fgtT[i];
    if (t < BOMB_HIT) {
        fgtFront = i;
        if (t >= 16) { a = t < 25 ? 25 - t : t - 25; h = 40 - ((a * a) >> 1); if (h < 0) h = 0; if (t == 16) sndPlay(SFX_SWING2); }
        fgtH[i] = h;
        a = t < 5 ? t * 3 : t < 12 ? 12 + (t - 4) * 7 : t < 27 ? 72 : 72 - (t - 26) * 9; // 相手の高さ
        fgtH[o] = h + a;
        a = t < 12 ? 24 - (t << 1) : t < 27 ? 0 : (t - 26) * 5;
        fgtX[o] = fgtX[i] + (fgtLeft[i] ? -(a << 4) : a << 4);
        fgtPose[i] = t < 5 ? P_SP1 : t < 10 ? P_THROW0 : t < 27 ? P_SLAM0 : P_THROW;
        fgtPose[o] = t < 5 ? P_HURT0 : t < 26 ? P_TOSS0 : P_TOSS; // 頭から落とす
        return;
    }
    if (t == BOMB_HIT) {
        fgtH[i] = 0; fgtH[o] = 0;
        if (mchState == M_FIGHT) fgtHurtBy(o, fgtDamage(o, atkDamage[atkBase[C_DOGAN] + N_BOM], 0));
        if (!fgtDead[o]) fgtDizzy(o, 4);
        sndPlay(SFX_QUAKE); vidShake = 14;
        fgtSparkT = SPARK_TIME; fgtSparkBlock = 0; fgtSparkX = fgtX[o] >> 4; fgtSparkY = fgtDepth[o] + 10;
        fgtAct[o] = A_DOWN; fgtDownEnd[o] = DOWN_FALL + 56; fgtT[o] = DOWN_FALL - 1 + (o ^ 1);
    }
    if (t >= BOMB_HIT + 22) { fgtFree(i); return; }
    fgtPose[i] = t < BOMB_HIT + 12 ? P_SLAM : t < BOMB_HIT + 17 ? P_CROUCH : P_SQUAT;
}

void fgtThrow(u8 i) // 投げている間。相手は頭の上を越えて後ろへ落ちる
{
    u8 o = i ^ 1, t, c = fgtChar[i], l = fgtLeft[i], turn = thrTurn[c];
    s16 d;
    if (fgtAtk[i] == N_GAT) turn = 99; // 城門: 前を向いたまま、後ろへ投げ捨てる
    if (IS_GRAB(fgtAtk[i])) { fgtSlap(i); return; }
    if (fgtAtk[i] == N_AIRT) { fgtAirThrow(i); return; }
    if (fgtAtk[i] == N_JSUP) { fgtSpiral(i); return; }
    if (fgtAtk[i] == N_BOM) { fgtBomb(i); return; }
    if (IS_HOLD(fgtAtk[i])) { fgtValley(i); return; }
    if (IS_CRACK(fgtAtk[i])) { fgtT[i]++; fgtCrack(i, fgtT[i]); return; }
    if (fgtAtk[i] == N_TSUP || fgtAtk[i] == N_OSUP) { fgtRanbu(i); return; }
    if (IS_RUN(fgtAtk[i]) && fgtT[i] >= THROW_OUT) { // 走り一本: 勢いで前へのめるので、すぐには動けない。相手も早く起きる
        fgtT[i]++;
        t = fgtT[i];
        if (t == THROW_OUT + DOWN_FALL + 1) fgtDownEnd[o] = 48;
        if (t >= RUN_END) { fgtFree(i); return; }
        fgtPose[i] = t < 32 ? P_THROW : t < RUN_END - 6 ? P_CROUCH : P_SQUAT;
        return;
    }
    fgtT[i]++;
    t = fgtT[i];
    if (t > turn) l ^= 1; // l = つかんだときの向き
    if (t < THROW_OUT) {
        d = 28 - t * 5;
        if (c == C_DOGAN && t < 9) d = t < 5 ? 28 - t * 6 : 0; // 頭の上で止める
        if (c == C_AKEBI) d = t < 4 ? 28 : t < 9 ? 40 : 40 - (t - 8) * 22; // 足の先に乗せてから、後ろへ放る
        fgtX[o] = fgtX[i] + ((l ? -d : d) << 4);
        if (c == C_RAIGA) { fgtH[o] = t < 8 ? 0 : (t - 7) * 11; fgtPose[o] = t < 8 ? P_HURTC0 : P_TOSS; } // 首を押さえて、振り回す
        else {
            fgtH[o] = t < 3 ? 0 : t < 8 ? t * 6 : 44;
            fgtPose[o] = t < 3 ? P_HURT0 : t < 8 ? P_TOSS0 : P_TOSS;
        }
        if (t == 4) { fgtPose[i] = P_THROW0; fgtFront = i; }
        if (t == 9) fgtPose[i] = P_THROW;
        if (c == C_AKEBI && t < 9) fgtPose[i] = t < 4 ? P_AD2 : P_AD3; // 手をついて、両足で蹴り上げてから、寝て後ろへ投げる（避け攻撃と同じコマ）
        if (t == turn) fgtLeft[i] ^= 1; // 背中を向けて、担ぐ
    } else if (t == THROW_OUT) {
        if (mchState == M_FIGHT) fgtHurtBy(o, fgtDamage(o, fgtAtk[i] == ATK_NONE ? chrThrowDamage[c] : atkDamage[atkBase[c] + fgtAtk[i]], 0));
        if (!fgtDead[o]) fgtDizzy(o, fgtAtk[i] == ATK_NONE ? 4 : dzKind(fgtAtk[i]));
        fgtAct[o] = A_DOWN; fgtDownEnd[o] = THROW_DOWN;
        fgtT[o] = o ^ 1; // 1人目はこのフレームの処理が済んでいるので、1つ進めておく
        fgtDrift[o] = l ? 32 : -32;
    } else if (t == THROW_END) fgtFree(i);
    else if ((c == C_AKEBI || c == C_JIG) && t > THROW_END - 8) fgtPose[i] = t > THROW_END - 4 ? P_SQUAT : P_GETUP; // 寝た姿勢から起きる
    else if (t > THROW_END - 5) fgtPose[i] = P_STAND2;
    if (fgtAtk[i] == N_GAT && t < THROW_END - 5) fgtPose[i] = t < 5 ? P_X2 : P_X3;
}

// 避け攻撃のコマ（1人5つ）: 奥へひねる、後ろへそらせる、打つ、打ち終わり、戻る。duckTurn は「打つ」の長さ。ジグとゲンサイは、ほかの技と同じ出し方
const u8 duckPose[] = {P_KD0, P_KD1, P_KD2, P_KD3, P_KD2,  P_OD0, P_OD1, P_DODGE, P_DODGE, P_OD1,  P_MD0, P_MD0, P_MD1, P_MD1, P_MD0,  P_AD1, P_AD2, P_AD3, P_AD3, P_AD2,
                       P_SD0, P_SD0, P_DODGE, P_DODGE, P_SD1,  P_RD0, P_RD0, P_RD1, P_RD1, P_RD0,  P_HD0, P_HD0, P_HD1, P_HD1, P_HD0,  0, 0, 0, 0, 0,  0, 0, 0, 0, 0,
                       P_YD0, P_YD1, P_DODGE, P_DODGE, P_YD1,  P_JD0, P_JD0, P_JD1, P_JD2, P_JD2,  P_BD0, P_BD0, P_DODGE, P_DODGE, P_BD0,  P_GD0, P_GD0, P_GD1, P_GD2, P_GD2};
const u8 duckTurn[CHARS] = {7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 5};

void fgtDuckPose(u8 i)
{
    u8 t = fgtAt[i], on = fgtHitOn[i], off = fgtHitOff[i] + 2, c = fgtChar[i], n = 0;
    if (c == C_AKEBI && (t < 5 || (t + 10 >= fgtEnd[i] && t + 5 < fgtEnd[i]))) { fgtPose[i] = t < 5 ? P_AD0 : P_AD1; return; } // かがんでから、しゃがむ
    if (t + (c == C_SOMA ? 2 : 5) >= fgtEnd[i]) { fgtPose[i] = c == C_AKEBI ? P_AD0 : P_STAND2; return; }
    if (t + 2 >= off) n = 4;
    else if (t + 2 >= on) n = t + 2 < on + duckTurn[c] ? 2 : 3;
    else if ((t << 1) + 2 >= on) n = 1;
    fgtPose[i] = duckPose[(c << 2) + c + n];
}

void fgtAtkPose(u8 i) // 技の経過から、コマを決める。絵は1、2フレーム遅れるので早めに替える
{
    u8 k = fgtAtk[i], t = fgtAt[i], on = fgtHitOn[i], off = fgtHitOff[i] + 2, c = fgtChar[i];
    if (k == N_DODGE && c != C_JIG && c != C_GENSAI) { fgtDuckPose(i); return; }
    if (t + 4 < on) fgtPose[i] = atkPoseA[k];
    else if (t + 2 < on) fgtPose[i] = atkPose0[k];
    else if (t < on + 3) fgtPose[i] = atkPose1[k];
    else if (t < off) fgtPose[i] = atkPoseF[k];
    else if (((t - off) << 1) < fgtEnd[i] - off) fgtPose[i] = atkPose2[k];
    else if (fgtLow[i]) fgtPose[i] = P_CROUCH;
    else if (atkPoseR[k] && t + 4 < fgtEnd[i]) fgtPose[i] = atkPoseR[k];
    else fgtPose[i] = t + 4 < fgtEnd[i] ? P_STAND2 : P_STAND1;
    if (c == C_JIG) { // 体ごと回る技
        if (k == N_NHP) { if (t + 2 >= on && t < off) fgtPose[i] = P_X0 + (((t - on + 2) >> 2) & 3); }
        else if (k == N_CHP) { if (t + 2 >= fgtTwo[i] && t < off) fgtPose[i] = P_CHP2; } // 頭突きは、伸び上がりながら2回当たる
        else if (k == N_SHP) { if (t + 7 >= on && t + 2 < on) fgtPose[i] = P_SHPM; }
        else if (k == N_BLAST) fgtPose[i] = t + 2 < on ? P_BLAST0 : t < off + 2 ? P_BLAST : t + 4 < fgtEnd[i] ? P_JUMP2 : P_CROUCH;
        return;
    }
    if (c == C_AKEBI) {
        t += 5;
        c = fgtPose[i];
        if (k == N_SHP) { if (c == P_SHP1) fgtPose[i] = P_SHPF; else if (c == P_SHP2) fgtPose[i] = P_SHPR; } // P_SHP1 は、扇を投げた後の手に使う
        else if (k == N_NL || k == N_NH) { if (t + 2 < on + 5) { if (t >= 10) fgtPose[i] = P_FW; } else if (c == P_SHPF || c == P_SHP2) fgtPose[i] = P_SHP1; } // 開いた扇を後ろへ引いてから投げる
        else if (k == N_NHP && t >= on && t < on + 3) fgtPose[i] = P_NLP0; // 真上に掲げた扇を、斜め上を通して前下へ払う
        return;
    }
    if (fgtTwo[i] && t + 2 >= on && t + 2 < fgtTwo[i]) { // 2段の蹴りの1段目
        if (k == N_SHP) fgtPose[i] = P_SHP1; // 高い回し蹴り →（水平へ）
        else if (k == N_NHK) fgtPose[i] = P_SP0; // 真上に上げた足 →（振り下ろす）
        else if (c == C_MIKADO) fgtPose[i] = t < on + 5 ? P_SHK1 : t < on + 9 ? P_SHK2 : t < on + 13 ? P_SIDEB : t < on + 16 ? P_STAND1 : P_SHKM; // 水平の蹴り → 背を向けて回り込む → 膝を上げる →（高い蹴り）
        else fgtPose[i] = t < on + 6 ? P_SHK1 : t < on + 11 ? P_SHK2 : P_JHK0; // 回し蹴り → 足をたたむ → 踏み切る →（跳んで、さらに高く）
    }
}

// 突進の速さ。当たり始めるより pre フレーム前から slow で踏み込み、当たる間は fast、終わりは8フレームで滑って止まる。当たるか防がれたら止まる
s16 fgtRush(u8 i, u8 pre, s16 slow, s16 fast)
{
    u8 t = fgtAt[i];
    if (t + pre < fgtHitOn[i] || fgtDone[i]) return 0;
    if (t < fgtHitOn[i]) return slow;
    if (t < fgtHitOff[i]) return fast;
    t -= fgtHitOff[i];
    if (t >= 7) return 0;
    return fast - (fast >> 3) * (t + 1);
}

const u8 dncPose[] = {P_X0, P_X1, P_X2, P_X3, P_XK0, P_XK,  P_X0, P_X1, P_X2, P_X3, P_XK0, P_XK};
const u8 swlPose[4] = {P_X0, P_X1, P_X2, P_X1}, flyPose[3] = {P_X3, P_XK, P_XK0};
u8 fgtDance(u8 i);
const u8 skyPose[8] = {P_SLK, P_SHK2, P_SHKF, P_SLK0, P_DODGE, P_SHK2, P_SHK1, P_X2}; // 蒼天百蹴の連続蹴り

const u8 fstPose[8] = {P_SLP, P_SLPR, P_SHP1, P_SHPM, P_SLP, P_SLPR, P_CHP, P_CHP2}; // 百本突き。中段、低い突き、中段、上段と高さを変える
const u8 runPose[4] = {P_RUSH0, P_RUSH, P_RUSH1, P_RUSH}; // 走り一本

void fgtSpecial2(u8 i) // 新しい6人の必殺技。1つの関数にすると、ROMの1バンクの空きに収まらない
{
    u8 k = fgtAtk[i], t = fgtAt[i], on = fgtHitOn[i], n, a;
    s16 v = 0, dx;
    switch (k) {
    case N_ML:
    case N_MH: // 踏み切って体を倒し、かかとを弧を描いて振り下ろす
        fgtH[i] = 0;
        n = k == N_ML ? 10 : 16; // 当たり始めの何フレーム前に跳ぶか
        if (t + n < on) break;
        n = t + n - on;
        if (k == N_ML) { if (n < 20) fgtH[i] = (n * (20 - n)) >> 3; } else if (n < 28) fgtH[i] = (n * (28 - n)) >> 4;
        if (fgtH[i] || t < on) v = fgtDone[i] || fgtHits[i] < 2 ? 10 : 56;
        if (t + 2 < on) fgtPose[i] = n < 3 ? P_X0 : n < 9 ? P_X1 : P_UPPER; // 側転で逆さになり
        else if (t < fgtHitOff[i]) fgtPose[i] = t < on + 4 ? P_X2 : P_X3; // かかとを頭の上から落とす
        goto again2;
    case N_OL:
    case N_OH: // のけぞって跳び、足で半円を描いて宙を返る（残像は vidArc）
        fgtH[i] = 0;
        if (t + 2 < on) fgtPose[i] = t < 2 ? P_FLY0 : P_FLY1; // 両手を上げて、のけぞる
        else {
            n = t + 2 - on; a = k == N_OL ? 8 : 10; // 蹴り足が届く間は低く、その後に跳び上がる
            if (n < a) fgtH[i] = n >> 1;
            else if (n - a < 35) { fgtH[i] = chrArcRiseL[n - a]; if (k == N_OH) fgtH[i] += fgtH[i] >> 2; if (fgtH[i] < 5) fgtH[i] = n < a + 9 ? 5 : fgtH[i]; }
            if (fgtH[i] > 0 || n < a) {
                v = k == N_OL ? 12 : 18; if (n >= a) v = k == N_OL ? 24 : 32; // 跳んでからは、斜め上へ進む
                fgtPose[i] = n < 1 ? P_FLY1 : n < 4 ? P_FLY2 : n < 8 ? P_FLY3 : n < 18 ? P_FLY4 : n < a + 14 ? P_FLY5 : n < a + 21 ? P_FLY6 : P_FLY7; // のけぞる、反って跳ぶ、逆さで足が半円を描く、うつぶせ、着地へ
            } else fgtPose[i] = t + 5 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
        }
        goto again2;
    case N_BKL:
    case N_BKH: // 突風拳: 腰をひねって溜め、低く飛びながら拳を突き出す。当たるか防がれたら、その場に降りる
        a = fgtH[i]; fgtH[i] = 0;
        v = k == N_BKL ? fgtRush(i, 4, 48, 88) : fgtRush(i, 6, 64, 136);
        if (t + 3 < on) { fgtPose[i] = P_BK0; break; }
        if (t < fgtHitOff[i] && fgtDone[i] == 0) { fgtPose[i] = P_BK1; fgtH[i] = a < 5 ? a + 2 : 6; }
        else if (a > 1) { fgtPose[i] = P_BK1; fgtH[i] = a - 1; }
        else fgtPose[i] = t + 6 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
        break;
    case N_AFL:
    case N_AFH: // 降り玉: 宙にとどまって、斜め下へ撃つ。反動で少し下がってから落ちる
        if (t == on) {
            fgtDone[i] = 1; sndPlay(SFX_WIND);
            prjT[i] = 0; prjOn[i] = 1; prjAtk[i] = k; prjLine[i] = fgtLine[i]; prjLeft[i] = fgtLeft[i];
            prjX[i] = fgtX[i] + (fgtLeft[i] ? -(24 << 4) : 24 << 4); prjH[i] = (fgtH[i] + 30) << 4;
        }
        fgtPose[i] = t < on + 10 ? P_AB : P_JUMP2;
        if (t < on + 5) break;
        v = -14;
        n = (t - on - 3) >> 1; if (n > 5) n = 5;
        fgtH[i] -= n;
        if (fgtH[i] <= 0) { fgtH[i] = 0; fgtAct[i] = A_LAND; fgtT[i] = 0; fgtPose[i] = P_CROUCH; fgtEase[i] = EASE; fgtAtk[i] = ATK_NONE; }
        break;
    case N_SWL:
    case N_SWH: // 三日月波: 腰に溜めてから踏み込み、下から大きく振り上げる
        if (t + 6 >= on && t < on + 4) v = k == N_SWL ? 24 : 40;
        break;
    case N_DUB: // 跳ね波の2段目: 宙でもう一度突き上げる
        fgtPose[i] = t < fgtHitOff[i] ? P_DU : t < fgtHitOff[i] + 10 ? P_JUMP1 : P_JUMP2;
        if (t < 12) { fgtH[i] += 4; v = 44; break; }
        n = (t - 12) >> 2; if (n > 6) n = 6;
        if (fgtH[i] > n) { fgtH[i] -= n; v = 16; break; }
        if (fgtH[i]) { fgtH[i] = 0; fgtHitOff[i] = t; fgtEnd[i] = t + 20; } // 着いた
        fgtPose[i] = t + 5 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
        break;
    case N_MSB: // 夜渡り: 後ろの壁（画面の端）へ跳び、張り付いてから、相手のいる所へ滑空する
        if (t < 5) { msbStep[i] = 0; msbX[i] = 0; fgtH[i] = 0; fgtPose[i] = P_CROUCH; break; }
        if (msbStep[i] == 0) {
            dx = fgtX[i] - msbX[i]; if (dx < 0) dx = -dx;
            if (t < 55 && (dx > 40 || fgtH[i] < MSB_TOP)) {
                msbX[i] = fgtX[i]; v = -104;
                dx = ((MSB_TOP - fgtH[i]) >> 3) + 2; if (dx > 8) dx = 8; fgtH[i] += dx; if (fgtH[i] > MSB_TOP) fgtH[i] = MSB_TOP; fgtPose[i] = t < 12 ? P_JUMP0 : P_JUMP1;
                break;
            }
            msbStep[i] = 1; msbX[i] = t; sndPlay(SFX_SWING); // 壁に着いた
        }
        if (msbStep[i] == 1) {
            fgtPose[i] = P_MC;
            if (t < msbX[i] + 15) break;
            fgtTurn(i);
            dx = fgtX[i ^ 1] - fgtX[i]; if (dx < 0) dx = -dx;
            dx = dx / (MSB_TOP / 5); if (dx < 48) dx = 48; if (dx > 224) dx = 224;
            msbX[i] = dx; msbStep[i] = 2; fgtHitOn[i] = t; fgtHitOff[i] = t + 40; fgtEnd[i] = 200;
        }
        if (msbStep[i] == 2) {
            fgtPose[i] = P_MS; v = msbX[i];
            if (fgtIn[i] & (fgtLeft[i] ? KEY_RIGHT : KEY_LEFT)) v -= v >> 1; // ← を押していると、手前に降りる
            if (fgtDone[i]) v = 24;
            fgtH[i] -= 5;
            if (fgtH[i] > 0) break;
            fgtH[i] = 0; v = 0; msbStep[i] = 3; fgtHitOff[i] = t; fgtEnd[i] = t + 18;
        }
        fgtPose[i] = t + 5 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
        break;
    case N_CSL:
    case N_CSH: // 旋風落とし: 前へ手をついて回り、伸ばした足が、背中側、頭の上、前と弧を描く
        fgtH[i] = 0;
        a = k == N_CSL ? 4 : 8;
        if (t < a) { fgtPose[i] = t < 3 ? P_BK0 : P_CS0; break; }
        n = t - a; a = k == N_CSL ? 30 : 36;
        if (n < a) {
            fgtH[i] = k == N_CSL ? (n * (a - n)) >> 4 : (n * (a - n)) >> 3;
            if (k == N_CSH) fgtH[i] -= fgtH[i] >> 2;
            v = fgtHits[i] < 2 ? 32 : k == N_CSL ? 52 : 80;
            fgtPose[i] = t + 2 < on ? P_CS0 : t >= fgtHitOff[i] ? P_JUMP2 : t < on ? P_CS1 : P_CS1 + fgtDance(i) - 31;
        } else fgtPose[i] = t + 5 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
        goto again2;
    case N_YL:
    case N_YH: // 空中で膝を抱え、斜め下へ踏みつける。着地するまで続く
        if (t < on) { fgtPose[i] = P_XK0; if (t < 4) fgtH[i]++; break; }
        if (t < fgtHitOff[i]) { fgtPose[i] = P_XK; v = fgtDone[i] ? 12 : k == N_YL ? 56 : 72; }
        fgtH[i] -= k == N_YL ? 4 : 5;
        if (fgtH[i] <= 0) { fgtH[i] = 0; fgtAct[i] = A_LAND; fgtT[i] = 0; fgtPose[i] = P_CROUCH; fgtEase[i] = EASE; fgtAtk[i] = ATK_NONE; }
        break;
    case N_SPL:
    case N_SPH: // 頭で立って回りながら進む。強は弧を描いて跳ぶ。当たるか防がれると、後ろへ跳ね返る
        fgtH[i] = 0;
        if (fgtDone[i]) {
            n = t + SPIN_BACK - fgtEnd[i];
            if (n < 20) { fgtH[i] = (n * (20 - n)) >> 3; v = -40; fgtPose[i] = n < 7 ? P_X3 : n < 14 ? P_JUMP1 : P_JUMP2; }
            else fgtPose[i] = P_CROUCH;
            break;
        }
        if (t + 2 < on) break;
        if (t < fgtHitOff[i]) {
            fgtPose[i] = spiPose[(t >> 1) & 3];
            n = t + 2 - on;
            if (k == N_SPH) { if (n < 26) fgtH[i] = (n * (26 - n)) >> 3; v = 84; } else v = 58;
        } else { n = t - fgtHitOff[i]; if (n < 6) v = 40 - (n << 3); }
        break;
    case N_DVL:
    case N_DVH: // 踊るように跳び、両足を続けて振り下ろす
        fgtH[i] = 0;
        n = t - 4; // 4フレーム目に踏み切る
        a = k == N_DVL ? 24 : 27;
        if (t > 4 && n < a) {
            fgtH[i] = (n * (a - n)) >> 3;
            v = fgtHits[i] < atkHits[k] ? 20 : k == N_DVL ? 58 : 74;
            fgtPose[i] = t + 2 < on ? P_SP1 : t < on + 2 ? P_JHK : P_SP2;
        } else if (t > 4) fgtPose[i] = t + 6 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
        goto again2;
    case N_BSL:
    case N_BSH: // 手をつき、逆立ちで回って2回蹴り、そのまま回りながら跳び上がる
        fgtH[i] = 0;
        if (t + 2 < on) { fgtPose[i] = t < 4 ? P_CROUCH : P_RISE1; break; }
        n = t + 2 - on;
        a = n;
        if (n >= 11) {
            n -= 11;
            if (k == N_BSL) { if (n < 35) fgtH[i] = chrArcRiseL[n]; } else if (n < 48) fgtH[i] = chrArcRiseH[n];
            if (fgtH[i] == 0) { fgtPose[i] = t + 6 < fgtEnd[i] ? P_CROUCH : P_SQUAT; goto again2; }
            v = k == N_BSL ? 12 : 18;
        } else v = 16;
        fgtPose[i] = t < fgtHitOff[i] ? spiPose[(a >> 1) & 3] : t < fgtHitOff[i] + 6 ? P_ROLL2 : t < fgtHitOff[i] + 11 ? P_JUMP1 : P_JUMP2;
        goto again2;
    case N_SUL:
    case N_SUH: // 日輪落とし: 前へ跳び、宙で背を向けて回って、腕を振り下ろす
        fgtH[i] = 0;
        if (t < 6) { fgtPose[i] = P_CROUCH; break; }
        n = t - 6; a = fgtHitOff[i] - 6;
        if (n < a) {
            fgtH[i] = (n * (a - n)) >> 2;
            v = fgtHits[i] < atkHits[k] ? 8 : k == N_SUL ? 28 : 40;
            fgtPose[i] = t + 12 < on ? P_X0 : t + 2 < on ? P_X1 : P_X2;
        } else fgtPose[i] = t + 4 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
        goto again2;
    case N_BRL:
    case N_BRH: // 気破
        if (t == on) sndPlay(SFX_WIND);
        break;
    case N_WTL:
    case N_WTH: // 水車: 棹を目の前で回す。連打している間は回し続ける
        if (t < on || t >= fgtHitOff[i]) break;
        fgtPose[i] = (t & 4) ? P_X1 : P_X0;
        if ((t & 7) == 4) sndPlay(SFX_SWING2);
        if (t + 1 == fgtHitOff[i] && cmdMashing(i)) fgtAt[i] -= 8;
        break;
    case N_THL:
    case N_THH: // 棹突き: 踏み込んで突く。棹の伸び方は fgtPole()
        if (t + 3 >= on && t < on) v = 24;
        break;
    case N_SRL:
    case N_SRH: // 雀打ち: 斜め上へ突き上げる
        if (t + 1 == on) fgtPose[i] = P_RISE;
        break;
    case N_WBL:
    case N_WBH: // 渡り鳥: 棹を突き立てて画面の上へ跳び、落ち始めるときに相手がいる場所の真上から落ちる
        fgtH[i] = 0;
        if (t < 12) break;
        if (t >= fgtHitOff[i]) { fgtPose[i] = t + 4 < fgtEnd[i] ? P_CROUCH : P_SQUAT; break; }
        n = t - 12; a = fgtHitOff[i] - t;
        fgtH[i] = n < 14 ? n * 14 : a < 15 ? a * 14 : 200;
        fgtPose[i] = n < 14 ? P_RUSH : P_RUSH1;
        if (n < 14 || a < 15) break;
        fgtX[i] = a == 15 ? fgtX[i ^ 1] : fgtX[i] + ((fgtX[i ^ 1] - fgtX[i]) >> 2); // 画面の外にいる間に追う（影が動く）
        break;
    case N_FSUP: // 炎の大水車: 燃える棹を回し、炎の輪にして送り出す
        if (t >= on && t < fgtHitOff[i]) { fgtPose[i] = (t & 4) ? P_X1 : P_X0; if ((t & 7) == 4) sndPlay(SFX_WIND); }
        else if (t >= fgtHitOff[i] && t < 62) fgtPose[i] = P_XK;
        if (t == 41 && prjOn[i] == 0) {
            sndPlay(SFX_STORM); vidShake = 6; prjT[i] = 0;
            prjOn[i] = 1; prjAtk[i] = N_FRG; prjLine[i] = fgtLine[i]; prjLeft[i] = fgtX[i ^ 1] < fgtX[i]; // 相手のいる方へ
            prjX[i] = fgtX[i] + (prjLeft[i] ? -(30 << 4) : 30 << 4);
        }
        goto again2;
    case N_OSUP: // 八方乱れ: 走って、防がれずに触れたら始まる
        if (t < 4) break;
        if (t < fgtHitOff[i]) { v = 96; fgtPose[i] = runPose[(t >> 2) & 3]; }
        else { n = t - fgtHitOff[i]; if (n < 6 && fgtDone[i] == 0) v = 48 - (n << 3); }
        break;
    case N_AXL:
    case N_AXH: // 跳んで踏み込み、足を上から振り下ろす
        fgtH[i] = 0;
        if (t < 8) { fgtPose[i] = P_CROUCH; break; }
        n = t - 8; a = fgtHitOff[i] - 8; // 浮いている長さ
        if (n < a) {
            fgtH[i] = n * (a - n);
            fgtH[i] = k == N_AXL ? fgtH[i] >> 1 : (fgtH[i] * 3) >> 3; // 弱は高さ36、強は58
            v = fgtDone[i] ? 12 : k == N_AXL ? 84 : 102;             // 弱は約90、強は約160ドット先まで
            dx = fgtX[i ^ 1] - fgtX[i]; if (fgtLeft[i]) dx = -dx;
            if (dx > 0 && dx < 40 << 4 && fgtLine[i] == fgtLine[i ^ 1]) v = 0; // 相手を跳び越さず、手前で足を落とす
            fgtPose[i] = t + 1 < on ? P_XK0 : P_XK;
        } else fgtPose[i] = t + 5 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
        break;
    case N_FKL:
    case N_FKH: // 低く長く飛ぶ横蹴り。触れたら、宙で背を向けて2段目へ
        if (fgtDone[i]) { fgtBegin(i, k + 2); fgtPose[i] = P_X0; break; }
        fgtH[i] = 0;
        if (t < 10) break;
        n = t - 10; a = fgtHitOff[i] - 10; // 浮いている長さ
        if (n < a) {
            fgtH[i] = n < 7 ? n << 1 : a - n < 7 ? (a - n) << 1 : 14;
            v = k == N_FKL ? 64 : 84;
            fgtPose[i] = t + 4 < on ? P_XK0 : P_XK;
        } else { n -= a; if (n < 6) v = 48 - (n << 3); fgtPose[i] = t + 5 < fgtEnd[i] ? P_CROUCH : P_SQUAT; }
        break;
    case N_GKL:
    case N_GKH: // 2段目: 後ろ回し蹴り。降りながら打つ
        if (fgtH[i] > 2) fgtH[i] -= 2; else fgtH[i] = 0;
        if (t < fgtHitOff[i]) v = fgtDone[i] ? 0 : 36;
        break;
    case N_ACL:
    case N_ACH: // 沈んで、拳を突き上げながら昇る
        fgtH[i] = 0;
        if (t + 2 < on) { fgtPose[i] = P_RISE1; break; }
        if (t < on + 3) { fgtPose[i] = P_RISE; v = 24; goto again2; }
        n = t - on - 3;
        if (k == N_ACL) { if (n < 35) fgtH[i] = chrArcRiseL[n]; } else if (n < 48) fgtH[i] = chrArcRiseH[n];
        if (fgtH[i] == 0 && n) { fgtPose[i] = t + 4 < fgtEnd[i] ? P_CROUCH : P_SQUAT; break; }
        fgtPose[i] = t < fgtHitOff[i] ? P_UPPER : t < fgtHitOff[i] + 9 ? P_JUMP1 : P_JUMP2;
        v = k == N_ACL ? 14 : 20;
        if (k == N_ACH && fgtHits[i] == 1 && fgtH[i ^ 1] == 0) break; // 強は、地上の相手には3回まで。背の高い相手でも同じ
        goto again2;
    case N_FST: // 踏み込んだまま、拳を続けて打つ
        if (t >= on && t < fgtHitOff[i]) { v = 8; fgtPose[i] = fstPose[(t >> 1) & 7]; }
        goto again2;
    case N_TSUP: // 画面の端まで走る。触れたら始まる
    case N_GBL:
    case N_GBH:
    case N_RNL:
    case N_RNH: // 走って、触れたらつかんで投げる。打撃としては当たらない
        if (t >= on && t < fgtHitOff[i] && fgtCanThrow(i)) {
            fgtBeginThrow(i);
            fgtAtk[i] = k; fgtDone[i] = 1; fgtHitOn[i] = 0; fgtHitOff[i] = 0;
            return;
        }
        if (k == N_TSUP && t < on) { if (t > 12) fgtPose[i] = P_X2; break; } // 力を溜める
        if (t >= 4 && t < fgtHitOff[i]) { v = 96; if (IS_GRAB(k)) fgtPose[i] = P_WALK0 + ((t >> 1) & 7); else fgtPose[i] = runPose[(t >> 2) & 3]; }
        else if (t >= fgtHitOff[i]) { n = t - fgtHitOff[i]; if (n < 6) v = 48 - (n << 3); }
        break;
    case N_HSUP: // 走り込み、当たれば足だけで連打する。届かなければすぐ終わる
        if (t >= on && t < fgtHitOff[i]) {
            if (fgtHits[i] == atkHits[N_HSUP]) { v = 96; if (t > on + 25) fgtAt[i] = fgtHitOff[i]; }
            else if ((fgtHits[i] == 1 || fgtAct[i ^ 1] == A_DOWN || fgtAct[i ^ 1] == A_AIRHIT) && t >= fgtNext[i]) { // 締めは天馬蹴り（強）。途中で倒したとき（KO、空中で当たったとき）も出す。ここから先は、その技として動く
                fgtBegin(i, N_OH); fgtSky[i] = 1; fgtAt[i] = 3; fgtPose[i] = P_FLY1; break;
            } else { v = 12; fgtPose[i] = skyPose[(t >> 2) & 7]; }
        }
        goto again2;
    case N_KSUP: // 拳を地面に打ち、目の前に風の柱を立てる
        fgtPose[i] = t < on - 4 ? P_SLAM0 : t < fgtHitOff[i] + 6 ? P_XK : t + 6 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
again2:
        if (fgtDone[i] && fgtHits[i] && t >= fgtNext[i]) fgtDone[i] = 0;
        break;
    }
    if (fgtPose[i] == P_RUSH && (t & 4) && k != N_BSUP) fgtPose[i] = P_RUSH1; // 走る足
    if (fgtLeft[i]) v = -v;
    fgtX[i] += v;
}

void fgtSpecial(u8 i) // 必殺技の、経過フレームごとの動き
{
    u8 k = fgtAtk[i], t = fgtAt[i], on = fgtHitOn[i], n, a;
    s16 v = 0;
    fgtAtkPose(i);
    switch (k) {
    case N_FL:
    case N_FH:
    case N_PL:
    case N_PH:
    case N_CL:
    case N_CH:
        if (t + 2 >= on && t < on + 14) fgtPose[i] = P_SP1;
        if (k == N_PL || k == N_PH) { // 溜める: 撃つ直前にボタンを押したままなら、力をためる。50フレームで大きくなる
            if (t == 2) fgtChg[i] = 0;
            if (t == on - 3 && fgtChg[i] != 255) {
                if (fgtIn[i] & (k == N_PH ? KEY_X : KEY_Y)) {
                    if (++fgtChg[i] < CHG_TIME) { fgtAt[i]--; fgtPose[i] = P_CH0; break; }
                    fgtBegin(i, N_BGB); fgtPose[i] = P_CH0; break;
                }
                fgtChg[i] = 255; // 離した。そのまま撃つ
            }
        }
        if ((k == N_FL || k == N_FH) && t + 4 >= on) fgtPose[i] = t < on + 20 ? P_XK : t + 6 < fgtEnd[i] ? P_CROUCH : P_SQUAT; // 拳を地面に打つ
    case N_NL: // 扇は、振り抜きながら投げる
    case N_NH:
    case N_TL: // 竜巻は、下からすくい上げる
    case N_TH:
    case N_STL: // 碁石打ち
    case N_STH:
    case N_PWL: // 山気弾
    case N_PWH:
    case N_BIG: // 大山気弾
    case N_HBL: // 高い砲弾、低い砲弾
    case N_HBH:
    case N_LBL:
    case N_LBH:
    case N_GRL: // 地裂き
    case N_GRH:
    case N_BGB: // 大灯り玉
        if (k == N_BGB && t + 3 >= on) fgtPose[i] = t < on + 20 ? P_CH1 : P_SP2;
    case N_BSUP: // 冬の大波。両手を腰に溜めてから、深くひねる
        if (k == N_BSUP && t + 2 < on) fgtPose[i] = t < 14 ? P_RUSH0 : P_RUSH;
    case N_RSUP:
        if (t == on) {
            fgtDone[i] = 1;
            sndPlay(SFX_WIND);
            prjT[i] = k == N_PL ? BALL_TIME : k == N_RSUP ? WALL_TIME : 0;
            prjOn[i] = 1; prjAtk[i] = k; prjLine[i] = fgtLine[i]; prjLeft[i] = fgtLeft[i];
            prjX[i] = fgtX[i] + (fgtLeft[i] ? -(28 << 4) : 28 << 4);
        }
        break;
    case N_UL:
    case N_UH:
    case N_WL: // 昇り渦も
    case N_WH:
        if ((k == N_UL || k == N_UH) && t < on) fgtPose[i] = t < 4 ? P_CROUCH : P_XK0; // 昇旋脚: 手をついて腰を上げる
        if (t + 2 < on) break;
        n = t + 2 - on;
        fgtH[i] = 0;
        if (k == N_UL || k == N_WL) { if (n < 35) fgtH[i] = chrArcRiseL[n]; }
        else if (n < 48) fgtH[i] = chrArcRiseH[n];
        if (fgtH[i] > 0) {
            v = k == N_UL || k == N_WL ? 14 : 22;
            if ((k == N_WL || k == N_WH) && t < fgtHitOff[i] + 4) fgtPose[i] = t < on ? P_X0 : swlPose[fgtDance(i) & 3]; // 両腕を広げて回りながら昇る
            else if (k != N_UL && k != N_UH) fgtPose[i] = t < fgtHitOff[i] + 4 ? atkPose1[k] : t < fgtHitOff[i] + 12 ? P_JUMP1 : P_JUMP2;
            else if (t < fgtHitOff[i] + 4) fgtPose[i] = P_X0 + ((n >> 2) & 3); // 逆立ちで回る
            else fgtPose[i] = t < fgtHitOff[i] + 8 ? P_ROLL2 : t < fgtHitOff[i] + 12 ? P_JUMP1 : P_JUMP2;
        }
        break;
    case N_GL:
    case N_GH:
        if (t == on) { sndPlay(SFX_QUAKE); vidShake = k == N_GL ? 8 : 12; }
        break;
    case N_RL:
    case N_RH: // 当たるか、終わるまで進む
        if (k == N_RH && t + 12 < on) fgtPose[i] = (t & 8) ? P_SLAM : P_RUSH0; // 四つん這いで、力を溜めて揺れる
        v = k == N_RL ? fgtRush(i, 4, 48, 80) : fgtRush(i, 10, 64, 120);
        break;
    case N_DKL:
    case N_DKH: // 両足落とし: 踏み切って、両足をそろえて水平に飛ぶ
        n = fgtHitOff[i];
        if (t < 8) { fgtH[i] = 0; fgtPose[i] = P_SQUAT; break; }
        if (t == 8) sndPlay(SFX_SWING2);
        if (t < n) {
            v = fgtDone[i] ? 16 : k == N_DKL ? 116 : 128;
            a = t - 8; fgtH[i] = a < 8 ? a * 3 : n - t < 8 ? (n - t) * 3 : 24;
            fgtPose[i] = a < 6 ? P_JUMP0 : t + 3 < on ? P_JHK0 : P_SHKF;
            break;
        }
        fgtH[i] = 0; fgtPose[i] = t < n + 7 ? P_CROUCH : P_SQUAT;
        break;
    case N_FBR: // 火炎吹き: のけ反って息を吸い、長く火を吹く
        if (t < on - 2) { fgtPose[i] = t < 6 ? P_STAND2 : P_FB0; break; }
        if (t < fgtHitOff[i]) { fgtPose[i] = P_FB1; if (t >= on && ((t - on) & 15) == 0) sndPlay(SFX_STORM); }
        break;
    case N_DSUP: // 両腕を振りかざして走り、当たるか走り終えると、両拳を叩きつける
        if (t < on) break;
        if (t == on || t == fgtHitOff[i]) { sndPlay(SFX_QUAKE); vidShake = 12; }
        if (t < fgtHitOff[i] && fgtDone[i] == 0) { v = 128; fgtPose[i] = (t & 4) ? P_X1 : P_X0; }
        else if (t < fgtHitOff[i] + 18) fgtPose[i] = P_SLAM;
        break;
    case N_DL:
    case N_DH: // 低く回って近づき、浮き上がって肘から飛び込む
        if (t + 6 < on) {
            n = (on - 10) >> 2; // 転がる1コマの長さ
            if (t >= 4) { fgtPose[i] = t - 4 < n ? P_RISE1 : t - 4 < n * 3 ? P_RISE : P_RUSH0; v = 24; } // 側転
            break;
        }
        v = fgtRush(i, 6, 40, k == N_DL ? 80 : 88);
        if (fgtDone[i]) { // 当たるか防がれたら、その場に降りる
            if (fgtH[i] > 2) fgtH[i] -= 2; else { fgtH[i] = 0; fgtPose[i] = P_CROUCH; }
        } else {
            n = t + 6 - on; if (n > 8) n = 8;
            if (t >= fgtHitOff[i]) { n = t - fgtHitOff[i]; n = n < 3 ? 6 - (n << 1) : 0; }
            fgtH[i] = n;
        }
        break;
    case N_BL:
    case N_BH: // 低く踏み込んで胴を突き、そのまままっすぐ突き上げる
        fgtH[i] = 0;
        if (k == N_BH && fgtBufT[i] && fgtCmd[i] == N_BH) fgtBufT[i] = 2; // 2段目は、早めに入れても覚えておく
        if (t < on) { if (t + 3 >= on) { fgtPose[i] = P_X2; v = 32; } break; }
        n = t - on;
        if (n < 3) { fgtPose[i] = P_X2; v = 32; break; }
        n -= 3;
        if (k == N_BL) { if (n < 35) fgtH[i] = chrArcRiseL[n]; } else if (n < 48) fgtH[i] = chrArcRiseH[n];
        if (fgtH[i] == 0) { fgtPose[i] = t + 4 < fgtEnd[i] ? P_CROUCH : P_SQUAT; break; }
        if (k == N_BH && n >= 5 && n < 28 && fgtBufT[i] && fgtCmd[i] == N_BH) { fgtCmd[i] = ATK_NONE; fgtBufT[i] = 0; cmdForget(i); fgtBegin(i, N_DUB); fgtPose[i] = P_DU; break; } // もう一度入れると、2段目
        fgtPose[i] = t < fgtHitOff[i] + 4 ? P_UPPER : t < fgtHitOff[i] + 12 ? P_JUMP1 : P_JUMP2;
        v = k == N_BL ? 14 : 22;
        break;
    case N_KL:
    case N_KH: // 腕で守りながら沈み、低い膝から跳び上がる
        fgtH[i] = 0;
        if (t < on) {
            fgtPose[i] = t < 3 ? P_SQUAT : t + 2 < on ? P_RISE : P_UPPER;
            if (t + 6 >= on) v = 20;
            break;
        }
        n = t - on; v = 24;
        if (n < 4) { fgtPose[i] = P_UPPER; break; }
        n -= 4;
        if (k == N_KL) { if (n < 35) fgtH[i] = chrArcRiseL[n]; } else if (n < 48) fgtH[i] = chrArcRiseH[n];
        if (fgtH[i] == 0) { v = 0; fgtPose[i] = t + 5 < fgtEnd[i] ? P_CROUCH : P_SQUAT; break; }
        fgtPose[i] = t < fgtHitOff[i] + 4 ? P_RISE1 : t < fgtHitOff[i] + 12 ? P_JUMP1 : P_JUMP2;
        v = k == N_KL ? 14 : 22;
        break;
    case N_VL:
    case N_VH: // 低く滑り込む
        v = k == N_VL ? fgtRush(i, 4, 64, 88) : fgtRush(i, 8, 80, 112);
        break;
    case N_ZL:
    case N_ZH: // 体を寝かせて、足から弧を描いて飛ぶ
        fgtH[i] = 0;
        if (t + 2 < on) break;
        n = t + 2 - on;
        if (k == N_ZL) { if (n < 35) fgtH[i] = chrArcRiseL[n] >> 1; }
        else if (n < 48) fgtH[i] = chrArcRiseH[n] >> 1; // 46まで。しゃがんだ相手の頭を越えない高さ
        if (fgtH[i] > 0) {
            v = fgtDone[i] || (k == N_ZL && fgtHits[i] == 1) ? 24 : k == N_ZL ? 60 : 64;
            fgtPose[i] = flyPose[t < on ? 0 : fgtDance(i) - 16];
        }
        if (t >= fgtHitOff[i]) fgtPose[i] = t + 6 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
        if (k == N_ZL) goto again;
        break;
    case N_QL:
    case N_QH: // 低く跳び込む
        fgtH[i] = 0;
        if (t + 8 < on) break;
        if (t < on) { // 踏み切り。8フレーム前から低く浮いて進む
            n = t + 8 - on; fgtH[i] = 2 + n + (n >> 1); fgtPose[i] = P_XK0;
            v = k == N_QL ? 56 : 88;
        } else if (t < fgtHitOff[i]) { // 画面を横切る滑空。当たるか防がれたら止まる
            fgtH[i] = 13; if (fgtDone[i] == 0) v = k == N_QL ? 88 : 120;
        } else {
            n = t - fgtHitOff[i];
            if (n < 6) fgtH[i] = 10 - (n << 1);
            if (n < 10 && fgtDone[i] == 0) v = 80 - (n << 3); // 着地の滑り
        }
        break;
    case N_XL:
    case N_XH:
        if (t >= on && t < fgtHitOff[i]) { v = 12; fgtPose[i] = fgtJabs[(t >> 1) & 3]; }
        goto again;
    case N_SSUP: // 気をまとって、足から飛ぶ
        fgtH[i] = 0;
        if (t >= on && t < fgtHitOff[i]) { v = 60; fgtH[i] = 10; fgtPose[i] = flyPose[fgtDance(i) - 16]; }
        else if (t >= on) fgtPose[i] = t + 6 < fgtEnd[i] ? P_CROUCH : P_SQUAT;
        goto again;
    case N_EL:
    case N_EH: // 炎をまとって回る。絵は2フレーム早く替える
        fgtH[i] = 0;
        if (t + 2 < on || t >= fgtHitOff[i]) break;
        if (t + 2 < fgtHitOff[i]) {
            fgtAt[i] += 2; n = fgtDance(i); fgtAt[i] -= 2;
            if (t < on) n = k == N_EH ? 6 : 0;
            fgtPose[i] = dncPose[n];
        }
        if (t < on) break;
        n = fgtDance(i);
        if (n > 5) n -= 6;
        if (n == 2 || n == 3) fgtH[i] = 4; // 小さく跳んで回る
        if (n == 3 && t == on + (k == N_EL ? 8 : 9)) { // 炎に変わる。腕が外れていても、炎は1回だけ当たり、倒す
            fgtHits[i] = 1; sndPlay(SFX_WIND);
        }
        goto again;
    case N_HL:
    case N_HH: // 蹴りを続けながら、少しずつ進む
        fgtH[i] = 0;
        if (t + 4 >= on && t < fgtHitOff[i]) { // 体を倒して飛び込む横蹴り、中段、上段
            if (t < on + 10) { fgtPose[i] = P_XK; fgtH[i] = 6; v = fgtDone[i] ? 26 : k == N_HL ? 48 : 72; }
            else { v = k == N_HL ? 20 : 36; fgtPose[i] = fgtKicks[t < on + 14 ? 0 : t < on + 19 ? 1 : t < on + 23 ? 2 : 3]; }
        }
        goto again;
    case N_ASUP: // 炎をまとって突き抜ける
        fgtH[i] = 0;
        if (t < on) { // 側転で踏み込む
            if (t >= 3) { fgtPose[i] = t < 8 ? P_RISE1 : P_RISE; v = 44; }
        } else if (t < fgtHitOff[i]) { v = 72; fgtH[i] = 8; }
        goto again;
    case N_MSUP: // 走り込み、当たれば連打する。届かなければすぐ終わる
        if (t >= on && t < fgtHitOff[i]) {
            if (fgtHits[i] == atkHits[N_MSUP]) { v = 88; fgtPose[i] = P_XK; if (t > on + 18) { fgtAt[i] = fgtHitOff[i]; } }
            else if (fgtHits[i]) { v = 12; fgtPose[i] = fgtFlurry[(t >> 2) & 7]; }
            else fgtPose[i] = P_UPPER;
        }
        goto again;
    default: fgtSpecial2(i); return;
again:
        if (fgtDone[i] && fgtHits[i] && t >= fgtNext[i]) fgtDone[i] = 0;
        break;
    }
    if (fgtPose[i] == P_RUSH && (t & 4) && k != N_BSUP) fgtPose[i] = P_RUSH1; // 走る足
    if (fgtLeft[i]) v = -v;
    fgtX[i] += v;
}

u8 fgtComing(u8 i) // 相手がライン攻撃で、こちらのラインへ跳んで来ている途中か
{
    u8 o = i ^ 1;
    return fgtAct[o] == A_LANE && fgtAt[o] >= LANE_UP && fgtLine[o] != fgtLine[i];
}

u8 fgtTrySpecial(u8 i) // 覚えているコマンドがあれば必殺技を出す
{
    u8 k = fgtCmd[i];
    if (fgtBufT[i] == 0 || k == ATK_NONE || (fgtApart() && fgtComing(i) == 0)) return 0; // ラインが違っても、ライン攻撃は迎え撃てる
    if (IS_HOLD(k)) { // つかめる間合いでなければ、出ない
        if (fgtCanThrow(i) == 0) { fgtCmd[i] = ATK_NONE; return 0; }
        fgtCmd[i] = ATK_NONE; fgtBufT[i] = 0;
        cmdForget(i);
        fgtTurn(i);
        fgtBeginThrow(i);
        fgtAtk[i] = k; fgtDone[i] = 1; fgtAt[i] = 1; fgtHitOn[i] = 0; fgtHitOff[i] = 0; fgtTwo[i] = 0; // 打撃は当たらない
        return 1;
    }
    fgtCmd[i] = ATK_NONE; fgtBufT[i] = 0;
    cmdForget(i);
    fgtTurn(i);
    fgtAct[i] = A_ATTACK; fgtLow[i] = 0;
    fgtBegin(i, k);
    fgtAtkPose(i);
    return 1;
}

u8 fgtLink(u8 i) // 地上の通常技が当たるか防がれた直後に、必殺技へつなぐ。つないだら1
{
    u8 k = fgtAtk[i];
    if (fgtDone[i] == 0 || fgtAt[i] + MULTI > fgtNext[i] + CANCEL_WIN) return 0;
    if (k >= N_JLP && k != N_BLAST && k != N_DODGE && !IS_NEAR(k)) return 0;
    if ((k == N_SHP && fgtChar[i] != C_JIG) || k == N_SHK) return 0; // 遠距離の立ち強はつながらない
    if (k == N_CHK && (fgtChar[i] == C_RAIGA || fgtChar[i] == C_GENSAI)) return 0; // 足払い
    return fgtTrySpecial(i);
}

void fgtTurn(u8 i) // 相手の方を向く
{
    u8 o = i ^ 1;
    if (fgtX[i] != fgtX[o] && fgtOver == 0) fgtLeft[i] = fgtX[i] > fgtX[o];
}

u8 fgtNear(u8 i) // 立ち技が近距離用になる間合いか
{
    s16 d = (fgtX[0] - fgtX[1]) >> 4;
    if (d < 0) d = -d;
    return d <= chrNear[fgtChar[i]];
}

void fgtFree(u8 i) // 自由に動けるとき
{
    u16 b = fgtIn[i], back;
    u8 c = fgtChar[i], o = i ^ 1;
    u8 k, apart;
    s16 v;
    fgtTurn(i); // 跳び越した後は、最初に動けるフレームで振り向いてから、技や歩きを決める
    back = fgtLeft[i] ? KEY_RIGHT : KEY_LEFT;
    fgtAtk[i] = ATK_NONE;
    fgtCombo[i] = 0; fgtScale[i] = 0;
    if (fgtWin[i]) { fgtAct[i] = A_FREE; fgtLow[i] = 0; if (fgtWinT[i] < 14) fgtWinT[i]++; fgtPose[i] = fgtWinT[i] < 14 ? P_WIN0 : P_WIN; return; }
    fgtWinT[i] = 0;
    if (fgtTrySpecial(i)) return; // 必殺技が一番優先
    apart = fgtApart();
    if (fgtAct[o] == A_LANE && (b & KEY_UP) && fgtLine[i] != fgtLine[o] && cmdRising(i)) b &= ~KEY_UP; // ↑ で終わるコマンドのボタンを待つ間は、転がりも跳びもしない
    k = fgtTakeButton(i);
    if (apart) { // 相手が反対のラインにいる
        // ライン攻撃が来る間は、奥で ↓ を入れても転がらない（コマンドを入れられるように）
        if (k == B_LINE || (b & (fgtLine[i] ? (fgtAct[o] == A_LANE ? 0 : KEY_DOWN) : KEY_UP))) { fgtBeginCross(i, A_ROLL); return; }
        if (k == B_LIGHTS) k = 1; // 同時押しはキックが優先
        if (k == B_BLAST) k = 3;
        if (k < B_NONE) { fgtBeginLane(i, k); return; }
    }
    if (k == B_LINE || k == B_LIGHTS) { fgtBeginCross(i, A_SWAY); return; }
    if (k == 2 && (b & (KEY_LEFT | KEY_RIGHT)) && (b & (KEY_UP | KEY_DOWN)) == 0 && fgtCanThrow(i)) { fgtBeginThrow(i); return; }
    if (k == 0 && fgtGuardT[i] && (b & (KEY_LEFT | KEY_RIGHT)) && (b & (back | KEY_UP | KEY_DOWN)) == 0) { // 避け攻撃
        fgtAct[i] = A_ATTACK; fgtLow[i] = 0; fgtGuardT[i] = 0;
        fgtBegin(i, N_DODGE);
        fgtAtkPose(i);
        return;
    }
    if (k != B_NONE) {
        fgtAct[i] = A_ATTACK;
        fgtLow[i] = (k != B_BLAST && (b & KEY_DOWN)) ? 1 : 0;
        if (k == B_BLAST) k = N_BLAST;
        else if (fgtLow[i]) k += N_CLP;
        else if (fgtNear(i)) k += N_NLP;
        fgtBegin(i, k);
        fgtAtkPose(i);
        return;
    }
    if (cmdBack(i)) {
        fgtAct[i] = A_BACK; fgtT[i] = 1; fgtLow[i] = 0; fgtPose[i] = P_BACKSTEP;
        fgtDrift[i] = fgtLeft[i] ? chrStep[c] : -chrStep[c];
        fgtX[i] += fgtDrift[i];
        sndPlay(SFX_JUMP);
        return;
    }
    if (b & KEY_UP) {
        fgtAct[i] = A_PREJUMP; fgtT[i] = 0; fgtLow[i] = 0; fgtEase[i] = 0; fgtPose[i] = P_SQUAT;
        v = chrJumpX[c];
        fgtDrift[i] = (b & KEY_LEFT) ? -v : (b & KEY_RIGHT) ? v : 0;
        return;
    }
    // 相手が技を出している間は、後ろに入れるとその場でガードの姿勢になる
    v = (b & back) && ((fgtAtk[o] != ATK_NONE && fgtDone[o] == 0) || prjOn[o]);
    k = fgtPose[i] != P_GUARD && fgtPose[i] != P_GUARD0; // 腕を上げ始めたところ
    if (v && apart == 0) fgtGuardT[i] = GUARD_KEEP;
    if (b & KEY_DOWN) {
        fgtAct[i] = A_CROUCH; fgtLow[i] = 1; fgtPose[i] = v ? P_GUARDC : P_CROUCH;
        if (fgtEase[i] < EASE) { fgtEase[i]++; if (v == 0) fgtPose[i] = P_SQUAT; }
        if ((b & (KEY_LEFT | KEY_RIGHT)) && (b & back) == 0) { // しゃがみ歩き
            if (fgtLeft[i]) fgtX[i] -= chrCrawl[c]; else fgtX[i] += chrCrawl[c];
            fgtAnim[i]++;
            fgtPose[i] = fgtCrawlPose[(fgtAnim[i] >> 3) & 3];
        }
        return;
    }
    fgtAct[i] = A_FREE; fgtLow[i] = 0;
    if (v) { fgtPose[i] = k ? P_GUARD0 : P_GUARD; fgtEase[i] = 0; return; }
    fgtAnim[i]++;
    k = fgtPose[i] - P_WALK0; // 8未満なら、歩いている途中
    if (fgtPose[i] >= P_RUSH0 && fgtPose[i] <= P_RUSH1 && c == C_JIG) k = 0;
    if (b & (KEY_LEFT | KEY_RIGHT)) {
        if (k >= 8 && apart == 0) fgtAnim[i] = (b & back) ? 20 : 24; // 歩き始めは、足がそろった所から。前へは前足、後ろへは後ろ足を出す
        fgtStep[i] = 4;
        v = (b & back) ? chrBack[c] : chrFwd[c];
        if (b & KEY_LEFT) fgtX[i] -= v; else fgtX[i] += v;
        fgtEase[i] = 0;
        k = (fgtAnim[i] >> 2) & 7;
        fgtPose[i] = (b & back) ? P_WALK7 - k : P_WALK0 + k; // 下がるときは逆に回す
        if (c == C_JIG && (b & back)) fgtPose[i] = jigSlide[(fgtAnim[i] >> 2) & 3]; // 横を向いて滑る
    } else if (k < 8 && fgtStep[i]) { fgtStep[i]--; fgtPose[i] = k & 4 ? P_WALK6 : P_WALK2; } // 止まるときは、足をそろえてから構える
    else if (fgtEase[i]) { fgtEase[i]--; fgtPose[i] = P_SQUAT; }
    else fgtPose[i] = fgtStandPose[(fgtAnim[i] >> chrBeat[c]) & 3];
    if (apart) fgtPose[i] = (fgtLine[i] ? P_SIDEF : P_SIDEB) + ((fgtAnim[i] >> 4) & 1);
}

void fgtMove(u8 i)
{
    u8 c = fgtChar[i];
    u8 k, n;
    if (fgtDzOn[i] == 0 && fgtAct[i] != A_HURT && fgtAct[i] != A_BLOCK) { if (fgtDzT[i]) fgtDzT[i]--; else fgtDz[i] = 0; }
    switch (fgtAct[i]) {
    case A_FREE:
    case A_CROUCH:
        fgtFree(i);
        break;
    case A_PREJUMP:
        if ((IS_RISE(fgtCmd[i]) || IS_HOLD(fgtCmd[i]) || IS_HEEL(fgtCmd[i])) && fgtTrySpecial(i)) break; // ↓溜め↑ の技は、跳ぶ前に出る
        if (c == C_JIG && fgtHp[i] <= LOW_HP && (fgtIn[i] & KEY_DOWN)) { fgtFree(i); break; } // 祭り締めの ↗↓ の途中では、跳ばずに地上に残る
        fgtT[i]++;
        if (fgtT[i] == PREJUMP) { fgtAct[i] = A_JUMP; fgtT[i] = 0; fgtHeight(i); }
        break;
    case A_JUMP:
        fgtT[i]++;
        if (fgtT[i] == chrAir[c]) {
            fgtAct[i] = A_LAND; fgtT[i] = 0; fgtH[i] = 0; fgtPose[i] = P_CROUCH; fgtEase[i] = EASE; fgtAtk[i] = ATK_NONE;
            break;
        }
        fgtHeight(i);
        if (fgtAtk[i] == ATK_NONE && fgtBufT[i] && (IS_DIVE(fgtCmd[i]) || IS_DROP(fgtCmd[i])) && fgtH[i] >= 20) { fgtTrySpecial(i); break; }
        if (fgtAtk[i] == ATK_NONE) { // 1回のジャンプで出せる技は1つ
            k = fgtTakeButton(i);
            if (k == 2 && (fgtIn[i] & (KEY_LEFT | KEY_RIGHT)) && fgtAirGrab(i)) break;
            if (k < B_NONE) fgtBegin(i, (fgtDrift[i] ? N_JLP : N_VLP) + k); // まっすぐ上に跳んだときは、別の技
        } else if (fgtAt[i] < 250) fgtAt[i]++;
        if (fgtAtk[i] != ATK_NONE) {
            k = fgtAtk[i];
            if (fgtAt[i] + 2 < fgtHitOn[i]) fgtPose[i] = atkPose0[k];
            else if (fgtAt[i] < fgtHitOff[i]) fgtPose[i] = atkPose1[k];
            else if (fgtAt[i] < fgtHitOff[i] + 6) fgtPose[i] = atkPose2[k];
        }
        break;
    case A_LAND:
        fgtT[i]++;
        if (fgtT[i] == LANDING) fgtFree(i);
        break;
    case A_ATTACK:
        fgtAt[i]++;
        k = fgtAtk[i];
        if (fgtAt[i] <= 3 && fgtBufT[i] && (k < N_BLAST || IS_NEAR(k))) { // 同時押しが1、2フレームずれても受け付ける
            if ((fgtIn[i] & LIGHTS) == LIGHTS && (fgtBuf[i] & LIGHTS) && !atkHeavy[k]) { fgtBufT[i] = 0; fgtBeginCross(i, A_SWAY); break; }
            if (IS_HOLD(fgtCmd[i]) && fgtTrySpecial(i)) break;
            if (fgtAt[i] <= 2 && fgtCmd[i] != ATK_NONE && IS_CHARGE(fgtCmd[i]) && fgtTrySpecial(i)) break; // ボタンが方向より1フレーム早かった溜め技に替える
            if ((fgtIn[i] & HEAVIES) == HEAVIES && (fgtBuf[i] & HEAVIES) && atkHeavy[k] && k != N_BLAST) {
                fgtBufT[i] = 0; fgtLow[i] = 0; k = N_BLAST;
                fgtBegin(i, k);
            }
        }
        if (fgtAt[i] > fgtEnd[i]) { fgtFree(i); break; }
        if (IS_SPECIAL(k)) { fgtSpecial(i); break; }
        if (fgtLink(i)) break;
        fgtAtkPose(i);
        if (c == C_JIG) { // 回りながら進む技
            n = k == N_NHP && fgtAt[i] + 2 >= fgtHitOn[i] && fgtAt[i] < fgtHitOff[i] ? 24 : k == N_CHK && fgtAt[i] < fgtHitOn[i] ? 36 : 0;
            if (fgtLeft[i]) fgtX[i] -= n; else fgtX[i] += n;
        }
        if (c == C_RAIGA && k == N_CHK && fgtAt[i] + 3 >= fgtHitOn[i] && fgtAt[i] < fgtHitOff[i]) { // 滑り込む足払い
            if (fgtLeft[i]) fgtX[i] -= 40; else fgtX[i] += 40;
        }
        if (k == N_SHK && fgtTwo[i] && c != C_KAJI && fgtAt[i] >= fgtHitOn[i] + 5 && fgtAt[i] < fgtTwo[i]) { // 進みながらの2段蹴り（ハヌル、ミカド）
            if (fgtLeft[i]) fgtX[i] -= 32; else fgtX[i] += 32;
        }
        if (c == C_MIKADO && k == N_CHK && fgtAt[i] + 4 >= fgtHitOn[i] && fgtAt[i] < fgtHitOff[i]) { // 手をついて、足から滑り込む
            if (fgtLeft[i]) fgtX[i] -= 44; else fgtX[i] += 44;
        }
        if (c == C_GENSAI) { // 踏み込むライン飛ばしと、滑り込む足払い
            n = k == N_BLAST && fgtAt[i] + 8 >= fgtHitOn[i] && fgtAt[i] < fgtHitOn[i] + 4 ? 28 : k == N_CHK && fgtAt[i] + 3 >= fgtHitOn[i] && fgtAt[i] < fgtHitOff[i] ? 40 : 0;
            if (fgtLeft[i]) fgtX[i] -= n; else fgtX[i] += n;
        }
        break;
    case A_HURT:
    case A_BLOCK:
        fgtT[i]++;
        if (fgtT[i] > fgtStun[i]) { fgtNoThrow[i] = fgtAct[i] == A_HURT ? 2 : 1; fgtFree(i); }
        else if (fgtT[i] + 5 > fgtStun[i]) fgtPose[i] = fgtAct[i] == A_BLOCK ? (fgtLow[i] ? P_GUARDC : P_GUARD0) : fgtLow[i] ? P_HURTC0 : P_HURT0; // 起き直る
        break;
    case A_DOWN:
        if (fgtPose[i] == P_FALL && fgtH[i] <= 0 && fgtT[i] >= DOWN_FALL - 1) sndPlay(SFX_DOWN); // 床に着いた
        if (fgtT[i] < fgtDownEnd[i]) fgtT[i]++;
        if (fgtT[i] < DOWN_FALL) {
            if (fgtDownEnd[i] == THROW_DOWN) {
                fgtH[i] = thrFall[fgtT[i]]; fgtX[i] += fgtDrift[i];
                if (fgtT[i] == 14) sndPlay(SFX_DOWN);
                fgtPose[i] = fgtT[i] < 14 ? P_FALL : P_DOWN;
                break;
            }
            k = chrArcDown[fgtT[i]];
            fgtH[i] -= 3;
            if (fgtH[i] < k) fgtH[i] = k;
            fgtX[i] += fgtDrift[i];
            fgtPose[i] = fgtT[i] < 9 && fgtDownEnd[i] != THROW_DOWN ? P_FALL0 : P_FALL;
        } else if (fgtH[i] > 0) { // 高い所で倒された
            fgtT[i] = DOWN_FALL;
            fgtH[i] -= 5;
            if (fgtH[i] < 0) fgtH[i] = 0;
            fgtX[i] += fgtDrift[i];
        } else if (fgtDead[i]) { fgtPose[i] = P_DOWN; fgtT[i] = DOWN_FALL; }
        else if (fgtT[i] < fgtDownEnd[i] - DOWN_RISE) { fgtPose[i] = P_DOWN; fgtT[i]++; } // 倒れている間は2倍の速さで進めて、待つ時間を短くする
        else if (fgtT[i] < fgtDownEnd[i]) fgtPose[i] = fgtT[i] + 9 < fgtDownEnd[i] ? P_GETUP : fgtT[i] + 3 < fgtDownEnd[i] ? P_GETUP1 : P_SQUAT; // 手をつき、膝を立て、起きる
        else if (fgtDzOn[i]) { fgtAct[i] = A_DIZZY; fgtT[i] = 0; fgtCombo[i] = 0; fgtScale[i] = 0; fgtMash[i] = 0; fgtPose[i] = P_DIZZY0; }
        else { fgtNoThrow[i] = 17; fgtFree(i); }
        break;
    case A_DIZZY: // ふらつく。方向やボタンを押し続けると、最短で半分になる
        fgtT[i]++;
        if (fgtDzT[i]) {
            fgtDzT[i]--;
            if (fgtMash[i] && fgtDzT[i]) fgtDzT[i]--;
            fgtMash[i] = 0;
            fgtPose[i] = (fgtT[i] & 32) ? P_DIZZY1 : P_DIZZY0;
            if (fgtDzT[i] == 0) fgtT[i] = 0;
        } else { // 立ち直る
            fgtPose[i] = P_SQUAT;
            if (fgtT[i] > (fgtChar[i] == C_DOGAN || fgtChar[i] == C_AKEBI || fgtChar[i] == C_JIG || fgtChar[i] == C_GENSAI ? 19 : 10)) { fgtDzOn[i] = 0; fgtNoThrow[i] = 2; fgtFree(i); }
        }
        break;
    case A_AIRHIT: // 空中で当たると、飛ばされて足から降りる
        fgtT[i]++;
        fgtH[i] += fgtUp[i] - (fgtT[i] >> 2);
        fgtX[i] += fgtDrift[i];
        if (fgtT[i] > (fgtUp[i] << 2) - 5) fgtPose[i] = fgtT[i] > (fgtUp[i] << 3) - 10 ? P_JUMP2 : P_JUMP1; // 空中で立て直す
        if (fgtH[i] <= 0) { fgtH[i] = 0; fgtAct[i] = A_LAND; fgtT[i] = 0; fgtPose[i] = P_CROUCH; fgtNoThrow[i] = 9; }
        break;
    case A_SWAY:
        fgtT[i]++;
        if (fgtT[i] > SWAY) { fgtH[i] = 0; fgtLine[i] ^= 1; fgtDepth[i] = fgtLine[i] ? DEPTH : 0; fgtFree(i); break; }
        fgtH[i] = chrArcSway[fgtT[i] - 1];
        fgtCross(i, (fgtT[i] * 11) >> 4);
        fgtPose[i] = fgtT[i] < 8 ? P_JUMP0 : fgtT[i] < 17 ? P_JUMP1 : P_JUMP2;
        if (fgtChar[i] == C_AKEBI && fgtT[i] >= 2) fgtPose[i] = akeFlip[(fgtT[i] - 2) >> 1];
        break;
    case A_ROLL:
        fgtT[i]++;
        if (fgtT[i] > ROLL) { fgtLine[i] ^= 1; fgtDepth[i] = fgtLine[i] ? DEPTH : 0; fgtFree(i); break; }
        fgtCross(i, (fgtT[i] * 9) >> 4);
        fgtPose[i] = fgtRollPose[(fgtT[i] >> 2) & 3];
        break;
    case A_BACK:
        fgtT[i]++;
        if (fgtT[i] > BACK_END) { fgtFree(i); break; }
        if (fgtT[i] <= BACK_SAFE) { fgtH[i] = chrArcBack[fgtT[i] - 1]; fgtX[i] += fgtDrift[i]; if (fgtChar[i] == C_AKEBI) { fgtH[i] = 0; fgtPose[i] = akeBack[fgtT[i] >> 1]; } break; }
        fgtH[i] = 0; fgtPose[i] = P_SQUAT;
        fgtTrySpecial(i); // 着地の隙は、必殺技でキャンセルできる
        break;
    case A_LANE:
        fgtAt[i]++;
        k = fgtAtk[i];
        if (fgtAt[i] > fgtEnd[i]) { fgtFree(i); break; }
        if (fgtAt[i] < LANE_UP) break;
        n = fgtAt[i] - LANE_UP;
        c = atkHeavy[k] ? LANE_LAND_H : LANE_LAND_L;
        if (fgtAt[i] < c) {
            fgtH[i] = atkHeavy[k] ? chrArcLaneH[n] : chrArcLaneL[n];
            fgtCross(i, atkHeavy[k] ? (n * 6) >> 4 : (n * 10) >> 4);
            fgtX[i] += fgtDrift[i];
            if (n == (atkHeavy[k] ? 39 : 19)) fgtDrift[i] = 0; // 当たり始める前に、狙った位置に着く
            fgtPose[i] = fgtAt[i] + 5 < fgtHitOn[i] ? atkPose0[k] : fgtAt[i] < fgtHitOff[i] ? atkPose1[k] : atkPose2[k];
        } else if (fgtAt[i] == c) { fgtH[i] = 0; fgtLine[i] ^= 1; fgtDepth[i] = fgtLine[i] ? DEPTH : 0; fgtPose[i] = P_CROUCH; }
        break;
    case A_THROW:
        fgtThrow(i);
        break;
    }
    // ラインを移る動作でなければ、今いるラインへ寄せる（飛ばされたとき、途中で当たったとき）
    if (fgtAct[i] < A_SWAY || fgtAct[i] == A_DIZZY || fgtAct[i] == A_THROW || fgtAct[i] == A_BACK) {
        if (fgtLine[i]) { if (fgtDepth[i] < DEPTH) fgtDepth[i]++; }
        else if (fgtDepth[i] > 0) fgtDepth[i]--;
    }
}

void fgtClamp(u8 i)
{
    if (fgtX[i] < (EDGE << 4)) fgtX[i] = EDGE << 4;
    if (fgtX[i] > ((STAGE_W - EDGE) << 4)) fgtX[i] = (STAGE_W - EDGE) << 4;
}

void fgtPushBack(u8 i) // 当てられた方が下がる。端にいるなら、当てた方が下がる
{
    s16 v = fgtPush[i];
    u8 o = i ^ 1;
    if (fgtPushT[i] == 0) return;
    fgtPushT[i]--;
    if ((v < 0 && fgtX[i] <= (EDGE << 4)) || (v > 0 && fgtX[i] >= ((STAGE_W - EDGE) << 4))) {
        if (fgtH[o] == 0) fgtX[o] -= v;
    } else fgtX[i] += v;
}

// 無敵の種類（INV_…）。番号は技の経過フレーム（1から）
const u8 dodgeEnd[CHARS] = {24, 39, 23, 39, 22, 22, 23, 20, 20, 22, 29, 18, 21}; // 避け攻撃の上半身無敵。ドウガンとアケビは、当たり終わった後も続く

u8 fgtInv(u8 o)
{
    u8 k = fgtAtk[o], t = fgtAt[o], n;
    if (fgtDead[o]) return INV_ALL;
    if (fgtChar[o] == C_YAMATO && (fgtAct[o] == A_PREJUMP || fgtAct[o] == A_LAND || (fgtAct[o] == A_BACK && fgtT[o] > BACK_SAFE))) return INV_UPPER; // 跳ぶ前と着地は、低い攻撃だけが当たる
    switch (fgtAct[o]) {
    case A_LANE: return t < LANE_UP || fgtH[o] == 0 ? 0 : INV_ALL; // ライン攻撃どうしは fgtSafe() で通す
    case A_HURT:
    case A_BLOCK: return fgtT[o] == fgtStun[o] ? INV_ALL : 0; // 最後の1フレームは無敵
    case A_BACK: return fgtT[o] <= BACK_SAFE ? INV_ALL : 0;
    case A_ATTACK: break;
    default: return fgtAct[o] >= A_DOWN && fgtAct[o] != A_DIZZY ? INV_ALL : 0;
    }
    if (k == N_NHP && fgtChar[o] == C_JIG) return (t >= 7 && t <= 23) || (t >= 28 && t <= 33) ? INV_FOOT : 0;
    if (!IS_INV(k)) return 0; // 通常技に無敵はない
    n = t - fgtHitOn[o]; // 当たり始めからの長さ。前なら大きい数になる
    switch (k) {
    case N_WTL:
    case N_WTH: return t <= 3 ? INV_UPPER : 0;
    case N_FSUP: return t <= 4 ? INV_UPPER : 0;
    case N_MSB: return (msbStep[o] == 1 && t <= msbX[o] + 15) || (msbStep[o] == 2 && t <= fgtHitOn[o] + 1) ? INV_ALL : 0; // 壁に着いてから15フレーム
    case N_WBL: return t <= 27 ? INV_ALL : 0;
    case N_WBH: return t <= 31 ? INV_ALL : 0;
    case N_SUL: return t >= 5 && t <= 16 ? INV_ALL : 0;
    case N_SUH: return t >= 5 && t <= 28 ? INV_ALL : 0;
    case N_OSUP: return t <= 10 ? INV_ALL : 0;
    case N_AXL: return t >= 13 && t <= 24 ? INV_FOOT : 0;
    case N_AXH: return t >= 17 && t <= 32 ? INV_FOOT : 0;
    case N_ACL: return t <= 14 ? INV_ALL : t >= 49 ? INV_UPPER : 0;
    case N_ACH: return t <= 16 ? INV_ALL : t >= 58 ? INV_UPPER : 0;
    case N_FKL: return t >= 45 ? INV_UPPER : 0;
    case N_FKH: return t >= 56 ? INV_UPPER : 0;
    case N_TSUP: return (t >= 21 && t <= 23) || t >= 64 ? INV_UPPER : 0;
    case N_UL: return t <= 24 ? INV_HIT : 0;
    case N_UH: return t <= 25 ? INV_HIT : 0;
    case N_KL: return t <= 37 ? INV_HIT : 0;
    case N_KH: return t <= 47 ? INV_HIT : 0;
    case N_BL: return t <= 12 ? INV_HIT : 0;
    case N_BH: return t <= 14 ? INV_HIT : 0;
    case N_WL: return t <= 18 ? INV_ALL : 0;
    case N_WH: return t <= 24 ? INV_ALL : 0;
    case N_ML: return t >= 7 && t <= 18 ? INV_FOOT : 0;
    case N_MH: return t >= 11 && t <= 28 ? INV_FOOT : 0;
    case N_OL: return t <= 12 ? INV_HIT : 0;
    case N_OH: return t <= 14 ? INV_HIT : 0;
    case N_SPL: return fgtDone[o] ? 0 : t <= 5 ? INV_ALL : t <= 35 ? INV_FOOT : 0;
    case N_DVL: return t <= 5 ? INV_UPPER : 0;
    case N_DVH: return t <= 7 ? INV_UPPER : 0;
    case N_BSL: return t <= 33 ? INV_ALL : 0;
    case N_BSH: return t <= 41 ? INV_ALL : 0;
    case N_HSUP: return t < 3 ? INV_ALL : t <= 34 ? INV_FOOT : 0;
    case N_ZL:
    case N_ZH: return t <= 15 ? INV_ALL : 0;
    case N_DKL: return t <= 11 ? INV_ALL : 0; // 後は、宙に浮いているので、低い技が当たらない
    case N_RH: return t <= 25 ? INV_ALL : t < fgtHitOff[o] ? INV_UPPER : 0;
    case N_DH: return t < 11 || t > 19 ? 0 : t <= 14 ? INV_ALL : INV_UPPER;
    case N_ASUP: return n < 5 ? INV_ALL : n < 10 ? INV_UPPER : 0;
    case N_EL: return n >= 4 && n < 12 ? INV_FOOT : 0;
    case N_EH: return t <= 12 ? INV_ALL : n < 14 ? INV_FOOT : 0;
    case N_BLAST: if (fgtChar[o] == C_JIG) return t >= (fgtLine[o] ? 10 : 6) && t <= 18 ? INV_FOOT : 0;
        return fgtChar[o] == C_KAI && t >= 4 && t <= (fgtLine[o] ? 30 : 32) ? INV_FOOT : 0;
    case N_DODGE: return t <= dodgeEnd[fgtChar[o]] || (fgtChar[o] == C_MISAKI && t >= 32) ? INV_DODGE : 0;
    }
    return 0;
}

u8 fgtSafe(u8 o, u8 k) // o に、技 k が当たらない状態なら1
{
    u8 v = fgtInv(o);
    if (v == 0) return 0;
    if (k == N_DUB && fgtAct[o] == A_DOWN && fgtH[o] > 8 && fgtDead[o] == 0) return 0; // 1段目で浮いた相手に、2段目が続けて当たる
    if (fgtAct[o] == A_LANE && fgtDead[o] == 0) return !IS_LANE(k);
    if (IS_SHOT(k)) return (v & INV_SHOT) || ((v & (INV_UPPER | INV_DODGE)) && !IS_CRAWL(k));
    if (v & INV_HIT) return 1;
    if (v & INV_UPPER) return k != N_DODGE && atkHigh[k] > 30; // 低い攻撃と避け攻撃だけが当たる
    if (v & INV_FOOT) return atkHigh[k] <= 10;
    return 0; // INV_DODGE の打撃は、体の高さで決める
}

#define SMALLER(v) v -= v >> 3 // 奥のラインの大きさ（7/8）。奥の絵の縮小率と同じ

// 篝火の段階: 0 前の腕、1 頭上の腕、2 背を向けて回る（当たらない）、3 後ろの炎、4 前の低い炎、5 前の高い炎
// 12から: 昇り渦 0 低く振る腕、1 前と後ろ、2 両側の高い所、3 後ろの高い所。16から: 弧月脚 足が上、水平、足が下。19から: 双月乱脚。22から: 天突き膝 低い膝、高い膝、跳ぶ体。25から: 跳ね波 胴への突き、突き上げ。27から: 三日月落とし 高い足、振り下ろした足。29から: 天馬蹴り 前の足、真上の足
const u8 dncEnd[] = {2, 4, 8, 12, 16, 20,  2, 4, 9, 14, 19, 26,  3, 7, 12, 99,  0, 0, 0,  0, 0, 0,  0, 0, 0,  0, 0,  0, 0,  0, 0,  0, 0, 0};
const s8 dncFrom[] = {-8, -20, 0, -46, 4, 10,  -8, -20, 0, -52, 4, 10,  -4, -30, -34, -30,  4, 4, 0,  -10, -10, -10,  -4, -4, -14,  -4, -8,  -4, 0,  -4, -8,  -38, -14, 0}; // 体の中心から、当たる範囲の後ろの端と前の端
const s8 dncTo[] = {34, 2, 0, 6, 62, 66,  34, 2, 0, 6, 71, 71,  34, 32, 34, 24,  40, 42, 38,  42, 44, 40,  32, 34, 30,  36, 24,  40, 42,  34, 28,  -4, 18, 35};
const u8 dncLow[] = {40, 44, 0, 31, 16, 20,  40, 44, 0, 31, 16, 20,  0, 32, 46, 32,  34, 20, 2,  20, 12, 0,  16, 34, 30,  16, 44,  30, 2,  16, 36,  30, 22, 14};
const u8 dncHigh[] = {70, 82, 0, 52, 48, 54,  70, 82, 0, 52, 48, 54,  48, 80, 82, 80,  58, 44, 34,  64, 52, 44,  46, 66, 80,  52, 88,  72, 48,  66, 84,  58, 76, 66};

u8 fgtDance(u8 i) // 表の添字（強は6から）
{
    u8 k = fgtAtk[i], n = k == N_EH ? 6 : 0, t = fgtAt[i] - fgtHitOn[i];
    if (IS_FLY(k)) { // 時間を3つに分ける
        n = k == N_ZL ? 10 : k == N_ZH ? 16 : 14;
        n = t < n ? 16 : t < n + n ? 17 : 18;
        return n;
    }
    if (k == N_BL || k == N_BH) return t < 3 ? 25 : 26;
    if (k == N_CSL) return t < 6 ? 31 : t < 12 ? 32 : 33;
    if (k == N_CSH) return t < 8 ? 31 : t < 16 ? 32 : 33;
    if (IS_QUICK(k)) return (k <= N_MH ? 27 : 29) + (t >= 4);
    if (k == N_KL || k == N_KH) return t < 4 ? 22 : t < 8 ? 23 : 24;
    if (k == N_WL || k == N_WH) {
        if (k == N_WH) t -= t >> 2; // 強はゆっくり回る
        n = 12;
    }
    while (n != 5 && n != 11 && n != 15 && t >= dncEnd[n]) n++;
    return n;
}

// 判定の箱。当たり判定と、デバッグ表示（video.c）が同じ値を使う
const u8 poleLen[24] = { // 当たり始めからのフレーム（3で止まる）と、当たり終わりからのフレーム。8つずつ、弱い棹突き、強い棹突き、雀打ち
    38, 57, 76, 76, 76, 57, 38, 19, 68, 102, 136, 136, 136, 102, 68, 34, 20, 30, 40, 40, 40, 30, 20, 10};

u8 fgtPole(u8 i) // カジの棹が、ふだんより何ドット伸びているか。棹突きは継ぎ竿のように、強は画面の端の近くまで。雀打ちは斜め上へ1節
{
    u8 k = fgtAtk[i], t;
    if (k < N_THL || k > N_SRH || fgtAct[i] != A_ATTACK) return 0;
    t = fgtAt[i];
    if (t < fgtHitOn[i]) return 0;
    if (t < fgtHitOff[i]) { t -= fgtHitOn[i]; if (t > 3) t = 3; }
    else { t -= fgtHitOff[i]; t >>= 1; if (t > 3) return 0; t += 4; }
    if (k == N_THH) t += 8; else if (k != N_THL) t += 16;
    return poleLen[t];
}

s16 boxFrom[2], boxTo[2], boxLow[2], boxHigh[2]; // 攻撃: 体の中心から前へ（後ろの端、前の端）、足元の線からの高さ
s16 hurtLow, hurtHigh;

// 避け攻撃の高さ（下、上）。絵の拳や足の高さに合わせた
const u8 duckBox[CHARS * 2] = {40, 70, 39, 73, 36, 58, 42, 70, 38, 60, 36, 62, 38, 66, 30, 54, 32, 64, 40, 74, 38, 62, 36, 68, 44, 85};

u8 fgtAtkBox(u8 i) // i の技が今当たる範囲。箱の数を返す（当たらないなら0）
{
    u8 o = i ^ 1, k = fgtAtk[i], c = fgtChar[i], t, count = 1;
    u16 n;
    s16 half = fgtHalf(o), to;
    if (k == ATK_NONE || IS_CATCH(k) || IS_SHOT(k) || IS_RUN(k) || fgtAt[i] < fgtHitOn[i] || fgtAt[i] >= fgtHitOff[i]) return 0;
    if (k == N_SHK && fgtTwo[i] && fgtAt[i] >= fgtHitOn[i] + 7 && fgtLate[i] == 0) return 0; // 1段目と2段目の間
    n = atkBase[c] + k;
    to = atkReach[n];
    boxFrom[0] = half - 8;
    boxLow[0] = atkLow[k]; boxHigh[0] = atkHigh[k];
    if (k >= N_JLP) if (k == N_DODGE) { t = c << 1; boxLow[0] = duckBox[t]; boxHigh[0] = duckBox[t + 1]; goto reach; }
    else if (IS_AIR(k)) { // ジャンプ攻撃。地上の通常技は、比較1回で抜ける
        n = k < N_VLP ? k - N_JLP : k - (N_VLP - 4);
        n = ((u16)c << 4) + (n << 1);
        t = airBox[n + 1];
        if (t) {
            boxHigh[0] = t; boxLow[0] = airBox[n];
            if (c == C_BALDUR && k == N_JLP) boxFrom[0] = -17; // 体ごとぶつかる
            goto reach;
        }
    }
    if (IS_BIG(c)) { // 大きい3人。いちばん先に調べる（後ろに置くと処理落ちする）
        n = k; if (c != C_BALDUR) n += c == C_DOGAN ? ATKS * 2 : ATKS;
        boxLow[0] = bigLow[n]; boxHigh[0] = bigHigh[n];
        if (k == N_SHK && fgtLate[i]) { boxLow[0] = 40; boxHigh[0] = 74; } // ミカドの2発目は高い蹴り
        if (k == N_FBR) { if (fgtAt[i] < fgtHitOn[i] + 6) to -= 36; goto reach; } // 炎は、だんだん大きくなる
        if (IS_SUN(k)) { boxFrom[0] = -30; goto reach; } // 三日月は背中の側へも抜ける。跳び越しても続けて当たる
        if (IS_CRACK(k)) goto reach; // 気破は、光の柱も描いて重いので、関係のない判断を飛ばす
        if (c == C_BALDUR) {
            if (k == N_JLP || k == N_JHP) boxFrom[0] = -17; // 体ごとぶつかる。後ろにも当たる
            else if (IS_AXE(k)) { if (fgtAt[i] < fgtHitOn[i] + (k == N_AXL ? 7 : 13)) { boxLow[0] = 21; boxHigh[0] = 85; } else { boxLow[0] = 0; boxHigh[0] = 51; } } // 高く上げた足 → 振り下ろした足
        }
    }
    else if (c < C_HANUL) { if (IS_LITTLE(c)) { boxLow[0] = lilLow[k]; boxHigh[0] = lilHigh[k]; } else if (k == N_VHP && c == C_AKEBI) { boxLow[0] = 20; boxHigh[0] = 50; } }
    else if (c == C_HANUL) { // 強パンチと弱キックも高い蹴り
        if (k == N_SLK || k == N_SHP) { boxLow[0] = 36; boxHigh[0] = k == N_SHP && fgtLate[i] == 0 ? 84 : 62; } // 強Pの1段目は、頭より上まで届く蹴り上げ。足先が下りて、2段目は水平
        else if (k == N_NHK) boxLow[0] = 36;
        else if (k == N_CHP) { boxLow[0] = 20; boxHigh[0] = 52; } // 両手をついた後ろ蹴り
        else if (k == N_CHK) { boxLow[0] = 8; boxHigh[0] = 34; }
        else if (k == N_JLK || k == N_JHP) boxHigh[0] = 66; // 高い蹴り上げ
    }
    else if (c == C_JIG) {
        t = fgtAt[i] - fgtHitOn[i];
        if (k == N_NHP) { if (t >= 4 && t < 19) return 0; boxLow[0] = 12; boxHigh[0] = 58; } // 1回転の間は当たらない
        else if (k == N_SHK) { boxLow[0] = 20; boxHigh[0] = 56; } // 倒立して回す足
        else if (k == N_SLP) boxHigh[0] = 66;
        else if (k == N_CHP) { boxLow[0] = 24; if (fgtLate[i] == 0) boxHigh[0] = 56; }
        else if (k == N_NHK) { boxLow[0] = 34; boxHigh[0] = 82; }
        else if (k == N_NLK) { boxLow[0] = 8; boxHigh[0] = 30; }
    }
    else if (c == C_GENSAI) { // 体が小さい分だけ低い
        if (k == N_SLK || k == N_NLK || k == N_SHK || k == N_NHK) { boxLow[0] = 21; boxHigh[0] = 45; }
        else if (k == N_CLK || k == N_CHK) boxHigh[0] = 11;
        else if (k == N_BLAST) boxHigh[0] = 57;
    }
    else if (c == C_YAMATO) { // 高い蹴りと、低い蹴り
        if (k == N_SLK || k == N_SHK || k == N_NHK) { boxLow[0] = 36; boxHigh[0] = 66; }
        else if (k == N_NLK) { boxLow[0] = 8; boxHigh[0] = 34; }
        else if (k == N_CHP) { boxLow[0] = 20; boxHigh[0] = 80; }
    }
    else if (c == C_KAJI) { // 棹の高さ
        if (k >= N_WTL && k <= N_FSUP) { // 必殺技は先に調べる（下の比較を通ると、当たったフレームが処理落ちする）
            if (k == N_THL || k == N_THH) to = 64 + fgtPole(i); // 棹の先まで
            else if (IS_BIRD(k)) boxFrom[0] = -26; // 体ごと落ちるので、背中の側にも当たる
            else if (k < N_THL || k == N_FSUP) boxFrom[0] = -14; // 回る棹は、背中の側にも届く
            else { // 雀打ち。斜め上へ伸びた棹の先
                count = 2; t = fgtPole(i);
                boxFrom[1] = 36; boxTo[1] = 44 + t; boxLow[1] = 78; boxHigh[1] = 94 + t;
                if (fgtLine[i]) { SMALLER(boxTo[1]); SMALLER(boxLow[1]); SMALLER(boxHigh[1]); }
            }
        }
        else if (k == N_SLP || k == N_NLP) { boxLow[0] = 38; boxHigh[0] = 52; }
        else if (k == N_SLK || k == N_SHK) { boxLow[0] = 36; boxHigh[0] = 66; }
        else if (k == N_SHP) { boxLow[0] = 28; boxHigh[0] = 76; }
        else if (k == N_CLP) { boxLow[0] = 16; boxHigh[0] = 32; }
        else if (k == N_CHP) { boxLow[0] = 30; boxHigh[0] = 104; } // 真上への突き
        else if (k == N_CHK) boxHigh[0] = 14;
        else if (k == N_BLAST) { boxLow[0] = 36; boxHigh[0] = 64; }
        else if (k == N_NHP) { boxLow[0] = 30; boxHigh[0] = 82; }
        else if (k == N_NLK) { boxLow[0] = 8; boxHigh[0] = 34; }
        else if (k == N_NHK) { boxLow[0] = 24; boxHigh[0] = 58; } // 膝
        else if (k == N_JLP || k == N_JHP || k == N_VLP || k == N_VHP) boxLow[0] = 6;
    }
    if (c < C_BALDUR && (k < N_JLP || k >= N_NLP) && k <= N_NHK && c != C_DOGAN) {
        n = k < N_JLP ? k : k - (N_NLP - 8);
        n = ownRow[c] + (n << 1); // 掛け算は遅いので、行の始まりは表から
        t = ownBox[n + 1];
        if (t) { boxHigh[0] = t; boxLow[0] = ownBox[n]; }
    }
    else if (k == N_KSUP) { t = fgtAt[i] - fgtHitOn[i]; if (t < 4) boxHigh[0] = 32; else if (t < 8) boxHigh[0] = 62; } // 風の柱は、下から伸びる
    if (k > N_BLAST) if (IS_PARTS(k)) { // 通常技は、比較1回で抜ける
        n = fgtDance(i);
        if (k == N_SSUP) n += 3; // 気の分だけ広い
        if (dncHigh[n] == 0) return 0;
        boxLow[0] = dncLow[n]; boxHigh[0] = dncHigh[n];
        boxFrom[0] = dncFrom[n]; to = dncTo[n];
    }
reach:
    if (fgtLine[i] && fgtLine[o]) { to += half; SMALLER(to); to -= half; }
    boxTo[0] = to;
    if (IS_LANE(k)) { boxFrom[0] = -to; return 1; } // 跳び込みは左右どちら側でも当たる。高さは地面から
    if (k == N_UL || k == N_UH) { // 昇旋脚は、広げた腕と、上へ伸びた足（腕より前へ届かない）の2か所
        count = 2;
        boxHigh[0] = 28; boxLow[1] = 50; boxHigh[1] = 82;
        boxFrom[1] = boxFrom[0]; boxTo[1] = to - 10;
        if (fgtLine[i]) { SMALLER(boxLow[1]); SMALLER(boxHigh[1]); }
        boxLow[1] += fgtH[i]; boxHigh[1] += fgtH[i];
    }
    if (fgtLine[i]) { SMALLER(boxLow[0]); SMALLER(boxHigh[0]); }
    boxLow[0] += fgtH[i]; boxHigh[0] += fgtH[i];
    return count;
}

u8 fgtHalf(u8 o) // 体の中心から、攻撃が当たる端まで。ゲンサイの前蹴りは、体を引いて打つ
{
    u8 k = fgtAtk[o];
    if (fgtChar[o] == C_GENSAI && fgtAct[o] == A_ATTACK && (k == N_SLK || k == N_NLK || k == N_SHK || k == N_NHK || ((k == N_STL || k == N_STH) && fgtAt[o] < fgtHitOn[o]))) return 4;
    return chrHalf[fgtChar[o]];
}

u8 fgtFlat(u8 o) // 寝そべる蹴り（ゲンサイの2つ、ライガの滑り込み、ソウマの弱）が当たる間。体がとても低く、高い技や、浮いて飛ぶ飛び道具の下をくぐる
{
    u8 c = fgtChar[o], k = fgtAtk[o];
    if (k != N_CHK && k != N_CLK) return 0;
    if (c != C_GENSAI && (c != C_RAIGA || k != N_CHK) && (c != C_SOMA || k != N_CLK)) return 0;
    return fgtAt[o] >= fgtHitOn[o] && fgtAt[o] < fgtHitOff[o];
}

void fgtHurtBox(u8 o, u8 k) // o の体の、技 k が当たる高さ。横は中心から chrHalf
{
    u8 c = fgtChar[o];
    hurtLow = fgtH[o];
    if (fgtLow[o]) {
        hurtHigh = chrLow[c];
        if (IS_LANE(k) && hurtHigh > 50) hurtHigh = 50; // ライン攻撃のパンチは、しゃがんだ大きい人にも当たらない
        if (fgtFlat(o) && k != N_EL) hurtHigh = 23; // 炎は下をくぐれない（弱の篝火のほかは、床の近くまで届く）
    }
    else hurtHigh = chrTall[c];
    if (fgtAtk[o] != ATK_NONE && fgtH[o] == 0) { u8 t = chrTop[vidRow[c] + fgtPose[o]]; if (t < hurtHigh) hurtHigh = t; } // 体を低くする技の間は、絵の高さまで。毎回調べると処理落ちする
    if (fgtInv(o) & INV_DODGE) hurtHigh = k == N_LLK ? 30 : 18; // 足元だけに当たる。弱キックのライン攻撃は避けられない
    if (fgtLine[o]) SMALLER(hurtHigh);
    hurtHigh += hurtLow;
    if (hurtLow > 0 && fgtLow[o] == 0) { hurtLow += 10; hurtHigh -= 6; }
}

u8 fgtLimb(u8 o) // o が伸ばしている足（遠い弱K、強K、しゃがみ強K）の、攻撃が当たる長さ。0は、伸ばしていない。高さは boxLow[0]、boxHigh[0]
{
    u8 k = fgtAtk[o];
    if (k != N_SLK && k != N_SHK && k != N_CHK) return 0;
    if (fgtAt[o] < fgtHitOn[o] || fgtAt[o] >= fgtHitOff[o]) return 0;
    if (fgtAtkBox(o) == 0) return 0;
    return (u8)boxTo[0] >> 1;
}

u8 fgtTouch(u8 i) // i の技が、今のフレームで相手に当たるか
{
    u8 o = i ^ 1, k = fgtAtk[i], n, meet;
    s16 d, half;
    if (k != ATK_NONE && fgtTwo[i] && fgtLate[i] == 0 && fgtAt[i] >= fgtTwo[i]) { fgtLate[i] = 1; fgtDone[i] = 0; } // 2段目
    if (k == ATK_NONE || fgtDone[i] || fgtAt[i] < fgtHitOn[i] || fgtAt[i] >= fgtHitOff[i]) return 0; // 軽い判定から先に
    // 無敵の間の必殺技は、半分より近くまで来たライン攻撃を、空中で迎え撃つ
    meet = IS_SPECIAL(k) && fgtComing(i) && fgtApart() == 0 && (fgtInv(i) & INV_HIT);
    if (meet == 0 && fgtSafe(o, k)) return 0;
    // 同じラインの相手だけに当たる。ライン攻撃は、移る先のラインに当たる
    if (IS_LANE(k)) { if (fgtLine[i] == fgtLine[o]) return 0; }
    else if (meet == 0 && fgtLine[i] != fgtLine[o]) return 0;
    n = fgtAtkBox(i);
    if (n == 0) return 0;
    fgtMid[i] = (boxLow[0] + boxHigh[0]) >> 1;
    d = fgtX[o] - fgtX[i];
    if (fgtLeft[i]) d = -d;
    d >>= 4;
    half = fgtHalf(o);
    if (fgtAct[o] == A_LANE || (fgtSky[i] && fgtH[o] == 0)) { // 高さは見ない。蒼天百蹴の締めは、しゃがんだ小さい人にも最後まで当てる
        while (n) { n--; if (d + half >= boxFrom[n] && d - half <= boxTo[n]) return 1; }
        return 0;
    }
    fgtHurtBox(o, k);
    while (n) {
        n--;
        if (d + half >= boxFrom[n] && d - half <= boxTo[n] && boxLow[n] <= hurtHigh && boxHigh[n] >= hurtLow) return 1;
    }
    // 伸ばした足にも当たる。相手がこちらを向いているときだけ
    k = fgtAtk[o];
    if (k != N_SLK && k != N_SHK && k != N_CHK) return 0;
    if (d < 0 || fgtLeft[o] == fgtLeft[i] || fgtAt[o] < fgtHitOn[o] || fgtAt[o] >= fgtHitOff[o]) return 0;
    if (fgtInv(o)) return 0;
    half = boxTo[0]; hurtLow = boxLow[0]; hurtHigh = boxHigh[0];
    n = fgtLimb(o);
    return n && d - n <= half && hurtLow <= boxHigh[0] && hurtHigh >= boxLow[0];
}

u8 prjHalf(u8 i) { return prjAtk[i] == N_BGB ? 20 : prjAtk[i] == N_RSUP || IS_WAVE(prjAtk[i]) ? 15 : prjAtk[i] == N_FRG ? 33 : prjAtk[i] == N_STL || prjAtk[i] == N_STH ? 8 : 10; }
u8 prjTop(u8 i) // これより高く跳べば越えられる
{
    if (IS_DROP(prjAtk[i])) return (prjH[i] >> 4) + 10;
    if (prjAtk[i] == N_BGB) return 60;
    if (prjAtk[i] == N_RSUP) return 200; // 背が高いので、跳び越せない
    if (prjAtk[i] == N_LBL || prjAtk[i] == N_LBH) return 30;
    if (IS_HIGHBALL(prjAtk[i]) || prjAtk[i] == N_FRG) return 66;
    if (IS_WAVE(prjAtk[i])) return 66; // 背丈ほどある。跳ぶ頂点の近くでしか越えられず、ドウガンは越えられない
    if (prjAtk[i] == N_TL || prjAtk[i] == N_TH) return 54; // 砂走りの竜巻は背が高い
    return prjAtk[i] == N_FL || prjAtk[i] == N_FH || IS_GROUND(prjAtk[i]) ? 32 : 46; // 風牙弾は地面を走る
}

u8 prjLow(u8 i) { u8 h; if (!IS_DROP(prjAtk[i])) return 0; h = prjH[i] >> 4; return h > 10 ? h - 10 : 0; }

u8 prjTouch(u8 i) // i の飛び道具が当たるか
{
    u8 o = i ^ 1;
    s16 d;
    if (prjOn[i] == 0 || prjLine[i] != fgtLine[o] || fgtSafe(o, prjAtk[i])) return 0;
    if (IS_HIGHBALL(prjAtk[i]) && fgtLow[o] && fgtH[o] == 0) { // 高い砲弾（床から53〜82ドット）は、しゃがめば頭の上を通る。大きい3人は、しゃがんでも頭（60ドット以上）が触れる
        if (!IS_BIG(fgtChar[o])) return 0;
        if (fgtChar[o] != C_DOGAN && (fgtPose[o] == P_CHK || (fgtPose[o] == P_CHK2 && fgtChar[o] == C_MIKADO))) return 0; // 絵が砲弾より低いコマ（バルドルは47、ミカドは41と47ドット）
    }
    if (IS_MIDBALL(prjAtk[i]) && fgtFlat(o)) return 0; // 地を這うもの、低い砲弾、背の高い竜巻や波には当たる
    d = (fgtX[o] - prjX[i]) >> 4;
    if (prjLeft[i]) d = -d;
    if (d < -4) return 0; // 体の中心を通り過ぎたら当たらない
    if (d < 0) d = -d;
    if (d > prjHalf(i) + fgtHalf(o)) return 0;
    if (IS_DROP(prjAtk[i])) { fgtHurtBox(o, prjAtk[i]); return hurtHigh >= prjLow(i) && hurtLow <= prjTop(i); }
    return fgtH[o] < prjTop(i);
}

void prjBreak(u8 i, s16 x);

void prjMove(u8 i)
{
    s16 v;
    if (prjOn[i] == 0) return;
    switch (prjAtk[i]) {
    case N_FH: v = 80; break;
    case N_AFL: // 弱は45度、強は浅く速く
    case N_AFH:
        v = prjAtk[i] == N_AFL ? 48 : 76;
        if (prjOn[i] == 2) { prjH[i] -= prjAtk[i] == N_AFL ? 48 : 44; if (prjH[i] < (6 << 4)) { prjBreak(i, prjX[i] >> 4); return; } } // 床で消える
        break;
    case N_BGB: v = 72; break;
    case N_PL: v = 56; break;
    case N_PH: v = 64; break;
    case N_NL: v = 56; break;
    case N_NH: v = 88; break;
    case N_CL: v = 52; break;
    case N_CH: v = 76; break;
    case N_TL: v = 44; break;
    case N_TH: v = 68; break;
    case N_PWL: v = 60; break;
    case N_PWH: v = 84; break;
    case N_BIG: v = 72; break;
    case N_HBL: v = 56; break;
    case N_LBL: v = 56; break;
    case N_HBH: v = 80; break;
    case N_LBH: v = 80; break;
    case N_BSUP: v = 88; break;
    case N_FRG: v = 72; break;
    case N_GRL: v = 60; break;
    case N_GRH: v = 72; break;
    case N_STL: v = 48; break;
    case N_STH: v = 80; break;
    case N_RSUP: v = 24; break; // 壁になって、少しずつ進む
    default: v = 48;
    }
    if (prjOn[i] == 1) { prjOn[i] = 2; return; } // 出たフレームは動かない
    if (prjT[i]) { prjT[i]--; if (prjT[i] == 0) { prjOn[i] = 0; return; } }
    if (prjLeft[i]) prjX[i] -= v; else prjX[i] += v;
    v = (prjX[i] >> 4) - vidCam;
    if (v < -16 || v > 272) prjOn[i] = 0; // 画面の外で消える
}

void prjBreak(u8 i, s16 x) // i の飛び道具が、画面の横位置 x で打ち消される
{
    prjOn[i] = 0;
    fgtSparkT = SPARK_TIME; fgtSparkBlock = 0;
    fgtSparkX = x; fgtSparkY = (prjLine[i] ? DEPTH : 0) + (prjTop(i) > 60 ? 40 : prjTop(i) - 16);
    sndPlay(SFX_HIT2);
}

void prjClash(void) // 飛び道具どうしの相殺。同じ強さなら両方、違えば弱い方だけが消える（ふつう < 大山気弾 < 超必殺技）
{
    s16 d;
    u8 a, b;
    if (prjOn[0] == 0 || prjOn[1] == 0 || prjLine[0] != prjLine[1]) return;
    d = (prjX[0] - prjX[1]) >> 4;
    if (d < 0) d = -d;
    if (d > prjHalf(0) + prjHalf(1) || prjLow(0) > prjTop(1) || prjLow(1) > prjTop(0)) return;
    d = (prjX[0] + prjX[1]) >> 5;
    a = PRJ_RANK(prjAtk[0]); b = PRJ_RANK(prjAtk[1]);
    if (a <= b) prjBreak(0, d);
    if (b <= a) prjBreak(1, d);
}

void prjBurst(u8 i) // i の炎や気が、相手の飛び道具を消す。技は止まらず、そのまま当たる
{
    u8 o = i ^ 1, k = fgtAtk[i], n;
    s16 d;
    if (prjOn[o] == 0 || k == ATK_NONE || !IS_BURST(k)) return; // 軽い判定から先に
    if (prjLine[o] != fgtLine[i]) return;
    if (PRJ_RANK(prjAtk[o]) && !IS_SUPER(k)) return; // 大砂嵐と大山気弾は、超必殺技でなければ消せない
    if (fgtAtkBox(i) == 0) return;
    if (IS_DANCE(k)) { n = fgtDance(i); if (n < 3 || (n > 5 && n < 9)) return; } // 篝火は、炎が出ている間だけ。炎の高さは問わない
    else if (boxLow[0] > prjTop(o) || boxHigh[0] < prjLow(o)) return;
    d = prjX[o] - fgtX[i];
    if (fgtLeft[i]) d = -d;
    d >>= 4;
    n = prjHalf(o);
    if (d + n >= boxFrom[0] && d - n <= boxTo[0]) prjBreak(o, prjX[o] >> 4);
}

void fgtTake(u8 o, u8 k, u8 prj) // o が相手の技 k を受ける。prj = 飛び道具に当たった
{
    u8 i = o ^ 1;
    u16 n = atkBase[fgtChar[i]] + k;
    u8 lv = atkLevel[k], heavy = atkHeavy[k], rest, block, a;
    u16 back = fgtLeft[o] ? KEY_RIGHT : KEY_LEFT;
    s16 stun, v;
    u8 dmg = atkDamage[n];
    if (IS_SUN(k) && fgtHits[i] == atkHits[k]) { // 日輪落とし。近ければ続けて当たり、先の方なら1回で全部の威力
        v = fgtX[o] - fgtX[i]; if (v < 0) v = -v;
        if (v > (68 << 4)) { fgtHits[i] = 1; dmg = k == N_SUL ? dmg << 1 : dmg * 3; }
    }
    if (prj) prjOn[i] = 0;
    else { fgtDone[i] = 1; fgtHits[i]--; fgtNext[i] = fgtAt[i] + (IS_SUN(k) ? 3 : IS_QUICK(k) || k == N_DVL || k == N_DVH || IS_HEEL(k) ? 4 : k == N_BSL || k == N_BSH || IS_CLIMB(k) || k == N_FST ? 5 : MULTI); }
    if (IS_SPIN(k)) fgtAt[i] = fgtEnd[i] - SPIN_BACK; // 跳ね返って、決まった長さの後に動ける
    fgtFront = i; fgtGuardT[o] = 0;
    block = 0;
    if ((fgtIn[o] & back) && (fgtAct[o] == A_FREE || fgtAct[o] == A_CROUCH || fgtAct[o] == A_BLOCK)) {
        if (fgtIn[o] & KEY_DOWN) block = lv != LV_MID;
        else block = lv != LV_LOW;
    }
    if (k == N_DVH && !block) fgtHits[i] = 0; // 強は、当たれば1回で倒す。防がれると2回
    if (fgtChar[i] == C_JIG && (k == N_SHK || k == N_DODGE) && !prj) block = (fgtIn[o] & KEY_DOWN) ? block : 0; // 足元を回す蹴りは、しゃがまないと防げない
    if (k == N_DKH) dmg = kickPow[fgtKick[i]];
    if (k == N_FBR) { fgtHitOff[i] = fgtAt[i] + 1; fgtEnd[i] = fgtAt[i] + 17; } // 当たるか防がれたら、吹き終わる
    if (k == N_OSUP) {
        if (!block && fgtH[o] == 0 && fgtAct[o] != A_LANE && fgtAct[i] == A_ATTACK) { // 八方乱れ: 防がれなければ、つかまえて連打する
            fgtBeginThrow(i);
            fgtAtk[i] = N_OSUP; fgtHitOn[i] = 0; fgtHitOff[i] = 0;
            return;
        }
        if (!block) dmg >>= 2; // 跳んでいる相手は、はね飛ばすだけ
        fgtAt[i] = fgtHitOff[i];
    }
    if (IS_CRACK(k) && !block && fgtH[o] == 0 && fgtAct[o] != A_LANE && fgtAct[i] == A_ATTACK) { // 気破: 防がれなければ、つかんで投げる。跳んでいる相手は、はね飛ばすだけ
        fgtBeginThrow(i);
        fgtAtk[i] = k; fgtHitOn[i] = 0; fgtHitOff[i] = 0; fgtPose[i] = P_BLAST; fgtPose[o] = P_HURT;
        fgtCombo[o]++; fgtStop = 8; sndPlay(SFX_HIT);
        return;
    }
    v = fgtX[o] - fgtX[i];
    if (prj) v = 0;
    a = prj ? prjLeft[i] : fgtLeft[i];
    if (v == 0) v = a ? -1 : 1;
    // 残りの動けない長さ + 有利フレーム = 受けた側の動けない長さ
    rest = IS_AIR(k) ? 0 : atkEnd[n] - atkStart[n];
    if (IS_SPECIAL(k)) rest = prj || IS_DIVE(k) ? 0 : fgtEnd[i] - fgtAt[i];
    if (!prj && fgtLate[i] && k != N_NHP) rest = fgtEnd[i] - fgtTwo[i];
    if (IS_FLYKICK(k)) rest = 0; // 2段目は、当たれば防げ、防がれればつながる
    if (k == N_HSUP) rest = 30; // 次の蹴りか、締めの天馬蹴りが来るまで
    if (block) stun = atkGuard[n]; else stun = atkHit[n];
    stun += rest;
    if (IS_LANE(k) && fgtLine[i]) stun += heavy ? 4 : 2; // 奥から手前へは、少し有利
    fgtPush[o] = heavy ? 48 : 24; // 8フレームで24ドット、12ドット
    if (!heavy && !block && (k < N_JLP || IS_NEAR(k))) fgtPush[o] = 10; // 弱を当てたときは5ドット。続けて弱や強が届く
    if (heavy && !block && IS_AIR(k)) fgtPush[o] = 24; // 跳び込みの強を当てたときも12ドット。着地してから、しゃがみ強パンチや近距離技が届く
    if (v < 0) fgtPush[o] = -fgtPush[o];
    fgtPushT[o] = 8;
    if ((IS_MULTI(k) && fgtHits[i]) || (!prj && fgtTwo[i] && fgtLate[i] == 0) || IS_FLYKICK(k)) fgtPushT[o] = 0; // 最後の1回まで、その場にとどめる
    fgtStop = k == N_DODGE ? 17 : k == N_BLAST ? 11 : k == N_KSUP ? 12 : IS_MULTI(k) ? 5 : IS_SPECIAL(k) || heavy ? 12 : 11; // 続けて当たる技だけは短い
    fgtSparkT = SPARK_TIME; fgtSparkBlock = block;
    sndPlay(block ? SFX_GUARD : heavy || IS_SPECIAL(k) ? SFX_HIT2 : SFX_HIT);
    fgtSparkX = fgtX[o] >> 4;
    if (v < 0) fgtSparkX += 10; else fgtSparkX -= 10;
    if (!prj && (k < N_JLP || k >= N_NLP)) fgtSparkY = fgtDepth[o] + fgtMid[i]; // 通常技は、その人の当たる高さ
    else {
        fgtSparkY = fgtDepth[o] + ((atkLow[k] + atkHigh[k]) >> 1);
        if (!IS_LANE(k) && !prj) fgtSparkY += fgtH[i];
        if (prj && IS_DROP(k)) fgtSparkY = fgtDepth[o] + prjTop(i) - 6;
    }
    if (block && IS_SPECIAL(k)) fgtDzT[o] = 0; // 必殺技を防ぐと、気絶の点が消える
    if (block && IS_SPECIAL(k)) fgtHurtBy(o, dmg >> 2); // 必殺技は防いでも少し減る
    if (block && !fgtDead[o]) {
        fgtLow[o] = (fgtIn[o] & KEY_DOWN) ? 1 : 0;
        fgtAct[o] = A_BLOCK; fgtT[o] = 0; fgtStun[o] = stun; fgtAtk[o] = ATK_NONE;
        fgtPose[o] = fgtLow[o] ? P_GUARDC : P_GUARD;
        return;
    }
    // のけぞりの最後に当たる所（次のフレームは無敵）なら、威力は下がらない。1つの技が続けて当たる間も下げない
    if (fgtAct[o] != A_HURT || fgtT[o] + 1 >= fgtStun[o]) fgtScale[o] = 0;
    else if (fgtScale[o] < 2 && (prj || !IS_MULTI(k) || fgtHits[i] + 1 == atkHits[k]) && fgtSky[i] == 0 && (prj || fgtLate[i] == 0)) fgtScale[o]++;
    // 大潮乱舞と蒼天百蹴は、途中で体力が尽きても、最後の1回まで続いてから倒れる
    if (fgtHp[o] || fgtHits[i] == 0 || prj || fgtH[o] || (k != N_MSUP && k != N_HSUP && fgtSky[i] == 0)) fgtHurtBy(o, fgtDamage(o, dmg, fgtScale[o]));
    fgtCombo[o]++;
    if (fgtAct[o] == A_DIZZY) { fgtDzOn[o] = 0; fgtDzT[o] = 0; }
    a = 0;
    if (!fgtDead[o] && (prj || !IS_MULTI(k) || fgtHits[i] == (k == N_ACH))) a = fgtDizzy(o, dzKind(k)); // 続けて当たる技は、最後の1回だけ数える。岩登り（強）は、地上の相手に最後の1回が届かない
    if (fgtAct[o] == A_LANE && !prj && !IS_LANE(k)) fgtLine[o] = fgtLine[i]; // 迎え撃たれたら、こちらのラインに落ちる
    fgtAtk[o] = ATK_NONE;
    fgtT[o] = 0;
    fgtDrift[o] = k == N_DSUP ? 56 : 24;
    if (v < 0) fgtDrift[o] = -fgtDrift[o];
    if (fgtDead[o] || a || (atkDown[k] && (IS_MULTI(k) == 0 || fgtHits[i] == 0) && (fgtH[o] == 0 || IS_SPECIAL(k))) || (k == N_AXH && fgtH[o] > 0)) {
        fgtAct[o] = A_DOWN; fgtPose[o] = P_FALL0; fgtLow[o] = 0; fgtPushT[o] = 0;
        fgtDownEnd[o] = DOWN_END;
        if (atkDown[k] == 2) { fgtDownEnd[o] = BLAST_END; fgtLine[o] ^= 1; } // 反対のラインへ飛ばす
    } else if (fgtH[o] > 0 || fgtAct[o] == A_LANE || (IS_LAUNCH(k) && (IS_MULTI(k) == 0 || fgtHits[i] == 0))) { // 弱の突進と避け攻撃は、立っていても飛ばす
        fgtUp[o] = 3;
        if (fgtH[o] == 0) { fgtUp[o] = 4; fgtH[o] = 5; } // 当たってから動けるまで39フレーム
        fgtAct[o] = A_AIRHIT; fgtPose[o] = P_HURT; fgtLow[o] = 0; fgtPushT[o] = 0;
    } else {
        fgtAct[o] = A_HURT; fgtStun[o] = stun; fgtPose[o] = fgtLow[o] ? P_HURTC : P_HURT;
    }
}

u8 fgtCatch(u8 o, u8 k) // 当て身。受けて投げたら1。城門と返し投げ（中段）は地上の通常技、返し投げ（上段）はジャンプ攻撃と必殺技。下段と飛び道具は受けられない。城門だけは、ジャンプ攻撃も受ける
{
    u8 c = fgtAtk[o];
    if (c == ATK_NONE || !IS_CATCH(c) || fgtAct[o] != A_ATTACK || fgtAt[o] >= fgtHitOff[o]) return 0;
    if (atkLevel[k] == LV_LOW) return 0;
    if (c == N_CTH) { if (!IS_AIR(k) && !IS_SPECIAL(k)) return 0; }
    else if ((k >= N_BLAST && !IS_NEAR(k) && !IS_AIR(k)) || (c == N_CTM && IS_AIR(k))) return 0;
    fgtTurn(o);
    fgtBeginThrow(o);
    fgtAtk[o] = c; fgtDone[o] = 1; fgtHitOn[o] = 0; fgtHitOff[o] = 0; fgtTwo[o] = 0; fgtPose[o] = c == N_GAT ? P_X2 : c == N_CTH ? P_X3 : P_RISE;
    fgtStop = 12; sndPlay(SFX_GUARD);
    fgtSparkT = SPARK_TIME; fgtSparkBlock = 1; fgtSparkX = (fgtX[0] + fgtX[1]) >> 5; fgtSparkY = fgtDepth[o] + 52;
    return 1;
}

void fgtUpdate(void)
{
    s16 old0 = fgtX[0], old1 = fgtX[1];
    s16 d, h, push;
    u16 b;
    u8 a, i, k0, k1;
    for (i = 0; i < 2; i++) { // 押した瞬間のボタンを覚える。ヒットストップ中も受け付ける
        b = fgtIn[i] & ~fgtOld[i];
        if (b) fgtMash[i] = 1;
        b &= ALL_ATK;
        fgtOld[i] = fgtIn[i];
        cmdRecord(i);
        if (b) {
            fgtBuf[i] = b; fgtEarly[i] = b; fgtBufT[i] = BUFFER;
            // 跳んでいる間に完成したコマンドは、着地しても出ない
            fgtCmd[i] = (fgtAct[i] == A_JUMP || fgtAct[i] == A_PREJUMP) && fgtChar[i] != C_HANUL && fgtChar[i] != C_MISAKI && ((fgtChar[i] != C_KAI && fgtChar[i] != C_AKEBI && fgtChar[i] != C_BALDUR && fgtChar[i] != C_JIG && fgtChar[i] != C_GENSAI && fgtChar[i] != C_KAJI && fgtChar[i] != C_DOGAN) || fgtAct[i] == A_JUMP) ? ATK_NONE : cmdFind(i, b);
            if (fgtAct[i] == A_PREJUMP && IS_RISE(fgtCmd[i]) == 0 && !IS_HOLD(fgtCmd[i]) && !(fgtChar[i] == C_KAI && IS_HEEL(fgtCmd[i]))) fgtCmd[i] = ATK_NONE;
            if (fgtCmd[i] == N_XL || fgtCmd[i] == N_XH || fgtCmd[i] == N_FST || IS_WHEEL(fgtCmd[i])) fgtBufT[i] = MASH_BUFFER;
        }
        else if (fgtEarly[i]) { // 押した次のフレームだけ
            if (fgtBufT[i] && fgtStop == 0) fgtBufT[i]--;
            if (fgtCmd[i] == ATK_NONE) { a = cmdLate(i, fgtEarly[i]); if (a != ATK_NONE) { fgtCmd[i] = a; fgtBuf[i] = fgtEarly[i]; fgtBufT[i] = BUFFER; } }
            fgtEarly[i] = 0;
        }
        else if (fgtBufT[i] && fgtStop == 0) fgtBufT[i]--;
        if (fgtChar[i] == C_DOGAN) { a = cmdKicked(i); if (a != ATK_NONE) { fgtCmd[i] = a; fgtBuf[i] = KEY_A; fgtBufT[i] = BUFFER; } }
    }
    cmdClock++;
    if (fgtSparkT) fgtSparkT--;
    if (fgtStop) { fgtStop--; return; }
    if (fgtNoThrow[0]) fgtNoThrow[0]--;
    if (fgtNoThrow[1]) fgtNoThrow[1]--;
    if (fgtGuardT[0]) fgtGuardT[0]--;
    if (fgtGuardT[1]) fgtGuardT[1]--;
    fgtMove(0);
    fgtMove(1);
    fgtPushBack(0);
    fgtPushBack(1);
    fgtClamp(0);
    fgtClamp(1);
    // 離れすぎたら、離れる向きに動いた方を戻す
    d = fgtX[0] - fgtX[1];
    if (d > (MAX_GAP << 4) || d < -(MAX_GAP << 4)) {
        a = d < 0 ? 0 : 1;
        if (a == 0) { if (fgtX[0] < old0) fgtX[0] = old0; if (fgtX[1] > old1) fgtX[1] = old1; }
        else { if (fgtX[1] < old1) fgtX[1] = old1; if (fgtX[0] > old0) fgtX[0] = old0; }
    }
    // 体の重なりを左右に半分ずつ押し戻す。片方が端なら、もう片方だけが動く。倒れている相手はすり抜ける
    d = fgtX[0] - fgtX[1];
    h = fgtH[0] - fgtH[1];
    if (h < 48 && h > -48 && d < (BODY << 4) && d > -(BODY << 4) && fgtAct[0] != A_DOWN && fgtAct[1] != A_DOWN
        && (fgtAct[0] < A_SWAY || fgtAct[0] == A_DIZZY) && (fgtAct[1] < A_SWAY || fgtAct[1] == A_DIZZY) && !fgtApart()) {
        a = d < 0 ? 0 : d > 0 ? 1 : fgtLeft[0]; // 同じ位置なら、向きから左右を決める
        push = (BODY << 4) - (d < 0 ? -d : d);
        old0 -= old1; if (old0 < 0) old0 = -old0;
        if (push > 64 && old0 < ((BODY - 4) << 4)) push = 64; // 上から降りてきたときは、少しずつ離す。横からぶつかったら、速い技でもめり込ませない
        push = (push + 1) >> 1;
        fgtX[a] -= push;
        fgtX[a ^ 1] += push;
        fgtClamp(0);
        fgtClamp(1);
        d = fgtX[a ^ 1] - fgtX[a];
        if (d < (BODY << 4) && push < 32) {
            if (fgtX[a] == (EDGE << 4)) fgtX[a ^ 1] = fgtX[a] + (BODY << 4);
            else if (fgtX[a ^ 1] == ((STAGE_W - EDGE) << 4)) fgtX[a] = fgtX[a ^ 1] - (BODY << 4);
        }
    }
    // 向きは、自由に動けるときだけ変える
    fgtOver = 0;
    if ((IS_BIRD(fgtAtk[0]) && fgtH[0] > 0) || (IS_BIRD(fgtAtk[1]) && fgtH[1] > 0)) { d = fgtX[0] - fgtX[1]; fgtOver = d > -OVER && d < OVER; }
    if (fgtX[0] != fgtX[1] && fgtOver == 0) {
        a = fgtX[0] > fgtX[1];
        if (fgtAct[0] <= A_CROUCH) fgtLeft[0] = a;
        if (fgtAct[1] <= A_CROUCH) fgtLeft[1] = a ^ 1;
    }
    // 先に両方を調べてから当てる。同時に当たれば相打ち
    prjMove(0);
    prjMove(1);
    if (mchState != M_FIGHT) return; // 決着の後は当たらない
    if (prjOn[0]) { if (prjOn[1]) prjClash(); prjBurst(1); }
    if (prjOn[1]) prjBurst(0);
    a = fgtTouch(0);
    i = fgtTouch(1);
    if (a == 0 && prjTouch(0)) a = 2;
    if (i == 0 && prjTouch(1)) i = 2;
    k0 = fgtAtk[0];
    k1 = fgtAtk[1];
    if (a == 1 && fgtCatch(1, k0)) return;
    if (i == 1 && fgtCatch(0, k1)) return;
    if (a && i) vidSkip = 1; // 相打ち
    else if (a == 1) { if (IS_SPECIAL(k0) && (IS_BIG(fgtChar[1]) || IS_BIG(fgtChar[0]))) vidSkip = 1; } // 大きい人は描くのも重い。必殺技が当たったフレームは、描くのを次に回す
    else if (i == 1) { if (IS_SPECIAL(k1) && (IS_BIG(fgtChar[0]) || IS_BIG(fgtChar[1]))) vidSkip = 1; }
    if (a == 1) fgtTake(1, k0, 0); else if (a) fgtTake(1, prjAtk[0], 1);
    if (fgtAct[1] == A_THROWN) return; // 八方乱れが始まった
    if (i == 1) fgtTake(0, k1, 0); else if (i) fgtTake(0, prjAtk[1], 1);
}
