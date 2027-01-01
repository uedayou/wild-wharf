// 画面の流れ: オープニング → 題名 → キャラクター選択 → 対戦前 → 対戦（match.c）→ 結果 → 題名。
// 勝ち抜き戦では、選択 →（地図 → 対戦前 → 対戦 → 勝ち台詞）を人数分 → エンディング。負けたらコンティニュー。練習モードは対戦だけ
#include "game.h"

#define PICK_WAIT 30    // 決めてから対戦前の画面まで
#define VS_TIME 150     // 対戦前の画面の長さ
#define SLIDE 16        // 顔が滑り込む長さ
#define LAND 8          // 題名のロゴが落ちてくる長さ
#define IDLE 900        // 題名で何もしなければ、プレイデモへ
// オープニング: 夜の港 → 夜明け（ここまで CUT0）→ 1人ずつの紹介（1人 CUT）→ 題名
#define CUT0 330
#define CUT 110
#define PLAY_TIME 1220  // プレイデモの長さ
#define PLAY_FADE 80    // その最後の、曲と画面が消えていく長さ

u8 scrState, scrDone;
u8 scrSide; // 0 = 自分を選んでいる、1 = 相手を選んでいる
u16 scrT;
u8 scrFree, scrStage;
u8 scrDuel;                 // FREE MATCH を、2人で戦う
u8 scrWatch;                // FREE MATCH を、CPU同士で戦わせて見る
u8 scrPlays;
u8 scrSecret;               // 隠しコマンドが入った。電源を切るまで
u8 scrKeys;                 // 隠しコマンドの、合っている長さ
u8 scrFoes, scrClean;       // 勝ち抜き戦の相手の人数、一度もコンティニューしていない
s16 scrMarkX, scrMarkY;
u8 scrCount;                // コンティニューの残り。10 = 時間切れ
const char *scrStr;         // 1文字ずつ出している文
u8 scrStrC, scrStrC0, scrStrR;

#define MAP_WAIT 40         // 地図: 印が動き出すまで、動く長さ（64）、対戦前の画面まで
#define MAP_TIME 170
#define QUOTE_TIME 330
#define BONUS_TIME 200      // 「BONUS STAGE」の画面
// エンディングの曲の時刻。鳴り始めからのフレーム数。譜面を変えたら測り直す
#define SONG_LEAD 1134      // 前奏が終わり、旋律が始まる
#define SONG_LAST 5483      // 最後の和音
#define SONG_OVER 5650      // 鳴り終わる
#define DEMO_LOAD 40        // 対戦の画面を作る長さ
#define THANKS_TIME 900     // お礼の画面
const u8 scrMapX[CHARS] = {208, 32, 216, 120, 32, 56, 200, 88, 32, 144, 88, 152, 88}; // 地図の建物の場所と同じ
const u8 scrMapY[CHARS] = {136, 56, 68, 192, 104, 196, 192, 104, 152, 144, 56, 56, 152};

u8 scrOrder[CHARS]; // 勝ち抜き戦の相手の順番

void scrShuffle(void) // 自分を決めた後に、相手の順番を決める。ふつうの人はランダム、ボスは最後に番号の順。隠しボスは scrQuote() が足す
{
    u8 i, k, n = 0, c;
    u16 s = cpuSeed * 25173 + vidFrames; // 題名で押した時機と、決定した時機
    for (i = 0; i < 4; i++) { s = s * 25173 + 13849; s ^= s >> 7; }
    for (c = 0; c < HIDDEN; c++) if (c != fgtChar[0]) { scrOrder[n] = c; n++; }
    for (i = n - 1; i; i--) {
        s = s * 25173 + 13849; s ^= s >> 7;
        k = (s >> 8) % (u16)(i + 1); // cpuRand() は、近い種から似た並びが出るので使わない
        c = scrOrder[i]; scrOrder[i] = scrOrder[k]; scrOrder[k] = c;
    }
    for (c = HIDDEN + 1; c < CHARS; c++) if (c != fgtChar[0]) { scrOrder[n] = c; n++; }
    scrFoes = n; scrClean = 1;
    recReset();
}

#define scrFoe(n) scrOrder[n] // n 人目の相手

void scrSay(u8 c, u8 r, const char *s) // 文を1文字ずつ出し始める
{
    scrStr = s; scrStrC = c; scrStrC0 = c; scrStrR = r;
}

