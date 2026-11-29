// The ROM names this file btlv_effect.c.
// The battle effect manager: it creates the battle view's 3D stage and field, its camera, the Pokémon sprites, the cell
// actors, the gauges, the timer and the BG, runs them each frame, starts the effect scripts of btlv_effvm.c, queueing
// those started while another runs, and keeps the tasks of the view's effects. The name is the ROM's string, from
// GFL_HeapAllocate's asserts. BtlvEffect_Create is swan's name; the rest are ours

#include "move_effect/move_effect_battle_view_effect.h"
#include "types.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/view/view_ball_gauge.h"
#include "battle/view/view_bg.h"
#include "battle/view/view_camera.h"
#include "battle/view/view_cell_actor.h"
#include "battle/view/view_field.h"
#include "battle/view/view_gauge.h"
#include "battle/view/view_multi_cell_sprite.h"
#include "battle/view/view_stage.h"
#include "battle/view/view_timer.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/sound.h"
#include "constants/trainer_classes.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb.h"
#include "move_effect/move_effect_battle_view_effect_vm.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nnsys/g3d.h"
#include "nnsys/gfd.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_multi_cell_sprite.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_vm.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_palette_anim.h"
#include "system/zone/zone_field_light_status.h"

// Built by BtlvEffect_Create (swan's name), 0x34 bytes, copied into the work by the init
struct BtlvEffectSetup {
    u32 battleStyle;           // 0x00
    u32 battleType;            // 0x04
    BtlFieldEnv fieldEnv;      // 0x08
    u16 trainerTypes[4];       // 0x18
    BOOL multi;                // 0x20
    BtlvScu *upperScreen;      // 0x24
    BtlMainModule *mainModule; // 0x28
    u16 studioMode;            // 0x2c  BTL_STUDIO_MODE_*, GetStudioMode's value
    u16 studioField;           // 0x2e  the scripted rules' unk24, read when studioMode != 0: a playback's field
    u32 alternateFieldVariant; // 0x30  BtlSetup_GetAlternateFieldVariant's value
};

typedef void (*BattleViewEffectTaskCallback)(TCB *task);

#define BATTLE_VIEW_EFFECT_TASK_MAX 32

// The battle effect work, 0x254 bytes, allocated by the init and pointed to by sBattleViewEffect
struct BtlvEffect {
    TCBManager *tcbManager;                                                  // 0x000
    void *tcbManagerBuffer;                                                  // 0x004
    TCB *tasks[BATTLE_VIEW_EFFECT_TASK_MAX];                                 // 0x008
    BattleViewEffectTaskCallback taskCallbacks[BATTLE_VIEW_EFFECT_TASK_MAX]; // 0x088
    u32 taskGroups[BATTLE_VIEW_EFFECT_TASK_MAX];                             // 0x108
    VM *effectVM;                                                            // 0x188
    PaletteFade *palFade;                                                    // 0x18c
    BtlvMcss *mcss;                                                          // 0x190
    BtlvStage *stage;                                                        // 0x194
    BtlvField *field;                                                        // 0x198
    BtlvCamera *camera;                                                      // 0x19c
    BtlvClact *cellActor;                                                    // 0x1a0
    BtlvGauge *gauge;                                                        // 0x1a4
    BtlvBGauge *ballGauges[2];                                               // 0x1a8  by side
    BtlvTimer *timer;                                                        // 0x1b0
    BtlvBg *bg;                                                              // 0x1b4
    TCB *vblankTask;                                                         // 0x1b8
    BtlvEffectSetup setup;                                                   // 0x1bc
    BOOL executing;                                                          // 0x1f0
    // 0x1f4
    u32 damageTasks : 8; // bits 0-7: one per view position
    u32 changeTasks : 8; // bits 8-15: one per view position
    u32 rotateTasks : 2; // bits 16-17: one per side
    u32 state : 8;       // bits 18-25
    u32 muteSE : 1;      // bit 26  BattleViewEffectVM_PlaySEAt plays nothing, while a movie's chapters are skipped
    u32 : 5;
    HeapID heapId;          // 0x1f8
    BOOL bgmChanged;        // 0x1fc
    s32 trainers[8];        // 0x200  by pos - 8, -1 when none
    u32 abilities[8];       // 0x220  by view position
    u32 idleEffectMode;     // 0x240
    u32 idleEffectSequence; // 0x244
    s32 idleEffectTimer;    // 0x248
    s32 idleEffectWait;     // 0x24c
    s32 idleEffectLast;     // 0x250
}; // 0x254

// An entry of file 0 of archive 151, by the field environment's bgType; the terrain picks the field and the stage
typedef struct {
    u8 light;        // 0x00  the zone's light and time of day light the battle
    u8 seasonal;     // 0x01  the season picks the variant
    u8 fieldIds[20]; // 0x02
    u8 stageIds[20]; // 0x16
    u8 padding2A[2]; // 0x2a  never read; two constant 0x30 bytes (see BattleBgData in ov166)
} BattleViewEffectBgData;

// The colors FieldLightStatus_Get fills in. The frame of BtlvEffect_Init gives them 4 more bytes, which nothing reads
typedef struct {
    GXRgb colors[8];
    u32 padding10; // 0x10  the frame gives it 4 more bytes, which nothing reads
} BattleViewEffectLightColors;

// An effect started while another one runs, which waits in a task for its turn
typedef struct {
    u32 padding0; // 0x00  never accessed
    u32 atkPos;
    u32 defPos;
    u32 effNo;
    BattleViewEffectVMParam *param; // freed by BattleViewEffect_DelayedMoveTaskEnd
} BattleViewEffectQueued;

// The flashes of a damaged Pokémon, a blink task
typedef struct {
    u32 pos;     // 0x00
    u32 seq;     // 0x04
    u32 count;   // 0x08  blinks left
    u32 wait;    // 0x0c
    u32 color;   // 0x10
    BOOL hidden; // 0x14  the sprite is hidden, so only the timing runs
} BattleViewEffectDamage;

// The change of a Pokémon's sprite
typedef struct {
    u32 viewPosition;  // 0x0
    u32 seq;           // 0x4
    MCSSLoadInfo info; // 0x8
} BattleViewEffectChange;

// The work of the rotation task that BtlvEffect_StartRotation starts, 0x10 bytes
typedef struct {
    u32 seq;     // 0x0
    u8 dir;      // 0x4  mode != 3
    u32 side;    // 0x8
    BOOL playSe; // 0xc
} BattleViewEffectRotateWork;

// The steps of BattleViewEffect_UpdateIdleEffect: wait for the time to pass, then play an effect
enum {
    IDLE_SEQUENCE_WAIT,
    IDLE_SEQUENCE_PLAY,
};

// The steps of a damaged Pokémon's blink: fade it, hide it, show it again
enum {
    BLINK_SEQUENCE_FADE,
    BLINK_SEQUENCE_HIDE,
    BLINK_SEQUENCE_SHOW,
};

// The sprite-change task hides the old sprite, reloads it and restores the view.
enum {
    CHANGE_SEQUENCE_START_HIDE = 0,
    CHANGE_SEQUENCE_WAIT_HIDE = 1,
    CHANGE_SEQUENCE_MOSAIC_OUT = 2,
    CHANGE_SEQUENCE_RELOAD = 3,
    CHANGE_SEQUENCE_MOSAIC_IN = 4,
    CHANGE_SEQUENCE_WAIT_MOSAIC_IN = 5,
    CHANGE_SEQUENCE_SHOW = 6,
    CHANGE_SEQUENCE_WAIT_SHOW = 7,
};

// A rotation waits for other effects, starts the models, then waits for them.
enum {
    ROTATE_SEQUENCE_WAIT_EFFECTS = 0,
    ROTATE_SEQUENCE_START = 1,
    ROTATE_SEQUENCE_WAIT_ANIMATION = 2,
};

static u32 BattleViewEffect_GetStudioMode(BtlMainModule *mainModule);
static u32 BattleViewEffect_GetAlternateFieldVariant(BtlMainModule *mainModule);
static void BattleViewEffect_Stop(void);
static void BattleViewEffect_GetZoomCameraPositionTarget(u32 viewPosition, VecFx32 *camPos, VecFx32 *camTarget);
static int BattleViewEffect_FindTask(TCB *tcb);
static int BattleViewEffect_GetFreeTaskSlot(void);
static void BattleViewEffect_EndAllTasks(void);
static void BattleViewEffect_VBlankTask(TCB *tcb, void *data);
static void BattleViewEffect_BlinkTask(TCB *tcb, void *data);
static void BattleViewEffect_DamageTaskEnd(TCB *tcb);
static void BattleViewEffect_SubstituteTask(TCB *tcb, void *data);
static void BattleViewEffect_ChangeTaskEnd(TCB *tcb);
static void BattleViewEffect_RotateTask(TCB *tcb, void *data);
static void BattleViewEffect_RotateTaskEnd(TCB *tcb);
static void BattleViewEffect_DelayedMoveTask(TCB *tcb, void *data);
static void BattleViewEffect_DelayedMoveTaskEnd(TCB *tcb);
static void BattleViewEffect_UpdateIdleEffect(void);

