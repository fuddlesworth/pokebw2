// The crowds of Castelia City's streets, started by script command 0x134 (CasteliaRushInit): up to 32 passers-by walk
// along the lanes of the zone's entry in archive 183, step around whoever stands in their way, some of them stop to
// talk to the player, and speech balloons of message file 209 pop up at random places of the bottom screen. The ROM
// embeds no name for this file, so its name is a guess after swan's name of its process, CASTELIA_RUSH_PROC_DEF
#include "types.h"
#include "constants/arc.h"
#include "constants/directions.h"
#include "constants/script_text_banks.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/gimmick/gimmick_castelia_rush.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/zone/zone_data.h"

// File 5 of archive 183: the zones that have a crowd, as u32s, in the order of their files
#define CASTELIA_RUSH_FILE_ZONES 5
// File 6 of archive 183: the scripts of the object codes, CasteliaRushScripts entries
#define CASTELIA_RUSH_FILE_SCRIPTS 6

#define PASSERBY_COUNT 32
#define PASSERBY_FIRST_ID 48
#define LANE_COUNT 2
#define BALLOON_COUNT 16
// How many frames a balloon stays up
#define BALLOON_FRAMES 16

// The script of a passer-by that talks to no one
#define SCRID_PASSERBY_NONE 2000

enum {
    PASSERBY_WALKER,
    // A passer-by who talks to the player when the player stands in its way
    PASSERBY_TALKER,
};

enum {
    PASSERBY_STATE_WAIT,
    PASSERBY_STATE_STEP,
    PASSERBY_STATE_END,
};

// A lane of a street: the passers-by start on one edge and walk in the lane's direction for its number of steps
typedef struct {
    u16 zMin;
    u16 zMax;
    u16 xMin;
    u16 xMax;
    u16 dir;
    u16 steps;
} CasteliaRushLane;

// The scripts that a passer-by of an object code picks from at random
typedef struct {
    u32 objCode;
    u16 scripts[6];
} CasteliaRushScripts;

// A zone's crowd, the first 0x32 bytes from its file of archive 183
typedef struct {
    // The frames between passers-by, and the base of the frames between balloons, by day period
    s16 intervals[5];
    u16 unkA;
    u8 laneCount;
    u8 objCodeCount;
    u16 objCodes[4];
    // The balloons show messages messageBase to messageBase + msgCount - 1
    u8 messageBase;
    u8 msgCount;
    // The frames that a passer-by takes for a step
    u8 stepFrames;
    u8 unk19;
    CasteliaRushLane lanes[LANE_COUNT];
    // The frames since each lane's last passer-by
    s16 laneTimers[LANE_COUNT];
    CasteliaRushScripts *scripts;
    u32 scriptCount;
} CasteliaRushConfig;

typedef struct {
    u8 active;
    u8 state;
    u8 type;
    u8 dir;
    u16 steps;
    u16 scriptId;
    u16 id;
    // The walking animation command of the passer-by's speed, for direction 0
    u16 walkActionCommand;
    FieldActor *actor;
    const CasteliaRushLane *lane;
    // Whether the passer-by stepped aside last, and the direction it took
    u16 dodging;
    u16 dodgeDirection;
} CasteliaRushPasserby;

typedef struct {
    u16 active;
    u8 x;
    u8 y;
    u16 index;
    s16 timer;
} CasteliaRushBalloon;

typedef struct {
    s16 timer;
    s16 interval;
    u32 next;
    MessageData *messageData;
    FieldMessageBG *messageBGSystem;
    CasteliaRushBalloon balloons[BALLOON_COUNT];
} CasteliaRushBalloons;

struct CasteliaRush {
    FieldPlayer *player;
    MMSystem *actorSystem;
    CasteliaRushPasserby passersby[PASSERBY_COUNT];
    CasteliaRushConfig config;
    CasteliaRushBalloons balloons;
};

typedef void (*PasserbyUpdateFunction)(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldPlayer *player);
typedef void (*PasserbyStartFunction)(CasteliaRushPasserby *passerby);

