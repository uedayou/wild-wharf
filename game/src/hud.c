// 体力、時間、名前、中央の文字（BG3）。変わったマスだけを予約する
#include "game.h"

#define HUD_MAP 0x7000
#define PAL(n) (((n) << 10) | 0x2000)
#define T_BIG 64
#define T_BAR 320
#define T_MARK 329
#define BIG_ROW 9

u16 hudAddr[128], hudVal[128], hudIn, hudOut;
char *hudStr;
u8 hudLen, hudCol; // 中央の文字。hudCol = 次に書く列、32なら書き終わり
u16 hudMap[1024]; // 送ったつもりの内容

void hudCell(u8 c, u8 r, u16 v)
{
    u16 i = ((u16)r << 5) + c;
    u16 next;
    if (hudMap[i] == v) return;
    hudMap[i] = v;
    next = (hudIn + 1) & 127;
    while (next == hudOut) vidSync(); // いっぱいなら、捨てずに待つ
    hudAddr[hudIn] = HUD_MAP + i;
    hudVal[hudIn] = v;
    hudIn = next;
}

void hudInit(void) // 画面を消している間に呼ぶ。VRAMのマップは0で消してある
{
    u16 i;
    for (i = 0; i < 1024; i++) hudMap[i] = 0;
    hudIn = 0; hudOut = 0; hudCol = 32; hudLen = 0;
}

void hudText(u8 c, u8 r, const char *s, u16 pal)
{
    while (*s) { hudCell(c, r, (*s - 32) | pal); c++; s++; }
}

void hudBar(u8 i, s16 hp) // 残りは画面の中央側。12マス
{
    u8 k;
    u16 v;
    for (k = 0; k < 12; k++) {
        v = hp >= 8 ? 8 : hp > 0 ? hp : 0;
        if (i) hudCell(18 + k, 2, (T_BAR + v) | PAL(1));
        else hudCell(13 - k, 2, (T_BAR + v) | PAL(0) | 0x4000);
        hp -= 8;
    }
}

u16 hudTone(u16 pal) // 大きい文字の上半分のパレット。下半分は、その次の番号
{
    if (vidMode == V_SELECT) return PAL(0); // 選択画面だけ場所が違う（vidSelect）
    return pal == PAL(2) ? PAL(6) : PAL(4); // 白を頼まれたら鋼、黄なら炎
}

void hudGlyph(u8 c, u8 r, u8 ch, u16 pal)
{
    u16 t = (T_BIG + ((u16)(ch - 32) << 2)) | hudTone(pal);
    if (ch == 32) t = 0;
    hudCell(c, r, t);
    hudCell(c + 1, r, t ? t + 1 : 0);
    hudCell(c, r + 1, t ? t + 0x402 : 0);
    hudCell(c + 1, r + 1, t ? t + 0x403 : 0);
}

void hudTime(u8 v)
{
    u8 d = 0;
    while (v >= 10) { v -= 10; d++; }
    hudGlyph(14, 1, '0' + d, PAL(2));
    hudGlyph(16, 1, '0' + v, PAL(2));
}

void hudMarks(u8 show) // 名前と、取った本数
{
    u8 i, k;
    const char *s;
    for (i = 0; i < 2; i++) { // 6文字の欄。右の名前は右に寄せる。余りは空白で消す
        s = chrName(fgtChar[i]);
        k = 0;
        while (s[k]) k++;
        if (i) k = 6 - k;
        hudText(i ? 24 + k : 2, 3, s, PAL(2));
        if (i) while (k) { k--; hudCell(24 + k, 3, 0); }
        else for (; k < 6; k++) hudCell(2 + k, 3, 0);
    }
    for (k = 0; k < 2; k++) {
        hudCell(13 - k, 3, show ? (T_MARK + (mchWins[0] > k)) | PAL(3) : 0);
        hudCell(18 + k, 3, show ? (T_MARK + (mchWins[1] > k)) | PAL(3) : 0);
    }
}

void hudBig(char *s) // 重いので、hudStep() が8列ずつ4フレームで書く
{
    hudStr = s; hudLen = 0; hudCol = 0;
    while (s[hudLen]) hudLen++;
}

void hudStep(void) // 毎フレーム呼ぶ
{
    u8 k, c = 16 - hudLen, d;
    u16 t;
    if (hudCol == 32) return;
    for (k = hudCol; k < hudCol + 8; k++) {
        t = 0;
        d = k - c;
        if (k >= c && d < (hudLen << 1)) {
            if (hudStr[d >> 1] != ' ') t = (T_BIG + ((u16)(hudStr[d >> 1] - 32) << 2) + (d & 1)) | PAL(4);
        }
        hudCell(k, BIG_ROW, t);
        hudCell(k, BIG_ROW + 1, t ? t + 0x402 : 0);
    }
    hudCol += 8;
}
