// 全ファイル共通の宣言
// 接頭辞: scr = 画面の流れ、cpu = CPU、snd = 音、cmd = コマンド入力、prj = 飛び道具、vid = 画面、hud = 体力などの表示、fgt = キャラクターの動き、chr / atk = 表、mch = 試合の流れ
//
// VRAM（ワードアドレス）
//   0x0000-0x1FFF スプライト。左8列×10段が1人目、右8列×10段が2人目、160番から小物
//   0x2000-0x2FFF BG3のタイル      0x3000-0x45FF BG1（手前）のタイル。基準は0x3000
//   0x4600-0x67FF BG2（遠景）のタイル。基準は0x4000（96番から）
//   対戦前は BG1 と BG2 に大きい顔、選択画面は BG1 に小さい顔を読み込む（video.c）
//   0x6800-0x6FFF BG1のマップ 64x32  0x7000-0x73FF BG3のマップ  0x7400-0x7BFF BG2のマップ 64x32
// CGRAM: 0-15 BG3（4色×4組）、16-31 空き、32-111 ステージ、128- カイ、144- ドウガン、160- 小物、176- ミサキ、192- アケビ、208- ソウマ、224- ライガ
#ifndef GAME_H
#define GAME_H
#include <snes.h>
#include "gen_pose.h"
#include "gen_snd.h"

#define STAGE_W 512
#define EDGE 24         // ステージの端から体の中心まで
#define MAX_GAP 208     // 両者の間隔の上限
#define BODY 32         // 体どうしがこれより近づかない
#define FOOT_FRONT 208  // 手前のラインの足元の高さ（画面の座標）
#define DEPTH 16        // 奥のラインは、手前よりこれだけ上に描く
#define T_SHADOW 160
#define T_GLOW 172      // 必殺技の拳や足先の光。16x16が2枚
#define T_STONE 170     // 碁石。16x16が1枚
#define T_STAR 166      // ピヨリの星。16x16が2枚
#define T_PEBBLE 162    // 小さい岩。16x16が2枚
// 32x32。当たった火花3枚と、防いだ輪。色は6番の組（data/hit.pal）
#define T_HIT 192
#define T_BLOCK 204
// 人ごとの小物（飛び道具、炎、残像など）は、256番からの表に1人8枚（video.c の fxSlot[]）。絵は人ごとに決まった順に並ぶ
#define SPARK_TIME 10   // 火花が出ている長さ
#define SFX_NONE 255
#define MAXHP 96
#define LOW_HP 32       // これ以下で点滅し、超必殺技が出せる

enum { C_KAI, C_DOGAN, C_MISAKI, C_AKEBI, C_SOMA, C_RAIGA, C_HANUL, C_JIG, C_GENSAI, C_YAMATO, C_KAJI, C_BALDUR, C_MIKADO, CHARS };
#define IS_LITTLE(c) ((c) == C_MISAKI) // 少し小さい人（0.9倍）。ゲンサイ（0.8倍）は別に扱う
#define IS_BIG(c) ((c) >= C_BALDUR || (c) == C_DOGAN) // 体の大きい人
#define HIDDEN C_YAMATO  // 隠しボス。これより前はふつうの人、後ろはボス（勝ち抜き戦の最後に、番号の順に出る）
// A_DOWN 以降は攻撃が当たらない（A_LANE だけは別。fgtSafe() を参照）
enum { A_FREE, A_CROUCH, A_PREJUMP, A_JUMP, A_LAND, A_ATTACK, A_HURT, A_BLOCK, A_DOWN, A_AIRHIT, A_SWAY, A_ROLL, A_LANE, A_THROW, A_THROWN, A_BACK, A_DIZZY }; // A_DIZZY（ピヨリ）は、打撃も投げも当たる

