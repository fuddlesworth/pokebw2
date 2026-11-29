// The ROM names this file union_main.c.
// The Union Room's field side (the file's name is from its allocations' strings): it boots the communication and runs
// each frame from the field. The net commands are union_receive.c's and the commands that run as field events are
// union_subproc.c's: the ROM lays out each of the three with an assert file name ("") of its own, which MWCC shares
// across one file
#include "communication/union/main.h"
#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "communication/pokemon_trade/pokemon_trade.h"
#include "communication/union/app.h"
#include "communication/union/colosseum.h"
#include "communication/union/comm.h"
#include "communication/union/message.h"
#include "communication/union/oneself.h"
#include "constants/zones.h"
#include "demo/evolution/demo.h"
#include "field/event/colosseum_battle.h"
#include "field/event/map_change.h"
#include "field/field.h"
#include "field/map/controller.h"
#include "field/map/zone.h"
#include "gfl/heap/heap.h"
#include "gfl/net/command.h"
#include "gfl/net/gfl_net.h"
#include "gfl/net/handle.h"
#include "gfl/net_sync.h"
#include "gfl/overlay.h"
#include "gfl/sound.h"
#include "gfl/std.h"
#include "nitro/fx.h"
#include "pml/pokemon_party.h"
#include "save/join_avenue.h"
#include "save/player_info.h"
#include "save/wifi_list.h"
#include "system/field_event.h"
#include "system/game_data.h"
#include "system/game_event.h"
#include "system/game_system.h"
#include "system/net/game_comm.h"
#include "system/save_data/pokedex.h"
#include "system/save_data/save_control.h"
#include "system/sound/field_sound.h"

void UnionMain_Boot(GameSystem *gsys) {
    GameCommSys *game_comm = GSYS_GetGameCommSystem(gsys);
    GameData *gameData = GSYS_GetGameData(gsys);
    UnionBootParam *param;

    GFL_ASSERT(GameCommSys_BootCheck(game_comm) == GAME_COMM_NO_NULL);
    param = GFL_HeapAllocate(5, sizeof(UnionBootParam), TRUE, "union_main.c", 55);
    param->playerInfo = GetGameDataPlayerInfo(gameData);
    param->comm = game_comm;
    param->gameData = gameData;
    param->gsys = gsys;
    GameCommSys_Boot(game_comm, GAME_COMM_NO_UNION, param);
}

void UnionMain_Update(GameCommSys *comm, Field *field) {
    UnionSystem *unisys;
    u8 activity;

    if (GameCommSys_BootCheck(comm) == GAME_COMM_NO_UNION) {
        unisys = GameCommSys_GetWork(comm);
        GFL_ASSERT(unisys != NULL);
        if (GSYS_IsNetErrorPending(Field_GetGameSystem(field)) == TRUE) {
            return;
        }
        if (GSYS_CheckNowEvent(unisys->param->gsys) == TRUE) {
            return;
        }
        if (UnionMain_IsFieldReady(unisys) == TRUE) {
            activity = unisys->situ.activity;
            if (activity >= UNION_ACTIVITY_SINGLE && activity <= UNION_ACTIVITY_MULTI_FLAT_NO_LAUNCHER) {
                if (UnionCommand_IsActive(unisys)) {
                    return;
                }
                UnionOneself_RunStep(unisys, field);
                return;
            }
            switch (activity) {
            case 0:
            case UNION_ACTIVITY_TALKING:
                if (UnionCommand_IsActive(unisys)) {
                    return;
                }
                UnionOneself_CheckEntries(unisys);
                UnionOneself_RunStep(unisys, field);
                UnionOneself_UpdateActors(unisys, unisys->param->gameData, field);
                break;
            }
        }
    }
}

BOOL UnionMain_IsFieldReady(UnionSystem *unisys) {
    if (unisys->fieldActive == TRUE && GSYS_CheckField(unisys->param->gsys) == TRUE &&
        Field_CheckMapLoadFinished(GSYS_GetField(unisys->param->gsys)) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

void UnionMain_OnFieldIn(void *param, void *work, Field *field) {
    UnionSystem *unisys = work;
    UnionColosseum *colosseum = unisys->colosseum_sys;

    unisys->fieldActive = TRUE;
    if (unisys->updateDisabled == TRUE) {
        FieldmapCtrlGrid_SetUpdateDisable(field, TRUE);
    }
    if (GetZoneIsUnionRoom(Field_GetPlayerStateZoneID(field)) == TRUE) {
        UnionOneself_UpdateMarks(unisys, GSYS_GetGameData(unisys->param->gsys), field);
    }
    if (colosseum != NULL && colosseum->started == TRUE) {
        CommPlayer_RestoreActors(colosseum->commPlayer);
    }
}

void UnionMain_OnFieldOut(void *param, void *work, Field *field) {
    UnionSystem *unisys = work;
    UnionColosseum *colosseum = unisys->colosseum_sys;

    if (colosseum != NULL) {
        if (colosseum->exiting == 1) {
            Colosseum_Free(colosseum, unisys->param->gsys);
            unisys->colosseum_sys = NULL;
        } else if (colosseum->started == TRUE) {
            CommPlayer_HideActors(colosseum->commPlayer);
        }
    }
    unisys->fieldActive = FALSE;
}

u32 UnionMain_GetAtCounter(UnionSystem *unisys) {
    return unisys->atCounter;
}

u32 UnionMain_GetExiting(UnionSystem *unisys) {
    return unisys->exiting;
}

void UnionMain_SetWantedKind(UnionSystem *unisys, u8 value) {
    unisys->situ.wantedKind = value;
}

u8 UnionMain_GetWantedKind(UnionSystem *unisys) {
    return unisys->situ.wantedKind;
}

BOOL UnionMain_IsIdle(GameSystem *gsys) {
    UnionSystem *unisys = GameCommSys_GetWork(GSYS_GetGameCommSystem(gsys));

    if (unisys == NULL) {
        return FALSE;
    }
    if ((unisys->situ.step == UNION_STEP_IDLE || unisys->situ.step == UNION_STEP_COLOSSEUM_IDLE) &&
        unisys->updateDisabled == 0) {
        return TRUE;
    }
    return FALSE;
}
