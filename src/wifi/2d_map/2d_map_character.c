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
#define WIFI_2DC_RESOURCE_NONE 0xffffffff

// The files of ARCID_WIFI_2DCHAR: for each of the two player characters a cell and an animation, then a palette and
// characters, then the shadow's
#define WIFI_2DC_ARC_ANIM(character) (((character) - WIFI_2DC_CHARACTER_HERO) * 2)
#define WIFI_2DC_ARC_PLTT(character) (((character) - WIFI_2DC_CHARACTER_HERO) * 2 + 4)
#define WIFI_2DC_ARC_CHAR(character) (((character) - WIFI_2DC_CHARACTER_HERO) * 2 + 5)
#define WIFI_2DC_ARC_SHADOW_ANIM 8
#define WIFI_2DC_ARC_SHADOW_CELL 9
#define WIFI_2DC_ARC_SHADOW_PLTT 10
#define WIFI_2DC_ARC_SHADOW_CHAR 11

// The files of ARCID_WIFI_UNIONCHAR: the palettes all its characters share, their characters, then a cell and an
// animation for each
#define WIFI_2DC_ARC_UNIONPLTT 0
#define WIFI_2DC_ARC_UNIONCHAR(character) ((character) + 1)
#define WIFI_2DC_ARC_UNIONCELL(character) ((character) * 2 + 17)
#define WIFI_2DC_ARC_UNIONANM(character) ((character) * 2 + 18)

#define WIFI_2DC_UNIONPLTT_NUMBER 8

// Where the shadow is from its character
#define WIFI_2DC_SHADOW_OFFSET_X 8
#define WIFI_2DC_SHADOW_OFFSET_Y 14

// A pattern animation that never ends
#define WIFI_2DC_ANMFRAME_LOOP 0xff

// A character's graphics
typedef struct {
    // Whether it is a Union Room character, whose palette is the shared one
    BOOL unionCharacter;
    u32 chars;
    u32 palette;
    u32 vramType;
    u32 moveType;
} WIFI_2DCRES;

typedef struct {
    u32 unk0[4];
    u32 cellAnims;
} WIFI_2DCANMRES;

typedef struct {
    u32 chars;
    u32 palette;
    u32 cellAnims;
} WIFI_2DCSHRES;

struct WIFI_2DCWK {
    const WIFI_2DCRES *res;
    CellActor *actor;
    CellActor *shadow;
    u32 animType;
    u32 way;
    s16 frame;
};

struct WIFI_2DCSYS {
    CellActorUnit *unit;
    void *unused;
    WIFI_2DCWK *objs;
    u32 objNumber;
    WIFI_2DCRES res[WIFI_2DC_CHARACTER_NUMBER];
    WIFI_2DCANMRES animResource[WIFI_2DC_CHARACTER_NUMBER];
    WIFI_2DCSHRES shadowResource;
    u32 unk2ec;
    u32 shadowPriority;
    u32 unionPltt;
    ArcTool *handles[2];
    u8 unk300[0x30];
    // The player character that is loaded, which nothing reads
    u32 shadowCharacter;
};

static void Wifi_2DC_AnimResourceLoad(WIFI_2DCSYS *sys, u32 unused, u32 heapId);
static void Wifi_2DC_AnimResourceDel(WIFI_2DCSYS *sys, u32 unused);
static u32 Wifi_2DC_CharNoGet(u32 characterId);
static BOOL Wifi_2DC_CharNoCheck(u32 characterId, u32 moveType);
static void Wifi_2DC_CharResourceLoad(WIFI_2DCSYS *sys, u32 characterId, u32 vramType, u32 moveType, u32 heapId,
                                      BOOL unionCharacter);