// ---- chars.c ----
extern const u8 chrFwd[CHARS], chrBack[CHARS], chrJumpX[CHARS], chrAir[CHARS], chrHalf[CHARS], chrNear[CHARS], chrThrow[CHARS], chrThrowDamage[CHARS], chrStep[CHARS], chrCrawl[CHARS], chrBeat[CHARS];
extern const u8 chrTip[];
extern const u16 chrAura[];
extern const u8 chrPole[]; // カジの棹
extern const u8 chrTall[], chrLow[], bigLow[], bigHigh[], lilLow[], lilHigh[];
extern const u8 ownBox[], ownRow[], airBox[];
extern const u8 chrArcKai[47], chrArcDogan[39], chrArcMisaki[43], chrArcAkebi[45], chrArcSoma[45], chrArcRaiga[43], chrArcHanul[45], chrArcJig[45], chrArcGensai[47], chrArcYamato[43], chrArcBaldur[47], chrArcMikado[42], chrArcDown[24], chrArcSway[24], chrArcBack[20], chrArcLaneL[26], chrArcLaneH[47], chrArcRiseL[35], chrArcRiseH[48], chrAnchor[], chrWide[], chrTop[]; extern const u16 vidRow[]; // chrAnchor と chrTip は、人 * POSES + コマ
extern const u16 atkBase[CHARS];  // 技の表の、そのキャラクターの始まり
const char *chrName(u8 c);
u8 chrNext(u8 c, u8 other);      // 次の人。other は飛ばす
u8 chrBefore(u8 c, u8 other);    // 前の人
char *chrWins(u8 c);             // "KAI WINS" など
#define PREJUMP 4
#define LANDING 3

// 通常技。表の添字は キャラクター * ATKS + 番号
enum { N_SLP, N_SLK, N_SHP, N_SHK, N_CLP, N_CLK, N_CHP, N_CHK, N_JLP, N_JLK, N_JHP, N_JHK,
       N_BLAST, N_LLP, N_LLK, N_LHP, N_LHK,          // ライン飛ばし、ライン攻撃（弱P 弱K 強P 強K）
       N_FL, N_FH, N_UL, N_UH, N_KSUP,               // カイ: 風牙弾、昇旋脚、烈風陣
       N_RL, N_RH, N_GL, N_GH, N_DSUP,             // ドウガン: 岩砕突進、地走り、崩山撃
       N_PL, N_PH, N_BL, N_BH, N_HL, N_HH, N_MSUP,   // ミサキ: 灯り玉、跳ね波、連ね波、大潮乱舞
       N_NL, N_NH, N_EL, N_EH, N_DL, N_DH, N_ASUP,   // アケビ: 扇飛ばし、篝火、宵駆け、百夜の炎
       N_CL, N_CH, N_VL, N_VH, N_WL, N_WH, N_ZL, N_ZH, N_SSUP, // ソウマ: 水月掌、影渡り、昇り渦、弧月脚、双月乱脚
       N_TL, N_TH, N_KL, N_KH, N_QL, N_QH, N_XL, N_XH, N_RSUP, // ライガ: 砂走り、天突き膝、雷走脚、百雷拳、大砂嵐
       N_ML, N_MH, N_OL, N_OH, N_YL, N_YH, N_HSUP,   // ハヌル: 三日月落とし、天馬蹴り、隼落とし（空中で出す）、蒼天百蹴
       N_SPL, N_SPH, N_DVL, N_DVH, N_BSL, N_BSH, N_JSUP, // ジグ: こま回り、はね踊り、竜巻ステップ、祭り締め（つかむ）
       N_STL, N_STH, N_RNL, N_RNH, N_TNL, N_TNH, N_ESUP, // ゲンサイ: 碁石打ち、走り一本（走ってつかむ）、谷流し（つかむ）、大往生落とし（つかむ）
       N_PWL, N_PWH, N_FKL, N_FKH, N_GKL, N_GKH, N_ACL, N_ACH, N_FST, N_BIG, N_TSUP, // ヤマト: 山気弾、飛び石（とその2段目）、岩登り、百本突き、大山気弾、無心連舞（走ってつかむ）
       N_HBL, N_HBH, N_LBL, N_LBH, N_AXL, N_AXH, N_GAT, N_BSUP, // バルドル: 高い砲弾、低い砲弾、斧落とし、城門（当て身）、冬の大波
       N_GRL, N_GRH, N_SUL, N_SUH, N_BRL, N_BRH, N_CTH, N_CTM, N_OSUP, // ミカド: 地裂き、日輪落とし、気破、返し投げ（当て身。上段、中段）、八方乱れ
       N_WTL, N_WTH, N_THL, N_THH, N_SRL, N_SRH, N_WBL, N_WBH, N_FSUP, N_FRG, // カジ: 水車、棹突き、雀打ち、渡り鳥、炎の大水車（と、その炎の輪）
       N_BKL, N_BKH, N_CSL, N_CSH,                   // カイ: 突風拳（拳での突進）、旋風落とし（前へ回り込むかかと落とし）
       N_AFL, N_AFH, N_BGB, N_SWL, N_SWH, N_GBL, N_GBH, N_DUB, // ミサキ: 降り玉（空中）、大灯り玉（灯り玉を溜める）、三日月波、走り平手（走ってつかむ）、跳ね波（強）の2段目
       N_AIRT,                                       // 空中投げ（ミサキ、アケビ）
       N_MSB,                                        // アケビ: 夜渡り（後ろの壁へ跳び、滑空する）
       N_DKL, N_DKH, N_BOM, N_FBR,                   // ドウガン: 両足落とし（強Kを5秒、12秒以上溜める）、大岩落とし（つかむ）、火炎吹き（超）
       N_DODGE,                                      // 避け攻撃
       N_NLP, N_NLK, N_NHP, N_NHK, N_VLP, N_VLK, N_VHP, N_VHK, // 近距離の立ち技、垂直ジャンプの技
       ATKS };
