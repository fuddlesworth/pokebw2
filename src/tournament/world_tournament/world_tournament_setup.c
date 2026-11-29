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

static void WbtSetup_SetEntrant(HeapID heapId, GameData *gameData, WbtSetupEntrant *dest, const WbtEntrant *entrant);
static void WbtSetup_SetMatches(WbtSystem *sys, WbtSetup *setup);
static u8 WbtSetup_GetBillboardFace(u32 index);
static void WbtSetup_LoadActorConfig(ArcTool *handle, u16 objCode, u8 *face, s16 *resIndex);

WbtSetup *WbtSetup_Create(HeapID heapId, GameSystem *gsys) {
    WbtSetup *setup = GFL_HeapAllocate(heapId, sizeof(WbtSetup), TRUE, "wbt_setup.c", 57);
    int i;

    setup->gsys = gsys;
    setup->mode = 0;
    setup->tournamentName = GFL_StrBufCreate(40, heapId);
    setup->styleName = GFL_StrBufCreate(40, heapId);
    for (i = 0; i < 8; i++) {
        WbtSetupEntrant *entrant = &setup->entrants[i];

        entrant->name = GFL_StrBufCreate(16, heapId);
        entrant->resIndex = 36;
        entrant->face = 2;
        entrant->gender = 0;
        entrant->rank = 1;
        entrant->type = 0;
    }
    setup->useTransition = FALSE;
    return setup;
}

void WbtSetup_Free(WbtSetup *setup) {
    int i;

    for (i = 0; i < 8; i++) {
        GFL_StrBufFree(setup->entrants[i].name);
    }
    GFL_StrBufFree(setup->tournamentName);
    GFL_StrBufFree(setup->styleName);
    GFL_HeapFree(setup);
}

void WbtSetup_Load(GameSystem *gsys, WbtSystem *sys, WbtSetup *setup) {
    GameData *gameData = GSYS_GetGameData(gsys);
    MATHRandContext32 rand;
    int i;
    u32 round;

    for (i = 0; i < 8; i++) {
        WbtSetup_SetEntrant(HEAPID_FIELDMAP, gameData, &setup->entrants[i], WbtSystem_GetEntrant(sys, i));
    }
    MATH_InitRand32(&rand, WbtSystem_GetSeed(sys));
    WbtSystem_PlayFirstRounds(sys, &rand);
    WbtSetup_SetMatches(sys, setup);
    switch (WbtSystem_GetRound(sys)) {
    default:
    case WBT_ROUND_PREVIEW:
        round = 0;
        break;
    case WBT_ROUND_FIRST:
        round = 1;
        break;
    case WBT_ROUND_SEMIFINAL:
        round = 2;
        break;
    }
    setup->mode = round;
    WbtSystem_LoadTournamentName(sys, WbtSystem_GetTournament(sys), setup->tournamentName);
    WbtStyle_LoadName(WbtSystem_GetStyle(sys), setup->styleName);
}

static void WbtSetup_SetEntrant(HeapID heapId, GameData *gameData, WbtSetupEntrant *dest, const WbtEntrant *entrant) {
    ArcTool *handle;
    u16 objCode;

    dest->isPlayer = entrant->kind == WBT_ENTRANT_KIND_PLAYER ? TRUE : FALSE;
    dest->rank = entrant->rank;
    dest->type = entrant->type;
    dest->gender = entrant->gender;
    WbtEntrant_GetName(entrant, dest->name);
    objCode = entrant->objCode;
    handle = GFL_ArcSysCreateFileHandle(ARCID_MMODEL_TBL, heapId);
    WbtSetup_LoadActorConfig(handle, objCode, &dest->face, &dest->resIndex);
    GFL_ArcToolFree(handle);
}

static void WbtSetup_SetMatches(WbtSystem *sys, WbtSetup *setup) {
    WbtMatch *match;
    WbtSetupMatch *dest;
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

static u8 WbtSetup_GetBillboardFace(u32 index) {
    return FIELD_BILLBOARD_ANIM_SETS[index].animations[1]->face;
}

static void WbtSetup_LoadActorConfig(ArcTool *handle, u16 objCode, u8 *face, s16 *resIndex) {
    FieldActorConfig record;
    u32 offset = GetIndexOfObjID(objCode) * sizeof(FieldActorConfig) + 4;

    GFL_ArcToolReadRange(handle, 0, offset, sizeof(record), &record);
    *face = WbtSetup_GetBillboardFace(record.spriteControllerType);
    *resIndex = record.rscIndices.resource1;
}

WbtOv326Param *WbtSetup_CreateWinRecordParam(HeapID heapId, GameSystem *gsys, u16 *var) {
    GameData *gameData = GSYS_GetGameData(gsys);
    WbtOv326Param *param = GFL_HeapAllocate(heapId, sizeof(WbtOv326Param), TRUE, "wbt_setup.c", 318);
    int i;

    param->unk0 = 0;
    param->save = GameData_GetWbtSave(gameData);
    param->playerInfo = GetGameDataPlayerInfo(gameData);
    for (i = 0; i < WBT_TOURNAMENT_COUNT; i++) {
        param->open[i] = WbtTournament_IsOpen(gameData, WbtTournament_FromRecord(i));
    }
    param->closedWithXVar = var;
    return param;
}

void WbtSetup_FreeWinRecordParam(WbtOv326Param *param) {
    GFL_HeapFree(param);
}

WbtOv326Param2 *WbtSetup_CreateDownloadParam(HeapID heapId, GameSystem *gsys, u32 mode, u16 *yesVar, u16 *slotVar) {
    GameData *gameData = GSYS_GetGameData(gsys);
    WbtOv326Param2 *param = GFL_HeapAllocate(heapId, sizeof(WbtOv326Param2), TRUE, "wbt_setup.c", 390);

    param->gsys = gsys;
    param->mode = mode;
    param->yesVar = yesVar;
    param->slotVar = slotVar;
    return param;
}

void WbtSetup_FreeDownloadParam(WbtOv326Param2 *param) {
    GFL_HeapFree(param);
}
