// 音。曲のデータは15（題名、1人ずつの「対戦、勝ち、負け」、エンディング）あり、1つだけを音源に置く。効果音は同時に1つだけ鳴る（ライブラリの制約）
#include "game.h"
#include "gen_bank.h"
#include "gen_vox.h"


u8 sndWant, sndSong;   // このフレームに鳴らしたい効果音（SFX_NONE = なし）、鳴っている曲（SONG_…）
u8 sndMute;            // 1 = 効果音と声を鳴らさない（エンディングの対戦。曲を聞かせる）
u8 sndHave;            // 音源にある曲のデータ
u8 sndHold, sndNow;    // 大事な音を、軽い音で切らないための残りフレーム数と、鳴っている音
u16 sndCount;          // 鳴らした回数（テスト用）
u8 sndLast;            // 最後に鳴らした音（テスト用）
u8 sndStopT;           // 一時停止を送り直すまでのフレーム数

// 声。ROMから毎フレーム少しずつ送りながら鳴らす。同時に1人だけ。音源の側は、512バイトの場所を使い回す（exrom.py が、ライブラリの音源のプログラムを直す）
#define VOX_PAGES 2          // 受け取り用の場所（256バイト単位）
extern u16 voxCut[];         // 切れ端の場所（番地、バンク）
void voxSend(void);          // voxsend.asm。voxSrc から voxN ブロックを送る
void voxClose(void);
u8 voxBusy;                  // 0 = 声の仕事がない（毎フレーム、これだけを見る）
u8 voxWait;                  // 始めるのを待てるフレーム数
u8 voxEnd;                   // 送り終えてから、音源に「おしまい」を知らせるまで（残りが鳴り終わるのを待つ）
u8 voxWant, voxRank, voxOn, voxNow; // 頼まれた声（1から。0 = なし）と大事さ、送っている声の大事さ（0 = なし）、鳴らした声（テスト用）
u8 voxAt, voxCutLeft, voxPos, voxRing; // 送っている切れ端、その残り、受け取り場所の中の位置と1周の長さ（ブロック）
u8 voxN, voxFlag, voxPitch, voxBank, voxFill;  // 送る数、合図（1 = 鳴らし始め、$FF = 先頭に戻る、$40 = おしまい）、速さ、読む場所のバンク、始めに多めに送るフレーム数
u16 voxSrc, voxLeft, voxAcc, voxRate, voxTick; // 読む場所、残りのブロック数、送る量の端数、1フレームに要る量（1/256ブロック）、前に送った時刻
u16 voxCount;                // 鳴らした回数（テスト用）
u8 sndSkip;                  // 1 = 声の蓄えが少ないので、効果音を1フレーム遅らせた
#define VOX_LOW(n) (voxOn && 40 - (voxFill << 1) < (voxAcc >> 8) + (n)) // 音源の蓄えが n ブロックより少ない（1フレームに8.3ブロック鳴る）

u16 sndKeys; // 曲を読んでいる間に押されたボタン

void sndPad(void) // 読み込み中だけ、VBlank ごとに呼ばれる
{
    u16 k;
    while (REG_HVBJOY & 1); // 自動の読み取りが終わるのを待つ
    k = REG_JOYxLH(0); // 先に変数へ入れる。816-tcc では sndKeys |= REG_JOYxLH(0) が番地の値になる
    sndKeys |= k;
}