#define IS_NEAR(k) ((k) >= N_NLP && (k) <= N_NHK)
#define IS_AIR(k) (((k) >= N_JLP && (k) <= N_JHK) || ((k) >= N_VLP && (k) <= N_VHK))
#define IS_LANE(k) ((k) >= N_LLP && (k) <= N_LHK)
#define IS_FLY(k) ((k) == N_ZL || (k) == N_ZH || (k) == N_SSUP) // 弧月脚と双月乱脚。足から飛ぶ
#define KIND_PARTS(k) (IS_DANCE(k) || (k) == N_WL || (k) == N_WH || (k) == N_KL || (k) == N_KH || (k) == N_BL || (k) == N_BH || IS_FLY(k) || IS_QUICK(k) || IS_HEEL(k)) // 当たる場所が、フレームごとに変わる
#define IS_DANCE(k) ((k) == N_EL || (k) == N_EH) // 篝火。回りながら、当たる場所が前、上、後ろ、前と変わる
#define KIND_LAUNCH(k) ((k) == N_DODGE || (k) == N_RL || (k) == N_HL || (k) == N_DL || (k) == N_VL || (k) == N_QL || (k) == N_BKL || (k) == N_ML || (k) == N_GKL || (k) == N_DKL) // 立っている相手も宙に飛ばす（続けて当たる技は最後の1回）。足から着地する
#define IS_SPECIAL(k) ((k) >= N_FL && (k) < N_DODGE)
#define IS_HEEL(k) ((k) == N_CSL || (k) == N_CSH)     // 旋風落とし。足が背中側、頭の上、前と回る
#define IS_DROP(k) ((k) == N_AFL || (k) == N_AFH)     // 降り玉。空中から斜め下へ撃つ
#define IS_SWIPE(k) ((k) == N_SWL || (k) == N_SWH)    // 三日月波
#define IS_GRAB(k) ((k) == N_GBL || (k) == N_GBH)     // 走り平手
#define IS_WHEEL(k) ((k) == N_WTL || (k) == N_WTH)     // 水車
#define IS_BIRD(k) ((k) == N_WBL || (k) == N_WBH)      // 渡り鳥
#define IS_DIVE(k) ((k) == N_YL || (k) == N_YH) // 空中で出し、着地で終わる必殺技
#define IS_QUICK(k) ((k) >= N_ML && (k) <= N_OH) // 4フレームおきに続けて当たる
#define IS_SPIN(k) ((k) == N_SPL || (k) == N_SPH) // こま回り。当たると跳ね返る
#define FIRE_BREATH 0 // ドウガンの火炎吹き（2つ目の超必殺技）。いまは外してある。1にすると戻る
#define IS_BALL(k) ((k) >= N_HBL && (k) <= N_LBH)     // 砲弾
#define IS_HIGHBALL(k) ((k) == N_HBL || (k) == N_HBH) // しゃがめば当たらない（大きい3人には当たる）
#define IS_AXE(k) ((k) == N_AXL || (k) == N_AXH)      // 斧落とし
#define IS_WAVE(k) ((k) == N_BIG || (k) == N_BSUP)    // 縦長の波で描く
#define IS_CRAWL(k) ((k) == N_FL || (k) == N_FH || (k) == N_TL || (k) == N_TH || (k) == N_RSUP || IS_GROUND(k)) // 足元まで届く飛び道具（風牙弾、砂走り、大砂嵐、地裂き）。上半身の無敵や避け攻撃では避けられない
#define IS_GROUND(k) ((k) == N_GRL || (k) == N_GRH)   // 地裂き。地面を走る
#define KIND_MIDBALL(k) ((k) == N_PL || (k) == N_PH || (k) == N_NL || (k) == N_NH || (k) == N_CL || (k) == N_CH || (k) == N_STL || (k) == N_STH || (k) == N_PWL || (k) == N_PWH) // 床から浮いて飛ぶ。寝そべる技なら下をくぐれる
#define IS_SUN(k) ((k) == N_SUL || (k) == N_SUH)      // 日輪落とし
#define IS_CRACK(k) ((k) == N_BRL || (k) == N_BRH)    // 気破
#define IS_CATCH(k) ((k) == N_GAT || (k) == N_CTH || (k) == N_CTM) // 当て身
#define KIND_SHOT(k) ((k) == N_FL || (k) == N_FH || (k) == N_PL || (k) == N_PH || (k) == N_NL || (k) == N_NH || (k) == N_CL || (k) == N_CH || (k) == N_TL || (k) == N_TH || (k) == N_RSUP || (k) == N_STL || (k) == N_STH || (k) == N_PWL || (k) == N_PWH || (k) == N_BIG || IS_BALL(k) || (k) == N_BSUP || IS_GROUND(k) || (k) == N_FRG || IS_DROP(k) || (k) == N_BGB) // 体から離れて当たる
#define KIND_BURST(k) (IS_SWIPE(k) || (k) == N_KSUP || (k) == N_GL || (k) == N_GH || IS_DANCE(k) || (k) == N_ASUP || (k) == N_SSUP || IS_CRACK(k) || IS_WHEEL(k) || (k) == N_THL || (k) == N_THH || (k) == N_FSUP || (k) == N_FBR) // 炎、風、気、衝撃波を前へ出す技。相手の飛び道具を消す
#define KIND_SUPER(k) ((k) == N_FBR || (k) == N_KSUP || (k) == N_DSUP || (k) == N_MSUP || (k) == N_ASUP || (k) == N_SSUP || (k) == N_RSUP || (k) == N_HSUP || (k) == N_JSUP || (k) == N_ESUP || (k) == N_TSUP || (k) == N_BSUP || (k) == N_OSUP || (k) == N_FSUP || (k) == N_FRG)
#define PRJ_RANK(k) (IS_SUPER(k) ? 2 : (k) == N_BIG || (k) == N_BGB) // 飛び道具の強さ。強い方が残る
#define IS_FLYKICK(k) ((k) == N_FKL || (k) == N_FKH) // 飛び石の1段目。触れると2段目に変わる
#define IS_CLIMB(k) ((k) == N_ACL || (k) == N_ACH)   // 岩登り
#define KIND_RUN(k) (IS_GRAB(k) || (k) == N_RNL || (k) == N_RNH || (k) == N_TSUP) // 走り一本と無心連舞。走って、触れたらつかむ
#define IS_HOLD(k) ((k) == N_BOM || (k) == N_JSUP || ((k) >= N_TNL && (k) <= N_ESUP)) // 近くでだけ出る、つかむ必殺技
#define KIND_RISE(k) ((k) == N_MSB || (k) == N_UL || (k) == N_UH || (k) == N_BL || (k) == N_BH || (k) == N_WL || (k) == N_WH || (k) == N_KL || (k) == N_KH || (k) == N_OL || (k) == N_OH || (k) == N_BSL || (k) == N_BSH || (k) == N_ACL || (k) == N_ACH || (k) == N_BSUP || (k) == N_SRL || (k) == N_SRH) // 対空技と、↗ で出す技。跳ぶ前に出せる
// 上の KIND_… は、chars.c の表 atkKind[] を作るときだけ使う。ゲームの処理では、表を1回引く IS_… を使う（比べ合わせを毎フレーム何度も通ると処理落ちする）
extern const u8 atkKind[256];
#define IS_SHOT(k) (atkKind[k] & 1)
#define IS_BURST(k) (atkKind[k] & 2)
#define IS_SUPER(k) (atkKind[k] & 4)
#define IS_RISE(k) (atkKind[k] & 8)
#define IS_CHARGE(k) ((k) == N_RL || (k) == N_RH || (k) == N_DSUP || (k) == N_OL || (k) == N_OH || (k) == N_SPL || (k) == N_SPH || ((k) >= N_STL && (k) <= N_ESUP) || (k) == N_THL || (k) == N_THH || (k) == N_SRL || (k) == N_SRH || (k) == N_BSUP || (k) == N_SSUP || (k) == N_MSB) // 溜め技。毎フレームは使わない
#define IS_PARTS(k) (atkKind[k] & 16)
#define IS_LAUNCH(k) (atkKind[k] & 32)
#define IS_MIDBALL(k) (atkKind[k] & 64)
#define IS_RUN(k) (atkKind[k] & 128)
#define KIND_INV(k) ((k) == N_WTL || (k) == N_WTH || (k) == N_FSUP || (k) == N_MSB || (k) == N_WBL || (k) == N_WBH || (k) == N_SUL || (k) == N_SUH || (k) == N_OSUP || (k) == N_AXL || (k) == N_AXH || (k) == N_ACL || (k) == N_ACH || (k) == N_FKL || (k) == N_FKH || (k) == N_TSUP || (k) == N_UL || (k) == N_UH || (k) == N_KL || (k) == N_KH || (k) == N_BL || (k) == N_BH || (k) == N_WL || (k) == N_WH || (k) == N_ML || (k) == N_MH || (k) == N_OL || (k) == N_OH || (k) == N_SPL || (k) == N_DVL || (k) == N_DVH || (k) == N_BSL || (k) == N_BSH || (k) == N_HSUP || (k) == N_ZL || (k) == N_ZH || (k) == N_DKL || (k) == N_RH || (k) == N_DH || (k) == N_ASUP || (k) == N_EL || (k) == N_EH || (k) == N_BLAST || (k) == N_DODGE) // 無敵がある必殺技。fgtInv() の switch に足したら、ここにも足す
#define KIND_NOGRAB(k) ((k) == N_RL || (k) == N_RH || (k) == N_DKL || (k) == N_DKH || ((k) >= N_BKL && (k) <= N_CSH) || IS_SPIN(k) || KIND_RUN(k) || (k) == N_OSUP || IS_DANCE(k) || (k) == N_VL || (k) == N_VH || (k) == N_QL || (k) == N_QH) // 突進と篝火は投げられない
#define KIND_GLOW(k) (IS_SPECIAL(k) && (k) != N_GL && (k) != N_GH && (k) != N_MSB && (k) != N_FBR && (k) != N_DKL && (k) != N_DKH && (k) != N_DUB && (k) != N_BGB && !KIND_RUN(k) && !IS_DANCE(k)) // 当たるまで、手足の先を光らせる
#define KIND_GLOWON(k) (KIND_GLOW(k) && !IS_CRACK(k) && !KIND_SHOT(k) && (k) != N_KSUP) // 当たっている間も光らせる。気破は、光の柱も描いて重いので、柱が出たら描かない
extern const u8 atkSort[256];
#define IS_INV(k) (atkSort[k] & 1)
#define IS_NOGRAB(k) (atkSort[k] & 2)
#define IS_GLOW(k) (atkSort[k] & 4)
#define IS_GLOWON(k) (atkSort[k] & 8)
#define IS_MULTI(k) (atkHits[k] > 1)                 // 続けて当たる
#define ATK_NONE 255
enum { LV_HIGH, LV_LOW, LV_MID }; // 上段、下段（しゃがみガードだけ）、中段（立ちガードだけ）
extern const u8 atkStart[], atkActive[], atkEnd[], atkDamage[], atkReach[];
extern const s8 atkHit[], atkGuard[];   // 有利フレーム（当たったとき、ガードされたとき）
extern const u8 atkLow[], atkHigh[], atkLevel[], atkDown[], atkHeavy[], atkHits[], atkPoseA[], atkPose0[], atkPose1[], atkPose2[], atkPoseF[], atkPoseR[]; // 添字は番号だけ