void scrTalk(void) // 2フレームに1文字
{
    if (scrStr == 0 || (scrT & 1)) return;
    if (*scrStr == 0) { scrStr = 0; return; }
    if (*scrStr == 10) { scrStrC = scrStrC0; scrStrR += 2; }
    else { hudCell(scrStrC, scrStrR, (*scrStr - 32) | 0x2800); scrStrC++; }
    scrStr++;
}

void scrBig(u8 r, const char *s) // 大きい文字を中央に書く
{
    u8 c = 0;
    while (s[c]) c++;
    c = 16 - c;
    while (*s) { hudGlyph(c, r, *s, 0x2C00); c += 2; s++; }
}

#define T_EDGE 507 // BG3の枠の部品: 角、横、縦。反転して使う
void scrFrame(u8 i, u16 a) // 顔（4x4マス）の縁に枠を重ねる。a = 0 なら消す
{
    u8 c = vidFaceC[i], r = vidFaceR[i], k;
    hudCell(c, r, a ? a | T_EDGE : 0);
    hudCell(c + 3, r, a ? a | T_EDGE | 0x4000 : 0);
    hudCell(c, r + 3, a ? a | T_EDGE | 0x8000 : 0);
    hudCell(c + 3, r + 3, a ? a | T_EDGE | 0xC000 : 0);
    for (k = 1; k < 3; k++) {
        hudCell(c + k, r, a ? a | (T_EDGE + 1) : 0);
        hudCell(c + k, r + 3, a ? a | (T_EDGE + 1) | 0x8000 : 0);
        hudCell(c, r + k, a ? a | (T_EDGE + 2) : 0);
        hudCell(c + 3, r + k, a ? a | (T_EDGE + 2) | 0x4000 : 0);
    }
}

u8 scrFade; // プレイデモの終わりに、曲と画面が消えるまでの残り。0 = まだ
u8 scrPick[2]; // 枠と印が付いている人。255 = なし

void scrShowPick(void) // 枠、顔の下の印、足元の名前。選んでいる側は黄色
{
    u8 i, c, n;
    u16 a;
    for (i = 0; i < 2; i++) {
        c = scrPick[i];
        if (c != 255 && c != fgtChar[0] && (scrFree == 0 || c != fgtChar[1])) { scrFrame(c, 0); hudText(vidFaceC[c], vidFaceR[c] + 4, "    ", 0x2800); }
    }
    for (i = 0; i < 2; i++) {
        c = fgtChar[i];
        n = i && scrFree && c == fgtChar[0]; // 2人が同じ顔の上
        a = scrSide == i || n ? 0x2C00 : 0x2800;
        if (i == 0 || scrFree) {
            scrPick[i] = c;
            scrFrame(c, a);
            hudText(vidFaceC[c], vidFaceR[c] + 4, n ? (scrDuel ? "1P2P" : scrWatch ? "CPU " : "1CPU") : i && scrDuel ? " 2P " : i || scrWatch ? "CPU " : " 1P ", a);
        } else { scrPick[i] = 255; continue; } // 勝ち抜き戦の相手は、まだ決まっていない
        a = scrSide == i ? 0x2C00 : 0x2800;
        for (n = 0; chrName(c)[n]; n++);
        hudText(i ? 18 : 8, 14, "      ", 0x2800);
        hudText(i ? 24 - n : 8, 14, chrName(c), a);
    }
}

void scrMode(void) // FREE MATCH の下の1行。だれとだれが戦うか
{
    hudText(3, 27, scrDuel ? "L R  1P VS 2P       A OK" : scrWatch ? "L R  CPU VS CPU     A OK" : "L R  1P VS CPU      A OK", 0x2800);
}

const char *scrTag(u8 c) // 紹介の一言
{
    if (c == C_KAI) return "WIND OF THE DOCKS";
    if (c == C_DOGAN) return "BREAKER OF STONE";
    if (c == C_RAIGA) return "THUNDER OF THE RING";
    if (c == C_HANUL) return "KICK OF THE HIGH PEAK";
    if (c == C_JIG) return "BEAT OF THE NIGHT STREET";
    if (c == C_MIKADO) return "MASTER OF THE HARBOR";
    if (c == C_KAJI) return "KEEPER OF THE LAST FERRY";
    if (c == C_BALDUR) return "LORD OF THE FROZEN CASTLE";
    if (c == C_YAMATO) return "NAMELESS MOUNTAIN";
    if (c == C_GENSAI) return "MASTER OF THE TEA HOUSE";
    if (c == C_SOMA) return "MOON ON STILL WATER";
    return c == C_MISAKI ? "SPARK OF THE HARBOR" : "FLAME IN THE DUSK";
}

