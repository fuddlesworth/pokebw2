// The field gimmick of the Pokémon World Tournament's stadium (zone 193), which script plugin 7 drives (overlay 57's
// scrcmd_wbt_stadium.c). The file's name is descriptive: the ROM names only overlay 134's other file, wbt_battle.c.
// Scene 0 is the stadium's own models (doors, screens and lights), scene 2 the fighters' name plates and portraits,
// whose textures it draws from the Trainers' names and from archive 0x123
#include "tournament/world_tournament/world_tournament_stadium_gimmick.h"
#include "types.h"
#include "constants/arc.h"
#include "field/field_task.h"
#include "field/map/map.h"
#include "field/map/map_expansion_obj.h"
#include "field/menu/menu_message_bg.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/mi.h"
#include "nitro/os.h"
#include "nnsys/g3d.h"
#include "nnsys/gfd.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/ui/ui_print_system.h"

typedef struct {
    HeapID heapId;
    FieldExpObjSystem *expObj;
    Field *field;
    PlayerState *playerState;
    // Whether scene 2 is loaded
    BOOL sceneLoaded;
    // Whether the intro of actor 5 is playing
    BOOL introPlaying;
    u16 portraitFile;
    u16 playerPortraitFile;
    GFLBitmap *bitmap;
    NNSG2dCharacterData *character;
    NNSG2dPaletteData *palette;
    void *characterFile;
    void *paletteFile;
} StadiumGimmickWork;

// The data of the tasks that draw the portraits and then show them
typedef struct {
    u16 state;
    StadiumGimmickWork *work;
} PortraitTaskData;

enum {
    STEP_WAIT_ANIM,
    STEP_END,
};

// Texture-table targets and the two portrait drawing sequences.
enum {
    NAME_PLATE_FIRST = 0,
    NAME_PLATE_SECOND = 1,
    NAME_PLATE_SINGLE = 2,
};

enum {
    PORTRAIT_FIRST = 0,
    PORTRAIT_SECOND = 1,
    PORTRAIT_SINGLE = 2,
};

enum {
    PORTRAITS_DRAW_FIRST = 0,
    PORTRAITS_DRAW_SECOND = 1,
    PORTRAITS_START_ANIMATION = 2,
    PORTRAITS_WAIT_ANIMATION = 3,
    PORTRAITS_END = 4,
};

enum {
    PORTRAIT_DRAW = 0,
    PORTRAIT_START_ANIMATION = 1,
    PORTRAIT_WAIT_ANIMATION = 2,
    PORTRAIT_END = 3,
};

static void WorldTournamentStadiumGimmick_LoadMainScene(StadiumGimmickWork *work);
static void WorldTournamentStadiumGimmick_FreeScenes(StadiumGimmickWork *work);
static void WorldTournamentStadiumGimmick_UpdateAnimations(StadiumGimmickWork *work);
static void WorldTournamentStadiumGimmick_SetupActor(FieldExpObjSystem *expObj, u16 actor, s32 animCount, VecFx32 pos);
static void WorldTournamentStadiumGimmick_StartAnim(FieldExpObjSystem *expObj, u16 actor, u16 anm, BOOL looped);
static void WorldTournamentStadiumGimmick_StartAnmsActor11(StadiumGimmickWork *work);
static void WorldTournamentStadiumGimmick_StartAnmsActor12(StadiumGimmickWork *work);
static void WorldTournamentStadiumGimmick_StartAnmsActor13(StadiumGimmickWork *work);
static void WorldTournamentStadiumGimmick_StartAnmsActor14(StadiumGimmickWork *work);
static void WorldTournamentStadiumGimmick_ShowActor4(StadiumGimmickWork *work);
static void WorldTournamentStadiumGimmick_AddNamesTask(StadiumGimmickWork *work, u32 mode);
static void WorldTournamentStadiumGimmick_DrawNamePlate(StadiumGimmickWork *work, Font *font, u32 plate,
                                                        StringBuf *name, u16 heapId);
static void WorldTournamentStadiumGimmick_DrawPortrait(StadiumGimmickWork *work, u32 mode, u16 file);
static void WorldTournamentStadiumGimmick_AddPortraitsTask(StadiumGimmickWork *work);
static BOOL WorldTournamentStadiumGimmick_PortraitsTask(void *data);
static void WorldTournamentStadiumGimmick_AddPortraitTask(StadiumGimmickWork *work);
static BOOL WorldTournamentStadiumGimmick_PortraitTask(void *data);
static u32 WorldTournamentStadiumGimmick_GetTexAddr(const NNSG3dResTex *tex, const NNSG3dResDictTexData *texData);
static u32 WorldTournamentStadiumGimmick_GetPlttAddr(const NNSG3dResTex *tex, const NNSG3dResDictPlttData *plttData);
static void WorldTournamentStadiumGimmick_MakeResourceName(NNSG3dResName *resourceName, const char *name);
static u32 WorldTournamentStadiumGimmick_FindTexAddr(const NNSG3dResTex *tex, const char *name);
static u32 WorldTournamentStadiumGimmick_FindPlttAddr(const NNSG3dResTex *tex, const char *name);
static void WorldTournamentStadiumGimmick_LoadPortrait(StadiumGimmickWork *work, G3DResource *texResource,
                                                       const char *texName, const char *plttName, u16 file, u16 heapId);
