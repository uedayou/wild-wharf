// 画面。毎フレームの順序: vidSync() → ゲームの処理 → vidDraw() → vidMeasure()
#include "game.h"
#include "gen_title.h"
extern u8 voxOn, voxWant;

extern u8 oamMemory[];
extern char box_til[], box_pal[], fxa_til[], fxb_til[], fxc_til[], fxset_pal[], hit_pal[];
extern char near_til[], near_til_end[], near_map[], far_til[], far_til_end[], far_map[], stage_pal[], fx_til[], fx_til_end[], fx_pal[], hud_til[], hud_til_end[], hud_pal[], chr_pal[], map_til[], map_til_end[], map_map[], map_pal[], map_boss_yamato[], map_boss_kaji[], map_boss_baldur[], map_boss_mikado[];
#define STAGE_DATA(k) extern char k##_near_til[], k##_near_til_end[], k##_far_til[], k##_far_til_end[], k##_stage_pal[];
STAGE_DATA(kai) STAGE_DATA(dogan) STAGE_DATA(misaki) STAGE_DATA(akebi) STAGE_DATA(soma) STAGE_DATA(raiga) STAGE_DATA(hanul) STAGE_DATA(jig) STAGE_DATA(gensai) STAGE_DATA(yamato) STAGE_DATA(kaji) STAGE_DATA(baldur) STAGE_DATA(mikado)
extern char face_pal[], sel_pal[], dawn_pal[], sel_til[], sel_til_end[], face_kai_map[], face_dogan_map[], face_misaki_map[], face_akebi_map[], face_soma_map[], face_raiga_map[], face_hanul_map[], face_jig_map[], face_gensai_map[], face_yamato_map[], face_kaji_map[], face_baldur_map[], face_mikado_map[];
extern char face_kai_til[], face_kai_til_end[], face_dogan_til[], face_dogan_til_end[], face_misaki_til[], face_misaki_til_end[], face_akebi_til[], face_akebi_til_end[], face_soma_til[], face_soma_til_end[], face_raiga_til[], face_raiga_til_end[], face_hanul_til[], face_hanul_til_end[], face_jig_til[], face_jig_til_end[], face_gensai_til[], face_gensai_til_end[], face_yamato_til[], face_yamato_til_end[], face_kaji_til[], face_kaji_til_end[], face_baldur_til[], face_baldur_til_end[], face_mikado_til[], face_mikado_til_end[];

u16 vidRest, vidGap[2]; // vidsend.asm の計算用、VRAMにあるコマの上下の空白の段の数
u16 vidPose, vidDest, vidLine, vidWorst, vidBusy, vidFrames, vidLate, vidBoot;
s16 vidCam;
u16 vidWant[2], vidHave[2]; // 出したいコマ、VRAMにあるコマ
u8 vidLast;                 // 前のフレームに送った方
// 大きい人（IS_BIG）は、体の写っている16x16のマスだけを並べる。マスの位置は data/body.blk
u16 blkIdx, blkN, blkK, blkFlip;
s16 blkX, blkY, blkPx, blkPy;
u16 blkSeen[2]; // blkWide を調べたコマ
u8 blkWide[2]; // 横長のコマの番号（chrWide[]）。0 = ふつうのコマ、255 = 大きい人
u8 vidHold;  // 次のフレームは、コマを送らない（文字の転送と重なって間に合わないとき。マスの並べ方も前のまま）
u16 vidTorn; // マスの並べ方と、VRAMの絵が食い違ったフレームの数。0のはず
u8 vidSkip; // このフレームは描き直さない
u8 vidSkipped; // 前のフレームも描き直さなかった（2回は続けない）
u16 vidStart; // 描き始めた走査線（計測用）
#define BOX_LIMIT 150  // 判定の箱を出しているとき、演出を描き始めてよい走査線
#define DRAW_BOX 92    // 判定の箱を出しているとき。声が鳴っている間は、もっと早く見切る（声の補給を優先する）
u16 vidEnd; // 描き終わりがこれより遅くなりそうなら、次に回す。声の蓄えが少ない間は早い（sndUpdate() が決める）
u16 vidCost; // 前に描いたとき、描き始めから描き終わりまでにかかった走査線
#define DRAW_LIMIT 104 // 描き始めがこれより遅ければ、次のフレームに回す
u8 blkOn; // 大きい人が、画面かVRAMにいる
u8 blkTile, blkAttr, blkBit[4]; // blkBit = vidX9 の写し（アセンブリから読む）
u16 blkWant[2], blkHave[2], blkShow[2]; // 出したいコマ、VRAMにあるコマ、次に映るコマの、表の番号。0 = 大きい人ではない

u8 vidMode;
u16 vidBoxEnd;               // いま描いている人の、枠の場所の終わり
u16 vidMiss;                 // 箱を出している間に、演出を休んだ回数
u8 vidBox, vidBoxHave;       // 判定の箱を表示する、VRAMに箱のタイルが入っている
u8 vidHome;                 // 出ているステージ（C_KAI〜）。255 = 夕暮れの港
u8 vidDawn, vidDawnHave;    // V_SCENE の空の色。0 = 夜 〜 15 = 夕焼け
u8 vidShake;                // 画面を揺らす残り
s16 vidSlide[2], vidLogo;   // 顔を外へずらす量、BG3を上へずらす量
s16 vidLogoHave;            // スプライトに書いた量
u8 vidTitle;                // 題名のロゴを出している（1）、エンディングの成績を流している（2。record.c）
extern char title_til[], title_pal[];
u16 vidRowBuf[32];

// ---- スプライトの一覧。毎フレーム作り直す。先に書いたものが手前 ----
u16 vidPos, vidOld;
u8 vidHi;
u8 vidPalHave[2];           // スプライトのパレット0（1P）と1（2P）に、だれの色が入っているか。2は小物、7はオーラ。3〜6は空き
const u16 vidRow[CHARS] = {0, POSES, POSES * 2, POSES * 3, POSES * 4, POSES * 5, POSES * 6, POSES * 7, POSES * 8, POSES * 9, POSES * 10, POSES * 11, POSES * 12};
const u8 vidFacePal[6] = {4, 5, 6, 7, 1, 3}; // 選択画面の顔の、背景のパレット。2人で1組
#define SEL_FLOOR 13 // 選択画面の床の段。3段の下は、顔の一覧の地
#define SEL_UP 88    // 選択画面で、2人を上げるドット数（足元が床に乗る）
#define SKY_COL 0 // 遠景の10段目で、平らな空のタイルがある列
const u8 vidFaceC[13] = {1, 6, 11, 17, 22, 27, 1, 6, 11, 14, 17, 22, 27}; // 顔（4x4マス）は、画面の下に6人×2段。ヤマトは上の中央、VS の下
const u8 vidFaceR[13] = {17, 17, 17, 17, 17, 17, 22, 22, 22, 8, 22, 22, 22};
const u8 vidX9[4] = {1, 4, 16, 64};
const u8 vidBig[4] = {2, 8, 32, 128};
#define ATTR(prio, pal) (((prio) << 4) | ((pal) << 1))
#define FLIP 0x40
#define VFLIP 0x80
#define HIGH_TILES 1 // スプライトの256番からの表を使う
#define BOOT 87 // 起動にかけるフレーム数。準備は今72フレームで終わる（ほとんどは音の読み込み）。変えたら自動テストの時機も変える。人が増えると、main() より前の変数の準備が延びて全体が1フレーム遅れることがある（8人目で90から89、11人目で88、12人目で89、ハヌルの追加のコマで87にした）。vidFrames が200フレーム目に110になるように合わせる
#define HOLD_CELLS 3 // 大きい人や横長のコマがいるとき、文字がこれ以上たまっていたら、コマの転送を次に回す
#define SEND_LIMIT 236 // これより後の走査線からは、コマの転送を始めない

void vidSpr(s16 x, s16 y, u8 tile, u8 attr, u8 big)
{
    u8 *o;
    u8 k;
    if (x <= -32 || x >= 256 || y <= -32 || y >= 224 || vidPos >= 512) return;
    o = oamMemory + vidPos;
    o[0] = x;
    o[1] = y;
    o[2] = tile;
    o[3] = attr;
    k = (vidPos >> 2) & 3;
    if (x < 0) vidHi |= vidX9[k];
    if (big) vidHi |= vidBig[k];
    if (k == 3) { oamMemory[512 + (vidPos >> 4)] = vidHi; vidHi = 0; }
    vidPos += 4;
}

extern char chr2_pal[];
u8 vidPalWant(u8 i) // その人の色の番号。同じ人同士なら、2人目は2Pカラー（128を足す）
{
    if (i && fgtChar[0] == fgtChar[1]) return fgtChar[1] | 128;
    return fgtChar[i];
}

void vidSendPal(u8 i)
{
    u16 k = (u16)fgtChar[i] << 5;
    vidPalHave[i] = vidPalWant(i);
    if (vidPalHave[i] & 128) dmaCopyCGram(chr2_pal + k, 144, 32); else dmaCopyCGram(chr_pal + k, i ? 144 : 128, 32);
}

// ---- カジの棹 ----
// 32x32の絵5枚（0、22、45、67、90度）を、縦横に返した2枚で1本にする。逆の傾きは左右反転。色はカジの体と同じパレット。
// 小物の置き場所は満杯なので、相手が使わない5枠を棹の絵に差し替え、カジがいなくなったら戻す（1フレームに1枠）
// ---- 人ごとの小物 ----
// 1人に 32x32 を8枚と、専用の15色（1Pは4番、2Pは5番の組）。人が替わったら、1フレームに1枚ずつ送る。カジの8枚は、棹5枚、炎の輪の4分の1、炎
const u8 fxSlot[16] = {64, 68, 72, 76, 128, 132, 136, 140,  0, 4, 8, 12, 192, 196, 200, 204};
u8 fxSheet[2]; // 小物の組。0 = ふつう。カイの1 = 旋風落としの弧、2 = 突風拳の気。ミカドの1と2 = 日輪落としの残像（濃い、筋）、アケビの1 = 百夜の炎の、炎になった体、2 = 篝火の炎
u8 vidFire; // このフレームに炎の体を描いた人（1 = 1P、2 = 2P）。ふつうの体は描かない
u8 fxHave[2], fxLeft[2], poleOk; // だれの絵が入っているか、残りの枚数、2人とも済んだか
#define FX_ATTR(i) (ATTR(2, 4) + ((i) << 1) | HIGH_TILES)
const s8 poleC[8] = {26, 24, 18, 10, 0, -10, -18, -24}, poleS[8] = {0, 10, 18, 24, 26, 24, 18, 10}; // 先の位置
u8 arcOn; // このフレームに足の残像を描いた

void vidFxPut(u8 i, u8 n) // i の小物の n 枚目を送る
{
    u8 c = fgtChar[i], k;
    u8 *p;
    u16 d;
    if (c < 7) p = (u8 *)fxa_til + ((u16)c << 12); else { c -= 7; p = (u8 *)fxb_til + ((u16)c << 12); }
    if (fxSheet[i]) { if (fgtChar[i] == C_AKEBI) { if (fxSheet[i] == 1) p = (u8 *)fxa_til + 0x7000; else p = (u8 *)fxc_til + 0x4000; } else if (fgtChar[i] == C_MISAKI) p = (u8 *)fxc_til + 0x2000; else if (fgtChar[i] == C_DOGAN) p = (u8 *)fxc_til + 0x3000; else if (fgtChar[i] == C_KAI) p = (u8 *)fxc_til + ((u16)(fxSheet[i] - 1) << 12); else p = (u8 *)fxb_til + ((u16)(5 + fxSheet[i]) << 12); }
    p += (u16)n << 9;
    if (i) n += 8;
    d = 0x1000 + ((u16)fxSlot[n] << 4);
    for (k = 0; k < 4; k++) { dmaCopyVram(p, d, 128); p += 128; d += 256; }
}

