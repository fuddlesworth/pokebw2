#include "types.h"
#include "app/ui/ui_scene.h"
#include "communication/union/union_comm.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "demo/comm_battle/comm_battle_demo.h"
#include "demo/comm_battle/comm_battle_graphic.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/g3d.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_record.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "wifi/login/login.h"

// The screen before and after a link battle. The ROM has no name for this file; "comm_btl_demo.c" is a guess from
// "comm_btl_demo_graphic.c", the name of the file after it, as wifi_bsubway.c is to wifi_bsubway_graphic.c.
//
// Before the battle the trainers' names slide in around a "VS" with their parties as rows of Poké Balls. After it the
// balls show what became of each Pokémon, then each side's number of Pokémon left and "WIN", "LOSE" or "DRAW"

#define TRAINER_MAX 4
#define BALL_MAX 6
// The Poké Balls of a trainer in a battle of four
#define BALL_MAX_MULTI 3
#define SIDE_COUNT 2

// The scenes of the screen, steps of sCommBattleDemoSteps
enum {
    SCENE_START,
    SCENE_RESULT,
    SCENE_DRAW,
    SCENE_COUNT,
};

// The steps of the scenes, by the counter of the scene
enum {
    START_STEP_LOAD_BALLS,
    START_STEP_WAIT_BALLS,
    START_STEP_VS,
};

enum {
    RESULT_STEP_LOAD_BALLS,
    RESULT_STEP_WAIT_BALLS,
    RESULT_STEP_LABELS,
};

enum {
    DRAW_STEP_LOAD,
    DRAW_STEP_LABEL,
    DRAW_STEP_IDLE,
};

// The 3D scenes, each a model with two animations
enum {
    G3D_SCENE_SINGLE_START,
    G3D_SCENE_SINGLE_END,
    G3D_SCENE_MULTI_START,
    G3D_SCENE_MULTI_END,
    G3D_SCENE_VS,
    G3D_SCENE_DRAW,
    G3D_SCENE_COUNT,
};

// The files of the screen's archive
enum {
    FILE_BG_CHARS,
    FILE_BG_PALETTE,
    FILE_BG_SCREEN,
    FILE_SUB_BG_CHARS,
    FILE_SUB_BG_PALETTE,
    FILE_SUB_BG_SCREEN,
    FILE_OBJ_ANIMS,
    FILE_OBJ_CELLS,
    FILE_OBJ_CHARS,
    FILE_OBJ_PALETTE,
    FILE_PARTICLES_VS,
    FILE_PARTICLES_VS_COMPETITION,
    FILE_PARTICLES_RESULT,
    FILE_PARTICLES_BALL,
    FILE_BG_COMPETITION_CHARS,
    FILE_BG_COMPETITION_PALETTE,
    FILE_BG_COMPETITION_SCREEN,
    FILE_SINGLE_START_ANIM1,
    FILE_SINGLE_START_ANIM2,
    FILE_SINGLE_START_MODEL,
    FILE_SINGLE_END_ANIM1,
    FILE_SINGLE_END_ANIM2,
    FILE_SINGLE_END_MODEL,
    FILE_MULTI_START_ANIM1,
    FILE_MULTI_START_ANIM2,
    FILE_MULTI_START_MODEL,
    FILE_MULTI_END_ANIM1,
    FILE_MULTI_END_ANIM2,
    FILE_MULTI_END_MODEL,
    FILE_DRAW_ANIM1,
    FILE_DRAW_ANIM2,
    FILE_DRAW_MODEL,
    FILE_VS_ANIM2,
    FILE_VS_ANIM1,
    FILE_VS_MODEL,
};

// The sequences of the OBJ: the numbers 0 to 6 of the Pokémon left, the labels of the result and the Poké Balls
// 1 to 6 are ANIM_COUNT_0 + 1 to 6
enum {
    ANIM_COUNT_0,
    ANIM_WINDOW = 7,
    ANIM_LOSE,
    ANIM_DRAW,
    ANIM_BALL_HEALTHY,
    ANIM_BALL_SICK,
    ANIM_BALL_FAINTED,
    ANIM_BALL_NONE,
};

// The labels of the result: one on each side, and the one for a draw in the middle
enum {
    LABEL_SIDE0,
    LABEL_SIDE1,
    LABEL_MIDDLE,
    LABEL_COUNT,
};

// The sounds of sCommBattleDemoSE
enum {
    SE_BALL,
    SE_VS,
    SE_RESULT,
    SE_VS_END,
    SE_DRAW,
    SE_COUNT,
};

typedef struct {
    u32 unk0;
} CommBattleDemoBack;

// The screen's OBJ
typedef struct {
    CommBattleDemoGraphic *graphic;
    u16 heapId;
    UIObjResource res;
} CommBattleDemoObj;

// The 3D scene and the particles in front of it
typedef struct {
    CommBattleDemoGraphic *graphic;
    u16 heapId;
    G3DManager *manager;
    u16 scene;
    u8 animEnded;
    u8 sceneLoaded;
    ParticleSystem *particles;
    u8 particleWork[PARTICLE_WORK_SIZE];
    u8 emitterCount;
} CommBattleDemoG3D;

// A trainer's row of Poké Balls, which appear one by one from a frame that depends on the trainer
typedef struct {
    PokemonParty *party;
    CommBattleDemoG3D *g3d;
    u8 type;
    u8 index;
    u8 pkmCount;
    u8 ballCount;
    CellActor *actors[BALL_MAX];
    u32 timer;
    u8 started;
    const u8 *states;
} CommBattleDemoBalls;

typedef struct {
    BattlePlayer *player;
    CommBattleDemoObj *obj;
    CommBattleDemoG3D *g3d;
    Font *font;
    u8 type;
    u8 index;
    u32 gender;
    StringBuf *name;
    BmpWindow *nameWindow;
    CommBattleDemoBalls balls;
    u32 timer;
} CommBattleDemoTrainer;

// The numbers of Pokémon left on each side and the labels of the result
typedef struct {
    u32 unk0;
    CommBattleDemoObj *obj;
    CommBattleDemoG3D *g3d;
    u16 counts[SIDE_COUNT];
    CellActor *countActors[SIDE_COUNT];
    CellActor *labels[LABEL_COUNT];
    u16 timer;
    u8 type;
} CommBattleDemoResult;

typedef struct {
    u16 heapId;
    CommBattleDemoParam *param;
    CommBattleDemoBack back;
    CommBattleDemoObj obj;
    CommBattleDemoG3D g3d;
    CommBattleDemoTrainer trainers[TRAINER_MAX];
    CommBattleDemoResult result;
    CommBattleDemoGraphic *graphic;
    Font *font;
    PrintQueue *printQueue;
    MessageData *messageData;
    UIScene *scene;
    u8 type;
    u32 battleResult;
    int timer;
    int scroll;
} CommBattleDemoWork;

typedef struct {
    u32 palette;
    u32 chars;
    u32 screen;
} CommBattleDemoBackFiles;