void scrName(u8 r, u8 side, u8 c) // 大きい名前を、画面の左半分か右半分の中央に書く
{
    const char *s = chrName(c);
    u8 n = 0;
    while (s[n]) n++;
    n = (side ? 24 : 8) - n;
    while (*s) { hudGlyph(n, r, *s, 0x2C00); n += 2; s++; }
}

u16 scrSong; // エンディングの曲が鳴り始めた時刻

void scrClear(void) // 文字を全部消す。画面を消している間だけ
{
    hudInit();
    dmaCopyVram((u8 *)hudMap, 0x7000, 2048);
}

void scrMove(u8 right) // 左右で選ぶ。端で止まる
{
    u8 c = fgtChar[scrSide];
    if (c == HIDDEN) c = right ? C_AKEBI : C_MISAKI; // 上の中央から
    else {
        if (right) { if (c == CHARS - 1 || (CHARS == HIDDEN + 1 && c == HIDDEN - 1)) return; c++; if (c == HIDDEN) c++; }
        else { if (c == 0) return; c--; if (c == HIDDEN) c--; }
    }
    fgtChar[scrSide] = c;
    if (scrSide == 0 && fgtChar[1] == c) fgtChar[1] = c == C_KAI ? C_DOGAN : C_KAI;
}

void scrJump(u8 dn) // 上下で段を移る
{
    u8 c = fgtChar[scrSide];
    if (c == HIDDEN) { if (dn == 0) return; c = C_MISAKI; }
    else if (c < 6) {
        if (dn) { c += 6; if (c >= HIDDEN) c++; if (c >= CHARS) return; }
        else { if (scrSecret == 0) return; c = HIDDEN; }
    } else { if (dn) return; if (c > HIDDEN) c--; c -= 6; }
    fgtChar[scrSide] = c;
    if (scrSide == 0 && fgtChar[1] == c) fgtChar[1] = c == C_KAI ? C_DOGAN : C_KAI;
}

void scrMapName(u8 c, u16 attr) // 地図の、その人の場所の下に名前を出す
{
    const char *s = chrName(c);
    u8 n = 0;
    while (s[n]) n++;
    hudText((scrMapX[c] >> 3) - (n >> 1), (scrMapY[c] >> 3) + 2, (char *)s, attr);
}

