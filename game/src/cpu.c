// CPU。ボタンの値を作るだけで、人と同じ処理を通る（体力や技に特別扱いはない）
// 「方向（テンキーの並び）、ボタン、長さ」を並べて予約し、順に押す。必殺技も方向から入力する
#include "game.h"

#define CPU_QUEUE 12
const u8 cpuTick[12] = {30, 22, 16,  16, 10, 7,  10, 7, 5,  6, 5, 4}; // 判断の間隔。難易度ごとに、弱い、ふつう、強い。強いほど早く気づく
const u8 cpuMiss[4] = {90, 40, 14, 6};       // 立ちとしゃがみのガードを読み違える割合（256分の）
const u8 cpuBlock[4] = {80, 120, 128, 136};  // 攻撃を見てガードする割合（256分の）
#define CPU_TICK cpuTick[optHard * 3 + cpuLevel]
#define CPU_LAZY 70 // EASY で、何もせずに見送る割合（256分の）

u16 cpuSeed;
u8 cpuLevel;
u8 cpuDir[CPU_QUEUE * 2], cpuLen[CPU_QUEUE * 2]; // 後ろの半分は、CPU同士のときの1P
u16 cpuBtn[CPU_QUEUE * 2];
u8 cpuBase;             // 予約を置く場所（0 = 2P、CPU_QUEUE = 1P）
u8 cpuKeep[6];          // 替わっている間の、もう一方の状態
u8 cpuCount, cpuPos, cpuT;
u8 cpuSoft;             // 今の予約は、相手の攻撃を見てやめてよい
u8 cpuClock;            // 次の判断まで
u8 cpuLow;              // しゃがみガードを選んだ

const u8 cpuFire[] = {2, 3, 6, 0};
const u8 cpuRise[] = {6, 2, 3, 0};
const u8 cpuSlam[] = {2, 1, 4, 0};
const u8 cpuBomb[] = {6, 4, 1, 2, 8, 0};
const u8 cpuHalf[] = {6, 3, 2, 1, 4, 0};
const u8 cpuDash[] = {1, 6, 0};
const u8 cpuGale[] = {4, 1, 2, 3, 6, 0};
const u8 cpuTide[] = {2, 1, 4, 2, 1, 4, 0};
const u8 cpuSky[] = {2, 1, 4, 1, 2, 3, 6, 0};
const u8 cpuWhirl[] = {2, 3, 6, 9, 0};
const u8 cpuStorm[] = {2, 3, 6, 2, 3, 6, 0};

u8 cpuRand(void)
{
    cpuSeed ^= cpuSeed << 7;
    cpuSeed ^= cpuSeed >> 9;
    cpuSeed ^= cpuSeed << 8;
    return cpuSeed >> 4;
}

void cpuInit(u16 seed)
{
    cpuSeed = seed | 1;
    cpuCount = 0; cpuPos = 0; cpuT = 0; cpuSoft = 0; cpuClock = CPU_TICK; cpuLow = 0;
    cpuBase = 0;
}

void cpuPush(u8 dir, u16 btn, u8 len)
{
    u8 d;
    if (cpuCount == CPU_QUEUE) return;
    d = cpuBase + cpuCount;
    cpuDir[d] = dir; cpuBtn[d] = btn; cpuLen[d] = len;
    cpuCount++;
}

void cpuMotion(const u8 *s, u16 btn) // コマンドを入れてボタンを押す
{
    u8 d = 5;
    while (*s) { d = *s; cpuPush(d, 0, 3); s++; }
    cpuPush(d, btn, 2);
    cpuPush(5, 0, 6);
}

void cpuCharge(u8 super, u16 btn) // 後ろ下に溜めてから前
{
    cpuSoft = !super; // 超必殺技の溜めは、途中でやめない
    cpuPush(1, 0, 63);
    if (super) { cpuPush(6, 0, 3); cpuPush(4, 0, 3); }
    cpuPush(6, 0, 2);
    cpuPush(6, btn, 2);
    cpuPush(5, 0, 6);
}

