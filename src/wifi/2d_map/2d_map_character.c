// The ROM names this file wifi_2dchar.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "wifi/2d_map/2d_map_character.h"

// The characters of the Wi-Fi Club's 2D map, named after the ROM's "wifi_2dchar.c"

// No resource
#define WIFI_2D_CHARACTER_RESOURCE_NONE 0xffffffff

// The files of ARCID_WIFI_2DCHAR: for each of the two player characters a cell and an animation, then a palette and
// characters, then the shadow's
#define WIFI_2D_CHARACTER_ARC_ANIM(character) (((character) - WIFI_2D_CHARACTER_CHARACTER_HERO) * 2)
#define WIFI_2D_CHARACTER_ARC_PLTT(character) (((character) - WIFI_2D_CHARACTER_CHARACTER_HERO) * 2 + 4)
#define WIFI_2D_CHARACTER_ARC_CHAR(character) (((character) - WIFI_2D_CHARACTER_CHARACTER_HERO) * 2 + 5)
#define WIFI_2D_CHARACTER_ARC_SHADOW_ANIM 8
#define WIFI_2D_CHARACTER_ARC_SHADOW_CELL 9
#define WIFI_2D_CHARACTER_ARC_SHADOW_PLTT 10
#define WIFI_2D_CHARACTER_ARC_SHADOW_CHAR 11

// The files of ARCID_WIFI_UNIONCHAR: the palettes all its characters share, their characters, then a cell and an
// animation for each
#define WIFI_2D_CHARACTER_ARC_UNIONPLTT 0
#define WIFI_2D_CHARACTER_ARC_UNIONCHAR(character) ((character) + 1)
#define WIFI_2D_CHARACTER_ARC_UNIONCELL(character) ((character) * 2 + 17)
#define WIFI_2D_CHARACTER_ARC_UNIONANM(character) ((character) * 2 + 18)

#define WIFI_2D_CHARACTER_UNIONPLTT_NUMBER 8

// Where the shadow is from its character
#define WIFI_2D_CHARACTER_SHADOW_OFFSET_X 8
#define WIFI_2D_CHARACTER_SHADOW_OFFSET_Y 14

// A pattern animation that never ends
#define WIFI_2D_CHARACTER_ANMFRAME_LOOP 0xff

// A character's graphics
typedef struct {
    // Whether it is a Union Room character, whose palette is the shared one
    BOOL unionCharacter;
    u32 chars;
    u32 palette;
    u32 vramType;
    u32 moveType;
} Wifi2DCharacterResource;

typedef struct {
    u32 unk0[4];
    u32 cellAnims;
} Wifi2DCharacterAnimResource;

typedef struct {
    u32 chars;
    u32 palette;
    u32 cellAnims;
} Wifi2DCharacterShadowResource;

struct Wifi2DCharacterWork {
    const Wifi2DCharacterResource *res;
    CellActor *actor;
    CellActor *shadow;
    u32 animType;
    u32 way;
    s16 frame;
};

struct Wifi2DCharacterSystem {
    CellActorUnit *unit;
    void *unused;
    Wifi2DCharacterWork *objs;
    u32 objNumber;
    Wifi2DCharacterResource res[WIFI_2D_CHARACTER_CHARACTER_NUMBER];
    Wifi2DCharacterAnimResource animResource[WIFI_2D_CHARACTER_CHARACTER_NUMBER];
    Wifi2DCharacterShadowResource shadowResource;
    u32 unk2ec;
    u32 shadowPriority;
    u32 unionPltt;
    ArcTool *handles[2];
    u8 unk300[0x30];
    // The player character that is loaded, which nothing reads
    u32 shadowCharacter;
};

static void Wifi2DCharacter_AnimResourceLoad(Wifi2DCharacterSystem *sys, u32 unused, u32 heapId);
static void Wifi2DCharacter_AnimResourceDelete(Wifi2DCharacterSystem *sys, u32 unused);
static u32 Wifi2DCharacter_CharNoGet(u32 characterId);
static BOOL Wifi2DCharacter_CharNoCheck(u32 characterId, u32 moveType);
static void Wifi2DCharacter_CharResourceLoad(Wifi2DCharacterSystem *sys, u32 characterId, u32 vramType, u32 moveType,
                                             u32 heapId, BOOL unionCharacter);