// ---- fighter.c ----  添字 0 = 1人目、1 = 2人目
extern s16 fgtX[2];     // 1ドット = 16
extern s16 fgtH[2];     // 地面からの高さ（ドット）
extern s16 fgtHp[2];
extern u8 fgtLine[2];   // いるライン。0 = 手前、1 = 奥
extern s16 fgtDepth[2]; // 見た目の奥行き。0〜DEPTH
u8 fgtDance(u8 i);
// 無敵の種類（fgtInv）
#define INV_HIT 1       // 打撃
#define INV_SHOT 2      // 飛び道具
#define INV_ALL 3
#define INV_UPPER 4     // 低い攻撃と避け攻撃だけが当たる
#define INV_FOOT 8      // 足元の攻撃（高さ10まで）が当たらない
#define INV_DODGE 16    // 避け攻撃。足元だけが残る
u8 fgtInv(u8 o);
u8 fgtAtkBox(u8 i);
u8 fgtPole(u8 i);       // カジの棹が、ふだんより何ドット伸びているか
void fgtHurtBox(u8 o, u8 k);
u8 fgtLimb(u8 o); // 伸ばした足の、攻撃が当たる長さ（0はなし）
u8 fgtHalf(u8 o); // 体の中心から、攻撃が当たる端まで
u8 fgtNear(u8 i); // 立ち技が近距離用になる間合いか
u8 prjHalf(u8 i);
u8 prjTop(u8 i);
extern s16 boxFrom[2], boxTo[2], boxLow[2], boxHigh[2], hurtLow, hurtHigh;
extern u8 fgtChar[2], fgtLeft[2], fgtAct[2], fgtT[2], fgtPose[2], fgtAtk[2], fgtDead[2], fgtWin[2], fgtCombo[2], fgtScale[2];
extern const u8 chrDizzy[CHARS]; // 気絶するまでの点
extern u8 fgtDz[2], fgtDzOn[2], fgtDzT[2];  // たまった点、気絶が決まった印、残りの長さ
u8 cmdMashing(u8 i);      // 連打が続いているか
extern u8 cmdLong[2];     // 離したときの、後ろの溜めの長さ
extern u8 cmdHeld[2], cmdSunk[2]; // 後ろ、下に入れ続けている長さ（溜め）
extern u8 fgtStop;      // ヒットストップの残り
extern u8 fgtFront;     // 手前に描く方
extern u8 fgtSparkT, fgtSparkBlock;
extern s16 fgtSparkX, fgtSparkY;
extern u16 fgtIn[2];
extern u8 fgtDone[2];   // 今の技はもう当たった
extern u8 fgtAt[2], fgtHitOn[2], fgtHitOff[2];
extern s16 fgtStartHp;  // ラウンドの始めの体力。ふだんは MAXHP
// 飛び道具。1人1つ
extern u8 prjOn[2], prjLine[2], prjLeft[2], prjAtk[2];
u8 prjLow(u8 i);
extern u8 fgtKick[2];   // 両足落とし（強）の威力の段階。0 = 12秒、1 = 20秒、2 = 40秒
u8 cmdKicked(u8 i);
extern u16 cmdKick[2];
extern u8 cmdLift[2];
extern u8 fgtChg[2];    // 灯り玉を溜めている長さ
extern s16 prjH[2];     // 降り玉の高さ（1ドット = 16）
extern s16 prjX[2];     // 1ドット = 16
extern u16 fgtBuf[2]; extern u8 fgtOver, fgtBufT[2], fgtCmd[2]; // 覚えているボタンとコマンド
void fgtInit(void);
void fgtUpdate(void);

