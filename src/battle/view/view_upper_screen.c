// The ROM names this file btlv_scu.c.
#include "types.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_string.h"
#include "battle/view/view_core.h"
#include "battle/view/view_timer.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/battle_view_effects.h"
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
// BattleViewUpperScreen_Create through BattleViewUpperScreen_ClearMessageWindow. BattleViewUpperScreen_Create allocates
// it with GFL_HeapAllocate(heapId, 0x180, TRUE, <btlv_scu.c>, 351). Swan has no names for this file; the names are
// ours, from use.

// The states of a BattleViewUpperScreenWindowFade
enum {
    BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOWN,
    BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_HIDING,
    BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_HIDDEN,
    BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOWING,
    BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOW_REQUESTED,
};

// A window faded in and out by the BG1 alpha blend, its coefficients in fx32 (BattleViewUpperScreenWindowFade_Init,
// 021d3718, 021d3748, 021d3798)
typedef struct BattleViewUpperScreenWindowFade {
    BmpWindow *window;             // 0x00
    fx32 ev1;                      // 0x04 the coefficient of the window, 31 shown and 0 hidden
    fx32 ev2;                      // 0x08 the coefficient of the background, 7 shown and 16 hidden
    fx32 ev1Step;                  // 0x0C
    fx32 ev2Step;                  // 0x10
    u8 state;                      // 0x14 a BTLV_SCU_WIN_FADE_*
    u8 frames;                     // 0x15 frames left of the fade, 6 at its start
} BattleViewUpperScreenWindowFade; // size 0x18

// The HP gauge of a battle position (BattleViewUpperScreenGauge_Init, 021d3950, 021d3974, 021d398c)
typedef struct BattleViewUpperScreenGauge {
    BattleMon *mon;                     // 0x00
    BattleViewUpperScreen *upperScreen; // 0x04
    u8 pos;                             // 0x08
    u8 viewPosition;                    // 0x09 BattlePositionToViewPosition of pos
    u8 shown;  // 0x0A set once BattleViewEffect_AddGauge shows it, cleared with BattleViewEffect_DelGauge
    u8 active; // 0x0B the position exists in this battle style
} BattleViewUpperScreenGauge; // size 0x0C

// An ability pop-up, one for each side, on BG2 or BG3 (BattleViewUpperScreen_InitAbilityWins, and 021d3bb4 through
// 021d3f4c)
typedef struct BattleViewUpperScreenAbilityWindow {
    BattleViewUpperScreen *upperScreen; // 0x00
    GFLBitmap *bitmap;                  // 0x04 18x4 characters
    u16 ability;                        // 0x08 GetBattleMonStat(mon, BATTLEMON_ABILITY)
    u8 side;                            // 0x0A the index, 0 or 1, from BattleViewUpperScreen_GetSide
    u8 bg;                              // 0x0B 2, or 3 for side 1
    u8 monId;                           // 0x0C 0x1F while none
    u8 seq;                             // 0x0D
    void *chars;                        // 0x10 the 0x900 bytes of BattleViewUpperScreen.abilityChars for this side
    fx32 scrollX;                       // 0x14
    fx32 scrollStep;                    // 0x18
    u32 charOffset;                     // 0x1C abilityCharOffset + side * 0x48
    u8 timer;                           // 0x20
    u8 count;                           // 0x21 the line drawn, then the blend level
    u8 shown : 1;                       // 0x22 bit 0
    u8 flash : 1; // 0x22 bit 1, the last argument of BattleViewUpperScreenAbilityWindow_StartShow: go on to the palette
                  // flash
} BattleViewUpperScreenAbilityWindow; // size 0x24

struct BattleViewUpperScreen {
    BmpWindow *messageWindow;       // 0x000 BG1
    GFLBitmap *messageBitmap;       // 0x004
    BmpWindow *statWindow;          // 0x008 the level-up stats window, BG3
    GFLBitmap *statBitmap;          // 0x00C
    u32 statFrameCharOffset;        // 0x010 the characters of file 0x1EB, the frame of statWindow
    u32 abilityCharOffset;          // 0x014 the characters of file 0x1E3, the ability pop-ups
    PrintQueue *printQueue;         // 0x018
    PrintWindow printWindow;        // 0x01C PrintWindow_Init(.., msgWin) runs before msgWin exists: window is NULL
    Font *font;                     // 0x024
    Font *smallFont;                // 0x028 the font of the ability pop-ups
    TCBExManager *tcbManager;       // 0x02C
    PrintStream *printStream;       // 0x030
    StringBuf *stringBuffer;        // 0x034 0x400 characters
    StringBuf *abilityStringBuffer; // 0x038 0x180 characters
    StringBuf *lineStringBuffer;    // 0x03C 0x180 characters, a line of abilityStringBuffer
    u8 taskCount;                   // 0x040 tasks of BattleViewUpperScreen_StartChangeMon, 021d35e0, 021d363c, 021d3830
    u8 gaugeShowTaskCount;          // 0x041 tasks of BattleViewUpperScreen_StartMemberIn
    u8 gaugeHideTaskCount;          // 0x042 tasks of BattleViewUpperScreen_StartMemberOut
    u8 padding043[5];               // 0x043 never accessed
    BattleViewUpperScreenGauge gauges[6];              // 0x048 by battle position
    BattleViewUpperScreenAbilityWindow abilityWins[2]; // 0x090 by side
    void *abilityCharFile;             // 0x0D8 the file GFL_G2DIOReadBGNCGR reads, freed with GFL_HeapFree
    NNSG2dCharacterData *abilityChars; // 0x0DC
    BattleViewSubProc subProc;         // 0x0E0
    u8 work[0x40];                     // 0x0F0 the work of the running procedure, one of the types below
    BattleViewCore *core;              // 0x130 only stored
    BattleMainModule *mainModule;      // 0x134
    BattlePokemonCon *pokemonCon;      // 0x138
    HeapID heapId;                     // 0x13C
    u8 printedAtOnce;   // 0x13E set by BattleViewUpperScreen_PrintMessageAtOnce: the window is neither cleared nor
                        //       streamed
    u8 messageSequence; // 0x13F the state of BattleViewUpperScreen_WaitMessage,
                        // BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_DONE when done
    u8 clientId;        // 0x140 only stored
    u8 messageFinished; // 0x141 set when the stream reports PRINT_STREAM_DONE, read and cleared by
                        //       BattleViewUpperScreen_IsMessageFinished
    u32 streamState;    // 0x144 PrintStream_GetState
    u16 waitTimer;      // 0x148
    u16 pageWait;       // 0x14A the wait after a paused page
    u16 endWait;        // 0x14C the wait after the last page
    u8 unk14E;          // 0x14E only cleared, in BattleViewUpperScreen_Create
    u8 encounterStep;   // 0x14F the step through the tables of the encounter procedures
    u8 recordPlay; // 0x150 the argument of BattleViewUpperScreen_StartEncounter, a recorded battle: skip the encounter
    BattleViewUpperScreenWindowFade messageFade; // 0x154
    BattleMon *levelUpMon;                       // 0x16C
    BattleMonLevelUp levelUp; // 0x170 the gains, then the new stats, which BattleMon_GetSrcStats writes over
}; // size 0x180

// The works of the procedures, which cast scu->work

// One mon: BattleViewUpperScreen_EncounterWildSingle (wild single), 021d15f8 (trainer single), 021d215c, 021d26c4
typedef struct BattleViewUpperScreenSingleWork {
    BattleMon *mon;  // 0x00
    u8 pos;          // 0x04 ViewPositionToBattlePosition of viewPosition
    u8 viewPosition; // 0x05
    u8 monId;        // 0x06
    u8 clientId;     // 0x07 of the trainer, or of the player
    u8 opponentId;   // 0x08 GetOpponentClientID(mainModule, playerClientId, 0), the trainer of the message
} BattleViewUpperScreenSingleWork; // size 0x0C

// Two wild mons: BattleViewUpperScreen_EncounterWildDouble, 021d1d64. The arrays are in another order than in
// BattleViewUpperScreenDoubleWork
typedef struct BattleViewUpperScreenWildDoubleWork {
    BattleMon *mons[2];                // 0x00
    u8 monIds[2];                      // 0x08
    u8 pos[2];                         // 0x0A
    u8 viewPosition[2];                // 0x0C
    u8 padding0E;                      // 0x0E never accessed
    u8 clientId;                       // 0x0F
} BattleViewUpperScreenWildDoubleWork; // size 0x10

// Two mons sent out together: BattleViewUpperScreen_StepEnemySendOutDoubleOneTrainer, 021d23d4, 021d2820, 021d29bc
typedef struct BattleViewUpperScreenDoubleWork {
    BattleMon *mons[2];            // 0x00
    u8 pos[2];                     // 0x08
    u8 viewPosition[2];            // 0x0A
    u8 monIds[2];                  // 0x0C
    u8 count;                      // 0x0E of the mons not fainted
    u8 clientId;                   // 0x0F
} BattleViewUpperScreenDoubleWork; // size 0x10

// Three: BattleViewUpperScreen_StepEnemySendOutTriple, 021d2b88
typedef struct BattleViewUpperScreenTripleWork {
    BattleMon *mons[3];            // 0x00
    u8 pos[3];                     // 0x0C
    u8 viewPosition[3];            // 0x0F
    u8 monIds[3];                  // 0x12
    u8 count;                      // 0x15
    u8 clientId;                   // 0x16
} BattleViewUpperScreenTripleWork; // size 0x18

// The sprites of the opposing trainers: BattleViewUpperScreen_StepTwoTrainersAppear uses both,
// BattleViewUpperScreen_StepOneTrainerAppear only viewPosition[1]
typedef struct BattleViewUpperScreenTrainerWork {
    u8 viewPosition[2];
} BattleViewUpperScreenTrainerWork;

// The works of the TCBEx tasks, as GFL_TCBExManagerAddTask sizes them

// BattleViewUpperScreen_StartMemberOut and its task BattleViewUpperScreen_MemberOutTask: an effect, then the gauge
// hidden
typedef struct BattleViewUpperScreenGaugeHideTask {
    BattleViewUpperScreenGauge *gauge; // 0x00
    u16 seq;                           // 0x04
    u16 pos;                           // 0x06
    u16 effect;                        // 0x08 0x26C if BattleViewUpperScreen_StartMemberOut got 0
    u8 *count;                         // 0x0C &scu->gaugeHideTaskCount
} BattleViewUpperScreenGaugeHideTask;  // size 0x10

// BattleViewUpperScreen_StartMemberIn and BattleViewUpperScreen_MemberInTask: the gauge shown once the effect ends
typedef struct BattleViewUpperScreenGaugeShowTask {
    BattleViewUpperScreenGauge *gauge; // 0x00
    u16 seq;                           // 0x04
    u8 *count;                         // 0x08 &scu->gaugeShowTaskCount
} BattleViewUpperScreenGaugeShowTask;  // size 0x0C

// BattleViewUpperScreen_StartChangeMon and BattleViewUpperScreen_ChangeMonTask
typedef struct BattleViewUpperScreenMonTask {
    BattleViewUpperScreen *upperScreen; // 0x00
    u8 pos;                             // 0x04
    u32 viewPosition;                   // 0x08
    s32 seq;                            // 0x0C
    u32 immediate; // 0x10 BattleViewEffect_ChangeSprite at once rather than BattleViewEffect_StartChangeSprite if set
    u8 *count;     // 0x14 &scu->taskCount
} BattleViewUpperScreenMonTask; // size 0x18

// BattleViewUpperScreen_StartTransform, BattleViewUpperScreen_StartChangeForm and their task
// BattleViewUpperScreen_ChangeSpriteTask
typedef struct BattleViewUpperScreenPkmTask {
    BattleViewUpperScreen *upperScreen; // 0x00
    u32 viewPosition;                   // 0x04 the view position whose sprite changes
    PartyPkm *pkm;                      // 0x08
    s32 seq;                            // 0x0C
    u8 padding10;                       // 0x10 never accessed
    u8 immediate; // 0x11 BattleViewEffect_ChangeSprite at once rather than BattleViewEffect_StartChangeSprite if set
    u8 *count;    // 0x14 &scu->taskCount
} BattleViewUpperScreenPkmTask; // size 0x18

// BattleViewUpperScreen_StartMessageWindowHide and BattleViewUpperScreen_MessageWindowHideTask: messageFade hides the
// message window, which is then cleared
typedef struct BattleViewUpperScreenMessageHideTask {
    BattleViewUpperScreen *upperScreen; // 0x00
    s32 seq;                            // 0x04
    u8 *count;                          // 0x08 &scu->taskCount
} BattleViewUpperScreenMessageHideTask; // size 0x0C

// A step of an encounter sequence, run until it returns TRUE
typedef BOOL (*BattleViewUpperScreenEncounterStep)(BattleViewUpperScreen *upperScreen, s32 *seq);

// The index of an ability pop-up, by the side of the battle position, from BattleViewUpperScreen_GetSide. It returns an
// enum, as two returns kept in this order show
typedef enum BattleViewUpperScreenSide {
    BATTLE_VIEW_UPPER_SCREEN_SIDE_PLAYER,
    BATTLE_VIEW_UPPER_SCREEN_SIDE_ENEMY,
} BattleViewUpperScreenSide;

static u16 BattleViewUpperScreen_LoadArcCharsDynamic(BattleViewUpperScreen *upperScreen, u32 arcId, u32 fileId, u32 bg);
static BOOL BattleViewUpperScreen_CheckFadeDone(BattleViewUpperScreen *upperScreen);
static void BattleViewUpperScreen_EncounterFadeIn(s32 wait);
static BOOL BattleViewUpperScreen_EncounterRecordPlay(BattleViewUpperScreen *upperScreen, s32 *seq,
                                                      const u8 *viewPosition, u16 count);