u8 vidFxSend(void) // 違っていれば1枚だけ送る。送ったら1
{
    u8 i;
    for (i = 0; i < 2; i++) {
        if (fxHave[i] != fgtChar[i]) { fxHave[i] = fgtChar[i]; fxLeft[i] = 8; fxSheet[i] = 0; poleOk = 0; }
        if (fxLeft[i] == 0) continue;
        vidReadLine();
        if (vidLine < 225 || vidLine > 246) return 1; // 文字の転送と重なって時間がなければ、次のフレームに回す
        fxLeft[i]--;
        if (fxLeft[i] == 7) dmaCopyCGram(fxset_pal + ((u16)fgtChar[i] << 5), i ? 208 : 192, 32);
        vidFxPut(i, fxLeft[i]);
        if (poleOk && fgtChar[i] != C_DOGAN && fxLeft[i] == (fgtChar[i] == C_AKEBI ? 1 : 2)) fxLeft[i] = 0; // 組の入れ替えは、違う絵だけ
        vidReadLine();
        if (vidLine < 225) vidLine += 262;
        if (vidLine > vidWorst) vidWorst = vidLine;
        return 1;
    }
    poleOk = 1;
    return 0;
}

void vidGeyser(u8 i, s16 x, s16 y, u8 a, u8 left) // 風の柱。(x, y) = 足元の中心、a = 当たり始めからのフレーム、left = 終わるまでのフレーム
{
    u8 r = FX_ATTR(i), n = 1, t = 2, q; // n = 積む枚数、t = 一番上の絵の番号
    s16 h;
    if (a < 4 || left < 4) { t = 2; } else if (a < 8 || left < 10) { t = 6; n = 2; } else { t = 3; n = 3; }
    q = (vidFrames >> 1) & 3; if (q == 3) q = 1; // 上の段ほど大きく上下に揺れる。縦の筋なので、重なりは目立たない
    h = y - 31;
    x -= 32;
    if (i) t += 8;
    for (t += n; n; n--) {
        t--;
        vidSpr(x, h, fxSlot[t], r, 1); vidSpr(x + 32, h, fxSlot[t], r | FLIP, 1);
        h -= 32; h += q;
    }
}

void vidPalm(u8 i, s16 x, s16 y) // 気破。突き出した手のひらの前の、丸い気
{
    u8 t = (vidFrames & 2) ? 2 : 3;
    if (i) t += 8;
    vidSpr(x - 16 + (fgtLeft[i] ? -42 : 42), y - 72, fxSlot[t], FX_ATTR(i), 1);
}

const s8 sunDX[6] = {-21, 11, 43, 12, 44, 66}, sunDY[6] = {44, 44, 44, 12, 12, -20}; // 円の中心から。絵の並びと同じ順

void vidSun(u8 i, s16 x, s16 y) // 日輪落とし。頭の前の上から、体の前を通って足元の後ろへ抜ける三日月。(x, y) = 足元の中心
{
    u8 k, t = i ? 10 : 2, f = FX_ATTR(i);
    if (fgtLeft[i]) { f |= FLIP; x += 4 - 32; } else x -= 4;
    y -= 70;
    for (k = 0; k < 6; k++, t++) vidSpr(fgtLeft[i] ? x - sunDX[k] : x + sunDX[k], y + sunDY[k], fxSlot[t], f, 1);
}

void vidSheet(u8 i, u8 n) // 小物の組を替える（ミカドとアケビ）。1フレームに1枚ずつ、弧の振り始めの側から
{
    if (fxSheet[i] == n || poleOk == 0) return;
    fxSheet[i] = n; fxLeft[i] = n ? 8 : fgtChar[i] == C_AKEBI ? 7 : fgtChar[i] == C_KAI ? 8 : 4;
}

void vidStick(u8 i, s16 x, s16 y, u8 a) // 中心が (x, y)、向きが a の棹。色は体と同じ
{
    u8 attr = ATTR(2, i) | HIGH_TILES, *s = (u8 *)fxSlot;
    if (i) s += 8;
    if (a < 5) { a = s[a]; vidSpr(x - 3, y - 28, a, attr, 1); vidSpr(x - 28, y - 3, a, attr | FLIP | VFLIP, 1); }
    else { a = s[8 - a]; vidSpr(x - 28, y - 28, a, attr | FLIP, 1); vidSpr(x - 3, y - 3, a, attr | VFLIP, 1); }
}

void vidRing(u8 i, s16 x, s16 y) // 炎の輪。直径80。4分の1の絵（32x32が1枚と、上の縁の16x16が2枚）を返して並べる。大きい炎が2つ、輪の上を回る
{   // vidSpr() を12回呼ぶと処理落ちするので、4枚の区切りにそろえて、2バイトずつじかに書く。画面の外の枚は、x の9ビット目で隠れる
    u8 a = FX_ATTR(i), h, k = 7 - ((vidFrames >> 1) & 7);
    u8 *o;
    u16 *w;
    u16 t, q, f, g, l, r, top, bot;
    s16 p = poleC[k], v = poleS[k];
    k = i ? 13 : 5;
    h = fxSlot[k + 1];
    p += p >> 2; v += v >> 2;
    vidSpr(x + p - 16, y - v - 16, h, a, 1);
    vidSpr(x - p - 16, y + v - 16, h, a | FLIP, 1);
    if (vidPos > 448) return;
    while (vidPos & 12) { oamMemory[vidPos + 1] = 224; if ((vidPos & 12) == 12) { oamMemory[512 + (vidPos >> 4)] = vidHi; vidHi = 0; } vidPos += 4; }
    w = (u16 *)(oamMemory + vidPos);
    t = a; t <<= 8; q = t; t |= fxSlot[k]; q |= fxSlot[k + 2]; // 絵の番号と属性
    f = FLIP << 8; g = (u16)VFLIP << 8;
    h = 0xAA;
    p = x - 40; l = p & 255; if (p & 256) h |= 0x11;
    p = x + 8; r = p & 255; if (p & 256) h |= 0x44;
    top = (y - 32) << 8; bot = y << 8;
    w[0] = l | top; w[1] = t; w[2] = r | top; w[3] = t | f;
    t |= g;
    w[4] = l | bot; w[5] = t; w[6] = r | bot; w[7] = t | f;
    o = oamMemory + 512 + (vidPos >> 4);
    o[0] = h;
    top = (y - 40) << 8; bot = (y + 24) << 8; h = 0;
    p = x - 32; if (p & 256) h = 1; l = p & 255; w[8] = l | top; w[9] = q; w[16] = l | bot; w[17] = q | g;
    p += 16; if (p & 256) h |= 4; l = p & 255; w[10] = l | top; w[11] = q + 2; w[18] = l | bot; w[19] = (q + 2) | g;
    q |= f;
    p += 16; if (p & 256) h |= 16; l = p & 255; w[12] = l | top; w[13] = q + 2; w[20] = l | bot; w[21] = (q + 2) | g;
    p += 16; if (p & 256) h |= 64; l = p & 255; w[14] = l | top; w[15] = q; w[22] = l | bot; w[23] = q | g;
    o[1] = h; o[2] = h;
    vidPos += 48;
}

const s8 arcDX[6] = {-48, -16, 16, -48, 16, 16}, arcDY[6] = {-48, -48, -48, -16, -16, 16};

void vidArc(u8 i, s16 x, s16 y) // 足が描いた弧の残像。前の足元から、頭の上を通って、背中まで。(x, y) = 円の中心
{
    u8 k, t = i ? 8 : 0, f = FX_ATTR(i);
    if (poleOk == 0) return;
    arcOn = 1;
    if (fgtLeft[i]) f |= FLIP;
    for (k = 0; k < 6; k++, t++) vidSpr(fgtLeft[i] ? x - 32 - arcDX[k] : x + arcDX[k], y + arcDY[k], fxSlot[t], f, 1);
}

const s8 heelDX[6] = {-48, -16, 16, -48, 16, -48}, heelDY[6] = {-48, -48, -48, -16, -16, 16}; // 絵の並びと同じ順

void vidHeel(u8 i, s16 x, s16 y, u8 a) // 旋風落とし。足が、背中から頭の上を通って前へ描いた弧。a = どこまで来たか（31〜33）。通った所だけを出す
{
    u8 k, t = i ? 10 : 2, f = FX_ATTR(i);
    if (fgtLeft[i]) f |= FLIP;
    for (k = 0; k < 6; k++, t++) {
        if (a == 31 ? k != 3 && k != 5 : a == 32 ? k == 2 || k == 4 : k == 5) continue;
        vidSpr(fgtLeft[i] ? x - 32 - heelDX[k] : x + heelDX[k], y + heelDY[k], fxSlot[t], f, 1);
    }
}

void vidLong(s16 x, s16 y, u8 left, u8 n, u8 attr) // 棹突き: 伸びた棹。(x, y) = 中心、n = 伸びた長さ（32以上）。手元から先まで、3つの節を等間隔に並べる
{   // 1本の走査線に出せるのは、8ドット幅で34枚まで（超えると、根元の節から消える）。体2人で16枚、節で18枚（48ドット×3）。大きい人は体の枚数が多いので、真ん中の節を32ドットにする
    u8 k, t = fxSlot[(attr & 2) ? 8 : 0] + 32, h, l, big = IS_BIG(fgtChar[(attr & 2) ? 0 : 1]); // t = 帯のない所の絵、t + 2 = 先に帯のある所
    u8 at[9];
    s16 p;
    u16 q = n + 41;         // 後ろの端から先までの長さ
    u8 *o;
    l = 48; h = (q - 48) >> 1; // l = 1節の長さ、h = 次の節までの距離
    if (q < 144) { l = (q * 86) >> 8; h = (q - l) >> 1; } // 短いうちは、間を空けずに3等分
    k = l - 16;
    at[0] = 0; at[1] = k >> 1; at[2] = k;
    at[3] = h; at[4] = h + (k >> 1); at[5] = h + k;
    h <<= 1;
    at[6] = h; at[7] = h + (k >> 1); at[8] = h + k;
    if (big && l > 32) { k = (l - 32) >> 1; at[3] += k; at[5] -= k; }
    y -= 12; attr |= HIGH_TILES;
    if (left) { x -= 4; attr |= FLIP; } else x -= 12;
    if (vidPos > 460) return;
    for (k = 0; k < 9; k++) { // 1節は、帯のある両端と、その間
        if (k == 4 && big) continue;
        p = left ? x - at[k] : x + at[k];
        if (p <= -16 || p >= 256) continue;
        o = oamMemory + vidPos;
        o[0] = p; o[1] = y; o[2] = t; o[3] = attr;
        if (k == 0 || k == 3 || k == 6) { o[2] = t + 2; o[3] = attr ^ FLIP; }
        else if (k == 2 || k == 5 || k == 8) o[2] = t + 2;
        if (p < 0) vidHi |= vidX9[(vidPos >> 2) & 3];
        if ((vidPos & 12) == 12) { oamMemory[512 + (vidPos >> 4)] = vidHi; vidHi = 0; }
        vidPos += 4;
    }
}