// ---- command.c ----
void cmdForget(u8 i);
void cmdRecord(u8 i);
u8 cmdFind(u8 i, u16 b);
u8 cmdLate(u8 i, u16 b);
u8 cmdRising(u8 i);
u8 cmdBack(u8 i);        // ← ← が入った
extern u16 cmdClock, cmdFrom[2];

// ---- cpu.c ----
extern u16 cpuSeed;
extern u8 cpuLevel;      // 強さ。0 弱い、1 ふつう、2 強い（勝ち抜き戦が進むほど上がる）
extern u8 optHard;       // 難易度。0 EASY、1 NORMAL、2 ARCADE、3 EXPERT。題名の OPTION で選ぶ
u16 optKeys(u8 who, u16 b);      // 人のボタンを、OPTION の割り当てに置き換える
#define HIT_ROWS 1        // OPTION の HIT DATA と HIT BOXES の行。0にすると外れる
extern u8 optData;       // 1 = 当たったときの数値を出す
void datReset(void);
void datStep(void);
extern u8 optBox;        // 1 = 対戦を、判定の箱を出して始める
extern u8 optPad[12];
extern u8 mainCheat;
void optSet(u8 *p, u8 old);      // ボタンの割り当てを、保存した値にする
// 得点とハイスコア（score.c）
extern u8 scoOn, scoNext, scoCont;
extern s16 scoHp;
extern u16 scoPend;
void scoLoad(void);
void scoStore(void);
extern u8 recOn, recNew, recDma, recFace, recK, recN, recWin[], recLose[], scrOrder[], scrFoes;
void recReset(void);
void recRound(void);
void recStart(void);
void recStop(void);
void recSend(void);
void recDraw(void);
void recUpdate(u16 t, u16 last);
void scoReset(void);
void scoFlush(void);
void scoHud(u8 hi);
void scoStep(void);
void scoBonus(u8 t);
void scoEnd(u8 next);
void scoGoName(void);
void scoUpName(u16 down, u16 t);
void scoGoRank(void);
void scoUpRank(u16 down, u16 t);
void optInit(void);
void scrBig(u8 r, const char *s);
void optGo(void);
void optUpdate(u16 down);
// ---- moves.c（技表）----
void movGo(void);
void movUpdate(u16 down);
void cpuInit(u16 seed);
u16 cpuThink(u8 i);     // i を動かすボタンの値