void scrGo(u8 s) // 場面を替える。絵と文字は画面を消している間に書き直す
{
    u8 i;
    sndUpdate(); // 決定の音を、画面を作り直す前に鳴らす
    setScreenOff();
    scrState = s; scrT = 0; scrDone = 0;
    scoOn = s == S_FIGHT && scrFree == 0;
    sndMute = s == S_DEMO || s == S_PLAY; vidDim = 15;
    WaitForVBlank();
    vidTitleOff();
    recStop();
    vidBox = 0;
    if (vidBoxHave) vidSync(); // 箱のタイルを、小物の絵に戻す。題名のロゴを送る前に済ませる
    scrClear();
    scrStr = 0;
    if (s != S_FIGHT && s != S_VS) { scrWatch = 0; if (s != S_SELECT) scrDuel = 0; }
    if (s == S_OPEN || s == S_TITLE || s == S_SELECT) { if (scrDuel == 0) { fgtChar[0] = C_KAI; fgtChar[1] = C_DOGAN; } mchState = M_INTRO; fgtInit(); } // 2人対戦の選び直しは、前の2人のまま
    switch (s) {
    case S_OPEN:
        sndMusic(SONG_TITLE);
        vidStage();
        vidMode = V_SCENE; vidDawn = 0; vidDawnHave = 255; vidCam = 0;
        break;
    case S_NAME:
    case S_RANK:
        if (sndFaded == 0) sndMusic(SONG_TITLE); // プレイデモの後は、曲が消えたまま見せる
    case S_MOVES:
    case S_OPTION: // 夜の港の上に書く
        vidStage();
        vidMode = V_SCENE; vidDawn = 0; vidDawnHave = 0; vidCam = 0;
        vidNight();
        if (s == S_OPTION) optGo(); else if (s == S_MOVES) movGo(); else if (s == S_NAME) scoGoName(); else scoGoRank();
        break;
    case S_TITLE:
        sndMusic(SONG_TITLE);
        vidStage();
        vidMode = V_STAGE;
        vidTitleOn();
        vidLogo = LAND << 4;
        break;
    case S_SELECT:
        vidStage();
        vidSelect();
        scrSide = 0; scrPick[0] = 255; scrPick[1] = 255;
        scrBig(1, "FIGHTER SELECT");
        hudGlyph(14, 5, 'V', 0x2C00); hudGlyph(16, 5, 'S', 0x2C00);
        if (scrFree == 0) hudGlyph(27, 9, '?', 0x2C00);
        vidCam = 128;
        fgtX[0] = 160 << 4; fgtX[1] = 352 << 4; // 顔の両脇に立たせる
        if (scrFree) scrMode(); else hudText(3, 27, "ARROWS CHANGE  Y B X A OK", 0x2800);
        scrShowPick();
        scrKeys = 0;
        break;
    case S_MAP:
        fgtChar[1] = scrFoe(scrStage);
        vidMap();
        if (fgtChar[0] >= HIDDEN) vidMapBoss(fgtChar[0]); // ボスの居場所は、現れるまで出さない
        for (i = 0; i <= scrStage; i++) if (scrFoe(i) >= HIDDEN) vidMapBoss(scrFoe(i));
        scrBig(1, "HARBOR MAP");
        if (fgtChar[1] == HIDDEN) { hudText(6, 3, "A STRANGER IS WAITING", 0x2C00); sndPlay(SFX_BELL); }
        scrMapName(fgtChar[0], 0x2800); // 名前は、自分と、もう現れた相手だけ
        for (i = 0; i < scrStage; i++) scrMapName(scrFoe(i), 0x2800);
        scrMapName(fgtChar[1], 0x2C00);
        for (i = 0; i < scrStage; i++) hudGlyph((scrMapX[scrFoe(i)] >> 3) - 1, (scrMapY[scrFoe(i)] >> 3) - 1, 'X', 0x2C00); // 倒した相手
        i = scrStage ? scrFoe(scrStage - 1) : fgtChar[0];
        scrMarkX = scrMapX[i]; scrMarkY = scrMapY[i];
        break;
    case S_QUOTE:
        vidFacesOff();
        vidFace(0, fgtChar[0]);
        vidFaceLose(1, fgtChar[1]);
        break;
    case S_CONT:
        vidFacesOff();
        vidFaceLose(0, fgtChar[0]);
        vidSlide[0] = 0;
        scrBig(2, "CONTINUE?");
        hudText(18, 18, "PRESS START", 0x2800);
        scrCount = 9; scrClean = 0;
        hudGlyph(23, 11, '9', 0x2C00);
        break;
    case S_BONUS:
        vidPicture(CHARS);
        vidSlide[0] = 256; // 白い画面だけ。文字は横から入ってくる
        break;
    case S_PIC:
        vidPicture(fgtChar[0]);
        sndMusic(SONG_END);
        scrSong = snes_vblank_count;
        break;
    case S_DEMO: // 使ったキャラクターの場所で、CPU同士が戦う
        do { fgtChar[1] = cpuRand() & 15; } while (fgtChar[1] >= CHARS || fgtChar[1] == HIDDEN || fgtChar[1] == fgtChar[0]);
        vidArena(fgtChar[0]);
        cpuLevel = 2;
        cpuInitBoth(cpuSeed ^ vidFrames);
        mchInit();
        mchState = M_FIGHT;
        scrBig(2, "THE END");
        recStart();
        break;
    case S_PLAY: // プレイデモ。曲は題名のまま
        scrPlays++; scrFade = 0;
        cpuSeed = (u16)(snes_vblank_count + scrPlays * 977) | 1;
        for (i = 0; i < 8; i++) cpuRand();
        do { fgtChar[0] = cpuRand() & 15; } while (fgtChar[0] >= HIDDEN);
        do { fgtChar[1] = cpuRand() & 15; } while (fgtChar[1] >= HIDDEN || fgtChar[1] == fgtChar[0]);
        vidArena(fgtChar[1]);
        cpuLevel = 2;
        cpuInitBoth(cpuSeed ^ vidFrames);
        mchInit();
        mchState = M_FIGHT; mchWait = 20;
        hudBar(0, MAXHP); hudBar(1, MAXHP); hudTime(mchTime); hudMarks(1);
        break;
    case S_THANKS:
        vidFacesOff();
        scrBig(11, "THANK YOU");
        scrBig(14, "FOR PLAYING");
        break;
    case S_VS:
        vidFacesOff();
        vidFace(0, fgtChar[0]);
        vidFace(1, fgtChar[1]);
        break;
    case S_FIGHT:
        sndLoad(1 + fgtChar[1]); // 対戦前の画面を飛ばしたとき
        vidArena(fgtChar[1]); // 相手の場所で戦う
        cpuLevel = 1;
        if (scrFree == 0) cpuLevel = scrStage > 2 ? 2 : scrStage; // 相手は順に強くなる
        if (fgtChar[1] >= HIDDEN) cpuLevel = 2;       // ボスと隠しボスは、いつも最も強い
        if (scrWatch) { cpuLevel = 2; cpuInitBoth(cpuSeed ^ vidFrames); } else cpuInit(cpuSeed ^ vidFrames);
        vidBox = optBox;
        mchInit();
        break;
    }
    vidDraw();
    while (hudIn != hudOut) vidSync(); // 書き終わるまで消したまま
    vidSync();
    vidSync();                         // 2人分の絵が届くのを待つ
    setScreenOn();
}