static BOOL CommBattleDemoProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CommBattleDemoProc_End(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CommBattleDemoProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static void CommBattleDemo_LoadBG(CommBattleDemoBack *back, HeapID heapId, BOOL competition);
static void CommBattleDemo_EndScene(UIScene *scene, CommBattleDemoWork *work);
static BOOL CommBattleDemoStart_Begin(UIScene *scene, void *param);
static void CommBattleDemo_BindSinglePalettes(CommBattleDemoWork *work);
static void CommBattleDemo_BindMultiPalettes(CommBattleDemoWork *work);
static u32 CommBattleDemo_GetSE(u32 se, BOOL competition);
static BOOL CommBattleDemoStart_Main(UIScene *scene, void *param);
static BOOL CommBattleDemoStart_End(UIScene *scene, void *param);
static BOOL CommBattleDemoResult_Begin(UIScene *scene, void *param);
static BOOL CommBattleDemoResult_Main(UIScene *scene, void *param);
static BOOL CommBattleDemoResult_End(UIScene *scene, void *param);
static BOOL CommBattleDemoDraw_Main(UIScene *scene, void *param);
static BOOL CommBattleDemoDraw_End(UIScene *scene, void *param);
static u16 CommBattleDemo_GetFirstScene(CommBattleDemoParam *param);
static BOOL CommBattleDemo_IsSingle(u8 type);
static BOOL CommBattleDemo_IsStart(u8 type);
static u32 CommBattleDemo_GetBallAnim(PartyPkm *pkm, u32 state);
static void CommBattleDemoBalls_Init(CommBattleDemoBalls *balls, PokemonParty *party, u8 type, u8 index,
                                     CommBattleDemoObj *obj, CommBattleDemoG3D *g3d, const u8 *states);
static void CommBattleDemoBalls_Free(CommBattleDemoBalls *balls);
static void CommBattleDemoBalls_Step(CommBattleDemoBalls *balls, u32 start);
static void CommBattleDemoBalls_Update(CommBattleDemoBalls *balls);
static void CommBattleDemoBalls_Start(CommBattleDemoBalls *balls);
static void CommBattleDemoBalls_SetState(CommBattleDemoBalls *balls, PokemonParty *party, const u8 *states, int index);
static BmpWindow *CommBattleDemo_CreateNameWindow(u8 type, u8 index);
static void CommBattleDemoTrainer_Init(CommBattleDemoTrainer *trainer, u8 type, u8 index, BattlePlayer *player,
                                       CommBattleDemoObj *obj, CommBattleDemoG3D *g3d, Font *font);
static void CommBattleDemoTrainer_UpdateName(CommBattleDemoTrainer *trainer);
static void CommBattleDemoTrainer_Free(CommBattleDemoTrainer *trainer);
static void CommBattleDemoTrainer_Update(CommBattleDemoTrainer *trainer);
static void CommBattleDemoTrainer_PrintName(CommBattleDemoTrainer *trainer, Font *font);
static void CommBattleDemo_InitTrainers(CommBattleDemoWork *work);
static void CommBattleDemo_FreeTrainers(CommBattleDemoWork *work);
static void CommBattleDemo_UpdateTrainers(CommBattleDemoWork *work);
static void CommBattleDemo_StartBalls(CommBattleDemoWork *work);
static void CommBattleDemo_AddRecord(GameRecords *records, u32 id, u32 result);
static void CommBattleDemo_AddRecords(CommBattleDemoWork *work);
static void CommBattleDemoResult_Init(CommBattleDemoResult *result, CommBattleDemoObj *obj, CommBattleDemoG3D *g3d,
                                      u16 count0, u16 count1, u8 type);
static void CommBattleDemoResult_Free(CommBattleDemoResult *result);
static void CommBattleDemoResult_Update(CommBattleDemoResult *result);
static void CommBattleDemoResult_ShowLabel(CommBattleDemoResult *result, u32 label, u32 kind);
static void CommBattleDemoObj_Init(CommBattleDemoObj *obj, CommBattleDemoGraphic *graphic, HeapID heapId);
static void CommBattleDemoObj_Free(CommBattleDemoObj *obj);
static CellActor *CommBattleDemoObj_CreateActor(CommBattleDemoObj *obj, s16 x, s16 y, u16 anim);
static CellActor *CommBattleDemoObj_CreateCount(CommBattleDemoObj *obj, u32 side, u8 count);
static void CommBattleDemoG3D_Init(CommBattleDemoG3D *g3d, CommBattleDemoGraphic *graphic, HeapID heapId);
static void CommBattleDemoG3D_Free(CommBattleDemoG3D *g3d);
static void CommBattleDemoG3D_Draw(CommBattleDemoG3D *g3d);
static void CommBattleDemoG3D_LoadParticles(CommBattleDemoG3D *g3d, u32 file);
static void CommBattleDemoG3D_ClearParticles(CommBattleDemoG3D *g3d);
static void CommBattleDemoG3D_FreeParticles(CommBattleDemoG3D *g3d);
static void CommBattleDemoG3D_AddEmitter(CommBattleDemoG3D *g3d, u16 emitter, const VecFx32 *pos);
static void CommBattleDemoG3D_AddEmitters(CommBattleDemoG3D *g3d, const VecFx32 *pos);
static BOOL CommBattleDemoG3D_BindPalette(G3DActor *actor, u32 plttToMatListIdx, u32 plttNameIdx);
static void CommBattleDemoG3D_LoadScene(CommBattleDemoG3D *g3d, u32 scene);
static void CommBattleDemoG3D_DeleteScene(CommBattleDemoG3D *g3d);
static void CommBattleDemoG3D_FreeScene(CommBattleDemoG3D *g3d);
static BOOL CommBattleDemoG3D_UpdateAnim(CommBattleDemoG3D *g3d);
static void CommBattleDemo_ResetStates(CommBattleDemoParam *param);
static u32 CommBattleDemo_CountLeft(BattlePlayer *player);

// The 3D scenes: the model and its two animations, and the actor that plays them
static const G3DSceneResourceSetup sCommBattleDemoSingleStartResources[] = {
    { ARCID_COMM_BTL_DEMO, FILE_SINGLE_START_MODEL, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_SINGLE_START_ANIM1, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_SINGLE_START_ANIM2, 0, 0 },
};

static const G3DSceneAnimationSetup sCommBattleDemoSingleStartAnims[] = { { 1, 0 }, { 2, 0 } };

static const G3DSceneActorSetup sCommBattleDemoSingleStartActor = {
    0, 0, 0, 0, sCommBattleDemoSingleStartAnims, NELEMS(sCommBattleDemoSingleStartAnims)
};

static const G3DSceneResourceSetup sCommBattleDemoSingleEndResources[] = {
    { ARCID_COMM_BTL_DEMO, FILE_SINGLE_END_MODEL, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_SINGLE_END_ANIM1, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_SINGLE_END_ANIM2, 0, 0 },
};

static const G3DSceneAnimationSetup sCommBattleDemoSingleEndAnims[] = { { 1, 0 }, { 2, 0 } };

static const G3DSceneActorSetup sCommBattleDemoSingleEndActor = {
    0, 0, 0, 0, sCommBattleDemoSingleEndAnims, NELEMS(sCommBattleDemoSingleEndAnims)
};

static const G3DSceneResourceSetup sCommBattleDemoMultiStartResources[] = {
    { ARCID_COMM_BTL_DEMO, FILE_MULTI_START_MODEL, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_MULTI_START_ANIM1, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_MULTI_START_ANIM2, 0, 0 },
};

static const G3DSceneAnimationSetup sCommBattleDemoMultiStartAnims[] = { { 1, 0 }, { 2, 0 } };

static const G3DSceneActorSetup sCommBattleDemoMultiStartActor = {
    0, 0, 0, 0, sCommBattleDemoMultiStartAnims, NELEMS(sCommBattleDemoMultiStartAnims)
};

static const G3DSceneResourceSetup sCommBattleDemoMultiEndResources[] = {
    { ARCID_COMM_BTL_DEMO, FILE_MULTI_END_MODEL, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_MULTI_END_ANIM1, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_MULTI_END_ANIM2, 0, 0 },
};

static const G3DSceneAnimationSetup sCommBattleDemoMultiEndAnims[] = { { 1, 0 }, { 2, 0 } };

static const G3DSceneActorSetup sCommBattleDemoMultiEndActor = {
    0, 0, 0, 0, sCommBattleDemoMultiEndAnims, NELEMS(sCommBattleDemoMultiEndAnims)
};

static const G3DSceneResourceSetup sCommBattleDemoVsResources[] = {
    { ARCID_COMM_BTL_DEMO, FILE_VS_MODEL, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_VS_ANIM1, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_VS_ANIM2, 0, 0 },
};

static const G3DSceneAnimationSetup sCommBattleDemoVsAnims[] = { { 1, 0 }, { 2, 0 } };

static const G3DSceneActorSetup sCommBattleDemoVsActor = {
    0, 0, 0, 0, sCommBattleDemoVsAnims, NELEMS(sCommBattleDemoVsAnims)
};

static const G3DSceneResourceSetup sCommBattleDemoDrawResources[] = {
    { ARCID_COMM_BTL_DEMO, FILE_DRAW_MODEL, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_DRAW_ANIM1, 0, 0 },
    { ARCID_COMM_BTL_DEMO, FILE_DRAW_ANIM2, 0, 0 },
};

static const G3DSceneAnimationSetup sCommBattleDemoDrawAnims[] = { { 1, 0 }, { 2, 0 } };

static const G3DSceneActorSetup sCommBattleDemoDrawActor = {
    0, 0, 0, 0, sCommBattleDemoDrawAnims, NELEMS(sCommBattleDemoDrawAnims)
};

static const G3DSceneSetup sCommBattleDemoScenes[G3D_SCENE_COUNT] = {
    { sCommBattleDemoSingleStartResources, NELEMS(sCommBattleDemoSingleStartResources),
      &sCommBattleDemoSingleStartActor, 1 },
    { sCommBattleDemoSingleEndResources, NELEMS(sCommBattleDemoSingleEndResources), &sCommBattleDemoSingleEndActor, 1 },
    { sCommBattleDemoMultiStartResources, NELEMS(sCommBattleDemoMultiStartResources), &sCommBattleDemoMultiStartActor,
      1 },
    { sCommBattleDemoMultiEndResources, NELEMS(sCommBattleDemoMultiEndResources), &sCommBattleDemoMultiEndActor, 1 },
    { sCommBattleDemoVsResources, NELEMS(sCommBattleDemoVsResources), &sCommBattleDemoVsActor, 1 },
    { sCommBattleDemoDrawResources, NELEMS(sCommBattleDemoDrawResources), &sCommBattleDemoDrawActor, 1 },
};

// The sounds, and those of the Wi-Fi competition
static const u32 sCommBattleDemoSE[SE_COUNT][2] = {
    { SEQ_SE_SYS_65, SEQ_SE_SYS_65 },    { SEQ_SE_SYS_66, SEQ_SE_WCS_02 },   { SEQ_SE_SYS_67, SEQ_SE_WCS_03 },
    { SEQ_SE_TDEMO_009, SEQ_SE_WCS_04 }, { SEQ_SE_W235_03, SEQ_SE_W235_03 },
};

static const UISceneStep sCommBattleDemoSteps[SCENE_COUNT] = {
    { CommBattleDemoStart_Begin, NULL, CommBattleDemoStart_Main, NULL, CommBattleDemoStart_End },
    { CommBattleDemoResult_Begin, NULL, CommBattleDemoResult_Main, NULL, CommBattleDemoResult_End },
    { NULL, NULL, CommBattleDemoDraw_Main, NULL, CommBattleDemoDraw_End },
};

const GameProcFunctions CommBattleDemoProc = { CommBattleDemoProc_Init, CommBattleDemoProc_Main,
                                               CommBattleDemoProc_End };

// The background of the main screen: the usual one and the Wi-Fi competition's
static const CommBattleDemoBackFiles sCommBattleDemoBackFiles[] = {
    { FILE_BG_PALETTE, FILE_BG_CHARS, FILE_BG_SCREEN },
    { FILE_BG_COMPETITION_PALETTE, FILE_BG_COMPETITION_CHARS, FILE_BG_COMPETITION_SCREEN },
};

static BOOL CommBattleDemoProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    CommBattleDemoParam *prm = param;
    CommBattleDemoWork *work;

    if (*state == 1 && GFL_FadeIsRunning() == TRUE) {
        return TRUE;
    }
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_COMM_BATTLE_DEMO, 0x80000);
    work = GFL_ProcInitSubsystem(proc, sizeof(CommBattleDemoWork), HEAPID_COMM_BATTLE_DEMO);
    MI_CpuFill8(work, 0, sizeof(CommBattleDemoWork));
    work->heapId = HEAPID_COMM_BATTLE_DEMO;
    work->param = prm;
    work->type = prm->battle.demoType;
    work->battleResult = work->param->battle.result;
    CommBattleDemo_ResetStates(prm);
    work->graphic = CommBattleDemoGraphic_Create(GX_DISP_SELECT_SUB_MAIN, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MIC_TEST, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->scene =
        UIScene_Create(work->heapId, sCommBattleDemoSteps, SCENE_COUNT, CommBattleDemo_GetFirstScene(prm), work);
    CommBattleDemo_LoadBG(&work->back, work->heapId, work->param->competition);
    CommBattleDemoG3D_Init(&work->g3d, work->graphic, work->heapId);
    CommBattleDemoObj_Init(&work->obj, work->graphic, work->heapId);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 1);
    *state = 1;
    return FALSE;
}