static void WorldTournamentStadiumGimmick_LoadSinglePortraitScene(StadiumGimmickWork *work, u8 position);
static void WorldTournamentStadiumGimmick_AddEndTask(StadiumGimmickWork *work);
static BOOL WorldTournamentStadiumGimmick_EndTask(void *data);

// The animations of the stage's actors (named by actor), the scene 0 setup, and the textures and palettes of the
// portraits and the name plates (not const, so in .data). These lie in this order only to give the original's .rodata
// and .data: the size sort of MWCC's data puts equal sizes in an order that depends on every declaration
static const G3DSceneResourceSetup sResources[] = {
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 0, 0 },  { ARCID_WBT_STADIUM_GIMMICK_MODELS, 1, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 2, 0 },  { ARCID_WBT_STADIUM_GIMMICK_MODELS, 3, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 4, 0 },  { ARCID_WBT_STADIUM_GIMMICK_MODELS, 5, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 6, 0 },  { ARCID_WBT_STADIUM_GIMMICK_MODELS, 7, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 14, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 15, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 8, 0 },  { ARCID_WBT_STADIUM_GIMMICK_MODELS, 9, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 10, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 11, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 12, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 13, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 16, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 17, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 18, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 19, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 20, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 21, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 22, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 23, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 24, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 25, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 26, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 27, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 28, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 29, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 30, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 31, 0 },
    { ARCID_WBT_STADIUM_GIMMICK_MODELS, 32, 0 }, { ARCID_WBT_STADIUM_GIMMICK_MODELS, 33, 0 },
};
static const G3DSceneAnimationSetup sActor0Anms[] = { { 1, 0 }, { 2, 0 } };
static const G3DSceneAnimationSetup sActor2Anms[] = { { 5, 0 }, { 6, 0 } };
static const G3DSceneAnimationSetup sActor5Anms[] = { { 0xb, 0 }, { 0xc, 0 } };
static const G3DSceneAnimationSetup sActor14Anms[] = { { 0x1f, 0 }, { 0x20, 0 }, { 0x21, 0 } };
static const G3DSceneAnimationSetup sActor12Anms[] = { { 0x19, 0 }, { 0x1a, 0 }, { 0x1b, 0 } };
static const G3DSceneAnimationSetup sActor4Anms[] = { { 9, 0 } };
static const G3DSceneAnimationSetup sActor13Anms[] = { { 0x1d, 0 } };
static const G3DSceneAnimationSetup sActor6Anms[] = { { 0xe, 0 }, { 0xf, 0 } };
static const G3DSceneAnimationSetup sActor11Anms[] = { { 0x15, 0 }, { 0x16, 0 }, { 0x17, 0 } };
// clang-format off
static const G3DSceneActorSetup sActors[] = {
    { 0, 0, 0, 0, sActor0Anms, 2 },    { 3, 0, 3, 0, NULL, 0 },          { 4, 0, 4, 0, sActor2Anms, 2 },
    { 7, 0, 7, 0, NULL, 0 },           { 8, 0, 8, 0, sActor4Anms, 1 },   { 10, 0, 10, 0, sActor5Anms, 2 },
    { 13, 0, 13, 0, sActor6Anms, 2 },  { 16, 0, 16, 0, NULL, 0 },        { 17, 0, 17, 0, NULL, 0 },
    { 18, 0, 18, 0, NULL, 0 },         { 19, 0, 19, 0, NULL, 0 },        { 20, 0, 20, 0, sActor11Anms, 3 },
    { 24, 0, 24, 0, sActor12Anms, 3 }, { 28, 0, 28, 0, sActor13Anms, 1 }, { 30, 0, 30, 0, sActor14Anms, 3 },
};

// clang-format on
static const G3DSceneSetup sSceneSetup = { sResources, NELEMS(sResources), sActors, NELEMS(sActors) };

static char *sNameTexNames[3] = { "wbt_name01", "wbt_name02", "wbt_name03" };
static char *sFaceTexNames[3] = { "wbt_v_kao1", "wbt_v_kao2", "wbt_v_kao1" };
static char *sFacePlttNames[3] = { "wbt_v_kao1_pl", "wbt_v_kao2_pl", "wbt_v_kao1_pl" };
static char *sNamePlttNames[3] = { "wbt_name01_pl", "wbt_name02_pl", "wbt_name03_pl" };

void WorldTournamentStadiumGimmick_Setup(Field *field) {
    GameData *gameData = GSYS_GetGameData(Field_GetGameSystem(field));
    StadiumGimmickWork *work =
        Field_AllocGimmickWorkBlock(field, 1, Field_GetHeapID(field), sizeof(StadiumGimmickWork));

    work->heapId = HEAPID_FIELD_MAP;
    work->expObj = Field_GetExpObjSystem(field);
    work->field = field;
    work->playerState = GameData_GetPlayerState(gameData);
    work->sceneLoaded = FALSE;
    work->introPlaying = FALSE;
    WorldTournamentStadiumGimmick_LoadMainScene(work);
}