static void CasteliaRush_Init(FieldAsyncProc *proc, Field *field, void *data);
static void CasteliaRush_Free(FieldAsyncProc *proc, Field *field, void *data);
static void CasteliaRush_Update(FieldAsyncProc *proc, Field *field, void *data);
static CasteliaRushPasserby *CasteliaRush_FindFreePasserby(CasteliaRush *rush);
static const CasteliaRushPasserby *CasteliaRush_FindTalkerAhead(const CasteliaRush *rush, u16 x, u16 z, u16 dir,
                                                                BOOL unused, BOOL *occupied);
static void Passerby_Init(CasteliaRushPasserby *passerby, MMSystem *actorSystem, u16 zoneId,
                          const CasteliaRushConfig *config, u32 index);
static void Passerby_Free(CasteliaRushPasserby *passerby);
static void Passerby_Update(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldPlayer *player);
static void Passerby_Start(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldPlayer *player, u8 type, u16 x,
                           u16 z, u16 dir, u16 steps, const CasteliaRushLane *lane);
static void Passerby_StopTalker(CasteliaRushPasserby *passerby);
static void Passerby_End(CasteliaRushPasserby *passerby);
static void Passerby_StepAside(CasteliaRushPasserby *passerby, FieldActor *obstacle);
static void CasteliaRushConfig_Load(CasteliaRushConfig *config, u16 dayPeriod, u16 zoneId, HeapID heapId);
static void CasteliaRushConfig_Free(CasteliaRushConfig *config);
static void CasteliaRush_SpawnPassersby(CasteliaRushConfig *config, CasteliaRush *rush, u16 dayPeriod);
static void CasteliaRush_SpawnPasserby(const CasteliaRush *rush, CasteliaRushConfig *config,
                                       const CasteliaRushLane *lane, CasteliaRushPasserby *passerby, u16 offset);
static void CasteliaRush_FillLanes(CasteliaRushConfig *config, CasteliaRush *rush, u16 dayPeriod);
static u16 CasteliaRushConfig_GetWalkActionCommand(const CasteliaRushConfig *config);
static void Passerby_StartWalker(CasteliaRushPasserby *passerby);
static void Passerby_StartTalker(CasteliaRushPasserby *passerby);
static void Passerby_UpdateWalker(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldPlayer *player);
static void Passerby_UpdateTalker(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldPlayer *player);
static BOOL Passerby_FindActorAhead(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldActor **found,
                                    u16 maxDistance, u16 minDistance);
static BOOL Passerby_IsActorAhead(const CasteliaRushPasserby *passerby, FieldActor *actor, u16 maxDistance,
                                  u16 minDistance);
static BOOL IsPositionAhead(s16 x, s16 z, s16 otherX, s16 otherZ, u16 maxDistance, u16 minDistance, u16 dir);
static void CasteliaRushBalloons_Init(CasteliaRushBalloons *balloons, FieldMessageBG *messageBGSystem,
                                      const CasteliaRushConfig *config, u16 dayPeriod, HeapID heapId);
static void CasteliaRushBalloons_Free(CasteliaRushBalloons *balloons);
static void CasteliaRushBalloons_Clear(CasteliaRushBalloons *balloons);
static void CasteliaRushBalloons_Update(CasteliaRushBalloons *balloons, const CasteliaRushConfig *config, Field *field);
static void CasteliaRushBalloon_Init(CasteliaRushBalloon *balloon, u16 index);
static void CasteliaRushBalloon_Show(CasteliaRushBalloon *balloon, FieldMessageBG *messageBGSystem,
                                     MessageData *messageData, u32 messageBase, u32 msgCount);
static void CasteliaRushBalloon_Update(CasteliaRushBalloon *balloon, FieldMessageBG *messageBGSystem);
static void CasteliaRushBalloon_Reset(CasteliaRushBalloon *balloon);
static void CasteliaRushBalloon_Hide(CasteliaRushBalloon *balloon, FieldMessageBG *messageBGSystem);

static const PasserbyStartFunction sPasserbyStartFuncs[] = { Passerby_StartWalker, Passerby_StartTalker };

static const PasserbyUpdateFunction sPasserbyUpdateFuncs[] = { Passerby_UpdateWalker, Passerby_UpdateTalker };