static void Wifi2DCharacter_CharResourceLoadNormal(Wifi2DCharacterSystem *sys, u32 characterId, u32 vramType,
                                                   u32 moveType, u32 heapId);
static void Wifi2DCharacter_CharResourceLoadUnion(Wifi2DCharacterSystem *sys, u32 characterId, u32 vramType,
                                                  u32 moveType, u32 heapId);
static void Wifi2DCharacter_CharResourceDelete(Wifi2DCharacterSystem *sys, u32 characterId);
static void Wifi2DCharacter_CharResourceDeleteNormal(Wifi2DCharacterSystem *sys, u32 characterId);
static void Wifi2DCharacter_CharResourceDeleteUnion(Wifi2DCharacterSystem *sys, u32 characterId);
static BOOL Wifi2DCharacter_CharResourceCheck(const Wifi2DCharacterSystem *sys, u32 characterId);
static void Wifi2DCharacter_ShResourceLoad(Wifi2DCharacterSystem *sys, u32 vramType, u32 heapId);
static void Wifi2DCharacter_ShResourceDelete(Wifi2DCharacterSystem *sys);
static BOOL Wifi2DCharacter_ShResourceCheck(const Wifi2DCharacterShadowResource *res);
static void Wifi2DCharacter_UnionPlttLoad(Wifi2DCharacterSystem *sys, u32 vramType, u32 plttOffset, u32 heapId);
static void Wifi2DCharacter_UnionPlttDelete(Wifi2DCharacterSystem *sys);
static void Wifi2DCharacter_UnionAnimResourceLoad(Wifi2DCharacterSystem *sys, u32 heapId);
static void Wifi2DCharacter_UnionAnimResourceDelete(Wifi2DCharacterSystem *sys);
static Wifi2DCharacterWork *Wifi2DCharacter_WorkCleanGet(Wifi2DCharacterSystem *sys);
static void Wifi2DCharacter_WorkPatAnimUpdate(Wifi2DCharacterWork *work);
static void Wifi2DCharacter_WorkPatAnimWayInit(Wifi2DCharacterWork *work, u32 way);
static void Wifi2DCharacter_WorkPatAnimRotaInit(Wifi2DCharacterWork *work, u32 way);
static void Wifi2DCharacter_WorkPatAnimWalkInit(Wifi2DCharacterWork *work, u32 way);
static void Wifi2DCharacter_WorkPatAnimTurnInit(Wifi2DCharacterWork *work, u32 way);
static void Wifi2DCharacter_WorkPatAnimRunInit(Wifi2DCharacterWork *work, u32 way);
static void Wifi2DCharacter_WorkPatAnimWallWalkInit(Wifi2DCharacterWork *work, u32 way);
static void Wifi2DCharacter_WorkPatAnimSlowWalkInit(Wifi2DCharacterWork *work, u32 way);
static void Wifi2DCharacter_WorkPatAnimHighWalk2Init(Wifi2DCharacterWork *work, u32 way);
static void Wifi2DCharacter_WorkPatAnimHighWalk4Init(Wifi2DCharacterWork *work, u32 way);
static void Wifi2DCharacter_WorkPatAnimRotaMain(Wifi2DCharacterWork *work);
static void Wifi2DCharacter_WorkPatAnimWalkMain(Wifi2DCharacterWork *work);
static void Wifi2DCharacter_WorkPatAnimTurnMain(Wifi2DCharacterWork *work);
static void Wifi2DCharacter_WorkPatAnimRunMain(Wifi2DCharacterWork *work);
static void Wifi2DCharacter_WorkPatAnimWallWalkMain(Wifi2DCharacterWork *work);
static void Wifi2DCharacter_WorkPatAnimSlowWalkMain(Wifi2DCharacterWork *work);
static void Wifi2DCharacter_WorkPatAnimHighWalk2Main(Wifi2DCharacterWork *work);
static void Wifi2DCharacter_WorkPatAnimHighWalk4Main(Wifi2DCharacterWork *work);
static BOOL Wifi2DCharacter_WorkCleanCheck(const Wifi2DCharacterWork *work);

