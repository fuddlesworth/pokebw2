#include "types.h"
#include "battle/battle_event.h"
#include "battle/battle_handler.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_tables.h"
#include "battle/handler/handler_common.h"
#include "battle/server/server_flow.h"
#include "constants/items.h"
#include "constants/species.h"
#include "pml/pml_move_tool.h"

// Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them

// Whether a mon is among the event's targets
BOOL IsEventTargetMon(u32 monId) {
    u32 count = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_COUNT);
    u32 i;

    for (i = 0; i < count; i++) {
        if (monId == BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1 + i)) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL IsMonLastInTurnOrder(BattleServerFlow *flow, u8 monId) {
    if (BattleServerFlow_IsLastToActor(flow, monId)) {
        return TRUE;
    }
    return FALSE;
}

// Whether a species holds the item that its form depends on
BOOL GiratinaArceusGenesectItemCheck(u16 species, u16 item) {
    switch (species) {
    case SPECIES_GIRATINA:
        if (item == ITEM_GRISEOUS_ORB) {
            return TRUE;
        }
        break;
    case SPECIES_ARCEUS:
        if (IsArceusPlate(item)) {
            return TRUE;
        }
        break;
    case SPECIES_GENESECT:
        if (IsGenesectDrive(item)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// Whether a mon's item can't be taken away from it
// Whether a mon's item can't be taken away from it
BOOL IsItemUnremovable(BattleServerFlow *flow, u8 monId) {
    BattleMon *mon = GetBattleMon(flow, monId);
    u16 species = GetBattleMonSpecies(mon);
    u16 item = GetBattleMonHeldItem(mon);

    if (GiratinaArceusGenesectItemCheck(species, item)) {
        return TRUE;
    }
    return FALSE;
}

BOOL IsWildOpponent(BattleServerFlow *flow, u8 monId) {
    if (BattleServerFlow_GetBattleType(flow) == 0) {
        u32 client = GetClientIDFromMonID(monId);

        // The original tests the client against 1 twice (`beq` to the next instruction, then `bne`), as two
        // constants of the same value would
        if (client == 1 || client == 1) {
            return TRUE;
        }
    }
    return FALSE;
}

// Whether two mons' items can't be swapped
// Whether two mons' items can't be swapped
BOOL IsItemSwapBlocked(BattleServerFlow *flow, u8 monId, u8 otherId) {
    BattleMon *mon;
    BattleMon *other;
    u16 species;
    u16 item;

    if (IsWildOpponent(flow, monId)) {
        return TRUE;
    }
    if (IsItemUnremovable(flow, otherId)) {
        return TRUE;
    }
    mon = GetBattleMon(flow, monId);
    other = GetBattleMon(flow, otherId);
    species = GetBattleMonSpecies(mon);
    item = GetBattleMonHeldItem(other);
    if (GiratinaArceusGenesectItemCheck(species, item)) {
        return TRUE;
    }
    return FALSE;
}

// Magic Coat and Magic Bounce: bounce a status move that can be reflected back at its user
void CommonMagicCoatCheckMoveEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attacker = BattleEventVar_GetValue(BATTLE_EVAR_MON);

    if (!IsAllyMonID(attacker, monId)) {
        u16 move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);

        if (PML_MoveGetQuality(move) == MOVE_QUALITY_SIDE && getMoveFlag(move, 4) &&
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x19)) {
            BattleServerFlow_AddMagicCoatReflect(flow, monId, attacker);
        }
    }
}

void CommonMagicCoatWait(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (monId == BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) &&
        BattleEventVar_GetValue(BATTLE_EVAR_REFLECTED_FLAG) == 0 && !IsSemiInvulnMove(GetBattleMon(flow, monId)) &&
        getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 4) &&
        BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1)) {
        u8 attacker = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);

        BattleServerFlow_AddMagicCoatReflect(flow, monId, attacker);
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

// The message that a mon is protected from a move
void CommonMoveProtectedMessage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (monId == BattleEventVar_GetValue(BATTLE_EVAR_MON) && !IsSemiInvulnMove(GetBattleMon(flow, monId))) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x2fc);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventVar_GetValue(BATTLE_EVAR_MOVE));
        BattleHandler_PopWork(flow, param);
    }
}

void MultiplyBasePower(u32 factor) {
    factor *= BattleEventVar_GetValue(BATTLE_EVAR_POWER);
    BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, factor);
}

void CommonRunCalculationSkip(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (IsAllyMonID(BattleEventVar_GetValue(BATTLE_EVAR_MON), monId)) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

BOOL CommonCheckRunMessage(BattleEventItem *item, BattleServerFlow *flow, u8 monId) {
    if (IsAllyMonID(BattleEventVar_GetValue(BATTLE_EVAR_MON), monId) &&
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1)) {
        return TRUE;
    }
    return FALSE;
}