static BOOL BattleViewUpperScreen_EncounterRecordPlaySingle(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_EncounterRecordPlayDouble(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_EncounterRecordPlayTriple(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_EncounterWildSingle(s32 *seq, void *arg);
static u16 BattleViewUpperScreen_GetWildEncounterMessage(BattleViewUpperScreen *upperScreen);
static BOOL BattleViewUpperScreen_EncounterTrainerSingle(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_EncounterCommSingle(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_EncounterWildDouble(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_EncounterWildDoubleMulti(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_EncounterTrainerDouble(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_EncounterTrainerDoubleMulti(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_EncounterCommDouble(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_EncounterCommDoubleMulti(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_EncounterTriple(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_EncounterCommTriple(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_StepWildDoubleAppear(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_StepTrainerAppear(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_StepTrainersAppear(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_StepOneTrainerAppear(BattleViewUpperScreen *upperScreen, s32 *seq, u8 clientId);
static BOOL BattleViewUpperScreen_StepTwoTrainersAppear(BattleViewUpperScreen *upperScreen, s32 *seq, u8 clientId1,
                                                        u8 clientId2);
static BOOL BattleViewUpperScreen_StepEnemySendOutSingle(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_StepEnemySendOutDouble(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_StepEnemySendOutDoubleOneTrainer(BattleViewUpperScreen *upperScreen, s32 *seq,
                                                                   u8 clientId);
static BOOL BattleViewUpperScreen_StepEnemySendOutDoubleTwoTrainers(BattleViewUpperScreen *upperScreen, s32 *seq,
                                                                    u8 clientId1, u8 clientId2);
static BOOL BattleViewUpperScreen_StepEnemySendOutTriple(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_StepPlayerSendOutSingle(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_StepPlayerSendOutDouble(BattleViewUpperScreen *upperScreen, s32 *seq);
static BOOL BattleViewUpperScreen_StepPlayerSendOutDoubleAlone(BattleViewUpperScreen *upperScreen, s32 *seq,
                                                               u8 clientId);
static BOOL BattleViewUpperScreen_StepPlayerSendOutDoubleWithPartner(BattleViewUpperScreen *upperScreen, s32 *seq,
                                                                     u8 clientId, u8 partnerId);
static BOOL BattleViewUpperScreen_StepPlayerSendOutTriple(BattleViewUpperScreen *upperScreen, s32 *seq);
static u16 BattleViewUpperScreen_GetSendOutMessage(BattleViewUpperScreen *upperScreen, u8 count);
static BOOL BattleViewUpperScreen_MoveEffectProc(s32 *seq, void *arg);
static void BattleViewUpperScreen_MemberOutTask(TCBEx *task, void *data);
static void BattleViewUpperScreen_MemberInTask(TCBEx *task, void *data);
static void BattleViewUpperScreen_ChangeMonTask(TCBEx *task, void *data);
static void BattleViewUpperScreen_ChangeSpriteTask(TCBEx *task, void *data);
static void BattleViewUpperScreenWindowFade_Init(BattleViewUpperScreenWindowFade *fade, BmpWindow *window);
static void BattleViewUpperScreenWindowFade_StartHide(BattleViewUpperScreenWindowFade *fade);
static void BattleViewUpperScreenWindowFade_StartShow(BattleViewUpperScreenWindowFade *fade, BOOL keepWindow,
                                                      u32 color);
static BOOL BattleViewUpperScreenWindowFade_Update(BattleViewUpperScreenWindowFade *fade);
static void BattleViewUpperScreen_MessageWindowHideTask(TCBEx *task, void *data);
static void BattleViewUpperScreen_InitGauges(BattleViewUpperScreen *upperScreen);
static void BattleViewUpperScreen_QuitGauges(BattleViewUpperScreen *upperScreen);
static void BattleViewUpperScreenGauge_Init(BattleViewUpperScreenGauge *gauge, BattleViewUpperScreen *upperScreen,
                                            u8 pos);
static void BattleViewUpperScreenGauge_Quit(BattleViewUpperScreenGauge *gauge);
static void BattleViewUpperScreenGauge_Hide(BattleViewUpperScreenGauge *gauge);
static void BattleViewUpperScreenGauge_Show(BattleViewUpperScreenGauge *gauge);
static BattleViewUpperScreenSide BattleViewUpperScreen_GetSide(BattleMainModule *mainModule, u8 pos);
static void BattleViewUpperScreen_InitAbilityWins(BattleViewUpperScreen *upperScreen, u32 charOffset);
static void BattleViewUpperScreen_FreeAbilityWins(BattleViewUpperScreen *upperScreen);
static void BattleViewUpperScreenAbilityWindow_StartShow(BattleViewUpperScreenAbilityWindow *win, u8 pos, BOOL flash);
static BOOL BattleViewUpperScreenAbilityWindow_RunShow(BattleViewUpperScreenAbilityWindow *win);
static void BattleViewUpperScreenAbilityWindow_DrawText(BattleViewUpperScreenAbilityWindow *win);
static void BattleViewUpperScreenAbilityWindow_Hide(BattleViewUpperScreenAbilityWindow *win);
static BOOL BattleViewUpperScreenAbilityWindow_WaitHide(BattleViewUpperScreenAbilityWindow *win);
static void BattleViewUpperScreenAbilityWindow_StartChange(BattleViewUpperScreenAbilityWindow *win, u8 pos);
static BOOL BattleViewUpperScreenAbilityWindow_RunChange(BattleViewUpperScreenAbilityWindow *win);
static void BattleViewUpperScreen_SetupBallGauge(BattleViewUpperScreen *upperScreen, BattleViewBallGaugeParam *status,
                                                 u8 clientId1, u8 clientId2, s32 side);
static BOOL BattleViewUpperScreen_LevelUpWindowOpenProc(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_LevelUpWindowStatsProc(s32 *seq, void *arg);
static BOOL BattleViewUpperScreen_LevelUpWindowCloseProc(s32 *seq, void *arg);
static u16 BattleViewUpperScreen_GetClearColor(BattleViewUpperScreen *upperScreen, u16 color);
static void BattleViewUpperScreen_ClearMessageWindow(BattleViewUpperScreen *upperScreen);

// The view positions whose mons a recorded battle shows at once, by style
static const u8 sSingleViewPosition[] = { 1, 0 };
static const u8 sDoubleViewPosition[] = { 2, 3, 4, 5 };
static const u8 sTripleViewPosition[] = { 2, 3, 4, 5, 6, 7 };

// The steps of the encounter sequences, by BattleViewUpperScreen_StartEncounter's choice. The two-dimensional ones go
// by step, then by the player's client ID. The 12-byte tables are declared in an order that MWCC's size sort lays out
// as the game does
static const BattleViewUpperScreenEncounterStep sDoubleWildMultiSteps[] = {
    BattleViewUpperScreen_StepWildDoubleAppear, BattleViewUpperScreen_StepPlayerSendOutDouble
};
static const BattleViewUpperScreenEncounterStep sDoubleTrainerMultiSteps[] = {
    BattleViewUpperScreen_StepTrainersAppear, BattleViewUpperScreen_StepEnemySendOutDouble,
    BattleViewUpperScreen_StepPlayerSendOutDouble
};
static const BattleViewUpperScreenEncounterStep sTripleSteps[] = { BattleViewUpperScreen_StepTrainerAppear,
                                                                   BattleViewUpperScreen_StepEnemySendOutTriple,
                                                                   BattleViewUpperScreen_StepPlayerSendOutTriple };
static const BattleViewUpperScreenEncounterStep sDoubleTrainerSteps[] = {
    BattleViewUpperScreen_StepTrainerAppear, BattleViewUpperScreen_StepEnemySendOutDouble,
    BattleViewUpperScreen_StepPlayerSendOutDouble
};
static const BattleViewUpperScreenEncounterStep sDoubleCommMultiSteps[] = {
    BattleViewUpperScreen_StepTrainersAppear, BattleViewUpperScreen_StepEnemySendOutDouble,
    BattleViewUpperScreen_StepPlayerSendOutDouble
};
// clang-format off
static const BattleViewUpperScreenEncounterStep sTripleCommSteps[][2] = {
    {BattleViewUpperScreen_StepTrainerAppear, BattleViewUpperScreen_StepTrainerAppear},
    {BattleViewUpperScreen_StepEnemySendOutTriple, BattleViewUpperScreen_StepPlayerSendOutTriple},
    {BattleViewUpperScreen_StepPlayerSendOutTriple, BattleViewUpperScreen_StepEnemySendOutTriple},
};

// clang-format on
// clang-format off
static const BattleViewUpperScreenEncounterStep sSingleCommSteps[][2] = {
    {BattleViewUpperScreen_StepTrainerAppear, BattleViewUpperScreen_StepTrainerAppear},
    {BattleViewUpperScreen_StepEnemySendOutSingle, BattleViewUpperScreen_StepPlayerSendOutSingle},
    {BattleViewUpperScreen_StepPlayerSendOutSingle, BattleViewUpperScreen_StepEnemySendOutSingle},
};

// clang-format on
// clang-format off
static const BattleViewUpperScreenEncounterStep sDoubleCommSteps[][2] = {
    {BattleViewUpperScreen_StepTrainerAppear, BattleViewUpperScreen_StepTrainerAppear},
    {BattleViewUpperScreen_StepEnemySendOutDouble, BattleViewUpperScreen_StepPlayerSendOutDouble},
    {BattleViewUpperScreen_StepPlayerSendOutDouble, BattleViewUpperScreen_StepEnemySendOutDouble},
};

// clang-format on

// The BG setups, declared in the only order found that lays them out as the game does: BG1, BG2, BG3
// BG1, the message window
static const BGSetup sMessageBGSetup = { 0, 0, 0x800, 0, 1, 0, 9, 4, 0x8000, 0, 0, 0, 0 };
// BG2, the ability pop-up of side 0
static const BGSetup sAbilityBG2Setup = { 0x90, 0, 0x1000, 0, 3, 0, 10, 2, 0x8000, 0, 0, 0, 0 };
// BG3, the ability pop-up of side 1 and the level-up stats
static const BGSetup sAbilityBG3Setup = { -0x90, 0, 0x2000, 0, 4, 0, 12, 2, 0x8000, 0, 0, 0, 0 };

static inline void BattleViewUpperScreen_SetSubProc(BattleViewUpperScreen *upperScreen, BattleViewSubProcFn main) {
    upperScreen->subProc.init = NULL;
    upperScreen->subProc.main = main;
    upperScreen->subProc.arg = upperScreen;
    upperScreen->subProc.seq = 0;
}

static inline BOOL BattleViewUpperScreen_RunSubProc(BattleViewUpperScreen *upperScreen) {
    if (upperScreen->subProc.init != NULL) {
        if (upperScreen->subProc.init(&upperScreen->subProc.seq, upperScreen->subProc.arg)) {
            upperScreen->subProc.init = NULL;
            upperScreen->subProc.seq = 0;
        }
        return FALSE;
    }
    if (upperScreen->subProc.main != NULL) {
        if (upperScreen->subProc.main(&upperScreen->subProc.seq, upperScreen->subProc.arg)) {
            upperScreen->subProc.main = NULL;
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

BattleViewUpperScreen *BattleViewUpperScreen_Create(BattleViewCore *core, BattleMainModule *mainModule,
                                                    BattlePokemonCon *pokemonCon, TCBExManager *tcbManager, Font *font,
                                                    Font *smallFont, u8 clientId, HeapID heapId) {
    BattleViewUpperScreen *upperScreen =
        GFL_HeapAllocate(heapId, sizeof(BattleViewUpperScreen), TRUE, "btlv_scu.c", 351);

    upperScreen->core = core;
    upperScreen->mainModule = mainModule;
    upperScreen->pokemonCon = pokemonCon;
    upperScreen->heapId = heapId;
    upperScreen->clientId = clientId;
    upperScreen->font = font;
    upperScreen->smallFont = smallFont;
    upperScreen->recordPlay = FALSE;
    upperScreen->printStream = NULL;
    upperScreen->tcbManager = tcbManager;
    upperScreen->stringBuffer = GFL_StringBufCreate(0x400, heapId);
    upperScreen->abilityStringBuffer = GFL_StringBufCreate(0x180, heapId);
    upperScreen->lineStringBuffer = GFL_StringBufCreate(0x180, heapId);
    upperScreen->unk14E = 0;
    upperScreen->abilityCharFile = NULL;
    upperScreen->printQueue = PrintQueue_CreateDefault(upperScreen->heapId);
    PrintWindow_Init(&upperScreen->printWindow, upperScreen->messageWindow);
    return upperScreen;
}

void BattleViewUpperScreen_Setup(BattleViewUpperScreen *upperScreen) {
    u32 frameChar;
    u16 black;

    GFL_BGSystemCreateBG(1, &sMessageBGSetup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(2, &sAbilityBG2Setup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(3, &sAbilityBG3Setup, BGMODE_TEXT);
    PaletteFade_LoadNCLREx(BattleViewEffect_GetPaletteFade(), 11, 0x165, upperScreen->heapId, 0, 0x20, 0, 0);
    PaletteFade_LoadNCLREx(BattleViewEffect_GetPaletteFade(), 11, 0x1e4, upperScreen->heapId, 0, 0x60, 0x10, 0x10);
    black = 0;
    PaletteFade_LoadData(BattleViewEffect_GetPaletteFade(), &black, 0, 0, sizeof(black));
    GFL_BGSystemFillScriptArea(1, 0, 0, 0, 32, 32, 0x11);
    GFL_BGSystemFillChar(1, 0, 1, 0);
    frameChar = BattleViewUpperScreen_LoadArcCharsDynamic(upperScreen, 11, 0x164, 1);
    upperScreen->abilityCharOffset = BattleViewUpperScreen_LoadArcCharsDynamic(upperScreen, 11, 0x1e3, 3);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_BTLV, 0x1e5, 2, 0, 0, FALSE, upperScreen->heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_BTLV, 0x1e6, 3, 0, 0, FALSE, upperScreen->heapId);
    upperScreen->messageWindow = BmpWindow_CreateDynamic(1, 1, 19, 30, 4, 0, 0);
    upperScreen->messageBitmap = BmpWindow_GetBitmap(upperScreen->messageWindow);
    BmpWindow_FlushMap(upperScreen->messageWindow);
    if (GetStudioMode(upperScreen->mainModule) != BTL_STUDIO_MODE_PLAYBACK) {
        BmpWindow_MakeFrameScreen(upperScreen->messageWindow, frameChar, 0);
    }
    GFL_BitmapFill(upperScreen->messageBitmap, BattleViewUpperScreen_GetClearColor(upperScreen, 12));
    BmpWindow_FlushChar(upperScreen->messageWindow);
    upperScreen->statFrameCharOffset = BattleViewUpperScreen_LoadArcCharsDynamic(upperScreen, 11, 0x1eb, 3);
    upperScreen->statWindow = BmpWindow_CreateDynamic(3, 21, 37, 10, 12, 3, 0);
    upperScreen->statBitmap = BmpWindow_GetBitmap(upperScreen->statWindow);
    BattleViewUpperScreenWindowFade_Init(&upperScreen->messageFade, upperScreen->messageWindow);
    BattleViewUpperScreen_InitGauges(upperScreen);
    BattleViewUpperScreen_InitAbilityWins(upperScreen, upperScreen->abilityCharOffset);
    GFL_BGSystemLoadScript(1);
    GFL_BGSystemLoadScript(2);
    GFL_BGSystemLoadScript(3);
    GFL_BGSystemSetBGEnabled(0, TRUE);
    GFL_BGSystemSetBGEnabled(1, TRUE);
    GFL_BGSystemSetBGEnabled(2, TRUE);
    GFL_BGSystemSetBGEnabled(3, TRUE);
    if (GetStudioMode(upperScreen->mainModule) != BTL_STUDIO_MODE_PLAYBACK) {
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
    } else {
        G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                                  GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                              TRUE);
        G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG1, FALSE);
        GX_SetVisibleWnd(GX_WNDMASK_W0);
        G2_SetWnd0Position(0, 8, 255, 158);
        GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, -8);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    }
}

static u16 BattleViewUpperScreen_LoadArcCharsDynamic(BattleViewUpperScreen *upperScreen, u32 arcId, u32 fileId,
                                                     u32 bg) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(arcId, HEAPID_TAIL(upperScreen->heapId));
    u32 offset = GFL_BGSystemLoadArcNCGRDynamic(arc, fileId, bg, 0, FALSE, HEAPID_TAIL(upperScreen->heapId));

    GFL_ArcToolFree(arc);
    return offset;
}

void BattleViewUpperScreen_Delete(BattleViewUpperScreen *upperScreen) {
    BattleViewUpperScreen_FreeAbilityWins(upperScreen);
    BattleViewUpperScreen_QuitGauges(upperScreen);
    if (upperScreen->statWindow != NULL) {
        BmpWindow_Free(upperScreen->statWindow);
        upperScreen->statWindow = NULL;
    }
    if (upperScreen->messageWindow != NULL) {
        BmpWindow_Free(upperScreen->messageWindow);
        upperScreen->messageWindow = NULL;
    }
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(3);
    if (upperScreen->printQueue != NULL) {
        PrintQueue_Free(upperScreen->printQueue);
        upperScreen->printQueue = NULL;
    }
    if (upperScreen->lineStringBuffer != NULL) {
        GFL_StringBufFree(upperScreen->lineStringBuffer);
        upperScreen->lineStringBuffer = NULL;
    }
    if (upperScreen->abilityStringBuffer != NULL) {
        GFL_StringBufFree(upperScreen->abilityStringBuffer);
        upperScreen->abilityStringBuffer = NULL;
    }
    GFL_StringBufFree(upperScreen->stringBuffer);
    GFL_HeapFree(upperScreen);
}

void BattleViewUpperScreen_RestoreBG3(const BattleViewUpperScreen *upperScreen) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(upperScreen->heapId));

    GFL_BGSystemLoadArcNCGRStatic(arc, 0x1e3, 3, upperScreen->abilityCharOffset, 0, FALSE, upperScreen->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0x1eb, 3, upperScreen->statFrameCharOffset, 0, FALSE, upperScreen->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemClearScript(3);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_BTLV, 0x1e6, 3, 0, 0, FALSE, upperScreen->heapId);
}

static BOOL BattleViewUpperScreen_CheckFadeDone(BattleViewUpperScreen *upperScreen) {
    if (!GFL_FadeIsRunning()) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewUpperScreen_StartEncounter(BattleViewUpperScreen *upperScreen, BOOL recordPlay) {
    u32 type = BattleSetup_GetBattleType(upperScreen->mainModule);

    upperScreen->encounterStep = 0;
    upperScreen->recordPlay = recordPlay;
    switch (BattleSetup_GetBattleStyle(upperScreen->mainModule)) {
    case BTL_STYLE_SINGLE:
        switch (type) {
        case BTL_TYPE_WILD:
        case BTL_TYPE_CAPTURE_DEMO:
        default:
            BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterWildSingle);
            break;
        case BTL_TYPE_TRAINER:
        case BTL_TYPE_FACILITY:
            BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterTrainerSingle);
            break;
        case BTL_TYPE_COMM:
            BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterCommSingle);
            break;
        }
        break;
    case BTL_STYLE_DOUBLE:
        switch (type) {
        case BTL_TYPE_WILD:
            if (!IsMultiMode(upperScreen->mainModule)) {
                BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterWildDouble);
            } else {
                BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterWildDoubleMulti);
            }
            break;
        case BTL_TYPE_COMM:
            if (!IsMultiMode(upperScreen->mainModule)) {
                BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterCommDouble);
            } else {
                BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterCommDoubleMulti);
            }
            break;
        case BTL_TYPE_TRAINER:
        case BTL_TYPE_FACILITY:
            if (!IsMultiMode(upperScreen->mainModule)) {
                BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterTrainerDouble);
            } else {
                BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterTrainerDoubleMulti);
            }
            break;
        }
        break;
    case BTL_STYLE_TRIPLE:
        if (type != BTL_TYPE_COMM) {
            BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterTriple);
        } else {
            BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterCommTriple);
        }
        break;
    case BTL_STYLE_ROTATION:
        if (type != BTL_TYPE_COMM) {
            BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterTriple);
        } else {
            BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_EncounterCommTriple);
        }
        break;
    }
}

BOOL BattleViewUpperScreen_WaitEncounter(BattleViewUpperScreen *upperScreen) {
    return BattleViewUpperScreen_RunSubProc(upperScreen);
}

static void BattleViewUpperScreen_EncounterFadeIn(s32 wait) {
    if (GX_GetMasterBrightness() <= 0) {
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, wait);
    } else {
        GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 16, 0, wait);
    }
}

// The steps of a recorded battle's encounter: show every mon and its gauge at once, then end. Every caller is a
// chapter-skip playback, so the sequence ends at this step; the fade and wait after it are retained dead code.
enum {
    BATTLE_VIEW_UPPER_SCREEN_RECORD_PLAY_SEQUENCE_SHOW_MONS,
    BATTLE_VIEW_UPPER_SCREEN_RECORD_PLAY_SEQUENCE_FADE_IN_OR_DONE,
    BATTLE_VIEW_UPPER_SCREEN_RECORD_PLAY_SEQUENCE_WAIT_EFFECT,
};

// A recorded battle shows the mons and their gauges at once
static BOOL BattleViewUpperScreen_EncounterRecordPlay(BattleViewUpperScreen *upperScreen, s32 *seq,
                                                      const u8 *viewPosition, u16 count) {
    u8 view;
    u8 pos;
    u32 i;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_RECORD_PLAY_SEQUENCE_SHOW_MONS:
        for (i = 0; i < count; i++) {
            view = viewPosition[i];
            pos = ViewPositionToBattlePosition(upperScreen->mainModule, view);
            BattleViewEffect_AddPokemon(
                BattleMon_GetViewSrcData(PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, pos)), view);
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[pos]);
        }
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_RECORD_PLAY_SEQUENCE_FADE_IN_OR_DONE:
        if (upperScreen->recordPlay) {
            return TRUE;
        }
        BattleViewUpperScreen_EncounterFadeIn(-3);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_RECORD_PLAY_SEQUENCE_WAIT_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleViewUpperScreen_EncounterRecordPlaySingle(BattleViewUpperScreen *upperScreen, s32 *seq) {
    return BattleViewUpperScreen_EncounterRecordPlay(upperScreen, seq, sSingleViewPosition,
                                                     NELEMS(sSingleViewPosition));
}

static BOOL BattleViewUpperScreen_EncounterRecordPlayDouble(BattleViewUpperScreen *upperScreen, s32 *seq) {
    return BattleViewUpperScreen_EncounterRecordPlay(upperScreen, seq, sDoubleViewPosition,
                                                     NELEMS(sDoubleViewPosition));
}

static BOOL BattleViewUpperScreen_EncounterRecordPlayTriple(BattleViewUpperScreen *upperScreen, s32 *seq) {
    return BattleViewUpperScreen_EncounterRecordPlay(upperScreen, seq, sTripleViewPosition,
                                                     NELEMS(sTripleViewPosition));
}

// The steps of a wild single encounter: hide the message window and show the wild mon, its message and effect, then
// the player's send-out and the gauge
enum {
    BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_HIDE_MESSAGE_WINDOW,
    BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_SHOW_ENEMY,
    BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_ENEMY_APPEAR,
    BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_ENEMY_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_WAIT_ENEMY_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_PLAYER_EFFECT,
    BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_PLAYER_SEND_OUT,
    BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_WAIT_PLAYER_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE,
    BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_SHOW_GAUGE,
};

// A wild single battle
static BOOL BattleViewUpperScreen_EncounterWildSingle(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;
    BattleViewUpperScreenSingleWork *work = (BattleViewUpperScreenSingleWork *)upperScreen->work;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlaySingle(upperScreen, seq);
    }
    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_HIDE_MESSAGE_WINDOW:
        work->viewPosition = 1;
        work->pos = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition);
        work->mon = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos);
        work->monId = GetMonID(work->mon);
        BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_SHOW_ENEMY:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_ENEMY_APPEAR:
        BattleViewEffect_StartPosition(work->viewPosition, BATTLE_VIEW_EFFECT_WILD_APPEAR);
        BattleViewUpperScreen_EncounterFadeIn(2);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_ENEMY_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleString_FormatStdMessage(upperScreen->stringBuffer,
                                          BattleViewUpperScreen_GetWildEncounterMessage(upperScreen), 1, work->monId);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_WAIT_ENEMY_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos]);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_PLAYER_EFFECT:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            BattleViewEffect_Start(BattleSetup_GetBattleType(upperScreen->mainModule) == BTL_TYPE_CAPTURE_DEMO ? 0x23c
                                                                                                               : 0x232);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_PLAYER_SEND_OUT:
        if (!BattleViewEffect_IsBusy()) {
            work->viewPosition = 0;
            work->pos = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition);
            work->mon = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos);
            work->monId = GetMonID(work->mon);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_SEND_OUT);
            BattleString_FormatStdMessage(upperScreen->stringBuffer, 11, 1, work->monId);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_WAIT_PLAYER_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_SINGLE_SEQUENCE_SHOW_GAUGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos]);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The message that a wild mon appeared, by the battle's type