void cpuRelease(u8 super, u16 btn) // 溜まっているので、すぐ前へ
{
    if (super) { cpuPush(6, 0, 3); cpuPush(4, 0, 3); }
    cpuPush(6, 0, 2);
    cpuPush(6, btn, 2);
    cpuPush(5, 0, 6);
}

void cpuMash(u16 btn) // 連打
{
    u8 n;
    for (n = 0; n < 6; n++) { cpuPush(5, btn, 2); cpuPush(5, 0, 3); }
}

void cpuHit(u8 dir, u16 btn)
{
    cpuPush(dir, btn, 2);
    cpuPush(5, 0, 8);
}

void cpuJump(u8 dir, u16 btn)
{
    cpuPush(dir, 0, 4);
    cpuPush(5, 0, 24);
    cpuPush(5, btn, 2);
    cpuPush(5, 0, 16);
}

void cpuWalk(u8 dir, u8 len)
{
    cpuSoft = 1;
    cpuPush(dir, 0, len);
}

void cpuBack(void) // バックステップ
{
    cpuPush(4, 0, 3);
    cpuPush(5, 0, 3);
    cpuPush(4, 0, 2);
}

void cpuGuard(u8 o)
{
    cpuLow = !(fgtH[o] > 0 || fgtAct[o] == A_LANE);  // 跳んでいる相手は立って防ぐ
    if (cpuRand() < cpuMiss[optHard]) cpuLow ^= 1;                 // ときどき読み違える
    cpuPush(cpuLow ? 1 : 4, 0, 14);
}

const u8 cpuPunish[4] = {0, 0, 165, 220};     // 相手の技の終わりぎわに、近くで反撃する割合（256分の）。ARCADE と EXPERT だけ
#define CALM 60 // ハヌルとジグが様子を見る割合（256分の）