void vidPole(u8 i, s16 x, s16 y, u8 back) // (x, y) = 体の絵の左上。back = 体の後ろに描くコマの番
{
    u16 n = (u16)fgtPose[i] << 2;
    u8 a = chrPole[n + 2], k = fgtAtk[i], t = fgtAt[i], spin;
    s16 dx, dy;
    if (poleOk == 0 || a == 255 || (a >> 3) != back) return;
    a &= 7;
    dx = chrPole[n]; dy = chrPole[n + 1]; dy -= 78; // 体の中心と足の裏から
    dx -= chrAnchor[vidRow[C_KAJI] + fgtPose[i]];
    if (fgtDepth[i] > DEPTH / 2) { dx -= dx >> 3; dy -= dy / 8; }
    spin = fgtAct[i] == A_ATTACK && (IS_WHEEL(k) || k == N_FSUP) && t >= fgtHitOn[i] && t < fgtHitOff[i];
    if (spin) a = 7 - ((t >> 1) & 7);
    if (fgtLeft[i]) { dx = -dx; a = (8 - a) & 7; }
    x += 32 + dx; y += 78 + dy; // 左上から
    if (fgtLeft[i]) x += 32 - chrAnchor[vidRow[C_KAJI] + fgtPose[i]]; else { x -= 32; x += chrAnchor[vidRow[C_KAJI] + fgtPose[i]]; }
    n = fgtPole(i);
    if (n && a == 0 && (k == N_THL || k == N_THH)) {
        if (fgtDone[i] && fgtLine[i] == fgtLine[i ^ 1]) { // 当たったら、相手の体で止まって見せる
            dx = (fgtX[i ^ 1] - fgtX[i]) >> 4; if (dx < 0) dx = -dx;
            dx -= 58; if (dx < 0) dx = 0;
            if (dx < n) n = dx;
        }
        if (fgtLine[i]) n -= n >> 3;
        if (n < 32) vidStick(i, fgtLeft[i] ? x - n : x + n, y, 0); // 短いうちは1本のまま前へ
        else vidLong(x, y, fgtLeft[i], n, ATTR(2, i));
        return;
    }
    if (n && (a == 2 || a == 6) && (k == N_SRL || k == N_SRH)) vidStick(i, fgtLeft[i] ? x - n : x + n, y - n, a); // 斜め上へもう1節
    if (fgtAct[i] == A_ATTACK && k == N_FSUP && t >= 18 && t < 41) vidRing(i, x, y); // 炎が輪になっていく
    else if (spin && k == N_FSUP) { // 両端が燃える
        t = FX_ATTR(i) | ((vidFrames & 4) ? FLIP : 0); k = fxSlot[i ? 14 : 6];
        vidSpr(x + poleC[a] - 16, y - poleS[a] - 16, k, t, 1);
        vidSpr(x - poleC[a] - 16, y + poleS[a] - 16, k, t ^ FLIP, 1); k = N_FSUP;
    }
    vidStick(i, x, y, a);
    if (spin && k != N_FSUP) vidStick(i, x, y, (a + 4) & 7); // 速く回るので、十字に見える
}

void vidBody(u8 i, s16 x, s16 y, u8 pal) // 大きい人。(x, y) = 体の中心と、足の裏
{
    blkIdx = blkShow[i];
    blkX = x; blkY = y;
    blkTile = i ? 8 : 0;
    blkAttr = ATTR(2, pal);
    blkFlip = 0;
    if (fgtLeft[i]) { blkAttr |= FLIP; blkFlip = 0x8000; }
    vidBlocks();
}

void vidChoose(u8 n) // n = 映す人数。出したいコマと、次に映るコマを決める。コマの転送は1フレームに1人分なので、後回しの人のマスは、VRAMにある方の並べ方で描く
{
    u8 i;
    u16 k;
    // 奥のラインでは小さい絵。毎フレーム通るので、繰り返しを使わずに書く
    // w = 足を伸ばした横長のコマか。表を引くのは、コマが替わったときだけ（毎フレーム引くと、CPU戦で処理落ちする）
    k = vidRow[fgtChar[0]] + fgtPose[0]; if (k != blkSeen[0]) { blkSeen[0] = k; blkWide[0] = IS_BIG(fgtChar[0]) ? 255 : chrWide[k]; }
    if (n == 2 && fgtDepth[0] > DEPTH / 2) k += POSES * CHARS;
    vidWant[0] = k;
    if (n == 2) {
        k = vidRow[fgtChar[1]] + fgtPose[1]; if (k != blkSeen[1]) { blkSeen[1] = k; blkWide[1] = IS_BIG(fgtChar[1]) ? 255 : chrWide[k]; }
        if (fgtDepth[1] > DEPTH / 2) k += POSES * CHARS;
        vidWant[1] = k;
    }
    if (blkOn == 0 && blkWide[0] == 0 && blkWide[1] == 0) return;
    blkOn = blkHave[0] || blkHave[1];
    for (i = 0; i < n; i++) {
        k = 0;
        if (IS_BIG(fgtChar[i])) {
            blkOn = 1;
            k = fgtPose[i]; k++;
            if (fgtChar[i] != C_DOGAN) k += fgtChar[i] == C_BALDUR ? POSES * 2 : POSES * 4; // 表は、ドウガン、バルドル、ミカドの順
            if (n == 2 && fgtDepth[i] > DEPTH / 2) k += POSES;
        } else if (blkWide[i]) { // 表の、大きい人3人の後ろ。手前、奥の順
            blkOn = 1;
            k = blkWide[i]; k <<= 1; k += POSES * 6 - 1;
            if (n == 2 && fgtDepth[i] > DEPTH / 2) k++;
        }
        blkWant[i] = k; blkShow[i] = k;
    }
    if (n == 2 && ((hudIn - hudOut) & 127) >= HOLD_CELLS) { vidHold = 1; blkShow[0] = blkHave[0]; blkShow[1] = blkHave[1]; return; }
    if (vidWant[0] == vidHave[0] || vidWant[1] == vidHave[1]) return;
    blkShow[vidLast] = blkHave[vidLast]; // 両方変わった。vidSync() は、前に送っていない方を先に送る
}

void vidFighter(u8 i, s16 x, s16 y)
{
    u8 t = i ? 8 : 0;
    u8 a = ATTR(2, i);
    u8 k;
    if (fgtLeft[i]) {
        a |= FLIP;
        vidSpr(x, y, t + 4, a, 1); vidSpr(x + 32, y, t, a, 1);
        vidSpr(x, y + 32, t + 68, a, 1); vidSpr(x + 32, y + 32, t + 64, a, 1);
        for (k = 0; k < 4; k++) { vidSpr(x, y + 64, t + 134, a, 0); x += 16; t -= 2; }
    } else {
        vidSpr(x, y, t, a, 1); vidSpr(x + 32, y, t + 4, a, 1);
        vidSpr(x, y + 32, t + 64, a, 1); vidSpr(x + 32, y + 32, t + 68, a, 1);
        for (k = 0; k < 4; k++) { vidSpr(x, y + 64, t + 128, a, 0); x += 16; t += 2; }
    }
}

void vidPlace(u8 i, s16 x) // 絵の中の体の中心を、x に合わせる
{
    u8 a;
    s16 v;
    if (blkShow[i] && fgtChar[i] != C_KAJI) { vidBody(i, x, FOOT_FRONT - fgtDepth[i] - fgtH[i], i); return; }
    v = x;
    a = chrAnchor[blkSeen[i]]; // vidChoose() が計算した、いまのコマの番号
    if (fgtLeft[i]) a = 64 - a;
    x -= a;
    a = FOOT_FRONT - 79 - fgtDepth[i];
    if (fgtChar[i] == C_KAJI) vidPole(i, x, a - fgtH[i], 0);
    if (blkShow[i]) vidBody(i, v, FOOT_FRONT - fgtDepth[i] - fgtH[i], i); else vidFighter(i, x, a - fgtH[i]);
    if (fgtChar[i] == C_KAJI) vidPole(i, x, a - fgtH[i], 1); // 背中を向けたコマでは、棹は体の向こう
}

u8 vidAura, vidAuraHave; // オーラの色（だれの色か）。スプライトのパレット7

void vidGlow(u8 i, s16 *x) // 必殺技の拳や足先の光。強と超必殺技は大きく
{
    u16 n;
    s16 dx, dy;
    n = (vidRow[fgtChar[i]] + fgtPose[i]) << 1;
    dx = chrTip[n]; dx -= chrAnchor[vidRow[fgtChar[i]] + fgtPose[i]];
    dy = 79; dy -= chrTip[n + 1];
    if (fgtDepth[i] > DEPTH / 2) { dx -= dx >> 3; dy -= dy >> 3; }
    if (fgtLeft[i]) dx = -dx;
    dx += x[i]; dy = FOOT_FRONT - fgtH[i] - fgtDepth[i] - dy;
    vidSpr(dx - 8, dy - 8, (vidFrames & 4) ? T_GLOW : T_GLOW + 2, ATTR(2, 7), 0);
}

void vidAuraDraw(u8 i, s16 *x) // 体と同じ絵を、光る色で後ろに重ねる。1フレームおきに出して、透けて見せる
{
    s16 v, y;
    u8 k, a, t;
    k = fgtAtk[i]; t = i ? 8 : 0;
    if (fgtAct[i] != A_ATTACK || !IS_SPECIAL(k) || IS_WHEEL(k) || k == N_FSUP || fgtPole(i) || fgtAt[i] >= fgtHitOff[i] + 6) return; // 回る棹と伸びた棹は幅を取るので、光は重ねない
    if (vidFire & (i + 1)) return;
    vidAura = fgtChar[i];
    if (((vidFrames + i) & 1) || fgtSparkT == SPARK_TIME) return; // 当たったフレームは処理が重いので休む
    if (blkShow[i]) a = 0;
    else {
        a = chrAnchor[vidRow[fgtChar[i]] + fgtPose[i]];
        if (fgtLeft[i]) a = 64 - a;
    }
    v = x[i] - a; y = FOOT_FRONT - 79 - fgtH[i] - fgtDepth[i];
    if (fgtAt[i] >= fgtHitOn[i] && fgtH[i] > 16) { y += 9; v += (vidFrames & 4) ? 2 : -2; }       // 上がる技は下に尾を引く
    else if (fgtAt[i] >= fgtHitOn[i] && !IS_SHOT(k)) { a = (vidFrames & 4) ? 7 : 13; if (fgtLeft[i]) v += a; else v -= a; } // 進む技は後ろに
    else { v += (vidFrames & 4) ? 3 : -3; y -= 3; }                                             // 溜めの間は、まわりが光る
    if (blkShow[i]) { vidBody(i, v, y + 79, 7); return; }
    a = ATTR(2, 7);
    if (fgtLeft[i]) {
        a |= FLIP;
        vidSpr(v, y, t + 4, a, 1); vidSpr(v + 32, y, t, a, 1); vidSpr(v, y + 32, t + 68, a, 1); vidSpr(v + 32, y + 32, t + 64, a, 1);
    } else {
        vidSpr(v, y, t, a, 1); vidSpr(v + 32, y, t + 4, a, 1); vidSpr(v, y + 32, t + 64, a, 1); vidSpr(v + 32, y + 32, t + 68, a, 1);
    }
}

const s8 vidStarX[8] = {13, 9, 0, -9, -13, -9, 0, 9}, vidStarY[8] = {0, 3, 4, 3, 0, -3, -4, -3};

void vidStars(u8 i, s16 *x) // ピヨリの星。頭の上を3つが回る
{
    u8 n, t = vidFrames >> 2;
    s16 y = FOOT_FRONT - 82 - fgtDepth[i];
    if (IS_BIG(fgtChar[i])) y -= 14;
    if (fgtDepth[i] > DEPTH / 2) y += 9;
    for (n = 0; n < 3; n++) {
        vidSpr(x[i] - 8 + vidStarX[t & 7], y + vidStarY[t & 7], (vidFrames & 8) ? T_STAR : T_STAR + 2, ATTR(2, 2), 0);
        t += 3;
    }
}

const s8 towerX[8] = {0, 2, 3, 2, 0, -2, -3, -2};

