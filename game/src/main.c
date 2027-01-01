// メインループ。ふだんはオープニングから始まる。
// SELECT を押したまま起動すると練習モード（すぐ対戦。相手は決まった動きをする。テストもこれを使う）
//   SELECT       練習相手の動きを替える（mainDummy の番号）
//   ↓ + SELECT   自分が動かす側（左、右）を替える
//   ↑ + SELECT   自分のキャラクターを、次の人に替える
//   → + SELECT   判定の箱を出す、消す（ふつうの対戦では、START で止めている間の SELECT）
//   2P のコントローラーがあれば、相手をそのまま動かせる
// 練習モードの起動時に、さらに押しておくと:
//   Y 1本が3秒   B 両者の体力が32（超必殺技が出せる上限）   A 体力が33
//   R 毎フレーム絵と表示を変える負荷試験
#include "game.h"

enum { D_STAND, D_CROUCH, D_GUARD, D_GUARDC, D_JUMP, D_PUNCH, D_SWEEP, D_LANE, D_SWAY, D_CPU, D_SHOT, DUMMIES };
const u8 mainShot[CHARS] = {N_FL, N_GL, N_PH, N_NL, N_CL, N_TL, N_ML, N_DVL, N_STL, N_PWL, N_THL, N_HBL, N_GRL}; // 飛び道具。持たないドウガンは地走り、ハヌルは三日月落とし、ジグははね踊り
u8 mainStress, mainPlayer, mainMode;
u8 mainCheat;

u16 mainDummy(u8 i) // 練習相手のボタン
{
    u16 back = fgtLeft[i] ? KEY_RIGHT : KEY_LEFT;
    s16 d;
    if (fgtAtk[i ^ 1] == ATK_NONE && prjOn[i ^ 1] == 0 && fgtAct[i] != A_BLOCK) back = 0; // 攻撃されたときだけガードする
    switch (mainMode) {
    case D_CROUCH: return KEY_DOWN;
    case D_GUARD: return back;
    case D_GUARDC: return back | KEY_DOWN;
    case D_JUMP: return KEY_UP;
    case D_PUNCH: return (vidFrames & 31) == 0 ? KEY_Y : 0;
    case D_LANE: // ラインが違うときだけ、ライン攻撃
        d = fgtDepth[0] - fgtDepth[1];
        return (vidFrames & 63) == 0 && (d == DEPTH || d == -DEPTH) ? KEY_B : 0;
    case D_CPU: return mchState == M_FIGHT && mchPause == 0 ? cpuThink(i) : 0;
    case D_SHOT: // 約2秒おきに飛び道具
        if ((vidFrames & 127) == 0 && prjOn[i] == 0 && fgtAct[i] <= A_CROUCH) { fgtBuf[i] = KEY_Y; fgtBufT[i] = 2; fgtCmd[i] = mainShot[fgtChar[i]]; }
        return 0;
    case D_SWAY: return (vidFrames & 63) == 0 ? KEY_L : 0;
    case D_SWEEP: return (vidFrames & 63) == 0 ? KEY_DOWN | KEY_A : KEY_DOWN;
    }
    return 0;
}

int main(void)
{
    u16 down;
    mainStress = 0; mainPlayer = 0; mainMode = 0; mainCheat = 0;
    scrFree = 0; scrStage = 0; scrSecret = 0; scrCur = 0; scrWatch = 0; scrDuel = 0; scrPlays = 0; cpuLevel = 1;
    optInit();
    scoLoad();
    fgtChar[0] = C_KAI; fgtChar[1] = C_DOGAN;
    fgtStartHp = MAXHP; mchState = M_INTRO; cmdClock = 0; scrState = S_PRACTICE;
    fgtInit();
    setScreenOff();
    WaitForVBlank();
    sndInit(padsCurrent(0) & KEY_SELECT ? 1 + fgtChar[1] : 0); // 練習モードは、すぐに対戦が始まる
    recOn = 0; recNew = 0; recDma = 0;
    vidInit();
    mchLimit = 60;
    mchInit();
    if (padsCurrent(0) & KEY_SELECT) {
        setScreenOn();
        if (padsCurrent(0) & KEY_R) mainStress = 1;
        if (padsCurrent(0) & KEY_Y) { mchLimit = 3; mchInit(); }
        if (padsCurrent(0) & KEY_B) { fgtStartHp = 32; mchInit(); }
        if (padsCurrent(0) & KEY_A) { fgtStartHp = 33; mchInit(); }
    } else {
        mainCheat = (padsCurrent(0) & KEY_L) != 0; // テスト用。L を押しながら起動すると、対戦中の R で勝ち、L で負けになる
        scrGo(S_OPEN);
    }
    lag_frame_counter = 0; vidWorst = 0; vidBusy = 0;
    while (1) {
        vidSync();
        down = padsDown(0);
        if (scrState == S_PRACTICE) {
            if (down & KEY_SELECT) {
                if (padsCurrent(0) & KEY_DOWN) mainPlayer ^= 1;
                else if (padsCurrent(0) & KEY_UP) { fgtChar[mainPlayer] = chrNext(fgtChar[mainPlayer], fgtChar[mainPlayer ^ 1]); hudMarks(mchRound < 4); }
                else if (padsCurrent(0) & KEY_LEFT) { fgtChar[mainPlayer] = chrBefore(fgtChar[mainPlayer], fgtChar[mainPlayer ^ 1]); hudMarks(mchRound < 4); } // 逆順
                else if (padsCurrent(0) & KEY_RIGHT) vidBox ^= 1;
                else { mainMode++; if (mainMode == DUMMIES) mainMode = 0; cpuInit(vidFrames); }
            }
            fgtIn[mainPlayer] = padsCurrent(0);
            fgtIn[mainPlayer ^ 1] = padsCurrent(1) | mainDummy(mainPlayer ^ 1);
            mchUpdate(down);
        } else if (scrState == S_FIGHT) {
            if (scrWatch) {
                if (down & KEY_SELECT) { if (mchPause) { mchPause = 0; sndPause(0); } scrGo(S_TITLE); continue; } // 見るのをやめる
                if (mchState == M_FIGHT && mchPause == 0) cpuBoth();
            } else {
                fgtIn[0] = optKeys(0, padsCurrent(0));
                if (scrDuel) { fgtIn[1] = optKeys(1, padsCurrent(1)); down |= padsDown(1) & KEY_START; } // 2人対戦。止めるのはどちらでもよい
                else fgtIn[1] = mchState == M_FIGHT && mchPause == 0 ? cpuThink(1) : 0;
            }
            if (optBox && mchPause && (down & KEY_SELECT)) vidBox ^= 1; // 判定の箱。OPTION で ON にしたときだけ
            if (mainCheat && mchState == M_FIGHT) { if (down & KEY_R) fgtDead[1] = 1; if (down & KEY_L) fgtDead[0] = 1; }
            mchUpdate(down);
        } else scrUpdate(down);
        if (mainStress) {
            fgtPose[0] = vidFrames & 15;
            fgtPose[1] = 16 + ((vidFrames + 3) & 7);
            hudBar(0, vidFrames & 63);
            hudBar(1, (vidFrames >> 1) & 63);
        }
        vidDraw();
        vidTimed();
        sndUpdate();
        vidMeasure();
    }
    return 0;
}