// The idle effects BattleViewEffect_UpdateIdleEffect picks from: while a message waits in a battle of type 0x400, and
// in the others
static u32 sIdleEffectsWaitMessage[] = { 0x24a, 0x24b };
static u32 sIdleEffects[] = { 0x235, 0x24c, 0x24d, 0x24e, 0x24f, 0x250 };

// Whether the Pokémon cast shadows, by GetStudioMovieId, in a movie's playback
static u8 sStudioMovieShadows[] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1,
};

static BtlvEffect *sBattleViewEffect;

static u32 BattleViewEffect_GetStudioMode(BtlMainModule *mainModule) {
    if (mainModule != NULL) {
        return GetStudioMode(mainModule);
    }
    return BTL_STUDIO_MODE_NONE;
}

static u32 BattleViewEffect_GetAlternateFieldVariant(BtlMainModule *mainModule) {
    if (mainModule != NULL) {
        return BtlSetup_GetAlternateFieldVariant(mainModule);
    }
    return 0;
}

BtlvEffectSetup *BtlvEffect_Create(u32 battleStyle, u32 battleType, const BtlFieldEnv *fieldEnv, BOOL multi,
                                   const u16 *trainerTypes, BtlMainModule *mainModule, BtlvScu *upperScreen,
                                   HeapID heapId) {
    BtlvEffectSetup *setup =
        GFL_HeapAllocate(HEAPID_TAIL(heapId), sizeof(BtlvEffectSetup), FALSE, "btlv_effect.c", 0x107);
    int i;

    setup->battleStyle = battleStyle;
    setup->battleType = battleType;
    setup->fieldEnv = *fieldEnv;
    setup->multi = multi;
    setup->upperScreen = upperScreen;
    setup->mainModule = mainModule;
    setup->alternateFieldVariant = BattleViewEffect_GetAlternateFieldVariant(mainModule);
    setup->studioMode = BattleViewEffect_GetStudioMode(mainModule);
    if (setup->studioMode != BTL_STUDIO_MODE_NONE) {
        setup->studioField = GetStudioRules(mainModule)->field;
    }
    for (i = 0; i < 4; i++) {
        setup->trainerTypes[i] = trainerTypes[i];
    }
    return setup;
}

BtlvEffectSetup *BtlvEffect_CreateSetup(BtlMainModule *mainModule, BtlvScu *upperScreen, HeapID heapId) {
    u16 trainerTypes[4];
    u32 i;

    for (i = 0; i < 4; i++) {
        trainerTypes[i] = 0;
    }
    if (IsMultiMode(mainModule) == TRUE) {
        u8 side = GetPlayerMultiTrainerIndex(mainModule);
        u8 playerId = GetPlayerClientID(mainModule);
        u8 partnerId = GetPlayerAllyClientID(mainModule);

        trainerTypes[side * 2] = GetClientTrainerClass(mainModule, playerId);
        if (partnerId != BTL_CLIENT_NONE) {
            trainerTypes[(side ^ 1) * 2] = GetClientTrainerClass(mainModule, partnerId);
        }
        trainerTypes[1] = GetClientTrainerClass(mainModule, GetPlayerOpponentClientID(mainModule, 0));
        trainerTypes[3] = GetClientTrainerClass(mainModule, GetPlayerOpponentClientID(mainModule, 1));
    } else {
        trainerTypes[0] = GetClientTrainerClass(mainModule, GetPlayerClientID(mainModule));
        trainerTypes[1] = GetClientTrainerClass(mainModule, GetPlayerOpponentClientID(mainModule, 0));
        trainerTypes[2] = 0;
        trainerTypes[3] = 0;
    }
    return BtlvEffect_Create(BtlSetup_GetBattleStyle(mainModule), BtlSetup_GetBattleType(mainModule),
                             &GetFieldEffectData(mainModule)->env, IsMultiMode(mainModule), trainerTypes, mainModule,
                             upperScreen, heapId);
}