void vidTower(u8 i, s16 x, s16 y, u8 f, u8 *s) // 大砂嵐。足元から噴き上がり、画面の上の端を越える竜巻。上の段ほど遅れてうねる
{
    u8 k, n = 9, w = vidFrames >> 1;
    if (fgtAct[i] == A_ATTACK && fgtAtk[i] == N_RSUP && fgtAt[i] < fgtHitOn[i] + 14) { n = fgtAt[i] - fgtHitOn[i]; n = (n >> 1) + 2; }
    vidSpr(x, y, s[3], f, 1);
    for (k = 1; k < n; k++) {
        y -= 30; w += 3;
        if (y <= -32) return;
        vidSpr(x + towerX[w & 7], y, s[4], f, 1);
        f ^= FLIP;
    }
    vidSpr(x + towerX[w & 7], y - 30, s[2], f, 1); // 伸びる間だけ、先の口が見える
}

const s8 burnDX[5] = {-20, 12, -52, -20, 12}, burnDY[5] = {-62, -62, -30, -30, -30}; // 96x64 の絵の5枚（左上は空き）

void vidBurn(u8 i, s16 x, s16 y) // 百夜の炎。全身が炎になって飛ぶ。上の中と下の左だけ2通りあり、炎がなびく
{
    u8 k, t, q = i ? 8 : 0, f = FX_ATTR(i);
    if (fgtLeft[i]) f |= FLIP;
    vidFire |= i + 1;
    for (k = 0; k < 5; k++) {
        t = k + 1;
        if (vidFrames & 4) { if (k == 0) t = 6; else if (k == 2) t = 7; }
        vidSpr(fgtLeft[i] ? x - 32 - burnDX[k] : x + burnDX[k], y + burnDY[k], fxSlot[q + t], f, 1);
    }
}

const u8 fanCell[8] = {0, 5, 6, 5, 0, 5, 6, 5}; // 投げた扇の向き（45度ずつ）の絵と、返し方
const u8 fanFlip[8] = {0, 0, 0, FLIP, FLIP, FLIP | VFLIP, VFLIP, VFLIP};

u8 vidRock, vidRockA; // 後から描く奥の岩（vidRockA が 0 = なし）
s16 vidRockX;
u8 vidRear; // 篝火の炎が体の奥にある。1 = 尾、2 = 塊（2人とも出していれば、2人目の分だけ描く）

// 篝火の炎。回りながら、大きな炎の塊を前へ広げる。丸い側が外で、尾は体の周りを後ろへ流れる
s16 sashX, sashY; // 尾の場所か、塊の左上の1枚の場所。体の奥のときは、体より後に描く
u8 sashA, sashN;

void vidSashTail(void) // 尾。64x32
{
    vidSpr(sashX, sashY, fxSlot[sashN], sashA, 1);
    vidSpr(sashA & FLIP ? sashX - 32 : sashX + 32, sashY, fxSlot[sashN + 1], sashA, 1);
}

void vidSashMass(void) // 塊。64x64
{
    s16 v = sashA & FLIP ? sashX - 32 : sashX + 32, y = sashY + 32;
    vidSpr(sashX, sashY, fxSlot[sashN], sashA, 1); vidSpr(v, sashY, fxSlot[sashN + 1], sashA, 1);
    vidSpr(sashX, y, fxSlot[sashN + 2], sashA, 1); vidSpr(v, y, fxSlot[sashN + 3], sashA, 1);
}

void vidSash(u8 i, s16 x, u8 f) // f = 3 後ろへ流れる尾（体の奥）、4 前へ大きな塊が広がる（尾は体の手前を通る）、5 塊が前で上がって消える（体の奥。左の切れ目を体で隠す）
{
    u8 n, left = fgtLeft[i];
    s16 v;
    n = fgtAt[i] - fgtHitOn[i];
    if (fgtAtk[i] == N_EH) n -= f == 4 ? 14 : 19; else n -= f == 4 ? 12 : 16;
    sashY = FOOT_FRONT - fgtDepth[i] - 64;
    sashN = i ? 13 : 5; sashA = FX_ATTR(i); if (left) sashA |= FLIP;
    if (f == 5) {
        if (n > 3 && (vidFrames & 1)) return;
        v = n < 6 ? n : 6; sashY -= v; v += 2; sashN -= 4;
        sashX = left ? x - v - 32 : x + v;
        vidRear = 2; return;
    }
    v = f == 3 ? -54 : n < 2 ? -76 : -62; // 体の中心から、尾の先まで
    sashX = left ? x - v - 32 : x + v; sashY += 22;
    if (f == 3) { vidRear = 1; return; }
    vidSashTail();
    if (left) sashX -= 64; else sashX += 64;
    sashY -= 22; sashN -= 4;
    vidSashMass();
}