static u16 BattleViewUpperScreen_GetWildEncounterMessage(BattleViewUpperScreen *upperScreen) {
    if (BattleSetup_IsBattleType(upperScreen->mainModule, BATTLE_SETUP_FLAG_LEGENDARY)) {
        return 6;
    }
    if (BattleSetup_IsBattleType(upperScreen->mainModule, BATTLE_SETUP_FLAG_ROAMING)) {
        return 3;
    }
    if (BattleSetup_IsBattleType(upperScreen->mainModule, BATTLE_SETUP_FLAG_N_POKEMON)) {
        return 200;
    }
    if (BattleSetup_IsBattleType(upperScreen->mainModule, BATTLE_SETUP_FLAG_AMBUSH)) {
        return 4;
    }
    if (BattleSetup_IsBattleType(upperScreen->mainModule, BATTLE_SETUP_FLAG_DREAM)) {
        return 5;
    }
    return 1;
}

// The steps of a trainer single encounter: the trainer, the enemy's ball gauge and mon, then the player's ball gauge
// and mon, and the gauge
enum {
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_SETUP_TRAINER,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_TRAINER_APPEAR,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_TRAINER_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_WAIT_TRAINER_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_SEND_OUT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_SHOW_ENEMY,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_PLAYER_BALL_GAUGE,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_PLAYER_EFFECT,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_PLAYER_SEND_OUT,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_WAIT_PLAYER_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_CLEAR_MESSAGE_WINDOW,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_SHOW_GAUGE,
};

// A trainer single battle
static BOOL BattleViewUpperScreen_EncounterTrainerSingle(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;
    BattleViewUpperScreenSingleWork *work = (BattleViewUpperScreenSingleWork *)upperScreen->work;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlaySingle(upperScreen, seq);
    }
    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_SETUP_TRAINER: {
        u8 pos = ViewPositionToBattlePosition(upperScreen->mainModule, 1);
        u8 clientId = GetClientIDFromPosition(upperScreen->mainModule, pos);

        BattleViewEffect_SetTrainer(GetClientTrainerClass(upperScreen->mainModule, clientId), 9, 0, 0, 0);
        BattleViewEffect_SetPokemonAnimSpeed(9, 0);
        work->viewPosition = 1;
        work->clientId = clientId;
        work->pos = pos;
        work->mon = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos);
        work->monId = GetMonID(work->mon);
        BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
        (*seq)++;
        break;
    }
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_TRAINER_APPEAR:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            BattleViewEffect_StartPosition(work->viewPosition, BATTLE_VIEW_EFFECT_TRAINER_APPEAR);
            BattleViewUpperScreen_EncounterFadeIn(2);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_TRAINER_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewBallGaugeParam balls;

            BattleViewUpperScreen_SetupBallGauge(upperScreen, &balls, work->clientId, 4, 1);
            BattleViewEffect_AddBallGauge(&balls);
            BattleString_FormatStdMessage(upperScreen->stringBuffer, 7, 1, work->clientId);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_WAIT_TRAINER_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewEffect_StartPosition(work->viewPosition, BATTLE_VIEW_EFFECT_TRAINER_ANIMATION_WAIT);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_SEND_OUT_MESSAGE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleString_FormatStdMessage(upperScreen->stringBuffer, 14, 2, 1, work->monId);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_SHOW_ENEMY:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
            BattleViewEffect_StartPosition(work->viewPosition, BATTLE_VIEW_EFFECT_ENEMY_SEND_OUT);
            BattleViewEffect_DelBallGauge(1);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_PLAYER_BALL_GAUGE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleViewBallGaugeParam balls;

            BattleViewUpperScreen_SetupBallGauge(upperScreen, &balls, GetPlayerClientID(upperScreen->mainModule), 4, 0);
            BattleViewEffect_AddBallGauge(&balls);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_PLAYER_EFFECT:
        BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos]);
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_TRAINER_APPEAR);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_PLAYER_SEND_OUT:
        if (!BattleViewEffect_IsBusy() && !BattleViewEffect_IsBallGaugeBusy(0)) {
            work->viewPosition = 0;
            work->pos = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition);
            work->mon = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos);
            work->monId = GetMonID(work->mon);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_SEND_OUT);
            BattleString_FormatStdMessage(upperScreen->stringBuffer, 11, 1, work->monId);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_WAIT_PLAYER_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewEffect_DelBallGauge(0);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_CLEAR_MESSAGE_WINDOW:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            BattleViewUpperScreen_ClearMessageWindow(upperScreen);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_SINGLE_SEQUENCE_SHOW_GAUGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos]);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// A single battle over communication