// How many frames each animation lasts
static const u8 sWifi2DCharacterAnimFrames[WIFI_2D_CHARACTER_ANIM_COUNT] = {
    1, WIFI_2D_CHARACTER_ANMFRAME_LOOP, 8, 2, 4, 16, 16, 2, 4, 0,
};

static void (*const sWifi2DCharacterAnimInitFuncs[WIFI_2D_CHARACTER_ANIM_COUNT])(Wifi2DCharacterWork *work, u32 way) = {
    Wifi2DCharacter_WorkPatAnimWayInit,       Wifi2DCharacter_WorkPatAnimRotaInit,
    Wifi2DCharacter_WorkPatAnimWalkInit,      Wifi2DCharacter_WorkPatAnimTurnInit,
    Wifi2DCharacter_WorkPatAnimRunInit,       Wifi2DCharacter_WorkPatAnimWallWalkInit,
    Wifi2DCharacter_WorkPatAnimSlowWalkInit,  Wifi2DCharacter_WorkPatAnimHighWalk2Init,
    Wifi2DCharacter_WorkPatAnimHighWalk4Init, NULL,
};

static void (*const sWifi2DCharacterAnimMainFuncs[WIFI_2D_CHARACTER_ANIM_COUNT])(Wifi2DCharacterWork *work) = {
    NULL,
    Wifi2DCharacter_WorkPatAnimRotaMain,
    Wifi2DCharacter_WorkPatAnimWalkMain,
    Wifi2DCharacter_WorkPatAnimTurnMain,
    Wifi2DCharacter_WorkPatAnimRunMain,
    Wifi2DCharacter_WorkPatAnimWallWalkMain,
    Wifi2DCharacter_WorkPatAnimSlowWalkMain,
    Wifi2DCharacter_WorkPatAnimHighWalk2Main,
    Wifi2DCharacter_WorkPatAnimHighWalk4Main,
    NULL,
};

Wifi2DCharacterSystem *Wifi2DCharacter_SystemInit(CellActorUnit *unit, void *unused, u32 objNumber, u32 heapId) {
    Wifi2DCharacterSystem *sys;
    int i;

    sys = GFL_HeapAllocate(heapId, sizeof(Wifi2DCharacterSystem), TRUE, "wifi_2dchar.c", 339);
    sys->unit = unit;
    sys->unused = unused;
    sys->handles[0] = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_2DCHAR, heapId);
    sys->handles[1] = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, heapId);

    for (i = 0; i < WIFI_2D_CHARACTER_CHARACTER_NUMBER; i++) {
        sys->res[i].chars = WIFI_2D_CHARACTER_RESOURCE_NONE;
    }
    sys->shadowResource.chars = WIFI_2D_CHARACTER_RESOURCE_NONE;
    sys->unionPltt = WIFI_2D_CHARACTER_RESOURCE_NONE;

    Wifi2DCharacter_AnimResourceLoad(sys, 0, heapId);

    sys->objNumber = objNumber;
    sys->objs = GFL_HeapAllocate(heapId, sizeof(Wifi2DCharacterWork) * sys->objNumber, TRUE, "wifi_2dchar.c", 379);
    return sys;
}

void Wifi2DCharacter_SystemExit(Wifi2DCharacterSystem *sys) {
    int i;

    for (i = 0; i < sys->objNumber; i++) {
        if (Wifi2DCharacter_WorkCleanCheck(&sys->objs[i]) == FALSE) {
            Wifi2DCharacter_WorkDelete(&sys->objs[i]);
        }
    }
    Wifi2DCharacter_AnimResourceDelete(sys, 0);
    Wifi2DCharacter_AllResourceDelete(sys);
    GFL_ArcToolFree(sys->handles[0]);
    GFL_ArcToolFree(sys->handles[1]);
    GFL_HeapFree(sys->objs);
    GFL_HeapFree(sys);
}