void vidEffects(s16 *x, u8 i, u8 end) // 飛び道具、竜巻、岩。x = 画面の中の両者の位置。i から end の前までの人の分
{
    u8 k, t, f, a, c;
    u8 *s; // その人の8枚の枠
    s16 y, v;
    for (; i < end; i++) {
        if (prjOn[i]) {
            s = (u8 *)fxSlot; if (i) s += 8;
            c = FX_ATTR(i);
            k = prjAtk[i];
            f = c | (prjLeft[i] ? FLIP : 0);
            t = (vidFrames & 4) ? 1 : 0;
            v = (prjX[i] >> 4) - vidCam - 16; y = FOOT_FRONT - 31 - (prjLine[i] ? DEPTH : 0);
            if (k == N_TL || k == N_TH || k == N_RSUP) { // 竜巻。2つの形を交互に出す。大砂嵐は4段
                f = c | ((vidFrames & 8) ? FLIP : 0);
                if (t) t = 2;
                if (k == N_RSUP) { vidTower(i, v, y, f, s); goto body; }
                vidSpr(v, y, s[t + 1], f, 1); vidSpr(v, y - 32, s[t], f, 1);
                goto body;
            }
            if (k == N_FRG) { // 炎の輪
                vidRing(i, v + 16, FOOT_FRONT - 42 - (prjLine[i] ? DEPTH - 6 : 0));
                goto body;
            }
            if (IS_GROUND(k)) { // 地裂き。刃のような気が地面を走る。強は、高い気と低い気の2枚重ね
                vidSpr(v, y, s[t], f, 1);
                if (k == N_GRH) { vidSpr(prjLeft[i] ? v + 18 : v - 18, y, s[t ^ 1], f, 1); vidSpr(prjLeft[i] ? v + 34 : v - 34, y, s[t], f, 1); }
                goto body;
            }
            if (k == N_BGB) { // 大灯り玉。上半分の2枚を返して、下に使う
                y = FOOT_FRONT - 64 - (prjLine[i] ? DEPTH - 6 : 0);
                if (vidFrames & 2) v++;
                if (fxSheet[i] == 0 || fxLeft[i]) { vidSpr(v, y + 14, s[t], f, 1); goto body; }
                a = prjLeft[i] ? 3 : 2;
                vidSpr(v - 16, y, s[a], f, 1); vidSpr(v + 16, y, s[a ^ 1], f, 1); vidSpr(v - 16, y + 32, s[a], f | VFLIP, 1); vidSpr(v + 16, y + 32, s[a ^ 1], f | VFLIP, 1);
                goto body;
            }
            if (IS_DROP(k)) { vidSpr(v, FOOT_FRONT - 16 - (prjLine[i] ? DEPTH - 2 : 0) - (prjH[i] >> 4), s[t], f, 1); goto body; }
            if (k == N_FL || k == N_FH) { vidSpr(v, y, s[t], f, 1); goto body; } // 地面を走る
            if (k == N_STL || k == N_STH) { // 碁石。強は3つ続く
                v += 8; y = FOOT_FRONT - 48 - (prjLine[i] ? DEPTH - 6 : 0); a = prjLeft[i] ? 9 : -9;
                f = ATTR(2, 2) | ((vidFrames & 4) ? FLIP : 0);
                vidSpr(v, y, T_STONE, f, 0); vidSpr(v + a, y + 4, T_STONE, f ^ FLIP, 0);
                if (k == N_STH) vidSpr(v + a + a, y - 1, T_STONE, f, 0);
                goto body;
            }
            if (IS_WAVE(k)) { // 大山気弾。人の背丈ほどの縦長の波。上半分を返して下に使う
                y = FOOT_FRONT - 81 - (prjLine[i] ? DEPTH - 6 : 0);
                if (vidFrames & 2) v++;
                if (k == N_BSUP) { // 冬の大波。横2枚x縦4枚。前の列（3、4）と後ろの列（1、2）
                    y = FOOT_FRONT - 54 - (prjLine[i] ? DEPTH - 6 : 0);
                    vidSpr(v, y - 64, s[3], f, 1); vidSpr(v, y - 32, s[4], f, 1); vidSpr(v, y, s[4], f | VFLIP, 1); vidSpr(v, y + 32, s[3], f | VFLIP, 1);
                    a = v + 16 > x[i] ? v + 16 - x[i] : x[i] - v - 16;
                    if (a < 60) goto body; // 出始めは前の列だけ。本人を隠さない
                    v = prjLeft[i] ? v + 32 : v - 32;
                    vidSpr(v, y - 64, s[1], f, 1); vidSpr(v, y - 32, s[2], f, 1); vidSpr(v, y, s[2], f | VFLIP, 1); vidSpr(v, y + 32, s[1], f | VFLIP, 1);
                    goto body;
                }
                a = 64;
                vidSpr(v, y - 14, s[1], f, 1); vidSpr(v, y + 18 - 0, s[2], f, 1);
                y += a; vidSpr(v, y - 14, s[2], f | VFLIP, 1); vidSpr(v, y + 18, s[1], f | VFLIP, 1);
                goto body;
            }
            if (k == N_NL || k == N_NH) { // 扇。3枚を返して、8方向に回す。百夜の炎の組に替わっている間は、横向きの1枚だけ
                t = (vidFrames >> 2) & 7;
                vidSpr(v, FOOT_FRONT - 60 - (prjLine[i] ? DEPTH - 7 : 0), s[fxSheet[i] || fxLeft[i] ? 0 : fanCell[t]], f ^ fanFlip[t], 1);
                goto body;
            }
            if (fgtChar[i] != C_MISAKI) { // 1枚を返して使う: 三日月は180度、気の玉は上下
                if (t) f ^= k == N_CL || k == N_CH ? FLIP | VFLIP : VFLIP;
                t = 0;
            }
            vidSpr(v, FOOT_FRONT - (IS_HIGHBALL(k) ? 84 : IS_BALL(k) ? 34 : 60) - (prjLine[i] ? DEPTH - 7 : 0), s[t], f, 1);
        }
body:
        if (vidBox) { vidReadLine(); if (vidLine > (voxOn ? BOX_LIMIT - 15 : BOX_LIMIT) && vidLine < 225) { vidMiss++; continue; } } // 判定の箱も描くので、時間が足りないフレームは演出を休む
        k = fgtAtk[i]; t = fgtAt[i];
        if (fgtAct[i] == A_DIZZY && fgtDzT[i] && vidBox == 0) vidStars(i, x);
        if (fgtChar[i] == C_HANUL && fgtAct[i] == A_ATTACK && k >= N_ML && k <= N_OH) { // 足の残像（天馬蹴り、かかと落とし）
            a = t - fgtHitOn[i];
            if (k >= N_OL ? a >= 6 && a < 16 : a > 0 && a < 7) { vidArc(i, x[i], FOOT_FRONT - 36 - fgtDepth[i] - fgtH[i]); continue; }
        }
        if (fgtChar[i] == C_DOGAN) { // 火炎吹き。口から出て、大きくなり、散る
            a = fgtAct[i] == A_ATTACK && k == N_FBR;
            vidSheet(i, a);
            if (a) {
                if (t < fgtHitOn[i] || t >= fgtHitOff[i] + 12 || fxSheet[i] == 0 || fxLeft[i]) continue;
                a = t - fgtHitOn[i]; s = (u8 *)fxSlot; if (i) s += 8;
                c = FX_ATTR(i) | (fgtLeft[i] ? FLIP : 0);
                y = FOOT_FRONT - fgtDepth[i] - 74; v = x[i] - 16;
                if (t >= fgtHitOff[i]) { f = t - fgtHitOff[i]; v += fgtLeft[i] ? -56 - f : 56 + f; vidSpr(v, y - f, s[f < 6 ? 6 : 7], c, 1); continue; }
                if (a < 6) { vidSpr(fgtLeft[i] ? v - 34 - (a << 1) : v + 34 + (a << 1), y, s[a < 3 ? 0 : 1], c, 1); continue; }
                v += fgtLeft[i] ? -40 : 40; if (vidFrames & 2) { v += fgtLeft[i] ? -2 : 2; y--; } // 揺れる
                a = fgtLeft[i] ? v - 32 : v + 32;
                vidSpr(v, y - 16, s[2], c, 1); vidSpr(fgtLeft[i] ? v - 32 : v + 32, y - 16, s[4], c, 1);
                vidSpr(v, y + 16, s[3], c, 1); vidSpr(fgtLeft[i] ? v - 32 : v + 32, y + 16, s[5], c, 1);
                continue;
            }
        }
        if (fgtChar[i] == C_MISAKI) { // 溜めた玉と、三日月波。その間だけ小物の組を替える
            a = fgtAct[i] == A_ATTACK && IS_SWIPE(k);
            vidSheet(i, a || (prjOn[i] && prjAtk[i] == N_BGB) || (fgtAct[i] == A_ATTACK && (k == N_BGB || ((k == N_PL || k == N_PH) && fgtChg[i] > 4 && fgtChg[i] != 255))));
            if (fgtPose[i] == P_CH0 && fgtAct[i] == A_ATTACK) { // 後ろの手に溜まる気。大きくなる前は、点滅させる
                if (a || (fgtChg[i] < 25 && (vidFrames & 2))) continue;
                s = (u8 *)fxSlot; if (i) s += 8;
                vidSpr(fgtLeft[i] ? x[i] + 8 : x[i] - 40, FOOT_FRONT - fgtDepth[i] - 42, s[(vidFrames >> 2) & 1], FX_ATTR(i) | (fgtLeft[i] ? FLIP : 0), 1);
                continue;
            }
            if (a) {
                if (t < fgtHitOn[i] || t >= fgtHitOff[i] || fxSheet[i] == 0 || fxLeft[i]) continue;
                a = t - fgtHitOn[i];
                y = FOOT_FRONT - fgtDepth[i] - 76; v = x[i] - 16; c = FX_ATTR(i); s = (u8 *)fxSlot; if (i) s += 8;
                if (fgtLeft[i]) { c |= FLIP; v -= 14; } else v += 14; // 手前の1枚の位置。先の1枚は32ドット前
                vidSpr(v, y + 32, s[4], c | VFLIP, 1); vidSpr(fgtLeft[i] ? v - 32 : v + 32, y + 32, s[5], c | VFLIP, 1); // 下から上へ伸びる
                if (a > 1) { vidSpr(v, y, s[4], c, 1); vidSpr(fgtLeft[i] ? v - 32 : v + 32, y, s[5], c, 1); }
                continue;
            }
        }
        if (fgtChar[i] == C_KAI) { // 新しい2技の気。技の間だけ小物の組を替える
            if (fgtAct[i] == A_ATTACK && k >= N_BKL && k <= N_CSH) {
                a = IS_HEEL(k) ? 1 : 2;
                if (t < fgtHitOff[i] + 4) vidSheet(i, a);
                if (a == 2) { // 突風拳: 拳を伸ばしている間は、当たった後も気を出す（近くで当てると、すぐに当たって見えなかった）
                    if (fgtPose[i] != P_BK1 || fxSheet[i] != 2 || fxLeft[i] || fgtSparkT == SPARK_TIME) continue;
                }
                else if (t < fgtHitOn[i] || t >= fgtHitOff[i] || fxSheet[i] != a) continue;
                y = FOOT_FRONT - fgtDepth[i] - fgtH[i];
                if (a == 1) { if (fxLeft[i] == 0) vidHeel(i, x[i], y - 40, fgtDance(i)); continue; }
                c = FX_ATTR(i) | (fgtLeft[i] ? FLIP : 0); s = (u8 *)fxSlot; if (i) s += 8;
                if (vidFrames & 2) c |= VFLIP;
                v = x[i] - 16; vidSpr(fgtLeft[i] ? v - 46 : v + 46, y - 67, s[3], c, 1); vidSpr(fgtLeft[i] ? v - 14 : v + 14, y - 67, s[2], c, 1);
                continue;
            }
            if (fxSheet[i]) vidSheet(i, 0);
        }
        if (fgtAct[i] == A_ATTACK && t < fgtHitOff[i] && t + 8 >= fgtHitOn[i] && (t < fgtHitOn[i] ? IS_GLOW(k) : IS_GLOWON(k)) && fgtChar[i] != C_KAJI && vidBox == 0 && fgtPose[i] != P_FW) vidGlow(i, x); // 気破は、光の柱も描いて重いので、柱が出たら手元の光は描かない
        if (fgtAct[i] == A_THROW && ((IS_CRACK(k) && fgtT[i] < 10) || (k == N_OSUP && fgtT[i] >= 64 && fgtT[i] < 73))) { vidPalm(i, x[i], FOOT_FRONT - fgtDepth[i]); continue; }
        if (fgtAct[i] == A_ATTACK && IS_DANCE(k)) { if (t < fgtHitOff[i]) vidSheet(i, 2); }
        else if (fxSheet[i] && fgtChar[i] != C_KAI && fgtChar[i] != C_MISAKI && fgtChar[i] != C_DOGAN && (fgtAct[i] != A_ATTACK || (k != N_SUL && k != N_SUH && k != N_ASUP))) vidSheet(i, 0);
        if (fgtAct[i] == A_ATTACK && k == N_ASUP) vidSheet(i, 1);
        if (fgtAct[i] == A_ATTACK && (k == N_SUL || k == N_SUH)) {
            a = t - fgtHitOn[i];
            vidSheet(i, t >= fgtHitOn[i] && a > 4 ? 2 : 1);
            if (t >= fgtHitOn[i] && a < 12 && (a || fgtSparkT != SPARK_TIME) && fxSheet[i] && (a > 4 || fxLeft[i] == 0)) { vidSun(i, x[i], FOOT_FRONT - fgtDepth[i] - fgtH[i]); continue; }
        }
        if (fgtAct[i] != A_ATTACK || t < fgtHitOn[i] || t >= fgtHitOff[i] + (k == N_DSUP ? 14 : k == N_KSUP ? 10 : 0)) continue;
        y = FOOT_FRONT - fgtDepth[i];
        s = (u8 *)fxSlot; if (i) s += 8;
        c = FX_ATTR(i);
        if (k == N_KSUP) {
            if (poleOk) vidGeyser(i, x[i] + (fgtLeft[i] ? -44 : 44), y, t - fgtHitOn[i], fgtHitOff[i] + 10 - t);
        } else if (IS_CRACK(k)) vidPalm(i, x[i], y);
        else if (k == N_ASUP) { // 百夜の炎。炎が体を包む
            if (fxSheet[i] && fxLeft[i] == 0) { vidBurn(i, x[i], y - fgtH[i]); continue; }
            if (fxSheet[i]) continue;
            f = (vidFrames & 4) ? 1 : 2; a = c | (fgtLeft[i] ? FLIP : 0);
            v = x[i] - 16 + (fgtLeft[i] ? -30 : 30);
            vidSpr(v, y - 31, s[f], a, 1);
            vidSpr(v, y - 55, s[f ^ 3], a, 1);
            v += fgtLeft[i] ? 30 : -30; vidSpr(v, y - 31, s[f ^ 3], a ^ FLIP, 1);
        } else if (IS_DANCE(k)) { // 篝火。炎が腰の高さで、体の周りを水平に回る
            arcOn = 1; // 体の残像と一緒に描くと、処理落ちする
            if (fgtSparkT == SPARK_TIME) continue; // 当たったフレームは処理が重いので休む
            f = fgtDance(i);
            if (f > 5) f -= 6;
            if (f < 3 || fxSheet[i] != 2 || fxLeft[i]) continue;
            vidSash(i, x[i], f);
        } else if (k == N_MSUP) { // 大潮乱舞。足元に波しぶきが立つ
            f = (vidFrames & 4) ? 2 : 3;
            a = c | (fgtLeft[i] ? FLIP : 0);
            v = x[i] - 16;
            vidSpr(fgtLeft[i] ? v - 34 : v + 34, y - 31, s[f], a, 1);
            vidSpr(fgtLeft[i] ? v - 10 : v + 10, y - 31, s[f ^ 1], a, 1);
            vidSpr(fgtLeft[i] ? v + 14 : v - 14, y - 31, s[f], a, 1);
        } else if (k == N_RL || k == N_RH) { // 岩砕突進。足元の小石
            if (vidBox == 0) vidSpr(fgtLeft[i] ? x[i] + 14 : x[i] - 30, y - 15, (vidFrames & 4) ? T_PEBBLE : T_PEBBLE + 2, ATTR(2, 2), 0);
        } else if (k == N_SSUP) { // 蹴りにまとった気。前と後ろに1つずつ
            a = c | ((vidFrames & 4) ? VFLIP : 0);
            v = x[i] - 16;
            vidSpr(v + 26, y - 52, s[1], a, 1);
            vidSpr(v - 26, y - 52, s[1], a ^ (FLIP | VFLIP), 1);
        } else if (k == N_DSUP) { // 崩山撃。走る間は足元から岩が噴き、叩きつけると前後に立つ
            f = (vidFrames & 4) ? 1 : 0;
            v = x[i] - 16;
            if (fgtPose[i] == P_SLAM) {
                vidSpr(fgtLeft[i] ? v - 34 : v + 34, y - 31, s[f], c, 1);
                vidSpr(fgtLeft[i] ? v - 58 : v + 58, y - 25, s[f ^ 1], c | FLIP, 1);
                vidSpr(fgtLeft[i] ? v + 34 : v - 34, y - 27, s[f ^ 1], c, 1);
            } else {
                vidSpr(fgtLeft[i] ? v + 28 : v - 28, y - 31, s[f], c, 1);
                vidSpr(fgtLeft[i] ? v + 52 : v - 52, y - 23, s[f ^ 1], c | FLIP, 1);
                f = (vidFrames & 4) ? T_PEBBLE : T_PEBBLE + 2;
                if (vidBox == 0) vidSpr(fgtLeft[i] ? v - 20 : v + 36, y - 15, f, ATTR(2, 2) | FLIP, 0);
            }
        } else if (k == N_GL || k == N_GH) { // 両方のラインに岩が立つ
            a = t - fgtHitOn[i]; // 岩の柱が、次々に立ちながら進む。強は3本
            v = k == N_GL ? 28 + (a << 3) : 28 + a * 10;
            if (k == N_GL && v > 68) v = 68;
            if (fgtLeft[i]) v = -v;
            v += x[i] - 16;
            f = (vidFrames & 4) ? 1 : 0;
            vidSpr(v, FOOT_FRONT - 52, s[f ^ 1], c, 1); vidSpr(v, FOOT_FRONT - 31, s[f], c, 1);
            if (fgtDepth[i ^ 1] < DEPTH / 2) { vidRock = s[f]; vidRockX = v; vidRockA = c | FLIP; } // 奥の岩。相手が手前にいるなら、2人の後ろに描く
            else vidSpr(v, FOOT_FRONT - 31 - DEPTH, s[f], c | FLIP, 1);
            v += fgtLeft[i] ? 25 : -25;
            vidSpr(v, FOOT_FRONT - 29, s[f ^ 1], c | FLIP, 1);
            if (k == N_GH) { v += fgtLeft[i] ? 25 : -25; vidSpr(v, FOOT_FRONT - 25, s[f], c, 1); }
        }
    }
}