static BOOL BattleViewUpperScreen_EncounterCommSingle(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlaySingle(upperScreen, seq);
    }
    if (upperScreen->encounterStep < NELEMS(sSingleCommSteps)) {
        if (sSingleCommSteps[upperScreen->encounterStep][GetPlayerClientID(upperScreen->mainModule)](upperScreen,
                                                                                                     seq)) {
            upperScreen->encounterStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

// The steps of a wild double encounter: hide the message window, show both wild mons, their message and effect, then
// the player's send-out and the gauges
enum {
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_SETUP_ENEMIES,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_SHOW_ENEMY_FIRST,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_SHOW_ENEMY_SECOND,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_ENEMY_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_WAIT_ENEMY_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_PLAYER_EFFECT,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_PLAYER_SEND_OUT,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_WAIT_PLAYER_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_DONE,
};

// A wild double battle
static BOOL BattleViewUpperScreen_EncounterWildDouble(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;
    BattleViewUpperScreenWildDoubleWork *work = (BattleViewUpperScreenWildDoubleWork *)upperScreen->work;
    u8 viewPosition;
    u32 i;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlayDouble(upperScreen, seq);
    }
    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_SETUP_ENEMIES:
        viewPosition = GetClientBattlePosition(upperScreen->mainModule, upperScreen->clientId, 0);
        work->pos[0] = GetOpposingPosition(upperScreen->mainModule, viewPosition, 0);
        work->mons[0] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[0]);
        work->monIds[0] = GetMonID(work->mons[0]);
        work->pos[1] = GetOpposingPosition(upperScreen->mainModule, viewPosition, 1);
        work->mons[1] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[1]);
        work->monIds[1] = GetMonID(work->mons[1]);
        BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_SHOW_ENEMY_FIRST:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, work->pos[0]);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), viewPosition);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_SHOW_ENEMY_SECOND:
        if (!BattleViewEffect_IsBusy()) {
            viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, work->pos[1]);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), viewPosition);
            BattleViewEffect_StartPosition(viewPosition, BATTLE_VIEW_EFFECT_WILD_APPEAR);
            BattleViewUpperScreen_EncounterFadeIn(2);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_ENEMY_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleString_FormatStdMessage(upperScreen->stringBuffer, 2, 2, work->monIds[0], work->monIds[1]);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_WAIT_ENEMY_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[0]]);
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[1]]);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_PLAYER_EFFECT:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_TRAINER_APPEAR);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_PLAYER_SEND_OUT:
        if (!BattleViewEffect_IsBusy()) {
            work->viewPosition[0] = 2;
            work->viewPosition[1] = 4;
            work->clientId = GetPlayerClientID(upperScreen->mainModule);
            for (i = 0; i < 2; i++) {
                work->pos[i] = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition[i]);
                work->mons[i] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[i]);
                if (work->mons[i] != NULL) {
                    work->monIds[i] = GetMonID(work->mons[i]);
                }
            }
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_SEND_OUT);
            BattleString_FormatStdMessage(upperScreen->stringBuffer, 12, 2, work->monIds[0], work->monIds[1]);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_WAIT_PLAYER_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[0]]);
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[1]]);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_SEQUENCE_DONE:
        if (!BattleViewEffect_IsBusy()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleViewUpperScreen_EncounterWildDoubleMulti(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlayDouble(upperScreen, seq);
    }
    if (upperScreen->encounterStep < NELEMS(sDoubleWildMultiSteps)) {
        if (sDoubleWildMultiSteps[upperScreen->encounterStep](upperScreen, seq)) {
            upperScreen->encounterStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BattleViewUpperScreen_EncounterTrainerDouble(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlayDouble(upperScreen, seq);
    }
    if (upperScreen->encounterStep < NELEMS(sDoubleTrainerSteps)) {
        if (sDoubleTrainerSteps[upperScreen->encounterStep](upperScreen, seq)) {
            upperScreen->encounterStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BattleViewUpperScreen_EncounterTrainerDoubleMulti(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlayDouble(upperScreen, seq);
    }
    if (upperScreen->encounterStep < NELEMS(sDoubleTrainerMultiSteps)) {
        if (sDoubleTrainerMultiSteps[upperScreen->encounterStep](upperScreen, seq)) {
            upperScreen->encounterStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BattleViewUpperScreen_EncounterCommDouble(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlayDouble(upperScreen, seq);
    }
    if (upperScreen->encounterStep < NELEMS(sDoubleCommSteps)) {
        if (sDoubleCommSteps[upperScreen->encounterStep][GetPlayerClientID(upperScreen->mainModule)](upperScreen,
                                                                                                     seq)) {
            upperScreen->encounterStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BattleViewUpperScreen_EncounterCommDoubleMulti(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlayDouble(upperScreen, seq);
    }
    if (upperScreen->encounterStep < NELEMS(sDoubleCommMultiSteps)) {
        if (sDoubleCommMultiSteps[upperScreen->encounterStep](upperScreen, seq)) {
            upperScreen->encounterStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BattleViewUpperScreen_EncounterTriple(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlayTriple(upperScreen, seq);
    }
    if (upperScreen->encounterStep < NELEMS(sTripleSteps)) {
        if (sTripleSteps[upperScreen->encounterStep](upperScreen, seq)) {
            upperScreen->encounterStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

static BOOL BattleViewUpperScreen_EncounterCommTriple(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    if (upperScreen->recordPlay) {
        return BattleViewUpperScreen_EncounterRecordPlayTriple(upperScreen, seq);
    }
    if (upperScreen->encounterStep < NELEMS(sTripleCommSteps)) {
        if (sTripleCommSteps[upperScreen->encounterStep][GetPlayerClientID(upperScreen->mainModule)](upperScreen,
                                                                                                     seq)) {
            upperScreen->encounterStep++;
            *seq = 0;
        }
        return FALSE;
    }
    return TRUE;
}

// The steps of the wild double encounter of a multi battle, whose two wild mons appear before the player's side does
enum {
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_SETUP_ENEMIES,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_SHOW_ENEMY_FIRST,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_SHOW_ENEMY_SECOND,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_ENEMY_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_WAIT_ENEMY_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE,
};

// The two wild mons of a multi battle's wild double
static BOOL BattleViewUpperScreen_StepWildDoubleAppear(BattleViewUpperScreen *upperScreen, s32 *seq) {
    BattleViewUpperScreenWildDoubleWork *work = (BattleViewUpperScreenWildDoubleWork *)upperScreen->work;
    u8 viewPosition;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_SETUP_ENEMIES:
        viewPosition = GetClientBattlePosition(upperScreen->mainModule, upperScreen->clientId, 0);
        work->pos[0] = GetOpposingPosition(upperScreen->mainModule, viewPosition, 0);
        work->mons[0] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[0]);
        work->monIds[0] = GetMonID(work->mons[0]);
        work->pos[1] = GetOpposingPosition(upperScreen->mainModule, viewPosition, 1);
        work->mons[1] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[1]);
        work->monIds[1] = GetMonID(work->mons[1]);
        BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_SHOW_ENEMY_FIRST:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, work->pos[0]);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), viewPosition);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_SHOW_ENEMY_SECOND:
        if (!BattleViewEffect_IsBusy()) {
            viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, work->pos[1]);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), viewPosition);
            BattleViewEffect_StartPosition(viewPosition, BATTLE_VIEW_EFFECT_WILD_APPEAR);
            BattleViewUpperScreen_EncounterFadeIn(2);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_ENEMY_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleString_FormatStdMessage(upperScreen->stringBuffer, 2, 2, work->monIds[0], work->monIds[1]);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_WAIT_ENEMY_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[0]]);
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[1]]);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WILD_DOUBLE_APPEAR_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleViewUpperScreen_StepTrainerAppear(BattleViewUpperScreen *upperScreen, s32 *seq) {
    return BattleViewUpperScreen_StepOneTrainerAppear(upperScreen, seq,
                                                      GetPlayerOpponentClientID(upperScreen->mainModule, 0));
}

static BOOL BattleViewUpperScreen_StepTrainersAppear(BattleViewUpperScreen *upperScreen, s32 *seq) {
    u8 clientId1 = GetPlayerOpponentClientID(upperScreen->mainModule, 0);
    u8 clientId2 = GetPlayerOpponentClientID(upperScreen->mainModule, 1);

    if (clientId1 != clientId2) {
        return BattleViewUpperScreen_StepTwoTrainersAppear(upperScreen, seq, clientId1, clientId2);
    }
    return BattleViewUpperScreen_StepOneTrainerAppear(upperScreen, seq, clientId1);
}

// The steps of one opposing trainer's appearance: the trainer, the ball gauge and the message
enum {
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_APPEAR_SEQUENCE_SETUP_TRAINER,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_APPEAR_SEQUENCE_TRAINER_APPEAR,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_APPEAR_SEQUENCE_TRAINER_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_APPEAR_SEQUENCE_WAIT_TRAINER_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_TRAINER_APPEAR_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE,
};

// One opposing trainer appears: the trainer sprite, the ball gauge and the message
static BOOL BattleViewUpperScreen_StepOneTrainerAppear(BattleViewUpperScreen *upperScreen, s32 *seq, u8 clientId) {
    BattleViewUpperScreenTrainerWork *work = (BattleViewUpperScreenTrainerWork *)upperScreen->work;
    BattleViewBallGaugeParam balls;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_APPEAR_SEQUENCE_SETUP_TRAINER:
        work->viewPosition[1] = 9;
        BattleViewEffect_SetTrainer(GetClientTrainerClass(upperScreen->mainModule, clientId), work->viewPosition[1], 0,
                                    0, 0);
        BattleViewEffect_SetPokemonAnimSpeed(work->viewPosition[1], 0);
        BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_APPEAR_SEQUENCE_TRAINER_APPEAR:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            BattleViewEffect_StartPosition(work->viewPosition[1], BATTLE_VIEW_EFFECT_TRAINER_APPEAR);
            BattleViewUpperScreen_EncounterFadeIn(2);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_APPEAR_SEQUENCE_TRAINER_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            u32 battleType = BattleSetup_GetBattleType(upperScreen->mainModule);
            u32 message = 7;

            if (battleType == BTL_TYPE_COMM) {
                message = 8;
            }

            BattleViewUpperScreen_SetupBallGauge(upperScreen, &balls, clientId, 4, 1);
            BattleViewEffect_AddBallGauge(&balls);
            BattleString_FormatStdMessage(upperScreen->stringBuffer, message, 1, clientId);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_APPEAR_SEQUENCE_WAIT_TRAINER_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewEffect_StartPosition(work->viewPosition[1], BATTLE_VIEW_EFFECT_TRAINER_ANIMATION_WAIT);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TRAINER_APPEAR_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of two opposing trainers' appearance in a multi battle: the trainers, their ball gauge and message
enum {
    BATTLE_VIEW_UPPER_SCREEN_TWO_TRAINERS_APPEAR_SEQUENCE_SETUP_TRAINERS,
    BATTLE_VIEW_UPPER_SCREEN_TWO_TRAINERS_APPEAR_SEQUENCE_TRAINERS_APPEAR,
    BATTLE_VIEW_UPPER_SCREEN_TWO_TRAINERS_APPEAR_SEQUENCE_TRAINERS_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_TWO_TRAINERS_APPEAR_SEQUENCE_WAIT_TRAINERS_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_TWO_TRAINERS_APPEAR_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE,
};

// Two opposing trainers
static BOOL BattleViewUpperScreen_StepTwoTrainersAppear(BattleViewUpperScreen *upperScreen, s32 *seq, u8 clientId1,
                                                        u8 clientId2) {
    BattleViewUpperScreenTrainerWork *work = (BattleViewUpperScreenTrainerWork *)upperScreen->work;
    BattleViewBallGaugeParam balls;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_TWO_TRAINERS_APPEAR_SEQUENCE_SETUP_TRAINERS:
        work->viewPosition[0] = 11;
        work->viewPosition[1] = 13;
        BattleViewEffect_SetTrainer(GetClientTrainerClass(upperScreen->mainModule, clientId1), work->viewPosition[0], 0,
                                    0, 0);
        BattleViewEffect_SetPokemonAnimSpeed(work->viewPosition[0], 0);
        BattleViewEffect_SetTrainer(GetClientTrainerClass(upperScreen->mainModule, clientId2), work->viewPosition[1], 0,
                                    0, 0);
        BattleViewEffect_SetPokemonAnimSpeed(work->viewPosition[1], 0);
        BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TWO_TRAINERS_APPEAR_SEQUENCE_TRAINERS_APPEAR:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            BattleViewEffect_StartPosition(work->viewPosition[0], BATTLE_VIEW_EFFECT_TRAINER_APPEAR);
            BattleViewUpperScreen_EncounterFadeIn(2);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TWO_TRAINERS_APPEAR_SEQUENCE_TRAINERS_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            u32 battleType = BattleSetup_GetBattleType(upperScreen->mainModule);
            u32 message = 9;

            if (battleType == BTL_TYPE_COMM) {
                message = 10;
            }

            BattleViewUpperScreen_SetupBallGauge(upperScreen, &balls, clientId1, clientId2, 1);
            BattleViewEffect_AddBallGauge(&balls);
            BattleString_FormatStdMessage(upperScreen->stringBuffer, message, 2, clientId1, clientId2);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TWO_TRAINERS_APPEAR_SEQUENCE_WAIT_TRAINERS_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewEffect_StartPosition(work->viewPosition[0], BATTLE_VIEW_EFFECT_TRAINER_ANIMATION_WAIT);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_TWO_TRAINERS_APPEAR_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of the opponent's send-out in a single battle: its message, then the mon and its gauge
enum {
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_SINGLE_SEQUENCE_SEND_OUT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_SINGLE_SEQUENCE_WAIT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_SINGLE_SEQUENCE_SHOW_ENEMY,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_SINGLE_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_SINGLE_SEQUENCE_DONE,
};

// The opponent sends out one mon
static BOOL BattleViewUpperScreen_StepEnemySendOutSingle(BattleViewUpperScreen *upperScreen, s32 *seq) {
    BattleViewUpperScreenSingleWork *work = (BattleViewUpperScreenSingleWork *)upperScreen->work;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_SINGLE_SEQUENCE_SEND_OUT_MESSAGE:
        work->viewPosition = 1;
        work->opponentId = GetOpponentClientID(upperScreen->mainModule, GetPlayerClientID(upperScreen->mainModule), 0);
        work->pos = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition);
        work->mon = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos);
        work->monId = GetMonID(work->mon);
        BattleString_FormatStdMessage(upperScreen->stringBuffer,
                                      BattleViewUpperScreen_GetSendOutMessage(upperScreen, 1), 2, work->opponentId,
                                      work->monId);
        BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_SINGLE_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_SINGLE_SEQUENCE_SHOW_ENEMY:
        BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
        BattleViewEffect_StartPosition(work->viewPosition, BATTLE_VIEW_EFFECT_ENEMY_SEND_OUT);
        BattleViewEffect_DelBallGauge(1);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_SINGLE_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos]);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_SINGLE_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

// The opponents send out two mons, from one trainer or from two
static BOOL BattleViewUpperScreen_StepEnemySendOutDouble(BattleViewUpperScreen *upperScreen, s32 *seq) {
    u8 clientId1 = GetPlayerOpponentClientID(upperScreen->mainModule, 0);
    u8 clientId2 = GetPlayerOpponentClientID(upperScreen->mainModule, 1);

    if (clientId1 != clientId2) {
        return BattleViewUpperScreen_StepEnemySendOutDoubleTwoTrainers(upperScreen, seq, clientId1, clientId2);
    }
    return BattleViewUpperScreen_StepEnemySendOutDoubleOneTrainer(upperScreen, seq, clientId1);
}

// The steps of the send-out of two mons by one opponent: one message for the two, then the mons and their gauges
enum {
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_SEQUENCE_SEND_OUT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_SEQUENCE_WAIT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_SEQUENCE_SHOW_ENEMIES,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_SEQUENCE_DONE,
};

static BOOL BattleViewUpperScreen_StepEnemySendOutDoubleOneTrainer(BattleViewUpperScreen *upperScreen, s32 *seq,
                                                                   u8 clientId) {
    BattleViewUpperScreenDoubleWork *work = (BattleViewUpperScreenDoubleWork *)upperScreen->work;
    u32 i;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_SEQUENCE_SEND_OUT_MESSAGE:
        work->viewPosition[0] = 3;
        work->viewPosition[1] = 5;
        work->clientId = clientId;
        work->count = 0;
        for (i = 0; i < 2; i++) {
            work->pos[i] = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition[i]);
            work->mons[i] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[i]);
            work->monIds[i] = GetMonID(work->mons[i]);
            if (!IsFainted(work->mons[i])) {
                work->count++;
            }
        }
        BattleString_FormatStdMessage(upperScreen->stringBuffer,
                                      BattleViewUpperScreen_GetSendOutMessage(upperScreen, work->count), 3,
                                      work->clientId, work->monIds[0], work->monIds[1]);
        BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_SEQUENCE_SHOW_ENEMIES:
        BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
        if (work->count == 2) {
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
        }
        BattleViewEffect_StartPosition(work->viewPosition[0], BATTLE_VIEW_EFFECT_ENEMY_SEND_OUT);
        BattleViewEffect_DelBallGauge(1);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[0]]);
            if (work->count == 2) {
                BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[1]]);
            }
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of the send-out of one mon by each of two opponents: a message for each, then the mons and their gauges
enum {
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_SEND_OUT_MESSAGE_FIRST,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_WAIT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_SEND_OUT_MESSAGE_SECOND,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_SHOW_ENEMIES,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_DONE,
};

static BOOL BattleViewUpperScreen_StepEnemySendOutDoubleTwoTrainers(BattleViewUpperScreen *upperScreen, s32 *seq,
                                                                    u8 clientId1, u8 clientId2) {
    BattleViewUpperScreenDoubleWork *work = (BattleViewUpperScreenDoubleWork *)upperScreen->work;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_SEND_OUT_MESSAGE_FIRST:
        work->viewPosition[0] = 3;
        work->pos[0] = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition[0]);
        work->mons[0] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[0]);
        work->monIds[0] = GetMonID(work->mons[0]);
        work->viewPosition[1] = 5;
        work->pos[1] = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition[1]);
        work->mons[1] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[1]);
        work->monIds[1] = GetMonID(work->mons[1]);
        BattleString_FormatStdMessage(upperScreen->stringBuffer,
                                      BattleViewUpperScreen_GetSendOutMessage(upperScreen, 1), 2, clientId1,
                                      work->monIds[0]);
        BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_SEND_OUT_MESSAGE_SECOND:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            BattleString_FormatStdMessage(upperScreen->stringBuffer,
                                          BattleViewUpperScreen_GetSendOutMessage(upperScreen, 1), 2, clientId2,
                                          work->monIds[1]);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_SHOW_ENEMIES:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
            BattleViewEffect_StartPosition(work->viewPosition[0], BATTLE_VIEW_EFFECT_ENEMY_SEND_OUT);
            BattleViewEffect_DelBallGauge(1);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[0]]);
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[1]]);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_DOUBLE_TWO_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of the send-out of three mons by the opponents: one message for those not fainted, then the mons and
// their gauges
enum {
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_TRIPLE_SEQUENCE_SEND_OUT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_TRIPLE_SEQUENCE_WAIT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_TRIPLE_SEQUENCE_SHOW_ENEMIES,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_TRIPLE_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE,
    BATTLE_VIEW_UPPER_SCREEN_ENEMY_TRIPLE_SEQUENCE_DONE,
};