void cpuDecide(u8 i, s16 d, u8 threat)
{
    u8 o = i ^ 1, r = cpuRand(), c = fgtChar[i];
    s16 z = fgtDepth[i] - fgtDepth[o];
    cpuCount = 0; cpuPos = 0; cpuT = 0; cpuSoft = 0;
    if (z < 0) z = -z;
    if (optHard == 0 && cpuRand() < CPU_LAZY) { cpuWalk(5, 16); return; }
    if (c == C_DOGAN && cmdHeld[i] > 20) { // 溜めている間は、しゃがんで防ぎながら続ける
        if (cmdHeld[i] >= 61 && z == 0 && d < 160 && r < 80) {
            if (r < 25 && fgtHp[i] <= LOW_HP && d < 120) cpuRelease(1, KEY_X); else cpuRelease(0, r & 1 ? KEY_Y : KEY_X);
            return;
        }
        if (cmdHeld[i] < 90 && fgtH[o] == 0 && r < (threat ? 100 : 200)) { cpuSoft = 1; cpuLow = 1; cpuPush(1, 0, 10); return; }
    }
    if (c == C_HANUL && cmdSunk[i] >= 61 && z == 0 && d < 76 && fgtAct[o] == A_JUMP) { cpuPush(8, 0, 1); cpuPush(8, r & 1 ? KEY_A : KEY_B, 2); cpuPush(5, 0, 6); return; } // 溜まっていれば天馬蹴り
    if (c == C_HANUL && cmdSunk[i] > 15 && cmdSunk[i] < 200 && z == 0 && d >= 40 && fgtH[o] == 0 && r < (threat ? 120 : 210)) { cpuSoft = 1; cpuLow = 1; cpuPush(1, 0, 10); return; } // 溜めている間は、しゃがんで防ぎながら待つ
    if (c == C_JIG && cmdHeld[i] >= 25 && z == 0 && d > 44 && d < 150 && fgtH[o] == 0 && r < 110) { cpuRelease(0, cmdHeld[i] >= 50 && (r & 1) ? KEY_X : KEY_Y); return; } // 下がって溜まっていれば、こま回り
    if (c == C_GENSAI && z == 0 && fgtH[o] == 0) { // 溜まっていれば、碁石打ち、走り一本、谷流し。足りなければ、しゃがんで防ぎながら溜める
        if (d < 54 && fgtHp[i] <= LOW_HP && cmdHeld[i] >= 61 && cmdSunk[i] >= 61 && r < 150) { cpuPush(3, 0, 1); cpuPush(3, KEY_X | KEY_A, 2); cpuPush(5, 0, 6); return; }
        if (d < 44 && cmdSunk[i] >= 46 && r < 110) { cpuPush(8, 0, 1); cpuPush(8, r & 1 ? KEY_X : KEY_Y, 2); cpuPush(5, 0, 6); return; }
        if (cmdHeld[i] >= 51 && d > 40) {
            if (d < 160 && r < 80) { cpuRelease(0, r & 1 ? KEY_A : KEY_B); return; }
            if (prjOn[i] == 0 && r < 190) { cpuRelease(0, cmdHeld[i] >= 61 && (r & 1) ? KEY_X : KEY_Y); return; }
        }
        if (d < 72 && r < 22) { cpuPush(1, d > 46 || (r & 1) ? KEY_A : KEY_B, 2); cpuPush(1, 0, 20); return; } // 溜めたまま、滑り込む
        if (r < (cmdHeld[i] > 8 ? 235 : threat ? 60 : d > 60 ? 160 : 0)) { cpuSoft = 1; cpuLow = 1; cpuPush(1, 0, 40); return; }
    }
    if (c == C_YAMATO && z == 0 && (threat == 0 || r < 60)) { // 山気弾で押し、跳んで来たら岩登り
        if (fgtH[o] > 16 && d < 74) { if (r < 175) { cpuMotion(cpuRise, r & 1 ? KEY_X : KEY_Y); return; } }
        else if (fgtHp[i] <= LOW_HP && fgtH[o] == 0 && d < 150 && r < 50) { cpuMotion(cpuSky, KEY_X | KEY_A); return; }
        else if (d > 80 && prjOn[i] == 0 && r < 105) { if (d > 130 && r < 14) { cpuPush(6, 0, 2); cpuPush(4, 0, 2); cpuPush(1, 0, 2); cpuPush(2, 0, 2); cpuPush(3, 0, 2); cpuPush(6, 0, 2); cpuPush(6, KEY_X, 2); cpuPush(5, 0, 6); } else cpuMotion(cpuFire, r & 1 ? KEY_X : KEY_Y); return; }
        else if (d > 56 && d < 150 && r > 236) { cpuMotion(cpuDash, r & 1 ? KEY_A : KEY_B); return; }
    }
    if (c == C_BALDUR && z == 0 && (threat == 0 || r < 60)) { // 高低の砲弾で近づけず、跳んで来たら長い蹴りで落とす
        if (fgtH[o] > 16) { if (d < 80 && r < 120) { cpuHit(5, KEY_B); return; } }
        else if (fgtHp[i] <= LOW_HP && d > 50 && prjOn[i] == 0 && cmdHeld[i] >= 61 && r < 200) { cpuPush(9, 0, 1); cpuPush(9, KEY_X | KEY_A, 2); cpuPush(5, 0, 6); return; }
        else if (fgtHp[i] <= LOW_HP && d > 70 && r < 110) { cpuSoft = 1; cpuPush(4, 0, 62); return; } // 下がりながら溜める
        else if (d > 76 && prjOn[i] == 0 && r < 125) { cpuMotion(cpuSlam, r & 1 ? (r & 2 ? KEY_X : KEY_Y) : (r & 2 ? KEY_A : KEY_B)); return; }
        else if (d > 50 && d < 170 && r > 234) { cpuMotion(cpuFire, d > 100 || (r & 1) ? KEY_A : KEY_B); return; }
        else if (d < 60 && r > 240) { cpuMotion(cpuGale, KEY_Y); return; } // 城門
    }
    if (c == C_KAJI && z == 0) { // 長い棹で近づけず、溜まれば棹突き。跳んで来たら雀打ちか、真上への突き
        if (fgtH[o] > 16) {
            if (d < 84 && cmdHeld[i] >= 61 && r < 190) { cpuPush(9, 0, 1); cpuPush(9, r & 1 ? KEY_X : KEY_Y, 2); cpuPush(5, 0, 6); return; }
            if (d < 50 && r < 40) { cpuHit(2, KEY_X); return; }
        }
        else if (fgtHp[i] <= LOW_HP && d < 130 && threat == 0 && prjOn[i] == 0 && r < 40) { cpuMotion(cpuStorm, KEY_X | KEY_A); return; }
        else if (prjOn[o] && r < 60) { cpuMash(KEY_Y); return; } // 飛び道具は、水車で消す
        else if (cmdHeld[i] >= 61 && d > 34 && d < 190 && r < 215) { cpuRelease(0, d > 124 || (r & 1) ? KEY_X : KEY_Y); return; }
        else if (d > 90 && threat == 0 && r > 238) { cpuMotion(cpuSlam, r & 1 ? KEY_A : KEY_B); return; } // 渡り鳥
        else if (d > 46 && cmdHeld[i] < 90 && r < (cmdHeld[i] > 8 ? 236 : threat ? 110 : d > 100 ? 170 : 120)) { cpuSoft = 1; cpuLow = 1; cpuPush(1, 0, 34); return; }
    }
    if (c == C_MIKADO && z == 0) { // 地裂きで押し、跳んで来たら受けて投げる。近づかれたら受けるか、気を破裂させる
        if (fgtH[o] > 16) { if (d < 84) { if (r < 60) { cpuMotion(cpuGale, KEY_B); return; } if (r < 88) { cpuHit(2, KEY_X); return; } } }
        else if (fgtHp[i] <= LOW_HP && d < 130 && threat == 0 && r < 18) { cpuMotion(cpuFire, KEY_X | KEY_A); return; }
        else if (d < 64 && threat == 0 && r < 22) { cpuMotion(cpuGale, KEY_A); return; }
        else if (d > 76 && prjOn[i] == 0 && r < (threat ? 30 : 90)) { cpuMotion(cpuSlam, r & 1 ? KEY_X : KEY_Y); return; }
        else if (d > 50 && d < 110 && threat == 0 && r > 232) { cpuMotion(cpuFire, r & 1 ? KEY_X : KEY_Y); return; } // 日輪落とし
    }
    if (c == C_MIKADO && z == 0 && threat == 0 && cpuRand() < (optHard > 1 ? 24 : 56)) { cpuWalk(5, 16); return; } // 悠然と待つ。技が強いので、手数を減らす
    if (threat) { // 防ぐ、跳ぶ、ラインを移る。残りはわざと見逃す
        if (fgtAct[o] == A_LANE && fgtLine[o] != fgtLine[i] && c != C_DOGAN && c < C_HANUL && r >= 210) { // ライン攻撃を、無敵のある必殺技で迎え撃つ
            if (c == C_AKEBI) cpuMotion(cpuSlam, KEY_X); else cpuMotion(cpuRise, c == C_KAI || c == C_RAIGA ? KEY_B : KEY_Y);
            return;
        }
        if (r < cpuBlock[optHard]) { cpuGuard(o); return; }
        if (prjOn[o] && r < 160) { cpuJump(9, KEY_A); return; }
        if (r < 175 && z == 0) { cpuPush(5, KEY_L, 2); cpuPush(5, 0, 20); return; }
        if (r < 195 && z == 0) { cpuBack(); return; }
        if (r < 225 && z == 0 && d < 60) { cpuLow = 0; cpuPush(4, 0, 3); cpuPush(6, KEY_Y, 2); cpuPush(5, 0, 8); return; } // 避け攻撃
        r = cpuRand();
    }
    if (z >= DEPTH / 2) { // ラインが違う
        if (r < 80) cpuHit(5, KEY_B);
        else if (r < 110) cpuHit(5, KEY_A);
        else if (r < 170) cpuHit(5, KEY_L);
        else if (r < 200) cpuGuard(o);
        else cpuWalk(5, 14);
        return;
    }
    if ((c == C_KAI || c == C_MISAKI || c == C_AKEBI || (c == C_DOGAN && d < 62)) && threat == 0 && fgtH[o] == 0 && cpuRand() < 24) { // 後から足した技を、ときどき混ぜる
        r = cpuRand();
        if (c == C_DOGAN) { cpuMotion(cpuBomb, KEY_X); return; } // 大岩落とし
        if (c == C_KAI && d > 56 && d < 170) { cpuMotion(cpuSlam, r & 1 ? (d > 110 ? KEY_X : KEY_Y) : d > 110 ? KEY_A : KEY_B); return; } // 突風拳、旋風落とし
        if (c == C_AKEBI && d > 80) { cpuPush(2, 0, 33); cpuPush(8, 0, 1); cpuPush(8, KEY_X, 2); cpuPush(5, 0, 6); return; } // 夜渡り
        if (c == C_MISAKI && d > 110 && prjOn[i] == 0) {
            if (r & 1) { cpuPush(9, 0, 4); cpuPush(5, 0, 14); cpuMotion(cpuFire, r & 2 ? KEY_X : KEY_Y); } // 降り玉
            else { cpuPush(2, 0, 3); cpuPush(3, 0, 3); cpuPush(6, 0, 3); cpuPush(6, KEY_X, 72); cpuPush(5, 0, 6); } // 大灯り玉
            return;
        }
        if (c == C_MISAKI && d > 50) { cpuMotion(cpuHalf, d > 100 ? KEY_A : KEY_B); return; } // 走り平手
        if (c == C_MISAKI) { cpuMotion(cpuSlam, r & 1 ? KEY_X : KEY_Y); return; } // 三日月波
        r = cpuRand();
    }
    if (c == C_JIG && fgtHp[i] <= LOW_HP && d < 52 && r < 90) { // つかむ超必殺技
        cpuPush(4, 0, 3); cpuPush(1, 0, 2); cpuPush(2, 0, 2); cpuPush(3, 0, 2); cpuPush(6, 0, 3); cpuPush(2, 0, 3); cpuPush(2, KEY_X | KEY_A, 2); cpuPush(5, 0, 6);
        return;
    }
    if (c < C_JIG && fgtHp[i] <= LOW_HP && d < (c == C_KAI ? 64 : c == C_DOGAN ? 120 : 90) && r < (c == C_DOGAN ? 70 : c == C_SOMA ? 35 : 60)) { // 超必殺技
        if (c == C_HANUL) cpuMotion(cpuSky, KEY_A); else if (c == C_DOGAN) { if (FIRE_BREATH && d > 44 && (r & 1)) cpuMotion(cpuSky, KEY_X | KEY_A); else cpuCharge(1, KEY_X); }
        else if (c == C_SOMA) { cpuPush(2, 0, 33); cpuPush(3, 0, 2); cpuPush(6, 0, 1); cpuPush(6, KEY_A, 2); cpuPush(5, 0, 6); } // ↓ を溜めてから
        else cpuMotion(c == C_AKEBI ? cpuTide : cpuStorm, KEY_X);
        return;
    }
    if (fgtAct[o] == A_DIZZY && d >= 50) { cpuWalk(6, 10); return; } // ふらつく相手には近づく
    if ((c == C_HANUL || c == C_JIG) && d < 110 && cpuRand() < (optHard > 1 ? 14 : c == C_JIG ? CALM / 2 : CALM)) { cpuWalk(5, 18); return; } // 2回当たる蹴りが強いので、ほかの人より多く様子を見る
    r = cpuRand();
    if (fgtH[o] > 20 && d < 70 && r < 130) { // 対空
        if (c == C_JIG) cpuMotion(cpuWhirl, r & 1 ? KEY_A : KEY_B); else if (c == C_KAI || c == C_RAIGA) cpuMotion(cpuRise, KEY_B); else if (c == C_MISAKI || c == C_SOMA) cpuMotion(cpuRise, r & 1 ? KEY_X : KEY_Y); else if (c == C_KAJI && r > 30) cpuMash(r & 1 ? KEY_X : KEY_Y); else cpuHit(2, c == C_GENSAI ? KEY_B : KEY_X);
        return;
    }
    if (optHard > 1 && d < 110) { // 強い段階では、反撃を狙い、棒立ちと後退を減らす
        if (d < 50 && fgtAtk[o] != ATK_NONE && cpuRand() < cpuPunish[optHard]) r = 162;
        else if (r >= (optHard == 3 ? 195 : 220)) r = d < 50 ? 50 + (r & 31) : 20 + (r & 127);
    }
    if (d < 50) {
        if (r < 40) cpuHit(6, KEY_X);                                    // 投げ
        else if (r < 90 && c == C_BALDUR) { // 弱パンチは遅いので、しゃがみ弱キックから、すくい上げと低い砲弾へ
            cpuPush(2, KEY_B, 2); cpuPush(2, 0, 16); cpuPush(2, r < 70 ? KEY_X : KEY_B, 2);
            if (r < 56) cpuMotion(cpuSlam, KEY_B); else cpuPush(5, 0, 6);
        }
        else if (r < 90 && r >= 68 && c == C_KAJI) cpuBack(); // 棹の間合いへ離れる
        else if (r < 90) { // 弱の連携。ときどき強までつなぐ
            u8 w = atkEnd[atkBase[c] + (fgtNear(i) ? N_NLP : N_SLP)] - 3; // 弱パンチが終わる少し前に、次を押す（当たって止まる間は数えない）
            cpuPush(5, KEY_Y, 2); cpuPush(5, 0, w); cpuPush(5, KEY_Y, 2); cpuPush(5, 0, w);
            if (r < 65) { cpuPush(2, c == C_DOGAN ? KEY_Y : KEY_X, 2); cpuPush(5, 0, 6); }
        }
        else if (r < 120) cpuHit(2, KEY_B);
        else if (r < 150) cpuHit(2, KEY_A);
        else if (r < 160) { if (c == C_MISAKI) cpuMotion(cpuSlam, KEY_B); else cpuHit(2, KEY_X); }
        else if (r < 170) { // しゃがみ強パンチから必殺技へ
            cpuPush(2, KEY_X, 2);
            if (c == C_YAMATO) { cpuMotion(cpuRise, KEY_X); return; }
            if (c == C_GENSAI || c == C_KAJI) return;
            if (c == C_MIKADO) { if (r & 1) cpuMotion(cpuFire, KEY_B); else cpuMotion(cpuSlam, KEY_Y); return; } // 気破か地裂き
            if (c == C_KAI) cpuMotion(cpuFire, KEY_Y); else if (c == C_AKEBI) cpuMotion(cpuSlam, KEY_Y);
            else if (c == C_SOMA) cpuMotion(cpuDash, KEY_Y); else if (c == C_RAIGA) cpuMotion(cpuDash, KEY_B); else cpuMotion(cpuSlam, KEY_B);
        }
        else if (r < 180 && c == C_RAIGA) cpuMash(r & 1 ? KEY_X : KEY_Y);
        else if (r < 180 && c == C_YAMATO) cpuMash(KEY_X);
        else if (r < 185 && c >= C_GENSAI) cpuHit(5, KEY_B);
        else if (r < 185 && c == C_SOMA) cpuMotion(cpuDash, KEY_Y);
        else if (r < 185 && c != C_RAIGA) cpuMotion(c == C_KAI ? cpuRise : cpuSlam, c == C_AKEBI ? KEY_Y : KEY_B);
        else if (r < 195) cpuHit(5, KEY_R);
        else if (r < 207) cpuWalk(4, 20);
        else if (r < 220) cpuBack();
        else cpuWalk(5, 12);
        return;
    }
    if (d < 110) {
        if (r < 20) cpuWalk(3, 14);
        else if (r < 90) cpuWalk(6, 14);
        else if (r < 115) cpuHit(5, KEY_A);
        else if (r < 145) cpuJump(9, r & 1 ? KEY_A : KEY_X);
        else if (r < 165 && c == C_RAIGA) cpuMotion(cpuDash, r & 1 ? KEY_A : KEY_B);
        else if (r < 160 && c == C_SOMA) { if (r & 1) cpuMotion(cpuDash, r & 2 ? KEY_X : KEY_Y); else cpuMotion(cpuFire, r & 2 ? KEY_A : KEY_B); }
        else if (r < 175 && c == C_HANUL) { if (r & 1) cpuMotion(cpuSlam, r & 2 ? KEY_A : KEY_B); else { cpuPush(9, 0, 4); cpuPush(5, 0, 16); cpuPush(2, r & 2 ? KEY_A : KEY_B, 2); cpuPush(5, 0, 16); } } // 三日月落としか、跳んで隼落とし
        else if (r < 160 && c == C_YAMATO) cpuMotion(cpuDash, r & 1 ? KEY_A : KEY_B); // 飛び石
        else if (r < 175 && c == C_YAMATO) cpuHit(2, KEY_A);
        else if (r < 175 && c == C_KAJI) cpuHit(5, r & 1 ? KEY_B : KEY_Y); // 棹の先で突く
        else if (r < 175 && c == C_BALDUR) cpuHit(5, r & 1 ? KEY_B : KEY_X); // 長い蹴りと突き上げ
        else if (r < 175 && c == C_MIKADO) { if (r < 156) cpuHit(5, KEY_B); else cpuHit(2, KEY_A); } // 長い蹴りと足払い
        else if (r < 160 && c == C_GENSAI) cpuHit(2, KEY_A); // 滑り込み
        else if (r < 175 && c == C_GENSAI) { cpuSoft = 1; cpuLow = 1; cpuPush(1, 0, 40); }
        else if (r < 175 && c == C_JIG) cpuMotion(cpuSlam, r & 1 ? KEY_A : KEY_B); // はね踊り
        else if (r < 175 && c != C_SOMA && c != C_RAIGA) { if (c == C_DOGAN) { if (r < 160) cpuMotion(cpuSlam, KEY_A); else cpuWalk(6, 14); } else if (c == C_MISAKI && (r & 3)) cpuMotion(cpuSlam, KEY_A); else if (c == C_AKEBI && (r & 3)) cpuMotion(r & 1 ? cpuFire : cpuSlam, r & 1 ? KEY_B : KEY_X); else cpuMotion(cpuFire, KEY_Y); }
        else if (r < 190) cpuHit(5, KEY_L);
        else if (c == C_DOGAN && r >= 220) cpuCharge(0, r & 1 ? KEY_Y : KEY_X); // 立ち止まる代わりに溜める
        else if (r < 215) { if (c >= C_HANUL && c < C_YAMATO) { cpuSoft = 1; cpuLow = 1; cpuPush(1, 0, 24); } else cpuWalk(4, 14); } // ハヌルは下がる代わりに溜める
        else cpuWalk(5, 12);
        return;
    }
    if (r < 120) cpuWalk(6, 24);
    else if (r < 190) {
        if (c == C_GENSAI) { if (r & 3) { cpuSoft = 1; cpuLow = 1; cpuPush(1, 0, 62); } else cpuWalk(6, 24); }
        else if (c == C_JIG) { if (r & 1) { cpuSoft = 1; cpuPush(1, 0, 52); } else cpuWalk(6, 24); }
        else if (c == C_HANUL) { if (r & 1) { cpuSoft = 1; cpuPush(1, 0, 63); } else cpuWalk(6, 24); } // しゃがんで溜める
        else if (c == C_KAJI) { if (r & 1) { cpuSoft = 1; cpuLow = 1; cpuPush(1, 0, 62); } else cpuWalk(6, 24); }
        else if (c == C_DOGAN) cpuCharge(0, r & 1 ? KEY_Y : KEY_X);
        else if (c == C_BALDUR && prjOn[i] == 0) cpuMotion(cpuSlam, r & 1 ? KEY_X : KEY_A);
        else if (c == C_MIKADO && prjOn[i] == 0) cpuMotion(cpuSlam, r & 1 ? KEY_X : KEY_Y);
        else if (c == C_AKEBI && (r & 6) == 0) cpuMotion(cpuFire, KEY_A);
        else if (c == C_RAIGA && prjOn[i] == 0) cpuMotion(cpuGale, r & 1 ? KEY_Y : KEY_X);
        else if (c == C_SOMA && prjOn[i] == 0) cpuMotion(cpuSlam, r & 1 ? KEY_Y : KEY_X);
        else if (prjOn[i] == 0) cpuMotion(cpuFire, (r & 1) && c != C_MISAKI ? KEY_Y : KEY_X); // ミサキの弱は遠くまで届かない
        else cpuWalk(6, 14);
    }
    else if (r < 210) cpuJump(9, KEY_A);
    else cpuWalk(5, 12);
}