u8 sndLoad(u8 m) // 曲と効果音を音源へ送る。m = 0 は題名の曲、1 + C_… はその人の曲。約1秒止まるので、動きのない画面で呼ぶ。かかったフレーム数を返す
{
    u8 i;
    u16 t, lag;
    void *old;
    sndKeys = 0;
    if (m == sndHave) return 0;
    if (sndHave != 255 && (voxOn || voxEnd)) voxClose();
    voxWant = 0; voxRank = 0;
    old = nmi_handler;
    nmiSet(sndPad);
    t = snes_vblank_count; lag = lag_frame_counter;
    spcStop();
    // spcFlush() は使わない。4.8.0 では戻り番地が壊れて暴走する。spcLoad() が中で待つ
    spcLoad(1 + m);
    for (i = 0; i < SFXS; i++) spcLoadEffect(i); // 曲を読むと、効果音も消える
    sndHave = m; sndSong = 255; sndWant = SFX_NONE; sndHold = 0;
    nmiSet(old);
    lag_frame_counter = lag; // ここで止まるのは分かっているので、処理落ちに数えない
    return snes_vblank_count - t;
}

void sndInit(u8 m) // 画面を消している間に1回だけ
{
    spcBoot();
    SOUND_BANKS // 番号の大きいバンクから順に
    spcAllocateSoundRegion(VOX_PAGES); // 曲を読む前に
    voxNow = 0; voxCount = 0; voxOn = 0; voxEnd = 0; voxFlag = 0; voxWait = 6; voxBusy = 0;
    sndHave = 255; sndNow = 0; sndCount = 0; sndLast = SFX_NONE; sndStopT = 0; sndMute = 0; sndFaded = 0;
    sndLoad(m);
}

void sndVoice(u8 c, u8 v) // 声を頼む。c = C_…、v = VO_…（番号の大きい方が大事）。大事な声の途中では鳴らさない
{
    v++;
    if (v < voxOn || v < voxRank) return;
    if (v == voxOn && voxFill) return; // 鳴り始めたばかりの声を、もう1人の声で切らない
    voxBusy = 1; voxRank = v; voxWant = c * 3 + v;
}

void voxClose(void) // 音源に「おしまい」を知らせる。声のチャンネルを、効果音に返す
{
    voxEnd = 0; voxOn = 0;
    voxN = 1; voxFlag = 0x40;
    voxSend();
}

void voxUpdate(void) // spcProcess() の前に、毎フレーム1回
{
    u8 n, t, start, room = 0; // room = このフレームの残り時間で送れるブロック数（1つに走査線2.3本、ほかに8本）
    if (voxWant == 0 && voxOn == 0 && voxEnd == 0) { voxBusy = 0; return; }
    vidReadLine();
    if (vidLine >= 208) return; // もう時間がない。進んだ分は、次のフレームでまとめて数える
    n = 188; // この走査線までに送り終える。音源の蓄えが16ブロック（約2.5フレーム分）を切ったら、200まで使う。返事が遅れると、15本ほど延びる
    if (VOX_LOW(16)) n = 200;
    if (vidLine < n) { room = n - (u8)vidLine; room = (room >> 2) + (room >> 3); }
    start = voxWant != 0;
    if (start && voxWait && room < 16) { voxWait--; start = 0; if (voxOn == 0) return; } // 待つ間も、鳴っている声には送り続ける。 忙しいフレームでは、6フレームまで待って始める
    if (start) {
        voxWant--; voxEnd = 0;
        voxOn = voxRank;
        if (voxRank == VO_ATK + 1) { voxPitch = 4; voxRing = VOX_RING4; voxRate = 2130; }
        else { voxPitch = 3; voxRing = VOX_RING3; voxRate = 1597; }
        voxAt = voxFirst[voxWant]; voxLeft = voxLen[voxWant]; voxCutLeft = 0; voxPos = 0;
        voxAcc = 24 << 8; voxFlag = 1; voxFill = 8; voxWait = 6; /* 鳴らし始めに多く送る。頭が途切れると、別の言葉に聞こえる */ voxTick = snes_vblank_count;
        voxWant++; voxNow = voxWant; voxWant = 0; voxRank = 0; voxCount++;
    } else {
        if (voxEnd) { voxEnd--; if (voxEnd == 0) voxClose(); }
        if (voxOn == 0) return;
        t = snes_vblank_count - voxTick; voxTick += t;
        while (t) { t--; voxAcc += voxRate; }
        if (voxFill) { voxFill--; voxAcc += 2 << 8; } // 約6フレーム分の余裕をためる
    }
    n = voxAcc >> 8;
    if (n > 26) n = 26;
    if (n > room) n = room;
    if (n < 3 && voxLeft > 3) { if (voxFlag == 0 || vidLine > 184) return; n = 6; } // 少しだけ送るのは割に合わない。鳴らし始めは必ず送るが、間に合わなければ次のフレームで（返事が遅れると、走査線36本ほどかかる）
    if (voxCutLeft == 0) {
        voxSrc = voxCut[voxAt << 1]; voxBank = voxCut[(voxAt << 1) + 1];
        voxAt++; voxCutLeft = VOX_CUT;
    }
    if (voxPos == voxRing) { voxPos = 0; voxFlag = 0xFF; }
    if (n > voxRing - voxPos) n = voxRing - voxPos; // 送り切れない分は、次のフレームへ
    if (n > voxCutLeft) n = voxCutLeft;
    if (n > voxLeft) n = voxLeft;
    if (n == 0) return;
    voxN = n;
    voxSend();
    voxFlag = 0;
    voxAcc -= (u16)n << 8; voxPos += n; voxCutLeft -= n; voxLeft -= n; voxSrc += (n << 3) + n;
    if (voxLeft == 0) { voxOn = 0; voxEnd = 12; }
}