static void Wifi_2DC_CharResourceLoadNormal(WIFI_2DCSYS *sys, u32 characterId, u32 vramType, u32 moveType, u32 heapId);
static void Wifi_2DC_CharResourceLoadUnion(WIFI_2DCSYS *sys, u32 characterId, u32 vramType, u32 moveType, u32 heapId);
static void Wifi_2DC_CharResourceDel(WIFI_2DCSYS *sys, u32 characterId);
static void Wifi_2DC_CharResourceDelNormal(WIFI_2DCSYS *sys, u32 characterId);
static void Wifi_2DC_CharResourceDelUnion(WIFI_2DCSYS *sys, u32 characterId);
static BOOL Wifi_2DC_CharResourceCheck(const WIFI_2DCSYS *sys, u32 characterId);
static void Wifi_2DC_ShResourceLoad(WIFI_2DCSYS *sys, u32 vramType, u32 heapId);
static void Wifi_2DC_ShResourceDel(WIFI_2DCSYS *sys);
static BOOL Wifi_2DC_ShResourceCheck(const WIFI_2DCSHRES *res);
static void Wifi_2DC_UnionPlttLoad(WIFI_2DCSYS *sys, u32 vramType, u32 plttOffset, u32 heapId);
static void Wifi_2DC_UnionPlttDel(WIFI_2DCSYS *sys);
static void Wifi_2DC_UnionAnimResourceLoad(WIFI_2DCSYS *sys, u32 heapId);
static void Wifi_2DC_UnionAnimResourceDel(WIFI_2DCSYS *sys);
static WIFI_2DCWK *Wifi_2DC_WorkCleanGet(WIFI_2DCSYS *sys);
static void Wifi_2DC_WorkPatAnimUpdate(WIFI_2DCWK *work);
static void Wifi_2DC_WorkPatAnimWayInit(WIFI_2DCWK *work, u32 way);
static void Wifi_2DC_WorkPatAnimRotaInit(WIFI_2DCWK *work, u32 way);
static void Wifi_2DC_WorkPatAnimWalkInit(WIFI_2DCWK *work, u32 way);
static void Wifi_2DC_WorkPatAnimTurnInit(WIFI_2DCWK *work, u32 way);
static void Wifi_2DC_WorkPatAnimRunInit(WIFI_2DCWK *work, u32 way);
static void Wifi_2DC_WorkPatAnimWallWalkInit(WIFI_2DCWK *work, u32 way);
static void Wifi_2DC_WorkPatAnimSlowWalkInit(WIFI_2DCWK *work, u32 way);
static void Wifi_2DC_WorkPatAnimHighWalk2Init(WIFI_2DCWK *work, u32 way);
static void Wifi_2DC_WorkPatAnimHighWalk4Init(WIFI_2DCWK *work, u32 way);
static void Wifi_2DC_WorkPatAnimRotaMain(WIFI_2DCWK *work);
static void Wifi_2DC_WorkPatAnimWalkMain(WIFI_2DCWK *work);
static void Wifi_2DC_WorkPatAnimTurnMain(WIFI_2DCWK *work);
static void Wifi_2DC_WorkPatAnimRunMain(WIFI_2DCWK *work);
static void Wifi_2DC_WorkPatAnimWallWalkMain(WIFI_2DCWK *work);
static void Wifi_2DC_WorkPatAnimSlowWalkMain(WIFI_2DCWK *work);
static void Wifi_2DC_WorkPatAnimHighWalk2Main(WIFI_2DCWK *work);
static void Wifi_2DC_WorkPatAnimHighWalk4Main(WIFI_2DCWK *work);
static BOOL Wifi_2DC_WorkCleanCheck(const WIFI_2DCWK *work);

// How many frames each animation lasts
static const u8 sWifi_2DC_AnimFrames[WIFI_2DC_ANMNUM] = {
    1, WIFI_2DC_ANMFRAME_LOOP, 8, 2, 4, 16, 16, 2, 4, 0,
};

static void (*const sWifi_2DC_AnimInitFuncs[WIFI_2DC_ANMNUM])(WIFI_2DCWK *work, u32 way) = {
    Wifi_2DC_WorkPatAnimWayInit,       Wifi_2DC_WorkPatAnimRotaInit,
    Wifi_2DC_WorkPatAnimWalkInit,      Wifi_2DC_WorkPatAnimTurnInit,
    Wifi_2DC_WorkPatAnimRunInit,       Wifi_2DC_WorkPatAnimWallWalkInit,
    Wifi_2DC_WorkPatAnimSlowWalkInit,  Wifi_2DC_WorkPatAnimHighWalk2Init,
    Wifi_2DC_WorkPatAnimHighWalk4Init, NULL,
};