// The balloons' places on the bottom screen, in tiles
static const u8 sBalloonX[BALLOON_COUNT] = { 1, 22, 2, 20, 4, 21, 3, 19, 1, 19, 2, 22, 3, 20, 4, 21 };
static const u8 sBalloonY[BALLOON_COUNT] = { 6, 2, 17, 14, 17, 10, 14, 2, 10, 17, 10, 6, 2, 6, 14, 6 };

const FieldAsyncProcDef CASTELIA_RUSH_PROC_DEF = {
    0, sizeof(CasteliaRush), CasteliaRush_Init, CasteliaRush_Free, CasteliaRush_Update, NULL,
};

// The passers-by's template, given each one's object code and id before it is used
static ZoneNPC sPasserbyTemplate = { PASSERBY_FIRST_ID, 10 };

static void CasteliaRush_Init(FieldAsyncProc *proc, Field *field, void *data) {
    CasteliaRush *rush = data;
    HeapID heapId;
    int i;
    FieldMessageBG *messageBGSystem = Field_GetMessageBGSystem(field);
    GameData *gameData = GSYS_GetGameData(Field_GetGameSystem(field));
    u16 zoneId;
    u16 dayPeriod;

    rush->player = Field_GetPlayer(field);
    rush->actorSystem = Field_GetActorSystem(field);
    zoneId = Field_GetPlayerStateZoneID(field);
    dayPeriod = GameData_GetDayPeriod(gameData);
    heapId = Field_GetHeapID(field);

    CasteliaRushConfig_Load(&rush->config, dayPeriod, zoneId, heapId);
    for (i = 0; i < PASSERBY_COUNT; i++) {
        Passerby_Init(&rush->passersby[i], rush->actorSystem, zoneId, &rush->config, i);
    }
    CasteliaRush_FillLanes(&rush->config, rush, dayPeriod);
    CasteliaRushBalloons_Init(&rush->balloons, messageBGSystem, &rush->config, dayPeriod, heapId);
    Field_SetCasteliaRush(field, rush);
}

static void CasteliaRush_Free(FieldAsyncProc *proc, Field *field, void *data) {
    CasteliaRush *rush = data;
    int i;

    Field_SetCasteliaRush(field, NULL);
    for (i = 0; i < PASSERBY_COUNT; i++) {
        Passerby_Free(&rush->passersby[i]);
    }
    CasteliaRushConfig_Free(&rush->config);
    CasteliaRushBalloons_Free(&rush->balloons);
    rush->player = NULL;
    rush->actorSystem = NULL;
}

static void CasteliaRush_Update(FieldAsyncProc *proc, Field *field, void *data) {
    CasteliaRush *rush = data;
    int i;

    CasteliaRush_SpawnPassersby(&rush->config, rush, Field_GetDayPeriod(field));
    if (Field_IsEventRunning(field)) {
        for (i = 0; i < PASSERBY_COUNT; i++) {
            Passerby_StopTalker(&rush->passersby[i]);
        }
    }
    for (i = 0; i < PASSERBY_COUNT; i++) {
        Passerby_Update(&rush->passersby[i], rush->actorSystem, rush->player);
    }
    CasteliaRushBalloons_Update(&rush->balloons, &rush->config, field);
}

void CasteliaRush_ClearBalloons(CasteliaRush *rush) {
    CasteliaRushBalloons_Clear(&rush->balloons);
}

static CasteliaRushPasserby *CasteliaRush_FindFreePasserby(CasteliaRush *rush) {
    int i;

    for (i = 0; i < PASSERBY_COUNT; i++) {
        if (!rush->passersby[i].active) {
            return &rush->passersby[i];
        }
    }
    return NULL;
}

