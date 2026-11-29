#include "types.h"
#include "entralink/entralink_intrude_work.h"
#include "entralink/entree_forest/entree_forest.h"
#include "field/map/map.h"
#include "field/player/player_state.h"
#include "field/script/script_event.h"
#include "struct_decls.h"
#include "system/game/game_system.h"
#include "system/zone/zone_data.h"

// Where the warp leads
static const VecFx32 sWarpPosition = { FX32_CONST(248), 0, FX32_CONST(376) };

GameEvent *CheckEntralinkForestFirstWarpEvent(Field *field, GameSystem *gsys, FieldPlayer *player) {
    u16 zoneId;
    VecFx32 playerPosition;
    VecFx32 warpPosition;
    s32 i;
    fx32 startX;

    zoneId = PlayerState_GetZoneID(GSYS_GetPlayerState(gsys));
    Intrude_GetCommWork(GSYS_GetGameCommSystem(gsys));
    if (!IsZoneEntralinkHub(zoneId)) {
        return NULL;
    }
    FieldPlayer_GetWPosition(player, &playerPosition);
    for (i = 0; i < 3; i++) {
        if (playerPosition.x >= (0x7e << 14) + (i << 22) && playerPosition.x <= (0x7e << 14) + (i << 22) &&
            playerPosition.z >= (0xb2 << 14) && playerPosition.z <= (0xb2 << 14)) {
            return EventScriptCall_Create(gsys, 0xe, NULL, Field_GetHeapID(field));
        }
    }
    startX = (0x7e << 14);
    for (i = 0; i < 3; i++, startX += (1 << 22)) {
        if (playerPosition.x >= startX && playerPosition.x < startX + (2 << 16) && playerPosition.z == (0x56 << 14)) {
            warpPosition = sWarpPosition;
            warpPosition.x += playerPosition.x - startX;
            return EventEntreeForestWarp_Create(gsys, 1, &warpPosition, 0, 4);
        }
    }
    return NULL;
}