static void (*const sWifi_2DC_AnimMainFuncs[WIFI_2DC_ANMNUM])(WIFI_2DCWK *work) = {
    NULL,
    Wifi_2DC_WorkPatAnimRotaMain,
    Wifi_2DC_WorkPatAnimWalkMain,
    Wifi_2DC_WorkPatAnimTurnMain,
    Wifi_2DC_WorkPatAnimRunMain,
    Wifi_2DC_WorkPatAnimWallWalkMain,
    Wifi_2DC_WorkPatAnimSlowWalkMain,
    Wifi_2DC_WorkPatAnimHighWalk2Main,
    Wifi_2DC_WorkPatAnimHighWalk4Main,
    NULL,
};

WIFI_2DCSYS *Wifi_2DC_SystemInit(CellActorUnit *unit, void *unused, u32 objNumber, u32 heapId) {
    WIFI_2DCSYS *sys;
    int i;

    sys = GFL_HeapAllocate(heapId, sizeof(WIFI_2DCSYS), TRUE, "wifi_2dchar.c", 339);
    sys->unit = unit;
    sys->unused = unused;
    sys->handles[0] = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_2DCHAR, heapId);
    sys->handles[1] = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, heapId);

    for (i = 0; i < WIFI_2DC_CHARACTER_NUMBER; i++) {
        sys->res[i].chars = WIFI_2DC_RESOURCE_NONE;
    }
    sys->shadowResource.chars = WIFI_2DC_RESOURCE_NONE;
    sys->unionPltt = WIFI_2DC_RESOURCE_NONE;

    Wifi_2DC_AnimResourceLoad(sys, 0, heapId);

    sys->objNumber = objNumber;
    sys->objs = GFL_HeapAllocate(heapId, sizeof(WIFI_2DCWK) * sys->objNumber, TRUE, "wifi_2dchar.c", 379);
    return sys;
}

void Wifi_2DC_SystemExit(WIFI_2DCSYS *sys) {
    int i;

    for (i = 0; i < sys->objNumber; i++) {
        if (Wifi_2DC_WorkCleanCheck(&sys->objs[i]) == FALSE) {
            Wifi_2DC_WorkDel(&sys->objs[i]);
        }
    }
    Wifi_2DC_AnimResourceDel(sys, 0);
    Wifi_2DC_AllResourceDel(sys);
    GFL_ArcToolFree(sys->handles[0]);
    GFL_ArcToolFree(sys->handles[1]);
    GFL_HeapFree(sys->objs);
    GFL_HeapFree(sys);
}

void Wifi_2DC_ResourceSet(WIFI_2DCSYS *sys, u32 characterId, u32 vramType, u32 moveType, u32 heapId) {
    u32 charNo;

    Wifi_2DC_CharNoCheck(characterId, moveType);
    charNo = Wifi_2DC_CharNoGet(characterId);
    Wifi_2DC_CharResourceLoad(sys, charNo, vramType, moveType, heapId, FALSE);
}

void Wifi_2DC_AllResourceDel(WIFI_2DCSYS *sys) {
    int i;

    if (sys->unionPltt != WIFI_2DC_RESOURCE_NONE) {
        Wifi_2DC_UnionResourceDel(sys);
    }
    for (i = 0; i < WIFI_2DC_CHARACTER_NUMBER; i++) {
        if (Wifi_2DC_CharResourceCheck(sys, i) == TRUE) {
            Wifi_2DC_CharResourceDel(sys, i);
        }
    }
}

void Wifi_2DC_UnionResourceSet(WIFI_2DCSYS *sys, u32 vramType, u32 moveType, u32 plttOffset, u32 heapId) {
    int i;

    Wifi_2DC_UnionPlttLoad(sys, vramType, plttOffset, heapId);
    Wifi_2DC_UnionAnimResourceLoad(sys, heapId);
    for (i = 0; i < WIFI_2DC_UNIONCHARA_NUMBER; i++) {
        Wifi_2DC_CharResourceLoad(sys, i, vramType, moveType, heapId, TRUE);
    }
}

void Wifi_2DC_UnionResourceDel(WIFI_2DCSYS *sys) {
    int i;

    Wifi_2DC_UnionPlttDel(sys);
    Wifi_2DC_UnionAnimResourceDel(sys);
    for (i = 0; i < WIFI_2DC_UNIONCHARA_NUMBER; i++) {
        Wifi_2DC_CharResourceDel(sys, i);
    }
}