// The talker that stands on (x, z), setting *occupied, or the first talker in the direction dir from it
static const CasteliaRushPasserby *CasteliaRush_FindTalkerAhead(const CasteliaRush *rush, u16 x, u16 z, u16 dir,
                                                                BOOL unused, BOOL *occupied) {
    int i;
    s16 dx;
    s16 dz;
    s16 directionX;
    s16 directionZ;

    switch (dir) {
    case DIR_UP:
        directionX = 0;
        directionZ = -1;
        break;
    case DIR_DOWN:
        directionX = 0;
        directionZ = 1;
        break;
    case DIR_RIGHT:
        directionX = 1;
        directionZ = 0;
        break;
    case DIR_LEFT:
        directionX = -1;
        directionZ = 0;
        break;
    }

    *occupied = FALSE;
    for (i = 0; i < PASSERBY_COUNT; i++) {
        if (rush->passersby[i].active && rush->passersby[i].type == PASSERBY_TALKER) {
            s16 actorX = GetGPositionX(rush->passersby[i].actor);
            s16 actorZ = GetGPositionZ(rush->passersby[i].actor);

            dx = actorX - x;
            dz = actorZ - z;
            if (dx != 0) {
                dx = dx / (dx < 0 ? -dx : dx);
            }
            if (dz != 0) {
                dz = dz / (dz < 0 ? -dz : dz);
            }
            if (dx == 0 && dz == 0) {
                *occupied = TRUE;
                return &rush->passersby[i];
            }
            if (dx == directionX && dz == directionZ) {
                return &rush->passersby[i];
            }
        }
    }
    return NULL;
}

static void Passerby_Init(CasteliaRushPasserby *passerby, MMSystem *actorSystem, u16 zoneId,
                          const CasteliaRushConfig *config, u32 index) {
    u32 i = 0;
    u16 objCode;
    u32 rand;

    objCode = config->objCodes[GFL_RandomLC(0) % config->objCodeCount];
    sPasserbyTemplate.modelId = objCode;
    rand = GFL_RandomLC(0);
    passerby->id = index + PASSERBY_FIRST_ID;
    for (i = 0; i < config->scriptCount; i++) {
        if (objCode == config->scripts[i].objCode) {
            passerby->scriptId = config->scripts[i].scripts[rand % NELEMS(config->scripts[i].scripts)];
            break;
        }
    }

    passerby->actor = CreateNewActorByEntityNoWKOBJCODE(actorSystem, &sPasserbyTemplate, zoneId);
    passerby->active = FALSE;
    passerby->state = PASSERBY_STATE_WAIT;
    passerby->type = PASSERBY_WALKER;
    passerby->dir = 0;
    passerby->walkActionCommand = CasteliaRushConfig_GetWalkActionCommand(config);
    SetActorHidden(passerby->actor, TRUE);
    FieldActor_SetMoveBitAttributeEffectOff(passerby->actor, TRUE);

    {
        VecFx32 offset = { 0, 0, 0 };

        offset.x = GFL_RandomLC(FX32_ONE * 8) - FX32_ONE * 4;
        SetActorWPositionOffset(passerby->actor, &offset);
    }
}

static void Passerby_Free(CasteliaRushPasserby *passerby) {
    DeleteActor(passerby->actor);
    passerby->actor = NULL;
}

static void Passerby_Update(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldPlayer *player) {
    if (passerby->active) {
        sPasserbyUpdateFuncs[passerby->type](passerby, actorSystem, player);
    }
}

static void Passerby_Start(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldPlayer *player, u8 type, u16 x,
                           u16 z, u16 dir, u16 steps, const CasteliaRushLane *lane) {
    ZoneNPC npc;

    passerby->active = TRUE;
    SetActorHidden(passerby->actor, FALSE);
    npc = sPasserbyTemplate;
    npc.modelId = FieldActor_GetObjCode(passerby->actor);
    npc.direction = dir;
    npc.uid = passerby->id;
    ZoneNPC_SetGridPosition(&npc, x, z, 0);
    FieldActor_Transplant(passerby->actor, &npc);
    passerby->type = type;
    passerby->dir = dir;
    passerby->state = PASSERBY_STATE_WAIT;
    passerby->steps = steps;
    passerby->dodging = FALSE;
    passerby->dodgeDirection = 0;
    FieldActor_SetMoveBitAttributeEffectOff(passerby->actor, TRUE);
    passerby->lane = lane;
    sPasserbyStartFuncs[type](passerby);
}