void sndPlay(u8 n) // 効果音を頼む。同じフレームに重なったら、大事な方を鳴らす
{
    if (sndWant == SFX_NONE || sndRank[n] > sndRank[sndWant]) sndWant = n;
}

u8 sndFaded; // 1 = 曲の音量を下げた。次に sndMusic() を呼ぶと、元の音量で最初から鳴る

void sndFade(void) // 曲を約1.2秒で消す
{
    sndFaded = 1; spcFadeModuleVolume(7, 0); // 速さ 7、音量 0。4.8.0 のライブラリは、宣言（音量、速さ）と逆の順に読む
}

void sndMusic(u8 song) // 曲を替える。鳴っている曲なら、何もしない
{
    if (sndFaded) { sndFaded = 0; sndSong = 255; spcStop(); spcSetModuleVolume(255); }
    if (sndSong == song) return;
    if (song == SONG_TITLE) sndLoad(0);
    if (song == SONG_END) sndLoad(1 + CHARS);
    sndSong = song;
    spcPlay(song == SONG_TITLE || song == SONG_END ? 0 : sndStart[(sndHave - 1) * 3 + song - SONG_BATTLE]);
}

void sndPause(u8 on)
{
    // 音の出始めと重なると、1回の停止では音が鳴り残ることがある（約5%）ので、少し後にもう一度送る
    if (on) { spcPauseMusic(); sndStopT = 3; } else { spcResumeMusic(); sndStopT = 0; }
}

void sndUpdate(void) // 毎フレーム、ゲームの処理の後に呼ぶ
{
    if (sndStopT) { sndStopT--; if (sndStopT == 0) spcPauseMusic(); }
    if (sndHold) sndHold--;
    if (sndMute) { sndWant = SFX_NONE; voxWant = 0; }
    if (sndWant != SFX_NONE && (sndSkip || !VOX_LOW(20))) {
        sndSkip = 0;
        if (sndHold == 0 || sndRank[sndWant] >= sndRank[sndNow]) {
            spcEffect(sndPitch[sndWant], sndWant, sndVol[sndWant]);
            sndNow = sndWant; sndHold = 14; sndLast = sndWant; sndCount++;
        }
        sndWant = SFX_NONE;
    } else if (voxBusy) { // 効果音を鳴らすフレームは、技が当たって忙しいので、声は次へ回す
        if (sndWant != SFX_NONE) sndSkip = 1;
        voxUpdate();
        vidEnd = VOX_LOW(20) ? DRAW_VOX : DRAW_END;
    }
    spcProcess();
}