void Wifi_2DC_ShadowResourceSet(WIFI_2DCSYS *sys, u32 vramType, u32 priority, u32 heapId) {
    Wifi_2DC_ShResourceLoad(sys, vramType, heapId);
    sys->shadowPriority = priority;
}

void Wifi_2DC_ShadowResourceDel(WIFI_2DCSYS *sys) {
    Wifi_2DC_ShResourceDel(sys);
}

WIFI_2DCWK *Wifi_2DC_WorkAdd(WIFI_2DCSYS *sys, const WIFI_2DC_WKDATA *data, u32 characterId, u32 heapId) {
    WIFI_2DCWK *work;
    u32 charNo;
    CellActorSetup setup;

    work = Wifi_2DC_WorkCleanGet(sys);
    charNo = Wifi_2DC_CharNoGet(characterId);

    setup.x = data->x;
    setup.y = data->y;
    setup.sequence = 0;
    setup.priority = data->priority;
    setup.bgPriority = data->bgPriority;
    work->actor = CellActor_Create(sys->unit, sys->res[charNo].chars, sys->res[charNo].palette,
                                   sys->animResource[charNo].cellAnims, &setup, 0, heapId);
    CellActor_SetBgPriority(work->actor, (u8)data->bgPriority);

    if (sys->res[charNo].moveType == WIFI_2DC_MOVENORMAL) {
        CellActor_SetAnimFrame(work->actor, 6);
    } else {
        CellActor_SetAnimFrame(work->actor, 1);
    }

    work->animType = WIFI_2DC_ANMNONE;
    work->frame = 0;
    work->way = 1;
    work->res = &sys->res[charNo];

    if (Wifi_2DC_ShResourceCheck(&sys->shadowResource)) {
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

void Wifi_2DC_WorkDel(WIFI_2DCWK *work) {
    if (work->shadow != NULL) {
        CellActor_Delete(work->shadow);
    }
    CellActor_Delete(work->actor);
    MI_CpuFill8(work, 0, sizeof(WIFI_2DCWK));
}

void Wifi_2DC_WorkMatrixSet(WIFI_2DCWK *work, s16 x, s16 y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    CellActor_SetPosition(work->actor, &pos);
    if (work->shadow != NULL) {
        pos.x += WIFI_2DC_SHADOW_OFFSET_X;
        pos.y += WIFI_2DC_SHADOW_OFFSET_Y;
        CellActor_SetPosition(work->shadow, &pos);
    }
}

void Wifi_2DC_WorkDrawPriSet(WIFI_2DCWK *work, u16 priority) {
    CellActor_SetPriority(work->actor, priority);
}

u32 Wifi_2DC_WorkDrawPriGet(const WIFI_2DCWK *work) {
    return CellActor_GetPriority(work->actor);
}

void Wifi_2DC_WorkDrawFlagSet(WIFI_2DCWK *work, BOOL flag) {
    CellActor_SetVisible(work->actor, flag);
    if (work->shadow != NULL) {
        CellActor_SetVisible(work->shadow, flag);
    }
}

void Wifi_2DC_WorkShadowDrawFlagSet(WIFI_2DCWK *work, BOOL flag) {
    if (work->shadow != NULL) {
        CellActor_SetVisible(work->shadow, flag);
    }
}

BOOL Wifi_2DC_WorkDrawFlagGet(const WIFI_2DCWK *work) {
    return CellActor_IsVisible(work->actor);
}

u32 Wifi_2DC_WorkMoveTypeGet(const WIFI_2DCWK *work) {
    return work->res->moveType;
}

u32 Wifi_2DC_WorkAnimTypeGet(const WIFI_2DCWK *work) {
    return work->animType;
}

void Wifi_2DC_WorkAnimFrameSet(WIFI_2DCWK *work, u16 frame) {
    CellActor_SetAnimFrame(work->actor, frame);
}

u16 Wifi_2DC_WorkAnimFrameGet(const WIFI_2DCWK *work) {
    return CellActor_GetAnimFrame(work->actor);
}

void Wifi_2DC_WorkShadowMatrixSet(WIFI_2DCWK *work, s16 x, s16 y) {
    CellActorPosition pos;

    if (work->shadow != NULL) {
        pos.x = x + WIFI_2DC_SHADOW_OFFSET_X;
        pos.y = y + WIFI_2DC_SHADOW_OFFSET_Y;
        CellActor_SetPosition(work->shadow, &pos);
    }
}

void Wifi_2DC_WorkPatAnimStart(WIFI_2DCWK *work, u32 animType, u32 way) {
    work->frame = 0;
    work->animType = animType;
    if (sWifi_2DC_AnimInitFuncs[animType] != NULL) {
        sWifi_2DC_AnimInitFuncs[animType](work, way);
    }
}

void Wifi_2DC_WorkPatAnimMain(WIFI_2DCWK *work) {
    BOOL update = FALSE;

    if (sWifi_2DC_AnimFrames[work->animType] == WIFI_2DC_ANMFRAME_LOOP) {
        update = TRUE;
    } else if (sWifi_2DC_AnimFrames[work->animType] >= work->frame + 1) {
        update = TRUE;
    }

    if (update == TRUE) {
        Wifi_2DC_WorkPatAnimUpdate(work);
        work->frame++;
    }
}

static void Wifi_2DC_AnimResourceLoad(WIFI_2DCSYS *sys, u32 unused, u32 heapId) {
    int i;

    for (i = WIFI_2DC_CHARACTER_HERO; i < WIFI_2DC_CHARACTER_NUMBER; i++) {
        sys->animResource[i].cellAnims =
            CellActorSystem_LoadCellAnims(sys->handles[0], WIFI_2DC_ARC_ANIM(i), WIFI_2DC_ARC_ANIM(i) + 1, heapId);
    }
}

static void Wifi_2DC_AnimResourceDel(WIFI_2DCSYS *sys, u32 unused) {
    int i;

    for (i = WIFI_2DC_CHARACTER_HERO; i < WIFI_2DC_CHARACTER_NUMBER; i++) {
        CellActorSystem_FreeCellAnims(sys->animResource[i].cellAnims);
        sys->animResource[i].cellAnims = 0;
    }
}

static u32 Wifi_2DC_CharNoGet(u32 characterId) {
    return characterId;
}

static BOOL Wifi_2DC_CharNoCheck(u32 characterId, u32 moveType) {
    return TRUE;
}

static void Wifi_2DC_CharResourceLoad(WIFI_2DCSYS *sys, u32 characterId, u32 vramType, u32 moveType, u32 heapId,
                                      BOOL unionCharacter) {
    if (unionCharacter == FALSE) {
        Wifi_2DC_CharResourceLoadNormal(sys, characterId, vramType, moveType, heapId);
    } else {
        Wifi_2DC_CharResourceLoadUnion(sys, characterId, vramType, moveType, heapId);
    }
}

static void Wifi_2DC_CharResourceLoadNormal(WIFI_2DCSYS *sys, u32 characterId, u32 vramType, u32 moveType, u32 heapId) {
    sys->res[characterId].chars =
        CellActorSystem_LoadChars(sys->handles[0], WIFI_2DC_ARC_CHAR(characterId), FALSE, vramType, heapId);
    sys->res[characterId].palette =
        CellActorSystem_LoadPlttRange(sys->handles[0], WIFI_2DC_ARC_PLTT(characterId), vramType, 0x100, 0, 2, heapId);
    sys->res[characterId].vramType = vramType;
    sys->res[characterId].moveType = moveType;
    sys->res[characterId].unionCharacter = FALSE;
}

static void Wifi_2DC_CharResourceLoadUnion(WIFI_2DCSYS *sys, u32 characterId, u32 vramType, u32 moveType, u32 heapId) {
    sys->res[characterId].chars =
        CellActorSystem_LoadChars(sys->handles[1], WIFI_2DC_ARC_UNIONCHAR(characterId), FALSE, vramType, heapId);
    sys->res[characterId].palette = sys->unionPltt;
    sys->res[characterId].vramType = vramType;
    sys->res[characterId].moveType = moveType;
    sys->res[characterId].unionCharacter = TRUE;
}

static void Wifi_2DC_CharResourceDel(WIFI_2DCSYS *sys, u32 characterId) {
    if (sys->res[characterId].unionCharacter == FALSE) {
        Wifi_2DC_CharResourceDelNormal(sys, characterId);
    } else {
        Wifi_2DC_CharResourceDelUnion(sys, characterId);
    }
}

static void Wifi_2DC_CharResourceDelNormal(WIFI_2DCSYS *sys, u32 characterId) {
    CellActorSystem_FreeChars(sys->res[characterId].chars);
    CellActorSystem_FreePltt(sys->res[characterId].palette);
    sys->res[characterId].chars = WIFI_2DC_RESOURCE_NONE;
    sys->res[characterId].palette = WIFI_2DC_RESOURCE_NONE;
}

static void Wifi_2DC_CharResourceDelUnion(WIFI_2DCSYS *sys, u32 characterId) {
    CellActorSystem_FreeChars(sys->res[characterId].chars);
    sys->res[characterId].chars = WIFI_2DC_RESOURCE_NONE;
}

static BOOL Wifi_2DC_CharResourceCheck(const WIFI_2DCSYS *sys, u32 characterId) {
    if (sys->res[characterId].chars != WIFI_2DC_RESOURCE_NONE) {
        return TRUE;
    }
    return FALSE;
}

static void Wifi_2DC_ShResourceLoad(WIFI_2DCSYS *sys, u32 vramType, u32 heapId) {
    if (Wifi_2DC_CharResourceCheck(sys, WIFI_2DC_CHARACTER_HERO) == TRUE) {
        sys->shadowCharacter = WIFI_2DC_CHARACTER_HERO;
    } else if (Wifi_2DC_CharResourceCheck(sys, WIFI_2DC_CHARACTER_HEROINE) == TRUE) {
        sys->shadowCharacter = WIFI_2DC_CHARACTER_HEROINE;
    }

    sys->shadowResource.cellAnims =
        CellActorSystem_LoadCellAnims(sys->handles[0], WIFI_2DC_ARC_SHADOW_CELL, WIFI_2DC_ARC_SHADOW_ANIM, heapId);
    sys->shadowResource.chars =
        CellActorSystem_LoadChars(sys->handles[0], WIFI_2DC_ARC_SHADOW_CHAR, FALSE, vramType, heapId);
    sys->shadowResource.palette =
        CellActorSystem_LoadPlttRange(sys->handles[0], WIFI_2DC_ARC_SHADOW_PLTT, vramType, 0x140, 0, 1, heapId);
}

static void Wifi_2DC_ShResourceDel(WIFI_2DCSYS *sys) {
    if (Wifi_2DC_ShResourceCheck(&sys->shadowResource) == TRUE) {
        CellActorSystem_FreeChars(sys->shadowResource.chars);
        sys->shadowResource.chars = WIFI_2DC_RESOURCE_NONE;
        CellActorSystem_FreePltt(sys->shadowResource.palette);
        sys->shadowResource.palette = WIFI_2DC_RESOURCE_NONE;
        CellActorSystem_FreeCellAnims(sys->shadowResource.cellAnims);
        sys->shadowResource.cellAnims = WIFI_2DC_RESOURCE_NONE;
    }
}

static BOOL Wifi_2DC_ShResourceCheck(const WIFI_2DCSHRES *res) {
    if (res->chars != WIFI_2DC_RESOURCE_NONE) {
        return TRUE;
    }
    return FALSE;
}

static void Wifi_2DC_UnionPlttLoad(WIFI_2DCSYS *sys, u32 vramType, u32 plttOffset, u32 heapId) {
    sys->unionPltt = CellActorSystem_LoadPlttRange(sys->handles[1], WIFI_2DC_ARC_UNIONPLTT, vramType, plttOffset, 0,
                                                   WIFI_2DC_UNIONPLTT_NUMBER, heapId);
}

static void Wifi_2DC_UnionPlttDel(WIFI_2DCSYS *sys) {
    CellActorSystem_FreePltt(sys->unionPltt);
    sys->unionPltt = WIFI_2DC_RESOURCE_NONE;
}

static void Wifi_2DC_UnionAnimResourceLoad(WIFI_2DCSYS *sys, u32 heapId) {
    int i;

    for (i = 0; i < WIFI_2DC_UNIONCHARA_NUMBER; i++) {
        sys->animResource[i].cellAnims =
            CellActorSystem_LoadCellAnims(sys->handles[1], WIFI_2DC_ARC_UNIONCELL(i), WIFI_2DC_ARC_UNIONANM(i), heapId);
    }
}

static void Wifi_2DC_UnionAnimResourceDel(WIFI_2DCSYS *sys) {
    int i;

    for (i = 0; i < WIFI_2DC_UNIONCHARA_NUMBER; i++) {
        CellActorSystem_FreeCellAnims(sys->animResource[i].cellAnims);
        sys->animResource[i].cellAnims = WIFI_2DC_RESOURCE_NONE;
    }
}

static WIFI_2DCWK *Wifi_2DC_WorkCleanGet(WIFI_2DCSYS *sys) {
    int i;

    for (i = 0; i < sys->objNumber; i++) {
        if (Wifi_2DC_WorkCleanCheck(&sys->objs[i]) == TRUE) {
            return &sys->objs[i];
        }
    }
    return NULL;
}

static void Wifi_2DC_WorkPatAnimUpdate(WIFI_2DCWK *work) {
    if (sWifi_2DC_AnimMainFuncs[work->animType] != NULL) {
        sWifi_2DC_AnimMainFuncs[work->animType](work);
    }
}

static void Wifi_2DC_WorkPatAnimWayInit(WIFI_2DCWK *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way);
}

static void Wifi_2DC_WorkPatAnimRotaInit(WIFI_2DCWK *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, 4);
}