// A talker that isn't the one talking to the player walks on while an event runs
static void Passerby_StopTalker(CasteliaRushPasserby *passerby) {
    if (passerby->active == TRUE && passerby->type == PASSERBY_TALKER &&
        FieldActor_GetSCRID(passerby->actor) == SCRID_PASSERBY_NONE) {
        passerby->type = PASSERBY_WALKER;
        Passerby_StartWalker(passerby);
    }
}

static void Passerby_End(CasteliaRushPasserby *passerby) {
    passerby->active = FALSE;
    passerby->type = PASSERBY_WALKER;
    passerby->dir = 0;
    passerby->state = PASSERBY_STATE_WAIT;
    SetActorHidden(passerby->actor, TRUE);
}

// Steps aside from an actor in the way, keeping the direction of the last step aside, and turning back at the lane's
// edges
static void Passerby_StepAside(CasteliaRushPasserby *passerby, FieldActor *obstacle) {
    u16 dir = GetActorFaceDirection(obstacle);
    s16 x = GetGPositionX(passerby->actor);
    s16 z = GetGPositionZ(passerby->actor);

    if (passerby->dodging) {
        dir = passerby->dodgeDirection;
    } else if (dir == passerby->dir || GetInverseDirection(dir) == passerby->dir) {
        if (GFL_RandomLC(2) == 0) {
            dir = dir + 2;
        } else {
            dir = GetInverseDirection((u16)(dir + 2));
        }
    } else {
        dir = GetInverseDirection(dir);
    }

    x += GetDirectionVectorCompX(dir);
    z += GetDirectionVectorCompZ(dir);
    if (dir <= 1) {
        if (z < passerby->lane->zMin || z > passerby->lane->zMax) {
            dir = GetInverseDirection(dir);
        }
    } else {
        if (x < passerby->lane->xMin || x > passerby->lane->xMax) {
            dir = GetInverseDirection(dir);
        }
    }
    FieldActor_SetActionCommand(passerby->actor, passerby->walkActionCommand + dir);
    passerby->dodging = TRUE;
    passerby->dodgeDirection = dir;
}

static void CasteliaRushConfig_Load(CasteliaRushConfig *config, u16 dayPeriod, u16 zoneId, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_CASTELIA_RUSH, HEAPID_TAIL(heapId));
    u32 *zones = GFL_ArcToolReadHeapNew(arc, CASTELIA_RUSH_FILE_ZONES, HEAPID_TAIL(heapId));
    u32 count = GFL_ArcToolGetDataLength(arc, CASTELIA_RUSH_FILE_ZONES) / sizeof(u32);
    u32 file;
    u32 size;
    int i;

    for (file = 0; file < count; file++) {
        if (zoneId == zones[file]) {
            break;
        }
    }
    GFL_ArcToolReadRange(arc, file, 0, 0x32, config);
    GFL_HeapFree(zones);

    size = GFL_ArcToolGetDataLength(arc, CASTELIA_RUSH_FILE_SCRIPTS);
    config->scripts = GFL_ArcToolReadHeapNew(arc, CASTELIA_RUSH_FILE_SCRIPTS, heapId);
    config->scriptCount = size / sizeof(CasteliaRushScripts);
    GFL_ArcToolFree(arc);

    for (i = 0; i < LANE_COUNT; i++) {
        config->laneTimers[i] = 0;
    }
}

static void CasteliaRushConfig_Free(CasteliaRushConfig *config) {
    GFL_HeapFree(config->scripts);
    config->scripts = NULL;
}

static void CasteliaRush_SpawnPassersby(CasteliaRushConfig *config, CasteliaRush *rush, u16 dayPeriod) {
    int i;

    for (i = 0; i < config->laneCount; i++) {
        if (config->laneTimers[i] >= config->intervals[dayPeriod]) {
            CasteliaRushPasserby *passerby = CasteliaRush_FindFreePasserby(rush);

            if (passerby != NULL) {
                CasteliaRush_SpawnPasserby(rush, config, &config->lanes[i], passerby, 0);
                config->laneTimers[i] = 0;
            }
        } else {
            config->laneTimers[i]++;
        }
    }
}