static BOOL CommBattleDemoProc_End(GameProc *proc, u32 *state, void *param, void *data) {
    CommBattleDemoParam *prm = param;
    CommBattleDemoWork *work = data;
    HeapID heapId;

    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_X, 0);
    if (prm->battle.demoType == COMM_BATTLE_DEMO_TYPE_SINGLE_END ||
        prm->battle.demoType == COMM_BATTLE_DEMO_TYPE_MULTI_END) {
        CommBattleDemo_AddRecords(work);
    }
    UIScene_Free(work->scene);
    GFL_MessageDataFree(work->messageData);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    CommBattleDemoObj_Free(&work->obj);
    CommBattleDemoG3D_Free(&work->g3d);
    CommBattleDemoGraphic_Free(work->graphic);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL CommBattleDemoProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    CommBattleDemoWork *work = data;

    CommBattleDemoG3D_Draw(&work->g3d);
    if (UIScene_Main(work->scene)) {
        return TRUE;
    }
    PrintQueue_Main(work->printQueue);
    CommBattleDemoGraphic_Update(work->graphic);
    work->scroll++;
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_X, work->scroll / 2);
    return FALSE;
}

static void CommBattleDemo_LoadBG(CommBattleDemoBack *back, HeapID heapId, BOOL competition) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_COMM_BTL_DEMO, heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, sCommBattleDemoBackFiles[competition].palette, PALTYPE_MAIN_BG, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, sCommBattleDemoBackFiles[competition].chars, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, sCommBattleDemoBackFiles[competition].screen, 3, 0, 0, FALSE,
                                              heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, FILE_SUB_BG_PALETTE, PALTYPE_SUB_BG, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, FILE_SUB_BG_CHARS, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, FILE_SUB_BG_SCREEN, 6, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
}

static void CommBattleDemo_EndScene(UIScene *scene, CommBattleDemoWork *work) {
    CommBattleDemo_FreeTrainers(work);
    CommBattleDemoResult_Free(&work->result);
    UIScene_SetNext(scene, UI_SCENE_END);
}

static BOOL CommBattleDemoStart_Begin(UIScene *scene, void *param) {
    CommBattleDemoWork *work = param;

    CommBattleDemo_InitTrainers(work);
    return TRUE;
}

// Gives the trainers of the scene's model the palette of their sex
static void CommBattleDemo_BindSinglePalettes(CommBattleDemoWork *work) {
    CommBattleDemoG3D *g3d = &work->g3d;
    G3DActor *actor = GFL_G3DManagerGetActor(g3d->manager, g3d->scene);
    int i;

    for (i = 0; i < 2; i++) {
        CommBattleDemoG3D_BindPalette(actor, i + 1, work->trainers[i].gender == GENDER_MALE ? 1 : 2);
    }
}

static void CommBattleDemo_BindMultiPalettes(CommBattleDemoWork *work) {
    CommBattleDemoG3D *g3d = &work->g3d;
    G3DActor *actor = GFL_G3DManagerGetActor(g3d->manager, g3d->scene);
    int i;

    for (i = 0; i < 4; i++) {
        CommBattleDemoG3D_BindPalette(actor, i + 1, work->trainers[i].gender == GENDER_MALE ? 1 : 3);
    }
}