// ---- screen.c ----
enum { S_PRACTICE, S_TITLE, S_SELECT, S_FIGHT, S_OPEN, S_VS,
       S_MAP, S_QUOTE, S_CONT, S_PIC, // 勝ち抜き戦: 地図、勝ち台詞、コンティニュー、エンディングの一枚絵
       S_BONUS, S_DEMO, S_THANKS, S_OPTION, S_PLAY, S_NAME, S_RANK, S_MOVES };              // 隠しボスが出る合図の「BONUS STAGE」、一枚絵の後のCPU同士の対戦を流す画面、お礼
extern u8 scrState;
extern u8 scrFree;       // 0 = 勝ち抜き戦、1 = 相手を選んで1試合だけ
extern u8 scrCur;        // 題名の選択肢。0 ARCADE、1 FREE MATCH、2 OPTION、3 MOVE LIST
extern u8 scrPlays;      // プレイデモを流した回数
void vidMapBoss(u8 c);    // 地図に、ボスの建物を書き加える
extern u16 mchWait;
extern u8 scrDuel;       // 1 = FREE MATCH を、2つのコントローラーで戦う
extern u8 scrWatch;      // 1 = FREE MATCH を、CPU同士で戦わせて見る
extern u8 scrSecret;     // 隠しコマンドで、選択画面にヤマトが出ている
extern u8 scrStage;      // 勝ち抜き戦の何人目か（0から）
extern s16 scrMarkX, scrMarkY; // 地図の印
// ---- story.c ----
const char *stoQuote(u8 win, u8 lose);
const char *stoLast(u8 c); // 一枚絵の下の一言
void scrGo(u8 s);
void scrWon(void);
void scrUpdate(u16 down);