// Starts a passer-by offset steps into a lane, at a random place across it, unless a talker stands there
static void CasteliaRush_SpawnPasserby(const CasteliaRush *rush, CasteliaRushConfig *config,
                                       const CasteliaRushLane *lane, CasteliaRushPasserby *passerby, u16 offset) {
    u16 x;
    u16 z;
    u8 talker = FALSE;
    u32 rand = GFL_RandomLC(0);
    u16 dir = lane->dir;
    BOOL occupied;

    if (dir <= 1) {
        x = lane->xMin + rand % (lane->xMax - lane->xMin + 1);
        if (dir == DIR_UP) {
            z = lane->zMin - offset;
        } else {
            z = lane->zMin + offset;
        }
    } else {
        if (dir == DIR_LEFT) {
            x = lane->xMin - offset;
        } else {
            x = lane->xMin + offset;
        }
        z = lane->zMin + rand % (lane->zMax - lane->zMin + 1);
    }

    if (CasteliaRush_FindTalkerAhead(rush, x, z, dir, TRUE, &occupied) == NULL && rand % 10 == 0) {
        talker = TRUE;
    }
    if (!occupied) {
        Passerby_Start(passerby, rush->actorSystem, rush->player, talker, x, z, lane->dir, lane->steps - offset, lane);
    }
}

// Fills the lanes with passers-by as if they had been walking for a while
static void CasteliaRush_FillLanes(CasteliaRushConfig *config, CasteliaRush *rush, u16 dayPeriod) {
    int i;
    int j;
    int frames;
    int count;
    CasteliaRushPasserby *passerby;

    for (i = 0; i < config->laneCount; i++) {
        count = config->lanes[i].steps * 6 / config->intervals[dayPeriod];
        frames = 0;
        for (j = 0; j < count; j++) {
            passerby = CasteliaRush_FindFreePasserby(rush);
            if (passerby != NULL) {
                CasteliaRush_SpawnPasserby(rush, config, &config->lanes[i], passerby, frames / 6);
                frames += config->intervals[dayPeriod];
            }
        }
    }
}

// The walk acmd of the crowd's step, the walk that takes the step's frames a tile: the frame count of a walk is in
// its acmd's name, and ACTION_COMMAND_WALK_UPHILL_4F is the one that takes 6
static u16 CasteliaRushConfig_GetWalkActionCommand(const CasteliaRushConfig *config) {
    if (config->stepFrames == 2) {
        return ACTION_COMMAND_WALK_2F;
    }
    if (config->stepFrames == 4) {
        return ACTION_COMMAND_WALK_4F;
    }
    if (config->stepFrames == 6) {
        return ACTION_COMMAND_WALK_UPHILL_4F;
    }
    if (config->stepFrames == 8) {
        return ACTION_COMMAND_WALK_8F;
    }
    if (config->stepFrames == 16) {
        return ACTION_COMMAND_WALK_16F;
    }
    return ACTION_COMMAND_WALK_8F;
}

static void Passerby_StartWalker(CasteliaRushPasserby *passerby) {
    FieldActor_SetHeightCalculationDisabled(passerby->actor, TRUE);
    FieldActor_SetMapAttributeDisabled(passerby->actor, TRUE);
    SetActorCollisionEnabled(passerby->actor, FALSE);
    SetActorSCRID(passerby->actor, SCRID_PASSERBY_NONE);
}

static void Passerby_StartTalker(CasteliaRushPasserby *passerby) {
    FieldActor_SetHeightCalculationDisabled(passerby->actor, TRUE);
    FieldActor_SetMapAttributeDisabled(passerby->actor, TRUE);
    SetActorCollisionEnabled(passerby->actor, TRUE);
    SetActorSCRID(passerby->actor, SCRID_PASSERBY_NONE);
}

static void Passerby_UpdateWalker(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldPlayer *player) {
    FieldActor *obstacle;

    switch (passerby->state) {
    case PASSERBY_STATE_WAIT:
        if (!FieldActor_CheckActionCommandEnd(passerby->actor)) {
            break;
        }
        passerby->state++;
    case PASSERBY_STATE_STEP:
        if (passerby->steps == 0) {
            passerby->state = PASSERBY_STATE_END;
            return;
        }
        if (Passerby_FindActorAhead(passerby, actorSystem, &obstacle, 2, 0)) {
            Passerby_StepAside(passerby, obstacle);
        } else {
            FieldActor_SetActionCommand(passerby->actor, passerby->walkActionCommand + passerby->dir);
            passerby->steps--;
        }
        passerby->state = PASSERBY_STATE_WAIT;
        break;
    case PASSERBY_STATE_END:
        Passerby_End(passerby);
        break;
    }
}