static u32 CommBattleDemo_GetSE(u32 se, BOOL competition) {
    return sCommBattleDemoSE[se][competition];
}

static BOOL CommBattleDemoStart_Main(UIScene *scene, void *param) {
    CommBattleDemoWork *work = param;
    u8 counter = UIScene_GetCounter(scene);

    CommBattleDemo_UpdateTrainers(work);
    switch (counter) {
    case START_STEP_LOAD_BALLS:
        CommBattleDemoG3D_LoadParticles(&work->g3d, FILE_PARTICLES_BALL);
        if (CommBattleDemo_IsSingle(work->type)) {
            CommBattleDemoG3D_LoadScene(&work->g3d, G3D_SCENE_SINGLE_START);
            CommBattleDemo_BindSinglePalettes(work);
        } else {
            CommBattleDemoG3D_LoadScene(&work->g3d, G3D_SCENE_MULTI_START);
            CommBattleDemo_BindMultiPalettes(work);
        }
        CommBattleDemo_StartBalls(work);
        UIScene_IncCounter(scene);
        break;
    case START_STEP_WAIT_BALLS:
        if (!CommBattleDemoG3D_UpdateAnim(&work->g3d)) {
            CommBattleDemoG3D_LoadScene(&work->g3d, G3D_SCENE_VS);
            if (work->param->competition) {
                CommBattleDemoG3D_LoadParticles(&work->g3d, FILE_PARTICLES_VS_COMPETITION);
            } else {
                CommBattleDemoG3D_LoadParticles(&work->g3d, FILE_PARTICLES_VS);
            }
            work->timer = 0;
            UIScene_IncCounter(scene);
        }
        break;
    case START_STEP_VS:
        CommBattleDemoG3D_UpdateAnim(&work->g3d);
        if (work->timer == 15) {
            GFL_SoundSEPlay(CommBattleDemo_GetSE(SE_VS, work->param->competition));
            {
                VecFx32 pos = { 0, 0, -100 };

                CommBattleDemoG3D_AddEmitter(&work->g3d, 0, &pos);
            }
            {
                VecFx32 pos = { 0, 0, -100 };

                CommBattleDemoG3D_AddEmitter(&work->g3d, 1, &pos);
            }
            {
                VecFx32 pos = { 0, 0, -100 };

                CommBattleDemoG3D_AddEmitter(&work->g3d, 2, &pos);
            }
        } else if (work->timer == 25) {
            VecFx32 pos = { 0, 0, -100 };

            CommBattleDemoG3D_AddEmitter(&work->g3d, 3, &pos);
        } else if (work->timer == 160) {
            GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 0, 16, -3);
        } else if (work->timer == 150) {
            GFL_SoundSEPlay(CommBattleDemo_GetSE(SE_VS_END, work->param->competition));
        } else if (work->timer == 168) {
            return TRUE;
        }
        work->timer++;
        break;
    }
    return FALSE;
}

static BOOL CommBattleDemoStart_End(UIScene *scene, void *param) {
    CommBattleDemoWork *work = param;

    CommBattleDemo_FreeTrainers(work);
    UIScene_SetNext(scene, UI_SCENE_END);
    return TRUE;
}

static BOOL CommBattleDemoResult_Begin(UIScene *scene, void *param) {
    CommBattleDemoWork *work = param;
    u16 count0;
    u16 count1;

    CommBattleDemo_InitTrainers(work);
    if (CommBattleDemo_IsSingle(work->type)) {
        count0 = CommBattleDemo_CountLeft(&work->param->battle.players[0]);
        count1 = CommBattleDemo_CountLeft(&work->param->battle.players[1]);
    } else {
        count0 = CommBattleDemo_CountLeft(&work->param->battle.players[0]);
        count0 += CommBattleDemo_CountLeft(&work->param->battle.players[1]);
        count1 = CommBattleDemo_CountLeft(&work->param->battle.players[2]);
        count1 += CommBattleDemo_CountLeft(&work->param->battle.players[3]);
    }
    CommBattleDemoResult_Init(&work->result, &work->obj, &work->g3d, count0, count1, work->type);
    return TRUE;
}

static BOOL CommBattleDemoResult_Main(UIScene *scene, void *param) {
    CommBattleDemoWork *work = param;
    u8 counter = UIScene_GetCounter(scene);

    CommBattleDemo_UpdateTrainers(work);
    CommBattleDemoResult_Update(&work->result);
    switch (counter) {
    case RESULT_STEP_LOAD_BALLS:
        if (CommBattleDemo_IsSingle(work->type)) {
            CommBattleDemoG3D_LoadScene(&work->g3d, G3D_SCENE_SINGLE_END);
        } else {
            CommBattleDemoG3D_LoadScene(&work->g3d, G3D_SCENE_MULTI_END);
        }
        CommBattleDemoG3D_LoadParticles(&work->g3d, FILE_PARTICLES_BALL);
        CommBattleDemo_StartBalls(work);
        UIScene_IncCounter(scene);
        break;
    case RESULT_STEP_WAIT_BALLS:
        if (!CommBattleDemoG3D_UpdateAnim(&work->g3d)) {
            if (work->battleResult == COMM_BATTLE_DEMO_RESULT_DRAW) {
                return TRUE;
            }
            work->timer = 0;
            CommBattleDemoG3D_LoadParticles(&work->g3d, FILE_PARTICLES_RESULT);
            UIScene_IncCounter(scene);
        }
        break;
    case RESULT_STEP_LABELS:
        if (work->timer == 15) {
            u32 side = work->battleResult == COMM_BATTLE_DEMO_RESULT_WINDOW ? 0 : 1;

            GFL_SoundSEPlay(CommBattleDemo_GetSE(SE_RESULT, work->param->competition));
            CommBattleDemoResult_ShowLabel(&work->result, side, COMM_BATTLE_DEMO_RESULT_WINDOW);
        } else if (work->timer == 24) {
            CellActor_SetVisible(work->result.countActors[work->battleResult != COMM_BATTLE_DEMO_RESULT_WINDOW ? 1 : 0],
                                 FALSE);
        } else if (work->timer == 45) {
            CommBattleDemoResult_ShowLabel(&work->result, work->battleResult == COMM_BATTLE_DEMO_RESULT_LOSE ? 0 : 1,
                                           COMM_BATTLE_DEMO_RESULT_LOSE);
        } else if (work->timer == 54) {
            CellActor_SetVisible(work->result.countActors[work->battleResult != COMM_BATTLE_DEMO_RESULT_LOSE ? 1 : 0],
                                 FALSE);
        } else if (work->timer == 120) {
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, -3);
        } else if (work->timer == 128) {
            return TRUE;
        }
        // The particles around the winner's label
        if (work->timer % 180 == 0) {
            fx32 x;
            fx32 y;

            if (work->battleResult == COMM_BATTLE_DEMO_RESULT_LOSE) {
                x = -0x2800;
                y = 0x2000;
            } else {
                x = 0x2800;
                y = -0x1800;
            }
            {
                VecFx32 pos = { 0, 0, -300 };

                pos.x = x;
                pos.y = y;
                CommBattleDemoG3D_AddEmitter(&work->g3d, 0, &pos);
            }
            {
                VecFx32 pos = { 0, 0, -300 };

                pos.x = x;
                pos.y = y;
                CommBattleDemoG3D_AddEmitter(&work->g3d, 1, &pos);
            }
            {
                VecFx32 pos = { 0, 0, -100 };

                pos.x = x;
                pos.y = y;
                CommBattleDemoG3D_AddEmitter(&work->g3d, 2, &pos);
            }
            {
                VecFx32 pos = { 0, 0, -100 };

                pos.x = x;
                pos.y = y;
                CommBattleDemoG3D_AddEmitter(&work->g3d, 3, &pos);
            }
            {
                VecFx32 pos = { 0, 0, -100 };

                pos.x = x;
                pos.y = y;
                CommBattleDemoG3D_AddEmitter(&work->g3d, 4, &pos);
            }
            {
                VecFx32 pos = { 0, 0, -100 };

                pos.x = x;
                pos.y = y;
                CommBattleDemoG3D_AddEmitter(&work->g3d, 5, &pos);
            }
        }
        work->timer++;
        break;
    }
    return FALSE;
}