// ---- match.c ----
enum { M_INTRO, M_FIGHT, M_END, M_RESULT };
extern u8 mchLimit;     // 1本の秒数
extern u8 mchWinner;    // 0、1、2 = 引き分け
extern u8 mchState, mchRound, mchWins[2], mchTime, mchPause;
void mchInit(void);
void mchUpdate(u16 pressed);

// ---- hud.c ----  書き換えるマスだけを予約し、vidSync() が送る
extern u16 hudMap[1024];
void hudText(u8 c, u8 r, const char *s, u16 pal);
void hudGlyph(u8 c, u8 r, u8 ch, u16 pal);
extern u16 hudAddr[128], hudVal[128], hudIn, hudOut;
void hudInit(void);
void hudCell(u8 c, u8 r, u16 v);
void hudBar(u8 i, s16 hp);
void hudTime(u8 v);
void hudMarks(u8 show);
void vidTitleOn(void);   // 題名のロゴ。画面を消している間に呼ぶ
void vidTitleOff(void);
void hudStep(void);
void hudBig(char *s);   // 画面中央の大きな文字。"" で消す

// ---- video.c ----
extern u16 vidPose, vidDest, vidLine;   // vidsend.asm とのやり取り
extern u16 vidWorst;    // 転送が終わった走査線の最大。262以上なら間に合っていない
extern u16 vidBusy;     // 1フレームの処理が終わった走査線の最大（表示の始まりから数える）
extern u16 vidLate;     // 時間がなくて次のフレームに回した転送の回数
extern s16 vidCam;
extern u16 vidFrames;
// 背景の使い方（vidMode）。替えるのは画面を消している間だけ
enum { V_STAGE,         // ステージとキャラクター
       V_SCENE,         // ステージだけ。カメラは vidCam を直接動かす
       V_SELECT,        // BG1 に小さい顔と床
       V_MAP,           // BG1 に地図。印だけをスプライトで出す
       V_FACES };       // BG1 に左の大きい顔、BG2 に右の大きい顔。vidSlide だけ外側へずらす