void scrOpen(u16 down) // オープニング
{
    u8 n, side;
    u16 t;
    if ((down & KEY_START) || scrT == CUT0 + CUT * HIDDEN) { scrGo(S_TITLE); return; }
    if (scrT < CUT0) {
        vidCam = scrT >> 1;
        if (scrT > 120) { t = (scrT - 120) / 12; vidDawn = t > 15 ? 15 : t; }
        if (scrT == 30) hudText(11, 3, "TWO LANES.", 0x2800);
        if (scrT == 110) hudText(11, 5, "ONE HARBOR.", 0x2800);
        if (scrT == 200) hudText(4, 7, "WHO STILL STANDS AT DAWN?", 0x2C00);
        return;
    }
    t = scrT - CUT0; n = 0;
    while (t >= CUT) { t -= CUT; n++; }
    side = n & 1;
    if (t == 0) { // 1人ずつ、左右交互に
        setScreenOff();
        WaitForVBlank();
        scrClear();
        vidFacesOff();
        vidFace(side, n);
        vidSync();
        setScreenOn();
        return;
    }
    if (t <= SLIDE) vidSlide[side] = 128 - (t << 3);
    if (t == SLIDE) { vidShake = 8; sndPlay(SFX_HIT2); scrName(11, side ^ 1, n); }
    if (t == SLIDE + 6) hudText(7, 23, scrTag(n), 0x2800);
}

void scrVs(u16 down) // 対戦前。両側から顔が滑り込む
{
    if (((down & KEY_START) && scrT > 4) || scrT == VS_TIME) { scrGo(S_FIGHT); return; }
    if (scrT <= SLIDE) { vidSlide[0] = 128 - (scrT << 3); vidSlide[1] = vidSlide[0]; }
    if (scrT == SLIDE) { vidShake = 10; sndPlay(SFX_KO); hudGlyph(14, 12, 'V', 0x2C00); hudGlyph(16, 12, 'S', 0x2C00); }
    if (scrT == SLIDE + 8) scrName(22, 0, fgtChar[0]);
    if (scrT == SLIDE + 12) scrName(22, 1, fgtChar[1]);
    if (scrT == SLIDE + 20) { // 絵が止まっている間に、相手の曲を読む
        scrT += sndLoad(1 + fgtChar[1]);
        sndMusic(SONG_BATTLE);
        if (sndKeys & KEY_START) scrGo(S_FIGHT);
    }
}

