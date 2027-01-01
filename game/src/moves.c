// 技表（題名の MOVE LIST）。1ページ目は基本の操作、2ページ目からは1人ずつ
#include "game.h"

#define VERSION "1.0.1" // 公開する版。公開のたびに上げる

// 命令の文字: a〜i は、テンキーの1〜9の方向の矢印（a ↙、b ↓、c ↘、d ←、f →、g ↖、h ↑、i ↗）。ほかは、そのまま書く
// 名前と命令が交互に並ぶ。0 で終わり。最後の1組は超必殺技（基本の操作だけは、ない）
const char *const movBase[] = {"LP  LIGHT PUNCH", "B", "LK  LIGHT KICK", "Y", "HP  HEAVY PUNCH", "A", "HK  HEAVY KICK", "X",
    "LINE MOVE", "L OR Y+B", "LINE BLAST", "R OR X+A", "THROW", "NEAR d/f+HP", "DODGE ATTACK", "GUARD, f+LP", "BACK STEP", "d,d", 0};
const char *const movKai[] = {"FUGADAN", "bcf+P", "SHOSENKYAKU", "fbc+K", "TOPPUKEN", "bad+P", "TSUMUJI OTOSHI", "bad+K", "REPPUJIN", "bcfbcf+HP", 0};
const char *const movDogan[] = {"GANSAI TOSSHIN", "HOLD d,f+P", "JIBASHIRI", "bad+K", "RYOASHI OTOSHI", "HOLD HK 5 SEC", "OIWA OTOSHI", "NEAR fdbh+HP", "HOZANGEKI", "HOLD d,fdf+HP", 0};
const char *const movMisaki[] = {"AKARIDAMA", "bcf+P", "OAKARIDAMA", "bcf+HOLD P", "ORIDAMA", "AIR bcf+P", "MIKAZUKIHA", "bad+P", "HASHIRI HIRATE", "fcbad+K",
    "HANENAMI", "fbc+P", "TSURANENAMI", "bad+K", "AIR THROW", "AIR d/f+HP", "OSHIO RANBU", "bcfbcf+HP", 0};
const char *const movAkebi[] = {"OGI TOBASHI", "bcf+P", "KAGARIBI", "bad+P", "YOIGAKE", "bcf+K", "YOWATARI", "HOLD b,h+P", "AIR THROW", "AIR d/f+HP", "HYAKUYA NO HONO", "badbad+HP", 0};
const char *const movSoma[] = {"SUIGETSUSHO", "bad+P", "KAGEWATARI", "af+P", "NOBORIUZU", "fbc+P", "KOGETSUKYAKU", "bcf+K", "SOGETSU RANKYAKU", "HOLD b,cf+HK", 0};
const char *const movRaiga[] = {"SUNABASHIRI", "dabcf+P", "TENTSUKI HIZA", "fbc+K", "RAISOKYAKU", "af+K", "HYAKURAIKEN", "TAP P 4 TIMES", "OSUNAARASHI", "bcfbcf+HP", 0};
const char *const movHanul[] = {"MIKAZUKI OTOSHI", "bad+K", "TENBAGERI", "HOLD b,h+K", "HAYABUSA OTOSHI", "AIR b+K", "SOTEN HYAKUSHU", "badabcf+HK", 0};
const char *const movJig[] = {"KOMAMAWARI", "HOLD d,f+P", "HANEODORI", "bad+K", "TATSUMAKI STEP", "bcfi+K", "MATSURIJIME", "NEAR dabcfib+HP+HK", 0};
const char *const movGensai[] = {"GOISHIUCHI", "HOLD d,f+P", "HASHIRI IPPON", "HOLD d,f+K", "TANINAGASHI", "NEAR HOLD b,h+P", "DAIOJO OTOSHI", "NEAR HOLD a,c+HP+HK", 0};
const char *const movYamato[] = {"SANKIDAN", "bcf+P", "TOBIISHI", "af+K", "IWANOBORI", "fbc+P", "HYAPPONZUKI", "TAP HP", "TAIZANKIDAN", "fdabcf+HP", "MUSHIN RENBU", "badaf+HP+HK", 0};
const char *const movKaji[] = {"MIZUGURUMA", "TAP P", "SAOZUKI", "HOLD d,f+P", "SUZUMEUCHI", "HOLD d,i+P", "WATARIDORI", "bad+K", "HONO NO OMIZUGURUMA", "bcfbcf+HP+HK", 0};
const char *const movBaldur[] = {"HODAN HIGH", "bad+P", "HODAN LOW", "bad+K", "ONO OTOSHI", "bcf+K", "JOMON", "dabcf+P", "FUYU NO ONAMI", "HOLD d,i+HP+HK", 0};
const char *const movMikado[] = {"JIZAKI", "bad+P", "NICHIRIN OTOSHI", "bcf+P", "KIHA", "bcf+K", "KAESHI HIGH", "dabcf+LK", "KAESHI MIDDLE", "dabcf+HK", "HAPPO MIDARE", "bcf+HP+HK", 0};