static BOOL CommBattleDemoResult_End(UIScene *scene, void *param) {
    CommBattleDemoWork *work = param;

    if (work->battleResult == COMM_BATTLE_DEMO_RESULT_DRAW) {
        GFL_SoundSEPlay(CommBattleDemo_GetSE(SE_DRAW, work->param->competition));
        UIScene_SetNext(scene, SCENE_DRAW);
        return TRUE;
    }
    CommBattleDemo_EndScene(scene, work);
    return TRUE;
}

static BOOL CommBattleDemoDraw_Main(UIScene *scene, void *param) {
    CommBattleDemoWork *work = param;
    u8 counter = UIScene_GetCounter(scene);

    CommBattleDemo_UpdateTrainers(work);
    CommBattleDemoResult_Update(&work->result);
    switch (counter) {
    case DRAW_STEP_LOAD:
        CommBattleDemoG3D_LoadScene(&work->g3d, G3D_SCENE_DRAW);
        work->timer = 0;
        UIScene_IncCounter(scene);
        break;
    case DRAW_STEP_LABEL:
        if (work->timer++ == 30) {
            CommBattleDemoResult_ShowLabel(&work->result, LABEL_MIDDLE, COMM_BATTLE_DEMO_RESULT_DRAW);
        }
        if (!CommBattleDemoG3D_UpdateAnim(&work->g3d)) {
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, -3);
            return TRUE;
        }
        break;
    case DRAW_STEP_IDLE:
        break;
    }
    return FALSE;
}

static BOOL CommBattleDemoDraw_End(UIScene *scene, void *param) {
    CommBattleDemoWork *work = param;

    if (GFL_FadeIsRunning() == TRUE) {
        return FALSE;
    }
    CommBattleDemo_EndScene(scene, work);
    return TRUE;
}

static u16 CommBattleDemo_GetFirstScene(CommBattleDemoParam *param) {
    switch (param->battle.demoType) {
    case COMM_BATTLE_DEMO_TYPE_SINGLE_START:
    case COMM_BATTLE_DEMO_TYPE_MULTI_START:
        return SCENE_START;
    case COMM_BATTLE_DEMO_TYPE_SINGLE_END:
    case COMM_BATTLE_DEMO_TYPE_MULTI_END:
        return SCENE_RESULT;
    default:
        return SCENE_START;
    }
}

// Whether the battle is one of two players
static BOOL CommBattleDemo_IsSingle(u8 type) {
    switch (type) {
    case COMM_BATTLE_DEMO_TYPE_SINGLE_START:
        return TRUE;
    case COMM_BATTLE_DEMO_TYPE_SINGLE_END:
        return TRUE;
    case COMM_BATTLE_DEMO_TYPE_MULTI_START:
        return FALSE;
    case COMM_BATTLE_DEMO_TYPE_MULTI_END:
        return FALSE;
    default:
        return TRUE;
    }
}

// Whether the screen is the one before the battle
static BOOL CommBattleDemo_IsStart(u8 type) {
    switch (type) {
    case COMM_BATTLE_DEMO_TYPE_SINGLE_START:
        return TRUE;
    case COMM_BATTLE_DEMO_TYPE_SINGLE_END:
        return FALSE;
    case COMM_BATTLE_DEMO_TYPE_MULTI_START:
        return TRUE;
    case COMM_BATTLE_DEMO_TYPE_MULTI_END:
        return FALSE;
    default:
        return TRUE;
    }
}

static u32 CommBattleDemo_GetBallAnim(PartyPkm *pkm, u32 state) {
    if (pkm == NULL) {
        return ANIM_BALL_NONE;
    }
    switch (state) {
    case COMM_BATTLE_DEMO_POKEMON_NONE:
        return ANIM_BALL_NONE;
    case COMM_BATTLE_DEMO_POKEMON_HEALTHY:
        return ANIM_BALL_HEALTHY;
    case COMM_BATTLE_DEMO_POKEMON_SICK:
        return ANIM_BALL_SICK;
    case COMM_BATTLE_DEMO_POKEMON_FAINTED:
        return ANIM_BALL_FAINTED;
    }
    return ANIM_BALL_HEALTHY;
}

static void CommBattleDemoBalls_Init(CommBattleDemoBalls *balls, PokemonParty *party, u8 type, u8 index,
                                     CommBattleDemoObj *obj, CommBattleDemoG3D *g3d, const u8 *states) {
    int i;

    balls->type = type;
    balls->index = index;
    balls->party = party;
    balls->pkmCount = PokemonParty_GetPkmCount(party);
    balls->ballCount = CommBattleDemo_IsSingle(type) ? BALL_MAX : BALL_MAX_MULTI;
    balls->g3d = g3d;
    balls->timer = 0;
    balls->states = states;
    for (i = 0; i < balls->ballCount; i++) {
        s16 x;
        s16 y;
        PartyPkm *pkm;
        u32 anim;

        if (CommBattleDemo_IsSingle(type)) {
            x = i * 16 + 136;
            y = index == 0 ? 168 : 56;
            // The actor's position is a byte, so this is 120 - i * 16
            if (index == 0) {
                x *= -1;
            }
        } else {
            switch (index) {
            case 0:
                x = i * -16 + 80;
                y = 136;
                break;
            case 1:
                x = i * -16 + 144;
                y = 176;
                break;
            case 2:
                x = i * 16 + 128;
                y = 48;
                break;
            case 3:
                x = i * 16 + 192;
                y = 88;
                break;
            }
        }
        pkm = NULL;
        if (i < balls->pkmCount) {
            pkm = PokemonParty_GetPkm(party, i);
        }
        anim = CommBattleDemo_GetBallAnim(pkm, states[i]);
        // At the start of the result screen, occupied balls show healthy until their states are revealed
        if (!CommBattleDemo_IsStart(type) && anim != ANIM_BALL_NONE) {
            anim = ANIM_BALL_HEALTHY;
        }
        balls->actors[i] = CommBattleDemoObj_CreateActor(obj, x, y, anim);
        if (CommBattleDemo_IsStart(type)) {
            CellActor_SetVisible(balls->actors[i], FALSE);
        } else {
            CellActor_SetVisible(balls->actors[i], TRUE);
        }
    }
}

static void CommBattleDemoBalls_Free(CommBattleDemoBalls *balls) {
    int i;

    for (i = 0; i < balls->ballCount; i++) {
        CellActor_Delete(balls->actors[i]);
    }
}

// Shows the next ball before the battle, or the state of the next Pokémon after it, with particles where the row of
// balls is, start frames after the row began
static void CommBattleDemoBalls_Step(CommBattleDemoBalls *balls, u32 start) {
    int frame = balls->timer - start;
    int i;

    if (frame < balls->ballCount) {
        fx32 x;
        fx32 y;

        if (frame == 0 && balls->index == 0) {
            GFL_SoundSEPlay(CommBattleDemo_GetSE(SE_BALL, FALSE));
        }
        if (CommBattleDemo_IsSingle(balls->type)) {
            if (balls->index == 0) {
                x = -0x400 - frame * 0x800;
                y = -0x2500;
            } else if (balls->index == 1) {
                x = frame * 0x800 + 0x300;
                y = 0x1300;
            }
        } else {
            if (balls->index == 0) {
                x = -0x1800 - frame * 0x800;
                y = -0x1500;
            } else if (balls->index == 1) {
                x = 0x800 - frame * 0x800;
                y = -0x2800;
            } else if (balls->index == 2) {
                x = frame * 0x800 - 0x100;
                y = 0x1800;
            } else if (balls->index == 3) {
                x = frame * 0x800 + 0x1f00;
                y = 0x300;
            }
        }
        {
            VecFx32 pos = { 0, 0, -100 };

            pos.x = x;
            pos.y = y;
            CommBattleDemoG3D_AddEmitters(balls->g3d, &pos);
        }
        if (CommBattleDemo_IsStart(balls->type)) {
            CellActor_SetVisible(balls->actors[frame], TRUE);
        } else {
            CommBattleDemoBalls_SetState(balls, balls->party, balls->states, balls->ballCount - 1 - frame);
        }
    } else {
        for (i = 0; i < balls->ballCount; i++) {
            CellActor_SetBgPriority(balls->actors[i], 1);
        }
        balls->started = FALSE;
    }
}