static void Passerby_UpdateTalker(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldPlayer *player) {
    FieldActor *obstacle;

    switch (passerby->state) {
    case PASSERBY_STATE_WAIT:
        if (!FieldActor_CheckActionCommandEnd(passerby->actor)) {
            break;
        }
        passerby->state++;
    case PASSERBY_STATE_STEP:
        if (passerby->steps == 0) {
            passerby->state = PASSERBY_STATE_END;
            return;
        }
        if (Passerby_IsActorAhead(passerby, FieldPlayer_GetActor(player), 1, 1)) {
            SetActorSCRID(passerby->actor, passerby->scriptId);
            return;
        }
        if (Passerby_FindActorAhead(passerby, actorSystem, &obstacle, 1, 0)) {
            Passerby_StepAside(passerby, obstacle);
            SetActorSCRID(passerby->actor, SCRID_PASSERBY_NONE);
            Passerby_StopTalker(passerby);
        } else {
            FieldActor_SetActionCommand(passerby->actor, passerby->walkActionCommand + passerby->dir);
            passerby->steps--;
            SetActorSCRID(passerby->actor, SCRID_PASSERBY_NONE);
        }
        passerby->state = PASSERBY_STATE_WAIT;
        break;
    case PASSERBY_STATE_END:
        Passerby_End(passerby);
        break;
    }
}

// The first other visible actor ahead of the passer-by
static BOOL Passerby_FindActorAhead(CasteliaRushPasserby *passerby, MMSystem *actorSystem, FieldActor **found,
                                    u16 maxDistance, u16 minDistance) {
    u32 index = 0;
    FieldActor *actor;

    while (NextActor(actorSystem, &actor, &index) == TRUE) {
        if (passerby->actor != actor && !CheckActorFlag(actor, 0x80) && !IsActorHidden(actor) &&
            Passerby_IsActorAhead(passerby, actor, maxDistance, minDistance)) {
            *found = actor;
            return TRUE;
        }
    }
    return FALSE;
}

// Whether the actor or its starting place is ahead of the passer-by, between minDistance and maxDistance tiles
static BOOL Passerby_IsActorAhead(const CasteliaRushPasserby *passerby, FieldActor *actor, u16 maxDistance,
                                  u16 minDistance) {
    s16 actorX = GetGPositionX(actor);
    s16 actorZ = GetGPositionZ(actor);
    s16 x = GetGPositionX(passerby->actor);
    s16 z = GetGPositionZ(passerby->actor);

    if (IsPositionAhead(x, z, actorX, actorZ, maxDistance, minDistance, passerby->dir)) {
        return TRUE;
    }
    return IsPositionAhead(x, z, FieldActor_GetInitGPositionX(actor), FieldActor_GetInitGPositionZ(actor), maxDistance,
                           minDistance, passerby->dir);
}

static BOOL IsPositionAhead(s16 x, s16 z, s16 otherX, s16 otherZ, u16 maxDistance, u16 minDistance, u16 dir) {
    int ahead;
    int side;

    switch (dir) {
    case DIR_UP:
        ahead = z - otherZ;
        side = x - otherX;
        break;
    case DIR_DOWN:
        ahead = otherZ - z;
        side = x - otherX;
        break;
    case DIR_LEFT:
        ahead = x - otherX;
        side = z - otherZ;
        break;
    case DIR_RIGHT:
        ahead = otherX - x;
        side = z - otherZ;
        break;
    }

    if (ahead <= maxDistance && ahead >= minDistance && side == 0) {
        return TRUE;
    }
    return FALSE;
}