extern u8 vidBoxHave;    // VRAMに箱のタイルが入っている
extern u8 vidBox;        // 1 = 判定の箱を表示する
extern u8 vidMode, vidDawn, vidDawnHave, vidShake, vidSkip;
extern s16 vidSlide[2], vidLogo;
extern const u8 vidFaceC[13], vidFaceR[13]; // 選択画面の顔の、左上の列と段
extern u8 vidHome;
void vidStage(void);    // 夕暮れの港の絵を読み直す（オープニング、題名、選択、エンディング）
void vidSelect(void);
void vidFace(u8 side, u8 c); // 大きい顔。先に vidFacesOff() を呼ぶ
void vidFacesOff(void);
void vidNight(void); // 夜の港を、さらに暗くする
void vidFaceLose(u8 side, u8 c); // 負けたときの顔
void vidMap(void);
void vidPicture(u8 n); // 一枚絵。n = 人、または CHARS で「BONUS STAGE」
void vidArena(u8 c);    // 対戦の場所の絵を読む。c = その人の場所
void vidSendPose(void);
void vidBlocks(void);
void vidSendCells(void);
void vidReadLine(void);
void vidTimed(void);
extern u16 vidEnd;
#define DRAW_END 210  // 前と同じ長さで描くと、これより遅く終わりそうなら、描くのを次のフレームに回す
#define DRAW_VOX 176  // 声の蓄えが少ない間
void vidInit(void);
void vidSync(void);
void vidDraw(void);
void vidMeasure(void);
// snd.c
extern const u8 sndPitch[], sndVol[], sndRank[], sndStart[];
void sndInit(u8 m);
u8 sndLoad(u8 m);
extern u16 sndKeys;
void sndPlay(u8 n);
void sndVoice(u8 c, u8 v);
#define VO_ATK 0 // 掛け声、超必殺技の名前、倒れるときの叫び
#define VO_SP 1
#define VO_KO 2
void sndMusic(u8 song);
void sndFade(void);
void sndPause(u8 on);
void sndUpdate(void);
void cpuBoth(void);
void cpuInitBoth(u16 seed);
extern u8 vidDim, sndMute, sndFaded;
#endif