void WorldTournamentStadiumGimmick_End(Field *field) {
    WorldTournamentStadiumGimmick_FreeScenes(Field_GetGimmickWorkBlock(field, 1));
    Field_DeleteGimmickWorkBlock(field, 1);
}

void WorldTournamentStadiumGimmick_Update(Field *field) {
    WorldTournamentStadiumGimmick_UpdateAnimations(Field_GetGimmickWorkBlock(field, 1));
}

// Sets the paired or single name plates and stores the portrait files for their drawing tasks
void WorldTournamentStadiumGimmick_SetNames(Field *field, u8 mode, StringBuf *name, StringBuf *playerName, u16 file,
                                            u16 playerFile) {
    StadiumGimmickWork *work = Field_GetGimmickWorkBlock(field, 1);
    HeapID heapId = HEAPID_TAIL(work->heapId);
    Font *font;

    work->portraitFile = file;
    work->playerPortraitFile = playerFile;
    FieldExpObj_SetActorHidden(work->expObj, 0, 0, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 0, 1, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 0, 2, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 0, 3, TRUE);
    font = MessageBGPrinter_GetFont(Field_GetMessageBGSystem(field));
    switch (mode) {
    case WORLD_TOURNAMENT_STADIUM_NAMES_BOTH:
        WorldTournamentStadiumGimmick_DrawNamePlate(work, font, NAME_PLATE_FIRST, name, heapId);
        WorldTournamentStadiumGimmick_DrawNamePlate(work, font, NAME_PLATE_SECOND, playerName, heapId);
        break;
    case WORLD_TOURNAMENT_STADIUM_NAMES_PLAYER:
    case WORLD_TOURNAMENT_STADIUM_NAMES_OPPONENT:
        WorldTournamentStadiumGimmick_DrawNamePlate(work, font, NAME_PLATE_SINGLE, name, heapId);
        break;
    }
}

void WorldTournamentStadiumGimmick_ShowPortraits(Field *field, u8 mode) {
    StadiumGimmickWork *work = Field_GetGimmickWorkBlock(field, 1);

    FieldExpObj_SetActorHidden(work->expObj, 0, 0, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 0, 1, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 0, 2, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 0, 3, TRUE);
    switch (mode) {
    case WORLD_TOURNAMENT_STADIUM_NAMES_BOTH:
    case WORLD_TOURNAMENT_STADIUM_NAMES_PLAYER:
    case WORLD_TOURNAMENT_STADIUM_NAMES_OPPONENT:
        WorldTournamentStadiumGimmick_AddNamesTask(work, mode);
        break;
    default:
        WorldTournamentStadiumGimmick_ShowActor4(work);
        break;
    }
}

// Loads scene 2, the portraits' one, with the resources of the fighters of the given position
void WorldTournamentStadiumGimmick_LoadPortraitScene(Field *field, u8 position, u8 side) {
    StadiumGimmickWork *work = Field_GetGimmickWorkBlock(field, 1);
    G3DSceneResourceSetup resources[4] = { 0 };
    G3DSceneAnimationSetup anms[3] = { 0 };
    G3DSceneActorSetup actor = { 0 };
    G3DSceneSetup setup = { 0 };
    u32 resourceIds[4] = { 0x22, 0x23, 0x24, 0x25 };
    u8 i = 0;
    u8 n = 0;
    FieldExpObjAnim *anm;
    SRTMatrix *matrix;

    if (position == WORLD_TOURNAMENT_STADIUM_PORTRAIT_SINGLE_POSITION) {
        WorldTournamentStadiumGimmick_LoadSinglePortraitScene(work, side);
        return;
    }
    for (i = 0; i < 4; i++) {
        resources[i].arcId = ARCID_WBT_STADIUM_GIMMICK_MODELS;
        resources[i].fileId = resourceIds[i] + position * 8 + side * 4;
        resources[i].type = 0;
    }
    anms[n].resource = 1;
    anms[n].index = 0;
    n++;
    anms[n].resource = 2;
    anms[n].index = 0;
    n++;
    anms[n].resource = 3;
    anms[n].index = 0;
    n++;
    actor.modelResource = 0;
    actor.modelIndex = 0;
    actor.texResource = 0;
    actor.animations = anms;
    actor.animationCount = n;
    setup.resources = resources;
    setup.resourceCount = i;
    setup.actors = &actor;
    setup.actorCount = 1;
    if (work->sceneLoaded) {
        FieldExpObj_FreeScene(work->expObj, 2);
    }
    LoadFieldExpandObjData(work->expObj, &setup, 2);
    work->sceneLoaded = TRUE;
    matrix = FieldExpObj_GetActorMatrixPtr(work->expObj, 2, 0);
    matrix->translation.x = (side << 21) + (1 << 20);
    matrix->translation.y = 0;
    matrix->translation.z = 1 << 20;
    FieldExpObj_SetActorCulling(work->expObj, 2, 0, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 2, 0, FALSE);
    for (i = 0; i < 3; i++) {
        anm = FieldExpObj_GetAnimInfo(work->expObj, 2, 0, i);
        FieldExpObj_SetAnim(work->expObj, 2, 0, i, TRUE);
        FieldExpObjAnim_SetLooped(anm, FALSE);
        FieldExpObjAnim_SetPaused(anm, FALSE);
    }
}