void scrMap(u16 down) // 地図。印が次の相手へ進む
{
    u8 i, t;
    if (((down & KEY_START) && scrT > 4) || scrT == MAP_TIME) { scrGo(S_VS); return; }
    if (scrT <= MAP_WAIT || scrT > MAP_WAIT + 64) return;
    t = scrT - MAP_WAIT;
    i = scrStage ? scrFoe(scrStage - 1) : fgtChar[0];
    scrMarkX = scrMapX[i] + ((((s16)scrMapX[fgtChar[1]] - scrMapX[i]) * t) >> 6);
    scrMarkY = scrMapY[i] + ((((s16)scrMapY[fgtChar[1]] - scrMapY[i]) * t) >> 6);
    if (t == 64) sndPlay(SFX_DECIDE);
}

u8 scrMore(void) // この勝利の後に、まだ相手がいるか
{
    if (scrStage + 1 < scrFoes) return 1;
    return scrClean && fgtChar[0] != HIDDEN && fgtChar[1] != HIDDEN; // 一度もコンティニューしなければ、隠しボスが出る
}

void scrNext(void) // 次の相手の地図、「BONUS STAGE」、エンディングのどれかへ進む
{
    u8 more = scrMore();
    scrStage++;
    if (more && scrStage == scrFoes) { scrOrder[scrFoes] = HIDDEN; scrFoes++; }
    if (more == 0) scrGo(S_PIC);
    else scrGo(scrFoe(scrStage) == HIDDEN ? S_BONUS : S_MAP);
}

void scrWon(void) // 勝った後。ミカドとヤマトの後は、勝ち台詞を出さずに「BONUS STAGE」かエンディングへ進む
{
    if (scrFree == 0 && (fgtChar[1] == C_MIKADO || fgtChar[1] == HIDDEN)) scrNext();
    else scrGo(S_QUOTE);
}

void scrQuote(u16 down) // 勝ち台詞
{
    if (((down & KEY_START) && scrT > SLIDE) || scrT == QUOTE_TIME) { scrNext(); return; }
    if (scrT <= SLIDE) { vidSlide[0] = 128 - (scrT << 3); vidSlide[1] = vidSlide[0]; }
    if (scrT == SLIDE) scrBig(2, chrWins(fgtChar[0]));
    if (scrT == SLIDE + 10) scrSay(3, 23, stoQuote(fgtChar[0], fgtChar[1]));
    scrTalk();
}

void scrCont(u16 down) // コンティニュー。約1秒に1つ減る。Y B X A で早められる
{
    if (scrCount == 10 && scrT == 30) { scrT += sndLoad(0); if (sndKeys & KEY_START) scoEnd(S_TITLE); return; } // 題名へ戻る前に読んでおく
    if (scrCount == 10) { if (scrT == 180 || ((down & KEY_START) && scrT > 20)) scoEnd(S_TITLE); return; }
    if ((down & KEY_START) && scrT > 4) { scoFlush(); if (scoCont < 99) scoCont++; sndPlay(SFX_DECIDE); scrGo(S_VS); return; } // 得点は続きから。下の2けたが回数
    if (scrT < 61 && ((down & (KEY_Y | KEY_B | KEY_X | KEY_A)) == 0 || scrT < 8)) return;
    scrT = 0;
    if (scrCount) { scrCount--; hudGlyph(23, 11, '0' + scrCount, 0x2C00); sndPlay(SFX_CURSOR); return; }
    scrCount = 10;
    hudGlyph(23, 11, ' ', 0);
    hudText(18, 18, "           ", 0x2800);
    scrBig(2, "GAME OVER");
    sndPlay(SFX_KO);
}

void scrBonus(u16 down) // 隠しボスが出る合図。筆文字が飛び込んで来て、止まる
{
    if (((down & KEY_START) && scrT > 40) || scrT == BONUS_TIME) { scrGo(S_MAP); return; }
    if (scrT == 2) sndPlay(SFX_BELL);
    if (scrT >= 24 && scrT <= 32) vidSlide[0] = (32 - scrT) << 5;
    if (scrT == 32) { vidShake = 14; sndPlay(SFX_KO); }
}

void scrPic(u16 down) // 一枚絵と、その人の一言
{
    if ((down & KEY_START) && scrT > 60) { spcStop(); scrGo(S_THANKS); return; }
    if ((u16)(snes_vblank_count - scrSong) >= SONG_LEAD - DEMO_LOAD) { scrGo(S_DEMO); return; } // 前奏の間だけ
    if (scrT == 40) scrSay(3, 19, stoLast(fgtChar[0]));
    scrTalk();
}

