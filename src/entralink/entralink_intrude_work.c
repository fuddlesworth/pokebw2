#include "types.h"
#include "constants/version.h"
#include "entralink/entralink_intrude_work.h"
#include "gfl/net/net_gfl_net.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"

BOOL Intrude_CanBootGameComm(GameSystem *gsys) {
    GameCommSys *commSystem = GSYS_GetGameCommSystem(gsys);

    if (GameData_IsForceSeasonSync(GSYS_GetGameData(gsys)) == TRUE && GameCommSystem_GetCounter(commSystem)) {
        return FALSE;
    }
    return TRUE;
}

void *Intrude_GetCommWork(GameCommSys *commSystem) {
    void *work = GameCommSystem_GetWork(commSystem);

    if (GFL_NetErrCheck() || GameCommSystem_BootCheck(commSystem) != GAME_COMM_NO_INTRUDE ||
        GameCommSystem_IsTransitioning(commSystem) == TRUE || work == NULL) {
        return NULL;
    }
    return work;
}

u32 getGameOrigin(GameCommSys *commSystem) {
#ifdef BLACK2
    return VERSION_BLACK2;
#else
    return VERSION_WHITE2;
#endif
}

u8 getSeasonFromPlayerData(GameCommSys *commSystem) {
    return GameData_GetSeason(getBasePlayerBlk(commSystem));
}

u32 Intrude_GetAreaOwnerVersionClass(GameCommSys *commSystem, GameData *gameData) {
    return 0;
}

u32 Intrude_GetVisitProgress(GameCommSys *commSystem) {
    return 0;
}

void Intrude_SetCompleted(GameCommSys *commSystem) {
}

u32 Intrude_GetAlertState(GameCommSys *commSystem) {
    return 0;
}

u32 Intrude_CountEventPeers(GameCommSys *commSystem) {
    return 0;
}

BOOL Intrude_GetRequesterStatus(GameCommSys *commSystem, StrBuf *name) {
    return 0;
}

u32 Intrude_IsSessionEndPending(GameCommSys *commSystem) {
    return 0;
}

void Intrude_OnZoneChange(GameCommSys *commSystem) {
}
