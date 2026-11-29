// The ROM names this file comm_player.c.
#include "types.h"
#include "communication/communication_comm_player.h"
#include "field/actor/actor.h"
#include "field/comm/comm_actor.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "field/player/player.h"
#include "field/player/player_state.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/zone/zone_field_status.h"

// Game Freak's name for GSYS_CheckField, which the asserts keep
#define GAMESYSTEM_CheckFieldMapWork GSYS_CheckField

static void CommPlayer_Delete(CommPlayerSystem *cps, int index);
static void CommPlayer_CreateActorSystemIfReady(GameSystem *gsys, CommPlayerSystem *cps);

CommPlayerSystem *CommPlayer_Init(u8 count, GameSystem *gsys, HeapID heapId, u8 allowRun) {
    CommPlayerSystem *cps = GFL_HeapAllocate(heapId, sizeof(CommPlayerSystem), TRUE, "comm_player.c", 97);

    cps->count = count;
    cps->gsys = gsys;
    cps->heapId = heapId;
    cps->allowRun = allowRun;
    return cps;
}

void CommPlayer_Exit(GameSystem *gsys, CommPlayerSystem *cps) {
    int i;

    if (cps->actor_control != NULL) {
        for (i = 0; i < COMM_PLAYER_MAX; i++) {
            CommPlayer_Delete(cps, i);
        }
        if (GSYS_CheckField(gsys) == TRUE) {
            FieldCommActorSystem_Free(cps->actor_control);
        } else {
            GFL_ASSERT(0);
        }
    }
    GFL_HeapFree(cps);
}

void CommPlayer_Update(GameSystem *gsys, CommPlayerSystem *cps) {
    int i;

    CommPlayer_CreateActorSystemIfReady(gsys, cps);
    if (GSYS_CheckField(cps->gsys) == TRUE) {
        for (i = 0; i < COMM_PLAYER_MAX; i++) {
            if (cps->players[i].active == TRUE && cps->players[i].actor != NULL &&
                FieldEffectEmotionBubble_IsFinished(cps->players[i].actor) == TRUE) {
                cps->players[i].actor = NULL;
            }
        }
    }
}

void CommPlayer_Add(CommPlayerSystem *cps, int index, u16 modelId, const CommPlayerStatus *status) {
    if (cps->actor_control == NULL || cps->players[index].active == TRUE) {
        return;
    }
    cps->players[index].pos = status->pos;
    cps->players[index].dir = status->dir;
    cps->players[index].busy = status->busy;
    cps->players[index].modelId = modelId;
    cps->players[index].hidden = FALSE;
    cps->players[index].active = TRUE;
    cps->players[index].actor = NULL;
    FieldCommActorSystem_CreateActor(cps->actor_control, index, modelId, &cps->players[index].dir,
                                     &cps->players[index].pos, &cps->players[index].busy);
}

static void CommPlayer_Delete(CommPlayerSystem *cps, int index) {
    if (cps->players[index].active && cps->actor_control != NULL) {
        cps->players[index].actor = NULL;
        FieldCommActorSystem_DeleteActor(cps->actor_control, index);
        cps->players[index].active = FALSE;
    }
}

void CommPlayer_HideActors(CommPlayerSystem *cps) {
    int i;

    GFL_ASSERT(GAMESYSTEM_CheckFieldMapWork(cps->gsys) == TRUE);
    if (cps->actor_control != NULL) {
        for (i = 0; i < COMM_PLAYER_MAX; i++) {
            if (cps->players[i].active == TRUE) {
                CommPlayer_Delete(cps, i);
                cps->players[i].hidden = TRUE;
            }
        }
        FieldCommActorSystem_Free(cps->actor_control);
        cps->actor_control = NULL;
    }
}