void scrDemo(u16 down) // エンディングの曲の間、CPU同士が戦い続ける。曲の終わりに合わせて暗くする
{
    u8 i;
    u16 t = snes_vblank_count - scrSong;
    if ((down & KEY_START) && scrT > 30) { spcStop(); scrGo(S_THANKS); return; }
    if (t >= SONG_OVER) { vidDim = 0; scrGo(S_THANKS); return; }
    if (t > SONG_LAST) { t = (t - SONG_LAST) / 11; vidDim = t > 15 ? 0 : 15 - t; }
    recUpdate(snes_vblank_count - scrSong, SONG_LAST);
    cpuBoth();
    fgtUpdate();
    fgtSparkBlock = 0; // 成績の顔が絵の場所を借りているので、当たった火花で代える
    for (i = 0; i < 2; i++) { // 倒れても、すぐ起き上がって続ける。体力は出していない
        fgtDead[i] = 0;
        fgtHp[i] = scrT & 512 ? LOW_HP : MAXHP; // 超必殺技が使える時間と、使えない時間
    }
}

const char scrPress[] = "PRESS ANY BUTTON";

void scrPlay(u16 down) // プレイデモ。どのボタンでも題名へ。1ラウンドが終わるか、時間が来たら、曲と画面を消してハイスコアの一覧へ
{
    u8 i, k;
    if (down && scrT > 8) { scrGo(S_TITLE); return; }
    if (scrFade) {
        scrFade--;
        if (scrFade == 0) { scoNext = S_OPEN; vidDim = 0; scrGo(S_RANK); return; }
        if (scrFade < 60) vidDim = scrFade >> 2;
    } else if (scrT == PLAY_TIME - PLAY_FADE || (mchState == M_END && mchWait == 90)) { scrFade = PLAY_FADE; sndFade(); }
    k = (scrT - 1) & 63; // 点滅（scrT は1から始まる）。1回に書き換えると処理落ちするので、4文字ずつ
    if (k < 4) for (i = k << 2; i < (k << 2) + 4; i++) hudCell(8 + i, 12, (scrPress[i] - 32) | 0x2C00);
    if (k >= 44 && k < 48) for (i = (k - 44) << 2; i < ((k - 44) << 2) + 4; i++) hudCell(8 + i, 12, 0);
    if (mchState == M_FIGHT) cpuBoth();
    mchUpdate(0);
}

void scrThanks(u16 down)
{
    if (((down & KEY_START) && scrT > 30) || scrT == THANKS_TIME) scoEnd(S_OPEN);
}


u8 scrCur; // 題名の選択肢。0 ARCADE、1 FREE MATCH、2 OPTION、3 MOVES（技表）。並びは 0、1、3、2
const u8 scrCurNext[4] = {1, 3, 0, 2}, scrCurPrev[4] = {2, 0, 3, 1};
void scrMenu(void) // 題名の下の選択肢
{
    hudText(0, 26, scrCur ? " ARCADE" : ">ARCADE", scrCur ? 0x2800 : 0x2C00);
    hudText(7, 26, scrCur == 1 ? ">FREE MATCH" : " FREE MATCH", scrCur == 1 ? 0x2C00 : 0x2800);
    hudText(18, 26, scrCur == 3 ? ">MOVES" : " MOVES", scrCur == 3 ? 0x2C00 : 0x2800);
    hudText(24, 26, scrCur == 2 ? ">OPTION" : " OPTION", scrCur == 2 ? 0x2C00 : 0x2800);
}

const u16 scrCode[6] = {KEY_LEFT, KEY_RIGHT, KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_UP};