static void CasteliaRushBalloons_Init(CasteliaRushBalloons *balloons, FieldMessageBG *messageBGSystem,
                                      const CasteliaRushConfig *config, u16 dayPeriod, HeapID heapId) {
    int i = 0;
    u32 rand = GFL_RandomLC(0);

    balloons->timer = 0;
    balloons->interval = rand % config->intervals[dayPeriod] + BALLOON_FRAMES;
    balloons->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_CITY_CHATTER, heapId);
    balloons->messageBGSystem = messageBGSystem;
    balloons->next = rand % BALLOON_COUNT;
    for (i = 0; i < BALLOON_COUNT; i++) {
        CasteliaRushBalloon_Init(&balloons->balloons[i], i);
    }
}

static void CasteliaRushBalloons_Free(CasteliaRushBalloons *balloons) {
    int i;

    for (i = 0; i < BALLOON_COUNT; i++) {
        CasteliaRushBalloon_Hide(&balloons->balloons[i], balloons->messageBGSystem);
    }
    balloons->messageBGSystem = NULL;
    GFL_MessageDataFree(balloons->messageData);
    balloons->messageData = NULL;
}

static void CasteliaRushBalloons_Clear(CasteliaRushBalloons *balloons) {
    int i;

    for (i = 0; i < BALLOON_COUNT; i++) {
        CasteliaRushBalloon_Hide(&balloons->balloons[i], balloons->messageBGSystem);
    }
}

static void CasteliaRushBalloons_Update(CasteliaRushBalloons *balloons, const CasteliaRushConfig *config,
                                        Field *field) {
    int i = 0;
    u32 rand = GFL_RandomLC(0);
    u16 dayPeriod = Field_GetDayPeriod(field);

    if (!Field_IsEventRunning(field)) {
        balloons->timer++;
        if (balloons->timer >= balloons->interval) {
            CasteliaRushBalloon_Show(&balloons->balloons[balloons->next], balloons->messageBGSystem,
                                     balloons->messageData, config->messageBase, config->msgCount);
            balloons->timer = 0;
            balloons->next = (balloons->next + 1) % BALLOON_COUNT;
            balloons->interval = rand % config->intervals[dayPeriod] + BALLOON_FRAMES;
        }
        for (i = 0; i < BALLOON_COUNT; i++) {
            CasteliaRushBalloon_Update(&balloons->balloons[i], balloons->messageBGSystem);
        }
    } else {
        for (i = 0; i < BALLOON_COUNT; i++) {
            CasteliaRushBalloon_Hide(&balloons->balloons[i], balloons->messageBGSystem);
        }
    }
}

static void CasteliaRushBalloon_Init(CasteliaRushBalloon *balloon, u16 index) {
    balloon->active = FALSE;
    balloon->x = sBalloonX[index];
    balloon->y = sBalloonY[index];
    balloon->index = index;
    balloon->timer = 0;
}

static void CasteliaRushBalloon_Show(CasteliaRushBalloon *balloon, FieldMessageBG *messageBGSystem,
                                     MessageData *messageData, u32 messageBase, u32 msgCount) {
    u32 rand = GFL_RandomLC(0);

    balloon->active = TRUE;
    balloon->timer = 0;
    MessageBGPrinter_AddSubMessageWindowMessage(messageBGSystem, messageData, messageBase + rand % msgCount,
                                                balloon->index, balloon->x, balloon->y, 8, 2);
}

static void CasteliaRushBalloon_Update(CasteliaRushBalloon *balloon, FieldMessageBG *messageBGSystem) {
    if (balloon->active) {
        balloon->timer++;
        if (balloon->timer >= BALLOON_FRAMES) {
            MessageBGPrinter_DeleteSubMessageWindow(messageBGSystem, balloon->index);
            CasteliaRushBalloon_Reset(balloon);
        }
    }
}

static void CasteliaRushBalloon_Reset(CasteliaRushBalloon *balloon) {
    balloon->timer = 0;
    balloon->active = FALSE;
}

static void CasteliaRushBalloon_Hide(CasteliaRushBalloon *balloon, FieldMessageBG *messageBGSystem) {
    if (balloon->active) {
        MessageBGPrinter_DeleteSubMessageWindow(messageBGSystem, balloon->index);
        CasteliaRushBalloon_Reset(balloon);
    }
}