void Wifi2DCharacter_ResourceSet(Wifi2DCharacterSystem *sys, u32 characterId, u32 vramType, u32 moveType, u32 heapId) {
    u32 charNo;

    Wifi2DCharacter_CharNoCheck(characterId, moveType);
    charNo = Wifi2DCharacter_CharNoGet(characterId);
    Wifi2DCharacter_CharResourceLoad(sys, charNo, vramType, moveType, heapId, FALSE);
}

void Wifi2DCharacter_AllResourceDelete(Wifi2DCharacterSystem *sys) {
    int i;

    if (sys->unionPltt != WIFI_2D_CHARACTER_RESOURCE_NONE) {
        Wifi2DCharacter_UnionResourceDelete(sys);
    }
    for (i = 0; i < WIFI_2D_CHARACTER_CHARACTER_NUMBER; i++) {
        if (Wifi2DCharacter_CharResourceCheck(sys, i) == TRUE) {
            Wifi2DCharacter_CharResourceDelete(sys, i);
        }
    }
}

void Wifi2DCharacter_UnionResourceSet(Wifi2DCharacterSystem *sys, u32 vramType, u32 moveType, u32 plttOffset,
                                      u32 heapId) {
    int i;

    Wifi2DCharacter_UnionPlttLoad(sys, vramType, plttOffset, heapId);
    Wifi2DCharacter_UnionAnimResourceLoad(sys, heapId);
    for (i = 0; i < WIFI_2D_CHARACTER_UNION_CHARACTER_NUMBER; i++) {
        Wifi2DCharacter_CharResourceLoad(sys, i, vramType, moveType, heapId, TRUE);
    }
}

void Wifi2DCharacter_UnionResourceDelete(Wifi2DCharacterSystem *sys) {
    int i;

    Wifi2DCharacter_UnionPlttDelete(sys);
    Wifi2DCharacter_UnionAnimResourceDelete(sys);
    for (i = 0; i < WIFI_2D_CHARACTER_UNION_CHARACTER_NUMBER; i++) {
        Wifi2DCharacter_CharResourceDelete(sys, i);
    }
}

void Wifi2DCharacter_ShadowResourceSet(Wifi2DCharacterSystem *sys, u32 vramType, u32 priority, u32 heapId) {
    Wifi2DCharacter_ShResourceLoad(sys, vramType, heapId);
    sys->shadowPriority = priority;
}

void Wifi2DCharacter_ShadowResourceDelete(Wifi2DCharacterSystem *sys) {
    Wifi2DCharacter_ShResourceDelete(sys);
}

Wifi2DCharacterWork *Wifi2DCharacter_WorkAdd(Wifi2DCharacterSystem *sys, const Wifi2DCharacterWorkData *data,
                                             u32 characterId, u32 heapId) {
    Wifi2DCharacterWork *work;
    u32 charNo;
    CellActorSetup setup;

    work = Wifi2DCharacter_WorkCleanGet(sys);
    charNo = Wifi2DCharacter_CharNoGet(characterId);

    setup.x = data->x;
    setup.y = data->y;
    setup.sequence = 0;
    setup.priority = data->priority;
    setup.bgPriority = data->bgPriority;
    work->actor = CellActor_Create(sys->unit, sys->res[charNo].chars, sys->res[charNo].palette,
                                   sys->animResource[charNo].cellAnims, &setup, 0, heapId);
    CellActor_SetBgPriority(work->actor, (u8)data->bgPriority);

    if (sys->res[charNo].moveType == WIFI_2D_CHARACTER_MOVENORMAL) {
        CellActor_SetAnimFrame(work->actor, 6);
    } else {
        CellActor_SetAnimFrame(work->actor, 1);
    }

    work->animType = WIFI_2D_CHARACTER_ANMNONE;
    work->frame = 0;
    work->way = 1;
    work->res = &sys->res[charNo];

    if (Wifi2DCharacter_ShResourceCheck(&sys->shadowResource)) {
        setup.x = data->x;
        setup.y = data->y;
        setup.sequence = 0;
        setup.priority = sys->shadowPriority;
        setup.bgPriority = 0;
        work->shadow = CellActor_Create(sys->unit, sys->shadowResource.chars, sys->shadowResource.palette,
                                        sys->shadowResource.cellAnims, &setup, 0, heapId);
        CellActor_SetBgPriority(work->shadow, (u8)data->bgPriority);
    } else {
        work->shadow = NULL;
    }
    return work;
}