// The values the screen was tuned with. The order of the ROM's data puts all of them here, after the last function with
// a local initializer and before the one that reads the frames. First the camera of the particles
static VecFx32 sCommBattleDemoParticleCameraPosition = { 0, 0, FX32_CONST(128) };
static VecFx32 sCommBattleDemoParticleCameraUp = { 0, FX32_ONE, 0 };
static VecFx32 sCommBattleDemoParticleCameraTarget = { 0, 0, 0 };

// How many frames the 3D animations advance each frame
static int sCommBattleDemoAnimSpeed = 1;

// The frames a trainer's first Poké Ball appears at. Their reads are folded into the code, and the ROM still has all
// six, which it would not if they were static
const u32 CommBattleDemoSingleStartDelay = 12;
const u32 CommBattleDemoMultiStartDelay1 = 15;
const u32 CommBattleDemoMultiStartDelay2 = 19;
const u32 CommBattleDemoSingleEndDelay = 8;
const u32 CommBattleDemoMultiEndDelay1 = 11;
const u32 CommBattleDemoMultiEndDelay2 = 15;

static void CommBattleDemoBalls_Update(CommBattleDemoBalls *balls) {
    u32 start;

    if (!balls->started) {
        return;
    }
    // BUG: start is not set when the screen was called with a type of 0
    switch (balls->type) {
#ifdef BUGFIX
    default:
#endif
    case COMM_BATTLE_DEMO_TYPE_SINGLE_START:
        start = CommBattleDemoSingleStartDelay;
        break;
    case COMM_BATTLE_DEMO_TYPE_MULTI_START:
        if (balls->index == 0 || balls->index == 2) {
            start = CommBattleDemoMultiStartDelay1;
        } else if (balls->index == 1 || balls->index == 3) {
            start = CommBattleDemoMultiStartDelay2;
        }
        break;
    case COMM_BATTLE_DEMO_TYPE_SINGLE_END:
        start = CommBattleDemoSingleEndDelay;
        break;
    case COMM_BATTLE_DEMO_TYPE_MULTI_END:
        if (balls->index == 0 || balls->index == 2) {
            start = CommBattleDemoMultiEndDelay1;
        } else if (balls->index == 1 || balls->index == 3) {
            start = CommBattleDemoMultiEndDelay2;
        }
        break;
    }
    if (balls->timer >= start) {
        CommBattleDemoBalls_Step(balls, start);
    }
    balls->timer++;
}

static void CommBattleDemoBalls_Start(CommBattleDemoBalls *balls) {
    balls->started = TRUE;
}

static void CommBattleDemoBalls_SetState(CommBattleDemoBalls *balls, PokemonParty *party, const u8 *states, int index) {
    PartyPkm *pkm = NULL;

    if (index < PokemonParty_GetPkmCount(party)) {
        pkm = PokemonParty_GetPkm(balls->party, index);
    }
    CellActor_ChangeSequence(balls->actors[index], CommBattleDemo_GetBallAnim(pkm, states[index]));
}

static BmpWindow *CommBattleDemo_CreateNameWindow(u8 type, u8 index) {
    int x;
    int y;

    if (CommBattleDemo_IsSingle(type)) {
        if (index == 0) {
            x = 4;
            y = 17;
        } else {
            x = 16;
            y = 3;
        }
    } else {
        switch (index) {
        case 0:
            x = 5;
            y = 13;
            break;
        case 1:
            x = 13;
            y = 19;
            break;
        case 2:
            x = 15;
            y = 1;
            break;
        case 3:
            x = 23;
            y = 7;
            break;
        }
    }
    return BmpWindow_CreateDynamic(1, x, y, 10, 3, 1, TRUE);
}

static void CommBattleDemoTrainer_Init(CommBattleDemoTrainer *trainer, u8 type, u8 index, BattlePlayer *player,
                                       CommBattleDemoObj *obj, CommBattleDemoG3D *g3d, Font *font) {
    trainer->player = player;
    trainer->obj = obj;
    trainer->g3d = g3d;
    trainer->font = font;
    trainer->type = type;
    trainer->index = index;
    trainer->timer = 0;
    CommBattleDemoBalls_Init(&trainer->balls, player->party, type, index, obj, g3d, player->order);
    trainer->name = GFL_StringBufCreate(16, HEAPID_COMM_BATTLE_DEMO);
    textCopy(trainer->player->info->name, trainer->name);
    trainer->gender = getTrainerGender(trainer->player->info);
    trainer->nameWindow = CommBattleDemo_CreateNameWindow(type, index);
    if (!CommBattleDemo_IsStart(trainer->type)) {
        CommBattleDemoTrainer_PrintName(trainer, trainer->font);
    }
}

// Before the battle, the name appears when the balls have
static void CommBattleDemoTrainer_UpdateName(CommBattleDemoTrainer *trainer) {
    if (trainer->timer == 45) {
        CommBattleDemoTrainer_PrintName(trainer, trainer->font);
    }
}

static void CommBattleDemoTrainer_Free(CommBattleDemoTrainer *trainer) {
    GFL_StringBufFree(trainer->name);
    CommBattleDemoBalls_Free(&trainer->balls);
    BmpWindow_Free(trainer->nameWindow);
}

static void CommBattleDemoTrainer_Update(CommBattleDemoTrainer *trainer) {
    CommBattleDemoBalls_Update(&trainer->balls);
    if (CommBattleDemo_IsStart(trainer->type)) {
        CommBattleDemoTrainer_UpdateName(trainer);
    }
    trainer->timer++;
}

static void CommBattleDemoTrainer_PrintName(CommBattleDemoTrainer *trainer, Font *font) {
    GFL_BitmapFill(BmpWindow_GetBitmap(trainer->nameWindow), 0);
    if (trainer->gender == GENDER_MALE) {
        GFL_TextRndUpdateColorIndexLUT(5, 6, 0);
    } else {
        GFL_TextRndUpdateColorIndexLUT(3, 4, 0);
    }
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(trainer->nameWindow), 1, 1, trainer->name, font);
    BmpWindow_Transfer(trainer->nameWindow);
}

static void CommBattleDemo_InitTrainers(CommBattleDemoWork *work) {
    int count = CommBattleDemo_IsSingle(work->type) ? 2 : 4;
    int i;

    for (i = 0; i < count; i++) {
        CommBattleDemoTrainer_Init(&work->trainers[i], work->type, i, &work->param->battle.players[i], &work->obj,
                                   &work->g3d, work->font);
    }
}

static void CommBattleDemo_FreeTrainers(CommBattleDemoWork *work) {
    int count = CommBattleDemo_IsSingle(work->type) ? 2 : 4;
    int i;

    for (i = 0; i < count; i++) {
        CommBattleDemoTrainer_Free(&work->trainers[i]);
    }
}

static void CommBattleDemo_UpdateTrainers(CommBattleDemoWork *work) {
    int count = CommBattleDemo_IsSingle(work->type) ? 2 : 4;
    int i;

    for (i = 0; i < count; i++) {
        CommBattleDemoTrainer_Update(&work->trainers[i]);
    }
}