// ---- 判定の箱（デバッグ表示）。緑 = 体、白 = 無敵、水色 = 一部だけ無敵、赤 = 攻撃、黄 = 押し合い ----
#define BX_HURT 160
#define BX_SAFE 162
#define BX_PART 164
#define BX_ATK 166
#define BX_PUSH 168
#define BX_ATK_S 170 // 低い箱用の、小さい角
#define BX_PART_S 174

void vidFrame(s16 l, s16 r, s16 low, s16 high, s16 foot, u8 tile) // 左右は画面の座標、高さは足元の線から
{
    u8 a = ATTR(3, 7);
    u8 *o;
    s16 t = foot - high, b = foot - low - 16;
    if (vidPos + 16 > vidBoxEnd) return; // 1人に4つまで
    if (high - low < 16) { if (tile == BX_ATK) tile = BX_ATK_S; else if (tile == BX_PART) tile = BX_PART_S; }
    r -= 15;
    if ((vidPos & 15) == 0 && l >= 0 && r < 256 && r >= 0 && l < 256 && t >= 0 && b < 224 && vidPos < 512) { // 全部が画面の中なら、4枚をまとめて書く（1枚ずつ確かめると重く、声の補給が遅れる）
        o = oamMemory + vidPos;
        o[0] = l; o[1] = t; o[2] = tile; o[3] = a;
        o[4] = r; o[5] = t; o[6] = tile; o[7] = a | FLIP;
        o[8] = l; o[9] = b; o[10] = tile; o[11] = a | VFLIP;
        o[12] = r; o[13] = b; o[14] = tile; o[15] = a | FLIP | VFLIP;
        oamMemory[512 + (vidPos >> 4)] = 0;
        vidPos += 16;
        return;
    }
    vidSpr(l, t, tile, a, 0); vidSpr(r, t, tile, a | FLIP, 0);
    vidSpr(l, b, tile, a | VFLIP, 0); vidSpr(r, b, tile, a | FLIP | VFLIP, 0);
}

void vidBoxes(s16 *x) // 値は、当たり判定（fighter.c）と同じ関数から取る
{
    u8 i, n, k, v, kick, busy;
    s16 foot, a, b;
    busy = 0;
    // 1人に4つずつ、場所を決めて置く。声が鳴っている間と、描き始めが遅いフレームは、1人ずつ交互に計算し、もう1人は前のフレームのまま残す
    for (i = 0; i < 2; i++) {
        vidPos = i ? 64 : 0; vidHi = 0; vidBoxEnd = vidPos + 64;
        if (vidBoxHave && (voxOn || voxWant || vidStart > 48) && (vidFrames & 1) == i) continue;
        foot = FOOT_FRONT - fgtDepth[i]; k = fgtAtk[i];
        n = fgtDone[i] && fgtStop == 0 ? 0 : fgtAtkBox(i); // 当たって止まっている間は、当たった箱を見せる
        kick = 0; busy |= n; // どちらかの攻撃の箱が出ている間は、押し合いの箱を描かない（処理落ちを防ぐ）
        if (k < N_JLP && n && (k == N_SLK || k == N_SHK || k == N_CHK)) kick = (u8)boxTo[0] >> 1; // 伸ばした足（fgtLimb() と同じ）
        while (n) {
            n--;
            if (fgtLeft[i]) { a = x[i] - boxTo[n]; b = x[i] - boxFrom[n]; } else { a = x[i] + boxFrom[n]; b = x[i] + boxTo[n]; }
            vidFrame(a, b, boxLow[n], boxHigh[n], IS_LANE(k) ? FOOT_FRONT - fgtDepth[i ^ 1] : foot, BX_ATK);
        }
        if (prjOn[i]) {
            a = (prjX[i] >> 4) - vidCam; n = prjHalf(i); b = prjTop(i); if (b > 120) b = 120;
            vidFrame(a - n, a + n, prjLow(i), b, FOOT_FRONT - (prjLine[i] ? DEPTH : 0), BX_ATK);
        }
        n = fgtHalf(i); v = fgtInv(i);
        if (kick && v == 0 && (vidFrames & 2) == 0) { a = fgtLeft[i] ? x[i] - kick : x[i] + n; b = fgtLeft[i] ? x[i] - n : x[i] + kick; vidFrame(a, b, boxLow[0], boxHigh[0], foot, BX_HURT); } // 伸ばした足。1フレームおき
        fgtHurtBox(i, 0);
        if (v & INV_UPPER) hurtHigh = hurtLow + 30;
        if (v & INV_FOOT) hurtLow += 10;
        vidFrame(x[i] - n, x[i] + n, hurtLow, hurtHigh, foot, v == INV_ALL ? BX_SAFE : v ? BX_PART : BX_HURT);
        // 押し合いの箱は1フレームおき（1ラインに出せるスプライトの数を超えないように）
        if ((vidFrames & 2) && busy == 0 && fgtAct[i] != A_DOWN && (fgtAct[i] < A_SWAY || fgtAct[i] == A_DIZZY)) vidFrame(x[i] - BODY / 2, x[i] + BODY / 2, fgtH[i], fgtH[i] + 48, foot, BX_PUSH);
        while (vidPos & 12) { oamMemory[vidPos + 1] = 224; if ((vidPos & 12) == 12) { oamMemory[512 + (vidPos >> 4)] = vidHi; vidHi = 0; } vidPos += 4; } // 画面の外の角を省いた分
        while (vidPos < vidBoxEnd) { oamMemory[vidPos + 1] = 224; oamMemory[vidPos + 5] = 224; oamMemory[vidPos + 9] = 224; oamMemory[vidPos + 13] = 224; vidPos += 16; }
    }
    vidPos = 128; vidHi = 0;
}

u8 vidSpark(void) // 当たった火花のコマ。出る、広がる、散る
{
    if (fgtSparkT > SPARK_TIME - 2) return T_HIT;
    return fgtSparkT > 3 ? T_HIT + 4 : T_HIT + 8;
}

// ---- 題名のロゴ ----
// 16x16のスプライト64枚。絵は小物の場所（256番から）と色7を借り、場面を替えるときに小物を送り直す。並べ方は gen_title.h の titleOam
void vidTitleOn(void) // 画面を消している間に呼ぶ
{
    dmaCopyVram(title_til, 0x1000, 8192);
    dmaCopyCGram(title_pal, 240, 32);
    vidTitle = 1; vidLogoHave = 0x7FFF;
}

void vidTitleOff(void)
{
    if (vidTitle != 1) return;
    vidTitle = 0; vidAuraHave = 255; fxHave[0] = 255; fxHave[1] = 255;
}

void vidTitleDraw(void) // 動いたときだけ書く。止まっている間は、OAMの先頭の64枚をそのまま残す
{
    u8 i;
    vidPos = 256;
    if (vidLogo == vidLogoHave) return;
    vidLogoHave = vidLogo;
    memcpy(oamMemory, titleOam + (vidLogo << 4), 256); // 16ドット上がるごとに1組。1枚ずつ計算すると処理落ちする
    for (i = 0; i < 16; i++) oamMemory[512 + i] = 0;
}

void vidDraw(void)
{
    u16 i;
    u8 f, late;
    s16 x[2];
    vidHold = 0; arcOn = 0; vidFire = 0; vidRear = 0; vidRockA = 0;
    vidReadLine(); vidStart = vidLine;
    if (vidSkipped == 0 && vidStart < 225 && vidMode == V_STAGE) { // もう描く時間がなければ、このフレームだけ前の絵のままにする。動きと音は遅れない
        if (vidStart + vidCost > vidEnd) vidSkip = 1; // 重い技が続くとき
        else if (vidStart > DRAW_BOX - 20 && vidStart > (vidBox ? (voxOn ? DRAW_BOX - 20 : DRAW_BOX) : DRAW_LIMIT)) vidSkip = 1;
    }
    vidSkipped = vidSkip;
    if (vidSkip) { vidSkip = 0; vidHold = blkOn; return; } // 相打ちは2人分の計算が重い。直後は両者が止まるので、次のフレームに描く
    x[0] = fgtX[0] >> 4; x[1] = fgtX[1] >> 4;
    vidPos = 0; vidHi = 0;
    if (vidTitle) { if (vidTitle == 1) vidTitleDraw(); else recDraw(); } // 対戦中に通る判定を増やさない（処理落ちの余裕がない）
    if (vidMode == V_MAP) { vidSpr(scrMarkX - 16, scrMarkY - 17, (vidFrames & 8) ? T_HIT : T_HIT + 4, ATTR(3, 6), 1); goto rest; }
    if (vidMode == V_SELECT && scrFree == 0) { // 1人目だけ。カメラは scr が動かす
        x[0] -= vidCam;
        vidChoose(1);
        vidPlace(0, x[0]);
        vidSpr(x[0] - 16, FOOT_FRONT - 9, T_SHADOW, ATTR(2, 2), 0);
        vidSpr(x[0], FOOT_FRONT - 9, T_SHADOW, ATTR(2, 2) | FLIP, 0);
        goto rest;
    }
    if (vidMode == V_SCENE || vidMode == V_FACES) goto rest; // キャラクターは出さない
    vidCam = ((x[0] + x[1]) >> 1) - 128;
    if (vidCam < 0) vidCam = 0;
    if (vidCam > STAGE_W - 256) vidCam = STAGE_W - 256;
    x[0] -= vidCam; x[1] -= vidCam;
    vidChoose(2);
    if (vidBox) vidBoxes(x);
    f = fgtFront;
    if (fgtDepth[f] > fgtDepth[f ^ 1]) f ^= 1; // 手前のラインにいる方を手前に描く
    // 2人のラインが違うとき、奥のラインの効果は、手前の人の後ろに描く。飛び道具は、打った人が移っていても、飛んでいるラインで決める
    late = 0;
    if (vidBox == 0 && fgtDepth[f ^ 1] - fgtDepth[f] >= DEPTH / 2) for (i = 0; i < 2; i++) if ((prjOn[i] ? (prjLine[i] ? DEPTH : 0) : fgtDepth[i]) - fgtDepth[f] >= DEPTH / 2 && fgtAtk[i] != N_GL && fgtAtk[i] != N_GH) late |= i + 1;
    if (late == 0) vidEffects(x, 0, 2);
    else if (late != 3) vidEffects(x, 2 - late, 3 - late); // 手前のラインの分だけ
    if (fgtSparkT) vidSpr(fgtSparkX - vidCam - 16, FOOT_FRONT - 17 - fgtSparkY, fgtSparkBlock ? T_BLOCK : vidSpark(), ATTR(2, 6), 1);
    if (late) {
        if ((vidFire & (f + 1)) == 0) vidPlace(f, x[f]);
        if (vidRear == 1) vidSashTail(); else if (vidRear) vidSashMass();
        vidRear = 0;
        if (late == 3) vidEffects(x, 0, 2); else vidEffects(x, late - 1, late);
        f ^= 1;
        if ((vidFire & (f + 1)) == 0) vidPlace(f, x[f]);
    } else if (vidFire == 0) { vidPlace(f, x[f]); vidPlace(f ^ 1, x[f ^ 1]); }
    else { if ((vidFire & (f + 1)) == 0) vidPlace(f, x[f]); f ^= 1; if ((vidFire & (f + 1)) == 0) vidPlace(f, x[f]); }
    if (vidRear == 1) vidSashTail(); else if (vidRear) vidSashMass();
    if (vidRockA) vidSpr(vidRockX, FOOT_FRONT - 31 - DEPTH, vidRock, vidRockA, 1);
    // 大山気弾が出ている間は、体の光を出さない。1本の走査線に出せる枚数（8ドット幅で34枚）を超え、波の縁が欠けるため
    if (vidBox == 0 && arcOn == 0 && (prjOn[0] == 0 || !IS_WAVE(prjAtk[0])) && (prjOn[1] == 0 || !IS_WAVE(prjAtk[1]))) { vidAuraDraw(0, x); vidAuraDraw(1, x); }
    if (vidBox == 0) for (i = 0; i < 2; i++) {
        if (fgtPose[i] == P_DOWN && fgtH[i] == 0) { // 倒れている間は、体の幅に広げて、下に薄くのぞかせる
            // 1本の走査線に出せる枚数（8ドット幅で34枚）を超えると、手前の絵（烈風陣の柱、カジの棹）から欠ける。相手が必殺技を出している間と、カジがいるときは、影をやめて8枚空ける
            if ((fgtAct[i ^ 1] == A_ATTACK && IS_SPECIAL(fgtAtk[i ^ 1])) || fgtChar[0] == C_KAJI || fgtChar[1] == C_KAJI) continue;
            f = FOOT_FRONT - 11 - fgtDepth[i];
            vidSpr(x[i] - 40, f, T_SHADOW, ATTR(2, 2), 0); vidSpr(x[i] - 24, f, T_SHADOW, ATTR(2, 2) | FLIP, 0);
            vidSpr(x[i] + 8, f, T_SHADOW, ATTR(2, 2), 0); vidSpr(x[i] + 24, f, T_SHADOW, ATTR(2, 2) | FLIP, 0);
            continue;
        }
        vidSpr(x[i] - 16, FOOT_FRONT - 9 - fgtDepth[i], T_SHADOW, ATTR(2, 2), 0);
        vidSpr(x[i], FOOT_FRONT - 9 - fgtDepth[i], T_SHADOW, ATTR(2, 2) | FLIP, 0);
    }
rest:
    if (vidMode == V_SELECT) for (i = 1; i < vidPos; i += 4) oamMemory[i] -= SEL_UP;
    if (vidPos & 12) oamMemory[512 + (vidPos >> 4)] = vidHi;
    for (i = vidPos; i < vidOld; i += 4) oamMemory[i + 1] = 224;
    vidOld = vidPos;
}

