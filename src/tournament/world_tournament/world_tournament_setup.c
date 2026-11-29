// The ROM names this file wbt_setup.c.
#include "types.h"
#include "constants/arc.h"
#include "field/actor/actor.h"
#include "field/actor/actor_draw_data.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/math.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_world_tournament.h"
#include "tournament/world_tournament/world_tournament.h"

static const u16 sMatchScoreMessages[] = { 8, 13, 18, 23, 28 };

static void WorldTournamentSetup_SetEntrant(HeapID heapId, GameData *gameData, WorldTournamentSetupEntrant *dest,
                                            const WorldTournamentEntrant *entrant);
static void WorldTournamentSetup_SetMatches(WorldTournamentSystem *sys, WorldTournamentSetup *setup);
static u8 WorldTournamentSetup_GetBillboardFace(u32 index);
static void WorldTournamentSetup_LoadActorConfig(ArcTool *handle, u16 objCode, u8 *face, s16 *resourceIndex);

WorldTournamentSetup *WorldTournamentSetup_Create(HeapID heapId, GameSystem *gsys) {
    WorldTournamentSetup *setup = GFL_HeapAllocate(heapId, sizeof(WorldTournamentSetup), TRUE, "wbt_setup.c", 57);
    int i;

    setup->gsys = gsys;
    setup->mode = 0;
    setup->tournamentName = GFL_StringBufCreate(40, heapId);
    setup->styleName = GFL_StringBufCreate(40, heapId);
    for (i = 0; i < 8; i++) {
        WorldTournamentSetupEntrant *entrant = &setup->entrants[i];

        entrant->name = GFL_StringBufCreate(16, heapId);
        entrant->resourceIndex = 36;
        entrant->face = 2;
        entrant->gender = 0;
        entrant->rank = 1;
        entrant->type = 0;
    }
    setup->useTransition = FALSE;
    return setup;
}

void WorldTournamentSetup_Free(WorldTournamentSetup *setup) {
    int i;

    for (i = 0; i < 8; i++) {
        GFL_StringBufFree(setup->entrants[i].name);
    }
    GFL_StringBufFree(setup->tournamentName);
    GFL_StringBufFree(setup->styleName);
    GFL_HeapFree(setup);
}

void WorldTournamentSetup_Load(GameSystem *gsys, WorldTournamentSystem *sys, WorldTournamentSetup *setup) {
    GameData *gameData = GSYS_GetGameData(gsys);
    MATHRandContext32 rand;
    int i;
    u32 round;

    for (i = 0; i < 8; i++) {
        WorldTournamentSetup_SetEntrant(HEAPID_FIELD_MAP, gameData, &setup->entrants[i],
                                        WorldTournamentSystem_GetEntrant(sys, i));
    }
    MATH_InitRand32(&rand, WorldTournamentSystem_GetSeed(sys));
    WorldTournamentSystem_PlayFirstRounds(sys, &rand);
    WorldTournamentSetup_SetMatches(sys, setup);
    switch (WorldTournamentSystem_GetRound(sys)) {
    default:
    case WORLD_TOURNAMENT_ROUND_PREVIEW:
        round = 0;
        break;
    case WORLD_TOURNAMENT_ROUND_FIRST:
        round = 1;
        break;
    case WORLD_TOURNAMENT_ROUND_SEMIFINAL:
        round = 2;
        break;
    }
    setup->mode = round;
    WorldTournamentSystem_LoadTournamentName(sys, WorldTournamentSystem_GetTournament(sys), setup->tournamentName);
    WorldTournamentStyle_LoadName(WorldTournamentSystem_GetStyle(sys), setup->styleName);
}

static void WorldTournamentSetup_SetEntrant(HeapID heapId, GameData *gameData, WorldTournamentSetupEntrant *dest,
                                            const WorldTournamentEntrant *entrant) {
    ArcTool *handle;
    u16 objCode;

    dest->isPlayer = entrant->kind == WORLD_TOURNAMENT_ENTRANT_KIND_PLAYER ? TRUE : FALSE;
    dest->rank = entrant->rank;
    dest->type = entrant->type;
    dest->gender = entrant->gender;
    WorldTournamentEntrant_GetName(entrant, dest->name);
    objCode = entrant->objCode;
    handle = GFL_ArcSystemCreateFileHandle(ARCID_MMODEL_TBL, heapId);
    WorldTournamentSetup_LoadActorConfig(handle, objCode, &dest->face, &dest->resourceIndex);
    GFL_ArcToolFree(handle);
}

static void WorldTournamentSetup_SetMatches(WorldTournamentSystem *sys, WorldTournamentSetup *setup) {
    WorldTournamentMatch *match;
    WorldTournamentSetupMatch *dest;
    int i;

    for (i = 0; i < 4; i++) {
        dest = &setup->firstRound[i];
        match = &sys->matches[i];
        dest->firstWon = match->firstWon;
        dest->message = sMatchScoreMessages[match->score];
    }
    for (i = 0; i < 2; i++) {
        dest = &setup->secondRound[i];
        match = &sys->matches[i + 4];
        dest->firstWon = match->firstWon;
        dest->message = sMatchScoreMessages[match->score];
    }
}

static u8 WorldTournamentSetup_GetBillboardFace(u32 index) {
    return FIELD_BILLBOARD_ANIM_SETS[index].animations[1]->face;
}

static void WorldTournamentSetup_LoadActorConfig(ArcTool *handle, u16 objCode, u8 *face, s16 *resourceIndex) {
    FieldActorConfig record;
    u32 offset = GetIndexOfObjID(objCode) * sizeof(FieldActorConfig) + 4;

    GFL_ArcToolReadRange(handle, 0, offset, sizeof(record), &record);
    *face = WorldTournamentSetup_GetBillboardFace(record.spriteControllerType);
    *resourceIndex = record.rscIndices.resource1;
}

WorldTournamentOv326Param *WorldTournamentSetup_CreateWinRecordParam(HeapID heapId, GameSystem *gsys, u16 *var) {
    GameData *gameData = GSYS_GetGameData(gsys);
    WorldTournamentOv326Param *param =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentOv326Param), TRUE, "wbt_setup.c", 318);
    int i;

    param->unk0 = 0;
    param->save = GameData_GetWorldTournamentSave(gameData);
    param->playerInfo = GetGameDataPlayerInfo(gameData);
    for (i = 0; i < WORLD_TOURNAMENT_TOURNAMENT_COUNT; i++) {
        param->open[i] = WorldTournamentTournament_IsOpen(gameData, WorldTournamentTournament_FromRecord(i));
    }
    param->closedWithXVar = var;
    return param;
}

void WorldTournamentSetup_FreeWinRecordParam(WorldTournamentOv326Param *param) {
    GFL_HeapFree(param);
}

WorldTournamentOv326Param2 *WorldTournamentSetup_CreateDownloadParam(HeapID heapId, GameSystem *gsys, u32 mode,
                                                                     u16 *yesVar, u16 *slotVar) {
    GameData *gameData = GSYS_GetGameData(gsys);
    WorldTournamentOv326Param2 *param =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentOv326Param2), TRUE, "wbt_setup.c", 390);

    param->gsys = gsys;
    param->mode = mode;
    param->yesVar = yesVar;
    param->slotVar = slotVar;
    return param;
}

void WorldTournamentSetup_FreeDownloadParam(WorldTournamentOv326Param2 *param) {
    GFL_HeapFree(param);
}