static void Wifi_2DC_WorkPatAnimWalkInit(WIFI_2DCWK *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 5);
}

// Finishes in the way the character faced
static void Wifi_2DC_WorkPatAnimTurnInit(WIFI_2DCWK *work, u32 way) {
    CellActor_ChangeSequence(work->actor, work->way + 5);
    work->way = way;
}

static void Wifi_2DC_WorkPatAnimRunInit(WIFI_2DCWK *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 9);
}

static void Wifi_2DC_WorkPatAnimWallWalkInit(WIFI_2DCWK *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 5);
}

static void Wifi_2DC_WorkPatAnimSlowWalkInit(WIFI_2DCWK *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 5);
}

static void Wifi_2DC_WorkPatAnimHighWalk2Init(WIFI_2DCWK *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 5);
}

static void Wifi_2DC_WorkPatAnimHighWalk4Init(WIFI_2DCWK *work, u32 way) {
    work->way = way;
    CellActor_ChangeSequence(work->actor, way + 5);
}

static void Wifi_2DC_WorkPatAnimRotaMain(WIFI_2DCWK *work) {
    CellActor_SetAnimSpeed(work->actor, 2 * FX32_ONE);
}

static void Wifi_2DC_WorkPatAnimWalkMain(WIFI_2DCWK *work) {
    CellActor_SetAnimSpeed(work->actor, 2 * FX32_ONE);
}