static void CommBattleDemo_StartBalls(CommBattleDemoWork *work) {
    int count = CommBattleDemo_IsSingle(work->type) ? 2 : 4;
    int i;

    for (i = 0; i < count; i++) {
        CommBattleDemoBalls_Start(&work->trainers[i].balls);
    }
}

// Counts a battle in its connection category and in the matching result counter
static void CommBattleDemo_AddRecord(GameRecords *records, u32 id, u32 result) {
    switch (id) {
    case GAME_RECORD_UNION_BATTLES:
        if (result == COMM_BATTLE_DEMO_RESULT_WINDOW) {
            RecordAddOne(records, GAME_RECORD_UNION_WINS);
        } else if (result == COMM_BATTLE_DEMO_RESULT_LOSE) {
            RecordAddOne(records, GAME_RECORD_UNION_LOSSES);
        }
        break;
    case GAME_RECORD_IR_BATTLES:
        if (result == COMM_BATTLE_DEMO_RESULT_WINDOW) {
            RecordAddOne(records, GAME_RECORD_IR_WINS);
        } else if (result == COMM_BATTLE_DEMO_RESULT_LOSE) {
            RecordAddOne(records, GAME_RECORD_IR_LOSSES);
        }
        break;
    case GAME_RECORD_WIFI_BATTLES:
        if (result == COMM_BATTLE_DEMO_RESULT_WINDOW) {
            RecordAddOne(records, GAME_RECORD_WIFI_WINS);
        } else if (result == COMM_BATTLE_DEMO_RESULT_LOSE) {
            RecordAddOne(records, GAME_RECORD_WIFI_LOSSES);
        } else if (result == COMM_BATTLE_DEMO_RESULT_DRAW) {
            RecordAddOne(records, GAME_RECORD_WIFI_DRAWS);
        }
        break;
    }
    RecordAddOne(records, id);
}

// Counts the battle in the record category selected by its network game-command base
static void CommBattleDemo_AddRecords(CommBattleDemoWork *work) {
    if (work->param->records == NULL) {
        return;
    }
    switch (GFL_NetGetGameCommandBase()) {
    case GFL_NET_GAME_COMMAND_IR_BATTLE:
    case GFL_NET_GAME_COMMAND_LIVE_BATTLE_IR:
    case GFL_NET_GAME_COMMAND_IR_MULTI_BATTLE:
        CommBattleDemo_AddRecord(work->param->records, GAME_RECORD_IR_BATTLES, work->battleResult);
        break;
    case WIFILOGIN_SERVICE_WIFI_CLUB:
        CommBattleDemo_AddRecord(work->param->records, GAME_RECORD_WIFI_BATTLES, work->battleResult);
        break;
    case UNION_GAME_COMMAND_ROOM:
    case 21:
    case UNION_GAME_COMMAND_MULTI:
    case UNION_GAME_COMMAND_MULTI_NO_LAUNCHER:
    case UNION_GAME_COMMAND_MULTI_FLAT:
    case UNION_GAME_COMMAND_MULTI_FLAT_NO_LAUNCHER:
        CommBattleDemo_AddRecord(work->param->records, GAME_RECORD_UNION_BATTLES, work->battleResult);
        break;
    }
}

static void CommBattleDemoResult_Init(CommBattleDemoResult *result, CommBattleDemoObj *obj, CommBattleDemoG3D *g3d,
                                      u16 count0, u16 count1, u8 type) {
    int i;

    result->obj = obj;
    result->g3d = g3d;
    result->type = type;
    result->counts[0] = count0;
    result->counts[1] = count1;
    result->countActors[0] = CommBattleDemoObj_CreateCount(obj, 0, result->counts[0]);
    result->countActors[1] = CommBattleDemoObj_CreateCount(obj, 1, result->counts[1]);
    for (i = 0; i < LABEL_COUNT; i++) {
        s16 x;
        s16 y;

        switch (i) {
        case LABEL_SIDE0:
            x = 206;
            y = 152;
            break;
        case LABEL_SIDE1:
            x = 50;
            y = 40;
            break;
        case LABEL_MIDDLE:
            x = 128;
            y = 96;
            break;
        }
        result->labels[i] = CommBattleDemoObj_CreateActor(obj, x, y, ANIM_WINDOW);
        CellActor_SetVisible(result->labels[i], FALSE);
    }
}

static void CommBattleDemoResult_Free(CommBattleDemoResult *result) {
    int i;

    for (i = 0; i < LABEL_COUNT; i++) {
        CellActor_Delete(result->labels[i]);
    }
    for (i = 0; i < SIDE_COUNT; i++) {
        CellActor_Delete(result->countActors[i]);
    }
}

static void CommBattleDemoResult_Update(CommBattleDemoResult *result) {
    CommBattleDemo_IsSingle(result->type);
    if (result->timer == 30) {
        CellActor_SetVisible(result->countActors[0], TRUE);
        CellActor_SetAutoAnim(result->countActors[0], TRUE);
        CellActor_SetVisible(result->countActors[1], TRUE);
        CellActor_SetAutoAnim(result->countActors[1], TRUE);
    }
    result->timer++;
}

// Shows a label as that of the winner (0), of the loser (1) or of a draw (2)
static void CommBattleDemoResult_ShowLabel(CommBattleDemoResult *result, u32 label, u32 kind) {
    u32 anim;

    switch (kind) {
    case COMM_BATTLE_DEMO_RESULT_WINDOW:
        anim = ANIM_WINDOW;
        break;
    case COMM_BATTLE_DEMO_RESULT_LOSE:
        anim = ANIM_LOSE;
        break;
    case COMM_BATTLE_DEMO_RESULT_DRAW:
        anim = ANIM_DRAW;
        break;
    }
    CellActor_SetVisible(result->labels[label], TRUE);
    CellActor_SetAutoAnim(result->labels[label], TRUE);
    CellActor_ChangeSequence(result->labels[label], anim);
}

static void CommBattleDemoObj_Init(CommBattleDemoObj *obj, CommBattleDemoGraphic *graphic, HeapID heapId) {
    UIObjResourceSetup setup;

    obj->graphic = graphic;
    obj->heapId = heapId;
    setup.vramType = CELL_ACTOR_VRAM_MAIN;
    setup.flags = 0;
    setup.arcId = ARCID_COMM_BTL_DEMO;
    setup.paletteFile = FILE_OBJ_PALETTE;
    setup.charFile = FILE_OBJ_CHARS;
    setup.cellFile = FILE_OBJ_CELLS;
    setup.animFile = FILE_OBJ_ANIMS;
    setup.paletteOffset = 0;
    setup.paletteStart = 0;
    setup.paletteCount = 4;
    UIObjResource_Load(&obj->res, &setup, CommBattleDemoGraphic_GetCellActorUnit(graphic), heapId);
}

static void CommBattleDemoObj_Free(CommBattleDemoObj *obj) {
    UIObjResource_Free(&obj->res);
}

static CellActor *CommBattleDemoObj_CreateActor(CommBattleDemoObj *obj, s16 x, s16 y, u16 anim) {
    return UIObjResource_CreateActor(&obj->res, CommBattleDemoGraphic_GetCellActorUnit(obj->graphic), x, y, anim,
                                     obj->heapId);
}

// The number of Pokémon a side has left, hidden until the balls have shown what became of them
static CellActor *CommBattleDemoObj_CreateCount(CommBattleDemoObj *obj, u32 side, u8 count) {
    s16 x;
    s16 y;
    CellActor *actor;

    if (side == 0) {
        x = 206;
        y = 152;
    } else {
        x = 50;
        y = 40;
    }
    actor = CommBattleDemoObj_CreateActor(obj, x, y, ANIM_COUNT_0 + count);
    CellActor_SetVisible(actor, FALSE);
    CellActor_SetPriority(actor, 1);
    return actor;
}