void scrUpdate(u16 down) // 題名とキャラクター選択
{
    u16 k;
    scrT++;
    switch (scrState) {
    case S_MAP: scrMap(down); return;
    case S_QUOTE: scrQuote(down); return;
    case S_CONT: scrCont(down); return;
    case S_BONUS: scrBonus(down); return;
    case S_PIC: scrPic(down); return;
    case S_DEMO: scrDemo(down); return;
    case S_THANKS: scrThanks(down); return;
    case S_PLAY: scrPlay(down); return;
    }
    if (scrState == S_OPEN) { scrOpen(down); return; }
    if (scrState == S_VS) { scrVs(down); return; }
    if (scrState == S_OPTION) { optUpdate(down); return; }
    if (scrState == S_MOVES) { movUpdate(down); return; }
    if (scrState == S_NAME) { scoUpName(down, scrT); return; }
    if (scrState == S_RANK) { scoUpRank(down, scrT); return; }
    fgtIn[0] = 0; fgtIn[1] = 0;
    fgtUpdate();
    if (scrState == S_TITLE) {
        if (scrT <= LAND) { // ロゴが落ちてくる
            vidLogo = (LAND - scrT) << 4;
            if (scrT == LAND) { vidShake = 10; sndPlay(SFX_QUAKE); }
        }
        if (scrT == IDLE) { scrGo(S_PLAY); return; }
        if (scrT == LAND + 1) scrMenu();
        if (scrT > LAND && (down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_SELECT))) {
            if (down & (KEY_UP | KEY_LEFT)) scrCur = scrCurPrev[scrCur]; else scrCur = scrCurNext[scrCur];
            scrT = LAND + 1; sndPlay(SFX_CURSOR); scrMenu();
        }
        if ((down & KEY_START) && scrCur == 2) { sndPlay(SFX_DECIDE); scrGo(S_OPTION); return; }
        if ((down & KEY_START) && scrCur == 3) { sndPlay(SFX_DECIDE); scrGo(S_MOVES); return; }
        if (down & KEY_START) { scrFree = scrCur; scrStage = 0; scoReset(); scoCont = 0; cpuSeed = vidFrames; sndPlay(SFX_DECIDE); scrGo(S_SELECT); } // 押した時機を乱数の種にする
        return;
    }
    if (padsCurrent(0) & KEY_SELECT) { // 隠しコマンド: SELECT を押したまま ← → ← → ↑ ↑
        k = down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT);
        if (k && scrSecret == 0 && scrDone == 0) {
            if (k == scrCode[scrKeys]) scrKeys++; else scrKeys = 0;
            if (scrKeys == 6) { scrSecret = 1; sndPlay(SFX_BELL); scrGo(S_SELECT); return; }
        }
        if (k) return;
    }
    if (scrDone) {
        scrDone--;
        if (scrDone == 0) scrGo(scrFree ? S_VS : S_MAP);
        return;
    }
    if (scrFree && scrSide == 0 && scrDuel == 0 && (padsDown(1) & KEY_START)) { // 2Pの START で参加
        scrWatch = 0; scrDuel = 1; sndPlay(SFX_BELL); scrShowPick(); scrMode();
        return;
    }
    if (scrDuel && scrSide) down |= padsDown(1); // 2人目は、2Pが選ぶ（1Pが代わりに選んでもよい）
    if (down & (KEY_LEFT | KEY_RIGHT)) {
        scrMove((down & KEY_RIGHT) ? 1 : 0);
        sndPlay(SFX_CURSOR);
        scrShowPick();
    }
    if (down & (KEY_UP | KEY_DOWN)) {
        scrJump((down & KEY_DOWN) ? 1 : 0);
        sndPlay(SFX_CURSOR);
        scrShowPick();
    }
    if (scrFree && scrSide == 0 && (down & (KEY_L | KEY_R))) { // 1P対CPU → CPU対CPU → 1P対2P
        k = scrDuel ? 2 : scrWatch;
        if (down & KEY_R) k = k == 2 ? 0 : k + 1; else k = k ? k - 1 : 2;
        scrWatch = k == 1; scrDuel = k == 2;
        sndPlay(SFX_CURSOR); scrShowPick(); scrMode();
        return;
    }
    if (down & (KEY_START | KEY_Y | KEY_B | KEY_X | KEY_A)) {
        sndPlay(SFX_DECIDE);
        fgtWin[scrSide] = 1;
        if (scrFree == 0) scrShuffle();
        if (scrSide || scrFree == 0) scrDone = PICK_WAIT;
        else { scrSide = 1; scrShowPick(); }
    } else if (scrSide && (down & KEY_SELECT)) { // 自分を選び直す
        sndPlay(SFX_CURSOR);
        scrSide = 0; fgtWin[0] = 0; scrShowPick();
    }
}