// The opponents send out three mons
static BOOL BattleViewUpperScreen_StepEnemySendOutTriple(BattleViewUpperScreen *upperScreen, s32 *seq) {
    BattleViewUpperScreenTripleWork *work = (BattleViewUpperScreenTripleWork *)upperScreen->work;
    u32 i;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_TRIPLE_SEQUENCE_SEND_OUT_MESSAGE:
        work->viewPosition[0] = 3;
        work->viewPosition[1] = 5;
        work->viewPosition[2] = 7;
        work->count = 0;
        work->clientId = GetOpponentClientID(upperScreen->mainModule, GetPlayerClientID(upperScreen->mainModule), 0);
        for (i = 0; i < 3; i++) {
            work->pos[i] = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition[i]);
            work->mons[i] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[i]);
            work->monIds[i] = GetMonID(work->mons[i]);
            if (!IsFainted(work->mons[i])) {
                work->count++;
            }
        }
        BattleString_FormatStdMessage(upperScreen->stringBuffer,
                                      BattleViewUpperScreen_GetSendOutMessage(upperScreen, work->count), 4,
                                      work->clientId, work->monIds[0], work->monIds[1], work->monIds[2]);
        BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_TRIPLE_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_TRIPLE_SEQUENCE_SHOW_ENEMIES:
        BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
        if (work->count > 1) {
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
        }
        if (work->count > 2) {
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[2]), work->viewPosition[2]);
        }
        BattleViewEffect_StartPosition(work->viewPosition[0], BATTLE_VIEW_EFFECT_ENEMY_SEND_OUT);
        BattleViewEffect_DelBallGauge(1);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_TRIPLE_SEQUENCE_WAIT_MESSAGE_WINDOW_HIDE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[0]]);
            if (work->count > 1) {
                BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[1]]);
            }
            if (work->count > 2) {
                BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[2]]);
            }
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ENEMY_TRIPLE_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of the player's send-out in a single battle: the ball gauge and the effect, the message, then the gauge
enum {
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_BALL_GAUGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_START_EFFECT,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_PLAYER_SEND_OUT,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_WAIT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_SHOW_GAUGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_DONE,
};

// The player sends out one mon
static BOOL BattleViewUpperScreen_StepPlayerSendOutSingle(BattleViewUpperScreen *upperScreen, s32 *seq) {
    BattleViewUpperScreenSingleWork *work = (BattleViewUpperScreenSingleWork *)upperScreen->work;
    BattleViewBallGaugeParam balls;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_BALL_GAUGE:
        work->clientId = GetPlayerClientID(upperScreen->mainModule);
        BattleViewUpperScreen_SetupBallGauge(upperScreen, &balls, work->clientId, 4, 0);
        BattleViewEffect_AddBallGauge(&balls);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_START_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_TRAINER_APPEAR);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_PLAYER_SEND_OUT:
        if (!BattleViewEffect_IsBusy() && !BattleViewEffect_IsBallGaugeBusy(0)) {
            work->viewPosition = 0;
            work->clientId = GetPlayerClientID(upperScreen->mainModule);
            work->pos = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition);
            work->mon = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos);
            work->monId = GetMonID(work->mon);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mon), work->viewPosition);
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_SEND_OUT);
            BattleString_FormatStdMessage(upperScreen->stringBuffer, 11, 1, work->monId);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewEffect_DelBallGauge(0);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_SHOW_GAUGE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos]);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_SINGLE_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

// The player sends out two mons, alone or with a partner
static BOOL BattleViewUpperScreen_StepPlayerSendOutDouble(BattleViewUpperScreen *upperScreen, s32 *seq) {
    u8 clientId = GetPlayerClientID(upperScreen->mainModule);
    u8 partnerId = GetPlayerAllyClientID(upperScreen->mainModule);

    if (partnerId == BATTLE_CLIENT_NONE) {
        return BattleViewUpperScreen_StepPlayerSendOutDoubleAlone(upperScreen, seq, clientId);
    }
    return BattleViewUpperScreen_StepPlayerSendOutDoubleWithPartner(upperScreen, seq, clientId, partnerId);
}

// The steps of the player's send-out of two mons alone: the ball gauge and the effect, the message, then the gauges
enum {
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_BALL_GAUGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_START_EFFECT,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_PLAYER_SEND_OUT,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_WAIT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_SHOW_GAUGES,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_DONE,
};

static BOOL BattleViewUpperScreen_StepPlayerSendOutDoubleAlone(BattleViewUpperScreen *upperScreen, s32 *seq,
                                                               u8 clientId) {
    BattleViewUpperScreenDoubleWork *work = (BattleViewUpperScreenDoubleWork *)upperScreen->work;
    u32 i;
    BattleViewBallGaugeParam balls;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_BALL_GAUGE:
        work->clientId = clientId;
        BattleViewUpperScreen_SetupBallGauge(upperScreen, &balls, work->clientId, 4, 0);
        BattleViewEffect_AddBallGauge(&balls);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_START_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_TRAINER_APPEAR);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_PLAYER_SEND_OUT:
        if (!BattleViewEffect_IsBusy() && !BattleViewEffect_IsBallGaugeBusy(0)) {
            u16 message;

            work->viewPosition[0] = 2;
            work->viewPosition[1] = 4;
            work->count = 0;
            work->clientId = GetPlayerClientID(upperScreen->mainModule);
            for (i = 0; i < 2; i++) {
                BattleMon **slot;

                work->pos[i] = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition[i]);
                slot = &work->mons[i];
                *slot = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[i]);
                if (*slot != NULL) {
                    work->monIds[i] = GetMonID(*slot);
                    if (!IsFainted(*slot)) {
                        work->count++;
                    }
                }
            }
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
            if (work->count > 1) {
                BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
            }
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_SEND_OUT);
            message = work->count == 2 ? 12 : 11;
            BattleString_FormatStdMessage(upperScreen->stringBuffer, message, 2, work->monIds[0], work->monIds[1]);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewEffect_DelBallGauge(0);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_SHOW_GAUGES:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[0]]);
            if (work->count > 1) {
                BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[1]]);
            }
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of the player's and a partner's send-out: the ball gauge and the effect, the partner's message, then the
// player's and the gauges
enum {
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_BALL_GAUGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_START_EFFECT,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_SEND_OUT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_WAIT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_PLAYER_SEND_OUT,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_WAIT_PLAYER_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_SHOW_GAUGES,
};

// The player and a partner each send out a mon
static BOOL BattleViewUpperScreen_StepPlayerSendOutDoubleWithPartner(BattleViewUpperScreen *upperScreen, s32 *seq,
                                                                     u8 clientId, u8 partnerId) {
    BattleViewUpperScreenDoubleWork *work = (BattleViewUpperScreenDoubleWork *)upperScreen->work;
    u8 partnerIdx;
    BattleViewBallGaugeParam balls;
    u32 i;
    u8 playerIdx;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_BALL_GAUGE:
        if (clientId < partnerId) {
            BattleViewUpperScreen_SetupBallGauge(upperScreen, &balls, clientId, partnerId, 0);
        } else {
            BattleViewUpperScreen_SetupBallGauge(upperScreen, &balls, partnerId, clientId, 0);
        }
        BattleViewEffect_AddBallGauge(&balls);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_START_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_AND_PARTNER_APPEAR);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_SEND_OUT_MESSAGE:
        if (!BattleViewEffect_IsBusy() && !BattleViewEffect_IsBallGaugeBusy(0)) {
            u16 message;

            work->viewPosition[0] = 2;
            work->viewPosition[1] = 4;
            work->clientId = GetPlayerClientID(upperScreen->mainModule);
            partnerIdx = GetPlayerMultiTrainerIndex(upperScreen->mainModule) ^ 1;
            for (i = 0; i < 2; i++) {
                work->pos[i] = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition[i]);
                work->mons[i] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[i]);
                work->monIds[i] = GetMonID(work->mons[i]);
            }
            message = IsClientNPCTrainer(upperScreen->mainModule, partnerId) ? 14 : 17;
            BattleString_FormatStdMessage(upperScreen->stringBuffer, message, 2, partnerId, work->monIds[partnerIdx]);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewEffect_DelBallGauge(0);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_PLAYER_SEND_OUT:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            playerIdx = GetPlayerMultiTrainerIndex(upperScreen->mainModule);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_SEND_OUT);
            BattleString_FormatStdMessage(upperScreen->stringBuffer, 11, 1, work->monIds[playerIdx]);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_WAIT_PLAYER_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_DOUBLE_PARTNER_SEQUENCE_SHOW_GAUGES:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[0]]);
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[1]]);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of the player's send-out of three mons: the ball gauge and the effect, the message, then the gauges
enum {
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_BALL_GAUGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_START_EFFECT,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_PLAYER_SEND_OUT,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_WAIT_MESSAGE,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_SHOW_GAUGES,
    BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_DONE,
};

// The player sends out three mons
static BOOL BattleViewUpperScreen_StepPlayerSendOutTriple(BattleViewUpperScreen *upperScreen, s32 *seq) {
    BattleViewUpperScreenTripleWork *work = (BattleViewUpperScreenTripleWork *)upperScreen->work;
    u32 i;
    BattleViewBallGaugeParam balls;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_BALL_GAUGE:
        work->clientId = GetPlayerClientID(upperScreen->mainModule);
        BattleViewUpperScreen_SetupBallGauge(upperScreen, &balls, work->clientId, 4, 0);
        BattleViewEffect_AddBallGauge(&balls);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_START_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_TRAINER_APPEAR);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_PLAYER_SEND_OUT:
        if (!BattleViewEffect_IsBusy() && !BattleViewEffect_IsBallGaugeBusy(0)) {
            u16 message;

            work->viewPosition[0] = 2;
            work->viewPosition[1] = 4;
            work->viewPosition[2] = 6;
            work->count = 0;
            work->clientId = GetPlayerClientID(upperScreen->mainModule);
            for (i = 0; i < 3; i++) {
                work->pos[i] = ViewPositionToBattlePosition(upperScreen->mainModule, work->viewPosition[i]);
                work->mons[i] = PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, work->pos[i]);
                work->monIds[i] = GetMonID(work->mons[i]);
                if (!IsFainted(work->mons[i])) {
                    work->count++;
                }
            }
            BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[0]), work->viewPosition[0]);
            if (work->count > 1) {
                BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[1]), work->viewPosition[1]);
            }
            if (work->count > 2) {
                BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(work->mons[2]), work->viewPosition[2]);
            }
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_PLAYER_SEND_OUT);
            if (work->count == 3) {
                message = 13;
            } else {
                message = work->count == 2 ? 12 : 11;
            }
            BattleString_FormatStdMessage(upperScreen->stringBuffer, message, 3, work->monIds[0], work->monIds[1],
                                          work->monIds[2]);
            BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 80, NULL);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewUpperScreen_WaitMessage(upperScreen)) {
            BattleViewEffect_DelBallGauge(0);
            BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_SHOW_GAUGES:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade) && !BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[0]]);
            if (work->count > 1) {
                BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[1]]);
            }
            // The third gauge is tested against 1 too, where BattleViewUpperScreen_StepEnemySendOutTriple tests 2;
            // BattleViewUpperScreenGauge_Show skips a fainted mon either way
            if (work->count > 1) {
                BattleViewUpperScreenGauge_Show(&upperScreen->gauges[work->pos[2]]);
            }
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_PLAYER_TRIPLE_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