static void CommBattleDemoG3D_Init(CommBattleDemoG3D *g3d, CommBattleDemoGraphic *graphic, HeapID heapId) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG0, 0x1f, 0, 0);
    g3d->graphic = graphic;
    g3d->heapId = heapId;
    g3d->manager = GFL_G3DManagerCreate(16, 20, heapId);
    Particle_Init(heapId);
}

static void CommBattleDemoG3D_Free(CommBattleDemoG3D *g3d) {
    CommBattleDemoG3D_FreeScene(g3d);
    CommBattleDemoG3D_FreeParticles(g3d);
    GFL_G3DManagerFree(g3d->manager);
}

static void CommBattleDemoG3D_Draw(CommBattleDemoG3D *g3d) {
    CommBattleDemoGraphic_Begin3D(g3d->graphic);
    if (g3d->particles != NULL) {
        Particle_DrawAndUpdateAll();
    }
    if (g3d->sceneLoaded) {
        SRTMatrix matrix;

        matrix.translation.x = 0;
        matrix.translation.y = 0;
        matrix.translation.z = 0;
        matrix.scale.x = FX32_ONE;
        matrix.scale.y = FX32_ONE;
        matrix.scale.z = FX32_ONE;
        MTX_Identity33_(&matrix.rotation);
        GFL_G3DSystemDrawObj(GFL_G3DManagerGetActor(g3d->manager, g3d->scene), &matrix);
    }
    CommBattleDemoGraphic_End3D(g3d->graphic);
}

// Replaces the particles with those of a file
static void CommBattleDemoG3D_LoadParticles(CommBattleDemoG3D *g3d, u32 file) {
    G3DCameraProjection projection;
    void *resource;

    if (g3d->particles != NULL) {
        CommBattleDemoG3D_ClearParticles(g3d);
    }
    g3d->particles = Particle_CreateSystem(g3d->particleWork, PARTICLE_WORK_SIZE, TRUE, g3d->heapId);
    projection.type = G3DCAM_PROJECTION_ORTHO;
    // In orthographic mode the shared projection fields are top, bottom, left and right.
    projection.param1 = FX32_CONST(3);
    projection.param2 = -FX32_CONST(3);
    projection.param3 = -FX32_CONST(4);
    projection.param4 = FX32_CONST(4);
    projection.near = FX32_ONE;
    projection.far = FX32_CONST(1024);
    projection.ndcRangeOverride = 0;
    Particle_FreeCamera(g3d->particles);
    Particle_SetCamera(g3d->particles, &projection, FX32_CONST(2), &sCommBattleDemoParticleCameraPosition,
                       &sCommBattleDemoParticleCameraUp, &sCommBattleDemoParticleCameraTarget, g3d->heapId);
    resource = Particle_ReadResource(ARCID_COMM_BTL_DEMO, file, g3d->heapId);
    g3d->emitterCount = Particle_GetResourceEmitterCount(resource);
    Particle_SetResource(g3d->particles, resource, FALSE, GFL_VBlankGetTCBManager());
}

static void CommBattleDemoG3D_ClearParticles(CommBattleDemoG3D *g3d) {
    Particle_DeleteAllEmitters(g3d->particles);
    Particle_DeleteSystem(g3d->particles);
    g3d->particles = NULL;
}

static void CommBattleDemoG3D_FreeParticles(CommBattleDemoG3D *g3d) {
    if (g3d->particles != NULL) {
        Particle_DeleteSystem(g3d->particles);
    }
    Particle_Free();
}

static void CommBattleDemoG3D_AddEmitter(CommBattleDemoG3D *g3d, u16 emitter, const VecFx32 *pos) {
    Particle_CreateEmitter(g3d->particles, emitter, pos);
}

// Adds every emitter of the particle file
static void CommBattleDemoG3D_AddEmitters(CommBattleDemoG3D *g3d, const VecFx32 *pos) {
    int i;

    for (i = 0; i < g3d->emitterCount; i++) {
        CommBattleDemoG3D_AddEmitter(g3d, i, pos);
    }
}

// Binds one of the texture's palettes to the materials of an actor's model that use another
static BOOL CommBattleDemoG3D_BindPalette(G3DActor *actor, u32 plttToMatListIdx, u32 plttNameIdx) {
    G3DModel *model = GFL_G3DActorGetMdl(actor);
    G3DResource *texResource = GFL_G3DMdlGetTexResource(model);
    NNSG3dResMdl *resMdl = GFL_G3DMdlGetEngineModel(model)->resMdl;
    NNSG3dResTex *tex = GFL_G3DResourceGetTexData(texResource);

    NNS_G3dReleaseMdlPltt(resMdl);
    return NNS_G3dForceBindMdlPltt(resMdl, tex, plttToMatListIdx, plttNameIdx) & 1;
}

static void CommBattleDemoG3D_LoadScene(CommBattleDemoG3D *g3d, u32 scene) {
    G3DActor *actor;
    int i;
    int count;

    if (g3d->sceneLoaded) {
        CommBattleDemoG3D_DeleteScene(g3d);
    }
    g3d->scene = GFL_G3DManagerNewScene(g3d->manager, &sCommBattleDemoScenes[scene]);
    g3d->sceneLoaded = TRUE;
    actor = GFL_G3DManagerGetActor(g3d->manager, g3d->scene);
    count = GFL_G3DActorGetAnimCount(actor);
    for (i = 0; i < count; i++) {
        GFL_G3DActorBindAnim(actor, i);
    }
}

static void CommBattleDemoG3D_DeleteScene(CommBattleDemoG3D *g3d) {
    GFL_G3DManagerDeleteScene(g3d->manager, g3d->scene);
    g3d->sceneLoaded = FALSE;
    g3d->animEnded = FALSE;
}

static void CommBattleDemoG3D_FreeScene(CommBattleDemoG3D *g3d) {
    if (g3d->sceneLoaded) {
        CommBattleDemoG3D_DeleteScene(g3d);
    }
}

// Steps the scene's animations, and returns FALSE once they have ended
static BOOL CommBattleDemoG3D_UpdateAnim(CommBattleDemoG3D *g3d) {
    BOOL playing = TRUE;
    G3DActor *actor;
    int count;
    int i;

    if (g3d->animEnded) {
        return FALSE;
    }
    actor = GFL_G3DManagerGetActor(g3d->manager, g3d->scene);
    count = GFL_G3DActorGetAnimCount(actor);
    for (i = 0; i < count; i++) {
        playing = GFL_G3DActorStepAnimFrameLoop(actor, i, sCommBattleDemoAnimSpeed * FX32_ONE);
        if (!playing) {
            g3d->animEnded = TRUE;
        }
    }
    return playing;
}

// Before the battle, every Pokémon is healthy
static void CommBattleDemo_ResetStates(CommBattleDemoParam *param) {
    int i;
    int j;

    if (param->battle.demoType == COMM_BATTLE_DEMO_TYPE_SINGLE_START) {
        for (i = 0; i < 2; i++) {
            for (j = 0; j < PokemonParty_GetPkmCount(param->battle.players[i].party); j++) {
                param->battle.players[i].order[j] = COMM_BATTLE_DEMO_POKEMON_HEALTHY;
            }
        }
    } else if (param->battle.demoType == COMM_BATTLE_DEMO_TYPE_MULTI_START) {
        for (i = 0; i < 4; i++) {
            for (j = 0; j < PokemonParty_GetPkmCount(param->battle.players[i].party); j++) {
                param->battle.players[i].order[j] = COMM_BATTLE_DEMO_POKEMON_HEALTHY;
            }
        }
    }
}

// How many of a player's Pokémon have not fainted
static u32 CommBattleDemo_CountLeft(BattlePlayer *player) {
    PokemonParty *party = player->party;
    int i;
    u32 count = 0;
    const u8 *states = player->order;

    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        if (states[i] == COMM_BATTLE_DEMO_POKEMON_HEALTHY || states[i] == COMM_BATTLE_DEMO_POKEMON_SICK) {
            count++;
        }
    }
    return count;
}
