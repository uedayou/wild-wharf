// コマンド入力。方向の履歴は「前、後ろ」に直して記録する（テンキーの並び: 6 = 前、4 = 後ろ、2 = 下）
#include "game.h"

#define CMD_WIN 20      // 最初の方向を離してからボタンまで（必殺技）
#define CMD_SUPER 40    // 同（超必殺技）
#define CHARGE 61       // 溜めに必要な長さ
#define CHARGE_W 46     // 岩砕突進と天馬蹴りの弱
#define CHARGE_P 40     // 棹突き（弱、強）
#define CHARGE_PH 60
#define CHARGE_S 30     // 雀打ち（弱、強）
#define CHARGE_SH 45
#define CHARGE_L 25     // ジグの溜め（弱、強）
#define CHARGE_H 50
#define CHARGE_B 51     // ゲンサイの後ろの溜め（碁石打ちの強だけは CHARGE）
#define CHARGE_D 31     // 夜渡りの下の溜め
#define CHARGE_V 46     // 谷流しの下の溜め
#define CHARGE_M 31     // 双月乱脚の下の溜め（↓だけ）
#define CHARGE_WIN 12   // 溜めを離してからボタンまで
#define BACK_WIN 15     // バックステップ: 1回目の ← を押してから2回目まで
#define MASH 4          // 連打の技: この回数、この間隔以内で押す
#define MASH_WIN 12
#define HOLD 40         // 必殺技を出せない間に入れ終えたコマンドを、覚えておく長さ
#define NEVER 1000      // 十分に昔

u16 cmdClock;
u8 cmdDir[32];          // キャラクター * 16 + 0〜15 の輪
u16 cmdTime[32];        // その方向になった時刻
u8 cmdPos[2];           // 一番新しい場所
u16 cmdKick[2];         // 強キックを押し続けている長さ（ドウガン）
u8 cmdLift[2];          // 離してからの長さ
u8 cmdHeld[2];          // 後ろに入れ続けている長さ
u16 cmdFree[2];         // 溜めを離した時刻
u8 cmdLong[2];          // 離したときの長さ
u8 cmdSunk[2];          // 下に入れ続けている長さ
u8 cmdDeep[2];          // 離したときの長さ
u16 cmdRose[2];         // 下の溜めを離した時刻
u8 cmdMash[2];          // パンチを続けて押した回数
u16 cmdMashT[2];        // 最後に押した時刻
u8 cmdHold[2];          // 最後の方向を入れてから、必殺技を出せなかった長さ。この分は、受け付けの時間に数えない
u16 cmdFrom[2];         // 最後に技を出した時刻（fgtBegin() が書く）。これより前から入れていた方向（しゃがみ技の ↓ など）は、覚えておく対象にしない
u8 cmdOld;              // 動作の前から入れていた方向を使って、コマンドが成り立った
u8 cmdNow;              // cmdFind() が見る、いまの方向
#define NOW(i) (cmdClock - cmdHold[i])
// 自分の動作の途中。ガードとやられは入れない（しゃがみガードから立ちガードへの ↓← が、必殺技に化けるため）
const u8 cmdBusy[17] = {0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 1, 0};

const u8 cmdFire[] = {2, 6};
const u8 cmdRise[] = {6, 2, 3};
const u8 cmdBomb[] = {6, 4, 2};
const u8 cmdHalf[] = {6, 3, 2, 4};
const u8 cmdSlam[] = {2, 4};
const u8 cmdStorm[] = {2, 6, 2, 6};
const u8 cmdDash[] = {1, 6};
const u8 cmdGale[] = {4, 2, 6};
const u8 cmdTide[] = {2, 4, 2, 4};
const u8 cmdRush[] = {6, 4, 6};
const u8 cmdSky[] = {2, 4, 1, 6};
const u8 cmdWide[] = {6, 4, 2, 6};
const u8 cmdSpiral[] = {4, 2, 6, 2};