void Wifi2DCharacter_WorkDelete(Wifi2DCharacterWork *work) {
    if (work->shadow != NULL) {
        CellActor_Delete(work->shadow);
    }
    CellActor_Delete(work->actor);
    MI_CpuFill8(work, 0, sizeof(Wifi2DCharacterWork));
}

void Wifi2DCharacter_WorkMatrixSet(Wifi2DCharacterWork *work, s16 x, s16 y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    CellActor_SetPosition(work->actor, &pos);
    if (work->shadow != NULL) {
        pos.x += WIFI_2D_CHARACTER_SHADOW_OFFSET_X;
        pos.y += WIFI_2D_CHARACTER_SHADOW_OFFSET_Y;
        CellActor_SetPosition(work->shadow, &pos);
    }
}

void Wifi2DCharacter_WorkDrawPriSet(Wifi2DCharacterWork *work, u16 priority) {
    CellActor_SetPriority(work->actor, priority);
}

u32 Wifi2DCharacter_WorkDrawPriGet(const Wifi2DCharacterWork *work) {
    return CellActor_GetPriority(work->actor);
}

void Wifi2DCharacter_WorkDrawFlagSet(Wifi2DCharacterWork *work, BOOL flag) {
    CellActor_SetVisible(work->actor, flag);
    if (work->shadow != NULL) {
        CellActor_SetVisible(work->shadow, flag);
    }
}

void Wifi2DCharacter_WorkShadowDrawFlagSet(Wifi2DCharacterWork *work, BOOL flag) {
    if (work->shadow != NULL) {
        CellActor_SetVisible(work->shadow, flag);
    }
}

BOOL Wifi2DCharacter_WorkDrawFlagGet(const Wifi2DCharacterWork *work) {
    return CellActor_IsVisible(work->actor);
}

u32 Wifi2DCharacter_WorkMoveTypeGet(const Wifi2DCharacterWork *work) {
    return work->res->moveType;
}

u32 Wifi2DCharacter_WorkAnimTypeGet(const Wifi2DCharacterWork *work) {
    return work->animType;
}

void Wifi2DCharacter_WorkAnimFrameSet(Wifi2DCharacterWork *work, u16 frame) {
    CellActor_SetAnimFrame(work->actor, frame);
}

u16 Wifi2DCharacter_WorkAnimFrameGet(const Wifi2DCharacterWork *work) {
    return CellActor_GetAnimFrame(work->actor);
}

void Wifi2DCharacter_WorkShadowMatrixSet(Wifi2DCharacterWork *work, s16 x, s16 y) {
    CellActorPosition pos;

    if (work->shadow != NULL) {
        pos.x = x + WIFI_2D_CHARACTER_SHADOW_OFFSET_X;
        pos.y = y + WIFI_2D_CHARACTER_SHADOW_OFFSET_Y;
        CellActor_SetPosition(work->shadow, &pos);
    }
}

void Wifi2DCharacter_WorkPatAnimStart(Wifi2DCharacterWork *work, u32 animType, u32 way) {
    work->frame = 0;
    work->animType = animType;
    if (sWifi2DCharacterAnimInitFuncs[animType] != NULL) {
        sWifi2DCharacterAnimInitFuncs[animType](work, way);
    }
}

void Wifi2DCharacter_WorkPatAnimMain(Wifi2DCharacterWork *work) {
    BOOL update = FALSE;

    if (sWifi2DCharacterAnimFrames[work->animType] == WIFI_2D_CHARACTER_ANMFRAME_LOOP) {
        update = TRUE;
    } else if (sWifi2DCharacterAnimFrames[work->animType] >= work->frame + 1) {
        update = TRUE;
    }

    if (update == TRUE) {
        Wifi2DCharacter_WorkPatAnimUpdate(work);
        work->frame++;
    }
}

