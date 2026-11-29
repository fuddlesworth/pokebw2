// The ROM names this file btlv_scu.c.
#include "types.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_string.h"
#include "battle/view/view_core.h"
#include "battle/view/view_timer.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "struct_decls.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"

// The work of btlv_scu.c, the message and command unit of the battle display, recovered from its accesses in
// BtlvScu_Create through BtlvScu_ClearMsgWin. BtlvScu_Create allocates it with
// GFL_HeapAllocate(heapId, 0x180, TRUE, <btlv_scu.c>, 351). Swan has no names for this file; the names are ours, from
// use.

// The states of a BtlvScuWinFade
enum {
    BTLV_SCU_WIN_FADE_SHOWN,
    BTLV_SCU_WIN_FADE_HIDING,
    BTLV_SCU_WIN_FADE_HIDDEN,
    BTLV_SCU_WIN_FADE_SHOWING,
    BTLV_SCU_WIN_FADE_SHOW_REQUESTED,
};

// A window faded in and out by the BG1 alpha blend, its coefficients in fx32 (BtlvScuWinFade_Init, 021d3718,
// 021d3748, 021d3798)
typedef struct BtlvScuWinFade {
    BmpWin *window; // 0x00
    fx32 ev1;       // 0x04 the coefficient of the window, 31 shown and 0 hidden
    fx32 ev2;       // 0x08 the coefficient of the background, 7 shown and 16 hidden
    fx32 ev1Step;   // 0x0C
    fx32 ev2Step;   // 0x10
    u8 state;       // 0x14 a BTLV_SCU_WIN_FADE_*
    u8 frames;      // 0x15 frames left of the fade, 6 at its start
} BtlvScuWinFade;   // size 0x18

// The HP gauge of a battle position (BtlvScuGauge_Init, 021d3950, 021d3974, 021d398c)
typedef struct BtlvScuGauge {
    BattleMon *mon;  // 0x00
    BtlvScu *scu;    // 0x04
    u8 pos;          // 0x08
    u8 viewPosition; // 0x09 BattlePosToViewPos of pos
    u8 shown;        // 0x0A set once BtlvEffect_AddGauge shows it, cleared with BtlvEffect_DelGauge
    u8 active;       // 0x0B the position exists in this battle style
} BtlvScuGauge;      // size 0x0C

// An ability pop-up, one for each side, on BG2 or BG3 (BtlvScu_InitAbilityWins, and 021d3bb4 through 021d3f4c)
typedef struct BtlvScuAbilityWin {
    BtlvScu *scu;      // 0x00
    GFLBitmap *bitmap; // 0x04 18x4 characters
    u16 ability;       // 0x08 GetBattleMonStat(mon, BATTLEMON_ABILITY)
    u8 side;           // 0x0A the index, 0 or 1, from BtlvScu_GetSide
    u8 bg;             // 0x0B 2, or 3 for side 1
    u8 monId;          // 0x0C 0x1F while none
    u8 seq;            // 0x0D
    void *chars;       // 0x10 the 0x900 bytes of BtlvScu.abilityChars for this side
    fx32 scrollX;      // 0x14
    fx32 scrollStep;   // 0x18
    u32 charOffset;    // 0x1C abilityCharOffset + side * 0x48
    u8 timer;          // 0x20
    u8 count;          // 0x21 the line drawn, then the blend level
    u8 shown : 1;      // 0x22 bit 0
    u8 flash : 1;      // 0x22 bit 1, the last argument of BtlvScuAbilityWin_StartShow: go on to the palette flash
} BtlvScuAbilityWin;   // size 0x24

struct BtlvScu {
    BmpWin *msgWin;                    // 0x000 BG1
    GFLBitmap *msgBitmap;              // 0x004
    BmpWin *statWin;                   // 0x008 the level-up stats window, BG3
    GFLBitmap *statBitmap;             // 0x00C
    u32 statFrameCharOffset;           // 0x010 the characters of file 0x1EB, the frame of statWin
    u32 abilityCharOffset;             // 0x014 the characters of file 0x1E3, the ability pop-ups
    PrintQueue *printQueue;            // 0x018
    PrintWindow printWindow;           // 0x01C PrintWindow_Init(.., msgWin) runs before msgWin exists: window is NULL
    Font *font;                        // 0x024
    Font *smallFont;                   // 0x028 the font of the ability pop-ups
    TCBExManager *tcbManager;          // 0x02C
    PrintStream *printStream;          // 0x030
    StrBuf *stringBuffer;              // 0x034 0x400 characters
    StrBuf *abilityStrbuf;             // 0x038 0x180 characters
    StrBuf *lineStrbuf;                // 0x03C 0x180 characters, a line of abilityStrbuf
    u8 taskCount;                      // 0x040 tasks of BtlvScu_StartChangeMon, 021d35e0, 021d363c, 021d3830
    u8 gaugeShowTaskCount;             // 0x041 tasks of BtlvScu_StartMemberIn
    u8 gaugeHideTaskCount;             // 0x042 tasks of BtlvScu_StartMemberOut
    u8 padding043[5];                  // 0x043 never accessed
    BtlvScuGauge gauges[6];            // 0x048 by battle position
    BtlvScuAbilityWin abilityWins[2];  // 0x090 by side
    void *abilityCharFile;             // 0x0D8 the file GFL_G2DIOReadBGNCGR reads, freed with GFL_HeapFree
    NNSG2dCharacterData *abilityChars; // 0x0DC
    BtlvSubProc subProc;               // 0x0E0
    u8 work[0x40];                     // 0x0F0 the work of the running procedure, one of the types below
    BtlvCore *core;                    // 0x130 only stored
    BtlMainModule *mainModule;         // 0x134
    BtlPokeCon *pokeCon;               // 0x138
    HeapID heapId;                     // 0x13C
    u8 printedAtOnce;                  // 0x13E set by BtlvScu_PrintMsgAtOnce: the window is neither cleared nor
                                       //       streamed
    u8 msgSeq;                         // 0x13F the state of BtlvScu_WaitMsg, BTLV_SCU_MSG_SEQ_DONE when done
    u8 clientId;                       // 0x140 only stored
    u8 msgFinished;                    // 0x141 set when the stream reports PRINT_STREAM_DONE, read and cleared by
                                       //       BtlvScu_IsMsgFinished
    u32 streamState;                   // 0x144 PrintStream_GetState
    u16 waitTimer;                     // 0x148
    u16 pageWait;                      // 0x14A the wait after a paused page
    u16 endWait;                       // 0x14C the wait after the last page
    u8 unk14E;                         // 0x14E only cleared, in BtlvScu_Create
    u8 encountStep;                    // 0x14F the step through the tables of the encounter procedures
    u8 recPlay;               // 0x150 the argument of BtlvScu_StartEncount, a recorded battle: skip the encounter
    BtlvScuWinFade msgFade;   // 0x154
    BattleMon *levelUpMon;    // 0x16C
    BattleMonLevelUp levelUp; // 0x170 the gains, then the new stats, which BattleMon_GetSrcStats writes over
}; // size 0x180

// The works of the procedures, which cast scu->work

// One mon: BtlvScu_EncountWildSingle (wild single), 021d15f8 (trainer single), 021d215c, 021d26c4
typedef struct BtlvScuSingleWork {
    BattleMon *mon;  // 0x00
    u8 pos;          // 0x04 ViewPosToBattlePos of viewPosition
    u8 viewPosition; // 0x05
    u8 monId;        // 0x06
    u8 clientId;     // 0x07 of the trainer, or of the player
    u8 opponentId;   // 0x08 GetOpponentClientID(mainModule, playerClientId, 0), the trainer of the message
} BtlvScuSingleWork; // size 0x0C

// Two wild mons: BtlvScu_EncountWildDouble, 021d1d64. The arrays are in another order than in BtlvScuDoubleWork
typedef struct BtlvScuWildDoubleWork {
    BattleMon *mons[2];  // 0x00
    u8 monIds[2];        // 0x08
    u8 pos[2];           // 0x0A
    u8 viewPosition[2];  // 0x0C
    u8 padding0E;        // 0x0E never accessed
    u8 clientId;         // 0x0F
} BtlvScuWildDoubleWork; // size 0x10

// Two mons sent out together: BtlvScu_StepEnemySendOutDoubleOneTrainer, 021d23d4, 021d2820, 021d29bc
typedef struct BtlvScuDoubleWork {
    BattleMon *mons[2]; // 0x00
    u8 pos[2];          // 0x08
    u8 viewPosition[2]; // 0x0A
    u8 monIds[2];       // 0x0C
    u8 count;           // 0x0E of the mons not fainted
    u8 clientId;        // 0x0F
} BtlvScuDoubleWork;    // size 0x10

// Three: BtlvScu_StepEnemySendOutTriple, 021d2b88
typedef struct BtlvScuTripleWork {
    BattleMon *mons[3]; // 0x00
    u8 pos[3];          // 0x0C
    u8 viewPosition[3]; // 0x0F
    u8 monIds[3];       // 0x12
    u8 count;           // 0x15
    u8 clientId;        // 0x16
} BtlvScuTripleWork;    // size 0x18

// The sprites of the opposing trainers: BtlvScu_StepTwoTrainersAppear uses both, BtlvScu_StepOneTrainerAppear only
// viewPosition[1]
typedef struct BtlvScuTrainerWork {
    u8 viewPosition[2];
} BtlvScuTrainerWork;

// The works of the TCBEx tasks, as GFL_TCBExMgrAddTask sizes them

// BtlvScu_StartMemberOut and its task BtlvScu_MemberOutTask: an effect, then the gauge hidden
typedef struct BtlvScuGaugeHideTask {
    BtlvScuGauge *gauge; // 0x00
    u16 seq;             // 0x04
    u16 pos;             // 0x06
    u16 effect;          // 0x08 0x26C if BtlvScu_StartMemberOut got 0
    u8 *count;           // 0x0C &scu->gaugeHideTaskCount
} BtlvScuGaugeHideTask;  // size 0x10

// BtlvScu_StartMemberIn and BtlvScu_MemberInTask: the gauge shown once the effect ends
typedef struct BtlvScuGaugeShowTask {
    BtlvScuGauge *gauge; // 0x00
    u16 seq;             // 0x04
    u8 *count;           // 0x08 &scu->gaugeShowTaskCount
} BtlvScuGaugeShowTask;  // size 0x0C

// BtlvScu_StartChangeMon and BtlvScu_ChangeMonTask
typedef struct BtlvScuMonTask {
    BtlvScu *scu;     // 0x00
    u8 pos;           // 0x04
    u32 viewPosition; // 0x08
    s32 seq;          // 0x0C
    u32 immediate;    // 0x10 BtlvEffect_ChangeSprite at once rather than BtlvEffect_StartChangeSprite if set
    u8 *count;        // 0x14 &scu->taskCount
} BtlvScuMonTask;     // size 0x18

// BtlvScu_StartTransform, BtlvScu_StartChangeForm and their task BtlvScu_ChangeSpriteTask
typedef struct BtlvScuPkmTask {
    BtlvScu *scu;     // 0x00
    u32 viewPosition; // 0x04 the view position whose sprite changes
    PartyPkm *pkm;    // 0x08
    s32 seq;          // 0x0C
    u8 padding10;     // 0x10 never accessed
    u8 immediate;     // 0x11 BtlvEffect_ChangeSprite at once rather than BtlvEffect_StartChangeSprite if set
    u8 *count;        // 0x14 &scu->taskCount
} BtlvScuPkmTask;     // size 0x18

// BtlvScu_StartMsgWinHide and BtlvScu_MsgWinHideTask: msgFade hides the message window, which is then cleared
typedef struct BtlvScuMsgHideTask {
    BtlvScu *scu;     // 0x00
    s32 seq;          // 0x04
    u8 *count;        // 0x08 &scu->taskCount
} BtlvScuMsgHideTask; // size 0x0C

// A step of an encounter sequence, run until it returns TRUE
typedef BOOL (*BtlvScuEncountStep)(BtlvScu *scu, s32 *seq);

// The index of an ability pop-up, by the side of the battle position, from BtlvScu_GetSide. It returns an enum,
// as two returns kept in this order show
typedef enum BtlvScuSide {
    BTLV_SCU_SIDE_PLAYER,
    BTLV_SCU_SIDE_ENEMY,
} BtlvScuSide;

