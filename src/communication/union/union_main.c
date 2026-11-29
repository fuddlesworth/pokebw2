// The Union Room's field side (the file's name is from its allocations' strings): it boots the communication and runs
// each frame from the field. The net commands are union_receive.c's and the commands that run as field events are
// union_subproc.c's: the ROM lays out each of the three with an assert file name ("") of its own, which MWCC shares
// across one file
#include "communication/union/union_main.h"
#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "communication/pokemon_trade/pokemon_trade.h"
#include "communication/union/union_app.h"
#include "communication/union/union_colosseum.h"
#include "communication/union/union_comm.h"
#include "communication/union/union_message.h"
#include "communication/union/union_oneself.h"
#include "constants/zones.h"
#include "demo/evolution/evolution_demo.h"
#include "field/event/event_colosseum_battle.h"
#include "field/event/event_map_change.h"
#include "field/map/map.h"
#include "field/map/map_controller.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/task/task_gf_overlay.h"
#include "nitro/fx.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_game_comm.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_system.h"
#include "system/zone/zone_data.h"
#include "wifi/net/net_sync.h"

void UnionMain_Boot(GameSystem *gsys) {
    GameCommSystem *game_comm = GSYS_GetGameCommSystem(gsys);
    GameData *gameData = GSYS_GetGameData(gsys);
    UnionBootParam *param;

    // GFL_ASSERT written out: the game prints the names this code had before, for GameCommSystem_BootCheck
    // (GameCommSys_BootCheck)
    if (!(GameCommSystem_BootCheck(game_comm) == GAME_COMM_NO_NULL)) {
        GFL_DebugAssertFail("", 0, "GameCommSys_BootCheck(game_comm) == GAME_COMM_NO_NULL");
    }
    param = GFL_HeapAllocate(HEAPID_GAME_SYSTEM_SMALL, sizeof(UnionBootParam), TRUE, "union_main.c", 55);
    param->playerInfo = GetGameDataPlayerInfo(gameData);
    param->comm = game_comm;
    param->gameData = gameData;
    param->gsys = gsys;
    GameCommSystem_Boot(game_comm, GAME_COMM_NO_UNION, param);
}

void UnionMain_Update(GameCommSystem *comm, Field *field) {
    UnionSystem *unisys;
    u8 activity;

    if (GameCommSystem_BootCheck(comm) == GAME_COMM_NO_UNION) {
        unisys = GameCommSystem_GetWork(comm);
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
    UnionColosseum *colosseum = unisys->colosseum_system;

    unisys->fieldActive = TRUE;
    if (unisys->updateDisabled == TRUE) {
        FieldMapControlGrid_SetUpdateDisable(field, TRUE);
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
    UnionColosseum *colosseum = unisys->colosseum_system;

    if (colosseum != NULL) {
        if (colosseum->exiting == 1) {
            Colosseum_Free(colosseum, unisys->param->gsys);
            unisys->colosseum_system = NULL;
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
    UnionSystem *unisys = GameCommSystem_GetWork(GSYS_GetGameCommSystem(gsys));

    if (unisys == NULL) {
        return FALSE;
    }
    if ((unisys->situ.step == UNION_STEP_IDLE || unisys->situ.step == UNION_STEP_COLOSSEUM_IDLE) &&
        unisys->updateDisabled == 0) {
        return TRUE;
    }
    return FALSE;
}