static void Wifi2DCharacter_AnimResourceLoad(Wifi2DCharacterSystem *sys, u32 unused, u32 heapId) {
    int i;

    for (i = WIFI_2D_CHARACTER_CHARACTER_HERO; i < WIFI_2D_CHARACTER_CHARACTER_NUMBER; i++) {
        sys->animResource[i].cellAnims = CellActorSystem_LoadCellAnims(sys->handles[0], WIFI_2D_CHARACTER_ARC_ANIM(i),
                                                                       WIFI_2D_CHARACTER_ARC_ANIM(i) + 1, heapId);
    }
}

static void Wifi2DCharacter_AnimResourceDelete(Wifi2DCharacterSystem *sys, u32 unused) {
    int i;

    for (i = WIFI_2D_CHARACTER_CHARACTER_HERO; i < WIFI_2D_CHARACTER_CHARACTER_NUMBER; i++) {
        CellActorSystem_FreeCellAnims(sys->animResource[i].cellAnims);
        sys->animResource[i].cellAnims = 0;
    }
}

static u32 Wifi2DCharacter_CharNoGet(u32 characterId) {
    return characterId;
}

static BOOL Wifi2DCharacter_CharNoCheck(u32 characterId, u32 moveType) {
    return TRUE;
}

static void Wifi2DCharacter_CharResourceLoad(Wifi2DCharacterSystem *sys, u32 characterId, u32 vramType, u32 moveType,
                                             u32 heapId, BOOL unionCharacter) {
    if (unionCharacter == FALSE) {
        Wifi2DCharacter_CharResourceLoadNormal(sys, characterId, vramType, moveType, heapId);
    } else {
        Wifi2DCharacter_CharResourceLoadUnion(sys, characterId, vramType, moveType, heapId);
    }
}

static void Wifi2DCharacter_CharResourceLoadNormal(Wifi2DCharacterSystem *sys, u32 characterId, u32 vramType,
                                                   u32 moveType, u32 heapId) {
    sys->res[characterId].chars =
        CellActorSystem_LoadChars(sys->handles[0], WIFI_2D_CHARACTER_ARC_CHAR(characterId), FALSE, vramType, heapId);
    sys->res[characterId].palette = CellActorSystem_LoadPlttRange(
        sys->handles[0], WIFI_2D_CHARACTER_ARC_PLTT(characterId), vramType, 0x100, 0, 2, heapId);
    sys->res[characterId].vramType = vramType;
    sys->res[characterId].moveType = moveType;
    sys->res[characterId].unionCharacter = FALSE;
}

static void Wifi2DCharacter_CharResourceLoadUnion(Wifi2DCharacterSystem *sys, u32 characterId, u32 vramType,
                                                  u32 moveType, u32 heapId) {
    sys->res[characterId].chars = CellActorSystem_LoadChars(
        sys->handles[1], WIFI_2D_CHARACTER_ARC_UNIONCHAR(characterId), FALSE, vramType, heapId);
    sys->res[characterId].palette = sys->unionPltt;
    sys->res[characterId].vramType = vramType;
    sys->res[characterId].moveType = moveType;
    sys->res[characterId].unionCharacter = TRUE;
}

static void Wifi2DCharacter_CharResourceDelete(Wifi2DCharacterSystem *sys, u32 characterId) {
    if (sys->res[characterId].unionCharacter == FALSE) {
        Wifi2DCharacter_CharResourceDeleteNormal(sys, characterId);
    } else {
        Wifi2DCharacter_CharResourceDeleteUnion(sys, characterId);
    }
}

static void Wifi2DCharacter_CharResourceDeleteNormal(Wifi2DCharacterSystem *sys, u32 characterId) {
    CellActorSystem_FreeChars(sys->res[characterId].chars);
    CellActorSystem_FreePltt(sys->res[characterId].palette);
    sys->res[characterId].chars = WIFI_2D_CHARACTER_RESOURCE_NONE;
    sys->res[characterId].palette = WIFI_2D_CHARACTER_RESOURCE_NONE;
}

static void Wifi2DCharacter_CharResourceDeleteUnion(Wifi2DCharacterSystem *sys, u32 characterId) {
    CellActorSystem_FreeChars(sys->res[characterId].chars);
    sys->res[characterId].chars = WIFI_2D_CHARACTER_RESOURCE_NONE;
}