void cmdForget(u8 i) // 技が出たら忘れる。同じ入力で2回出ない
{
    u8 j, p = i << 4;
    for (j = 0; j < 16; j++) { cmdDir[p] = 5; cmdTime[p] = cmdClock; p++; }
    cmdPos[i] = 0; cmdHeld[i] = 0; cmdLong[i] = 0; cmdFree[i] = cmdClock - NEVER;
    cmdSunk[i] = 0; cmdRose[i] = cmdClock - NEVER;
    cmdMash[i] = 0; cmdMashT[i] = cmdClock; cmdHold[i] = 0; cmdFrom[i] = cmdClock;
}

u8 cmdKicked(u8 i) // 両足落とし: 強キックを5秒以上押し続けて、2フレーム離したら1度だけ、技の番号を返す
{
    u16 t = cmdKick[i];
    if (fgtIn[i] & KEY_A) { if (t < 2400) cmdKick[i]++; cmdLift[i] = 0; return ATK_NONE; }
    if (t == 0) return ATK_NONE;
    if (t >= 300 && ++cmdLift[i] < 2) return ATK_NONE;
    cmdKick[i] = 0; cmdLift[i] = 0;
    if (t < 300) return ATK_NONE;
    fgtKick[i] = t >= 2400 ? 2 : t >= 1200 ? 1 : 0;
    return t >= 720 ? N_DKH : N_DKL;
}

void cmdRecord(u8 i) // 毎フレーム、ヒットストップ中も呼ぶ
{
    u16 b = fgtIn[i];
    u8 d = 5, p, left = fgtLeft[i];
    if (fgtOver == 0 && fgtX[i] != fgtX[i ^ 1]) left = fgtX[i] > fgtX[i ^ 1]; // 跳び越した後は、振り向く前から、相手のいる側を前とする
    if (b & KEY_DOWN) d = 2;
    else if (b & KEY_UP) d = 8;
    if (b & (left ? KEY_LEFT : KEY_RIGHT)) d++;
    else if (b & (left ? KEY_RIGHT : KEY_LEFT)) d--;
    if (d == 4 || d == 1 || d == 7) { if (cmdHeld[i] < 250) cmdHeld[i]++; }
    else {
        if (cmdHeld[i] >= CHARGE_L) { cmdFree[i] = cmdClock; cmdLong[i] = cmdHeld[i]; }
        cmdHeld[i] = 0;
    }
    if (d <= 3) { if (cmdSunk[i] < 250) cmdSunk[i]++; }
    else {
        if (cmdSunk[i] >= CHARGE_D) { cmdRose[i] = cmdClock; cmdDeep[i] = cmdSunk[i]; }
        cmdSunk[i] = 0;
    }
    p = cmdPos[i];
    if (cmdDir[(i << 4) + p] != d) {
        p = (p + 1) & 15;
        cmdPos[i] = p;
        p += i << 4;
        cmdDir[p] = d; cmdTime[p] = cmdClock;
        if (d != 5) { cmdHold[i] = 0; return; } // 方向を入れている間は、いつもどおり数える
    }
    if (cmdHold[i] >= HOLD) return;
    d = fgtAct[i];
    if (cmdBusy[d]) cmdHold[i]++;
    else if (d <= A_CROUCH && (prjOn[i] || fgtStop || fgtLine[0] != fgtLine[1])) cmdHold[i]++;
}

// 履歴の中に、並び s（n個）が順番どおりにあるか。間に入った斜めなどは無視する
u8 cmdSeq(u8 i, const u8 *s, u8 n, u8 win)
{
    u8 j, p = cmdPos[i], base = i << 4;
    u16 now = NOW(i), end = now; // end = 見ている方向を離した時刻
    for (j = 0; j < 16; j++) {
        if (cmdDir[base + p] == s[n - 1]) {
            n--;
            if (n == 0) {
                if ((s16)(cmdTime[base + p] - cmdFrom[i]) >= 0) return (s16)(now - end) < (s16)win;
                if ((s16)(cmdClock - end) >= (s16)win) return 0;
                cmdOld = 1;
                return 1;
            }
        }
        end = cmdTime[base + p];
        if ((s16)(now - end) >= CMD_SUPER) return 0; // 覚えている間に方向を離すと、end の方が後になる
        p = (p - 1) & 15;
    }
    return 0;
}