#define ROW0 5        // 最初の技の行。1つおき
#define LAST 24       // 説明の行
#define WHITE 0x2800
#define YELLOW 0x2C00
u8 movPage;           // 0 = 基本の操作、1 + C_… = その人
u8 movRow;            // 次に書く行。LAST を過ぎたら書き終わり
char movBuf[33];

const char *const *movList(u8 p)
{
    switch (p) {
    case 0: return movBase;
    case 1 + C_KAI: return movKai;
    case 1 + C_DOGAN: return movDogan;
    case 1 + C_MISAKI: return movMisaki;
    case 1 + C_AKEBI: return movAkebi;
    case 1 + C_SOMA: return movSoma;
    case 1 + C_RAIGA: return movRaiga;
    case 1 + C_HANUL: return movHanul;
    case 1 + C_JIG: return movJig;
    case 1 + C_GENSAI: return movGensai;
    case 1 + C_YAMATO: return movYamato;
    case 1 + C_KAJI: return movKaji;
    case 1 + C_BALDUR: return movBaldur;
    }
    return movMikado;
}

u16 movCell(char c) // 文字のタイル。矢印は ( ↓ と ) ↘ を裏返して使う
{
    switch (c) {
    case 'a': return (')' - 32) | 0x4000;
    case 'b': return '(' - 32;
    case 'c': return ')' - 32;
    case 'd': return '<' - 32;
    case 'f': return '>' - 32;
    case 'g': return (')' - 32) | 0xC000;
    case 'h': return ('(' - 32) | 0x8000;
    case 'i': return (')' - 32) | 0x8000;
    }
    return c - 32;
}

void movLine(u8 r) // 1行を、左の名前、右寄せの命令に組んで書く。使わない所は空白
{
    const char *const *p = movList(movPage);
    const char *s;
    u8 i, n, k, big;
    u16 a = WHITE;
    for (i = 0; i < 32; i++) movBuf[i] = ' ';
    if (r == LAST) {
        s = movPage ? "YELLOW: SUPER, AT LOW HEALTH" : "P: LP OR HP     K: LK OR HK";
        for (i = 2; *s; i++) { movBuf[i] = *s; s++; }
    } else {
        for (n = 0; p[n]; n += 2);
        big = movPage ? n - 2 : 255; // 超必殺技の名前の位置
        k = r - ROW0;
        if (k == big + 1) { s = p[big + 1]; a = YELLOW; } // 超必殺技の命令は長いので、次の行
        else if ((k & 1) || k >= n) s = 0;
        else {
            s = p[k];
            for (i = 1; *s; i++) { movBuf[i] = *s; s++; }
            s = p[k + 1];
            if (k == big) { a = YELLOW; s = 0; }
        }
        if (s) {
            for (n = 0; s[n]; n++);
            for (i = 31 - n; *s; i++) { movBuf[i] = *s; s++; }
        }
    }
    for (i = 1; i < 31; i++) hudCell(i, r, movCell(movBuf[i]) | a);
}

void movName(void) // 大きい見出し
{
    const char *s = movPage ? chrName(movPage - 1) : "BASICS";
    u8 i;
    for (i = 2; i < 16; i += 2) {
        hudGlyph(i, 2, *s ? *s : ' ', YELLOW);
        if (*s) s++;
    }
}

void movGo(void)
{
    movPage = 0;
    movName();
    hudText(20, 2, "MOVE LIST", WHITE);
    for (movRow = ROW0; movRow <= LAST; movRow++) movLine(movRow);
    hudText(2, 26, "< > PAGE", WHITE);
    hudText(12, 26, "V" VERSION, WHITE);
    hudText(20, 26, "START EXIT", WHITE);
}

void movUpdate(u16 down)
{
    if (down & (KEY_START | KEY_SELECT)) { sndPlay(SFX_DECIDE); scrGo(S_TITLE); return; }
    if (down & (KEY_LEFT | KEY_UP | KEY_L)) {
        do { movPage = movPage ? movPage - 1 : CHARS; } while (movPage == 1 + HIDDEN && scrSecret == 0); // 隠しボスは、選べるようになってから
    } else if (down & (KEY_RIGHT | KEY_DOWN | KEY_R | KEY_A | KEY_B | KEY_X | KEY_Y)) {
        do { movPage = movPage == CHARS ? 0 : movPage + 1; } while (movPage == 1 + HIDDEN && scrSecret == 0);
    } else {
        if (movRow <= LAST) { movLine(movRow); movRow++; } // 1フレームに1行ずつ
        return;
    }
    sndPlay(SFX_CURSOR);
    movName();
    movRow = ROW0;
}