void WorldTournamentStadiumGimmick_PlayIntro(Field *field) {
    StadiumGimmickWork *work = Field_GetGimmickWorkBlock(field, 1);
    u8 i;

    FieldExpObj_SetActorHidden(work->expObj, 0, 5, FALSE);
    for (i = 0; i < 2; i++) {
        FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(work->expObj, 0, 5, i);

        FieldExpObj_SetAnim(work->expObj, 0, 5, i, TRUE);
        FieldExpObjAnim_SetLooped(anm, FALSE);
        FieldExpObjAnim_SetPaused(anm, FALSE);
    }
    FieldExpObj_SetActorHidden(work->expObj, 0, 6, TRUE);
    work->introPlaying = TRUE;
}

void WorldTournamentStadiumGimmick_SwitchLights(Field *field, u8 which, u8 pair) {
    StadiumGimmickWork *work = Field_GetGimmickWorkBlock(field, 1);
    u16 hidden;
    u16 shown;

    if (pair == WORLD_TOURNAMENT_STADIUM_LIGHT_PAIR_ODD) {
        hidden = which == WORLD_TOURNAMENT_STADIUM_LIGHT_SECOND ? 7 : 9;
        shown = which == WORLD_TOURNAMENT_STADIUM_LIGHT_SECOND ? 9 : 7;
    } else {
        hidden = which == WORLD_TOURNAMENT_STADIUM_LIGHT_SECOND ? 8 : 10;
        shown = which == WORLD_TOURNAMENT_STADIUM_LIGHT_SECOND ? 10 : 8;
    }
    FieldExpObj_SetActorHidden(work->expObj, 0, shown, FALSE);
    FieldExpObj_SetActorHidden(work->expObj, 0, hidden, TRUE);
}

void WorldTournamentStadiumGimmick_PlayCrowd(Field *field, u8 which) {
    StadiumGimmickWork *work = Field_GetGimmickWorkBlock(field, 1);

    switch (which) {
    case WORLD_TOURNAMENT_STADIUM_CROWD_ACTOR11:
        WorldTournamentStadiumGimmick_StartAnmsActor11(work);
        break;
    case WORLD_TOURNAMENT_STADIUM_CROWD_ACTOR12:
        WorldTournamentStadiumGimmick_StartAnmsActor12(work);
        break;
    case WORLD_TOURNAMENT_STADIUM_CROWD_ACTORS11_12_13:
        WorldTournamentStadiumGimmick_StartAnmsActor11(work);
        WorldTournamentStadiumGimmick_StartAnmsActor12(work);
        WorldTournamentStadiumGimmick_StartAnmsActor13(work);
        break;
    case WORLD_TOURNAMENT_STADIUM_CROWD_ACTOR14:
        WorldTournamentStadiumGimmick_StartAnmsActor14(work);
        break;
    }
}

static void WorldTournamentStadiumGimmick_LoadMainScene(StadiumGimmickWork *work) {
    // Nothing reads it, but 4 bytes of it are in the original's .rodata, before the animation lists
    static const u8 sUnused[4] = { 4, 28, 4, 32 };
    VecFx32 positionA = { 0x170000, 0, 0xa0000 };
    VecFx32 positionB = { 0x100000, 0, 0x100000 };
    VecFx32 positionC = { 0x300000, 0, 0x100000 };

    LoadFieldExpandObjData(work->expObj, &sSceneSetup, 0);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 0, 2, positionA);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 1, 0, positionA);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 2, 2, positionA);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 3, 0, positionA);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 4, 1, positionA);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 5, 2, positionB);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 6, 2, positionB);
    FieldExpObj_SetActorCulling(work->expObj, 0, 5, FALSE);
    FieldExpObj_SetActorCulling(work->expObj, 0, 6, FALSE);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 7, 0, positionB);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 8, 0, positionC);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 9, 0, positionB);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 10, 0, positionC);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 11, 3, positionB);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 12, 3, positionB);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 13, 1, positionB);
    WorldTournamentStadiumGimmick_SetupActor(work->expObj, 14, 3, positionB);
}

static void WorldTournamentStadiumGimmick_FreeScenes(StadiumGimmickWork *work) {
    // Nothing reads it either
    static const G3DSceneAnimationSetup sUnusedAnim[1] = { { 6, 0 } };
    FieldExpObj_FreeScene(work->expObj, 0);
    if (work->sceneLoaded) {
        FieldExpObj_FreeScene(work->expObj, 2);
    }
}