static BOOL Wifi2DCharacter_CharResourceCheck(const Wifi2DCharacterSystem *sys, u32 characterId) {
    if (sys->res[characterId].chars != WIFI_2D_CHARACTER_RESOURCE_NONE) {
        return TRUE;
    }
    return FALSE;
}

static void Wifi2DCharacter_ShResourceLoad(Wifi2DCharacterSystem *sys, u32 vramType, u32 heapId) {
    if (Wifi2DCharacter_CharResourceCheck(sys, WIFI_2D_CHARACTER_CHARACTER_HERO) == TRUE) {
        sys->shadowCharacter = WIFI_2D_CHARACTER_CHARACTER_HERO;
    } else if (Wifi2DCharacter_CharResourceCheck(sys, WIFI_2D_CHARACTER_CHARACTER_HEROINE) == TRUE) {
        sys->shadowCharacter = WIFI_2D_CHARACTER_CHARACTER_HEROINE;
    }

    sys->shadowResource.cellAnims = CellActorSystem_LoadCellAnims(sys->handles[0], WIFI_2D_CHARACTER_ARC_SHADOW_CELL,
                                                                  WIFI_2D_CHARACTER_ARC_SHADOW_ANIM, heapId);
    sys->shadowResource.chars =
        CellActorSystem_LoadChars(sys->handles[0], WIFI_2D_CHARACTER_ARC_SHADOW_CHAR, FALSE, vramType, heapId);
    sys->shadowResource.palette = CellActorSystem_LoadPlttRange(sys->handles[0], WIFI_2D_CHARACTER_ARC_SHADOW_PLTT,
                                                                vramType, 0x140, 0, 1, heapId);
}

static void Wifi2DCharacter_ShResourceDelete(Wifi2DCharacterSystem *sys) {
    if (Wifi2DCharacter_ShResourceCheck(&sys->shadowResource) == TRUE) {
        CellActorSystem_FreeChars(sys->shadowResource.chars);
        sys->shadowResource.chars = WIFI_2D_CHARACTER_RESOURCE_NONE;
        CellActorSystem_FreePltt(sys->shadowResource.palette);
        sys->shadowResource.palette = WIFI_2D_CHARACTER_RESOURCE_NONE;
        CellActorSystem_FreeCellAnims(sys->shadowResource.cellAnims);
        sys->shadowResource.cellAnims = WIFI_2D_CHARACTER_RESOURCE_NONE;
    }
}

static BOOL Wifi2DCharacter_ShResourceCheck(const Wifi2DCharacterShadowResource *res) {
    if (res->chars != WIFI_2D_CHARACTER_RESOURCE_NONE) {
        return TRUE;
    }
    return FALSE;
}

static void Wifi2DCharacter_UnionPlttLoad(Wifi2DCharacterSystem *sys, u32 vramType, u32 plttOffset, u32 heapId) {
    sys->unionPltt = CellActorSystem_LoadPlttRange(sys->handles[1], WIFI_2D_CHARACTER_ARC_UNIONPLTT, vramType,
                                                   plttOffset, 0, WIFI_2D_CHARACTER_UNIONPLTT_NUMBER, heapId);
}

static void Wifi2DCharacter_UnionPlttDelete(Wifi2DCharacterSystem *sys) {
    CellActorSystem_FreePltt(sys->unionPltt);
    sys->unionPltt = WIFI_2D_CHARACTER_RESOURCE_NONE;
}

static void Wifi2DCharacter_UnionAnimResourceLoad(Wifi2DCharacterSystem *sys, u32 heapId) {
    int i;

    for (i = 0; i < WIFI_2D_CHARACTER_UNION_CHARACTER_NUMBER; i++) {
        sys->animResource[i].cellAnims = CellActorSystem_LoadCellAnims(
            sys->handles[1], WIFI_2D_CHARACTER_ARC_UNIONCELL(i), WIFI_2D_CHARACTER_ARC_UNIONANM(i), heapId);
    }
}