u8 vidDim, vidDimHave; // 画面の明るさ。15 = ふつう、0 = 真っ黒
u16 vidBlink; // 点滅の状態。ビット0、1 = その人の棒が赤い
#define SCROLL(reg, v) *(vuint8 *)(reg) = (v); *(vuint8 *)(reg) = (v) >> 8

// VBlankを待ち、画面に関わる書き込みをすべて済ませる
void vidSync(void)
{
    u8 i;
    u16 n, x;
    WaitForVBlank();
    if (vidDim != vidDimHave) { vidDimHave = vidDim; *(vuint8 *)0x2100 = vidDim; }
    vidFrames++;
    n = 0xFFFF;
    if (vidShake) { vidShake--; if (vidShake & 2) n = 2; }
    if (vidMode == V_FACES) {
        SCROLL(0x210D, vidSlide[0]);
        x = -vidSlide[1];
        SCROLL(0x210F, x);
    } else {
        x = vidMode == V_SELECT || vidMode == V_MAP ? 0 : vidCam;
        SCROLL(0x210D, x);
        x = vidCam >> 1;
        SCROLL(0x210F, x);
    }
    SCROLL(0x210E, n);
    SCROLL(0x2110, n);
    if (vidMode != V_STAGE) {
        if (vidMode == V_SCENE && vidDawn != vidDawnHave) { vidDawnHave = vidDawn; dmaCopyCGram((u8 *)dawn_pal + (u16)vidDawn * 160, 32, 160); }
    }
    if (vidBox && vidMode != V_STAGE) vidBox = 0;
    if (vidBox != vidBoxHave) { // 小物の1段目を、箱のタイルと入れ替える。コマの転送は次のフレームから
        vidBoxHave = vidBox;
        dmaCopyVram(vidBox ? box_til : fx_til, T_SHADOW * 16, 1024);
        if (vidBox) dmaCopyCGram(box_pal, 240, 32);
        vidAuraHave = 255;
        return;
    }
    if (vidAura != vidAuraHave && vidBox == 0 && vidTitle != 1) { vidAuraHave = vidAura; dmaCopyCGram((u8 *)(chrAura + ((u16)vidAura << 4)), 240, 32); }
    if (hudIn != hudOut) vidSendCells();
    // 体力が少ない方の棒を赤く点滅させる（パレット0と1の、残りの色）
    n = 0;
    if (vidFrames & 8) { if (fgtHp[0] <= LOW_HP) n = 1; if (fgtHp[1] <= LOW_HP) n |= 2; }
    if (n != vidBlink) { // 変わったときだけ書く
        vidBlink = n;
        *(vuint8 *)0x2121 = 2;
        *(vuint8 *)0x2122 = (n & 1) ? 0x1F : 0x5F;
        *(vuint8 *)0x2122 = (n & 1) ? 0x1C : 0x13;
        *(vuint8 *)0x2121 = 6;
        *(vuint8 *)0x2122 = (n & 2) ? 0x1F : 0x5F;
        *(vuint8 *)0x2122 = (n & 2) ? 0x1C : 0x13;
    }
    // コマの転送は1フレームに1人分だけ。両方変わったら、前に送っていない方を先に
    if (vidHold) return;
    if (vidWant[0] == vidHave[0] && vidWant[1] == vidHave[1]) { if (vidTitle) { if (vidTitle == 1) return; if (recNew) { vidReadLine(); if (vidLine >= 225 && vidLine <= 246) recSend(); return; } } if (poleOk == 0 || fxLeft[0] || fxLeft[1] || fxHave[0] != fgtChar[0] || fxHave[1] != fgtChar[1]) vidFxSend(); return; } // 小物の入れ替えは、人が替わった直後だけ。コマを先に送る
    i = vidLast ^ 1;
    if (vidWant[i] == vidHave[i]) i ^= 1;
    if (vidWant[i] != vidHave[i]) {
        // 転送には約21本分かかる。文字の転送（2KB）と重なって時間がなければ、次のフレームに回す
        vidReadLine();
        if (vidLine < 225 || vidLine > SEND_LIMIT) { vidLate++; if (blkOn && blkShow[i] != blkHave[i]) vidTorn++; return; }
        vidLast = i;
        vidPose = vidWant[i];
        vidDest = i ? 0x80 : 0;
        vidSendPose();
        *(vuint8 *)0x420C = recDma; // 転送で止まったので、入れ直す
        vidHave[i] = vidPose; if (blkOn) blkHave[i] = blkWant[i];
        if (vidPalHave[i] != (i && fgtChar[0] == fgtChar[1] ? fgtChar[1] | 128 : fgtChar[i])) vidSendPal(i); // 人が替わったら、色もいっしょに
        if (vidLine < 225) vidLine += 262; // 表示が始まってしまった
        if (vidLine > vidWorst) vidWorst = vidLine;
    }
}

void vidTimed(void) // vidDraw() の直後に、描くのにかかった長さを覚える。音の処理は、音源の返事しだいで長さが揺れるので、含めない
{
    if (vidSkipped) return;
    vidReadLine();
    vidCost = vidLine - vidStart; if (vidStart >= 225) vidCost += 262;
}

// 1フレームの処理が、どの走査線で終わったか。VBlankの残りで終われば0
void vidMeasure(void)
{
    vidReadLine();
    if (vidLine < 225 && vidLine > vidBusy) vidBusy = vidLine;
}

extern const u8 *mapPart[]; // ステージのマップと手前のタイル。2KBずつ、絵のバンクの末尾に分けて置いてある（マップが1人4つ〔手前2つ、奥2つ〕、その後ろに手前のタイルが1人5つ）

void vidLoadMap(char *m, u8 n, u16 d) // m = 港の絵のマップ。なければ、その人のマップの n 番目から
{
    const u8 **p;
    if (m) { dmaCopyVram(m, d, 4096); return; }
    p = &mapPart[((u16)vidHome << 2) + n];
    dmaCopyVram((u8 *)p[0], d, 2048); dmaCopyVram((u8 *)p[1], d + 1024, 2048);
}

void vidLoad(char *nt, u16 nn, char *nm, char *ft, u16 fn, char *fm, char *pal)
{
    const u8 **p;
    u8 i;
    if (nm) dmaCopyVram(nt, 0x3000, nn);
    else { // 人ごとのステージ。nt は、10KBを超えた残り
        p = &mapPart[(CHARS << 2) + (u16)vidHome * 5];
        for (i = 0; i < 5 && p[i]; i++) dmaCopyVram((u8 *)p[i], 0x3000 + ((u16)i << 10), 2048);
        dmaCopyVram(nt, 0x4400, nn);
    }
    vidLoadMap(nm, 0, 0x6800);
    dmaCopyVram(ft, 0x4600, fn);
    vidLoadMap(fm, 2, 0x7400);
    dmaCopyCGram(pal, 32, 160);
    dmaCopyCGram(hud_pal, 0, 64); // 選択画面が、文字の色の一部を顔に使っている
    vidMode = V_STAGE; vidDawn = 15; vidDawnHave = 15; vidShake = 0; vidLogo = 0;
    bgSetScroll(2, 0, 0xFFFF);
}

void vidStage(void) // 夕暮れの港。オープニング、題名、選択、エンディング
{
    vidHome = 255;
    vidLoad(near_til, near_til_end - near_til, near_map, far_til, far_til_end - far_til, far_map, stage_pal);
}

#define ARENA(k) vidLoad(k##_near_til, k##_near_til_end - k##_near_til, 0, k##_far_til, k##_far_til_end - k##_far_til, 0, k##_stage_pal)
void vidArena(u8 c) // 対戦の場所。人ごとに違う
{
    vidHome = c;
    switch (c) {
    case C_KAI: ARENA(kai); break;
    case C_DOGAN: ARENA(dogan); break;
    case C_MISAKI: ARENA(misaki); break;
    case C_AKEBI: ARENA(akebi); break;
    case C_SOMA: ARENA(soma); break;
    case C_RAIGA: ARENA(raiga); break;
    case C_HANUL: ARENA(hanul); break;
    case C_JIG: ARENA(jig); break;
    case C_GENSAI: ARENA(gensai); break;
    case C_YAMATO: ARENA(yamato); break;
    case C_KAJI: ARENA(kaji); break;
    case C_BALDUR: ARENA(baldur); break;
    default: ARENA(mikado); break;
    }
}

extern const u8 *const endPic[]; // data/stages.inc
void vidRowSend(u16 map, u8 r, u8 c, u8 n);
void vidPicture(u8 n) // 一枚絵。BG1 の257番のタイルから。BG2 の0番（BG1 の256番）は空白のまま残す
{
    const u8 *p = endPic[n], *q;
    u8 r, x, w = 20, c = 6, top = 2;
    u16 t = 257;
    vidFacesOff();
    if (n == CHARS) { w = 28; c = 2; top = 9; *(vuint8 *)0x2121 = 0; *(vuint8 *)0x2122 = 0xFF; *(vuint8 *)0x2122 = 0x7F; } // 地を白に。戻すのは、次の画面の hud_pal の転送
    dmaCopyCGram((u8 *)p, 32, 160);
    q = p + 160;
    while (t < 257 + 280) {
        for (x = 0; x < w; x++) { vidRowBuf[x] = t | ((u16)*q << 8); q++; t++; }
        vidRowSend(0x6800, top, c, w);
        top++;
    }
    dmaCopyVram((u8 *)q, 0x4010, 8960);
    vidSlide[0] = 0;
}