// Steps the animations and, once the intro of actor 5 is over, loops the one of actor 6 in its place
static void WorldTournamentStadiumGimmick_UpdateAnimations(StadiumGimmickWork *work) {
    FieldExpObj_StepAllAnimations(work->expObj);
    if (work->introPlaying == TRUE) {
        if (FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(work->expObj, 0, 5, 0)) == TRUE) {
            u8 i;

            FieldExpObj_SetActorHidden(work->expObj, 0, 5, TRUE);
            FieldExpObj_SetActorHidden(work->expObj, 0, 6, FALSE);
            for (i = 0; i < 2; i++) {
                FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(work->expObj, 0, 6, i);

                FieldExpObj_SetAnim(work->expObj, 0, 6, i, TRUE);
                FieldExpObjAnim_SetLooped(anm, TRUE);
                FieldExpObjAnim_SetPaused(anm, FALSE);
            }
            work->introPlaying = FALSE;
        }
    }
}

// Puts the actor at pos, hidden, with its animations stopped
static void WorldTournamentStadiumGimmick_SetupActor(FieldExpObjSystem *expObj, u16 actor, s32 animCount, VecFx32 pos) {
    s32 i;
    fx32 z = pos.z;
    fx32 y = pos.y;
    SRTMatrix *matrix = FieldExpObj_GetActorMatrixPtr(expObj, 0, actor);

    matrix->translation.x = pos.x;
    matrix->translation.y = y;
    matrix->translation.z = z;
    FieldExpObj_SetActorCulling(expObj, 0, actor, TRUE);
    FieldExpObj_SetActorHidden(expObj, 0, actor, TRUE);
    for (i = 0; i < animCount; i++) {
        FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(expObj, 0, actor, i);

        FieldExpObjAnim_SetLooped(anm, FALSE);
        FieldExpObjAnim_SetPaused(anm, TRUE);
        FieldExpObj_SetAnim(expObj, 0, actor, i, FALSE);
    }
}

// Shows the actor and plays its animation from the start
static void WorldTournamentStadiumGimmick_StartAnim(FieldExpObjSystem *expObj, u16 actor, u16 anm, BOOL looped) {
    FieldExpObjAnim *animInfo = FieldExpObj_GetAnimInfo(expObj, 0, actor, anm);

    FieldExpObj_SetActorHidden(expObj, 0, actor, FALSE);
    FieldExpObjAnim_SetPaused(animInfo, FALSE);
    FieldExpObjAnim_SetLooped(animInfo, looped);
    FieldExpObj_SetAnim(expObj, 0, actor, anm, TRUE);
    FieldExpObj_SetAnimFrame(expObj, 0, actor, anm, 0);
}

static void WorldTournamentStadiumGimmick_StartAnmsActor11(StadiumGimmickWork *work) {
    WorldTournamentStadiumGimmick_StartAnim(work->expObj, 11, 0, FALSE);
    WorldTournamentStadiumGimmick_StartAnim(work->expObj, 11, 1, FALSE);
    WorldTournamentStadiumGimmick_StartAnim(work->expObj, 11, 2, FALSE);
}

static void WorldTournamentStadiumGimmick_StartAnmsActor12(StadiumGimmickWork *work) {
    WorldTournamentStadiumGimmick_StartAnim(work->expObj, 12, 0, FALSE);
    WorldTournamentStadiumGimmick_StartAnim(work->expObj, 12, 1, FALSE);
    WorldTournamentStadiumGimmick_StartAnim(work->expObj, 12, 2, FALSE);
}

static void WorldTournamentStadiumGimmick_StartAnmsActor13(StadiumGimmickWork *work) {
    WorldTournamentStadiumGimmick_StartAnim(work->expObj, 13, 0, FALSE);
}

static void WorldTournamentStadiumGimmick_StartAnmsActor14(StadiumGimmickWork *work) {
    WorldTournamentStadiumGimmick_StartAnim(work->expObj, 14, 0, FALSE);
    WorldTournamentStadiumGimmick_StartAnim(work->expObj, 14, 1, FALSE);
    WorldTournamentStadiumGimmick_StartAnim(work->expObj, 14, 2, FALSE);
}

static void WorldTournamentStadiumGimmick_ShowActor4(StadiumGimmickWork *work) {
    int i;

    FieldExpObj_SetActorHidden(work->expObj, 0, 4, FALSE);
    for (i = 0; i < 1u; i++) {
        FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(work->expObj, 0, 4, i);

        FieldExpObj_SetAnim(work->expObj, 0, 4, i, TRUE);
        FieldExpObjAnim_SetLooped(anm, TRUE);
        FieldExpObjAnim_SetPaused(anm, FALSE);
    }
}

static void WorldTournamentStadiumGimmick_AddNamesTask(StadiumGimmickWork *work, u32 mode) {
    switch (mode) {
    case WORLD_TOURNAMENT_STADIUM_NAMES_PLAYER:
    case WORLD_TOURNAMENT_STADIUM_NAMES_OPPONENT:
        WorldTournamentStadiumGimmick_AddPortraitTask(work);
        break;
    case WORLD_TOURNAMENT_STADIUM_NAMES_BOTH:
        WorldTournamentStadiumGimmick_AddPortraitsTask(work);
        break;
    }
}