// The message of a send-out by the count of mons and the battle type
static u16 BattleViewUpperScreen_GetSendOutMessage(BattleViewUpperScreen *upperScreen, u8 count) {
    switch (BattleSetup_GetBattleType(upperScreen->mainModule)) {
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
void BattleViewUpperScreen_PrintMessageAtOnce(BattleViewUpperScreen *upperScreen, const StringBuf *stringBuffer) {
    u16 color = BattleViewUpperScreen_GetClearColor(upperScreen, 12);

    GFL_BitmapFill(upperScreen->messageBitmap, color);
    GFL_TextRndUpdateColorIndexLUT(1, 9, color);
    GFL_TextRendererDrawToBitmap(upperScreen->messageBitmap, 0, 0, stringBuffer, upperScreen->font);
    BmpWindow_FlushChar(upperScreen->messageWindow);
    upperScreen->messageSequence = 0;
    upperScreen->waitTimer = 0;
    upperScreen->pageWait = 0;
    upperScreen->endWait = 0;
    upperScreen->printedAtOnce = TRUE;
    upperScreen->messageFinished = FALSE;
}

// Starts streaming a message, which BattleViewUpperScreen_WaitMessage runs
void BattleViewUpperScreen_StartMessage(BattleViewUpperScreen *upperScreen, const StringBuf *stringBuffer, u16 wait,
                                        BattleViewMessageCallback callback) {
    u16 color = BattleViewUpperScreen_GetClearColor(upperScreen, 12);

    GFL_BitmapFill(upperScreen->messageBitmap, color);
    GFL_TextRndUpdateColorIndexLUT(1, 9, color);
    upperScreen->printStream = PrintStream_CreateWithCallback(
        upperScreen->messageWindow, 0, 0, stringBuffer, upperScreen->font, GetTextWait(upperScreen->mainModule),
        upperScreen->tcbManager, 0, upperScreen->heapId, color, callback);
    PrintStream_Pause(upperScreen->printStream);
    upperScreen->messageSequence = 0;
    upperScreen->printedAtOnce = FALSE;
    // 0xff is the wait of a message that ends into a choice: 80 frames after each page and none after the last
    if (wait == 0xff) {
        upperScreen->waitTimer = 80;
        upperScreen->endWait = 0;
    } else {
        upperScreen->waitTimer = wait;
        upperScreen->endWait = wait;
    }
    upperScreen->pageWait = upperScreen->waitTimer;
    upperScreen->messageFinished = FALSE;
}

BOOL BattleViewUpperScreen_IsMessageFinished(BattleViewUpperScreen *upperScreen) {
    if (upperScreen->messageFinished) {
        upperScreen->messageFinished = FALSE;
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleViewUpperScreen_WaitMessage: fade the window in, stream the text, wait at a page until the player
// advances it or its wait ends, and at the end until its sound ends
enum {
    BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_START_SHOW,
    BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_SHOW,
    BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_RUN_STREAM,
    BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_PAGE,
    BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_COMM_PAGE,
    BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_NEXT_PAGE,
    BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_END_SE,
    BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_DONE,
};

// Runs the message: fades the window in, streams the text, waits at the pages and at the end
BOOL BattleViewUpperScreen_WaitMessage(BattleViewUpperScreen *upperScreen) {
    switch (upperScreen->messageSequence) {
    case BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_START_SHOW:
        BattleViewUpperScreenWindowFade_StartShow(&upperScreen->messageFade, upperScreen->printedAtOnce,
                                                  BattleViewUpperScreen_GetClearColor(upperScreen, 12));
        upperScreen->messageSequence++;
    case BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_SHOW:
        if (!BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            break;
        }
        if (upperScreen->printedAtOnce) {
            upperScreen->messageSequence = BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_END_SE;
            break;
        }
        if (upperScreen->printStream != NULL) {
            PrintStream_Resume(upperScreen->printStream);
        }
        upperScreen->messageSequence++;
    case BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_RUN_STREAM:
        if (upperScreen->printStream != NULL) {
            if (!GetCommMode(upperScreen->mainModule)) {
                if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
                    if (!PrintStream_IsFast(upperScreen->printStream)) {
                        PrintStream_SetFastWait(upperScreen->printStream, TextSpeed_GetWait(2));
                    }
                } else if (PrintStream_IsFast(upperScreen->printStream)) {
                    PrintStream_ClearFast(upperScreen->printStream);
                }
            }
            upperScreen->streamState = PrintStream_GetState(upperScreen->printStream);
            if (upperScreen->streamState != 0) {
                if (!GetCommMode(upperScreen->mainModule)) {
                    upperScreen->messageSequence = BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_PAGE;
                } else {
                    upperScreen->messageSequence = BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_COMM_PAGE;
                }
                if (upperScreen->streamState == PRINT_STREAM_DONE) {
                    upperScreen->waitTimer = upperScreen->endWait;
                    upperScreen->messageFinished = TRUE;
                }
            }
        } else {
            upperScreen->messageSequence = BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_END_SE;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_PAGE:
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
            upperScreen->waitTimer = 0;
        }
        if (upperScreen->waitTimer != 0) {
            upperScreen->waitTimer--;
        } else {
            upperScreen->messageSequence = BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_NEXT_PAGE;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_COMM_PAGE:
        if (upperScreen->waitTimer != 0) {
            upperScreen->waitTimer--;
        } else {
            upperScreen->messageSequence = BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_NEXT_PAGE;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_NEXT_PAGE:
        if (upperScreen->streamState == PRINT_STREAM_DONE) {
            GFL_TextRndResetColorIndexLUT();
            PrintStream_Delete(upperScreen->printStream);
            upperScreen->printStream = NULL;
            upperScreen->messageSequence = BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_END_SE;
        } else {
            PrintStream_Continue(upperScreen->printStream);
            GFL_SoundSEPlay(0x547);
            upperScreen->messageSequence = BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_RUN_STREAM;
            upperScreen->waitTimer = upperScreen->pageWait;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_WAIT_END_SE:
        if (!GFL_SoundIsPlaying(0x547)) {
            upperScreen->messageSequence = BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_DONE;
            return TRUE;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MESSAGE_SEQUENCE_DONE:
    default:
        return TRUE;
    }
    return FALSE;
}

// Starts the effect of a move. effectParam2 goes to the effect parameter's effectParam2, the effect VM's param2 (its
// second script parameter); no caller sets it
void BattleViewUpperScreen_StartMoveEffect(BattleViewUpperScreen *upperScreen, u8 attackerPosition, u8 targetPosition,
                                           u16 move, s32 moveTarget, u32 variant, u8 effectParam2) {
    BattleViewMoveEffectParam *param = (BattleViewMoveEffectParam *)upperScreen->work;

    param->move = move;
    param->attackerPosition = attackerPosition;
    param->targetPosition = targetPosition;
    param->variant = variant;
    param->effectParam2 = effectParam2;
    param->target = moveTarget;
    BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_MoveEffectProc);
}

// The steps of BattleViewUpperScreen_MoveEffectProc: hide the message window, start the move's effect and wait for it
enum {
    BATTLE_VIEW_UPPER_SCREEN_MOVE_EFFECT_SEQUENCE_HIDE_MESSAGE_WINDOW,
    BATTLE_VIEW_UPPER_SCREEN_MOVE_EFFECT_SEQUENCE_START_MOVE,
    BATTLE_VIEW_UPPER_SCREEN_MOVE_EFFECT_SEQUENCE_WAIT_EFFECT,
};

static BOOL BattleViewUpperScreen_MoveEffectProc(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_MOVE_EFFECT_SEQUENCE_HIDE_MESSAGE_WINDOW:
        BattleViewUpperScreenWindowFade_StartHide(&upperScreen->messageFade);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MOVE_EFFECT_SEQUENCE_START_MOVE:
        if (BattleViewUpperScreenWindowFade_Update(&upperScreen->messageFade)) {
            BattleViewUpperScreen_ClearMessageWindow(upperScreen);
            BattleViewEffect_StartMove((BattleViewMoveEffectParam *)upperScreen->work);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MOVE_EFFECT_SEQUENCE_WAIT_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            GFL_SoundStop();
            (*seq)++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

// Runs the procedure: its init until it returns TRUE, then its main
BOOL BattleViewUpperScreen_WaitMoveEffect(BattleViewUpperScreen *upperScreen) {
    return BattleViewUpperScreen_RunSubProc(upperScreen);
}

void BattleViewUpperScreen_StartDamage(BattleViewUpperScreen *upperScreen, u8 pos, u16 move, BOOL immediate) {
    u32 hp = GetBattleMonStat(PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, pos), BATTLEMON_HP);
    u8 viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, pos);

    if (!immediate) {
        BattleViewEffect_CalculationGaugeHP(viewPosition, hp);
        BattleViewEffect_StartDamage(viewPosition, move);
    } else {
        BattleViewEffect_CalculationGaugeHPAtOnce(viewPosition, hp);
    }
}

BOOL BattleViewUpperScreen_WaitDamage(BattleViewUpperScreen *upperScreen) {
    if ((BattleViewEffect_IsBusy() | BattleViewEffect_CheckExecuteGauge()) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewUpperScreen_StartDamageEffect(BattleViewUpperScreen *upperScreen, u8 pos, u16 move) {
    BattleViewEffect_StartDamage(BattlePositionToViewPosition(upperScreen->mainModule, pos), move);
}

BOOL BattleViewUpperScreen_WaitDamageEffect(BattleViewUpperScreen *upperScreen) {
    if (!BattleViewEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewUpperScreen_StartFaint(BattleViewUpperScreen *upperScreen, u8 pos, BOOL immediate) {
    u8 viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, pos);

    BattleViewEffect_DelGauge(viewPosition);
    if (!immediate) {
        BattleViewEffect_StartEffect23B(viewPosition);
    } else {
        BattleViewEffect_DelPokemon(viewPosition);
    }
}

BOOL BattleViewUpperScreen_WaitFaint(BattleViewUpperScreen *upperScreen) {
    if (!BattleViewEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

// Shows a mon and its gauge
void BattleViewUpperScreen_ShowMon(BattleViewUpperScreen *upperScreen, u8 pos) {
    u8 viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, pos);

    BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, pos)),
                                viewPosition);
    BattleViewUpperScreenGauge_Show(&upperScreen->gauges[pos]);
}

BOOL BattleViewUpperScreen_WaitShowMon(BattleViewUpperScreen *upperScreen) {
    if (!BattleViewEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewUpperScreen_StartMemberOut(BattleViewUpperScreen *upperScreen, u8 pos, u16 effect, BOOL immediate) {
    BattleViewUpperScreenGaugeHideTask *work;

    if (immediate || effect == 0) {
        BattleViewEffect_DelGauge(pos);
        BattleViewEffect_DelPokemon(pos);
    } else {
        work = GFL_TCBExGetData(GFL_TCBExManagerAddTask(upperScreen->tcbManager, BattleViewUpperScreen_MemberOutTask,
                                                        sizeof(BattleViewUpperScreenGaugeHideTask), 1));
        work->pos = pos;
        work->gauge = &upperScreen->gauges[pos];
        work->count = &upperScreen->gaugeHideTaskCount;
        // Never true here, since an effect of 0 hides the gauge at once
        if (effect == 0) {
            effect = 0x26C;
        }
        work->effect = effect;
        work->seq = 0;
        (*work->count)++;
    }
}

BOOL BattleViewUpperScreen_WaitMemberOut(BattleViewUpperScreen *upperScreen) {
    if (upperScreen->gaugeHideTaskCount == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleViewUpperScreen_MemberOutTask: the effect, then the gauge and the mon hidden
enum {
    BATTLE_VIEW_UPPER_SCREEN_MEMBER_OUT_SEQUENCE_START_EFFECT,
    BATTLE_VIEW_UPPER_SCREEN_MEMBER_OUT_SEQUENCE_HIDE,
    BATTLE_VIEW_UPPER_SCREEN_MEMBER_OUT_SEQUENCE_END,
};

static void BattleViewUpperScreen_MemberOutTask(TCBEx *task, void *data) {
    BattleViewUpperScreenGaugeHideTask *work = data;

    switch (work->seq) {
    case BATTLE_VIEW_UPPER_SCREEN_MEMBER_OUT_SEQUENCE_START_EFFECT:
        BattleViewEffect_StartPosition(work->pos, work->effect);
        work->seq++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MEMBER_OUT_SEQUENCE_HIDE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewEffect_DelGauge(work->pos);
            BattleViewEffect_DelPokemon(work->pos);
            work->seq++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MEMBER_OUT_SEQUENCE_END:
        (*work->count)--;
        GFL_TCBExRequestEnd(task);
        break;
    }
}

void BattleViewUpperScreen_StartMemberIn(BattleViewUpperScreen *upperScreen, u8 pos, u8 clientId, u8 slot,
                                         BOOL noEffect) {
    BattleViewUpperScreenGaugeShowTask *work;
    BattleMon *mon;
    u8 viewPosition;

    work = GFL_TCBExGetData(GFL_TCBExManagerAddTask(upperScreen->tcbManager, BattleViewUpperScreen_MemberInTask,
                                                    sizeof(BattleViewUpperScreenGaugeShowTask), 1));
    work->gauge = &upperScreen->gauges[pos];
    work->count = &upperScreen->gaugeShowTaskCount;
    work->seq = 0;
    (*work->count)++;
    mon = GetClientMonData(upperScreen->pokemonCon, clientId, slot);
    viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, pos);
    BattleViewEffect_AddPokemon(BattleMon_GetViewSrcData(mon), viewPosition);
    if (!noEffect) {
        BattleViewEffect_StartPosition(viewPosition, 0x26D);
    }
}

BOOL BattleViewUpperScreen_WaitMemberIn(BattleViewUpperScreen *upperScreen) {
    if (upperScreen->gaugeShowTaskCount == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleViewUpperScreen_MemberInTask: the gauge shown once the mon's effect ends
enum {
    BATTLE_VIEW_UPPER_SCREEN_MEMBER_IN_SEQUENCE_SHOW_GAUGE,
    BATTLE_VIEW_UPPER_SCREEN_MEMBER_IN_SEQUENCE_END,
};

static void BattleViewUpperScreen_MemberInTask(TCBEx *task, void *data) {
    BattleViewUpperScreenGaugeShowTask *work = data;

    switch (work->seq) {
    case BATTLE_VIEW_UPPER_SCREEN_MEMBER_IN_SEQUENCE_SHOW_GAUGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewUpperScreenGauge_Show(work->gauge);
            work->seq++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MEMBER_IN_SEQUENCE_END:
        (*work->count)--;
        GFL_TCBExRequestEnd(task);
        break;
    }
}

void BattleViewUpperScreen_StartGaugeHP(BattleViewUpperScreen *upperScreen, u8 pos, BOOL immediate) {
    u32 hp = GetBattleMonStat(PokemonCon_GetPositionMonInner(upperScreen->pokemonCon, pos), BATTLEMON_HP);
    u8 viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, pos);

    if (immediate) {
        BattleViewEffect_CalculationGaugeHPAtOnce(viewPosition, hp);
    } else {
        BattleViewEffect_CalculationGaugeHP(viewPosition, hp);
    }
}

BOOL BattleViewUpperScreen_WaitGaugeHP(BattleViewUpperScreen *upperScreen) {
    if (!BattleViewEffect_CheckExecuteGauge()) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewUpperScreen_HideGaugePair(BattleViewUpperScreen *upperScreen, u8 position1, u8 pos2) {
    BattleViewUpperScreenGauge_Hide(&upperScreen->gauges[position1]);
    BattleViewUpperScreenGauge_Hide(&upperScreen->gauges[pos2]);
    BattleViewEffect_SetNoPinchBgm(1);
}

BOOL BattleViewUpperScreen_ShowGaugePair(BattleViewUpperScreen *upperScreen, u8 position1, u8 pos2) {
    BattleViewUpperScreenGauge_Show(&upperScreen->gauges[position1]);
    BattleViewUpperScreenGauge_Show(&upperScreen->gauges[pos2]);
    BattleViewEffect_SetNoPinchBgm(0);
    return TRUE;
}

void BattleViewUpperScreen_HideGauge(BattleViewUpperScreen *upperScreen, u8 pos) {
    BattleViewUpperScreenGauge_Hide(&upperScreen->gauges[pos]);
    BattleViewEffect_SetNoPinchBgm(1);
}

BOOL BattleViewUpperScreen_ShowGauge(BattleViewUpperScreen *upperScreen, u8 pos) {
    BattleViewUpperScreenGauge_Show(&upperScreen->gauges[pos]);
    BattleViewEffect_SetNoPinchBgm(0);
    return TRUE;
}

void BattleViewUpperScreen_StartPositionCueEffect(BattleViewUpperScreen *upperScreen, u8 viewPosition) {
    BattleViewEffect_StartPosition(viewPosition, 0x25F);
}

BOOL BattleViewUpperScreen_IsPositionCueEffectDone(BattleViewUpperScreen *upperScreen, u8 viewPosition) {
    if (!BattleViewEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewUpperScreen_StartChangeMon(BattleViewUpperScreen *upperScreen, u8 pos, u32 immediate) {
    BattleViewUpperScreenMonTask *work;

    // BATTLE_POSITION_MAX stands for no position here
    if (pos != BATTLE_POSITION_MAX) {
        work = GFL_TCBExGetData(GFL_TCBExManagerAddTask(upperScreen->tcbManager, BattleViewUpperScreen_ChangeMonTask,
                                                        sizeof(BattleViewUpperScreenMonTask), 1));
        work->upperScreen = upperScreen;
        work->pos = pos;
        work->immediate = immediate;
        work->viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, pos);
        work->count = &upperScreen->taskCount;
        work->seq = 0;
        (*work->count)++;
    }
}

BOOL BattleViewUpperScreen_WaitChangeMon(BattleViewUpperScreen *upperScreen) {
    if (upperScreen->taskCount == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleViewUpperScreen_ChangeMonTask: the sprite changed, then its gauge added
enum {
    BATTLE_VIEW_UPPER_SCREEN_CHANGE_MON_SEQUENCE_CHANGE_SPRITE,
    BATTLE_VIEW_UPPER_SCREEN_CHANGE_MON_SEQUENCE_ADD_GAUGE,
};

static void BattleViewUpperScreen_ChangeMonTask(TCBEx *task, void *data) {
    BattleViewUpperScreenMonTask *work = data;
    PartyPkm *pkm;

    switch (work->seq) {
    case BATTLE_VIEW_UPPER_SCREEN_CHANGE_MON_SEQUENCE_CHANGE_SPRITE:
        pkm = GetSrcData(PokemonCon_GetPositionMonInner(work->upperScreen->pokemonCon, work->pos));
        if (!work->immediate) {
            BattleViewEffect_StartChangeSprite(pkm, work->viewPosition);
        } else {
            BattleViewEffect_ChangeSprite(pkm, work->viewPosition);
        }
        BattleViewEffect_DelGauge(work->viewPosition);
        work->seq++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_CHANGE_MON_SEQUENCE_ADD_GAUGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewEffect_AddGauge(work->upperScreen->mainModule,
                                      PokemonCon_GetPositionMonInner(work->upperScreen->pokemonCon, work->pos),
                                      work->viewPosition);
            (*work->count)--;
            GFL_TCBExRequestEnd(task);
        }
        break;
    }
}

void BattleViewUpperScreen_StartTransform(BattleViewUpperScreen *upperScreen, u32 viewPosition, u32 targetViewPosition,
                                          BOOL immediate) {
    BattleViewUpperScreenPkmTask *work;

    work = GFL_TCBExGetData(GFL_TCBExManagerAddTask(upperScreen->tcbManager, BattleViewUpperScreen_ChangeSpriteTask,
                                                    sizeof(BattleViewUpperScreenPkmTask), 1));
    work->pkm = GetSrcData(PokemonCon_GetPositionMonInner(
        upperScreen->pokemonCon, ViewPositionToBattlePosition(upperScreen->mainModule, targetViewPosition)));
    work->upperScreen = upperScreen;
    work->viewPosition = viewPosition;
    work->count = &upperScreen->taskCount;
    work->immediate = immediate;
    work->seq = 0;
    (*work->count)++;
}

void BattleViewUpperScreen_StartChangeForm(BattleViewUpperScreen *upperScreen, u32 viewPosition, BOOL immediate) {
    BattleViewUpperScreenPkmTask *work;

    work = GFL_TCBExGetData(GFL_TCBExManagerAddTask(upperScreen->tcbManager, BattleViewUpperScreen_ChangeSpriteTask,
                                                    sizeof(BattleViewUpperScreenPkmTask), 1));
    work->pkm = GetSrcData(PokemonCon_GetPositionMonInner(
        upperScreen->pokemonCon, ViewPositionToBattlePosition(upperScreen->mainModule, viewPosition)));
    work->upperScreen = upperScreen;
    work->viewPosition = viewPosition;
    work->count = &upperScreen->taskCount;
    work->immediate = immediate;
    work->seq = 0;
    (*work->count)++;
}

BOOL BattleViewUpperScreen_WaitChangeSprite(BattleViewUpperScreen *upperScreen) {
    if (upperScreen->taskCount == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleViewUpperScreen_ChangeSpriteTask: the sprite changed and waited for
enum {
    BATTLE_VIEW_UPPER_SCREEN_CHANGE_SPRITE_SEQUENCE_CHANGE,
    BATTLE_VIEW_UPPER_SCREEN_CHANGE_SPRITE_SEQUENCE_END,
};

static void BattleViewUpperScreen_ChangeSpriteTask(TCBEx *task, void *data) {
    BattleViewUpperScreenPkmTask *work = data;

    switch (work->seq) {
    case BATTLE_VIEW_UPPER_SCREEN_CHANGE_SPRITE_SEQUENCE_CHANGE:
        if (!work->immediate) {
            BattleViewEffect_StartChangeSprite(work->pkm, work->viewPosition);
        } else {
            BattleViewEffect_ChangeSprite(work->pkm, work->viewPosition);
        }
        work->seq++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_CHANGE_SPRITE_SEQUENCE_END:
        if (!BattleViewEffect_IsBusy()) {
            (*work->count)--;
            GFL_TCBExRequestEnd(task);
        }
        break;
    }
}

#define WINDOW_FADE_PLANES                                                                                             \
    (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ |               \
     GX_BLEND_PLANEMASK_BD)

static void BattleViewUpperScreenWindowFade_Init(BattleViewUpperScreenWindowFade *fade, BmpWindow *window) {
    fade->window = window;
    fade->state = BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOWN;
    fade->ev1 = FX32_CONST(31);
    fade->ev2 = FX32_CONST(7);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, WINDOW_FADE_PLANES, 31, 7);
}

static void BattleViewUpperScreenWindowFade_StartHide(BattleViewUpperScreenWindowFade *fade) {
    if (fade->state == BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOWN ||
        fade->state == BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOWING) {
        fade->ev1 = FX32_CONST(31);
        fade->ev2 = FX32_CONST(7);
        fade->ev1Step = -FX32_CONST(31) / 6;
        fade->ev2Step = FX32_CONST(9) / 6;
        fade->frames = 6;
        fade->state = BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_HIDING;
    }
}

static void BattleViewUpperScreenWindowFade_StartShow(BattleViewUpperScreenWindowFade *fade, BOOL keepWindow,
                                                      u32 color) {
    if (fade->state == BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_HIDING ||
        fade->state == BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_HIDDEN) {
        if (!keepWindow) {
            GFL_BitmapFill(BmpWindow_GetBitmap(fade->window), color);
            BmpWindow_FlushChar(fade->window);
        }
        fade->ev1 = 0;
        fade->ev2 = FX32_CONST(16);
        fade->ev1Step = FX32_CONST(31) / 6;
        fade->ev2Step = -FX32_CONST(9) / 6;
        fade->frames = 6;
        fade->state = BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOW_REQUESTED;
    }
}

static BOOL BattleViewUpperScreenWindowFade_Update(BattleViewUpperScreenWindowFade *fade) {
    switch (fade->state) {
    case BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_HIDDEN:
        return TRUE;
    case BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOWN:
        return TRUE;
    case BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOW_REQUESTED:
        fade->state = BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOWING;
        return FALSE;
    case BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOWING:
        if (fade->frames != 0) {
            fade->ev1 += fade->ev1Step;
            fade->ev2 += fade->ev2Step;
            fade->frames--;
        } else {
            fade->ev1 = FX32_CONST(31);
            fade->ev2 = FX32_CONST(7);
            fade->state = BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_SHOWN;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_HIDING:
        if (fade->frames != 0) {
            fade->ev1 += fade->ev1Step;
            fade->ev2 += fade->ev2Step;
            fade->frames--;
        } else {
            fade->ev1 = 0;
            fade->ev2 = FX32_CONST(16);
            fade->state = BATTLE_VIEW_UPPER_SCREEN_WINDOW_FADE_HIDDEN;
        }
        break;
    }
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, WINDOW_FADE_PLANES, (u8)FX_Whole(fade->ev1),
                       (u8)FX_Whole(fade->ev2));
    return FALSE;
}

void BattleViewUpperScreen_StartMessageWindowHide(BattleViewUpperScreen *upperScreen) {
    BattleViewUpperScreenMessageHideTask *work;

    work =
        GFL_TCBExGetData(GFL_TCBExManagerAddTask(upperScreen->tcbManager, BattleViewUpperScreen_MessageWindowHideTask,
                                                 sizeof(BattleViewUpperScreenMessageHideTask), 1));
    work->upperScreen = upperScreen;
    work->count = &upperScreen->taskCount;
    work->seq = 0;
    (*work->count)++;
}

BOOL BattleViewUpperScreen_WaitMessageWindowHide(BattleViewUpperScreen *upperScreen) {
    if (upperScreen->taskCount == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleViewUpperScreen_MessageWindowHideTask: the message window hidden, then cleared
enum {
    BATTLE_VIEW_UPPER_SCREEN_MESSAGE_WINDOW_HIDE_SEQUENCE_HIDE,
    BATTLE_VIEW_UPPER_SCREEN_MESSAGE_WINDOW_HIDE_SEQUENCE_END,
};

static void BattleViewUpperScreen_MessageWindowHideTask(TCBEx *task, void *data) {
    BattleViewUpperScreenMessageHideTask *work = data;

    switch (work->seq) {
    case BATTLE_VIEW_UPPER_SCREEN_MESSAGE_WINDOW_HIDE_SEQUENCE_HIDE:
        BattleViewUpperScreenWindowFade_StartHide(&work->upperScreen->messageFade);
        work->seq++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_MESSAGE_WINDOW_HIDE_SEQUENCE_END:
        if (BattleViewUpperScreenWindowFade_Update(&work->upperScreen->messageFade)) {
            BattleViewUpperScreen_ClearMessageWindow(work->upperScreen);
            (*work->count)--;
            GFL_TCBExRequestEnd(task);
        }
        break;
    }
}

static void BattleViewUpperScreen_InitGauges(BattleViewUpperScreen *upperScreen) {
    u32 i;
    u32 max;

#ifdef BUGFIX
    for (i = 0; i < BATTLE_POSITION_MAX; i++) {
#else
    // BUG: clears one gauge too many, writing over the start of abilityWins[0]
    for (i = 0; i <= BATTLE_POSITION_MAX; i++) {
#endif
        upperScreen->gauges[i].active = FALSE;
        upperScreen->gauges[i].mon = NULL;
    }
    if (BattleSetup_GetBattleStyle(upperScreen->mainModule) != BTL_STYLE_ROTATION) {
        max = GetValidPositionMax(upperScreen->mainModule);
    } else {
        max = 5;
    }
    for (i = 0; i <= max; i++) {
        BattleViewUpperScreenGauge_Init(&upperScreen->gauges[i], upperScreen, i);
    }
}

static void BattleViewUpperScreen_QuitGauges(BattleViewUpperScreen *upperScreen) {
    u32 i;

    for (i = 0; i < BATTLE_POSITION_MAX; i++) {
        BattleViewUpperScreenGauge_Quit(&upperScreen->gauges[i]);
    }
}

static void BattleViewUpperScreenGauge_Init(BattleViewUpperScreenGauge *gauge, BattleViewUpperScreen *upperScreen,
                                            u8 pos) {
    gauge->pos = pos;
    gauge->viewPosition = BattlePositionToViewPosition(upperScreen->mainModule, pos);
    gauge->upperScreen = upperScreen;
    gauge->shown = FALSE;
    gauge->active = TRUE;
    gauge->mon = NULL;
}

static void BattleViewUpperScreenGauge_Quit(BattleViewUpperScreenGauge *gauge) {
    if (gauge->active) {
        if (gauge->shown) {
            BattleViewEffect_DelGauge(gauge->viewPosition);
            gauge->shown = FALSE;
        }
        gauge->mon = NULL;
        gauge->active = FALSE;
    }
}

static void BattleViewUpperScreenGauge_Hide(BattleViewUpperScreenGauge *gauge) {
    if (gauge->shown) {
        BattleViewEffect_DelGauge(gauge->viewPosition);
        gauge->shown = FALSE;
    }
}

static void BattleViewUpperScreenGauge_Show(BattleViewUpperScreenGauge *gauge) {
    if (gauge->active) {
        gauge->mon = PokemonCon_GetPositionMonInner(gauge->upperScreen->pokemonCon, gauge->pos);
        if (!IsFainted(gauge->mon)) {
            BattleViewEffect_AddGauge(gauge->upperScreen->mainModule, gauge->mon, gauge->viewPosition);
            gauge->shown = TRUE;
        }
    }
}

static BattleViewUpperScreenSide BattleViewUpperScreen_GetSide(BattleMainModule *mainModule, u8 pos) {
    if (IsPlayerSide(mainModule, GetPositionSide(pos))) {
        return BATTLE_VIEW_UPPER_SCREEN_SIDE_PLAYER;
    }
    return BATTLE_VIEW_UPPER_SCREEN_SIDE_ENEMY;
}

void BattleViewUpperScreen_StartAbilityWindowShow(BattleViewUpperScreen *upperScreen, u8 pos, BOOL flash) {
    BattleViewUpperScreenSide side = BattleViewUpperScreen_GetSide(upperScreen->mainModule, pos);

    if (side == BATTLE_VIEW_UPPER_SCREEN_SIDE_PLAYER) {
        BattleViewEffect_SetTimerVisible(BATTLE_VIEW_TIMER_BATTLE, 0, 0);
    }
    BattleViewEffect_ClearVoices();
    BattleViewUpperScreenAbilityWindow_StartShow(&upperScreen->abilityWins[side], pos, flash);
}

BOOL BattleViewUpperScreen_WaitAbilityWindowShow(BattleViewUpperScreen *upperScreen, u8 pos) {
    return BattleViewUpperScreenAbilityWindow_RunShow(
        &upperScreen->abilityWins[BattleViewUpperScreen_GetSide(upperScreen->mainModule, pos)]);
}

void BattleViewUpperScreen_StartAbilityWindowHide(BattleViewUpperScreen *upperScreen, u8 pos) {
    u8 side = BattleViewUpperScreen_GetSide(upperScreen->mainModule, pos);

    BattleViewUpperScreenAbilityWindow_Hide(&upperScreen->abilityWins[side]);
    if (side == BATTLE_VIEW_UPPER_SCREEN_SIDE_PLAYER) {
        BattleViewEffect_SetTimerVisible(BATTLE_VIEW_TIMER_BATTLE, 1, 0);
    }
}

BOOL BattleViewUpperScreen_WaitAbilityWindowHide(BattleViewUpperScreen *upperScreen, u8 pos) {
    u8 side = BattleViewUpperScreen_GetSide(upperScreen->mainModule, pos);

    return BattleViewUpperScreenAbilityWindow_WaitHide(&upperScreen->abilityWins[side]);
}

void BattleViewUpperScreen_StartAbilityWindowChange(BattleViewUpperScreen *upperScreen, u8 pos) {
    BattleViewUpperScreenAbilityWindow_StartChange(
        &upperScreen->abilityWins[BattleViewUpperScreen_GetSide(upperScreen->mainModule, pos)], pos);
}

BOOL BattleViewUpperScreen_WaitAbilityWindowChange(BattleViewUpperScreen *upperScreen, u8 pos) {
    return BattleViewUpperScreenAbilityWindow_RunChange(
        &upperScreen->abilityWins[BattleViewUpperScreen_GetSide(upperScreen->mainModule, pos)]);
}

static void BattleViewUpperScreen_InitAbilityWins(BattleViewUpperScreen *upperScreen, u32 charOffset) {
    u32 i;

    upperScreen->abilityCharFile =
        GFL_G2DIOReadBGNCGR(ARCID_BTLV, 0x1E3, FALSE, &upperScreen->abilityChars, upperScreen->heapId);
    for (i = 0; i < 2; i++) {
        upperScreen->abilityWins[i].upperScreen = upperScreen;
        upperScreen->abilityWins[i].side = i;
        upperScreen->abilityWins[i].bg = i == BATTLE_VIEW_UPPER_SCREEN_SIDE_PLAYER ? 2 : 3;
        upperScreen->abilityWins[i].chars = (u8 *)upperScreen->abilityChars->pRawData + i * 0x900;
        upperScreen->abilityWins[i].bitmap = GFL_BitmapCreate(18, 4, 0x20, upperScreen->heapId);
        upperScreen->abilityWins[i].ability = 0;
        upperScreen->abilityWins[i].monId = 0x1F;
        upperScreen->abilityWins[i].charOffset = charOffset + i * 0x48;
        upperScreen->abilityWins[i].shown = FALSE;
    }
}

static void BattleViewUpperScreen_FreeAbilityWins(BattleViewUpperScreen *upperScreen) {
    u32 i;

    for (i = 0; i < 2; i++) {
        if (upperScreen->abilityWins[i].bitmap != NULL) {
            GFL_BitmapFree(upperScreen->abilityWins[i].bitmap);
            upperScreen->abilityWins[i].bitmap = NULL;
        }
    }
    if (upperScreen->abilityCharFile != NULL) {
        GFL_HeapFree(upperScreen->abilityCharFile);
        upperScreen->abilityCharFile = NULL;
    }
}

static void BattleViewUpperScreenAbilityWindow_StartShow(BattleViewUpperScreenAbilityWindow *win, u8 pos, BOOL flash) {
    BattleMon *mon = PokemonCon_GetPositionMonInner(win->upperScreen->pokemonCon, pos);
    u16 ability = GetBattleMonStat(mon, BATTLEMON_ABILITY);
    u8 monId = GetMonID(mon);

    if (win->shown) {
        if (monId == win->monId) {
            return;
        }
        BattleViewUpperScreenAbilityWindow_Hide(win);
    }
    if (ability != win->ability || monId != win->monId) {
        win->ability = ability;
        win->monId = monId;
        BattleViewUpperScreenAbilityWindow_DrawText(win);
    }
    win->flash = flash;
    win->seq = 0;
    BattleViewEffect_SetAbility(pos, ability);
}

// The steps of BattleViewUpperScreenAbilityWindow_RunShow: the pop-up drawn a column at a time, then, if it flashes,
// its palette
enum {
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_LOAD_CHARS,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_SLIDE_IN,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_WAIT_SLIDE,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_DRAW_TEXT,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_FLASH,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_WAIT_FLASH,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_WAIT_SE,
};

static BOOL BattleViewUpperScreenAbilityWindow_RunShow(BattleViewUpperScreenAbilityWindow *win) {
    PaletteFade *paletteFade;
    TCBManager *tcbManager;
    u16 palettes;
    u8 *src;
    u32 charPosition;
    u32 i;

    switch (win->seq) {
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_LOAD_CHARS:
        GFL_BGSystemLoadChar(win->bg, win->chars, 0x900, win->charOffset);
        win->seq++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_SLIDE_IN:
        win->timer = 8;
        if (win->side == BATTLE_VIEW_UPPER_SCREEN_SIDE_PLAYER) {
            win->scrollX = FX32_CONST(144);
            win->scrollStep = FX32_CONST(-18);
        } else {
            win->scrollX = FX32_CONST(-144);
            win->scrollStep = FX32_CONST(18);
        }
        GFL_BGSystemMoveBG(win->bg, BG_MOVE_SET_X, FX_Whole(win->scrollX));
        GFL_BGSystemMoveBG(win->bg, BG_MOVE_SET_Y, 0);
        GFL_SoundSEPlay(SEQ_SE_SHOOTER);
        win->seq++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_WAIT_SLIDE:
        if (win->timer != 0) {
            win->scrollX += win->scrollStep;
            GFL_BGSystemMoveBG(win->bg, BG_MOVE_SET_X, FX_Whole(win->scrollX));
            win->timer--;
        } else {
            GFL_BGSystemMoveBG(win->bg, BG_MOVE_SET_X, 0);
            win->count = 0;
            win->seq++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_DRAW_TEXT:
        // Shows the text a column of characters a frame, in its four rows of 18
        if (win->count < 17) {
            src = GFL_BitmapGetPixelData(win->bitmap);
            charPosition = win->charOffset + win->count;
            src += win->count * 0x20;
            for (i = 0; i < 4; i++) {
                GFL_BGSystemLoadChar(win->bg, src + i * 0x240, 0x20, charPosition + i * 18);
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
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_FLASH:
        paletteFade = BattleViewEffect_GetPaletteFade();
        tcbManager = BattleViewEffect_GetTCBManager();
        palettes = 1 << (win->side + 1);
        GFL_SoundSEPlay(SEQ_SE_DECIDE6);
        PaletteFade_StartFade(paletteFade, 1, palettes, 0, 16, 0, 0x7FFF, tcbManager);
        win->seq++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_WAIT_FLASH:
        if (PaletteFade_GetActiveMask(BattleViewEffect_GetPaletteFade()) == 0) {
            win->seq++;
        }
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_SHOW_SEQUENCE_WAIT_SE:
        if (!GFL_SoundIsPlaying(SEQ_SE_DECIDE6) && !GFL_SoundIsPlaying(SEQ_SE_SHOOTER)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void BattleViewUpperScreenAbilityWindow_DrawText(BattleViewUpperScreenAbilityWindow *win) {
    BattleViewUpperScreen *upperScreen = win->upperScreen;
    u32 size;
    u32 widths[2];
    int end;
    int x1;
    int x2;
    int overlap;
    int shift;
    int half;

    size = GFL_BitmapCalculationPixelDataSize(win->bitmap);
    MIi_CpuCopy32((u8 *)win->upperScreen->abilityChars->pRawData + win->side * 0x900,
                  GFL_BitmapGetPixelData(win->bitmap), size);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    BattleString_FormatStdMessage(upperScreen->abilityStringBuffer, 0x67, 2, win->monId, win->ability);
    if ((u8)GFL_FontGetLineWidths(upperScreen->abilityStringBuffer, upperScreen->smallFont, 0, widths, 2) > 1) {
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
        GFL_FontCopyLine(upperScreen->abilityStringBuffer, upperScreen->lineStringBuffer, 0);
        GFL_TextRendererDrawToBitmap(win->bitmap, x1, 7, upperScreen->lineStringBuffer, upperScreen->smallFont);
        GFL_FontCopyLine(upperScreen->abilityStringBuffer, upperScreen->lineStringBuffer, 1);
        GFL_TextRendererDrawToBitmap(win->bitmap, x2, 0x12, upperScreen->lineStringBuffer, upperScreen->smallFont);
    } else {
        x1 = (0x88 - GFL_FontGetBlockWidth(upperScreen->abilityStringBuffer, upperScreen->smallFont, 0)) / 2;
        if (x1 < 0) {
            x1 = 0;
        }
        GFL_TextRendererDrawToBitmap(win->bitmap, x1, 0x12, upperScreen->abilityStringBuffer, upperScreen->smallFont);
    }
}

static void BattleViewUpperScreenAbilityWindow_Hide(BattleViewUpperScreenAbilityWindow *win) {
    if (win->side == BATTLE_VIEW_UPPER_SCREEN_SIDE_PLAYER) {
        GFL_BGSystemMoveBG(win->bg, BG_MOVE_SET_X, 0x90);
    } else {
        GFL_BGSystemMoveBG(win->bg, BG_MOVE_SET_X, -0x90);
    }
    win->shown = FALSE;
}

static BOOL BattleViewUpperScreenAbilityWindow_WaitHide(BattleViewUpperScreenAbilityWindow *win) {
    return TRUE;
}

static void BattleViewUpperScreenAbilityWindow_StartChange(BattleViewUpperScreenAbilityWindow *win, u8 pos) {
    BattleMon *mon = PokemonCon_GetPositionMonInner(win->upperScreen->pokemonCon, pos);
    u16 ability = GetBattleMonStat(mon, BATTLEMON_ABILITY);
    u8 monId = GetMonID(mon);

    if (ability != win->ability || monId != win->monId) {
        win->monId = monId;
        win->ability = ability;
        BattleViewUpperScreenAbilityWindow_DrawText(win);
    }
    win->seq = 0;
    BattleViewEffect_SetAbility(pos, ability);
}

// The steps of BattleViewUpperScreenAbilityWindow_RunChange: the pop-up's mosaic raised, its characters reloaded, the
// mosaic lowered
enum {
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_MOSAIC_UP,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_WAIT_MOSAIC_UP,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_LOAD_CHARS,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_WAIT_MOSAIC_DOWN,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_MOSAIC_OFF,
    BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_WAIT_SE,
};

static BOOL BattleViewUpperScreenAbilityWindow_RunChange(BattleViewUpperScreenAbilityWindow *win) {
    switch (win->seq) {
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_MOSAIC_UP:
        G2_SetBGMosaicSize(0, 0);
        if (win->side == BATTLE_VIEW_UPPER_SCREEN_SIDE_PLAYER) {
            G2_BG2Mosaic(TRUE);
        } else {
            G2_BG3Mosaic(TRUE);
        }
        win->timer = 0;
        win->count = 0;
        GFL_SoundSEPlay(SEQ_SE_DECIDE3);
        win->seq++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_WAIT_MOSAIC_UP:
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
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_LOAD_CHARS:
        GFL_BGSystemLoadChar(win->bg, GFL_BitmapGetPixelData(win->bitmap), 0x900, win->charOffset);
        win->seq++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_WAIT_MOSAIC_DOWN:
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
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_MOSAIC_OFF:
        if (win->side == BATTLE_VIEW_UPPER_SCREEN_SIDE_PLAYER) {
            G2_BG2Mosaic(FALSE);
        } else {
            G2_BG3Mosaic(FALSE);
        }
        win->seq++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_ABILITY_CHANGE_SEQUENCE_WAIT_SE:
        if (!GFL_SoundIsPlaying(SEQ_SE_DECIDE3)) {
            win->seq++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

static void BattleViewUpperScreen_SetupBallGauge(BattleViewUpperScreen *upperScreen, BattleViewBallGaugeParam *status,
                                                 u8 clientId1, u8 clientId2, s32 side) {
    BattleParty *parties[2] = { NULL, NULL };
    int counts[2] = { 0, 0 };
    BattleMon *mon;
    int party;
    s8 index;
    int i;

    MI_CpuFill8(status, 0, sizeof(BattleViewBallGaugeParam));
    parties[0] = GetClientParty(upperScreen->pokemonCon, clientId1);
    counts[0] = GetNumberMonsInParty(parties[0]);
    if (clientId2 < 4) {
        parties[1] = GetClientParty(upperScreen->pokemonCon, clientId2);
        counts[1] = GetNumberMonsInParty(parties[1]);
        if (counts[0] > 3) {
            counts[0] = 3;
        }
        if (counts[1] > 3) {
            counts[1] = 3;
        }
    }
    status->side = side;
    status->studioMode = GetStudioMode(upperScreen->mainModule);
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

void BattleViewUpperScreen_StartWaitMessage(BattleViewUpperScreen *upperScreen) {
    BattleString_LoadUIMessage(upperScreen->stringBuffer, 0xF);
    BattleViewUpperScreen_StartMessage(upperScreen, upperScreen->stringBuffer, 0, NULL);
}

BOOL BattleViewUpperScreen_WaitWaitMessage(BattleViewUpperScreen *upperScreen) {
    return BattleViewUpperScreen_WaitMessage(upperScreen);
}

void BattleViewUpperScreen_HideWaitMessage(BattleViewUpperScreen *upperScreen) {
}

void BattleViewUpperScreen_StartFadeOut(BattleViewUpperScreen *upperScreen) {
    GFL_FadeSet(FADE_ENGINE_A_BLACK, 0, 16, -3);
}

void BattleViewUpperScreen_StartFadeIn(BattleViewUpperScreen *upperScreen) {
    GFL_BitmapFill(upperScreen->messageBitmap, 12);
    BmpWindow_FlushChar(upperScreen->messageWindow);
    GFL_FadeSet(FADE_ENGINE_A_BLACK, 16, 0, -3);
}

BOOL BattleViewUpperScreen_IsFadeDone(BattleViewUpperScreen *upperScreen) {
    return BattleViewUpperScreen_CheckFadeDone(upperScreen);
}

void BattleViewUpperScreen_StartLevelUpWindowOpen(BattleViewUpperScreen *upperScreen, BattleMon *mon,
                                                  const BattleMonLevelUp *levelUp) {
    upperScreen->levelUpMon = mon;
    upperScreen->levelUp = *levelUp;
    BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_LevelUpWindowOpenProc);
}

BOOL BattleViewUpperScreen_WaitLevelUpWindowOpen(BattleViewUpperScreen *upperScreen) {
    return BattleViewUpperScreen_RunSubProc(upperScreen);
}

void BattleViewUpperScreen_StartLevelUpWindowStats(BattleViewUpperScreen *upperScreen) {
    BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_LevelUpWindowStatsProc);
}

BOOL BattleViewUpperScreen_WaitLevelUpWindowStats(BattleViewUpperScreen *upperScreen) {
    return BattleViewUpperScreen_RunSubProc(upperScreen);
}

void BattleViewUpperScreen_StartLevelUpWindowClose(BattleViewUpperScreen *upperScreen) {
    BattleViewUpperScreen_SetSubProc(upperScreen, BattleViewUpperScreen_LevelUpWindowCloseProc);
}

BOOL BattleViewUpperScreen_WaitLevelUpWindowClose(BattleViewUpperScreen *upperScreen) {
    return BattleViewUpperScreen_RunSubProc(upperScreen);
}

// The steps of BattleViewUpperScreen_LevelUpWindowOpenProc: the window's frame and the gains drawn, then the window
// slid in
enum {
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_OPEN_SEQUENCE_OPEN,
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_OPEN_SEQUENCE_GAINS,
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_OPEN_SEQUENCE_FLUSH,
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_OPEN_SEQUENCE_SLIDE_IN,
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_OPEN_SEQUENCE_DONE,
};

// Opens the stat window with the gains of the level-up
static BOOL BattleViewUpperScreen_LevelUpWindowOpenProc(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_OPEN_SEQUENCE_OPEN:
        GFL_TextRndUpdateColorIndexLUT(1, 9, 12);
        BmpWindow_FlushMap(upperScreen->statWindow);
        BmpWindow_MakeFrameScreen(upperScreen->statWindow, upperScreen->statFrameCharOffset, 3);
        GFL_BitmapFill(upperScreen->statBitmap, 0xC);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(upperScreen->statWindow));
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_OPEN_SEQUENCE_GAINS:
        BattleString_FormatLevelUpGains(upperScreen->stringBuffer, upperScreen->levelUp.hp, upperScreen->levelUp.attack,
                                        upperScreen->levelUp.defense, upperScreen->levelUp.specialAttack,
                                        upperScreen->levelUp.specialDefense, upperScreen->levelUp.speed);
        GFL_TextRendererDrawToBitmap(upperScreen->statBitmap, 0, 0, upperScreen->stringBuffer, upperScreen->font);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_OPEN_SEQUENCE_FLUSH:
        BmpWindow_FlushChar(upperScreen->statWindow);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_OPEN_SEQUENCE_SLIDE_IN:
        GFL_BGSystemMoveBG(3, BG_MOVE_SET_X, 0);
        GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, 0x100);
        GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_OPEN_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleViewUpperScreen_LevelUpWindowStatsProc: the new stats drawn over the gains
enum {
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_STATS_SEQUENCE_STATS,
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_STATS_SEQUENCE_FLUSH,
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_STATS_SEQUENCE_DONE,
};

// Shows the new stats in the stat window
static BOOL BattleViewUpperScreen_LevelUpWindowStatsProc(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_STATS_SEQUENCE_STATS:
        BattleMon_GetSrcStats(upperScreen->levelUpMon, &upperScreen->levelUp);
        BattleString_FormatLevelUpStats(upperScreen->stringBuffer, upperScreen->levelUp.hp, upperScreen->levelUp.attack,
                                        upperScreen->levelUp.defense, upperScreen->levelUp.specialAttack,
                                        upperScreen->levelUp.specialDefense, upperScreen->levelUp.speed);
        GFL_BitmapFill(upperScreen->statBitmap, 0xC);
        GFL_TextRendererDrawToBitmap(upperScreen->statBitmap, 0, 0, upperScreen->stringBuffer, upperScreen->font);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_STATS_SEQUENCE_FLUSH:
        BmpWindow_FlushChar(upperScreen->statWindow);
        GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_STATS_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleViewUpperScreen_LevelUpWindowCloseProc: the window cleared and slid out
enum {
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_CLOSE_SEQUENCE_CLEAR,
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_CLOSE_SEQUENCE_SLIDE_OUT,
    BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_CLOSE_SEQUENCE_DONE,
};

// Closes the stat window
static BOOL BattleViewUpperScreen_LevelUpWindowCloseProc(s32 *seq, void *arg) {
    BattleViewUpperScreen *upperScreen = arg;
    int x;
    int y;
    int width;
    int height;
    u8 bg;

    switch (*seq) {
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_CLOSE_SEQUENCE_CLEAR:
        x = BmpWindow_GetPositionX(upperScreen->statWindow) - 1;
        y = BmpWindow_GetPositionY(upperScreen->statWindow) - 1;
        width = BmpWindow_GetSizeX(upperScreen->statWindow) + 2;
        height = BmpWindow_GetSizeY(upperScreen->statWindow) + 2;
        bg = BmpWindow_GetBGIndex(upperScreen->statWindow);
        GFL_BGSystemFillScriptArea(bg, 0, x, y, width, height, 0);
        GFL_BGSystemLoadScript(bg);
        GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_CLOSE_SEQUENCE_SLIDE_OUT:
        GFL_BGSystemMoveBG(3, BG_MOVE_SET_X, -0x90);
        GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, 0);
        (*seq)++;
        break;
    case BATTLE_VIEW_UPPER_SCREEN_LEVEL_UP_CLOSE_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

// The color the message window is cleared with: none in some mode of the battle
static u16 BattleViewUpperScreen_GetClearColor(BattleViewUpperScreen *upperScreen, u16 color) {
    if (GetStudioMode(upperScreen->mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
        color = 0;
    }
    return color;
}

static void BattleViewUpperScreen_ClearMessageWindow(BattleViewUpperScreen *upperScreen) {
    GFL_BitmapFill(upperScreen->messageBitmap, BattleViewUpperScreen_GetClearColor(upperScreen, 0xC));
    BmpWindow_FlushChar(upperScreen->messageWindow);
}