u16 cpuThink(u8 i) // 毎フレーム1回呼ぶ
{
    u8 o = i ^ 1, a = fgtAct[i], dir, threat, k;
    u16 b, fwd = fgtLeft[i] ? KEY_LEFT : KEY_RIGHT, back = fgtLeft[i] ? KEY_RIGHT : KEY_LEFT;
    s16 d;
    if (a == A_BLOCK) { cpuCount = 0; return cpuLow ? back | KEY_DOWN : back; }
    if (a == A_DIZZY) { cpuCount = 0; return cpuRand() < 60 ? KEY_Y : 0; } // もがく
    if (a == A_HURT || a == A_DOWN || a == A_AIRHIT || a >= A_THROW) { cpuCount = 0; return 0; }
    if (cpuClock) cpuClock--;
    if (a <= A_CROUCH && cpuClock == 0 && (cpuCount == 0 || cpuSoft)) {
        cpuClock = CPU_TICK;
        d = (fgtX[o] - fgtX[i]) >> 4;
        if (d < 0) d = -d;
        threat = prjOn[o] || (fgtAtk[o] != ATK_NONE && fgtDone[o] == 0 && d < 120);
        if (cpuCount == 0 || threat) { cpuDecide(i, d, threat); if (cpuCount && cpuBtn[cpuBase]) return 0; } // ボタンから始まるなら、次のフレームから。判断と技の始まりが重なると、処理が間に合わない
    }
    if (cpuCount == 0) return 0;
    k = cpuBase + cpuPos;
    dir = cpuDir[k];
    b = cpuBtn[k];
    if (dir <= 3) b |= KEY_DOWN;
    else if (dir >= 7) b |= KEY_UP;
    if (dir == 3 || dir == 6 || dir == 9) b |= fwd;
    else if (dir == 1 || dir == 4 || dir == 7) b |= back;
    if (fgtStop && b == 0) return 0; // 当たって止まっている間は、待ち時間を進めない
    cpuT++;
    if (cpuT >= cpuLen[k]) {
        cpuT = 0; cpuPos++;
        if (cpuPos == cpuCount) { cpuCount = 0; cpuPos = 0; }
    }
    return b;
}

void cpuTurn(void) // 考える人を替える。1人分の状態を入れ替える
{
    u8 *k = cpuKeep, t;
    t = cpuCount; cpuCount = k[0]; k[0] = t;
    t = cpuPos; cpuPos = k[1]; k[1] = t;
    t = cpuT; cpuT = k[2]; k[2] = t;
    t = cpuSoft; cpuSoft = k[3]; k[3] = t;
    t = cpuClock; cpuClock = k[4]; k[4] = t;
    t = cpuLow; cpuLow = k[5]; k[5] = t;
    cpuBase ^= CPU_QUEUE;
}

void cpuBoth(void) // CPU同士。2人分のボタンを作る
{
    fgtIn[1] = cpuThink(1);
    if (cpuClock == CPU_TICK && cpuKeep[4] < 2) cpuKeep[4] = 2; // 2人の判断が同じフレームに重なると処理落ちするので、もう一方を遅らせる
    cpuTurn();
    fgtIn[0] = cpuThink(0);
    cpuTurn();
}

void cpuInitBoth(u16 seed)
{
    u8 i;
    cpuInit(seed);
    for (i = 0; i < 6; i++) cpuKeep[i] = 0;
    cpuKeep[4] = 5; // 考える時機を、2人でずらす
}