// Draws a Trainer's name on a plate of scene 0's actors: plates 0 and 1 on actor 1, plate 2 on actor 3
static void WorldTournamentStadiumGimmick_DrawNamePlate(StadiumGimmickWork *work, Font *font, u32 plate,
                                                        StringBuf *name, u16 heapId) {
    int x = 0;
    u16 actor;
    G3DTextDrawResource resource;
    u32 width;
    G3DResource *tex;

    switch (plate) {
    case NAME_PLATE_FIRST:
    case NAME_PLATE_SECOND:
        x = 31;
        actor = 1;
        break;
    case NAME_PLATE_SINGLE:
        x = 38;
        actor = 3;
        break;
    }
    width = GFL_FontGetBlockWidth(name, font, 0);
    tex = GFL_G3DMdlGetTexResource(GFL_G3DActorGetMdl(FieldExpObj_GetActor(work->expObj, 0, actor)));
    G3DTextDraw_CreateResource(tex, sNameTexNames[plate], 0, sNamePlttNames[plate], name, x - (width >> 1), 0, 0x440,
                               heapId, &resource);
}

// Draws the portrait of an archive 0x123 file on a face texture
static void WorldTournamentStadiumGimmick_DrawPortrait(StadiumGimmickWork *work, u32 mode, u16 file) {
    u16 actor;
    HeapID heapId = HEAPID_TAIL(work->heapId);
    G3DResource *tex;

    switch (mode) {
    case PORTRAIT_FIRST:
    case PORTRAIT_SECOND:
        actor = 0;
        break;
    case PORTRAIT_SINGLE:
        actor = 2;
        break;
    }
    work->bitmap = GFL_BitmapCreate(4, 4, 32, heapId);
    tex = GFL_G3DMdlGetTexResource(GFL_G3DActorGetMdl(FieldExpObj_GetActor(work->expObj, 0, actor)));
    WorldTournamentStadiumGimmick_LoadPortrait(work, tex, sFaceTexNames[mode], sFacePlttNames[mode], file, heapId);
    GFL_BitmapFree(work->bitmap);
    GFL_HeapFree(work->characterFile);
    GFL_HeapFree(work->paletteFile);
}

static void WorldTournamentStadiumGimmick_AddPortraitsTask(StadiumGimmickWork *work) {
    HeapID heapId = HEAPID_TAIL(work->heapId);
    FieldTaskManager *manager = Field_GetTaskManager(work->field);
    FieldTask *task = FieldTask_Create(heapId, sizeof(PortraitTaskData), WorldTournamentStadiumGimmick_PortraitsTask);
    PortraitTaskData *data = FieldTask_GetData(task);

    data->state = PORTRAITS_DRAW_FIRST;
    data->work = work;
    FieldTaskManager_AddTask(manager, task, 0);
}

static BOOL WorldTournamentStadiumGimmick_PortraitsTask(void *data) {
    PortraitTaskData *task = data;
    StadiumGimmickWork *work = task->work;
    FieldExpObjSystem *expObj = work->expObj;

    switch (task->state) {
    case PORTRAITS_DRAW_FIRST:
        WorldTournamentStadiumGimmick_DrawPortrait(work, PORTRAIT_FIRST, work->portraitFile);
        task->state = PORTRAITS_DRAW_SECOND;
        break;
    case PORTRAITS_DRAW_SECOND:
        WorldTournamentStadiumGimmick_DrawPortrait(work, PORTRAIT_SECOND, work->playerPortraitFile);
        task->state = PORTRAITS_START_ANIMATION;
        break;
    case PORTRAITS_START_ANIMATION:
        WorldTournamentStadiumGimmick_StartAnim(expObj, 0, 0, TRUE);
        WorldTournamentStadiumGimmick_StartAnim(expObj, 0, 1, FALSE);
        task->state = PORTRAITS_WAIT_ANIMATION;
        break;
    case PORTRAITS_WAIT_ANIMATION:
        if (FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(expObj, 0, 0, 1)) == TRUE) {
            FieldExpObj_SetActorHidden(expObj, 0, 4, TRUE);
            FieldExpObj_SetActorHidden(expObj, 0, 1, FALSE);
            task->state = PORTRAITS_END;
        }
        break;
    case PORTRAITS_END:
        return TRUE;
    }
    return FALSE;
}

static void WorldTournamentStadiumGimmick_AddPortraitTask(StadiumGimmickWork *work) {
    HeapID heapId = HEAPID_TAIL(work->heapId);
    FieldTaskManager *manager = Field_GetTaskManager(work->field);
    FieldTask *task = FieldTask_Create(heapId, sizeof(PortraitTaskData), WorldTournamentStadiumGimmick_PortraitTask);
    PortraitTaskData *data = FieldTask_GetData(task);

    data->state = PORTRAIT_DRAW;
    data->work = work;
    FieldTaskManager_AddTask(manager, task, 0);
}