u8 cmdBack(u8 i) // 「← 離す ←」が入ったばかりか
{
    u8 base = i << 4, p = cmdPos[i];
    u16 t = cmdTime[base + p];
    if (cmdDir[base + p] != 4 || cmdClock - t > 4) return 0; // 動けないときに早めに入れても、4フレームは覚えている
    p = (p - 1) & 15;
    if (cmdDir[base + p] != 5) return 0;
    p = (p - 1) & 15;
    return cmdDir[base + p] == 4 && t - cmdTime[base + p] <= BACK_WIN;
}

u8 cmdMashing(u8 i) { return cmdMash[i] == MASH && cmdClock - cmdMashT[i] <= MASH_WIN; } // 連打が続いているか

u8 cmdMoon(u8 i) // ↓ だけを溜めて → （途中の ↘ は、なくてもよい）。↙ と ↘ では溜まらないので、履歴の長さで調べる
{
    u8 p = cmdPos[i], base = i << 4;
    u16 end;
    if (cmdDir[base + p] == 5) p = (p - 1) & 15; // 出せない間に、方向を離していた
    if (cmdDir[base + p] != 6) return 0;
    end = cmdTime[base + p];
    p = (p - 1) & 15;
    if (cmdDir[base + p] == 3) { end = cmdTime[base + p]; p = (p - 1) & 15; }
    return cmdDir[base + p] == 2 && (s16)(NOW(i) - end) < CHARGE_WIN && end - cmdTime[base + p] >= CHARGE_M;
}

u8 cmdRising(u8 i) // ↑ か ↗ で終わる必殺技の方向を入れ終えて、ボタンを待っているところか（ライン攻撃を迎え撃つとき、先に入れた ↑ が転がりに化けないように）
{
    u8 c = fgtChar[i];
    if (c == C_HANUL) return cmdDeep[i] >= CHARGE_W && cmdClock - cmdRose[i] < CHARGE_WIN;
    if (c == C_AKEBI) return cmdDeep[i] >= CHARGE_D && cmdClock - cmdRose[i] < CHARGE_WIN;
    if (c == C_JIG) { u8 p = (i << 4) + cmdPos[i]; return cmdDir[p] == 9 && cmdClock - cmdTime[p] < CHARGE_WIN && cmdSeq(i, cmdFire, 2, CMD_WIN); }
    return 0;
}