void vidMapBoss(u8 c) // 現れたボスの建物を、地図に書き加える。画面を消している間に呼ぶ
{
    u16 *p = (u16 *)map_boss_yamato;
    u16 n;
    u8 i;
    if (c == C_KAJI) p = (u16 *)map_boss_kaji;
    if (c == C_BALDUR) p = (u16 *)map_boss_baldur;
    if (c == C_MIKADO) p = (u16 *)map_boss_mikado;
    n = p[1];
    dmaCopyVram((u8 *)(p + 2 + n * 2), 0x3000 + (p[0] << 4), n << 5);
    p += 2;
    *(vuint8 *)0x2115 = 0x80;
    for (i = 0; i < n; i++) { *(vuint16 *)0x2116 = 0x6800 + p[0]; *(vuint16 *)0x2118 = p[1]; p += 2; }
}

void vidMap(void)
{
    vidFacesOff();
    dmaCopyVram(map_til, 0x3000, map_til_end - map_til); // 895番まで。256番は BG2 の0番（0x4000）なので、空白にしてある
    dmaCopyVram(map_map, 0x6800, 2048);
    dmaCopyCGram(map_pal, 32, 160);
    vidMode = V_MAP;
}

void vidRowSend(u16 map, u8 r, u8 c, u8 n) // vidRowBuf の n マスを、マップの (c, r) から書く
{
    dmaCopyVram((u8 *)vidRowBuf, map + ((u16)r << 5) + c, (u16)n << 1);
}

void vidNight(void) // 夜の港の色を半分の明るさにする（OPTION の文字を読みやすく）
{
    u8 i, k;
    u16 *p = (u16 *)dawn_pal;
    for (k = 32; k < 112; k += 16) {
        for (i = 0; i < 16; i++) { vidRowBuf[i] = (*p >> 1) & 0x3DEF; p++; }
        dmaCopyCGram((u8 *)vidRowBuf, k, 32);
    }
}

void vidSelect(void) // 遠景は残し、手前だけを顔と床に替える。上は2人の立ち姿、下は顔の一覧。タイル: 0 空白、1〜 床（4x8）、33 一覧の地、34〜 顔（1人16枚）
{
    u8 r, c, i;
    u16 t;
    dmaCopyVram(sel_til, 0x3000, sel_til_end - sel_til);
    for (i = 0; i < 32; i++) vidRowBuf[i] = 0;
    for (r = 0; r < 32; r++) {
        if (r >= SEL_FLOOR) for (c = 0; c < 32; c++) vidRowBuf[c] = r >= SEL_FLOOR + 3 ? 33 | 0x0800 : (1 + (r - SEL_FLOOR) * 4 + (c & 3)) | 0x0800;
        vidRowSend(0x6800, r, 0, 32);
    }
    for (i = 0; i < CHARS; i++) {
        if (i == HIDDEN && scrSecret == 0) continue;
        t = (34 + ((u16)i << 4)) | ((u16)vidFacePal[i == 12 ? 5 : i >> 1] << 10);
        for (r = 0; r < 4; r++) {
            for (c = 0; c < 4; c++) { vidRowBuf[c] = t; t++; }
            vidRowSend(0x6800, vidFaceR[i] + r, vidFaceC[i], 4);
        }
    }
    for (i = 0; i < 6; i++) dmaCopyCGram(sel_pal + ((u16)i << 5), vidFacePal[i] << 4, 32);
    // 太陽と街並み（パレット3）は、すぐ上の空の色で塗りつぶす。空いたパレットを6人目の顔が使う
    t = ((u16 *)far_map)[10 * 32 + SKY_COL];
    for (c = 0; c < 32; c++) vidRowBuf[c] = t;
    for (r = 11; r < 28; r++) { vidRowSend(0x7400, r, 0, 32); vidRowSend(0x7800, r, 0, 32); }
    // 5人目の顔が、大きい文字の色（BG3のパレット4〜7）の所を借りる。床は遠景の色（パレット2）で足りる
    dmaCopyCGram(hud_pal + 32, 0, 16);     // 大きい文字の色は、体力の棒の所（0と1）へ移す。戻すのは vidStage() と vidFacesOff()
    vidMode = V_SELECT; vidShake = 0; vidLogo = 0;
}

void vidFacesOff(void) // 両方の顔を消す。BG1 の0番と、BG2 の0番（0x4000）を空白にする
{
    dmaCopyVram(sel_til, 0x3000, 32);
    dmaCopyVram(sel_til, 0x4000, 32);
    dmaCopyVram((u8 *)hudMap, 0x6800, 2048); // hudMap は hudInit() の直後で、全部0
    dmaCopyVram((u8 *)hudMap, 0x6C00, 2048);
    dmaCopyVram((u8 *)hudMap, 0x7400, 2048);
    dmaCopyVram((u8 *)hudMap, 0x7800, 2048);
    dmaCopyCGram(hud_pal, 0, 64);
    vidMode = V_FACES; vidSlide[0] = 128; vidSlide[1] = 128; vidShake = 0; vidLogo = 0;
}

void vidFacePut(u8 side, u8 *pal, u8 *map, u8 *til, u16 n) // side: 0 = 左（BG1、右向き）、1 = 右（BG2、左右を反転）
{
    u16 *q = (u16 *)map;
    u8 r, x;
    dmaCopyVram(til, side ? 0x4600 : 0x3000, n);
    dmaCopyCGram(pal, side ? 80 : 64, 32);
    for (r = 0; r < 16; r++) {
        for (x = 0; x < 16; x++) {
            if (side) vidRowBuf[15 - x] = (*q + 96) | 0x5400;
            else vidRowBuf[x] = *q | 0x1000;
            q++;
        }
        vidRowSend(side ? 0x7400 : 0x6800, 5 + r, side ? 16 : 0, 16);
    }
}

extern const u8 *const losePic[]; // data/stages.inc
void vidFaceLose(u8 side, u8 c) // 負けたときの顔
{
    u8 *p = (u8 *)losePic[c];
    vidFacePut(side, p, p + 32, p + 544, 8192);
}

void vidFace(u8 side, u8 c)
{
    char *t = face_kai_til, *m = face_kai_map;
    u16 n = face_kai_til_end - face_kai_til;
    if (c == C_DOGAN) { t = face_dogan_til; m = face_dogan_map; n = face_dogan_til_end - face_dogan_til; }
    if (c == C_MISAKI) { t = face_misaki_til; m = face_misaki_map; n = face_misaki_til_end - face_misaki_til; }
    if (c == C_AKEBI) { t = face_akebi_til; m = face_akebi_map; n = face_akebi_til_end - face_akebi_til; }
    if (c == C_SOMA) { t = face_soma_til; m = face_soma_map; n = face_soma_til_end - face_soma_til; }
    if (c == C_RAIGA) { t = face_raiga_til; m = face_raiga_map; n = face_raiga_til_end - face_raiga_til; }
    if (c == C_HANUL) { t = face_hanul_til; m = face_hanul_map; n = face_hanul_til_end - face_hanul_til; }
    if (c == C_JIG) { t = face_jig_til; m = face_jig_map; n = face_jig_til_end - face_jig_til; }
    if (c == C_GENSAI) { t = face_gensai_til; m = face_gensai_map; n = face_gensai_til_end - face_gensai_til; }
    if (c == C_YAMATO) { t = face_yamato_til; m = face_yamato_map; n = face_yamato_til_end - face_yamato_til; }
    if (c == C_KAJI) { t = face_kaji_til; m = face_kaji_map; n = face_kaji_til_end - face_kaji_til; }
    if (c == C_BALDUR) { t = face_baldur_til; m = face_baldur_map; n = face_baldur_til_end - face_baldur_til; }
    if (c == C_MIKADO) { t = face_mikado_til; m = face_mikado_map; n = face_mikado_til_end - face_mikado_til; }
    vidFacePut(side, (u8 *)face_pal + ((u16)c << 5), (u8 *)m, (u8 *)t, n);
}

void vidInit(void)
{
    u8 i;
    setScreenOff();
    WaitForVBlank();
    dmaClearVram(); vidGap[0] = 0; vidGap[1] = 0;
    vidArena(fgtChar[1]);
    bgSetGfxPtr(1, 0x4000);
    bgSetMapPtr(1, 0x7400, SC_64x32);
    bgSetGfxPtr(0, 0x3000);
    bgSetMapPtr(0, 0x6800, SC_64x32);
    oamInitGfxSet(fx_til, 32, fx_pal, 32, 2, 0x0000, OBJ_SIZE16_L32);
    dmaCopyCGram(hit_pal, 224, 32);
    dmaCopyVram(fx_til, T_SHADOW * 16, fx_til_end - fx_til);
    for (i = 0; i < 2; i++) {
        fxHave[i] = fgtChar[i]; fxLeft[i] = 0; fxSheet[i] = 0;
        dmaCopyCGram(fxset_pal + ((u16)fgtChar[i] << 5), i ? 208 : 192, 32);
        for (vidLast = 0; vidLast < 8; vidLast++) vidFxPut(i, vidLast);
    }
    poleOk = 1;
    for (i = 0; i < 4; i++) blkBit[i] = vidX9[i];
    for (i = 0; i < 2; i++) { vidHave[i] = 0; blkHave[i] = 0; blkWant[i] = 0; blkShow[i] = 0; }
    vidSkip = 0; vidCost = 0; vidEnd = DRAW_END; blkOn = 0; blkSeen[0] = 0xFFFF; blkSeen[1] = 0xFFFF; blkWide[0] = 0; blkWide[1] = 0;
    vidLast = 0;
    vidAura = 0; vidAuraHave = 255; vidBox = 0; vidBoxHave = 0; vidMiss = 0; vidTitle = 0; vidLogo = 0; vidLogoHave = 0;
    oamClear(0, 0);
    vidOld = 512;
    dmaCopyVram(hud_til, 0x2000, hud_til_end - hud_til);
    dmaCopyCGram(hud_pal, 0, 64);
    bgSetGfxPtr(2, 0x2000);
    bgSetMapPtr(2, 0x7000, SC_32x32);
    hudInit();
    setMode(BG_MODE1, BG3_MODE1_PRIORITY_HIGH);
    *(vuint8 *)0x212D = 3; *(vuint8 *)0x2130 = 2; *(vuint8 *)0x2131 = 0; // 柱の色の合成。setMode() が消すので、その後に書く
    bgSetScroll(2, 0, 0xFFFF);
    vidDraw();
    for (i = 0; i < 2; i++) { // 最初のコマは画面を消したまま送る
        WaitForVBlank();
        vidPose = vidWant[i]; vidDest = i ? 0x80 : 0;
        vidSendPose();
        vidHave[i] = vidPose; blkHave[i] = blkWant[i];
        vidSendPal(i);
    }
    vidBoot = snes_vblank_count;
    while (snes_vblank_count < BOOT) WaitForVBlank(); // 起動の長さをそろえる（テストの時機が、素材の量でずれないように）
    bgSetScroll(0, vidCam, 0xFFFF);
    bgSetScroll(1, vidCam >> 1, 0xFFFF);
    vidDim = 15; vidDimHave = 15;
    vidBlink = 0; vidWorst = 0; vidBusy = 0; vidFrames = 2; vidLast = 0; vidLate = 0; vidTorn = 0; vidHold = 0;
}