static BOOL WorldTournamentStadiumGimmick_PortraitTask(void *data) {
    PortraitTaskData *task = data;
    StadiumGimmickWork *work = task->work;
    FieldExpObjSystem *expObj = work->expObj;

    switch (task->state) {
    case PORTRAIT_DRAW:
        WorldTournamentStadiumGimmick_DrawPortrait(work, PORTRAIT_SINGLE, work->portraitFile);
        task->state = PORTRAIT_START_ANIMATION;
        break;
    case PORTRAIT_START_ANIMATION:
        WorldTournamentStadiumGimmick_StartAnim(expObj, 2, 0, TRUE);
        WorldTournamentStadiumGimmick_StartAnim(expObj, 2, 1, FALSE);
        FieldExpObj_SetActorHidden(expObj, 0, 4, TRUE);
        task->state = PORTRAIT_WAIT_ANIMATION;
        break;
    case PORTRAIT_WAIT_ANIMATION:
        if (FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(expObj, 0, 2, 1)) == TRUE) {
            FieldExpObj_SetActorHidden(expObj, 0, 3, FALSE);
            task->state = PORTRAIT_END;
        }
        break;
    case PORTRAIT_END:
        return TRUE;
    }
    return FALSE;
}

static u32 WorldTournamentStadiumGimmick_GetTexAddr(const NNSG3dResTex *tex, const NNSG3dResDictTexData *texData) {
    return ((texData->texImageParam & 0xffff) << 3) + NNS_GfdGetTexKeyAddr(tex->texInfo.vramKey);
}

static u32 WorldTournamentStadiumGimmick_GetPlttAddr(const NNSG3dResTex *tex, const NNSG3dResDictPlttData *plttData) {
    return (plttData->offset << 3) + NNS_GfdGetPlttKeyAddr(tex->plttInfo.vramKey);
}

static void WorldTournamentStadiumGimmick_MakeResourceName(NNSG3dResName *resourceName, const char *name) {
    int len = STD_GetStringLength(name);
    u8 i;

    for (i = 0; i < 4; i++) {
        resourceName->val[i] = 0;
    }
    for (i = 0; i < len; i++) {
        resourceName->name[i] = name[i];
    }
}

static u32 WorldTournamentStadiumGimmick_FindTexAddr(const NNSG3dResTex *tex, const char *name) {
    NNSG3dResName resourceName;
    const NNSG3dResDictTexData *texData;

    WorldTournamentStadiumGimmick_MakeResourceName(&resourceName, name);
    if (tex != NULL) {
        texData = NNS_G3dGetResDataByName(&tex->dict, &resourceName);
    } else {
        texData = NULL;
    }
    if (texData == NULL) {
        return 0;
    }
    return WorldTournamentStadiumGimmick_GetTexAddr(tex, texData);
}

static u32 WorldTournamentStadiumGimmick_FindPlttAddr(const NNSG3dResTex *tex, const char *name) {
    NNSG3dResName resourceName;
    const NNSG3dResDictPlttData *plttData;

    WorldTournamentStadiumGimmick_MakeResourceName(&resourceName, name);
    if (tex != NULL && tex->plttInfo.ofsDict != 0) {
        plttData = NNS_G3dGetResDataByName((const NNSG3dResDict *)((u8 *)tex + tex->plttInfo.ofsDict), &resourceName);
    } else {
        plttData = NULL;
    }
    if (plttData == NULL) {
        return 0;
    }
    return WorldTournamentStadiumGimmick_GetPlttAddr(tex, plttData);
}

// Reads the portrait's character and palette, 4 by 4 characters taken from the 28th character of the first four
// rows, and sends them to the texture and palette in VRAM
static void WorldTournamentStadiumGimmick_LoadPortrait(StadiumGimmickWork *work, G3DResource *texResource,
                                                       const char *texName, const char *plttName, u16 file,
                                                       u16 heapId) {
    NNSG3dResTex *tex;
    u32 texAddr;
    u32 plttAddr;
    u8 *src;
    u8 *pixels;
    int x;
    int y;

    GFL_G3DResourceGetTexVRAMHandle(texResource);
    GFL_G3DResourceGetPltVRAMHandle(texResource);
    tex = NNS_G3dGetTex(GFL_G3DResourceGetResourceData(texResource));
    texAddr = WorldTournamentStadiumGimmick_FindTexAddr(tex, texName);
    plttAddr = WorldTournamentStadiumGimmick_FindPlttAddr(tex, plttName);
    work->character = NULL;
    work->palette = NULL;
    work->characterFile = GFL_G2DIOReadBGNCGR(ARCID_WBT_STADIUM_GIMMICK, file * 2, TRUE, &work->character, heapId);
    work->paletteFile = GFL_G2DIOReadNCLR(ARCID_WBT_STADIUM_GIMMICK, file * 2 + 1, &work->palette, heapId);
    src = work->character->pRawData;
    pixels = GFL_BitmapGetPixelData(work->bitmap);
    MIi_CpuClear32(0, pixels, 16 * 32);
    for (y = 0; y < 4; y++) {
        for (x = 0; x < 4; x++) {
            MIi_CpuCopy32(src + (y * 32 + x + 28) * 32, pixels + (y * 4 + x) * 32, 32);
        }
    }
    GFL_BitmapMakeLinear(work->bitmap, FALSE, heapId);
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_VRAM, texAddr, GFL_BitmapGetPixelData(work->bitmap), 0x200);
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_PLTT, plttAddr, work->palette->pRawData, 0x20);
}