static u16 BtlvScu_LoadArcCharsDynamic(BtlvScu *scu, u32 arcId, u32 fileId, u32 bg);
static BOOL BtlvScu_CheckFadeDone(BtlvScu *scu);
static void BtlvScu_EncountFadeIn(s32 wait);
static BOOL BtlvScu_EncountRecPlay(BtlvScu *scu, s32 *seq, const u8 *viewPosition, u16 count);
static BOOL BtlvScu_EncountRecPlaySingle(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_EncountRecPlayDouble(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_EncountRecPlayTriple(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_EncountWildSingle(s32 *seq, void *arg);
static u16 BtlvScu_GetWildEncountMsg(BtlvScu *scu);
static BOOL BtlvScu_EncountTrainerSingle(s32 *seq, void *arg);
static BOOL BtlvScu_EncountCommSingle(s32 *seq, void *arg);
static BOOL BtlvScu_EncountWildDouble(s32 *seq, void *arg);
static BOOL BtlvScu_EncountWildDoubleMulti(s32 *seq, void *arg);
static BOOL BtlvScu_EncountTrainerDouble(s32 *seq, void *arg);
static BOOL BtlvScu_EncountTrainerDoubleMulti(s32 *seq, void *arg);
static BOOL BtlvScu_EncountCommDouble(s32 *seq, void *arg);
static BOOL BtlvScu_EncountCommDoubleMulti(s32 *seq, void *arg);
static BOOL BtlvScu_EncountTriple(s32 *seq, void *arg);
static BOOL BtlvScu_EncountCommTriple(s32 *seq, void *arg);
static BOOL BtlvScu_StepWildDoubleAppear(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_StepTrainerAppear(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_StepTrainersAppear(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_StepOneTrainerAppear(BtlvScu *scu, s32 *seq, u8 clientId);
static BOOL BtlvScu_StepTwoTrainersAppear(BtlvScu *scu, s32 *seq, u8 clientId1, u8 clientId2);
static BOOL BtlvScu_StepEnemySendOutSingle(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_StepEnemySendOutDouble(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_StepEnemySendOutDoubleOneTrainer(BtlvScu *scu, s32 *seq, u8 clientId);
static BOOL BtlvScu_StepEnemySendOutDoubleTwoTrainers(BtlvScu *scu, s32 *seq, u8 clientId1, u8 clientId2);
static BOOL BtlvScu_StepEnemySendOutTriple(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_StepPlayerSendOutSingle(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_StepPlayerSendOutDouble(BtlvScu *scu, s32 *seq);
static BOOL BtlvScu_StepPlayerSendOutDoubleAlone(BtlvScu *scu, s32 *seq, u8 clientId);
static BOOL BtlvScu_StepPlayerSendOutDoubleWithPartner(BtlvScu *scu, s32 *seq, u8 clientId, u8 partnerId);
static BOOL BtlvScu_StepPlayerSendOutTriple(BtlvScu *scu, s32 *seq);
static u16 BtlvScu_GetSendOutMsg(BtlvScu *scu, u8 count);
static BOOL BtlvScu_MoveEffectProc(s32 *seq, void *arg);
static void BtlvScu_MemberOutTask(TCBEx *task, void *data);
static void BtlvScu_MemberInTask(TCBEx *task, void *data);
static void BtlvScu_ChangeMonTask(TCBEx *task, void *data);
static void BtlvScu_ChangeSpriteTask(TCBEx *task, void *data);
static void BtlvScuWinFade_Init(BtlvScuWinFade *fade, BmpWin *window);
static void BtlvScuWinFade_StartHide(BtlvScuWinFade *fade);
static void BtlvScuWinFade_StartShow(BtlvScuWinFade *fade, BOOL keepWindow, u32 color);
static BOOL BtlvScuWinFade_Update(BtlvScuWinFade *fade);
static void BtlvScu_MsgWinHideTask(TCBEx *task, void *data);
static void BtlvScu_InitGauges(BtlvScu *scu);
static void BtlvScu_QuitGauges(BtlvScu *scu);
static void BtlvScuGauge_Init(BtlvScuGauge *gauge, BtlvScu *scu, u8 pos);
static void BtlvScuGauge_Quit(BtlvScuGauge *gauge);
static void BtlvScuGauge_Hide(BtlvScuGauge *gauge);
static void BtlvScuGauge_Show(BtlvScuGauge *gauge);
static BtlvScuSide BtlvScu_GetSide(BtlMainModule *mainModule, u8 pos);
static void BtlvScu_InitAbilityWins(BtlvScu *scu, u32 charOffset);
static void BtlvScu_FreeAbilityWins(BtlvScu *scu);
static void BtlvScuAbilityWin_StartShow(BtlvScuAbilityWin *win, u8 pos, BOOL flash);
static BOOL BtlvScuAbilityWin_RunShow(BtlvScuAbilityWin *win);
static void BtlvScuAbilityWin_DrawText(BtlvScuAbilityWin *win);
static void BtlvScuAbilityWin_Hide(BtlvScuAbilityWin *win);
static BOOL BtlvScuAbilityWin_WaitHide(BtlvScuAbilityWin *win);
static void BtlvScuAbilityWin_StartChange(BtlvScuAbilityWin *win, u8 pos);
static BOOL BtlvScuAbilityWin_RunChange(BtlvScuAbilityWin *win);
static void BtlvScu_SetupBallGauge(BtlvScu *scu, BtlvBGaugeParam *status, u8 clientId1, u8 clientId2, s32 side);
static BOOL BtlvScu_LevelUpWinOpenProc(s32 *seq, void *arg);
static BOOL BtlvScu_LevelUpWinStatsProc(s32 *seq, void *arg);
static BOOL BtlvScu_LevelUpWinCloseProc(s32 *seq, void *arg);
static u16 BtlvScu_GetClearColor(BtlvScu *scu, u16 color);
static void BtlvScu_ClearMsgWin(BtlvScu *scu);

// The view positions whose mons a recorded battle shows at once, by style
static const u8 sSingleViewPos[] = { 1, 0 };
static const u8 sDoubleViewPos[] = { 2, 3, 4, 5 };
static const u8 sTripleViewPos[] = { 2, 3, 4, 5, 6, 7 };

// The steps of the encounter sequences, by BtlvScu_StartEncount's choice. The two-dimensional ones go by step, then by
// the player's client ID. The 12-byte tables are declared in an order that MWCC's size sort lays out as the game
// does
static const BtlvScuEncountStep sDoubleWildMultiSteps[] = { BtlvScu_StepWildDoubleAppear,
                                                            BtlvScu_StepPlayerSendOutDouble };
static const BtlvScuEncountStep sDoubleTrainerMultiSteps[] = { BtlvScu_StepTrainersAppear,
                                                               BtlvScu_StepEnemySendOutDouble,
                                                               BtlvScu_StepPlayerSendOutDouble };
static const BtlvScuEncountStep sTripleSteps[] = { BtlvScu_StepTrainerAppear, BtlvScu_StepEnemySendOutTriple,
                                                   BtlvScu_StepPlayerSendOutTriple };
static const BtlvScuEncountStep sDoubleTrainerSteps[] = { BtlvScu_StepTrainerAppear, BtlvScu_StepEnemySendOutDouble,
                                                          BtlvScu_StepPlayerSendOutDouble };
static const BtlvScuEncountStep sDoubleCommMultiSteps[] = { BtlvScu_StepTrainersAppear, BtlvScu_StepEnemySendOutDouble,
                                                            BtlvScu_StepPlayerSendOutDouble };
// clang-format off
static const BtlvScuEncountStep sTripleCommSteps[][2] = {
    {BtlvScu_StepTrainerAppear, BtlvScu_StepTrainerAppear},
    {BtlvScu_StepEnemySendOutTriple, BtlvScu_StepPlayerSendOutTriple},
    {BtlvScu_StepPlayerSendOutTriple, BtlvScu_StepEnemySendOutTriple},
};

// clang-format on
// clang-format off
static const BtlvScuEncountStep sSingleCommSteps[][2] = {
    {BtlvScu_StepTrainerAppear, BtlvScu_StepTrainerAppear},
    {BtlvScu_StepEnemySendOutSingle, BtlvScu_StepPlayerSendOutSingle},
    {BtlvScu_StepPlayerSendOutSingle, BtlvScu_StepEnemySendOutSingle},
};

// clang-format on
// clang-format off
static const BtlvScuEncountStep sDoubleCommSteps[][2] = {
    {BtlvScu_StepTrainerAppear, BtlvScu_StepTrainerAppear},
    {BtlvScu_StepEnemySendOutDouble, BtlvScu_StepPlayerSendOutDouble},
    {BtlvScu_StepPlayerSendOutDouble, BtlvScu_StepEnemySendOutDouble},
};

// clang-format on

// The BG setups, declared in the only order found that lays them out as the game does: BG1, BG2, BG3
// BG1, the message window
static const BGSetup sMsgBGSetup = { 0, 0, 0x800, 0, 1, 0, 9, 4, 0x8000, 0, 0, 0, 0 };
// BG2, the ability pop-up of side 0
static const BGSetup sAbilityBG2Setup = { 0x90, 0, 0x1000, 0, 3, 0, 10, 2, 0x8000, 0, 0, 0, 0 };
// BG3, the ability pop-up of side 1 and the level-up stats
static const BGSetup sAbilityBG3Setup = { -0x90, 0, 0x2000, 0, 4, 0, 12, 2, 0x8000, 0, 0, 0, 0 };

static inline void BtlvScu_SetSubProc(BtlvScu *scu, BtlvSubProcFn main) {
    scu->subProc.init = NULL;
    scu->subProc.main = main;
    scu->subProc.arg = scu;
    scu->subProc.seq = 0;
}

static inline BOOL BtlvScu_RunSubProc(BtlvScu *scu) {
    if (scu->subProc.init != NULL) {
        if (scu->subProc.init(&scu->subProc.seq, scu->subProc.arg)) {
            scu->subProc.init = NULL;
            scu->subProc.seq = 0;
        }
        return FALSE;
    }
    if (scu->subProc.main != NULL) {
        if (scu->subProc.main(&scu->subProc.seq, scu->subProc.arg)) {
            scu->subProc.main = NULL;
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

BtlvScu *BtlvScu_Create(BtlvCore *core, BtlMainModule *mainModule, BtlPokeCon *pokeCon, TCBExManager *tcbManager,
                        Font *font, Font *smallFont, u8 clientId, HeapID heapId) {
    BtlvScu *scu = GFL_HeapAllocate(heapId, sizeof(BtlvScu), TRUE, "btlv_scu.c", 351);

    scu->core = core;
    scu->mainModule = mainModule;
    scu->pokeCon = pokeCon;
    scu->heapId = heapId;
    scu->clientId = clientId;
    scu->font = font;
    scu->smallFont = smallFont;
    scu->recPlay = FALSE;
    scu->printStream = NULL;
    scu->tcbManager = tcbManager;
    scu->stringBuffer = GFL_StrBufCreate(0x400, heapId);
    scu->abilityStrbuf = GFL_StrBufCreate(0x180, heapId);
    scu->lineStrbuf = GFL_StrBufCreate(0x180, heapId);
    scu->unk14E = 0;
    scu->abilityCharFile = NULL;
    scu->printQueue = PrintQueue_CreateDefault(scu->heapId);
    PrintWindow_Init(&scu->printWindow, scu->msgWin);
    return scu;
}

void BtlvScu_Setup(BtlvScu *scu) {
    u32 frameChar;
    u16 black;

    GFL_BGSysCreateBG(1, &sMsgBGSetup, BGMODE_TEXT);
    GFL_BGSysCreateBG(2, &sAbilityBG2Setup, BGMODE_TEXT);
    GFL_BGSysCreateBG(3, &sAbilityBG3Setup, BGMODE_TEXT);
    PaletteFade_LoadNCLREx(BtlvEffect_GetPaletteFade(), 11, 0x165, scu->heapId, 0, 0x20, 0, 0);
    PaletteFade_LoadNCLREx(BtlvEffect_GetPaletteFade(), 11, 0x1e4, scu->heapId, 0, 0x60, 0x10, 0x10);
    black = 0;
    PaletteFade_LoadData(BtlvEffect_GetPaletteFade(), &black, 0, 0, sizeof(black));
    GFL_BGSysFillScrArea(1, 0, 0, 0, 32, 32, 0x11);
    GFL_BGSysFillChar(1, 0, 1, 0);
    frameChar = BtlvScu_LoadArcCharsDynamic(scu, 11, 0x164, 1);
    scu->abilityCharOffset = BtlvScu_LoadArcCharsDynamic(scu, 11, 0x1e3, 3);
    loadBGScrToVramByNarcNoReserveNegAlign(ARCID_BTLV, 0x1e5, 2, 0, 0, FALSE, scu->heapId);
    loadBGScrToVramByNarcNoReserveNegAlign(ARCID_BTLV, 0x1e6, 3, 0, 0, FALSE, scu->heapId);
    scu->msgWin = BmpWin_CreateDynamic(1, 1, 19, 30, 4, 0, 0);
    scu->msgBitmap = BmpWin_GetBitmap(scu->msgWin);
    BmpWin_FlushMap(scu->msgWin);
    if (GetStudioMode(scu->mainModule) != BTL_STUDIO_MODE_PLAYBACK) {
        BmpWin_MakeFrameScreen(scu->msgWin, frameChar, 0);
    }
    GFL_BitmapFill(scu->msgBitmap, BtlvScu_GetClearColor(scu, 12));
    BmpWin_FlushChar(scu->msgWin);
    scu->statFrameCharOffset = BtlvScu_LoadArcCharsDynamic(scu, 11, 0x1eb, 3);
    scu->statWin = BmpWin_CreateDynamic(3, 21, 37, 10, 12, 3, 0);
    scu->statBitmap = BmpWin_GetBitmap(scu->statWin);
    BtlvScuWinFade_Init(&scu->msgFade, scu->msgWin);
    BtlvScu_InitGauges(scu);
    BtlvScu_InitAbilityWins(scu, scu->abilityCharOffset);
    GFL_BGSysLoadScr(1);
    GFL_BGSysLoadScr(2);
    GFL_BGSysLoadScr(3);
    GFL_BGSysSetBGEnabled(0, TRUE);
    GFL_BGSysSetBGEnabled(1, TRUE);
    GFL_BGSysSetBGEnabled(2, TRUE);
    GFL_BGSysSetBGEnabled(3, TRUE);
    if (GetStudioMode(scu->mainModule) != BTL_STUDIO_MODE_PLAYBACK) {
        GFL_BGSysSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
    } else {
        G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                                  GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                              TRUE);
        G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG1, FALSE);
        GX_SetVisibleWnd(GX_WNDMASK_W0);
        G2_SetWnd0Position(0, 8, 255, 158);
        GFL_BGSysMoveBG(1, BG_MOVE_SET_Y, -8);
        GFL_BGSysSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    }
}

static u16 BtlvScu_LoadArcCharsDynamic(BtlvScu *scu, u32 arcId, u32 fileId, u32 bg) {
    ArcTool *arc = GFL_ArcSysCreateFileHandle(arcId, HEAPID_TAIL(scu->heapId));
    u32 offset = GFL_BGSysLoadArcNCGRDynamic(arc, fileId, bg, 0, FALSE, HEAPID_TAIL(scu->heapId));

    GFL_ArcToolFree(arc);
    return offset;
}

void BtlvScu_Delete(BtlvScu *scu) {
    BtlvScu_FreeAbilityWins(scu);
    BtlvScu_QuitGauges(scu);
    if (scu->statWin != NULL) {
        BmpWin_Free(scu->statWin);
        scu->statWin = NULL;
    }
    if (scu->msgWin != NULL) {
        BmpWin_Free(scu->msgWin);
        scu->msgWin = NULL;
    }
    GFL_BGSysReleaseBG(1);
    GFL_BGSysReleaseBG(2);
    GFL_BGSysReleaseBG(3);
    if (scu->printQueue != NULL) {
        PrintQueue_Free(scu->printQueue);
        scu->printQueue = NULL;
    }
    if (scu->lineStrbuf != NULL) {
        GFL_StrBufFree(scu->lineStrbuf);
        scu->lineStrbuf = NULL;
    }
    if (scu->abilityStrbuf != NULL) {
        GFL_StrBufFree(scu->abilityStrbuf);
        scu->abilityStrbuf = NULL;
    }
    GFL_StrBufFree(scu->stringBuffer);
    GFL_HeapFree(scu);
}

void BtlvScu_RestoreBG3(const BtlvScu *scu) {
    ArcTool *arc = GFL_ArcSysCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(scu->heapId));

    GFL_BGSysLoadArcNCGRStatic(arc, 0x1e3, 3, scu->abilityCharOffset, 0, FALSE, scu->heapId);
    GFL_BGSysLoadArcNCGRStatic(arc, 0x1eb, 3, scu->statFrameCharOffset, 0, FALSE, scu->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSysClearScr(3);
    loadBGScrToVramByNarcNoReserveNegAlign(ARCID_BTLV, 0x1e6, 3, 0, 0, FALSE, scu->heapId);
}

static BOOL BtlvScu_CheckFadeDone(BtlvScu *scu) {
    if (!GFL_FadeIsRunning()) {
        return TRUE;
    }
    return FALSE;
}

void BtlvScu_StartEncount(BtlvScu *scu, BOOL recPlay) {
    u32 type = BtlSetup_GetBattleType(scu->mainModule);

    scu->encountStep = 0;
    scu->recPlay = recPlay;
    switch (BtlSetup_GetBattleStyle(scu->mainModule)) {
    case BTL_STYLE_SINGLE:
        switch (type) {
        case BTL_TYPE_WILD:
        case BTL_TYPE_CAPTURE_DEMO:
        default:
            BtlvScu_SetSubProc(scu, BtlvScu_EncountWildSingle);
            break;
        case BTL_TYPE_TRAINER:
        case BTL_TYPE_FACILITY:
            BtlvScu_SetSubProc(scu, BtlvScu_EncountTrainerSingle);
            break;
        case BTL_TYPE_COMM:
            BtlvScu_SetSubProc(scu, BtlvScu_EncountCommSingle);
            break;
        }
        break;
    case BTL_STYLE_DOUBLE:
        switch (type) {
        case BTL_TYPE_WILD:
            if (!IsMultiMode(scu->mainModule)) {
                BtlvScu_SetSubProc(scu, BtlvScu_EncountWildDouble);
            } else {
                BtlvScu_SetSubProc(scu, BtlvScu_EncountWildDoubleMulti);
            }
            break;
        case BTL_TYPE_COMM:
            if (!IsMultiMode(scu->mainModule)) {
                BtlvScu_SetSubProc(scu, BtlvScu_EncountCommDouble);
            } else {
                BtlvScu_SetSubProc(scu, BtlvScu_EncountCommDoubleMulti);
            }
            break;
        case BTL_TYPE_TRAINER:
        case BTL_TYPE_FACILITY:
            if (!IsMultiMode(scu->mainModule)) {
                BtlvScu_SetSubProc(scu, BtlvScu_EncountTrainerDouble);
            } else {
                BtlvScu_SetSubProc(scu, BtlvScu_EncountTrainerDoubleMulti);
            }
            break;
        }
        break;
    case BTL_STYLE_TRIPLE:
        if (type != BTL_TYPE_COMM) {
            BtlvScu_SetSubProc(scu, BtlvScu_EncountTriple);
        } else {
            BtlvScu_SetSubProc(scu, BtlvScu_EncountCommTriple);
        }
        break;
    case BTL_STYLE_ROTATION:
        if (type != BTL_TYPE_COMM) {
            BtlvScu_SetSubProc(scu, BtlvScu_EncountTriple);
        } else {
            BtlvScu_SetSubProc(scu, BtlvScu_EncountCommTriple);
        }
        break;
    }
}

BOOL BtlvScu_WaitEncount(BtlvScu *scu) {
    return BtlvScu_RunSubProc(scu);
}

static void BtlvScu_EncountFadeIn(s32 wait) {
    if (GX_GetMasterBrightness() <= 0) {
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, wait);
    } else {
        GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 16, 0, wait);
    }
}

// The steps of a recorded battle's encounter: show every mon and its gauge at once, then end. Every caller is a
// chapter-skip playback, so the sequence ends at this step; the fade and wait after it are retained dead code.
enum {
    BTLV_SCU_REC_PLAY_SEQ_SHOW_MONS,
    BTLV_SCU_REC_PLAY_SEQ_FADE_IN_OR_DONE,
    BTLV_SCU_REC_PLAY_SEQ_WAIT_EFFECT,
};

// A recorded battle shows the mons and their gauges at once
static BOOL BtlvScu_EncountRecPlay(BtlvScu *scu, s32 *seq, const u8 *viewPosition, u16 count) {
    u8 view;
    u8 pos;
    u32 i;

    switch (*seq) {
    case BTLV_SCU_REC_PLAY_SEQ_SHOW_MONS:
        for (i = 0; i < count; i++) {
            view = viewPosition[i];
            pos = ViewPosToBattlePos(scu->mainModule, view);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(PokeCon_GetPosMonInner(scu->pokeCon, pos)), view);
            BtlvScuGauge_Show(&scu->gauges[pos]);
        }
        (*seq)++;
        break;
    case BTLV_SCU_REC_PLAY_SEQ_FADE_IN_OR_DONE:
        if (scu->recPlay) {
            return TRUE;
        }
        BtlvScu_EncountFadeIn(-3);
        (*seq)++;
        break;
    case BTLV_SCU_REC_PLAY_SEQ_WAIT_EFFECT:
        if (!BtlvEffect_IsBusy()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BtlvScu_EncountRecPlaySingle(BtlvScu *scu, s32 *seq) {
    return BtlvScu_EncountRecPlay(scu, seq, sSingleViewPos, NELEMS(sSingleViewPos));
}

static BOOL BtlvScu_EncountRecPlayDouble(BtlvScu *scu, s32 *seq) {
    return BtlvScu_EncountRecPlay(scu, seq, sDoubleViewPos, NELEMS(sDoubleViewPos));
}

static BOOL BtlvScu_EncountRecPlayTriple(BtlvScu *scu, s32 *seq) {
    return BtlvScu_EncountRecPlay(scu, seq, sTripleViewPos, NELEMS(sTripleViewPos));
}

// The steps of a wild single encounter: hide the message window and show the wild mon, its message and effect, then
// the player's send-out and the gauge
enum {
    BTLV_SCU_WILD_SINGLE_SEQ_HIDE_MSG_WIN,
    BTLV_SCU_WILD_SINGLE_SEQ_SHOW_ENEMY,
    BTLV_SCU_WILD_SINGLE_SEQ_ENEMY_APPEAR,
    BTLV_SCU_WILD_SINGLE_SEQ_ENEMY_MSG,
    BTLV_SCU_WILD_SINGLE_SEQ_WAIT_ENEMY_MSG,
    BTLV_SCU_WILD_SINGLE_SEQ_PLAYER_EFFECT,
    BTLV_SCU_WILD_SINGLE_SEQ_PLAYER_SEND_OUT,
    BTLV_SCU_WILD_SINGLE_SEQ_WAIT_PLAYER_MSG,
    BTLV_SCU_WILD_SINGLE_SEQ_WAIT_MSG_WIN_HIDE,
    BTLV_SCU_WILD_SINGLE_SEQ_SHOW_GAUGE,
};

// A wild single battle
static BOOL BtlvScu_EncountWildSingle(s32 *seq, void *arg) {
    BtlvScu *scu = arg;
    BtlvScuSingleWork *work = (BtlvScuSingleWork *)scu->work;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlaySingle(scu, seq);
    }
    switch (*seq) {
    case BTLV_SCU_WILD_SINGLE_SEQ_HIDE_MSG_WIN:
        work->viewPosition = 1;
        work->pos = ViewPosToBattlePos(scu->mainModule, work->viewPosition);
        work->mon = PokeCon_GetPosMonInner(scu->pokeCon, work->pos);
        work->monId = GetMonID(work->mon);
        BtlvScuWinFade_StartHide(&scu->msgFade);
        (*seq)++;
        break;
    case BTLV_SCU_WILD_SINGLE_SEQ_SHOW_ENEMY:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_SINGLE_SEQ_ENEMY_APPEAR:
        BtlvEffect_StartPos(work->viewPosition, 0x231);
        BtlvScu_EncountFadeIn(2);
        (*seq)++;
        break;
    case BTLV_SCU_WILD_SINGLE_SEQ_ENEMY_MSG:
        if (!BtlvEffect_IsBusy()) {
            BtlString_FormatStdMsg(scu->stringBuffer, BtlvScu_GetWildEncountMsg(scu), 1, work->monId);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_SINGLE_SEQ_WAIT_ENEMY_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvScuGauge_Show(&scu->gauges[work->pos]);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_SINGLE_SEQ_PLAYER_EFFECT:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            BtlvEffect_Start(BtlSetup_GetBattleType(scu->mainModule) == BTL_TYPE_CAPTURE_DEMO ? 0x23c : 0x232);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_SINGLE_SEQ_PLAYER_SEND_OUT:
        if (!BtlvEffect_IsBusy()) {
            work->viewPosition = 0;
            work->pos = ViewPosToBattlePos(scu->mainModule, work->viewPosition);
            work->mon = PokeCon_GetPosMonInner(scu->pokeCon, work->pos);
            work->monId = GetMonID(work->mon);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
            BtlvEffect_Start(0x234);
            BtlString_FormatStdMsg(scu->stringBuffer, 11, 1, work->monId);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_SINGLE_SEQ_WAIT_PLAYER_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_SINGLE_SEQ_WAIT_MSG_WIN_HIDE:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_SINGLE_SEQ_SHOW_GAUGE:
        if (!BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos]);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The message that a wild mon appeared, by the battle's type
static u16 BtlvScu_GetWildEncountMsg(BtlvScu *scu) {
    if (BtlSetup_IsBattleType(scu->mainModule, BTL_SETUP_FLAG_LEGENDARY)) {
        return 6;
    }
    if (BtlSetup_IsBattleType(scu->mainModule, BTL_SETUP_FLAG_ROAMING)) {
        return 3;
    }
    if (BtlSetup_IsBattleType(scu->mainModule, BTL_SETUP_FLAG_N_POKEMON)) {
        return 200;
    }
    if (BtlSetup_IsBattleType(scu->mainModule, BTL_SETUP_FLAG_80)) {
        return 4;
    }
    if (BtlSetup_IsBattleType(scu->mainModule, BTL_SETUP_FLAG_DREAM)) {
        return 5;
    }
    return 1;
}

// The steps of a trainer single encounter: the trainer, the enemy's ball gauge and mon, then the player's ball gauge
// and mon, and the gauge
enum {
    BTLV_SCU_TRAINER_SINGLE_SEQ_SETUP_TRAINER,
    BTLV_SCU_TRAINER_SINGLE_SEQ_TRAINER_APPEAR,
    BTLV_SCU_TRAINER_SINGLE_SEQ_TRAINER_MSG,
    BTLV_SCU_TRAINER_SINGLE_SEQ_WAIT_TRAINER_MSG,
    BTLV_SCU_TRAINER_SINGLE_SEQ_SEND_OUT_MSG,
    BTLV_SCU_TRAINER_SINGLE_SEQ_SHOW_ENEMY,
    BTLV_SCU_TRAINER_SINGLE_SEQ_PLAYER_BALL_GAUGE,
    BTLV_SCU_TRAINER_SINGLE_SEQ_PLAYER_EFFECT,
    BTLV_SCU_TRAINER_SINGLE_SEQ_PLAYER_SEND_OUT,
    BTLV_SCU_TRAINER_SINGLE_SEQ_WAIT_PLAYER_MSG,
    BTLV_SCU_TRAINER_SINGLE_SEQ_CLEAR_MSG_WIN,
    BTLV_SCU_TRAINER_SINGLE_SEQ_SHOW_GAUGE,
};

// A trainer single battle
static BOOL BtlvScu_EncountTrainerSingle(s32 *seq, void *arg) {
    BtlvScu *scu = arg;
    BtlvScuSingleWork *work = (BtlvScuSingleWork *)scu->work;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlaySingle(scu, seq);
    }
    switch (*seq) {
    case BTLV_SCU_TRAINER_SINGLE_SEQ_SETUP_TRAINER: {
        u8 pos = ViewPosToBattlePos(scu->mainModule, 1);
        u8 clientId = GetClientIDFromPos(scu->mainModule, pos);

        BtlvEffect_SetTrainer(GetClientTrainerClass(scu->mainModule, clientId), 9, 0, 0, 0);
        BtlvEffect_SetPokeAnimeSpeed(9, 0);
        work->viewPosition = 1;
        work->clientId = clientId;
        work->pos = pos;
        work->mon = PokeCon_GetPosMonInner(scu->pokeCon, work->pos);
        work->monId = GetMonID(work->mon);
        BtlvScuWinFade_StartHide(&scu->msgFade);
        (*seq)++;
        break;
    }
    case BTLV_SCU_TRAINER_SINGLE_SEQ_TRAINER_APPEAR:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            BtlvEffect_StartPos(work->viewPosition, 0x237);
            BtlvScu_EncountFadeIn(2);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_SINGLE_SEQ_TRAINER_MSG:
        if (!BtlvEffect_IsBusy()) {
            BtlvBGaugeParam balls;

            BtlvScu_SetupBallGauge(scu, &balls, work->clientId, 4, 1);
            BtlvEffect_AddBallGauge(&balls);
            BtlString_FormatStdMsg(scu->stringBuffer, 7, 1, work->clientId);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_SINGLE_SEQ_WAIT_TRAINER_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvEffect_StartPos(work->viewPosition, 0x238);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_SINGLE_SEQ_SEND_OUT_MSG:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlString_FormatStdMsg(scu->stringBuffer, 14, 2, 1, work->monId);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_SINGLE_SEQ_SHOW_ENEMY:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
            BtlvEffect_StartPos(work->viewPosition, 0x239);
            BtlvEffect_DelBallGauge(1);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_SINGLE_SEQ_PLAYER_BALL_GAUGE:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlvBGaugeParam balls;

            BtlvScu_SetupBallGauge(scu, &balls, GetPlayerClientID(scu->mainModule), 4, 0);
            BtlvEffect_AddBallGauge(&balls);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_SINGLE_SEQ_PLAYER_EFFECT:
        BtlvScuGauge_Show(&scu->gauges[work->pos]);
        BtlvEffect_Start(0x232);
        (*seq)++;
        break;
    case BTLV_SCU_TRAINER_SINGLE_SEQ_PLAYER_SEND_OUT:
        if (!BtlvEffect_IsBusy() && !BtlvEffect_IsBallGaugeBusy(0)) {
            work->viewPosition = 0;
            work->pos = ViewPosToBattlePos(scu->mainModule, work->viewPosition);
            work->mon = PokeCon_GetPosMonInner(scu->pokeCon, work->pos);
            work->monId = GetMonID(work->mon);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
            BtlvEffect_Start(0x234);
            BtlString_FormatStdMsg(scu->stringBuffer, 11, 1, work->monId);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_SINGLE_SEQ_WAIT_PLAYER_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvEffect_DelBallGauge(0);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_SINGLE_SEQ_CLEAR_MSG_WIN:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            BtlvScu_ClearMsgWin(scu);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_SINGLE_SEQ_SHOW_GAUGE:
        if (!BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos]);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// A single battle over communication
static BOOL BtlvScu_EncountCommSingle(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlaySingle(scu, seq);
    }
    if (scu->encountStep < NELEMS(sSingleCommSteps)) {
        if (sSingleCommSteps[scu->encountStep][GetPlayerClientID(scu->mainModule)](scu, seq)) {
            scu->encountStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

// The steps of a wild double encounter: hide the message window, show both wild mons, their message and effect, then
// the player's send-out and the gauges
enum {
    BTLV_SCU_WILD_DOUBLE_SEQ_SETUP_ENEMIES,
    BTLV_SCU_WILD_DOUBLE_SEQ_SHOW_ENEMY_FIRST,
    BTLV_SCU_WILD_DOUBLE_SEQ_SHOW_ENEMY_SECOND,
    BTLV_SCU_WILD_DOUBLE_SEQ_ENEMY_MSG,
    BTLV_SCU_WILD_DOUBLE_SEQ_WAIT_ENEMY_MSG,
    BTLV_SCU_WILD_DOUBLE_SEQ_PLAYER_EFFECT,
    BTLV_SCU_WILD_DOUBLE_SEQ_PLAYER_SEND_OUT,
    BTLV_SCU_WILD_DOUBLE_SEQ_WAIT_PLAYER_MSG,
    BTLV_SCU_WILD_DOUBLE_SEQ_WAIT_MSG_WIN_HIDE,
    BTLV_SCU_WILD_DOUBLE_SEQ_DONE,
};

// A wild double battle
static BOOL BtlvScu_EncountWildDouble(s32 *seq, void *arg) {
    BtlvScu *scu = arg;
    BtlvScuWildDoubleWork *work = (BtlvScuWildDoubleWork *)scu->work;
    u8 viewPosition;
    u32 i;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlayDouble(scu, seq);
    }
    switch (*seq) {
    case BTLV_SCU_WILD_DOUBLE_SEQ_SETUP_ENEMIES:
        viewPosition = GetClientBattlePos(scu->mainModule, scu->clientId, 0);
        work->pos[0] = GetOpposingPos(scu->mainModule, viewPosition, 0);
        work->mons[0] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[0]);
        work->monIds[0] = GetMonID(work->mons[0]);
        work->pos[1] = GetOpposingPos(scu->mainModule, viewPosition, 1);
        work->mons[1] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[1]);
        work->monIds[1] = GetMonID(work->mons[1]);
        BtlvScuWinFade_StartHide(&scu->msgFade);
        (*seq)++;
        break;
    case BTLV_SCU_WILD_DOUBLE_SEQ_SHOW_ENEMY_FIRST:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            viewPosition = BattlePosToViewPos(scu->mainModule, work->pos[0]);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), viewPosition);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_SEQ_SHOW_ENEMY_SECOND:
        if (!BtlvEffect_IsBusy()) {
            viewPosition = BattlePosToViewPos(scu->mainModule, work->pos[1]);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), viewPosition);
            BtlvEffect_StartPos(viewPosition, 0x231);
            BtlvScu_EncountFadeIn(2);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_SEQ_ENEMY_MSG:
        if (!BtlvEffect_IsBusy()) {
            BtlString_FormatStdMsg(scu->stringBuffer, 2, 2, work->monIds[0], work->monIds[1]);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_SEQ_WAIT_ENEMY_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvScuGauge_Show(&scu->gauges[work->pos[0]]);
            BtlvScuGauge_Show(&scu->gauges[work->pos[1]]);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_SEQ_PLAYER_EFFECT:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            BtlvEffect_Start(0x232);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_SEQ_PLAYER_SEND_OUT:
        if (!BtlvEffect_IsBusy()) {
            work->viewPosition[0] = 2;
            work->viewPosition[1] = 4;
            work->clientId = GetPlayerClientID(scu->mainModule);
            for (i = 0; i < 2; i++) {
                work->pos[i] = ViewPosToBattlePos(scu->mainModule, work->viewPosition[i]);
                work->mons[i] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[i]);
                if (work->mons[i] != NULL) {
                    work->monIds[i] = GetMonID(work->mons[i]);
                }
            }
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
            BtlvEffect_Start(0x234);
            BtlString_FormatStdMsg(scu->stringBuffer, 12, 2, work->monIds[0], work->monIds[1]);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_SEQ_WAIT_PLAYER_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_SEQ_WAIT_MSG_WIN_HIDE:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos[0]]);
            BtlvScuGauge_Show(&scu->gauges[work->pos[1]]);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_SEQ_DONE:
        if (!BtlvEffect_IsBusy()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BtlvScu_EncountWildDoubleMulti(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlayDouble(scu, seq);
    }
    if (scu->encountStep < NELEMS(sDoubleWildMultiSteps)) {
        if (sDoubleWildMultiSteps[scu->encountStep](scu, seq)) {
            scu->encountStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BtlvScu_EncountTrainerDouble(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlayDouble(scu, seq);
    }
    if (scu->encountStep < NELEMS(sDoubleTrainerSteps)) {
        if (sDoubleTrainerSteps[scu->encountStep](scu, seq)) {
            scu->encountStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BtlvScu_EncountTrainerDoubleMulti(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlayDouble(scu, seq);
    }
    if (scu->encountStep < NELEMS(sDoubleTrainerMultiSteps)) {
        if (sDoubleTrainerMultiSteps[scu->encountStep](scu, seq)) {
            scu->encountStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BtlvScu_EncountCommDouble(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlayDouble(scu, seq);
    }
    if (scu->encountStep < NELEMS(sDoubleCommSteps)) {
        if (sDoubleCommSteps[scu->encountStep][GetPlayerClientID(scu->mainModule)](scu, seq)) {
            scu->encountStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BtlvScu_EncountCommDoubleMulti(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlayDouble(scu, seq);
    }
    if (scu->encountStep < NELEMS(sDoubleCommMultiSteps)) {
        if (sDoubleCommMultiSteps[scu->encountStep](scu, seq)) {
            scu->encountStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BtlvScu_EncountTriple(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlayTriple(scu, seq);
    }
    if (scu->encountStep < NELEMS(sTripleSteps)) {
        if (sTripleSteps[scu->encountStep](scu, seq)) {
            scu->encountStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BtlvScu_EncountCommTriple(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    if (scu->recPlay) {
        return BtlvScu_EncountRecPlayTriple(scu, seq);
    }
    if (scu->encountStep < NELEMS(sTripleCommSteps)) {
        if (sTripleCommSteps[scu->encountStep][GetPlayerClientID(scu->mainModule)](scu, seq)) {
            scu->encountStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

// The steps of the wild double encounter of a multi battle, whose two wild mons appear before the player's side does
enum {
    BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_SETUP_ENEMIES,
    BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_SHOW_ENEMY_FIRST,
    BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_SHOW_ENEMY_SECOND,
    BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_ENEMY_MSG,
    BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_WAIT_ENEMY_MSG,
    BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_WAIT_MSG_WIN_HIDE,
};

// The two wild mons of a multi battle's wild double
static BOOL BtlvScu_StepWildDoubleAppear(BtlvScu *scu, s32 *seq) {
    BtlvScuWildDoubleWork *work = (BtlvScuWildDoubleWork *)scu->work;
    u8 viewPosition;

    switch (*seq) {
    case BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_SETUP_ENEMIES:
        viewPosition = GetClientBattlePos(scu->mainModule, scu->clientId, 0);
        work->pos[0] = GetOpposingPos(scu->mainModule, viewPosition, 0);
        work->mons[0] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[0]);
        work->monIds[0] = GetMonID(work->mons[0]);
        work->pos[1] = GetOpposingPos(scu->mainModule, viewPosition, 1);
        work->mons[1] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[1]);
        work->monIds[1] = GetMonID(work->mons[1]);
        BtlvScuWinFade_StartHide(&scu->msgFade);
        (*seq)++;
        break;
    case BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_SHOW_ENEMY_FIRST:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            viewPosition = BattlePosToViewPos(scu->mainModule, work->pos[0]);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), viewPosition);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_SHOW_ENEMY_SECOND:
        if (!BtlvEffect_IsBusy()) {
            viewPosition = BattlePosToViewPos(scu->mainModule, work->pos[1]);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), viewPosition);
            BtlvEffect_StartPos(viewPosition, 0x231);
            BtlvScu_EncountFadeIn(2);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_ENEMY_MSG:
        if (!BtlvEffect_IsBusy()) {
            BtlString_FormatStdMsg(scu->stringBuffer, 2, 2, work->monIds[0], work->monIds[1]);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_WAIT_ENEMY_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvScuGauge_Show(&scu->gauges[work->pos[0]]);
            BtlvScuGauge_Show(&scu->gauges[work->pos[1]]);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_WILD_DOUBLE_APPEAR_SEQ_WAIT_MSG_WIN_HIDE:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BtlvScu_StepTrainerAppear(BtlvScu *scu, s32 *seq) {
    return BtlvScu_StepOneTrainerAppear(scu, seq, GetPlayerOpponentClientID(scu->mainModule, 0));
}

static BOOL BtlvScu_StepTrainersAppear(BtlvScu *scu, s32 *seq) {
    u8 clientId1 = GetPlayerOpponentClientID(scu->mainModule, 0);
    u8 clientId2 = GetPlayerOpponentClientID(scu->mainModule, 1);

    if (clientId1 != clientId2) {
        return BtlvScu_StepTwoTrainersAppear(scu, seq, clientId1, clientId2);
    }
    return BtlvScu_StepOneTrainerAppear(scu, seq, clientId1);
}

// The steps of one opposing trainer's appearance: the trainer, the ball gauge and the message
enum {
    BTLV_SCU_TRAINER_APPEAR_SEQ_SETUP_TRAINER,
    BTLV_SCU_TRAINER_APPEAR_SEQ_TRAINER_APPEAR,
    BTLV_SCU_TRAINER_APPEAR_SEQ_TRAINER_MSG,
    BTLV_SCU_TRAINER_APPEAR_SEQ_WAIT_TRAINER_MSG,
    BTLV_SCU_TRAINER_APPEAR_SEQ_WAIT_MSG_WIN_HIDE,
};

// One opposing trainer appears: the trainer sprite, the ball gauge and the message
static BOOL BtlvScu_StepOneTrainerAppear(BtlvScu *scu, s32 *seq, u8 clientId) {
    BtlvScuTrainerWork *work = (BtlvScuTrainerWork *)scu->work;
    BtlvBGaugeParam balls;

    switch (*seq) {
    case BTLV_SCU_TRAINER_APPEAR_SEQ_SETUP_TRAINER:
        work->viewPosition[1] = 9;
        BtlvEffect_SetTrainer(GetClientTrainerClass(scu->mainModule, clientId), work->viewPosition[1], 0, 0, 0);
        BtlvEffect_SetPokeAnimeSpeed(work->viewPosition[1], 0);
        BtlvScuWinFade_StartHide(&scu->msgFade);
        (*seq)++;
        break;
    case BTLV_SCU_TRAINER_APPEAR_SEQ_TRAINER_APPEAR:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            BtlvEffect_StartPos(work->viewPosition[1], 0x237);
            BtlvScu_EncountFadeIn(2);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_APPEAR_SEQ_TRAINER_MSG:
        if (!BtlvEffect_IsBusy()) {
            u32 battleType = BtlSetup_GetBattleType(scu->mainModule);
            u32 message = 7;

            if (battleType == BTL_TYPE_COMM) {
                message = 8;
            }

            BtlvScu_SetupBallGauge(scu, &balls, clientId, 4, 1);
            BtlvEffect_AddBallGauge(&balls);
            BtlString_FormatStdMsg(scu->stringBuffer, message, 1, clientId);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_APPEAR_SEQ_WAIT_TRAINER_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvEffect_StartPos(work->viewPosition[1], 0x238);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TRAINER_APPEAR_SEQ_WAIT_MSG_WIN_HIDE:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of two opposing trainers' appearance in a multi battle: the trainers, their ball gauge and message
enum {
    BTLV_SCU_TWO_TRAINERS_APPEAR_SEQ_SETUP_TRAINERS,
    BTLV_SCU_TWO_TRAINERS_APPEAR_SEQ_TRAINERS_APPEAR,
    BTLV_SCU_TWO_TRAINERS_APPEAR_SEQ_TRAINERS_MSG,
    BTLV_SCU_TWO_TRAINERS_APPEAR_SEQ_WAIT_TRAINERS_MSG,
    BTLV_SCU_TWO_TRAINERS_APPEAR_SEQ_WAIT_MSG_WIN_HIDE,
};

// Two opposing trainers
static BOOL BtlvScu_StepTwoTrainersAppear(BtlvScu *scu, s32 *seq, u8 clientId1, u8 clientId2) {
    BtlvScuTrainerWork *work = (BtlvScuTrainerWork *)scu->work;
    BtlvBGaugeParam balls;

    switch (*seq) {
    case BTLV_SCU_TWO_TRAINERS_APPEAR_SEQ_SETUP_TRAINERS:
        work->viewPosition[0] = 11;
        work->viewPosition[1] = 13;
        BtlvEffect_SetTrainer(GetClientTrainerClass(scu->mainModule, clientId1), work->viewPosition[0], 0, 0, 0);
        BtlvEffect_SetPokeAnimeSpeed(work->viewPosition[0], 0);
        BtlvEffect_SetTrainer(GetClientTrainerClass(scu->mainModule, clientId2), work->viewPosition[1], 0, 0, 0);
        BtlvEffect_SetPokeAnimeSpeed(work->viewPosition[1], 0);
        BtlvScuWinFade_StartHide(&scu->msgFade);
        (*seq)++;
        break;
    case BTLV_SCU_TWO_TRAINERS_APPEAR_SEQ_TRAINERS_APPEAR:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            BtlvEffect_StartPos(work->viewPosition[0], 0x237);
            BtlvScu_EncountFadeIn(2);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TWO_TRAINERS_APPEAR_SEQ_TRAINERS_MSG:
        if (!BtlvEffect_IsBusy()) {
            u32 battleType = BtlSetup_GetBattleType(scu->mainModule);
            u32 message = 9;

            if (battleType == BTL_TYPE_COMM) {
                message = 10;
            }

            BtlvScu_SetupBallGauge(scu, &balls, clientId1, clientId2, 1);
            BtlvEffect_AddBallGauge(&balls);
            BtlString_FormatStdMsg(scu->stringBuffer, message, 2, clientId1, clientId2);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TWO_TRAINERS_APPEAR_SEQ_WAIT_TRAINERS_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvEffect_StartPos(work->viewPosition[0], 0x238);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_TWO_TRAINERS_APPEAR_SEQ_WAIT_MSG_WIN_HIDE:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of the opponent's send-out in a single battle: its message, then the mon and its gauge
enum {
    BTLV_SCU_ENEMY_SINGLE_SEQ_SEND_OUT_MSG,
    BTLV_SCU_ENEMY_SINGLE_SEQ_WAIT_MSG,
    BTLV_SCU_ENEMY_SINGLE_SEQ_SHOW_ENEMY,
    BTLV_SCU_ENEMY_SINGLE_SEQ_WAIT_MSG_WIN_HIDE,
    BTLV_SCU_ENEMY_SINGLE_SEQ_DONE,
};

// The opponent sends out one mon
static BOOL BtlvScu_StepEnemySendOutSingle(BtlvScu *scu, s32 *seq) {
    BtlvScuSingleWork *work = (BtlvScuSingleWork *)scu->work;

    switch (*seq) {
    case BTLV_SCU_ENEMY_SINGLE_SEQ_SEND_OUT_MSG:
        work->viewPosition = 1;
        work->opponentId = GetOpponentClientID(scu->mainModule, GetPlayerClientID(scu->mainModule), 0);
        work->pos = ViewPosToBattlePos(scu->mainModule, work->viewPosition);
        work->mon = PokeCon_GetPosMonInner(scu->pokeCon, work->pos);
        work->monId = GetMonID(work->mon);
        BtlString_FormatStdMsg(scu->stringBuffer, BtlvScu_GetSendOutMsg(scu, 1), 2, work->opponentId, work->monId);
        BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
        (*seq)++;
        break;
    case BTLV_SCU_ENEMY_SINGLE_SEQ_WAIT_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_ENEMY_SINGLE_SEQ_SHOW_ENEMY:
        BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
        BtlvEffect_StartPos(work->viewPosition, 0x239);
        BtlvEffect_DelBallGauge(1);
        (*seq)++;
        break;
    case BTLV_SCU_ENEMY_SINGLE_SEQ_WAIT_MSG_WIN_HIDE:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos]);
            (*seq)++;
        }
        break;
    case BTLV_SCU_ENEMY_SINGLE_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

// The opponents send out two mons, from one trainer or from two
static BOOL BtlvScu_StepEnemySendOutDouble(BtlvScu *scu, s32 *seq) {
    u8 clientId1 = GetPlayerOpponentClientID(scu->mainModule, 0);
    u8 clientId2 = GetPlayerOpponentClientID(scu->mainModule, 1);

    if (clientId1 != clientId2) {
        return BtlvScu_StepEnemySendOutDoubleTwoTrainers(scu, seq, clientId1, clientId2);
    }
    return BtlvScu_StepEnemySendOutDoubleOneTrainer(scu, seq, clientId1);
}

// The steps of the send-out of two mons by one opponent: one message for the two, then the mons and their gauges
enum {
    BTLV_SCU_ENEMY_DOUBLE_SEQ_SEND_OUT_MSG,
    BTLV_SCU_ENEMY_DOUBLE_SEQ_WAIT_MSG,
    BTLV_SCU_ENEMY_DOUBLE_SEQ_SHOW_ENEMIES,
    BTLV_SCU_ENEMY_DOUBLE_SEQ_WAIT_MSG_WIN_HIDE,
    BTLV_SCU_ENEMY_DOUBLE_SEQ_DONE,
};

static BOOL BtlvScu_StepEnemySendOutDoubleOneTrainer(BtlvScu *scu, s32 *seq, u8 clientId) {
    BtlvScuDoubleWork *work = (BtlvScuDoubleWork *)scu->work;
    u32 i;

    switch (*seq) {
    case BTLV_SCU_ENEMY_DOUBLE_SEQ_SEND_OUT_MSG:
        work->viewPosition[0] = 3;
        work->viewPosition[1] = 5;
        work->clientId = clientId;
        work->count = 0;
        for (i = 0; i < 2; i++) {
            work->pos[i] = ViewPosToBattlePos(scu->mainModule, work->viewPosition[i]);
            work->mons[i] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[i]);
            work->monIds[i] = GetMonID(work->mons[i]);
            if (!IsFainted(work->mons[i])) {
                work->count++;
            }
        }
        BtlString_FormatStdMsg(scu->stringBuffer, BtlvScu_GetSendOutMsg(scu, work->count), 3, work->clientId,
                               work->monIds[0], work->monIds[1]);
        BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
        (*seq)++;
        break;
    case BTLV_SCU_ENEMY_DOUBLE_SEQ_WAIT_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_ENEMY_DOUBLE_SEQ_SHOW_ENEMIES:
        BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
        if (work->count == 2) {
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
        }
        BtlvEffect_StartPos(work->viewPosition[0], 0x239);
        BtlvEffect_DelBallGauge(1);
        (*seq)++;
        break;
    case BTLV_SCU_ENEMY_DOUBLE_SEQ_WAIT_MSG_WIN_HIDE:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos[0]]);
            if (work->count == 2) {
                BtlvScuGauge_Show(&scu->gauges[work->pos[1]]);
            }
            (*seq)++;
        }
        break;
    case BTLV_SCU_ENEMY_DOUBLE_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of the send-out of one mon by each of two opponents: a message for each, then the mons and their gauges
enum {
    BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_SEND_OUT_MSG_FIRST,
    BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_WAIT_MSG,
    BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_SEND_OUT_MSG_SECOND,
    BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_SHOW_ENEMIES,
    BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_WAIT_MSG_WIN_HIDE,
    BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_DONE,
};

static BOOL BtlvScu_StepEnemySendOutDoubleTwoTrainers(BtlvScu *scu, s32 *seq, u8 clientId1, u8 clientId2) {
    BtlvScuDoubleWork *work = (BtlvScuDoubleWork *)scu->work;

    switch (*seq) {
    case BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_SEND_OUT_MSG_FIRST:
        work->viewPosition[0] = 3;
        work->pos[0] = ViewPosToBattlePos(scu->mainModule, work->viewPosition[0]);
        work->mons[0] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[0]);
        work->monIds[0] = GetMonID(work->mons[0]);
        work->viewPosition[1] = 5;
        work->pos[1] = ViewPosToBattlePos(scu->mainModule, work->viewPosition[1]);
        work->mons[1] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[1]);
        work->monIds[1] = GetMonID(work->mons[1]);
        BtlString_FormatStdMsg(scu->stringBuffer, BtlvScu_GetSendOutMsg(scu, 1), 2, clientId1, work->monIds[0]);
        BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
        (*seq)++;
        break;
    case BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_WAIT_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_SEND_OUT_MSG_SECOND:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            BtlString_FormatStdMsg(scu->stringBuffer, BtlvScu_GetSendOutMsg(scu, 1), 2, clientId2, work->monIds[1]);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_SHOW_ENEMIES:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
            BtlvEffect_StartPos(work->viewPosition[0], 0x239);
            BtlvEffect_DelBallGauge(1);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_WAIT_MSG_WIN_HIDE:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos[0]]);
            BtlvScuGauge_Show(&scu->gauges[work->pos[1]]);
            (*seq)++;
        }
        break;
    case BTLV_SCU_ENEMY_DOUBLE_TWO_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of the send-out of three mons by the opponents: one message for those not fainted, then the mons and
// their gauges
enum {
    BTLV_SCU_ENEMY_TRIPLE_SEQ_SEND_OUT_MSG,
    BTLV_SCU_ENEMY_TRIPLE_SEQ_WAIT_MSG,
    BTLV_SCU_ENEMY_TRIPLE_SEQ_SHOW_ENEMIES,
    BTLV_SCU_ENEMY_TRIPLE_SEQ_WAIT_MSG_WIN_HIDE,
    BTLV_SCU_ENEMY_TRIPLE_SEQ_DONE,
};

// The opponents send out three mons
static BOOL BtlvScu_StepEnemySendOutTriple(BtlvScu *scu, s32 *seq) {
    BtlvScuTripleWork *work = (BtlvScuTripleWork *)scu->work;
    u32 i;

    switch (*seq) {
    case BTLV_SCU_ENEMY_TRIPLE_SEQ_SEND_OUT_MSG:
        work->viewPosition[0] = 3;
        work->viewPosition[1] = 5;
        work->viewPosition[2] = 7;
        work->count = 0;
        work->clientId = GetOpponentClientID(scu->mainModule, GetPlayerClientID(scu->mainModule), 0);
        for (i = 0; i < 3; i++) {
            work->pos[i] = ViewPosToBattlePos(scu->mainModule, work->viewPosition[i]);
            work->mons[i] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[i]);
            work->monIds[i] = GetMonID(work->mons[i]);
            if (!IsFainted(work->mons[i])) {
                work->count++;
            }
        }
        BtlString_FormatStdMsg(scu->stringBuffer, BtlvScu_GetSendOutMsg(scu, work->count), 4, work->clientId,
                               work->monIds[0], work->monIds[1], work->monIds[2]);
        BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
        (*seq)++;
        break;
    case BTLV_SCU_ENEMY_TRIPLE_SEQ_WAIT_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_ENEMY_TRIPLE_SEQ_SHOW_ENEMIES:
        BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
        if (work->count > 1) {
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
        }
        if (work->count > 2) {
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[2]), work->viewPosition[2]);
        }
        BtlvEffect_StartPos(work->viewPosition[0], 0x239);
        BtlvEffect_DelBallGauge(1);
        (*seq)++;
        break;
    case BTLV_SCU_ENEMY_TRIPLE_SEQ_WAIT_MSG_WIN_HIDE:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos[0]]);
            if (work->count > 1) {
                BtlvScuGauge_Show(&scu->gauges[work->pos[1]]);
            }
            if (work->count > 2) {
                BtlvScuGauge_Show(&scu->gauges[work->pos[2]]);
            }
            (*seq)++;
        }
        break;
    case BTLV_SCU_ENEMY_TRIPLE_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of the player's send-out in a single battle: the ball gauge and the effect, the message, then the gauge
enum {
    BTLV_SCU_PLAYER_SINGLE_SEQ_BALL_GAUGE,
    BTLV_SCU_PLAYER_SINGLE_SEQ_START_EFFECT,
    BTLV_SCU_PLAYER_SINGLE_SEQ_PLAYER_SEND_OUT,
    BTLV_SCU_PLAYER_SINGLE_SEQ_WAIT_MSG,
    BTLV_SCU_PLAYER_SINGLE_SEQ_SHOW_GAUGE,
    BTLV_SCU_PLAYER_SINGLE_SEQ_DONE,
};

// The player sends out one mon
static BOOL BtlvScu_StepPlayerSendOutSingle(BtlvScu *scu, s32 *seq) {
    BtlvScuSingleWork *work = (BtlvScuSingleWork *)scu->work;
    BtlvBGaugeParam balls;

    switch (*seq) {
    case BTLV_SCU_PLAYER_SINGLE_SEQ_BALL_GAUGE:
        work->clientId = GetPlayerClientID(scu->mainModule);
        BtlvScu_SetupBallGauge(scu, &balls, work->clientId, 4, 0);
        BtlvEffect_AddBallGauge(&balls);
        (*seq)++;
        break;
    case BTLV_SCU_PLAYER_SINGLE_SEQ_START_EFFECT:
        if (!BtlvEffect_IsBusy()) {
            BtlvEffect_Start(0x232);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_SINGLE_SEQ_PLAYER_SEND_OUT:
        if (!BtlvEffect_IsBusy() && !BtlvEffect_IsBallGaugeBusy(0)) {
            work->viewPosition = 0;
            work->clientId = GetPlayerClientID(scu->mainModule);
            work->pos = ViewPosToBattlePos(scu->mainModule, work->viewPosition);
            work->mon = PokeCon_GetPosMonInner(scu->pokeCon, work->pos);
            work->monId = GetMonID(work->mon);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
            BtlvEffect_Start(0x234);
            BtlString_FormatStdMsg(scu->stringBuffer, 11, 1, work->monId);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_SINGLE_SEQ_WAIT_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvEffect_DelBallGauge(0);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_SINGLE_SEQ_SHOW_GAUGE:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos]);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_SINGLE_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

// The player sends out two mons, alone or with a partner
static BOOL BtlvScu_StepPlayerSendOutDouble(BtlvScu *scu, s32 *seq) {
    u8 clientId = GetPlayerClientID(scu->mainModule);
    u8 partnerId = GetPlayerAllyClientID(scu->mainModule);

    if (partnerId == BTL_CLIENT_NONE) {
        return BtlvScu_StepPlayerSendOutDoubleAlone(scu, seq, clientId);
    }
    return BtlvScu_StepPlayerSendOutDoubleWithPartner(scu, seq, clientId, partnerId);
}

// The steps of the player's send-out of two mons alone: the ball gauge and the effect, the message, then the gauges
enum {
    BTLV_SCU_PLAYER_DOUBLE_SEQ_BALL_GAUGE,
    BTLV_SCU_PLAYER_DOUBLE_SEQ_START_EFFECT,
    BTLV_SCU_PLAYER_DOUBLE_SEQ_PLAYER_SEND_OUT,
    BTLV_SCU_PLAYER_DOUBLE_SEQ_WAIT_MSG,
    BTLV_SCU_PLAYER_DOUBLE_SEQ_SHOW_GAUGES,
    BTLV_SCU_PLAYER_DOUBLE_SEQ_DONE,
};

static BOOL BtlvScu_StepPlayerSendOutDoubleAlone(BtlvScu *scu, s32 *seq, u8 clientId) {
    BtlvScuDoubleWork *work = (BtlvScuDoubleWork *)scu->work;
    u32 i;
    BtlvBGaugeParam balls;

    switch (*seq) {
    case BTLV_SCU_PLAYER_DOUBLE_SEQ_BALL_GAUGE:
        work->clientId = clientId;
        BtlvScu_SetupBallGauge(scu, &balls, work->clientId, 4, 0);
        BtlvEffect_AddBallGauge(&balls);
        (*seq)++;
        break;
    case BTLV_SCU_PLAYER_DOUBLE_SEQ_START_EFFECT:
        if (!BtlvEffect_IsBusy()) {
            BtlvEffect_Start(0x232);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_DOUBLE_SEQ_PLAYER_SEND_OUT:
        if (!BtlvEffect_IsBusy() && !BtlvEffect_IsBallGaugeBusy(0)) {
            u16 message;

            work->viewPosition[0] = 2;
            work->viewPosition[1] = 4;
            work->count = 0;
            work->clientId = GetPlayerClientID(scu->mainModule);
            for (i = 0; i < 2; i++) {
                BattleMon **slot;

                work->pos[i] = ViewPosToBattlePos(scu->mainModule, work->viewPosition[i]);
                slot = &work->mons[i];
                *slot = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[i]);
                if (*slot != NULL) {
                    work->monIds[i] = GetMonID(*slot);
                    if (!IsFainted(*slot)) {
                        work->count++;
                    }
                }
            }
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
            if (work->count > 1) {
                BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
            }
            BtlvEffect_Start(0x234);
            message = work->count == 2 ? 12 : 11;
            BtlString_FormatStdMsg(scu->stringBuffer, message, 2, work->monIds[0], work->monIds[1]);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_DOUBLE_SEQ_WAIT_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvEffect_DelBallGauge(0);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_DOUBLE_SEQ_SHOW_GAUGES:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos[0]]);
            if (work->count > 1) {
                BtlvScuGauge_Show(&scu->gauges[work->pos[1]]);
            }
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_DOUBLE_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of the player's and a partner's send-out: the ball gauge and the effect, the partner's message, then the
// player's and the gauges
enum {
    BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_BALL_GAUGE,
    BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_START_EFFECT,
    BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_SEND_OUT_MSG,
    BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_WAIT_MSG,
    BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_PLAYER_SEND_OUT,
    BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_WAIT_PLAYER_MSG,
    BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_SHOW_GAUGES,
};

// The player and a partner each send out a mon
static BOOL BtlvScu_StepPlayerSendOutDoubleWithPartner(BtlvScu *scu, s32 *seq, u8 clientId, u8 partnerId) {
    BtlvScuDoubleWork *work = (BtlvScuDoubleWork *)scu->work;
    u8 partnerIdx;
    BtlvBGaugeParam balls;
    u32 i;
    u8 playerIdx;

    switch (*seq) {
    case BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_BALL_GAUGE:
        if (clientId < partnerId) {
            BtlvScu_SetupBallGauge(scu, &balls, clientId, partnerId, 0);
        } else {
            BtlvScu_SetupBallGauge(scu, &balls, partnerId, clientId, 0);
        }
        BtlvEffect_AddBallGauge(&balls);
        (*seq)++;
        break;
    case BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_START_EFFECT:
        if (!BtlvEffect_IsBusy()) {
            BtlvEffect_Start(0x233);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_SEND_OUT_MSG:
        if (!BtlvEffect_IsBusy() && !BtlvEffect_IsBallGaugeBusy(0)) {
            u16 message;

            work->viewPosition[0] = 2;
            work->viewPosition[1] = 4;
            work->clientId = GetPlayerClientID(scu->mainModule);
            partnerIdx = GetPlayerMultiTrainerIndex(scu->mainModule) ^ 1;
            for (i = 0; i < 2; i++) {
                work->pos[i] = ViewPosToBattlePos(scu->mainModule, work->viewPosition[i]);
                work->mons[i] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[i]);
                work->monIds[i] = GetMonID(work->mons[i]);
            }
            message = IsClientNPCTrainer(scu->mainModule, partnerId) ? 14 : 17;
            BtlString_FormatStdMsg(scu->stringBuffer, message, 2, partnerId, work->monIds[partnerIdx]);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_WAIT_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvEffect_DelBallGauge(0);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_PLAYER_SEND_OUT:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            playerIdx = GetPlayerMultiTrainerIndex(scu->mainModule);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
            BtlvEffect_Start(0x234);
            BtlString_FormatStdMsg(scu->stringBuffer, 11, 1, work->monIds[playerIdx]);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_WAIT_PLAYER_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_DOUBLE_PARTNER_SEQ_SHOW_GAUGES:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos[0]]);
            BtlvScuGauge_Show(&scu->gauges[work->pos[1]]);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of the player's send-out of three mons: the ball gauge and the effect, the message, then the gauges
enum {
    BTLV_SCU_PLAYER_TRIPLE_SEQ_BALL_GAUGE,
    BTLV_SCU_PLAYER_TRIPLE_SEQ_START_EFFECT,
    BTLV_SCU_PLAYER_TRIPLE_SEQ_PLAYER_SEND_OUT,
    BTLV_SCU_PLAYER_TRIPLE_SEQ_WAIT_MSG,
    BTLV_SCU_PLAYER_TRIPLE_SEQ_SHOW_GAUGES,
    BTLV_SCU_PLAYER_TRIPLE_SEQ_DONE,
};

// The player sends out three mons
static BOOL BtlvScu_StepPlayerSendOutTriple(BtlvScu *scu, s32 *seq) {
    BtlvScuTripleWork *work = (BtlvScuTripleWork *)scu->work;
    u32 i;
    BtlvBGaugeParam balls;

    switch (*seq) {
    case BTLV_SCU_PLAYER_TRIPLE_SEQ_BALL_GAUGE:
        work->clientId = GetPlayerClientID(scu->mainModule);
        BtlvScu_SetupBallGauge(scu, &balls, work->clientId, 4, 0);
        BtlvEffect_AddBallGauge(&balls);
        (*seq)++;
        break;
    case BTLV_SCU_PLAYER_TRIPLE_SEQ_START_EFFECT:
        if (!BtlvEffect_IsBusy()) {
            BtlvEffect_Start(0x232);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_TRIPLE_SEQ_PLAYER_SEND_OUT:
        if (!BtlvEffect_IsBusy() && !BtlvEffect_IsBallGaugeBusy(0)) {
            u16 message;

            work->viewPosition[0] = 2;
            work->viewPosition[1] = 4;
            work->viewPosition[2] = 6;
            work->count = 0;
            work->clientId = GetPlayerClientID(scu->mainModule);
            for (i = 0; i < 3; i++) {
                work->pos[i] = ViewPosToBattlePos(scu->mainModule, work->viewPosition[i]);
                work->mons[i] = PokeCon_GetPosMonInner(scu->pokeCon, work->pos[i]);
                work->monIds[i] = GetMonID(work->mons[i]);
                if (!IsFainted(work->mons[i])) {
                    work->count++;
                }
            }
            BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
            if (work->count > 1) {
                BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
            }
            if (work->count > 2) {
                BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[2]), work->viewPosition[2]);
            }
            BtlvEffect_Start(0x234);
            if (work->count == 3) {
                message = 13;
            } else {
                message = work->count == 2 ? 12 : 11;
            }
            BtlString_FormatStdMsg(scu->stringBuffer, message, 3, work->monIds[0], work->monIds[1], work->monIds[2]);
            BtlvScu_StartMsg(scu, scu->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_TRIPLE_SEQ_WAIT_MSG:
        if (BtlvScu_WaitMsg(scu)) {
            BtlvEffect_DelBallGauge(0);
            BtlvScuWinFade_StartHide(&scu->msgFade);
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_TRIPLE_SEQ_SHOW_GAUGES:
        if (BtlvScuWinFade_Update(&scu->msgFade) && !BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(&scu->gauges[work->pos[0]]);
            if (work->count > 1) {
                BtlvScuGauge_Show(&scu->gauges[work->pos[1]]);
            }
            // The third gauge is tested against 1 too, where BtlvScu_StepEnemySendOutTriple tests 2; BtlvScuGauge_Show
            // skips a fainted mon either way
            if (work->count > 1) {
                BtlvScuGauge_Show(&scu->gauges[work->pos[2]]);
            }
            (*seq)++;
        }
        break;
    case BTLV_SCU_PLAYER_TRIPLE_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

// The message of a send-out by the count of mons and the battle type
static u16 BtlvScu_GetSendOutMsg(BtlvScu *scu, u8 count) {
    switch (BtlSetup_GetBattleType(scu->mainModule)) {
    case BTL_TYPE_WILD:
    default:
        return count == 1 ? 1 : 2;
    case BTL_TYPE_TRAINER:
    case BTL_TYPE_FACILITY:
        if (count == 1) {
            return 14;
        }
        if (count == 2) {
            return 15;
        }
        return 16;
    case BTL_TYPE_COMM:
        if (count == 1) {
            return 17;
        }
        if (count == 2) {
            return 18;
        }
        return 19;
    }
}

// Prints a message at once
void BtlvScu_PrintMsgAtOnce(BtlvScu *scu, const StrBuf *stringBuffer) {
    u16 color = BtlvScu_GetClearColor(scu, 12);

    GFL_BitmapFill(scu->msgBitmap, color);
    GFL_TextRndUpdateColorIndexLUT(1, 9, color);
    GFL_TextRendererDrawToBitmap(scu->msgBitmap, 0, 0, stringBuffer, scu->font);
    BmpWin_FlushChar(scu->msgWin);
    scu->msgSeq = 0;
    scu->waitTimer = 0;
    scu->pageWait = 0;
    scu->endWait = 0;
    scu->printedAtOnce = TRUE;
    scu->msgFinished = FALSE;
}

// Starts streaming a message, which BtlvScu_WaitMsg runs
void BtlvScu_StartMsg(BtlvScu *scu, const StrBuf *stringBuffer, u16 wait, BtlvMsgCallback callback) {
    u16 color = BtlvScu_GetClearColor(scu, 12);

    GFL_BitmapFill(scu->msgBitmap, color);
    GFL_TextRndUpdateColorIndexLUT(1, 9, color);
    scu->printStream =
        PrintStream_CreateWithCallback(scu->msgWin, 0, 0, stringBuffer, scu->font, GetTextWait(scu->mainModule),
                                       scu->tcbManager, 0, scu->heapId, color, callback);
    PrintStream_Pause(scu->printStream);
    scu->msgSeq = 0;
    scu->printedAtOnce = FALSE;
    // 0xff is the wait of a message that ends into a choice: 80 frames after each page and none after the last
    if (wait == 0xff) {
        scu->waitTimer = 80;
        scu->endWait = 0;
    } else {
        scu->waitTimer = wait;
        scu->endWait = wait;
    }
    scu->pageWait = scu->waitTimer;
    scu->msgFinished = FALSE;
}

BOOL BtlvScu_IsMsgFinished(BtlvScu *scu) {
    if (scu->msgFinished) {
        scu->msgFinished = FALSE;
        return TRUE;
    }
    return FALSE;
}

// The steps of BtlvScu_WaitMsg: fade the window in, stream the text, wait at a page until the player advances it or
// its wait ends, and at the end until its sound ends
enum {
    BTLV_SCU_MSG_SEQ_START_SHOW,
    BTLV_SCU_MSG_SEQ_WAIT_SHOW,
    BTLV_SCU_MSG_SEQ_RUN_STREAM,
    BTLV_SCU_MSG_SEQ_WAIT_PAGE,
    BTLV_SCU_MSG_SEQ_WAIT_COMM_PAGE,
    BTLV_SCU_MSG_SEQ_NEXT_PAGE,
    BTLV_SCU_MSG_SEQ_WAIT_END_SE,
    BTLV_SCU_MSG_SEQ_DONE,
};

// Runs the message: fades the window in, streams the text, waits at the pages and at the end
BOOL BtlvScu_WaitMsg(BtlvScu *scu) {
    switch (scu->msgSeq) {
    case BTLV_SCU_MSG_SEQ_START_SHOW:
        BtlvScuWinFade_StartShow(&scu->msgFade, scu->printedAtOnce, BtlvScu_GetClearColor(scu, 12));
        scu->msgSeq++;
    case BTLV_SCU_MSG_SEQ_WAIT_SHOW:
        if (!BtlvScuWinFade_Update(&scu->msgFade)) {
            break;
        }
        if (scu->printedAtOnce) {
            scu->msgSeq = BTLV_SCU_MSG_SEQ_WAIT_END_SE;
            break;
        }
        if (scu->printStream != NULL) {
            PrintStream_Resume(scu->printStream);
        }
        scu->msgSeq++;
    case BTLV_SCU_MSG_SEQ_RUN_STREAM:
        if (scu->printStream != NULL) {
            if (!GetCommMode(scu->mainModule)) {
                if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
                    if (!PrintStream_IsFast(scu->printStream)) {
                        PrintStream_SetFastWait(scu->printStream, TextSpeed_GetWait(2));
                    }
                } else if (PrintStream_IsFast(scu->printStream)) {
                    PrintStream_ClearFast(scu->printStream);
                }
            }
            scu->streamState = PrintStream_GetState(scu->printStream);
            if (scu->streamState != 0) {
                if (!GetCommMode(scu->mainModule)) {
                    scu->msgSeq = BTLV_SCU_MSG_SEQ_WAIT_PAGE;
                } else {
                    scu->msgSeq = BTLV_SCU_MSG_SEQ_WAIT_COMM_PAGE;
                }
                if (scu->streamState == PRINT_STREAM_DONE) {
                    scu->waitTimer = scu->endWait;
                    scu->msgFinished = TRUE;
                }
            }
        } else {
            scu->msgSeq = BTLV_SCU_MSG_SEQ_WAIT_END_SE;
        }
        break;
    case BTLV_SCU_MSG_SEQ_WAIT_PAGE:
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
            scu->waitTimer = 0;
        }
        if (scu->waitTimer != 0) {
            scu->waitTimer--;
        } else {
            scu->msgSeq = BTLV_SCU_MSG_SEQ_NEXT_PAGE;
        }
        break;
    case BTLV_SCU_MSG_SEQ_WAIT_COMM_PAGE:
        if (scu->waitTimer != 0) {
            scu->waitTimer--;
        } else {
            scu->msgSeq = BTLV_SCU_MSG_SEQ_NEXT_PAGE;
        }
        break;
    case BTLV_SCU_MSG_SEQ_NEXT_PAGE:
        if (scu->streamState == PRINT_STREAM_DONE) {
            GFL_TextRndResetColorIndexLUT();
            PrintStream_Delete(scu->printStream);
            scu->printStream = NULL;
            scu->msgSeq = BTLV_SCU_MSG_SEQ_WAIT_END_SE;
        } else {
            PrintStream_Continue(scu->printStream);
            GFL_SndSEPlay(0x547);
            scu->msgSeq = BTLV_SCU_MSG_SEQ_RUN_STREAM;
            scu->waitTimer = scu->pageWait;
        }
        break;
    case BTLV_SCU_MSG_SEQ_WAIT_END_SE:
        if (!GFL_SndIsPlaying(0x547)) {
            scu->msgSeq = BTLV_SCU_MSG_SEQ_DONE;
            return TRUE;
        }
        break;
    case BTLV_SCU_MSG_SEQ_DONE:
    default:
        return TRUE;
    }
    return FALSE;
}

// Starts the effect of a move. effectParam2 goes to the effect parameter's effectParam2, the effect VM's param2 (its
// second script parameter); no caller sets it
void BtlvScu_StartMoveEffect(BtlvScu *scu, u8 attackerPos, u8 targetPos, u16 move, s32 moveTarget, u32 variant,
                             u8 effectParam2) {
    BattleViewMoveEffectParam *param = (BattleViewMoveEffectParam *)scu->work;

    param->move = move;
    param->attackerPos = attackerPos;
    param->targetPos = targetPos;
    param->variant = variant;
    param->effectParam2 = effectParam2;
    param->target = moveTarget;
    BtlvScu_SetSubProc(scu, BtlvScu_MoveEffectProc);
}

// The steps of BtlvScu_MoveEffectProc: hide the message window, start the move's effect and wait for it
enum {
    BTLV_SCU_MOVE_EFFECT_SEQ_HIDE_MSG_WIN,
    BTLV_SCU_MOVE_EFFECT_SEQ_START_MOVE,
    BTLV_SCU_MOVE_EFFECT_SEQ_WAIT_EFFECT,
};

static BOOL BtlvScu_MoveEffectProc(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    switch (*seq) {
    case BTLV_SCU_MOVE_EFFECT_SEQ_HIDE_MSG_WIN:
        BtlvScuWinFade_StartHide(&scu->msgFade);
        (*seq)++;
        break;
    case BTLV_SCU_MOVE_EFFECT_SEQ_START_MOVE:
        if (BtlvScuWinFade_Update(&scu->msgFade)) {
            BtlvScu_ClearMsgWin(scu);
            BtlvEffect_StartMove((BattleViewMoveEffectParam *)scu->work);
            (*seq)++;
        }
        break;
    case BTLV_SCU_MOVE_EFFECT_SEQ_WAIT_EFFECT:
        if (!BtlvEffect_IsBusy()) {
            GFL_SndStop();
            (*seq)++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

// Runs the procedure: its init until it returns TRUE, then its main
BOOL BtlvScu_WaitMoveEffect(BtlvScu *scu) {
    return BtlvScu_RunSubProc(scu);
}

void BtlvScu_StartDamage(BtlvScu *scu, u8 pos, u16 move, BOOL immediate) {
    u32 hp = GetBattleMonStat(PokeCon_GetPosMonInner(scu->pokeCon, pos), BATTLEMON_HP);
    u8 viewPosition = BattlePosToViewPos(scu->mainModule, pos);

    if (!immediate) {
        BtlvEffect_CalcGaugeHP(viewPosition, hp);
        BtlvEffect_StartDamage(viewPosition, move);
    } else {
        BtlvEffect_CalcGaugeHPAtOnce(viewPosition, hp);
    }
}

BOOL BtlvScu_WaitDamage(BtlvScu *scu) {
    if ((BtlvEffect_IsBusy() | BtlvEffect_CheckExecuteGauge()) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

void BtlvScu_StartDamageEffect(BtlvScu *scu, u8 pos, u16 move) {
    BtlvEffect_StartDamage(BattlePosToViewPos(scu->mainModule, pos), move);
}

BOOL BtlvScu_WaitDamageEffect(BtlvScu *scu) {
    if (!BtlvEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BtlvScu_StartFaint(BtlvScu *scu, u8 pos, BOOL immediate) {
    u8 viewPosition = BattlePosToViewPos(scu->mainModule, pos);

    BtlvEffect_DelGauge(viewPosition);
    if (!immediate) {
        BtlvEffect_StartEffect23B(viewPosition);
    } else {
        BtlvEffect_DelPokemon(viewPosition);
    }
}

BOOL BtlvScu_WaitFaint(BtlvScu *scu) {
    if (!BtlvEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

// Shows a mon and its gauge
void BtlvScu_ShowMon(BtlvScu *scu, u8 pos) {
    u8 viewPosition = BattlePosToViewPos(scu->mainModule, pos);

    BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(PokeCon_GetPosMonInner(scu->pokeCon, pos)), viewPosition);
    BtlvScuGauge_Show(&scu->gauges[pos]);
}

BOOL BtlvScu_WaitShowMon(BtlvScu *scu) {
    if (!BtlvEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BtlvScu_StartMemberOut(BtlvScu *scu, u8 pos, u16 effect, BOOL immediate) {
    BtlvScuGaugeHideTask *work;

    if (immediate || effect == 0) {
        BtlvEffect_DelGauge(pos);
        BtlvEffect_DelPokemon(pos);
    } else {
        work = GFL_TCBExGetData(
            GFL_TCBExMgrAddTask(scu->tcbManager, BtlvScu_MemberOutTask, sizeof(BtlvScuGaugeHideTask), 1));
        work->pos = pos;
        work->gauge = &scu->gauges[pos];
        work->count = &scu->gaugeHideTaskCount;
        // Never true here, since an effect of 0 hides the gauge at once
        if (effect == 0) {
            effect = 0x26C;
        }
        work->effect = effect;
        work->seq = 0;
        (*work->count)++;
    }
}

BOOL BtlvScu_WaitMemberOut(BtlvScu *scu) {
    if (scu->gaugeHideTaskCount == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BtlvScu_MemberOutTask: the effect, then the gauge and the mon hidden
enum {
    BTLV_SCU_MEMBER_OUT_SEQ_START_EFFECT,
    BTLV_SCU_MEMBER_OUT_SEQ_HIDE,
    BTLV_SCU_MEMBER_OUT_SEQ_END,
};

static void BtlvScu_MemberOutTask(TCBEx *task, void *data) {
    BtlvScuGaugeHideTask *work = data;

    switch (work->seq) {
    case BTLV_SCU_MEMBER_OUT_SEQ_START_EFFECT:
        BtlvEffect_StartPos(work->pos, work->effect);
        work->seq++;
        break;
    case BTLV_SCU_MEMBER_OUT_SEQ_HIDE:
        if (!BtlvEffect_IsBusy()) {
            BtlvEffect_DelGauge(work->pos);
            BtlvEffect_DelPokemon(work->pos);
            work->seq++;
        }
        break;
    case BTLV_SCU_MEMBER_OUT_SEQ_END:
        (*work->count)--;
        GFL_TCBExRequestEnd(task);
        break;
    }
}

void BtlvScu_StartMemberIn(BtlvScu *scu, u8 pos, u8 clientId, u8 slot, BOOL noEffect) {
    BtlvScuGaugeShowTask *work;
    BattleMon *mon;
    u8 viewPosition;

    work =
        GFL_TCBExGetData(GFL_TCBExMgrAddTask(scu->tcbManager, BtlvScu_MemberInTask, sizeof(BtlvScuGaugeShowTask), 1));
    work->gauge = &scu->gauges[pos];
    work->count = &scu->gaugeShowTaskCount;
    work->seq = 0;
    (*work->count)++;
    mon = GetClientMonData(scu->pokeCon, clientId, slot);
    viewPosition = BattlePosToViewPos(scu->mainModule, pos);
    BtlvEffect_AddPokemon(BattleMon_GetViewSrcData(mon), viewPosition);
    if (!noEffect) {
        BtlvEffect_StartPos(viewPosition, 0x26D);
    }
}

BOOL BtlvScu_WaitMemberIn(BtlvScu *scu) {
    if (scu->gaugeShowTaskCount == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BtlvScu_MemberInTask: the gauge shown once the mon's effect ends
enum {
    BTLV_SCU_MEMBER_IN_SEQ_SHOW_GAUGE,
    BTLV_SCU_MEMBER_IN_SEQ_END,
};

static void BtlvScu_MemberInTask(TCBEx *task, void *data) {
    BtlvScuGaugeShowTask *work = data;

    switch (work->seq) {
    case BTLV_SCU_MEMBER_IN_SEQ_SHOW_GAUGE:
        if (!BtlvEffect_IsBusy()) {
            BtlvScuGauge_Show(work->gauge);
            work->seq++;
        }
        break;
    case BTLV_SCU_MEMBER_IN_SEQ_END:
        (*work->count)--;
        GFL_TCBExRequestEnd(task);
        break;
    }
}

void BtlvScu_StartGaugeHP(BtlvScu *scu, u8 pos, BOOL immediate) {
    u32 hp = GetBattleMonStat(PokeCon_GetPosMonInner(scu->pokeCon, pos), BATTLEMON_HP);
    u8 viewPosition = BattlePosToViewPos(scu->mainModule, pos);

    if (immediate) {
        BtlvEffect_CalcGaugeHPAtOnce(viewPosition, hp);
    } else {
        BtlvEffect_CalcGaugeHP(viewPosition, hp);
    }
}

BOOL BtlvScu_WaitGaugeHP(BtlvScu *scu) {
    if (!BtlvEffect_CheckExecuteGauge()) {
        return TRUE;
    }
    return FALSE;
}

void BtlvScu_HideGaugePair(BtlvScu *scu, u8 pos1, u8 pos2) {
    BtlvScuGauge_Hide(&scu->gauges[pos1]);
    BtlvScuGauge_Hide(&scu->gauges[pos2]);
    BtlvEffect_SetNoPinchBgm(1);
}

BOOL BtlvScu_ShowGaugePair(BtlvScu *scu, u8 pos1, u8 pos2) {
    BtlvScuGauge_Show(&scu->gauges[pos1]);
    BtlvScuGauge_Show(&scu->gauges[pos2]);
    BtlvEffect_SetNoPinchBgm(0);
    return TRUE;
}

void BtlvScu_HideGauge(BtlvScu *scu, u8 pos) {
    BtlvScuGauge_Hide(&scu->gauges[pos]);
    BtlvEffect_SetNoPinchBgm(1);
}

BOOL BtlvScu_ShowGauge(BtlvScu *scu, u8 pos) {
    BtlvScuGauge_Show(&scu->gauges[pos]);
    BtlvEffect_SetNoPinchBgm(0);
    return TRUE;
}

void BtlvScu_StartPosCueEffect(BtlvScu *scu, u8 viewPosition) {
    BtlvEffect_StartPos(viewPosition, 0x25F);
}

BOOL BtlvScu_IsPosCueEffectDone(BtlvScu *scu, u8 viewPosition) {
    if (!BtlvEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BtlvScu_StartChangeMon(BtlvScu *scu, u8 pos, u32 immediate) {
    BtlvScuMonTask *work;

    // BTL_POS_MAX stands for no position here
    if (pos != BTL_POS_MAX) {
        work = GFL_TCBExGetData(GFL_TCBExMgrAddTask(scu->tcbManager, BtlvScu_ChangeMonTask, sizeof(BtlvScuMonTask), 1));
        work->scu = scu;
        work->pos = pos;
        work->immediate = immediate;
        work->viewPosition = BattlePosToViewPos(scu->mainModule, pos);
        work->count = &scu->taskCount;
        work->seq = 0;
        (*work->count)++;
    }
}

BOOL BtlvScu_WaitChangeMon(BtlvScu *scu) {
    if (scu->taskCount == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BtlvScu_ChangeMonTask: the sprite changed, then its gauge added
enum {
    BTLV_SCU_CHANGE_MON_SEQ_CHANGE_SPRITE,
    BTLV_SCU_CHANGE_MON_SEQ_ADD_GAUGE,
};

static void BtlvScu_ChangeMonTask(TCBEx *task, void *data) {
    BtlvScuMonTask *work = data;
    PartyPkm *pkm;

    switch (work->seq) {
    case BTLV_SCU_CHANGE_MON_SEQ_CHANGE_SPRITE:
        pkm = GetSrcData(PokeCon_GetPosMonInner(work->scu->pokeCon, work->pos));
        if (!work->immediate) {
            BtlvEffect_StartChangeSprite(pkm, work->viewPosition);
        } else {
            BtlvEffect_ChangeSprite(pkm, work->viewPosition);
        }
        BtlvEffect_DelGauge(work->viewPosition);
        work->seq++;
        break;
    case BTLV_SCU_CHANGE_MON_SEQ_ADD_GAUGE:
        if (!BtlvEffect_IsBusy()) {
            BtlvEffect_AddGauge(work->scu->mainModule, PokeCon_GetPosMonInner(work->scu->pokeCon, work->pos),
                                work->viewPosition);
            (*work->count)--;
            GFL_TCBExRequestEnd(task);
        }
        break;
    }
}

void BtlvScu_StartTransform(BtlvScu *scu, u32 viewPosition, u32 targetViewPos, BOOL immediate) {
    BtlvScuPkmTask *work;

    work = GFL_TCBExGetData(GFL_TCBExMgrAddTask(scu->tcbManager, BtlvScu_ChangeSpriteTask, sizeof(BtlvScuPkmTask), 1));
    work->pkm = GetSrcData(PokeCon_GetPosMonInner(scu->pokeCon, ViewPosToBattlePos(scu->mainModule, targetViewPos)));
    work->scu = scu;
    work->viewPosition = viewPosition;
    work->count = &scu->taskCount;
    work->immediate = immediate;
    work->seq = 0;
    (*work->count)++;
}

void BtlvScu_StartChangeForm(BtlvScu *scu, u32 viewPosition, BOOL immediate) {
    BtlvScuPkmTask *work;

    work = GFL_TCBExGetData(GFL_TCBExMgrAddTask(scu->tcbManager, BtlvScu_ChangeSpriteTask, sizeof(BtlvScuPkmTask), 1));
    work->pkm = GetSrcData(PokeCon_GetPosMonInner(scu->pokeCon, ViewPosToBattlePos(scu->mainModule, viewPosition)));
    work->scu = scu;
    work->viewPosition = viewPosition;
    work->count = &scu->taskCount;
    work->immediate = immediate;
    work->seq = 0;
    (*work->count)++;
}

BOOL BtlvScu_WaitChangeSprite(BtlvScu *scu) {
    if (scu->taskCount == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BtlvScu_ChangeSpriteTask: the sprite changed and waited for
enum {
    BTLV_SCU_CHANGE_SPRITE_SEQ_CHANGE,
    BTLV_SCU_CHANGE_SPRITE_SEQ_END,
};

static void BtlvScu_ChangeSpriteTask(TCBEx *task, void *data) {
    BtlvScuPkmTask *work = data;

    switch (work->seq) {
    case BTLV_SCU_CHANGE_SPRITE_SEQ_CHANGE:
        if (!work->immediate) {
            BtlvEffect_StartChangeSprite(work->pkm, work->viewPosition);
        } else {
            BtlvEffect_ChangeSprite(work->pkm, work->viewPosition);
        }
        work->seq++;
        break;
    case BTLV_SCU_CHANGE_SPRITE_SEQ_END:
        if (!BtlvEffect_IsBusy()) {
            (*work->count)--;
            GFL_TCBExRequestEnd(task);
        }
        break;
    }
}

#define WIN_FADE_PLANES                                                                                                \
    (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ |               \
     GX_BLEND_PLANEMASK_BD)

static void BtlvScuWinFade_Init(BtlvScuWinFade *fade, BmpWin *window) {
    fade->window = window;
    fade->state = BTLV_SCU_WIN_FADE_SHOWN;
    fade->ev1 = FX32_CONST(31);
    fade->ev2 = FX32_CONST(7);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, WIN_FADE_PLANES, 31, 7);
}

static void BtlvScuWinFade_StartHide(BtlvScuWinFade *fade) {
    if (fade->state == BTLV_SCU_WIN_FADE_SHOWN || fade->state == BTLV_SCU_WIN_FADE_SHOWING) {
        fade->ev1 = FX32_CONST(31);
        fade->ev2 = FX32_CONST(7);
        fade->ev1Step = -FX32_CONST(31) / 6;
        fade->ev2Step = FX32_CONST(9) / 6;
        fade->frames = 6;
        fade->state = BTLV_SCU_WIN_FADE_HIDING;
    }
}

static void BtlvScuWinFade_StartShow(BtlvScuWinFade *fade, BOOL keepWindow, u32 color) {
    if (fade->state == BTLV_SCU_WIN_FADE_HIDING || fade->state == BTLV_SCU_WIN_FADE_HIDDEN) {
        if (!keepWindow) {
            GFL_BitmapFill(BmpWin_GetBitmap(fade->window), color);
            BmpWin_FlushChar(fade->window);
        }
        fade->ev1 = 0;
        fade->ev2 = FX32_CONST(16);
        fade->ev1Step = FX32_CONST(31) / 6;
        fade->ev2Step = -FX32_CONST(9) / 6;
        fade->frames = 6;
        fade->state = BTLV_SCU_WIN_FADE_SHOW_REQUESTED;
    }
}

static BOOL BtlvScuWinFade_Update(BtlvScuWinFade *fade) {
    switch (fade->state) {
    case BTLV_SCU_WIN_FADE_HIDDEN:
        return TRUE;
    case BTLV_SCU_WIN_FADE_SHOWN:
        return TRUE;
    case BTLV_SCU_WIN_FADE_SHOW_REQUESTED:
        fade->state = BTLV_SCU_WIN_FADE_SHOWING;
        return FALSE;
    case BTLV_SCU_WIN_FADE_SHOWING:
        if (fade->frames != 0) {
            fade->ev1 += fade->ev1Step;
            fade->ev2 += fade->ev2Step;
            fade->frames--;
        } else {
            fade->ev1 = FX32_CONST(31);
            fade->ev2 = FX32_CONST(7);
            fade->state = BTLV_SCU_WIN_FADE_SHOWN;
        }
        break;
    case BTLV_SCU_WIN_FADE_HIDING:
        if (fade->frames != 0) {
            fade->ev1 += fade->ev1Step;
            fade->ev2 += fade->ev2Step;
            fade->frames--;
        } else {
            fade->ev1 = 0;
            fade->ev2 = FX32_CONST(16);
            fade->state = BTLV_SCU_WIN_FADE_HIDDEN;
        }
        break;
    }
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, WIN_FADE_PLANES, (u8)FX_Whole(fade->ev1),
                       (u8)FX_Whole(fade->ev2));
    return FALSE;
}

void BtlvScu_StartMsgWinHide(BtlvScu *scu) {
    BtlvScuMsgHideTask *work;

    work =
        GFL_TCBExGetData(GFL_TCBExMgrAddTask(scu->tcbManager, BtlvScu_MsgWinHideTask, sizeof(BtlvScuMsgHideTask), 1));
    work->scu = scu;
    work->count = &scu->taskCount;
    work->seq = 0;
    (*work->count)++;
}

BOOL BtlvScu_WaitMsgWinHide(BtlvScu *scu) {
    if (scu->taskCount == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BtlvScu_MsgWinHideTask: the message window hidden, then cleared
enum {
    BTLV_SCU_MSG_WIN_HIDE_SEQ_HIDE,
    BTLV_SCU_MSG_WIN_HIDE_SEQ_END,
};

static void BtlvScu_MsgWinHideTask(TCBEx *task, void *data) {
    BtlvScuMsgHideTask *work = data;

    switch (work->seq) {
    case BTLV_SCU_MSG_WIN_HIDE_SEQ_HIDE:
        BtlvScuWinFade_StartHide(&work->scu->msgFade);
        work->seq++;
        break;
    case BTLV_SCU_MSG_WIN_HIDE_SEQ_END:
        if (BtlvScuWinFade_Update(&work->scu->msgFade)) {
            BtlvScu_ClearMsgWin(work->scu);
            (*work->count)--;
            GFL_TCBExRequestEnd(task);
        }
        break;
    }
}

static void BtlvScu_InitGauges(BtlvScu *scu) {
    u32 i;
    u32 max;

#ifdef BUGFIX
    for (i = 0; i < BTL_POS_MAX; i++) {
#else
    // BUG: clears one gauge too many, writing over the start of abilityWins[0]
    for (i = 0; i <= BTL_POS_MAX; i++) {
#endif
        scu->gauges[i].active = FALSE;
        scu->gauges[i].mon = NULL;
    }
    if (BtlSetup_GetBattleStyle(scu->mainModule) != BTL_STYLE_ROTATION) {
        max = GetValidPosMax(scu->mainModule);
    } else {
        max = 5;
    }
    for (i = 0; i <= max; i++) {
        BtlvScuGauge_Init(&scu->gauges[i], scu, i);
    }
}

static void BtlvScu_QuitGauges(BtlvScu *scu) {
    u32 i;

    for (i = 0; i < BTL_POS_MAX; i++) {
        BtlvScuGauge_Quit(&scu->gauges[i]);
    }
}

static void BtlvScuGauge_Init(BtlvScuGauge *gauge, BtlvScu *scu, u8 pos) {
    gauge->pos = pos;
    gauge->viewPosition = BattlePosToViewPos(scu->mainModule, pos);
    gauge->scu = scu;
    gauge->shown = FALSE;
    gauge->active = TRUE;
    gauge->mon = NULL;
}

static void BtlvScuGauge_Quit(BtlvScuGauge *gauge) {
    if (gauge->active) {
        if (gauge->shown) {
            BtlvEffect_DelGauge(gauge->viewPosition);
            gauge->shown = FALSE;
        }
        gauge->mon = NULL;
        gauge->active = FALSE;
    }
}

static void BtlvScuGauge_Hide(BtlvScuGauge *gauge) {
    if (gauge->shown) {
        BtlvEffect_DelGauge(gauge->viewPosition);
        gauge->shown = FALSE;
    }
}

static void BtlvScuGauge_Show(BtlvScuGauge *gauge) {
    if (gauge->active) {
        gauge->mon = PokeCon_GetPosMonInner(gauge->scu->pokeCon, gauge->pos);
        if (!IsFainted(gauge->mon)) {
            BtlvEffect_AddGauge(gauge->scu->mainModule, gauge->mon, gauge->viewPosition);
            gauge->shown = TRUE;
        }
    }
}

static BtlvScuSide BtlvScu_GetSide(BtlMainModule *mainModule, u8 pos) {
    if (IsPlayerSide(mainModule, GetPosSide(pos))) {
        return BTLV_SCU_SIDE_PLAYER;
    }
    return BTLV_SCU_SIDE_ENEMY;
}

void BtlvScu_StartAbilityWinShow(BtlvScu *scu, u8 pos, BOOL flash) {
    BtlvScuSide side = BtlvScu_GetSide(scu->mainModule, pos);

    if (side == BTLV_SCU_SIDE_PLAYER) {
        BtlvEffect_SetTimerVisible(BTLV_TIMER_BATTLE, 0, 0);
    }
    BtlvEffect_ClearVoices();
    BtlvScuAbilityWin_StartShow(&scu->abilityWins[side], pos, flash);
}

BOOL BtlvScu_WaitAbilityWinShow(BtlvScu *scu, u8 pos) {
    return BtlvScuAbilityWin_RunShow(&scu->abilityWins[BtlvScu_GetSide(scu->mainModule, pos)]);
}

void BtlvScu_StartAbilityWinHide(BtlvScu *scu, u8 pos) {
    u8 side = BtlvScu_GetSide(scu->mainModule, pos);

    BtlvScuAbilityWin_Hide(&scu->abilityWins[side]);
    if (side == BTLV_SCU_SIDE_PLAYER) {
        BtlvEffect_SetTimerVisible(BTLV_TIMER_BATTLE, 1, 0);
    }
}

BOOL BtlvScu_WaitAbilityWinHide(BtlvScu *scu, u8 pos) {
    u8 side = BtlvScu_GetSide(scu->mainModule, pos);

    return BtlvScuAbilityWin_WaitHide(&scu->abilityWins[side]);
}

void BtlvScu_StartAbilityWinChange(BtlvScu *scu, u8 pos) {
    BtlvScuAbilityWin_StartChange(&scu->abilityWins[BtlvScu_GetSide(scu->mainModule, pos)], pos);
}

BOOL BtlvScu_WaitAbilityWinChange(BtlvScu *scu, u8 pos) {
    return BtlvScuAbilityWin_RunChange(&scu->abilityWins[BtlvScu_GetSide(scu->mainModule, pos)]);
}

static void BtlvScu_InitAbilityWins(BtlvScu *scu, u32 charOffset) {
    u32 i;

    scu->abilityCharFile = GFL_G2DIOReadBGNCGR(ARCID_BTLV, 0x1E3, FALSE, &scu->abilityChars, scu->heapId);
    for (i = 0; i < 2; i++) {
        scu->abilityWins[i].scu = scu;
        scu->abilityWins[i].side = i;
        scu->abilityWins[i].bg = i == BTLV_SCU_SIDE_PLAYER ? 2 : 3;
        scu->abilityWins[i].chars = (u8 *)scu->abilityChars->pRawData + i * 0x900;
        scu->abilityWins[i].bitmap = GFL_BitmapCreate(18, 4, 0x20, scu->heapId);
        scu->abilityWins[i].ability = 0;
        scu->abilityWins[i].monId = 0x1F;
        scu->abilityWins[i].charOffset = charOffset + i * 0x48;
        scu->abilityWins[i].shown = FALSE;
    }
}

static void BtlvScu_FreeAbilityWins(BtlvScu *scu) {
    u32 i;

    for (i = 0; i < 2; i++) {
        if (scu->abilityWins[i].bitmap != NULL) {
            GFL_BitmapFree(scu->abilityWins[i].bitmap);
            scu->abilityWins[i].bitmap = NULL;
        }
    }
    if (scu->abilityCharFile != NULL) {
        GFL_HeapFree(scu->abilityCharFile);
        scu->abilityCharFile = NULL;
    }
}

static void BtlvScuAbilityWin_StartShow(BtlvScuAbilityWin *win, u8 pos, BOOL flash) {
    BattleMon *mon = PokeCon_GetPosMonInner(win->scu->pokeCon, pos);
    u16 ability = GetBattleMonStat(mon, BATTLEMON_ABILITY);
    u8 monId = GetMonID(mon);

    if (win->shown) {
        if (monId == win->monId) {
            return;
        }
        BtlvScuAbilityWin_Hide(win);
    }
    if (ability != win->ability || monId != win->monId) {
        win->ability = ability;
        win->monId = monId;
        BtlvScuAbilityWin_DrawText(win);
    }
    win->flash = flash;
    win->seq = 0;
    BtlvEffect_SetAbility(pos, ability);
}

// The steps of BtlvScuAbilityWin_RunShow: the pop-up drawn a column at a time, then, if it flashes, its palette
enum {
    BTLV_SCU_ABILITY_SHOW_SEQ_LOAD_CHARS,
    BTLV_SCU_ABILITY_SHOW_SEQ_SLIDE_IN,
    BTLV_SCU_ABILITY_SHOW_SEQ_WAIT_SLIDE,
    BTLV_SCU_ABILITY_SHOW_SEQ_DRAW_TEXT,
    BTLV_SCU_ABILITY_SHOW_SEQ_FLASH,
    BTLV_SCU_ABILITY_SHOW_SEQ_WAIT_FLASH,
    BTLV_SCU_ABILITY_SHOW_SEQ_WAIT_SE,
};

static BOOL BtlvScuAbilityWin_RunShow(BtlvScuAbilityWin *win) {
    PaletteFade *palFade;
    TCBManager *tcbManager;
    u16 palettes;
    u8 *src;
    u32 charPos;
    u32 i;

    switch (win->seq) {
    case BTLV_SCU_ABILITY_SHOW_SEQ_LOAD_CHARS:
        GFL_BGSysLoadChar(win->bg, win->chars, 0x900, win->charOffset);
        win->seq++;
        break;
    case BTLV_SCU_ABILITY_SHOW_SEQ_SLIDE_IN:
        win->timer = 8;
        if (win->side == BTLV_SCU_SIDE_PLAYER) {
            win->scrollX = FX32_CONST(144);
            win->scrollStep = FX32_CONST(-18);
        } else {
            win->scrollX = FX32_CONST(-144);
            win->scrollStep = FX32_CONST(18);
        }
        GFL_BGSysMoveBG(win->bg, BG_MOVE_SET_X, FX_Whole(win->scrollX));
        GFL_BGSysMoveBG(win->bg, BG_MOVE_SET_Y, 0);
        GFL_SndSEPlay(SEQ_SE_SHOOTER);
        win->seq++;
        break;
    case BTLV_SCU_ABILITY_SHOW_SEQ_WAIT_SLIDE:
        if (win->timer != 0) {
            win->scrollX += win->scrollStep;
            GFL_BGSysMoveBG(win->bg, BG_MOVE_SET_X, FX_Whole(win->scrollX));
            win->timer--;
        } else {
            GFL_BGSysMoveBG(win->bg, BG_MOVE_SET_X, 0);
            win->count = 0;
            win->seq++;
        }
        break;
    case BTLV_SCU_ABILITY_SHOW_SEQ_DRAW_TEXT:
        // Shows the text a column of characters a frame, in its four rows of 18
        if (win->count < 17) {
            src = GFL_BitmapGetPixelData(win->bitmap);
            charPos = win->charOffset + win->count;
            src += win->count * 0x20;
            for (i = 0; i < 4; i++) {
                GFL_BGSysLoadChar(win->bg, src + i * 0x240, 0x20, charPos + i * 18);
            }
            win->count++;
        } else {
            win->shown = TRUE;
            if (!win->flash) {
                return TRUE;
            }
            win->seq++;
        }
        break;
    case BTLV_SCU_ABILITY_SHOW_SEQ_FLASH:
        palFade = BtlvEffect_GetPaletteFade();
        tcbManager = BtlvEffect_GetTCBManager();
        palettes = 1 << (win->side + 1);
        GFL_SndSEPlay(SEQ_SE_DECIDE6);
        PaletteFade_StartFade(palFade, 1, palettes, 0, 16, 0, 0x7FFF, tcbManager);
        win->seq++;
        break;
    case BTLV_SCU_ABILITY_SHOW_SEQ_WAIT_FLASH:
        if (PaletteFade_GetActiveMask(BtlvEffect_GetPaletteFade()) == 0) {
            win->seq++;
        }
        break;
    case BTLV_SCU_ABILITY_SHOW_SEQ_WAIT_SE:
        if (!GFL_SndIsPlaying(SEQ_SE_DECIDE6) && !GFL_SndIsPlaying(SEQ_SE_SHOOTER)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void BtlvScuAbilityWin_DrawText(BtlvScuAbilityWin *win) {
    BtlvScu *scu = win->scu;
    u32 size;
    u32 widths[2];
    int end;
    int x1;
    int x2;
    int overlap;
    int shift;
    int half;

    size = GFL_BitmapCalcPixelDataSize(win->bitmap);
    MIi_CpuCopy32((u8 *)win->scu->abilityChars->pRawData + win->side * 0x900, GFL_BitmapGetPixelData(win->bitmap),
                  size);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    BtlString_FormatStdMsg(scu->abilityStrbuf, 0x67, 2, win->monId, win->ability);
    if ((u8)GFL_FontGetLineWidths(scu->abilityStrbuf, scu->smallFont, 0, widths, 2) > 1) {
        // Two lines, the first from the left and the second to the right, at least 12 pixels apart
        end = widths[0] + 8;
        x2 = 0x84 - widths[1];
        overlap = end - x2;
        if (overlap < 12) {
            shift = 12 - overlap;
            half = shift / 2;
            end += half;
            x2 -= shift - half;
        }
        x1 = end - widths[0];
        if (x1 < 0) {
            x1 = 0;
        }
        if (x2 < 0) {
            x2 = 0;
        }
        GFL_FontCopyLine(scu->abilityStrbuf, scu->lineStrbuf, 0);
        GFL_TextRendererDrawToBitmap(win->bitmap, x1, 7, scu->lineStrbuf, scu->smallFont);
        GFL_FontCopyLine(scu->abilityStrbuf, scu->lineStrbuf, 1);
        GFL_TextRendererDrawToBitmap(win->bitmap, x2, 0x12, scu->lineStrbuf, scu->smallFont);
    } else {
        x1 = (0x88 - GFL_FontGetBlockWidth(scu->abilityStrbuf, scu->smallFont, 0)) / 2;
        if (x1 < 0) {
            x1 = 0;
        }
        GFL_TextRendererDrawToBitmap(win->bitmap, x1, 0x12, scu->abilityStrbuf, scu->smallFont);
    }
}

static void BtlvScuAbilityWin_Hide(BtlvScuAbilityWin *win) {
    if (win->side == BTLV_SCU_SIDE_PLAYER) {
        GFL_BGSysMoveBG(win->bg, BG_MOVE_SET_X, 0x90);
    } else {
        GFL_BGSysMoveBG(win->bg, BG_MOVE_SET_X, -0x90);
    }
    win->shown = FALSE;
}

static BOOL BtlvScuAbilityWin_WaitHide(BtlvScuAbilityWin *win) {
    return TRUE;
}

static void BtlvScuAbilityWin_StartChange(BtlvScuAbilityWin *win, u8 pos) {
    BattleMon *mon = PokeCon_GetPosMonInner(win->scu->pokeCon, pos);
    u16 ability = GetBattleMonStat(mon, BATTLEMON_ABILITY);
    u8 monId = GetMonID(mon);

    if (ability != win->ability || monId != win->monId) {
        win->monId = monId;
        win->ability = ability;
        BtlvScuAbilityWin_DrawText(win);
    }
    win->seq = 0;
    BtlvEffect_SetAbility(pos, ability);
}

// The steps of BtlvScuAbilityWin_RunChange: the pop-up's mosaic raised, its characters reloaded, the mosaic lowered
enum {
    BTLV_SCU_ABILITY_CHANGE_SEQ_MOSAIC_UP,
    BTLV_SCU_ABILITY_CHANGE_SEQ_WAIT_MOSAIC_UP,
    BTLV_SCU_ABILITY_CHANGE_SEQ_LOAD_CHARS,
    BTLV_SCU_ABILITY_CHANGE_SEQ_WAIT_MOSAIC_DOWN,
    BTLV_SCU_ABILITY_CHANGE_SEQ_MOSAIC_OFF,
    BTLV_SCU_ABILITY_CHANGE_SEQ_WAIT_SE,
};

static BOOL BtlvScuAbilityWin_RunChange(BtlvScuAbilityWin *win) {
    switch (win->seq) {
    case BTLV_SCU_ABILITY_CHANGE_SEQ_MOSAIC_UP:
        G2_SetBGMosaicSize(0, 0);
        if (win->side == BTLV_SCU_SIDE_PLAYER) {
            G2_BG2Mosaic(TRUE);
        } else {
            G2_BG3Mosaic(TRUE);
        }
        win->timer = 0;
        win->count = 0;
        GFL_SndSEPlay(SEQ_SE_DECIDE3);
        win->seq++;
        break;
    case BTLV_SCU_ABILITY_CHANGE_SEQ_WAIT_MOSAIC_UP:
        win->timer++;
        if (win->timer > 1) {
            win->timer = 0;
            win->count++;
            G2_SetBGMosaicSize(win->count, win->count);
            if (win->count >= 15) {
                win->seq++;
            }
        }
        break;
    case BTLV_SCU_ABILITY_CHANGE_SEQ_LOAD_CHARS:
        GFL_BGSysLoadChar(win->bg, GFL_BitmapGetPixelData(win->bitmap), 0x900, win->charOffset);
        win->seq++;
        break;
    case BTLV_SCU_ABILITY_CHANGE_SEQ_WAIT_MOSAIC_DOWN:
        win->timer++;
        if (win->timer > 1) {
            win->timer = 0;
            win->count--;
            G2_SetBGMosaicSize(win->count, win->count);
            if (win->count == 0) {
                win->seq++;
            }
        }
        break;
    case BTLV_SCU_ABILITY_CHANGE_SEQ_MOSAIC_OFF:
        if (win->side == BTLV_SCU_SIDE_PLAYER) {
            G2_BG2Mosaic(FALSE);
        } else {
            G2_BG3Mosaic(FALSE);
        }
        win->seq++;
        break;
    case BTLV_SCU_ABILITY_CHANGE_SEQ_WAIT_SE:
        if (!GFL_SndIsPlaying(SEQ_SE_DECIDE3)) {
            win->seq++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

static void BtlvScu_SetupBallGauge(BtlvScu *scu, BtlvBGaugeParam *status, u8 clientId1, u8 clientId2, s32 side) {
    BattleParty *parties[2] = { NULL, NULL };
    int counts[2] = { 0, 0 };
    BattleMon *mon;
    int party;
    s8 index;
    int i;

    MI_CpuFill8(status, 0, sizeof(BtlvBGaugeParam));
    parties[0] = GetClientParty(scu->pokeCon, clientId1);
    counts[0] = GetNumMonsInParty(parties[0]);
    if (clientId2 < 4) {
        parties[1] = GetClientParty(scu->pokeCon, clientId2);
        counts[1] = GetNumMonsInParty(parties[1]);
        if (counts[0] > 3) {
            counts[0] = 3;
        }
        if (counts[1] > 3) {
            counts[1] = 3;
        }
    }
    status->side = side;
    status->studioMode = GetStudioMode(scu->mainModule);
    for (i = 0; i < 6; i++) {
        if (i < counts[0] + counts[1]) {
            if (i < counts[0]) {
                party = 0;
                index = i;
            } else {
                party = 1;
                index = i - counts[0];
            }
            mon = GetBattleMonFromParty(parties[party], index);
            if (IsFainted(mon)) {
                status->balls[party * 3 + index] = 2;
            } else if (GetBattleMonStatus(mon)) {
                status->balls[party * 3 + index] = 3;
            } else if (!CanPokemonBattle(mon)) {
                status->balls[party * 3 + index] = 0;
            } else {
                status->balls[party * 3 + index] = 1;
            }
        }
    }
}

void BtlvScu_StartWaitMsg(BtlvScu *scu) {
    BtlString_LoadUIMsg(scu->stringBuffer, 0xF);
    BtlvScu_StartMsg(scu, scu->stringBuffer, 0, NULL);
}

BOOL BtlvScu_WaitWaitMsg(BtlvScu *scu) {
    return BtlvScu_WaitMsg(scu);
}

void BtlvScu_HideWaitMsg(BtlvScu *scu) {
}

void BtlvScu_StartFadeOut(BtlvScu *scu) {
    GFL_FadeSet(FADE_ENGINE_A_BLACK, 0, 16, -3);
}

void BtlvScu_StartFadeIn(BtlvScu *scu) {
    GFL_BitmapFill(scu->msgBitmap, 12);
    BmpWin_FlushChar(scu->msgWin);
    GFL_FadeSet(FADE_ENGINE_A_BLACK, 16, 0, -3);
}

BOOL BtlvScu_IsFadeDone(BtlvScu *scu) {
    return BtlvScu_CheckFadeDone(scu);
}

void BtlvScu_StartLevelUpWinOpen(BtlvScu *scu, BattleMon *mon, const BattleMonLevelUp *levelUp) {
    scu->levelUpMon = mon;
    scu->levelUp = *levelUp;
    BtlvScu_SetSubProc(scu, BtlvScu_LevelUpWinOpenProc);
}

BOOL BtlvScu_WaitLevelUpWinOpen(BtlvScu *scu) {
    return BtlvScu_RunSubProc(scu);
}

void BtlvScu_StartLevelUpWinStats(BtlvScu *scu) {
    BtlvScu_SetSubProc(scu, BtlvScu_LevelUpWinStatsProc);
}

BOOL BtlvScu_WaitLevelUpWinStats(BtlvScu *scu) {
    return BtlvScu_RunSubProc(scu);
}

void BtlvScu_StartLevelUpWinClose(BtlvScu *scu) {
    BtlvScu_SetSubProc(scu, BtlvScu_LevelUpWinCloseProc);
}

BOOL BtlvScu_WaitLevelUpWinClose(BtlvScu *scu) {
    return BtlvScu_RunSubProc(scu);
}

// The steps of BtlvScu_LevelUpWinOpenProc: the window's frame and the gains drawn, then the window slid in
enum {
    BTLV_SCU_LEVEL_UP_OPEN_SEQ_OPEN,
    BTLV_SCU_LEVEL_UP_OPEN_SEQ_GAINS,
    BTLV_SCU_LEVEL_UP_OPEN_SEQ_FLUSH,
    BTLV_SCU_LEVEL_UP_OPEN_SEQ_SLIDE_IN,
    BTLV_SCU_LEVEL_UP_OPEN_SEQ_DONE,
};

// Opens the stat window with the gains of the level-up
static BOOL BtlvScu_LevelUpWinOpenProc(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    switch (*seq) {
    case BTLV_SCU_LEVEL_UP_OPEN_SEQ_OPEN:
        GFL_TextRndUpdateColorIndexLUT(1, 9, 12);
        BmpWin_FlushMap(scu->statWin);
        BmpWin_MakeFrameScreen(scu->statWin, scu->statFrameCharOffset, 3);
        GFL_BitmapFill(scu->statBitmap, 0xC);
        GFL_BGSysLoadScr(BmpWin_GetBGIndex(scu->statWin));
        (*seq)++;
        break;
    case BTLV_SCU_LEVEL_UP_OPEN_SEQ_GAINS:
        BtlString_FormatLevelUpGains(scu->stringBuffer, scu->levelUp.hp, scu->levelUp.attack, scu->levelUp.defense,
                                     scu->levelUp.spAttack, scu->levelUp.spDefense, scu->levelUp.speed);
        GFL_TextRendererDrawToBitmap(scu->statBitmap, 0, 0, scu->stringBuffer, scu->font);
        (*seq)++;
        break;
    case BTLV_SCU_LEVEL_UP_OPEN_SEQ_FLUSH:
        BmpWin_FlushChar(scu->statWin);
        (*seq)++;
        break;
    case BTLV_SCU_LEVEL_UP_OPEN_SEQ_SLIDE_IN:
        GFL_BGSysMoveBG(3, BG_MOVE_SET_X, 0);
        GFL_BGSysMoveBG(3, BG_MOVE_SET_Y, 0x100);
        GFL_SndSEPlay(SEQ_SE_MESSAGE);
        (*seq)++;
        break;
    case BTLV_SCU_LEVEL_UP_OPEN_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of BtlvScu_LevelUpWinStatsProc: the new stats drawn over the gains
enum {
    BTLV_SCU_LEVEL_UP_STATS_SEQ_STATS,
    BTLV_SCU_LEVEL_UP_STATS_SEQ_FLUSH,
    BTLV_SCU_LEVEL_UP_STATS_SEQ_DONE,
};

// Shows the new stats in the stat window
static BOOL BtlvScu_LevelUpWinStatsProc(s32 *seq, void *arg) {
    BtlvScu *scu = arg;

    switch (*seq) {
    case BTLV_SCU_LEVEL_UP_STATS_SEQ_STATS:
        BattleMon_GetSrcStats(scu->levelUpMon, &scu->levelUp);
        BtlString_FormatLevelUpStats(scu->stringBuffer, scu->levelUp.hp, scu->levelUp.attack, scu->levelUp.defense,
                                     scu->levelUp.spAttack, scu->levelUp.spDefense, scu->levelUp.speed);
        GFL_BitmapFill(scu->statBitmap, 0xC);
        GFL_TextRendererDrawToBitmap(scu->statBitmap, 0, 0, scu->stringBuffer, scu->font);
        (*seq)++;
        break;
    case BTLV_SCU_LEVEL_UP_STATS_SEQ_FLUSH:
        BmpWin_FlushChar(scu->statWin);
        GFL_SndSEPlay(SEQ_SE_MESSAGE);
        (*seq)++;
        break;
    case BTLV_SCU_LEVEL_UP_STATS_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of BtlvScu_LevelUpWinCloseProc: the window cleared and slid out
enum {
    BTLV_SCU_LEVEL_UP_CLOSE_SEQ_CLEAR,
    BTLV_SCU_LEVEL_UP_CLOSE_SEQ_SLIDE_OUT,
    BTLV_SCU_LEVEL_UP_CLOSE_SEQ_DONE,
};

// Closes the stat window
static BOOL BtlvScu_LevelUpWinCloseProc(s32 *seq, void *arg) {
    BtlvScu *scu = arg;
    int x;
    int y;
    int width;
    int height;
    u8 bg;

    switch (*seq) {
    case BTLV_SCU_LEVEL_UP_CLOSE_SEQ_CLEAR:
        x = BmpWin_GetPosX(scu->statWin) - 1;
        y = BmpWin_GetPosY(scu->statWin) - 1;
        width = BmpWin_GetSizeX(scu->statWin) + 2;
        height = BmpWin_GetSizeY(scu->statWin) + 2;
        bg = BmpWin_GetBGIndex(scu->statWin);
        GFL_BGSysFillScrArea(bg, 0, x, y, width, height, 0);
        GFL_BGSysLoadScr(bg);
        GFL_SndSEPlay(SEQ_SE_MESSAGE);
        (*seq)++;
        break;
    case BTLV_SCU_LEVEL_UP_CLOSE_SEQ_SLIDE_OUT:
        GFL_BGSysMoveBG(3, BG_MOVE_SET_X, -0x90);
        GFL_BGSysMoveBG(3, BG_MOVE_SET_Y, 0);
        (*seq)++;
        break;
    case BTLV_SCU_LEVEL_UP_CLOSE_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

// The color the message window is cleared with: none in some mode of the battle
static u16 BtlvScu_GetClearColor(BtlvScu *scu, u16 color) {
    if (GetStudioMode(scu->mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
        color = 0;
    }
    return color;
}

static void BtlvScu_ClearMsgWin(BtlvScu *scu) {
    GFL_BitmapFill(scu->msgBitmap, BtlvScu_GetClearColor(scu, 0xC));
    BmpWin_FlushChar(scu->msgWin);
}