u8 cmdPick(u8 i, u16 b) // cmdNow を見て、技を決める
{
    u16 t;
    if (fgtChar[i] == C_JIG && (b & (KEY_X | KEY_A)) && (fgtIn[i] & (KEY_X | KEY_A)) == (KEY_X | KEY_A) && fgtHp[i] <= LOW_HP
        && cmdNow <= 3 && cmdSeq(i, cmdSpiral, 4, CMD_SUPER)) return N_JSUP; // 途中の ↗ は、入れても入れなくてもよい
    if (fgtChar[i] == C_GENSAI && (b & (KEY_X | KEY_A)) && (fgtIn[i] & (KEY_X | KEY_A)) == (KEY_X | KEY_A) && fgtHp[i] <= LOW_HP
        && cmdNow == 3 && cmdSunk[i] >= CHARGE && cmdLong[i] >= CHARGE && NOW(i) - cmdFree[i] < CHARGE_WIN) return N_ESUP; // ↙ で溜めて ↘
    if (fgtChar[i] == C_YAMATO && (b & (KEY_X | KEY_A)) && (fgtIn[i] & (KEY_X | KEY_A)) == (KEY_X | KEY_A) && fgtHp[i] <= LOW_HP
        && (cmdNow == 6 || cmdNow == 3) && cmdSeq(i, cmdSky, 4, CMD_SUPER)) return N_TSUP;
    if (fgtChar[i] == C_BALDUR && (b & (KEY_X | KEY_A)) && (fgtIn[i] & (KEY_X | KEY_A)) == (KEY_X | KEY_A) && fgtHp[i] <= LOW_HP && prjOn[i] == 0
        && cmdNow == 9 && cmdLong[i] >= CHARGE && NOW(i) - cmdFree[i] < CHARGE_WIN) return N_BSUP; // ← で溜めて ↗
    if (fgtChar[i] == C_MIKADO && (b & (KEY_X | KEY_A)) && (fgtIn[i] & (KEY_X | KEY_A)) == (KEY_X | KEY_A) && fgtHp[i] <= LOW_HP
        && (cmdNow == 6 || cmdNow == 3) && cmdSeq(i, cmdFire, 2, CMD_WIN)) return N_OSUP;
    if (fgtChar[i] == C_KAJI && (b & (KEY_X | KEY_A)) && (fgtIn[i] & (KEY_X | KEY_A)) == (KEY_X | KEY_A) && fgtHp[i] <= LOW_HP && prjOn[i] == 0
        && (cmdNow == 6 || cmdNow == 3) && cmdSeq(i, cmdStorm, 4, CMD_SUPER)) return N_FSUP;
#if FIRE_BREATH
    if (fgtChar[i] == C_DOGAN && (b & (KEY_X | KEY_A)) && (fgtIn[i] & (KEY_X | KEY_A)) == (KEY_X | KEY_A) && fgtHp[i] <= LOW_HP
        && (cmdNow == 6 || cmdNow == 3) && cmdSeq(i, cmdSky, 4, CMD_SUPER)) return N_FBR;
#endif
    if (b != KEY_Y && b != KEY_B && b != KEY_X && b != KEY_A) return ATK_NONE; // 同時押しでは必殺技は出ない
    if (fgtChar[i] == C_KAI) {
        if (b & (KEY_Y | KEY_X)) {
            if (b == KEY_X && fgtHp[i] <= LOW_HP && cmdSeq(i, cmdStorm, 4, CMD_SUPER)) return N_KSUP;
            t = cmdNow;
            if ((t == 4 || t == 1) && cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_X ? N_BKH : N_BKL;
            if (prjOn[i] == 0 && cmdSeq(i, cmdFire, 2, CMD_WIN)) return b == KEY_X ? N_FH : N_FL;
        } else {
            t = cmdNow;
            if ((t == 4 || t == 7 || t == 1) && cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_A ? N_CSH : N_CSL; // ↖ まで入れなくてもよい
            if (cmdSeq(i, cmdRise, 3, CMD_WIN)) return b == KEY_A ? N_UH : N_UL;
        }
        return ATK_NONE;
    }
    if (fgtChar[i] == C_MISAKI) {
        t = cmdNow;
        if (fgtAct[i] == A_PREJUMP) return ATK_NONE;
        if (fgtAct[i] == A_JUMP) return (b & (KEY_Y | KEY_X)) && prjOn[i] == 0 && cmdSeq(i, cmdFire, 2, CMD_WIN) ? (b == KEY_X ? N_AFH : N_AFL) : ATK_NONE;
        if (b & (KEY_Y | KEY_X)) {
            if (t != 6 && t != 3 && cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_X ? N_SWH : N_SWL;
            if (b == KEY_X && fgtHp[i] <= LOW_HP && cmdSeq(i, cmdStorm, 4, CMD_SUPER)) return N_MSUP;
            // 前に歩いてから ↓↘→ と入れても、最後が → なら灯り玉
            if (cmdNow != 6 && cmdSeq(i, cmdRise, 3, CMD_WIN)) return b == KEY_X ? N_BH : N_BL;
            if (prjOn[i] == 0 && cmdSeq(i, cmdFire, 2, CMD_WIN)) return b == KEY_X ? N_PH : N_PL;
        } else if (cmdSeq(i, cmdHalf, 4, CMD_WIN)) return b == KEY_A ? N_GBH : N_GBL; // ↘ も通った半回転だけ。前に歩いてからの ↓↙← とは分ける
        else if (cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_A ? N_HH : N_HL;
        return ATK_NONE;
    }
    if (fgtChar[i] == C_RAIGA) {
        if (b & (KEY_Y | KEY_X)) {
            if (cmdClock - cmdMashT[i] > MASH_WIN) cmdMash[i] = 0;
            if (cmdMash[i] < MASH) cmdMash[i]++;
            cmdMashT[i] = cmdClock;
            if (b == KEY_X && prjOn[i] == 0 && fgtHp[i] <= LOW_HP && cmdSeq(i, cmdStorm, 4, CMD_SUPER)) return N_RSUP;
            if (prjOn[i] == 0 && cmdSeq(i, cmdGale, 3, CMD_WIN)) return b == KEY_X ? N_TH : N_TL;
            if (cmdMash[i] == MASH) return b == KEY_X ? N_XH : N_XL;
        } else {
            t = cmdNow;
            if (t != 6 && cmdSeq(i, cmdRise, 3, CMD_WIN)) return b == KEY_A ? N_KH : N_KL;
            if ((t == 6 || t == 3) && cmdSeq(i, cmdDash, 2, CMD_WIN)) return b == KEY_A ? N_QH : N_QL;
        }
        return ATK_NONE;
    }
    if (fgtChar[i] == C_HANUL) {
        if (b & (KEY_Y | KEY_X)) return ATK_NONE; // 必殺技は、すべてキック
        t = cmdNow;
        if (fgtAct[i] == A_JUMP) return t <= 3 ? (b == KEY_A ? N_YH : N_YL) : ATK_NONE;
        if (t >= 7) return NOW(i) - cmdRose[i] < CHARGE_WIN && cmdDeep[i] >= (b == KEY_A ? CHARGE : CHARGE_W) ? (b == KEY_A ? N_OH : N_OL) : ATK_NONE;
        if (b == KEY_A && t == 6 && fgtHp[i] <= LOW_HP && cmdSeq(i, cmdSky, 4, CMD_SUPER)) return N_HSUP;
        if (t != 6 && t != 3 && cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_A ? N_MH : N_ML;
        return ATK_NONE;
    }
    if (fgtChar[i] == C_JIG) {
        t = cmdNow;
        if (b & (KEY_Y | KEY_X)) {
            if ((t == 6 || t == 3) && NOW(i) - cmdFree[i] < CHARGE_WIN && cmdLong[i] >= (b == KEY_X ? CHARGE_H : CHARGE_L)) return b == KEY_X ? N_SPH : N_SPL;
        } else if (t == 6 || t == 9) { if (cmdSeq(i, cmdFire, 2, CMD_WIN)) return b == KEY_A ? N_BSH : N_BSL; } // ↗ まで入れなくてもよい
        else if (t != 3 && cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_A ? N_DVH : N_DVL;
        return ATK_NONE;
    }
    if (fgtChar[i] == C_GENSAI) {
        t = cmdNow;
        if (t >= 7) return (b & (KEY_Y | KEY_X)) && cmdDeep[i] >= CHARGE_V && NOW(i) - cmdRose[i] < CHARGE_WIN ? (b == KEY_X ? N_TNH : N_TNL) : ATK_NONE;
        if ((t != 6 && t != 3) || NOW(i) - cmdFree[i] >= CHARGE_WIN || cmdLong[i] < CHARGE_B) return ATK_NONE;
        if (b == KEY_X && cmdLong[i] < CHARGE) return ATK_NONE;
        if (b & (KEY_Y | KEY_X)) return prjOn[i] ? ATK_NONE : b == KEY_X ? N_STH : N_STL;
        return b == KEY_A ? N_RNH : N_RNL;
    }
    if (fgtChar[i] == C_YAMATO) {
        t = cmdNow;
        if (b & (KEY_Y | KEY_X)) {
            if (cmdClock - cmdMashT[i] > MASH_WIN || b == KEY_Y) cmdMash[i] = 0;
            if (b == KEY_X && cmdMash[i] < MASH) cmdMash[i]++;
            cmdMashT[i] = cmdClock;
            if (b == KEY_X && prjOn[i] == 0 && t == 6 && cmdSeq(i, cmdWide, 4, CMD_SUPER)) return N_BIG;
            if (t != 6 && cmdSeq(i, cmdRise, 3, CMD_WIN)) return b == KEY_X ? N_ACH : N_ACL;
            if (prjOn[i] == 0 && cmdSeq(i, cmdFire, 2, CMD_WIN)) return b == KEY_X ? N_PWH : N_PWL;
            if (cmdMash[i] == MASH) return N_FST;
        } else if ((t == 6 || t == 3) && cmdSeq(i, cmdDash, 2, CMD_WIN)) return b == KEY_A ? N_FKH : N_FKL;
        return ATK_NONE;
    }
    if (fgtChar[i] == C_MIKADO) {
        t = cmdNow;
        if (t == 6 || t == 3) {
            if ((b & (KEY_B | KEY_A)) && cmdSeq(i, cmdGale, 3, CMD_WIN)) return b == KEY_A ? N_CTM : N_CTH;
            if (cmdSeq(i, cmdFire, 2, CMD_WIN) == 0) return ATK_NONE;
            if (b & (KEY_Y | KEY_X)) return b == KEY_X ? N_SUH : N_SUL;
            return b == KEY_A ? N_BRH : N_BRL;
        }
        if (prjOn[i] == 0 && (b & (KEY_Y | KEY_X)) && cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_X ? N_GRH : N_GRL;
        return ATK_NONE;
    }
    if (fgtChar[i] == C_KAJI) {
        t = cmdNow;
        if (b & (KEY_Y | KEY_X)) {
            if (cmdClock - cmdMashT[i] > MASH_WIN) cmdMash[i] = 0;
            if (cmdMash[i] < MASH) cmdMash[i]++;
            cmdMashT[i] = cmdClock;
            if (NOW(i) - cmdFree[i] < CHARGE_WIN) {
                if (t == 9 && cmdLong[i] >= (b == KEY_X ? CHARGE_SH : CHARGE_S)) return b == KEY_X ? N_SRH : N_SRL;
                if ((t == 6 || t == 3) && cmdLong[i] >= (b == KEY_X ? CHARGE_PH : CHARGE_P)) return b == KEY_X ? N_THH : N_THL;
            }
            if (cmdMash[i] == MASH) return b == KEY_X ? N_WTH : N_WTL;
        } else if (t != 6 && t != 3 && cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_A ? N_WBH : N_WBL;
        return ATK_NONE;
    }
    if (fgtChar[i] == C_BALDUR) {
        t = cmdNow;
        if (t == 6 || t == 3) {
            if (b & (KEY_Y | KEY_X)) return cmdSeq(i, cmdGale, 3, CMD_WIN) ? N_GAT : ATK_NONE;
            return cmdSeq(i, cmdFire, 2, CMD_WIN) ? (b == KEY_A ? N_AXH : N_AXL) : ATK_NONE;
        }
        if (prjOn[i] || cmdSeq(i, cmdSlam, 2, CMD_WIN) == 0) return ATK_NONE;
        if (b & (KEY_Y | KEY_X)) return b == KEY_X ? N_HBH : N_HBL;
        return b == KEY_A ? N_LBH : N_LBL;
    }
    if (fgtChar[i] == C_SOMA) {
        t = cmdNow;
        if (b & (KEY_Y | KEY_X)) {
            if (t != 6 && cmdSeq(i, cmdRise, 3, CMD_WIN)) return b == KEY_X ? N_WH : N_WL;
            if (t == 6 || t == 3) { if (cmdSeq(i, cmdDash, 2, CMD_WIN)) return b == KEY_X ? N_VH : N_VL; }
            else if (prjOn[i] == 0 && cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_X ? N_CH : N_CL;
        } else {
            if (b == KEY_A && cmdNow == 6 && fgtHp[i] <= LOW_HP && cmdMoon(i)) return N_SSUP;
            if (cmdSeq(i, cmdFire, 2, CMD_WIN)) return b == KEY_A ? N_ZH : N_ZL;
        }
        return ATK_NONE;
    }
    if (fgtChar[i] == C_AKEBI) {
        if (b & (KEY_Y | KEY_X)) {
            if (cmdNow >= 7) return NOW(i) - cmdRose[i] < CHARGE_WIN ? N_MSB : ATK_NONE;
            if (b == KEY_X && fgtHp[i] <= LOW_HP && cmdSeq(i, cmdTide, 4, CMD_SUPER)) return N_ASUP;
            // ↓↙← と ↓↘→ の両方が残っていたら、後に入れた向きを取る
            t = cmdNow;
            if (t != 6 && t != 3 && cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_X ? N_EH : N_EL;
            if (prjOn[i] == 0 && cmdSeq(i, cmdFire, 2, CMD_WIN)) return b == KEY_X ? N_NH : N_NL;
        } else if (cmdSeq(i, cmdFire, 2, CMD_WIN)) return b == KEY_A ? N_DH : N_DL;
        return ATK_NONE;
    }
    if (b & (KEY_Y | KEY_X)) {
        if (cmdNow >= 7) return b == KEY_X && cmdSeq(i, cmdBomb, 3, CMD_SUPER) ? N_BOM : ATK_NONE;
        t = cmdLong[i] < CHARGE_W ? NEVER : NOW(i) - cmdFree[i];
        if (b == KEY_X && cmdLong[i] < CHARGE) t = NEVER;
        if (b == KEY_X && fgtHp[i] <= LOW_HP && t < CMD_SUPER && cmdSeq(i, cmdRush, 3, CMD_SUPER)) return N_DSUP;
        if (t < CHARGE_WIN && (cmdNow == 6 || cmdNow == 3)) return b == KEY_X ? N_RH : N_RL;
    } else if (cmdSeq(i, cmdSlam, 2, CMD_WIN)) return b == KEY_A ? N_GH : N_GL;
    return ATK_NONE;
}

u8 cmdFind(u8 i, u16 b) // b = 今押したボタン。出る技の番号か ATK_NONE
{
    u16 t = (i << 4) + cmdPos[i], u = cmdMashT[i];
    u8 k, m = cmdMash[i];
    cmdNow = cmdDir[t];
    if (cmdNow != 5 || cmdHold[i] == 0 || fgtAct[i] == A_JUMP || (s16)(NOW(i) - cmdTime[t]) >= CHARGE_WIN) return cmdPick(i, b);
    cmdNow = cmdDir[(i << 4) + ((cmdPos[i] - 1) & 15)]; // 出せない間に方向を離していたら、離す前の方向で決める
    cmdOld = 0;
    k = cmdPick(i, b);
    if (cmdOld == 0) return k;
    cmdNow = 5; cmdMash[i] = m; cmdMashT[i] = u; // しゃがみ技の ↓ などを使っていたら、離したままで決め直す
    return cmdPick(i, b);
}

u8 cmdLate(u8 i, u16 b) // b = 1フレーム前に押したボタン。最後の方向がいま入って溜め技になるなら、同時に押したとみなす
{
    u8 k, p = (i << 4) + cmdPos[i], m = cmdMash[i];
    u16 u = cmdMashT[i];
    if (cmdTime[p] != cmdClock || cmdDir[p] == 5) return ATK_NONE;
    k = cmdFind(i, b);
    cmdMash[i] = m; cmdMashT[i] = u; // 連打には、2回数えない
    return IS_CHARGE(k) ? k : ATK_NONE;
}