// Loads scene 2 with the two actors of a lone portrait (the Trainer's own and a cutscene's)
static void WorldTournamentStadiumGimmick_LoadSinglePortraitScene(StadiumGimmickWork *work, u8 side) {
    G3DSceneResourceSetup resources[6] = { 0 };
    G3DSceneAnimationSetup anms1[1] = { 0 };
    G3DSceneAnimationSetup anms2[3] = { 0 };
    G3DSceneActorSetup actors[2] = { 0 };
    G3DSceneSetup setup = { 0 };
    u32 resourceIds[6] = { 0xc2, 0xc3, 0xc6, 0xc7, 0xc8, 0xc9 };
    u8 i;
    u8 n = 0;
    FieldExpObjAnim *anm;
    SRTMatrix *matrix;

    for (i = 0; i < 2; i++) {
        resources[i].arcId = ARCID_WBT_STADIUM_GIMMICK_MODELS;
        resources[i].fileId = resourceIds[i] + side * 2;
        resources[i].type = 0;
    }
    for (; i < 6; i++) {
        resources[i].arcId = ARCID_WBT_STADIUM_GIMMICK_MODELS;
        resources[i].fileId = resourceIds[i] + side * 4;
        resources[i].type = 0;
    }
    anms1[0].resource = 1;
    anms1[0].index = 0;
    anms2[n].resource = 3;
    anms2[n].index = 0;
    n++;
    anms2[n].resource = 4;
    anms2[n].index = 0;
    n++;
    anms2[n].resource = 5;
    anms2[n].index = 0;
    n++;
    actors[0].modelResource = 0;
    actors[0].modelIndex = 0;
    actors[0].texResource = 0;
    actors[0].animations = anms1;
    actors[0].animationCount = 1;
    actors[1].modelResource = 2;
    actors[1].modelIndex = 0;
    actors[1].texResource = 2;
    actors[1].animations = anms2;
    actors[1].animationCount = n;
    setup.resources = resources;
    setup.resourceCount = i;
    setup.actors = actors;
    setup.actorCount = 2;
    if (work->sceneLoaded) {
        FieldExpObj_FreeScene(work->expObj, 2);
    }
    LoadFieldExpandObjData(work->expObj, &setup, 2);
    work->sceneLoaded = TRUE;
    matrix = FieldExpObj_GetActorMatrixPtr(work->expObj, 2, 0);
    matrix->translation.x = (side << 21) + (1 << 20);
    matrix->translation.y = 0;
    matrix->translation.z = 1 << 20;
    FieldExpObj_SetActorCulling(work->expObj, 2, 0, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 2, 0, FALSE);
    anm = FieldExpObj_GetAnimInfo(work->expObj, 2, 0, 0);
    FieldExpObj_SetAnim(work->expObj, 2, 0, 0, TRUE);
    FieldExpObjAnim_SetLooped(anm, FALSE);
    FieldExpObjAnim_SetPaused(anm, FALSE);
    FieldExpObj_SetAnimFrame(work->expObj, 2, 0, 0, 0);
    matrix = FieldExpObj_GetActorMatrixPtr(work->expObj, 2, 1);
    matrix->translation.x = (side << 21) + (1 << 20);
    matrix->translation.y = 0;
    matrix->translation.z = 1 << 20;
    FieldExpObj_SetActorCulling(work->expObj, 2, 1, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 2, 1, TRUE);
    for (i = 0; i < 3; i++) {
        anm = FieldExpObj_GetAnimInfo(work->expObj, 2, 1, i);
        FieldExpObj_SetAnim(work->expObj, 2, 1, i, FALSE);
        FieldExpObjAnim_SetLooped(anm, FALSE);
        FieldExpObjAnim_SetPaused(anm, TRUE);
    }
    WorldTournamentStadiumGimmick_AddEndTask(work);
}

static void WorldTournamentStadiumGimmick_AddEndTask(StadiumGimmickWork *work) {
    HeapID heapId = HEAPID_TAIL(work->heapId);
    FieldTaskManager *manager = Field_GetTaskManager(work->field);
    FieldTask *task = FieldTask_Create(heapId, sizeof(PortraitTaskData), WorldTournamentStadiumGimmick_EndTask);
    PortraitTaskData *data = FieldTask_GetData(task);

    data->state = STEP_WAIT_ANIM;
    data->work = work;
    FieldTaskManager_AddTask(manager, task, 0);
}

static BOOL WorldTournamentStadiumGimmick_EndTask(void *data) {
    PortraitTaskData *task = data;
    FieldExpObjSystem *expObj = task->work->expObj;

    switch (task->state) {
    case STEP_WAIT_ANIM:
        if (FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(expObj, 2, 0, 0)) == TRUE) {
            u8 i;

            FieldExpObj_SetActorHidden(expObj, 2, 1, FALSE);
            for (i = 0; i < 3; i++) {
                FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(expObj, 2, 1, i);

                FieldExpObj_SetAnim(expObj, 2, 1, i, TRUE);
                FieldExpObjAnim_SetLooped(anm, FALSE);
                FieldExpObjAnim_SetPaused(anm, FALSE);
            }
            task->state = STEP_END;
        }
        break;
    case STEP_END:
        return TRUE;
    }
    return FALSE;
}