// `setup` isn't `const`: with it, the loads from `setup` move above the stack-argument stores of BtlvStage_Create
// and FieldLightStatus_Get
void BtlvEffect_Init(BtlvEffectSetup *setup, Font *font, HeapID heapId) {
    BattleViewEffectBgData *bgData;
    u8 season;
    int i;

    sBattleViewEffect = GFL_HeapAllocate(heapId, sizeof(BtlvEffect), TRUE, "btlv_effect.c", 0x15c);
    sBattleViewEffect->setup = *setup;
    sBattleViewEffect->heapId = heapId;
    sBattleViewEffect->tcbManagerBuffer =
        GFL_HeapAllocate(heapId, GFL_TCBMgrCalcAllocSize(BATTLE_VIEW_EFFECT_TASK_MAX), TRUE, "btlv_effect.c", 0x162);
    sBattleViewEffect->tcbManager = GFL_TCBMgrCreate(BATTLE_VIEW_EFFECT_TASK_MAX, sBattleViewEffect->tcbManagerBuffer);
    sBattleViewEffect->effectVM = BattleViewEffectVM_Create(sBattleViewEffect->tcbManager, heapId);
    sBattleViewEffect->palFade = PaletteFade_Create(heapId);
    PaletteFade_SetTransferAll(sBattleViewEffect->palFade, TRUE);
    PaletteFade_AllocBuffer(sBattleViewEffect->palFade, PALFADE_BUFFER_MAIN_BG, 0x200, heapId);
    PaletteFade_AllocBuffer(sBattleViewEffect->palFade, PALFADE_BUFFER_SUB_BG, 0x1e0, heapId);
    PaletteFade_AllocBuffer(sBattleViewEffect->palFade, PALFADE_BUFFER_MAIN_OBJ, 0x200, heapId);
    PaletteFade_AllocBuffer(sBattleViewEffect->palFade, PALFADE_BUFFER_SUB_OBJ, 0x1e0, heapId);
    sBattleViewEffect->mcss = BtlvMcss_Create(setup->battleStyle, sBattleViewEffect->tcbManager, heapId);
    if (BattleViewEffect_GetStudioMode(setup->mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
        BtlvMcss_SetShadows(sBattleViewEffect->mcss, sStudioMovieShadows[GetStudioMovieId(setup->mainModule)]);
    } else {
        BtlvMcss_SetShadows(sBattleViewEffect->mcss, 1);
    }

    bgData = GFL_ArcSysReadHeapNew(ARCID_BATTLE_BG_DATA, 0, HEAPID_TAIL(sBattleViewEffect->heapId));
    season = 0;
    if (bgData[setup->fieldEnv.bgType].seasonal * 2) {
        season = setup->fieldEnv.season;
    }
    sBattleViewEffect->stage =
        BtlvStage_Create(setup->battleStyle, bgData[setup->fieldEnv.bgType].stageIds[setup->fieldEnv.terrain], season,
                         heapId, setup->studioMode);
    if (sBattleViewEffect->setup.mainModule != NULL) {
        sBattleViewEffect->field = BtlvField_Create(
            BtlSetup_IsBattleType(sBattleViewEffect->setup.mainModule, BTL_SETUP_FLAG_MSG_IDLE_EFFECTS),
            bgData[setup->fieldEnv.bgType].fieldIds[setup->fieldEnv.terrain], season, heapId, setup->studioMode,
            setup->studioField, setup->alternateFieldVariant);
    } else {
        sBattleViewEffect->field =
            BtlvField_Create(FALSE, bgData[setup->fieldEnv.bgType].fieldIds[setup->fieldEnv.terrain], season, heapId,
                             setup->studioMode, setup->studioField, setup->alternateFieldVariant);
    }
    if (bgData[setup->fieldEnv.bgType].light) {
        Light light;
        BattleViewEffectLightColors colors;

        FieldLightStatus_Get(setup->fieldEnv.zoneId, setup->fieldEnv.hour, setup->fieldEnv.minute,
                             setup->fieldEnv.weather, setup->fieldEnv.season, colors.colors, sBattleViewEffect->heapId);
        light.color = colors.colors[0];
        light.direction.x = 0;
        light.direction.y = -FX16_ONE;
        light.direction.z = 0;
        GFL_G3DSysLightSet(0, &light);
    }
    GFL_HeapFree(bgData);

    sBattleViewEffect->camera = BtlvCamera_Create(sBattleViewEffect->tcbManager, heapId);
    sBattleViewEffect->cellActor = BtlvClact_Create(
        sBattleViewEffect->tcbManager, heapId, BattleViewEffect_GetStudioMode(sBattleViewEffect->setup.mainModule));
    sBattleViewEffect->gauge = BtlvGauge_Create(font, setup->studioMode, heapId);
    sBattleViewEffect->timer = BtlvTimer_Create(heapId);
    sBattleViewEffect->bg = BtlvBg_Create(sBattleViewEffect->tcbManager, heapId);
    if (BattleViewEffect_GetStudioMode(sBattleViewEffect->setup.mainModule) == BTL_STUDIO_MODE_FILM) {
        BtlvClact_SetGauge(sBattleViewEffect->cellActor, GetStudioRules(sBattleViewEffect->setup.mainModule)->turnLimit,
                           0);
    }
    BtlvMcss_SetFlatAll(sBattleViewEffect->mcss);
    Particle_Init(heapId);
    for (i = 0; i < 8; i++) {
        sBattleViewEffect->trainers[i] = -1;
    }
    if (sBattleViewEffect->setup.mainModule != NULL) {
        if (BtlSetup_IsBattleType(sBattleViewEffect->setup.mainModule, BTL_SETUP_FLAG_SHORT_IDLE_WAIT)) {
            sBattleViewEffect->idleEffectWait = 300;
        } else {
            sBattleViewEffect->idleEffectWait = 900;
        }
    }
    sBattleViewEffect->vblankTask = GFL_VBlankTCBAdd(BattleViewEffect_VBlankTask, NULL, 1);
    PokeVoice_AllocMulti(2, sBattleViewEffect->heapId);
}

void BtlvEffect_Exit(void) {
    if (sBattleViewEffect != NULL) {
        PokeVoice_FreeMulti();
        BattleViewEffect_EndAllTasks();
        PaletteFade_FreeBuffer(sBattleViewEffect->palFade, PALFADE_BUFFER_MAIN_BG);
        PaletteFade_FreeBuffer(sBattleViewEffect->palFade, PALFADE_BUFFER_SUB_BG);
        PaletteFade_FreeBuffer(sBattleViewEffect->palFade, PALFADE_BUFFER_MAIN_OBJ);
        PaletteFade_FreeBuffer(sBattleViewEffect->palFade, PALFADE_BUFFER_SUB_OBJ);
        PaletteFade_Free(sBattleViewEffect->palFade);
        BtlvMcss_Delete(sBattleViewEffect->mcss);
        BtlvStage_Delete(sBattleViewEffect->stage);
        BtlvField_Delete(sBattleViewEffect->field);
        BtlvCamera_Delete(sBattleViewEffect->camera);
        BtlvClact_Delete(sBattleViewEffect->cellActor);
        BtlvGauge_Delete(sBattleViewEffect->gauge);
        BtlvTimer_Delete(sBattleViewEffect->timer);
        BtlvBg_Delete(sBattleViewEffect->bg);
        Particle_Free();
        BattleViewEffectVM_Delete(sBattleViewEffect->effectVM);
        GFL_TCBRemove(sBattleViewEffect->vblankTask);
        GFL_TCBMgrDelete(sBattleViewEffect->tcbManager);
        GFL_HeapFree(sBattleViewEffect->tcbManagerBuffer);
        GFL_HeapFree(sBattleViewEffect);
        sBattleViewEffect = NULL;
    }
}

void BtlvEffect_Main(void) {
    if (sBattleViewEffect != NULL) {
        sBattleViewEffect->executing = BattleViewEffectVM_Main(sBattleViewEffect->effectVM);
        BattleViewEffect_UpdateIdleEffect();
        GFL_TCBMgrUpdate(sBattleViewEffect->tcbManager);
        BtlvMcss_Main(sBattleViewEffect->mcss);
        BtlvStage_Main(sBattleViewEffect->stage);
        BtlvField_Main(sBattleViewEffect->field);
        BtlvCamera_Main(sBattleViewEffect->camera);
        BtlvGauge_Update(sBattleViewEffect->gauge);
        BtlvClact_Draw(sBattleViewEffect->cellActor);
        GFL_G3DSysReset();
        GFL_G3DSysMtxViewFlush();
        BtlvStage_Draw(sBattleViewEffect->stage);
        BtlvField_Draw(sBattleViewEffect->field);
        BtlvMcss_Draw(sBattleViewEffect->mcss);
        // The game reads the polygon list RAM count before each of these and drops it, likely what is left of a debug
        // print of the counts
        reg_G3X_LISTRAM_COUNT;
        Particle_DrawAndUpdateAll();
        reg_G3X_LISTRAM_COUNT;
        GFL_G3DSysReqSwapBuffers();
    }
}

void BtlvEffect_Start(u32 effNo) {
    if (!BtlvEffect_IsBusy()) {
        BattleViewEffectVM_Start(sBattleViewEffect->effectVM, 0xff, 0xff, effNo, NULL);
        sBattleViewEffect->executing = TRUE;
    } else {
        BattleViewEffectQueued *queued = GFL_HeapAllocate(HEAPID_TAIL(sBattleViewEffect->heapId),
                                                          sizeof(BattleViewEffectQueued), TRUE, "btlv_effect.c", 0x281);

        queued->atkPos = 0xff;
        queued->defPos = 0xff;
        queued->effNo = effNo;
        BtlvEffect_AddTask(
            GFL_TCBMgrAddTask(sBattleViewEffect->tcbManager, BattleViewEffect_DelayedMoveTask, queued, 0),
            BattleViewEffect_DelayedMoveTaskEnd, BTLV_EFFECT_TASK_PERSISTENT);
    }
}

void BtlvEffect_StartPos(u32 pos, u32 effNo) {
    if (!BtlvEffect_IsBusy()) {
        BattleViewEffectVM_Start(sBattleViewEffect->effectVM, pos, 0xff, effNo, NULL);
        sBattleViewEffect->executing = TRUE;
    } else {
        BattleViewEffectQueued *queued =
            GFL_HeapAllocate(sBattleViewEffect->heapId, sizeof(BattleViewEffectQueued), TRUE, "btlv_effect.c", 0x29d);

        queued->atkPos = pos;
        queued->defPos = 0xff;
        queued->effNo = effNo;
        BtlvEffect_AddTask(
            GFL_TCBMgrAddTask(sBattleViewEffect->tcbManager, BattleViewEffect_DelayedMoveTask, queued, 0),
            BattleViewEffect_DelayedMoveTaskEnd, BTLV_EFFECT_TASK_PERSISTENT);
    }
}

void BtlvEffect_StartAtkDef(u32 atkPos, u32 defPos, u32 effNo) {
    if (!BtlvEffect_IsBusy()) {
        BattleViewEffectVM_Start(sBattleViewEffect->effectVM, atkPos, defPos, effNo, NULL);
        sBattleViewEffect->executing = TRUE;
    } else {
        BattleViewEffectQueued *queued =
            GFL_HeapAllocate(sBattleViewEffect->heapId, sizeof(BattleViewEffectQueued), TRUE, "btlv_effect.c", 0x2ba);

        queued->atkPos = atkPos;
        queued->defPos = defPos;
        queued->effNo = effNo;
        BtlvEffect_AddTask(
            GFL_TCBMgrAddTask(sBattleViewEffect->tcbManager, BattleViewEffect_DelayedMoveTask, queued, 0),
            BattleViewEffect_DelayedMoveTaskEnd, BTLV_EFFECT_TASK_PERSISTENT);
    }
}

void BtlvEffect_StartMove(const BattleViewMoveEffectParam *param) {
    if (!BtlvEffect_IsBusy()) {
        BattleViewEffectVMParam vmParam;

        BattleViewEffectVMParam_Clear(&vmParam);
        vmParam.target = param->target;
        vmParam.variant = param->variant;
        vmParam.param2 = param->effectParam2;
        BattleViewEffectVM_Start(sBattleViewEffect->effectVM, param->attackerPos, param->targetPos, param->move,
                                 &vmParam);
        sBattleViewEffect->executing = TRUE;
    } else {
        BattleViewEffectQueued *queued =
            GFL_HeapAllocate(sBattleViewEffect->heapId, sizeof(BattleViewEffectQueued), TRUE, "btlv_effect.c", 0x2dc);

        queued->param =
            GFL_HeapAllocate(sBattleViewEffect->heapId, sizeof(BattleViewEffectVMParam), TRUE, "btlv_effect.c", 0x2dd);
        queued->atkPos = param->attackerPos;
        queued->defPos = param->targetPos;
        queued->effNo = param->move;
        queued->param->target = param->target;
        queued->param->variant = param->variant;
        queued->param->param2 = param->effectParam2;
        BtlvEffect_AddTask(
            GFL_TCBMgrAddTask(sBattleViewEffect->tcbManager, BattleViewEffect_DelayedMoveTask, queued, 0),
            BattleViewEffect_DelayedMoveTaskEnd, BTLV_EFFECT_TASK_PERSISTENT);
    }
}

static void BattleViewEffect_Stop(void) {
    BattleViewEffectVM_Stop(sBattleViewEffect->effectVM);
    sBattleViewEffect->executing = FALSE;
}

void BtlvEffect_Resume(void) {
    BattleViewEffectVM_Resume(sBattleViewEffect->effectVM);
    sBattleViewEffect->executing = TRUE;
}

void BtlvEffect_StartDamage(u32 pos, u16 move) {
    BattleViewEffectDamage *damage = GFL_HeapAllocate(HEAPID_TAIL(sBattleViewEffect->heapId),
                                                      sizeof(BattleViewEffectDamage), FALSE, "btlv_effect.c", 0x30c);

    damage->seq = BLINK_SEQUENCE_FADE;
    damage->pos = pos;
    damage->count = 3;
    damage->wait = 0;
    damage->hidden = BtlvMcss_GetVanish(sBattleViewEffect->mcss, pos);
    if (PML_MoveGetCategory(move) == MOVE_CATEGORY_PHYSICAL) {
        damage->color = GX_RGB(2, 2, 2);
    } else {
        damage->color = GX_RGB(24, 24, 24);
    }
    sBattleViewEffect->damageTasks |= BtlvEffect_PosBit(pos);
    BtlvEffect_AddTask(GFL_TCBMgrAddTask(sBattleViewEffect->tcbManager, BattleViewEffect_BlinkTask, damage, 0),
                       BattleViewEffect_DamageTaskEnd, BTLV_EFFECT_TASK_PERSISTENT);
}

void BtlvEffect_StartEffect23B(u8 viewPosition) {
    BtlvEffect_StartPos(viewPosition, 0x23b);
    BtlvEffect_SetAbility(viewPosition, 0);
}

void BtlvEffect_StartBallThrow(u8 pos, u16 itemNo, u8 shakes, u32 caught, u32 critical) {
    BattleViewEffectVMParam vmParam;

    BattleViewEffectVMParam_Clear(&vmParam);
    vmParam.shakes = shakes;
    vmParam.critical = critical;
    vmParam.caught = caught;
    vmParam.itemNo = itemNo;
    BattleViewEffectVM_Start(sBattleViewEffect->effectVM, 0, pos, 0x23a, &vmParam);
    sBattleViewEffect->executing = TRUE;
}

void BtlvEffect_StartEffect23D(u8 pos, u16 itemNo) {
    BattleViewEffectVMParam vmParam;

    BattleViewEffectVMParam_Clear(&vmParam);
    vmParam.itemNo = itemNo;
    BattleViewEffectVM_Start(sBattleViewEffect->effectVM, 0, pos, 0x23d, &vmParam);
    sBattleViewEffect->executing = TRUE;
}

void BtlvEffect_StartChangeSprite(PartyPkm *pkm, u32 viewPosition) {
    BattleViewEffectChange *change = GFL_HeapAllocate(HEAPID_TAIL(sBattleViewEffect->heapId),
                                                      sizeof(BattleViewEffectChange), FALSE, "btlv_effect.c", 0x36a);

    change->seq = CHANGE_SEQUENCE_START_HIDE;
    change->viewPosition = viewPosition;
    BtlvMcss_ChangePokemon(sBattleViewEffect->mcss, viewPosition, pkm);
    BtlvMcss_SetupPokemonLoadInfo(sBattleViewEffect->mcss, pkm, &change->info, viewPosition);
    sBattleViewEffect->changeTasks |= BtlvEffect_PosBit(viewPosition);
    BtlvEffect_AddTask(GFL_TCBMgrAddTask(sBattleViewEffect->tcbManager, BattleViewEffect_SubstituteTask, change, 0),
                       BattleViewEffect_ChangeTaskEnd, BTLV_EFFECT_TASK_PERSISTENT);
}

void BtlvEffect_ChangeSprite(PartyPkm *pkm, u32 viewPosition) {
    MCSSLoadInfo info;

    BtlvMcss_ChangePokemon(sBattleViewEffect->mcss, viewPosition, pkm);
    BtlvMcss_SetupPokemonLoadInfo(sBattleViewEffect->mcss, pkm, &info, viewPosition);
    BtlvMcss_ReloadSprite(sBattleViewEffect->mcss, viewPosition, &info);
}

void BtlvEffect_StartEffect285(u8 pos) {
    BtlvEffect_StartPos(pos, 0x285);
}

void BtlvEffect_StartEffect286(u8 pos) {
    BtlvEffect_StartPos(pos, 0x286);
}

void BtlvEffect_StartEffect26E(u8 pos) {
    BtlvEffect_StartPos(pos, 0x26e);
}

void BtlvEffect_StartEffect26F(u8 pos) {
    BtlvEffect_StartPos(pos, 0x26f);
}

BOOL BtlvEffect_IsBusy(void) {
    if ((sBattleViewEffect->executing | sBattleViewEffect->damageTasks | sBattleViewEffect->changeTasks |
         sBattleViewEffect->rotateTasks) != 0) {
        return TRUE;
    }
    return FALSE;
}

void BtlvEffect_AddPokemon(PartyPkm *pkm, u32 viewPosition) {
    BtlvMcss_AddPokemon(sBattleViewEffect->mcss, pkm, viewPosition);
}

void BtlvEffect_DelPokemon(u32 viewPosition) {
    BtlvMcss_Remove(sBattleViewEffect->mcss, viewPosition);
}

BOOL BtlvEffect_CheckExist(int pos) {
    if (pos < 8) {
        return BtlvMcss_Exists(sBattleViewEffect->mcss, pos);
    }
    return sBattleViewEffect->trainers[pos - 8] != -1;
}

void BtlvEffect_SetTrainer(s32 trainerType, BattleViewMultiCellSpritePosition pos, fx32 x, fx32 y, fx32 z) {
    switch (sBattleViewEffect->setup.studioMode) {
    case BTL_STUDIO_MODE_FILM:
        if (trainerType == TRAINER_CLASS_PKMN_TRAINER_NATE || trainerType == TRAINER_CLASS_PKMN_TRAINER_ROSA) {
            trainerType = TRAINER_CLASS_PKMN_TRAINER_NATE;
            if (getTrainerGender(GetClientPlayerInfo(sBattleViewEffect->setup.mainModule, 0))) {
                trainerType = TRAINER_CLASS_PKMN_TRAINER_ROSA;
            }
        }
        break;
    case BTL_STUDIO_MODE_PLAYBACK:
        if (trainerType == TRAINER_CLASS_PKMN_TRAINER_NATE || trainerType == TRAINER_CLASS_PKMN_TRAINER_ROSA) {
            trainerType = GetClientTrainerClass(sBattleViewEffect->setup.mainModule, 0);
        }
        break;
    }
    if (!(pos & 1)) {
        switch (trainerType) {
        case TRAINER_CLASS_PKMN_TRAINER_NATE:
            if (BtlvEffect_IsShooterEnabled()) {
                trainerType = TRAINER_CLASS_PKMN_TRAINER_M_180;
            }
            break;
        case TRAINER_CLASS_PKMN_TRAINER_ROSA:
            if (BtlvEffect_IsShooterEnabled()) {
                trainerType = TRAINER_CLASS_PKMN_TRAINER_F_181;
            }
            break;
        case TRAINER_CLASS_PKMN_TRAINER_M_182:
            if (BtlvEffect_IsShooterEnabled()) {
                trainerType = TRAINER_CLASS_PKMN_TRAINER_M_184;
            }
            break;
        case TRAINER_CLASS_PKMN_TRAINER_F_183:
            if (BtlvEffect_IsShooterEnabled()) {
                trainerType = TRAINER_CLASS_PKMN_TRAINER_F_185;
            }
            break;
        }
    } else {
        switch (trainerType) {
        case TRAINER_CLASS_PKMN_TRAINER_NATE:
        case TRAINER_CLASS_PKMN_TRAINER_ROSA:
            if (BtlvEffect_IsShooterEnabled()) {
                trainerType += TRAINER_CLASS_PKMN_TRAINER_M_180;
            }
            break;
        case TRAINER_CLASS_PKMN_TRAINER_M_182:
            if (BtlvEffect_IsShooterEnabled()) {
                trainerType = TRAINER_CLASS_PKMN_TRAINER_M_184;
            }
            break;
        case TRAINER_CLASS_PKMN_TRAINER_F_183:
            if (BtlvEffect_IsShooterEnabled()) {
                trainerType = TRAINER_CLASS_PKMN_TRAINER_F_185;
            }
            break;
        }
    }
    BtlvMcss_AddTrainer(sBattleViewEffect->mcss, trainerType, pos);
    if (x != 0 || y != 0 || z != 0) {
        BtlvMcss_SetPosition(sBattleViewEffect->mcss, pos, x, y, z);
    }
    sBattleViewEffect->trainers[pos - 8] = pos;
}

void BattleViewEffect_DelTrainer(BattleViewMultiCellSpritePosition pos) {
    if (sBattleViewEffect->trainers[pos - 8] != -1) {
        BtlvMcss_Remove(sBattleViewEffect->mcss, pos);
        sBattleViewEffect->trainers[pos - 8] = -1;
    }
}

void BtlvEffect_SetPokeAnimeSpeed(u8 viewPosition, fx32 speed) {
    BtlvMcss_SetAnimSpeed(sBattleViewEffect->mcss, viewPosition, speed);
}

void BtlvEffect_AddGauge(BtlMainModule *mainModule, BattleMon *mon, u32 viewPosition) {
    switch (sBattleViewEffect->setup.battleStyle) {
    case BTL_STYLE_TRIPLE:
        BtlvGauge_SetBattleMon(sBattleViewEffect->gauge, mainModule, mon, BTL_STYLE_TRIPLE, viewPosition);
        break;
    case BTL_STYLE_ROTATION:
        BtlvGauge_SetBattleMon(sBattleViewEffect->gauge, mainModule, mon, BTL_STYLE_ROTATION, viewPosition);
        break;
    default:
        BtlvGauge_SetBattleMon(sBattleViewEffect->gauge, mainModule, mon, BTL_STYLE_SINGLE, viewPosition);
        break;
    }
}

void BtlvEffect_AddGaugeByPkm(PokeDexSave *pokedex, PartyPkm *pkm, u32 viewPosition) {
    switch (sBattleViewEffect->setup.battleStyle) {
    case BTL_STYLE_TRIPLE:
        BtlvGauge_SetPartyPkm(sBattleViewEffect->gauge, pokedex, pkm, BTL_STYLE_TRIPLE, viewPosition);
        break;
    case BTL_STYLE_ROTATION:
        BtlvGauge_SetPartyPkm(sBattleViewEffect->gauge, pokedex, pkm, BTL_STYLE_ROTATION, viewPosition);
        break;
    default:
        BtlvGauge_SetPartyPkm(sBattleViewEffect->gauge, pokedex, pkm, BTL_STYLE_SINGLE, viewPosition);
        break;
    }
}

void BtlvEffect_DelGauge(u32 viewPosition) {
    BtlvGauge_Hide(sBattleViewEffect->gauge, viewPosition);
}

void BtlvEffect_CalcGaugeHP(u32 viewPosition, s32 hp) {
    BtlvGauge_StartHpChange(sBattleViewEffect->gauge, viewPosition, hp);
}

void BtlvEffect_CalcGaugeHPAtOnce(u32 viewPosition, s32 hp) {
    BtlvGauge_SetHpAtOnce(sBattleViewEffect->gauge, viewPosition, hp);
}

void BtlvEffect_CalcGaugeExp(u32 viewPosition, s32 exp, BattleMon *mon) {
    int level = GetBattleMonStat(mon, BATTLEMON_LEVEL);

    if (level < 100) {
        BtlvGauge_StartExpGain(sBattleViewEffect->gauge, viewPosition, exp);
    }
}

void BtlvEffect_CalcGaugeExpLevelUp(u32 viewPosition, BattleMon *mon) {
    BtlvGauge_StartLevelUp(sBattleViewEffect->gauge, mon, viewPosition);
}

void BtlvEffect_SetGaugeFlag(void) {
    BtlvGauge_RequestNumberToggle(sBattleViewEffect->gauge);
}

BOOL BtlvEffect_CheckExecuteGauge(void) {
    return BtlvGauge_IsBusy(sBattleViewEffect->gauge);
}

void BattleViewEffect_SetGaugeDrawEnableBySide(BOOL visible, u32 side) {
    BtlvGauge_SetSideVisible(sBattleViewEffect->gauge, visible, side);
}

void BattleViewEffect_SetGaugeDrawEnable(BOOL visible, u32 viewPosition) {
    BtlvGauge_SetVisible(sBattleViewEffect->gauge, visible, viewPosition);
}

void BtlvEffect_SetGaugeStatus(u32 status, u8 pos) {
    BtlvGauge_SetStatus(sBattleViewEffect->gauge, status, pos);
}

void BtlvEffect_GaugeAction(u32 viewPosition) {
    BtlvGauge_StartShake(sBattleViewEffect->gauge, viewPosition);
}

BOOL BtlvEffect_CheckGaugeExist(u32 viewPosition) {
    return BtlvGauge_IsShown(sBattleViewEffect->gauge, viewPosition);
}

BOOL BtlvEffect_GetGaugeStatus(u32 viewPosition, u32 *color, u32 *status) {
    return BtlvGauge_GetStatus(sBattleViewEffect->gauge, viewPosition, color, status);
}

void BtlvEffect_AddBallGauge(const BtlvBGaugeParam *param) {
    sBattleViewEffect->ballGauges[param->side] = BtlvBGauge_Create(param, sBattleViewEffect->heapId);
}

void BtlvEffect_DelBallGauge(u32 side) {
    BtlvBGauge_Delete(sBattleViewEffect->ballGauges[side]);
}

BOOL BtlvEffect_IsBallGaugeBusy(u32 side) {
    return BtlvBGauge_IsBusy(sBattleViewEffect->ballGauges[side]);
}

void BtlvEffect_StartPaletteFade(u32 target, u8 evy, u8 targetEvy, u8 wait, u16 color) {
    if (target == BATTLE_VIEW_EFFECT_FADE_STAGE || target == BATTLE_VIEW_EFFECT_FADE_STAGE_FIELD ||
        target == BATTLE_VIEW_EFFECT_FADE_ALL) {
        BtlvStage_StartPaletteFade(sBattleViewEffect->stage, evy, targetEvy, wait, color);
    }
    if (target == BTLV_EFFECT_FADE_FIELD || target == BATTLE_VIEW_EFFECT_FADE_STAGE_FIELD ||
        target == BATTLE_VIEW_EFFECT_FADE_ALL) {
        BtlvField_StartPaletteFade(sBattleViewEffect->field, evy, targetEvy, wait, color);
    }
    if (target == BATTLE_VIEW_EFFECT_FADE_PALETTES || target == BATTLE_VIEW_EFFECT_FADE_ALL) {
        PaletteFade_StartFade(sBattleViewEffect->palFade, 1 << PALFADE_BUFFER_MAIN_BG, 0xff00, wait, evy, targetEvy,
                              color, sBattleViewEffect->tcbManager);
    }
}

BOOL BtlvEffect_IsPaletteFading(u32 target) {
    BOOL stage = FALSE;
    BOOL field = FALSE;
    BOOL palette = FALSE;

    if (target == BATTLE_VIEW_EFFECT_FADE_STAGE || target == BATTLE_VIEW_EFFECT_FADE_STAGE_FIELD ||
        target == BATTLE_VIEW_EFFECT_FADE_ALL) {
        stage = BtlvStage_IsPaletteFading(sBattleViewEffect->stage);
    }
    if (target == BTLV_EFFECT_FADE_FIELD || target == BATTLE_VIEW_EFFECT_FADE_STAGE_FIELD ||
        target == BATTLE_VIEW_EFFECT_FADE_ALL) {
        field = BtlvField_IsPaletteFading(sBattleViewEffect->field);
    }
    if (target == BATTLE_VIEW_EFFECT_FADE_PALETTES || target == BATTLE_VIEW_EFFECT_FADE_ALL) {
        palette = PaletteFade_GetActiveMask(sBattleViewEffect->palFade) != 0;
    }
    if (stage == TRUE || field == TRUE || palette == TRUE) {
        return TRUE;
    }
    return FALSE;
}

void BtlvEffect_SetVanish(u32 target, BOOL hide) {
    switch (target) {
    case BATTLE_VIEW_EFFECT_VANISH_STAGE:
        BtlvStage_SetVanish(sBattleViewEffect->stage, BTLV_STAGE_SIDE_BOTH, hide);
        break;
    case BTLV_EFFECT_VANISH_FIELD:
        BtlvField_SetHidden(sBattleViewEffect->field, hide);
        break;
    case BATTLE_VIEW_EFFECT_VANISH_BG3:
        GFL_BGSysSetBGEnabled(3, hide ^ 1);
        break;
    case BATTLE_VIEW_EFFECT_VANISH_STAGE_SIDE_1ST:
        BtlvStage_SetVanish(sBattleViewEffect->stage, 0, hide);
        break;
    case BATTLE_VIEW_EFFECT_VANISH_STAGE_SIDE_2ND:
        BtlvStage_SetVanish(sBattleViewEffect->stage, 1, hide);
        break;
    }
}

void BtlvEffect_StartRotation(u8 mode, u32 side, u32 playSe) {
    BattleViewEffectRotateWork *work = GFL_HeapAllocate(
        HEAPID_TAIL(sBattleViewEffect->heapId), sizeof(BattleViewEffectRotateWork), FALSE, "btlv_effect.c", 0x602);

    // BUG: mode 1 starts no task, so nothing frees its work
    if (mode != BTLV_EFFECT_ROTATE_NONE) {
        work->seq = ROTATE_SEQUENCE_WAIT_EFFECTS;
        work->dir = mode != BTLV_EFFECT_ROTATE_THIRD;
        work->side = side;
        work->playSe = playSe;
        sBattleViewEffect->rotateTasks |= BtlvEffect_PosBit(side);
        BtlvEffect_AddTask(GFL_TCBMgrAddTask(sBattleViewEffect->tcbManager, BattleViewEffect_RotateTask, work, 0),
                           BattleViewEffect_RotateTaskEnd, BTLV_EFFECT_TASK_PERSISTENT);
#ifdef BUGFIX
    } else {
        GFL_HeapFree(work);
#endif
    }
}

void BtlvEffect_SwapPokemon(u8 pos1, u8 pos2) {
    BtlvMcss_SwapPositions(sBattleViewEffect->mcss, pos1, pos2);
}

s32 BattleViewEffect_GetTrainerIndex(BattleViewMultiCellSpritePosition pos) {
    return sBattleViewEffect->trainers[pos - 8];
}

void BtlvEffect_CreateTimer(u16 gameLimitTime, u16 cmdLimitTime) {
    BtlvTimer_Start(sBattleViewEffect->timer, gameLimitTime, cmdLimitTime);
}

void BtlvEffect_SetTimerVisible(int which, BOOL visible, BOOL restart) {
    BtlvTimer_SetVisible(sBattleViewEffect->timer, which, visible, restart);
}

BOOL BtlvEffect_IsTimeUp(int which) {
    return BtlvTimer_IsTimeUp(sBattleViewEffect->timer, which);
}

BOOL BtlvEffect_CheckExistPokemon(u8 pos) {
    return BtlvMcss_GetVanish(sBattleViewEffect->mcss, pos);
}

void BtlvEffect_ZoomCamera(u32 pos, u32 mode, int frames, int wait, int brakeFrames) {
    VecFx32 camPos;
    VecFx32 camTarget;

    if (pos & 1) {
        BattleViewEffect_GetZoomCameraPositionTarget(pos, &camPos, &camTarget);
        switch (mode) {
        case BATTLE_VIEW_EFFECT_ZOOM_SET:
            BtlvCamera_SetPosTarget(sBattleViewEffect->camera, &camPos, &camTarget);
            break;
        case BTLV_EFFECT_ZOOM_MOVE:
            BtlvCamera_MoveTo(sBattleViewEffect->camera, &camPos, &camTarget, frames, wait, brakeFrames);
            break;
        }
    } else {
        switch (sBattleViewEffect->setup.battleStyle) {
        case BTL_STYLE_SINGLE:
            BtlvEffect_Start(0x23f);
            break;
        case BTL_STYLE_DOUBLE:
            if (pos == BTLV_MCSS_POS_PLAYER_1) {
                BtlvEffect_Start(0x240);
            } else {
                BtlvEffect_Start(0x241);
            }
            break;
        case BTL_STYLE_TRIPLE:
            if (pos == BTLV_MCSS_POS_PLAYER_1) {
                BtlvEffect_Start(0x242);
            } else if (pos == BTLV_MCSS_POS_PLAYER_2) {
                BtlvEffect_Start(0x23f);
            } else {
                BtlvEffect_Start(0x243);
            }
            break;
        case BTL_STYLE_ROTATION:
            BtlvEffect_Start(0x245);
            break;
        }
    }
}

static void BattleViewEffect_GetZoomCameraPositionTarget(u32 viewPosition, VecFx32 *camPos, VecFx32 *camTarget) {
    BtlvMcss_GetDefaultPos(sBattleViewEffect->mcss, camTarget, viewPosition);
    camPos->x = camTarget->x + 0x4b33;
    camPos->y = camTarget->y + 0x2299;
    camPos->z = camTarget->z + 0x99cd;
    camTarget->y += FX32_CONST(2);
}

BtlvEffect *BtlvEffect_GetWork(void) {
    return sBattleViewEffect;
}

BtlvCamera *BattleViewEffect_GetCamera(void) {
    return sBattleViewEffect->camera;
}

BtlvMcss *BtlvEffect_GetMcss(void) {
    return sBattleViewEffect->mcss;
}

BtlvStage *BtlvEffect_GetStage(void) {
    return sBattleViewEffect->stage;
}

BtlvGauge *BtlvEffect_GetGauge(void) {
    return sBattleViewEffect->gauge;
}

VM *BtlvEffect_GetEffvm(void) {
    return sBattleViewEffect->effectVM;
}

TCBManager *BtlvEffect_GetTCBManager(void) {
    return sBattleViewEffect->tcbManager;
}

PaletteFade *BtlvEffect_GetPaletteFade(void) {
    return sBattleViewEffect->palFade;
}

BtlvClact *BtlvEffect_GetClact(void) {
    return sBattleViewEffect->cellActor;
}

BtlvBg *BattleViewEffect_GetBg(void) {
    return sBattleViewEffect->bg;
}

u32 BtlvEffect_GetBattleStyle(void) {
    return sBattleViewEffect->setup.battleStyle;
}

u32 BtlvEffect_GetBattleType(void) {
    return sBattleViewEffect->setup.battleType;
}

BOOL BattleViewEffect_IsMulti(void) {
    return sBattleViewEffect->setup.multi;
}

u16 BattleViewEffect_GetTrainerType(u32 pos) {
    return sBattleViewEffect->setup.trainerTypes[pos];
}

BtlMainModule *BtlvEffect_GetMainModule(void) {
    return sBattleViewEffect->setup.mainModule;
}

BtlvScu *BattleViewEffect_GetUpperScreen(void) {
    return sBattleViewEffect->setup.upperScreen;
}

BOOL BtlvEffect_IsPinchBgm(void) {
    return BtlvGauge_IsPinch(sBattleViewEffect->gauge);
}

void BtlvEffect_PlayBgm(u32 bgm) {
    if (BtlvGauge_IsPinch(sBattleViewEffect->gauge)) {
        BtlvGauge_SetPinch(sBattleViewEffect->gauge, FALSE);
        GFL_SndBGMPop();
    }
    BtlvGauge_SetNoPinchBgm(sBattleViewEffect->gauge, TRUE);
    GFL_SndBGMPlay(bgm, 0xffff);
}

void BtlvEffect_SetNoPinchBgm(BOOL noPinchBgm) {
    BtlvGauge_SetNoPinchBgm(sBattleViewEffect->gauge, noPinchBgm);
}

void BtlvEffect_ReserveBgm(u32 bgm) {
    sBattleViewEffect->bgmChanged = TRUE;
    BtlvGauge_SetBgm(sBattleViewEffect->gauge, bgm);
    if (!BtlvGauge_IsPinch(sBattleViewEffect->gauge)) {
        BtlvGauge_SetBgmReplayed(sBattleViewEffect->gauge, TRUE);
    }
}

void BtlvEffect_ReloadField(s32 fieldParam) {
    BtlvField_Reload(BtlvEffect_GetWork()->field, fieldParam);
}

BOOL BtlvEffect_IsBgmChanged(void) {
    return sBattleViewEffect->bgmChanged;
}

void BtlvEffect_PlayBgmNoPinch(u32 bgm) {
    if (BtlvGauge_IsPinch(sBattleViewEffect->gauge) == TRUE) {
        GFL_SndBGMPop();
    }
    BtlvGauge_SetNoPinchBgm(sBattleViewEffect->gauge, TRUE);
    BtlvGauge_SetPinch(sBattleViewEffect->gauge, FALSE);
    GFL_SndBGMPlay(bgm, 0xffff);
}

void BtlvEffect_SetState(u32 state) {
    sBattleViewEffect->state = state;
}

u32 BtlvEffect_GetState(void) {
    return sBattleViewEffect->state;
}

void BtlvEffect_SetMuteSE(u32 mute) {
    sBattleViewEffect->muteSE = mute;
}

u32 BattleViewEffect_GetMuteSE(void) {
    return sBattleViewEffect->muteSE;
}

BOOL BtlvEffect_IsShooterEnabled(void) {
    BOOL result = FALSE;

    if (sBattleViewEffect->setup.mainModule != NULL) {
        result = IsShooterEnabled(sBattleViewEffect->setup.mainModule);
    }
    return result;
}

BOOL BtlvEffect_IsBagEnabled(void) {
    BOOL result = FALSE;

    if (sBattleViewEffect->setup.mainModule != NULL) {
        result = IsBagEnabled(sBattleViewEffect->setup.mainModule);
    }
    return result;
}

void BattleViewEffect_SetPokemonReverse(u32 byPos) {
    BattleViewMultiCellSpritePosition pos;

    for (pos = BTLV_MCSS_POS_FIRST; pos < BTLV_MCSS_POS_TRAINER; pos++) {
        if (BtlvMcss_Exists(sBattleViewEffect->mcss, pos)) {
            BtlvMcss_SetReverse(sBattleViewEffect->mcss, pos, byPos);
        }
    }
}

void BtlvEffect_AddTask(TCB *tcb, void (*endFunc)(TCB *tcb), u32 group) {
    int slot = BattleViewEffect_GetFreeTaskSlot();

    sBattleViewEffect->tasks[slot] = tcb;
    sBattleViewEffect->taskCallbacks[slot] = endFunc;
    sBattleViewEffect->taskGroups[slot] = group;
}

static int BattleViewEffect_FindTask(TCB *tcb) {
    int i;

    for (i = 0; i < BATTLE_VIEW_EFFECT_TASK_MAX; i++) {
        if (sBattleViewEffect->tasks[i] == tcb) {
            break;
        }
    }
    return i;
}

void BtlvEffect_EndTask(TCB *tcb) {
    int slot = BattleViewEffect_FindTask(tcb);
    void *data;

    if (tcb != NULL) {
        data = GFL_TCBGetData(tcb);
        if (sBattleViewEffect->taskCallbacks[slot] != NULL) {
            sBattleViewEffect->taskCallbacks[slot](tcb);
        }
        if (data != NULL) {
            GFL_HeapFree(data);
        }
        GFL_TCBRemove(tcb);
        sBattleViewEffect->tasks[slot] = NULL;
        sBattleViewEffect->taskCallbacks[slot] = NULL;
    }
}

void BattleViewEffect_EndTaskGroup(u32 group) {
    int i;

    for (i = 0; i < BATTLE_VIEW_EFFECT_TASK_MAX; i++) {
        if (sBattleViewEffect->tasks[i] != NULL && group == sBattleViewEffect->taskGroups[i]) {
            BtlvEffect_EndTask(sBattleViewEffect->tasks[i]);
        }
    }
}

void BtlvEffect_SetIdleEffectMode(u32 mode) {
    sBattleViewEffect->idleEffectMode = mode;
    if (sBattleViewEffect->idleEffectMode != BTLV_IDLE_EFFECT_COMMAND) {
        sBattleViewEffect->idleEffectSequence = IDLE_SEQUENCE_WAIT;
        sBattleViewEffect->idleEffectTimer = 0;
    }
    if (mode == BTLV_IDLE_EFFECT_WAIT_MSG) {
        BtlvMcss_SaveVanish(sBattleViewEffect->mcss);
    }
}

void BtlvEffect_StopIdleEffect(void) {
    BattleViewEffect_Stop();
    if (sBattleViewEffect->idleEffectMode == BTLV_IDLE_EFFECT_WAIT_MSG &&
        BtlSetup_IsBattleType(sBattleViewEffect->setup.mainModule, BTL_SETUP_FLAG_MSG_IDLE_EFFECTS)) {
        BtlvEffect_Start(0x251);
    } else {
        BtlvEffect_Start(0x236);
    }
    sBattleViewEffect->idleEffectMode = BATTLE_VIEW_IDLE_EFFECT_OFF;
}

void BtlvEffect_RestartIdleEffect(u32 mode) {
    BattleViewEffect_Stop();
    sBattleViewEffect->idleEffectMode = mode;
    sBattleViewEffect->idleEffectSequence = IDLE_SEQUENCE_WAIT;
    sBattleViewEffect->idleEffectTimer = 0;
}

void BtlvEffect_SetAbility(u32 viewPosition, u32 ability) {
    sBattleViewEffect->abilities[viewPosition] = ability;
}

u32 BtlvEffect_GetAbility(u8 viewPosition) {
    return sBattleViewEffect->abilities[viewPosition];
}

void BtlvEffect_ReleaseVoices(void) {
    BattleViewEffectVM_ReleaseVoices(sBattleViewEffect->effectVM);
}

void BtlvEffect_ClearVoices(void) {
    BattleViewEffectVM_ClearLastEffect(sBattleViewEffect->effectVM);
}

static int BattleViewEffect_GetFreeTaskSlot(void) {
    int i;

    for (i = 0; i < BATTLE_VIEW_EFFECT_TASK_MAX; i++) {
        if (sBattleViewEffect->tasks[i] == NULL) {
            break;
        }
    }
    if (i == BATTLE_VIEW_EFFECT_TASK_MAX) {
        BtlvEffect_EndTask(sBattleViewEffect->tasks[0]);
        i = 0;
    }
    return i;
}

static void BattleViewEffect_EndAllTasks(void) {
    int i;

    for (i = 0; i < BATTLE_VIEW_EFFECT_TASK_MAX; i++) {
        if (sBattleViewEffect->tasks[i] != NULL) {
            BtlvEffect_EndTask(sBattleViewEffect->tasks[i]);
        }
    }
}

static void BattleViewEffect_VBlankTask(TCB *tcb, void *data) {
    ClActSys_VBlank();
    PaletteFade_Transfer(sBattleViewEffect->palFade);
}

static void BattleViewEffect_BlinkTask(TCB *tcb, void *data) {
    BattleViewEffectDamage *work = data;

    if (work->wait != 0) {
        work->wait--;
        return;
    }
    switch (work->seq) {
    case BLINK_SEQUENCE_FADE:
        if (!work->hidden) {
            BtlvMcss_StartPaletteFade(sBattleViewEffect->mcss, work->pos, 16, 16, 0, work->color);
        }
        work->wait = 3;
        work->seq = BLINK_SEQUENCE_HIDE;
        break;
    case BLINK_SEQUENCE_HIDE:
        if (!work->hidden) {
            BtlvMcss_SetVanish(sBattleViewEffect->mcss, work->pos, TRUE);
        }
        work->wait = 3;
        work->seq = BLINK_SEQUENCE_SHOW;
        break;
    case BLINK_SEQUENCE_SHOW:
        work->seq = BLINK_SEQUENCE_FADE;
        if (!work->hidden) {
            BtlvMcss_SetVanish(sBattleViewEffect->mcss, work->pos, FALSE);
            BtlvMcss_StartPaletteFade(sBattleViewEffect->mcss, work->pos, 0, 0, 0, 0x7fff);
        }
        work->wait = 3;
        if (--work->count == 0) {
            BtlvEffect_EndTask(tcb);
        }
        break;
    }
}

static void BattleViewEffect_DamageTaskEnd(TCB *tcb) {
    BattleViewEffectDamage *work = GFL_TCBGetData(tcb);

    sBattleViewEffect->damageTasks &= BtlvEffect_PosBit(work->pos) ^ 0xffffffff;
}

static void BattleViewEffect_SubstituteTask(TCB *tcb, void *data) {
    BattleViewEffectChange *work = data;

    switch (work->seq) {
    case CHANGE_SEQUENCE_START_HIDE:
        BattleViewEffectVM_Start(sBattleViewEffect->effectVM, work->viewPosition, 0xff, 0x253, NULL);
        sBattleViewEffect->executing = TRUE;
        work->seq++;
        break;
    case CHANGE_SEQUENCE_WAIT_HIDE:
        if (sBattleViewEffect->executing) {
            break;
        }
        if (BtlvMcss_GetFlags(sBattleViewEffect->mcss, work->viewPosition) & BTLV_MCSS_FLAG_SUBSTITUTE_ACTIVE) {
            BattleViewEffectVM_Start(sBattleViewEffect->effectVM, work->viewPosition, 0xff, 0x264, NULL);
            sBattleViewEffect->executing = TRUE;
        }
        work->seq++;
        break;
    case CHANGE_SEQUENCE_MOSAIC_OUT:
        if (sBattleViewEffect->executing) {
            break;
        }
        BtlvMcss_MoveAlpha(sBattleViewEffect->mcss, work->viewPosition, BTLV_EFFTOOL_MOVE_JUMP, 16, 0, 0, 0);
        BtlvMcss_MoveLevel(sBattleViewEffect->mcss, work->viewPosition, BTLV_EFFTOOL_MOVE_STEP, 8, 8, 1, 0);
        BattleViewEffectVM_PlaySEAt(sBattleViewEffect->effectVM, SEQ_SE_W048_01, 1, EFFECT_VM_ATTACKER, -500, 127, 0, 0,
                                    0);
        BattleViewEffectVM_SlideSE(sBattleViewEffect->effectVM, 1, EFFECT_VM_SE_MOVE_ONCE, EFFECT_VM_SE_PARAM_VOLUME,
                                   127, 0, 30, 10, 0, 0);
        work->seq++;
        break;
    case CHANGE_SEQUENCE_RELOAD:
        if (!BtlvMcss_IsBusy(sBattleViewEffect->mcss, work->viewPosition)) {
            BtlvMcss_ReloadSprite(sBattleViewEffect->mcss, work->viewPosition, &work->info);
            work->seq++;
        }
        break;
    case CHANGE_SEQUENCE_MOSAIC_IN:
        BtlvMcss_MoveLevel(sBattleViewEffect->mcss, work->viewPosition, BTLV_EFFTOOL_MOVE_STEP, 0, 8, 1, 0);
        work->seq++;
        break;
    case CHANGE_SEQUENCE_WAIT_MOSAIC_IN:
        if (BtlvMcss_IsBusy(sBattleViewEffect->mcss, work->viewPosition)) {
            break;
        }
        BattleViewEffectVM_PlaySEAt(sBattleViewEffect->effectVM, SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 0, 0, 0, 0, 0);
        BtlvMcss_MoveAlpha(sBattleViewEffect->mcss, work->viewPosition, BTLV_EFFTOOL_MOVE_JUMP, 31, 0, 0, 0);
        if (BtlvMcss_GetFlags(sBattleViewEffect->mcss, work->viewPosition) & BTLV_MCSS_FLAG_SUBSTITUTE_ACTIVE) {
            BattleViewEffectVM_Start(sBattleViewEffect->effectVM, work->viewPosition, 0xff, 0x265, NULL);
            sBattleViewEffect->executing = TRUE;
        }
        work->seq++;
        break;
    case CHANGE_SEQUENCE_SHOW:
        if (sBattleViewEffect->executing) {
            break;
        }
        BattleViewEffectVM_Start(sBattleViewEffect->effectVM, work->viewPosition, 0xff, 0x254, NULL);
        sBattleViewEffect->executing = TRUE;
        work->seq++;
        break;
    case CHANGE_SEQUENCE_WAIT_SHOW:
        if (!sBattleViewEffect->executing) {
            BtlvEffect_EndTask(tcb);
        }
        break;
    }
}

static void BattleViewEffect_ChangeTaskEnd(TCB *tcb) {
    BattleViewEffectChange *work = GFL_TCBGetData(tcb);

    sBattleViewEffect->changeTasks &= BtlvEffect_PosBit(work->viewPosition) ^ 0xffffffff;
}

static void BattleViewEffect_RotateTask(TCB *tcb, void *data) {
    BattleViewEffectRotateWork *work = data;

    switch (work->seq) {
    case ROTATE_SEQUENCE_WAIT_EFFECTS:
        if ((sBattleViewEffect->damageTasks | sBattleViewEffect->executing | sBattleViewEffect->changeTasks) != 0) {
            break;
        }
        work->seq++;
        // fallthrough
    case ROTATE_SEQUENCE_START:
        BtlvMcss_StartRotation(sBattleViewEffect->mcss, work->side, work->dir, work->playSe);
        work->seq++;
        break;
    case ROTATE_SEQUENCE_WAIT_ANIMATION:
        if (!BtlvStage_IsAnimating(sBattleViewEffect->stage) && !BtlvMcss_IsAnyBusy(sBattleViewEffect->mcss)) {
            BtlvEffect_EndTask(tcb);
        }
        break;
    }
}

static void BattleViewEffect_RotateTaskEnd(TCB *tcb) {
    BattleViewEffectRotateWork *work = GFL_TCBGetData(tcb);

    sBattleViewEffect->rotateTasks &= BtlvEffect_PosBit(work->side) ^ 0xffffffff;
}

static void BattleViewEffect_DelayedMoveTask(TCB *tcb, void *data) {
    BattleViewEffectQueued *work = data;

    if (!BtlvEffect_IsBusy()) {
        BattleViewEffectVM_Start(sBattleViewEffect->effectVM, work->atkPos, work->defPos, work->effNo, work->param);
        sBattleViewEffect->executing = TRUE;
        BtlvEffect_EndTask(tcb);
    }
}

static void BattleViewEffect_DelayedMoveTaskEnd(TCB *tcb) {
    BattleViewEffectQueued *work = GFL_TCBGetData(tcb);

    if (work->param != NULL) {
        GFL_HeapFree(work->param);
    }
}

static void BattleViewEffect_UpdateIdleEffect(void) {
    u32 keys = GCTX_HIDGetPressedKeys();
    BOOL touched = GFL_HIDIsTouchPressed();
    s32 pick;
    u32 effect;

    if (sBattleViewEffect->idleEffectMode == BATTLE_VIEW_IDLE_EFFECT_OFF) {
        return;
    }
    if (sBattleViewEffect->idleEffectMode != BTLV_IDLE_EFFECT_COMMAND &&
        sBattleViewEffect->idleEffectMode != BTLV_IDLE_EFFECT_WAIT_MSG && (keys != 0 || touched)) {
        BattleViewEffect_Stop();
        BtlvEffect_Start(0x252);
        sBattleViewEffect->idleEffectSequence = IDLE_SEQUENCE_WAIT;
        sBattleViewEffect->idleEffectTimer = 0;
    }
    switch (sBattleViewEffect->idleEffectSequence) {
    case IDLE_SEQUENCE_WAIT:
        if (sBattleViewEffect->idleEffectTimer < sBattleViewEffect->idleEffectWait) {
            sBattleViewEffect->idleEffectTimer++;
            return;
        }
        sBattleViewEffect->idleEffectSequence = IDLE_SEQUENCE_PLAY;
        // fallthrough
    case IDLE_SEQUENCE_PLAY:
        if (BtlvEffect_IsBusy()) {
            break;
        }
        if (sBattleViewEffect->idleEffectMode == BTLV_IDLE_EFFECT_WAIT_MSG &&
            BtlSetup_IsBattleType(sBattleViewEffect->setup.mainModule, BTL_SETUP_FLAG_MSG_IDLE_EFFECTS)) {
            do {
                pick = GFL_RandomMTRange(2);
            } while (sBattleViewEffect->idleEffectLast == pick);
            sBattleViewEffect->idleEffectLast = pick;
            effect = sIdleEffectsWaitMessage[sBattleViewEffect->idleEffectLast];
        } else {
            do {
                pick = GFL_RandomMTRange(6);
            } while (sBattleViewEffect->idleEffectLast == pick);
            sBattleViewEffect->idleEffectLast = pick;
            effect = sIdleEffects[sBattleViewEffect->idleEffectLast];
        }
        BtlvEffect_Start(effect);
        sBattleViewEffect->executing = TRUE;
        break;
    }
}

void BattleViewEffectTool_CalculationStep(fx32 start, fx32 end, fx32 *step, fx32 frames) {
    *step = 0;
    if (end - start != 0) {
        if (frames == 0) {
            frames = FX32_ONE;
        }
        *step = FX_Div(end - start, frames);
        if (*step == 0) {
            if (end > start) {
                *step = 1;
            } else {
                *step = -1;
            }
        }
    }
}

void BtlvEffTool_CalcStepVec(const VecFx32 *start, const VecFx32 *end, VecFx32 *step, fx32 frames) {
    step->x = 0;
    step->y = 0;
    step->z = 0;
    if (frames == 0) {
        frames = FX32_ONE;
    }
    if (end->x - start->x != 0) {
        step->x = FX_Div(end->x - start->x, frames);
        if (step->x == 0) {
            if (end->x > start->x) {
                step->x = 1;
            } else {
                step->x = -1;
            }
        }
    }
    if (end->y - start->y != 0) {
        step->y = FX_Div(end->y - start->y, frames);
        if (step->y == 0) {
            if (end->y > start->y) {
                step->y = 1;
            } else {
                step->y = -1;
            }
        }
    }
    if (end->z - start->z != 0) {
        step->z = FX_Div(end->z - start->z, frames);
        if (step->z == 0) {
            if (end->z > start->z) {
                step->z = 1;
            } else {
                step->z = -1;
            }
        }
    }
}

void BtlvEffTool_Step(fx32 *value, fx32 *step, const fx32 *end, BOOL *done) {
    *value += *step;
    if (*step < 0) {
        if (*value <= *end) {
            *value = *end;
        } else if (done != NULL) {
            *done = FALSE;
        }
    } else {
        if (*value >= *end) {
            *value = *end;
        } else if (done != NULL) {
            *done = FALSE;
        }
    }
}

BOOL BtlvEffTool_Move(BtlvEffToolMove *move, VecFx32 *value) {
    BOOL done = TRUE;

    switch (move->type) {
    case BTLV_EFFTOOL_MOVE_JUMP:
        value->x = move->end.x;
        value->y = move->end.y;
        value->z = move->end.z;
        break;
    case BTLV_EFFTOOL_MOVE_STEP:
    case BTLV_EFFTOOL_MOVE_SCROLL:
        if (move->wait == 0) {
            move->wait = move->waitReset;
            BtlvEffTool_Step(&value->x, &move->step.x, &move->end.x, &done);
            BtlvEffTool_Step(&value->y, &move->step.y, &move->end.y, &done);
            BtlvEffTool_Step(&value->z, &move->step.z, &move->end.z, &done);
        } else {
            move->wait--;
            done = FALSE;
        }
        break;
    case BTLV_EFFTOOL_MOVE_SWING:
    case BTLV_EFFTOOL_MOVE_SHAKE:
        if (move->wait == 0) {
            move->wait = move->waitReset;
            value->x += move->step.x;
            value->y += move->step.y;
            value->z += move->step.z;
            if (--move->stepTime == 0) {
                move->count--;
                move->stepTime = move->stepTimeReset;
                if (move->type == BTLV_EFFTOOL_MOVE_SWING ||
                    (move->type == BTLV_EFFTOOL_MOVE_SHAKE && (move->count & 1))) {
                    move->step.x *= -1;
                    move->step.y *= -1;
                    move->step.z *= -1;
                }
            }
        } else {
            move->wait--;
        }
        if (move->count != 0) {
            done = FALSE;
        } else {
            value->x = move->start.x;
            value->y = move->start.y;
            value->z = move->start.z;
        }
        break;
    }
    return done;
}

u32 BtlvEffect_PosBit(u32 bit) {
    return 1 << bit;
}

void BtlvEffect_UpdateTexPaletteFade(BtlvTexPaletteFade *fade) {
    int i;
    NNSG3dResTex *tex;
    u32 size;
    u32 addr;

    if (fade->active) {
        if (fade->wait == 0) {
            fade->wait = fade->waitFrames;
            for (i = 0; i < fade->count; i++) {
                tex = NNS_G3dGetTex(GFL_G3DResGetResData(fade->resources[i]));
                size = tex->plttInfo.sizePltt << 3;
                addr = NNS_GfdGetPlttKeyAddr(tex->plttInfo.vramKey);
                BlendColors((u16 *)((u8 *)tex + tex->plttInfo.ofsPlttData), fade->palettes[i], size / sizeof(u16),
                            fade->evy, fade->color);
                NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_PLTT, addr, fade->palettes[i], size);
            }
            if (fade->evy == fade->targetEvy) {
                fade->active = FALSE;
            } else if (fade->evy > fade->targetEvy) {
                fade->evy--;
            } else {
                fade->evy++;
            }
        } else {
            fade->wait--;
        }
    }
}