// Turns to the new way after the first frame
static void Wifi_2DC_WorkPatAnimTurnMain(WIFI_2DCWK *work) {
    if (work->frame == 0) {
        CellActor_SetAnimSpeed(work->actor, 1);
    } else {
        CellActor_SetSequence(work->actor, work->way + 5);
    }
}

static void Wifi_2DC_WorkPatAnimRunMain(WIFI_2DCWK *work) {
    CellActor_SetAnimSpeed(work->actor, 2 * FX32_ONE);
}

static void Wifi_2DC_WorkPatAnimWallWalkMain(WIFI_2DCWK *work) {
    CellActor_SetAnimSpeed(work->actor, FX32_ONE);
}

static void Wifi_2DC_WorkPatAnimSlowWalkMain(WIFI_2DCWK *work) {
    CellActor_SetAnimSpeed(work->actor, FX32_ONE);
}

static void Wifi_2DC_WorkPatAnimHighWalk2Main(WIFI_2DCWK *work) {
    CellActor_SetAnimSpeed(work->actor, 8 * FX32_ONE);
}

static void Wifi_2DC_WorkPatAnimHighWalk4Main(WIFI_2DCWK *work) {
    CellActor_SetAnimSpeed(work->actor, 6 * FX32_ONE);
}

static BOOL Wifi_2DC_WorkCleanCheck(const WIFI_2DCWK *work) {
    if (work->actor == NULL) {
        return TRUE;
    }
    return FALSE;
}