void CommPlayer_RestoreActors(CommPlayerSystem *cps) {
    CommPlayerStatus status;
    int i;

    GFL_ASSERT(GAMESYSTEM_CheckFieldMapWork(cps->gsys) == TRUE);
    // GFL_ASSERT written out: the game prints the names this code had before, for actor_control (act_ctrl)
    if (!(cps->actor_control == NULL)) {
        GFL_DebugAssertFail("", 0, "cps->act_ctrl == NULL");
    }
    cps->actor_control = FieldCommActorSystem_Create(cps->count, Field_GetActorSystem(GSYS_GetField(cps->gsys)),
                                                     cps->heapId, cps->allowRun);
    MI_CpuFill8(&status, 0, sizeof(CommPlayerStatus));
    for (i = 0; i < COMM_PLAYER_MAX; i++) {
        if (cps->players[i].hidden == TRUE) {
            status.pos = cps->players[i].pos;
            status.dir = cps->players[i].dir;
            status.busy = FALSE;
            status.exState = cps->players[i].exState;
            CommPlayer_Add(cps, i, cps->players[i].modelId, &status);
        }
    }
}

BOOL CommPlayer_IsActive(CommPlayerSystem *cps, int index) {
    GFL_ASSERT(cps != NULL && index < COMM_PLAYER_MAX);
    return cps->players[index].active;
}

void CommPlayer_SetStatus(CommPlayerSystem *cps, int index, const CommPlayerStatus *status) {
    cps->players[index].pos = status->pos;
    cps->players[index].dir = status->dir;
    cps->players[index].busy = status->busy;
}

BOOL CommPlayer_GetMyStatus(CommPlayerSystem *cps, CommPlayerStatus *status) {
    GameData *gameData = GSYS_GetGameData(cps->gsys);
    CommPlayerSent *last = &cps->last;
    BOOL busy = FALSE;
    PlayerState *state;
    u32 exState;
    u32 dir;
    VecFx32 pos;
    FieldPlayer *player;
    FieldActor *actor;

    if (cps->updateStopped == TRUE) {
        return FALSE;
    }
    state = GameData_GetPlayerState(gameData);
    exState = FieldPlayerState_GetExState(state);
    if (FieldStatus_GetBusyFlag(GameData_GetFieldStatus(gameData)) == FIELD_STATUS_BUSY_LOADING) {
        dir = last->dir;
        pos = last->pos;
        busy = TRUE;
        exState = last->exState;
    } else if (GSYS_CheckField(cps->gsys) == TRUE && Field_CheckMapLoadFinished(GSYS_GetField(cps->gsys)) == TRUE) {
        player = Field_GetPlayer(GSYS_GetField(cps->gsys));
        actor = FieldPlayer_GetActor(player);
        if (FieldPlayer_DeriveExState(player) == 4) {
            FieldPlayer_GetWPosition(player, &pos);
        } else {
            CopyActorPositionAllAdd(actor, &pos);
        }
        dir = FieldPlayer_GetFaceDirection(player);
    } else {
        pos = *PlayerState_GetWPosition(state);
        dir = PlayerState_CalculationDirection(state);
    }
    status->dir = dir;
    status->pos = pos;
    status->busy = busy;
    status->exState = exState;
    if (dir != last->dir || exState != last->exState || busy != last->busy ||
        GFL_STD_MemCmp(&pos, &last->pos, sizeof(VecFx32)) != 0) {
        last->dir = dir;
        last->pos = pos;
        last->exState = (u8)exState;
        last->busy = (u8)busy;
        return TRUE;
    }
    return FALSE;
}

BOOL CommPlayer_FindActor(CommPlayerSystem *cps, s16 x, s16 y, s16 z, u32 *netId, u32 *index) {
    if (cps->actor_control == NULL) {
        return FALSE;
    }
    return FieldCommActorSystem_FindActor(cps->actor_control, x, y, z, netId, index);
}

static void CommPlayer_CreateActorSystemIfReady(GameSystem *gsys, CommPlayerSystem *cps) {
    Field *field;

    if (cps->actor_control == NULL) {
        field = GSYS_GetField(gsys);
        if (field != NULL && Field_CheckMapLoadFinished(field)) {
            cps->actor_control =
                FieldCommActorSystem_Create(cps->count, Field_GetActorSystem(field), cps->heapId, cps->allowRun);
        }
    }
}