static void Wifi2DCharacter_UnionAnimResourceDelete(Wifi2DCharacterSystem *sys) {
    int i;

    for (i = 0; i < WIFI_2D_CHARACTER_UNION_CHARACTER_NUMBER; i++) {
        CellActorSystem_FreeCellAnims(sys->animResource[i].cellAnims);
        sys->animResource[i].cellAnims = WIFI_2D_CHARACTER_RESOURCE_NONE;
    }
}

static Wifi2DCharacterWork *Wifi2DCharacter_WorkCleanGet(Wifi2DCharacterSystem *sys) {
    int i;

    for (i = 0; i < sys->objNumber; i++) {
        if (Wifi2DCharacter_WorkCleanCheck(&sys->objs[i]) == TRUE) {
            return &sys->objs[i];
        }
    }
    return NULL;
}

static void Wifi2DCharacter_WorkPatAnimUpdate(Wifi2DCharacterWork *work) {
    if (sWifi2DCharacterAnimMainFuncs[work->animType] != NULL) {
        sWifi2DCharacterAnimMainFuncs[work->animType](work);
    }
}

static void Wifi2DCharacter_WorkPatAnimWayInit(Wifi2DCharacterWork *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way);
}

static void Wifi2DCharacter_WorkPatAnimRotaInit(Wifi2DCharacterWork *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, 4);
}

static void Wifi2DCharacter_WorkPatAnimWalkInit(Wifi2DCharacterWork *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 5);
}

// Finishes in the way the character faced
static void Wifi2DCharacter_WorkPatAnimTurnInit(Wifi2DCharacterWork *work, u32 way) {
    CellActor_ChangeSequence(work->actor, work->way + 5);
    work->way = way;
}

static void Wifi2DCharacter_WorkPatAnimRunInit(Wifi2DCharacterWork *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 9);
}

static void Wifi2DCharacter_WorkPatAnimWallWalkInit(Wifi2DCharacterWork *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 5);
}

static void Wifi2DCharacter_WorkPatAnimSlowWalkInit(Wifi2DCharacterWork *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 5);
}

static void Wifi2DCharacter_WorkPatAnimHighWalk2Init(Wifi2DCharacterWork *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 5);
}

static void Wifi2DCharacter_WorkPatAnimHighWalk4Init(Wifi2DCharacterWork *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 5);
}

static void Wifi2DCharacter_WorkPatAnimRotaMain(Wifi2DCharacterWork *work) {
    CellActor_SetAnimSpeed(work->actor, 2 * FX32_ONE);
}

static void Wifi2DCharacter_WorkPatAnimWalkMain(Wifi2DCharacterWork *work) {
    CellActor_SetAnimSpeed(work->actor, 2 * FX32_ONE);
}

// Turns to the new way after the first frame
static void Wifi2DCharacter_WorkPatAnimTurnMain(Wifi2DCharacterWork *work) {
    if (work->frame == 0) {
        CellActor_SetAnimSpeed(work->actor, 1);
    } else {
        CellActor_SetSequence(work->actor, work->way + 5);
    }
}

static void Wifi2DCharacter_WorkPatAnimRunMain(Wifi2DCharacterWork *work) {
    CellActor_SetAnimSpeed(work->actor, 2 * FX32_ONE);
}

static void Wifi2DCharacter_WorkPatAnimWallWalkMain(Wifi2DCharacterWork *work) {
    CellActor_SetAnimSpeed(work->actor, FX32_ONE);
}

static void Wifi2DCharacter_WorkPatAnimSlowWalkMain(Wifi2DCharacterWork *work) {
    CellActor_SetAnimSpeed(work->actor, FX32_ONE);
}

static void Wifi2DCharacter_WorkPatAnimHighWalk2Main(Wifi2DCharacterWork *work) {
    CellActor_SetAnimSpeed(work->actor, 8 * FX32_ONE);
}

static void Wifi2DCharacter_WorkPatAnimHighWalk4Main(Wifi2DCharacterWork *work) {
    CellActor_SetAnimSpeed(work->actor, 6 * FX32_ONE);
}

static BOOL Wifi2DCharacter_WorkCleanCheck(const Wifi2DCharacterWork *work) {
    if (work->actor == NULL) {
        return TRUE;
    }
    return FALSE;
}
