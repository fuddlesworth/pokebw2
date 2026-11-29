#include "types.h"
#include "battle/battle_action.h"
#include "battle/battle_event.h"
#include "battle/battle_field.h"
#include "battle/battle_handler.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_tables.h"
#include "battle/handler/handler_ability_handlers.h"
#include "battle/handler/handler_common.h"
#include "battle/handler/handler_item_handlers.h"
#include "battle/select/select_position_pokemon.h"
#include "battle/server/server_calculation.h"
#include "battle/server/server_flow.h"
#include "battle/server/server_handler_work.h"
#include "constants/abilities.h"
#include "constants/battle.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/types.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"

// The strongest moves Forewarn found, one entry per move
typedef struct ForewarnEntry {
    u8 monId;
    u16 move;
} ForewarnEntry;

// Pickup's scratch buffer: the allies, and those whose item was used this turn
typedef struct PickupWork {
    u8 mons[6];
    u8 candidates[6];
    u8 count;
    u8 numberCandidates;
} PickupWork;

// Moody's scratch buffer: every raise/lower pair, then the stats that can go up and down
typedef struct MoodyWork {
    u16 pairs[0x54];
    u8 up[7];
    u8 down[7];
} MoodyWork;

// Function names from swan.
static const AbilityEventAddEntry sAbilityEventAddTable[] = {
    { ABILITY_INTIMIDATE, EventAddIntimidate },
    { ABILITY_CLEAR_BODY, EventAddClearBody },
    { ABILITY_WHITE_SMOKE, EventAddClearBody },
    { ABILITY_INNER_FOCUS, EventAddInnerFocus },
    { ABILITY_STEADFAST, EventAddSteadfast },
    { ABILITY_THICK_FAT, EventAddThickFat },
    { ABILITY_HYPER_CUTTER, EventAddHyperCutter },
    { ABILITY_HUGE_POWER, EventAddHugePower },
    { ABILITY_PURE_POWER, EventAddHugePower },
    { ABILITY_TINTED_LENS, EventAddTintedLens },
    { ABILITY_SPEED_BOOST, EventAddSpeedBoost },
    { ABILITY_BLAZE, EventAddBlaze },
    { ABILITY_TORRENT, EventAddTorrent },
    { ABILITY_OVERGROW, EventAddOvergrow },
    { ABILITY_SWARM, EventAddSwarm },
    { ABILITY_GUTS, EventAddGuts },
    { ABILITY_SKILL_LINK, EventAddSkillLink },
    { ABILITY_KEEN_EYE, EventAddKeenEye },
    { ABILITY_SIMPLE, EventAddSimple },
    { ABILITY_SOLID_ROCK, EventAddSolidRock },
    { ABILITY_FILTER, EventAddSolidRock },
    { ABILITY_MARVEL_SCALE, EventAddMarvelScale },
    { ABILITY_RIVALRY, EventAddRivalry },
    { ABILITY_LEAF_GUARD, EventAddLeafGuard },
    { ABILITY_DRIZZLE, EventAddDrizzle },
    { ABILITY_DROUGHT, EventAddDrought },
    { ABILITY_SAND_STREAM, EventAddSandStream },
    { ABILITY_SNOW_WARNING, EventAddSnowWarning },
    { ABILITY_AIR_LOCK, EventAddAirLock },
    { ABILITY_CLOUD_NINE, EventAddAirLock },
    { ABILITY_TECHNICIAN, EventAddTechnician },
    { ABILITY_OBLIVIOUS, EventAddOblivious },
    { ABILITY_HYDRATION, EventAddHydration },
    { ABILITY_POISON_HEAL, EventAddPoisonHeal },
    { ABILITY_ICE_BODY, EventAddIceBody },
    { ABILITY_RAIN_DISH, EventAddRainDish },
    { ABILITY_SHIELD_DUST, EventAddShieldDust },
    { ABILITY_ADAPTABILITY, EventAddAdaptability },
    { ABILITY_SERENE_GRACE, EventAddSereneGrace },
    { ABILITY_SOLAR_POWER, EventAddSolarPower },
    { ABILITY_SWIFT_SWIM, EventAddSwiftSwim },
    { ABILITY_CHLOROPHYLL, EventAddChlorophyll },
    { ABILITY_SHED_SKIN, EventAddShedSkin },
    { ABILITY_TANGLED_FEET, EventAddTangledFeet },
    { ABILITY_QUICK_FEET, EventAddQuickFeet },
    { ABILITY_HUSTLE, EventAddHustle },
    { ABILITY_BATTLE_ARMOR, EventAddBattleArmor },
    { ABILITY_SHELL_ARMOR, EventAddBattleArmor },
    { ABILITY_SUPER_LUCK, EventAddSuperLuck },
    { ABILITY_ANGER_POINT, EventAddAngerPoint },
    { ABILITY_SNIPER, EventAddSniper },
    { ABILITY_IRON_FIST, EventAddIronFist },
    { ABILITY_COMPOUNDEYES, EventAddCompoundEyes },
    { ABILITY_ROCK_HEAD, EventAddRockHead },
    { ABILITY_RECKLESS, EventAddReckless },
    { ABILITY_STATIC, EventAddStatic },
    { ABILITY_POISON_POINT, EventAddPoisonPoint },
    { ABILITY_FLAME_BODY, EventAddFlameBody },
    { ABILITY_EFFECT_SPORE, EventAddEffectSpore },
    { ABILITY_PLUS, EventAddPlusMinus },
    { ABILITY_MINUS, EventAddPlusMinus },
    { ABILITY_CUTE_CHARM, EventAddCuteCharm },
    { ABILITY_SAND_VEIL, EventAddSandVeil },
    { ABILITY_SNOW_CLOAK, EventAddSnowCloak },
    { ABILITY_TRACE, EventAddTrace },
    { ABILITY_NORMALIZE, EventAddNormalize },
    { ABILITY_ROUGH_SKIN, EventAddRoughSkin },
    { ABILITY_NATURAL_CURE, EventAddNaturalCure },
    { ABILITY_SYNCHRONIZE, EventAddSynchronize },
    { ABILITY_DOWNLOAD, EventAddDownload },
    { ABILITY_STURDY, EventAddSturdy },
    { ABILITY_HEATPROOF, EventAddHeatproof },
    { ABILITY_UNAWARE, EventAddUnaware },
    { ABILITY_DRY_SKIN, EventAddDrySkin },
    { ABILITY_VOLT_ABSORB, EventAddVoltAbsorb },
    { ABILITY_WATER_ABSORB, EventAddWaterAbsorb },
    { ABILITY_MOTOR_DRIVE, EventAddMotorDrive },
    { ABILITY_LIMBER, EventAddLimber },
    { ABILITY_INSOMNIA, EventAddInsomnia },
    { ABILITY_VITAL_SPIRIT, EventAddInsomnia },
    { ABILITY_OWN_TEMPO, EventAddOwnTempo },
    { ABILITY_MAGMA_ARMOR, EventAddMagmaArmor },
    { ABILITY_WATER_VEIL, EventAddWaterVeil },
    { ABILITY_IMMUNITY, EventAddImmunity },
    { ABILITY_SCRAPPY, EventAddScrappy },
    { ABILITY_SOUNDPROOF, EventAddSoundproof },
    { ABILITY_LEVITATE, EventAddLevitate },
    { ABILITY_FLOWER_GIFT, EventAddFlowerGift },
    { ABILITY_FLASH_FIRE, EventAddFlashFire },
    { ABILITY_FOREWARN, EventAddForewarn },
    { ABILITY_ANTICIPATION, EventAddAnticipation },
    { ABILITY_FRISK, EventAddFrisk },
    { ABILITY_AFTERMATH, EventAddAftermath },
    { ABILITY_RUN_AWAY, EventAddRunAway },
    { ABILITY_COLOR_CHANGE, EventAddColorChange },
    { ABILITY_MOLD_BREAKER, EventAddMoldBreaker },
    { ABILITY_TRUANT, EventAddTruant },
    { ABILITY_LIGHTNINGROD, EventAddLightningRod },
    { ABILITY_STORM_DRAIN, EventAddStormDrain },
    { ABILITY_SLOW_START, EventAddSlowStart },
    { ABILITY_DAMP, EventAddDamp },
    { ABILITY_WONDER_GUARD, EventAddWonderGuard },
    { ABILITY_STALL, EventAddStall },
    { ABILITY_FORECAST, EventAddForecast },
    { ABILITY_SUCTION_CUPS, EventAddSuctionCups },
    { ABILITY_LIQUID_OOZE, EventAddLiquidOoze },
    { ABILITY_KLUTZ, EventAddKlutz },
    { ABILITY_STICKY_HOLD, EventAddStickyHold },
    { ABILITY_PRESSURE, EventAddPressure },
    { ABILITY_MAGIC_GUARD, EventAddMagicGuard },
    { ABILITY_BAD_DREAMS, EventAddBadDreams },
    { ABILITY_PICKUP, EventAddPickup },
    { ABILITY_UNBURDEN, EventAddUnburden },
    { ABILITY_STENCH, EventAddStench },
    { ABILITY_SHADOW_TAG, EventAddShadowTag },
    { ABILITY_ARENA_TRAP, EventAddArenaTrap },
    { ABILITY_MAGNET_PULL, EventAddMagnetPull },
    { ABILITY_PICKPOCKET, EventAddPickpocket },
    { ABILITY_SHEER_FORCE, EventAddSheerForce },
    { ABILITY_DEFIANT, EventAddDefiant },
    { ABILITY_DEFEATIST, EventAddDefeatist },
    { ABILITY_MULTISCALE, EventAddMultiscale },
    { ABILITY_HEAVY_METAL, EventAddHeavyMetal },
    { ABILITY_LIGHT_METAL, EventAddLightMetal },
    { ABILITY_CONTRARY, EventAddContrary },
    { ABILITY_UNNERVE, EventAddUnnerve },
    { ABILITY_CURSED_BODY, EventAddCursedBody },
    { ABILITY_HEALER, EventAddHealer },
    { ABILITY_FRIEND_GUARD, EventAddFriendGuard },
    { ABILITY_WEAK_ARMOR, EventAddWeakArmor },
    { ABILITY_TOXIC_BOOST, EventAddToxicBoost },
    { ABILITY_FLARE_BOOST, EventAddFlareBoost },
    { ABILITY_HARVEST, EventAddHarvest },
    { ABILITY_TELEPATHY, EventAddTelepathy },
    { ABILITY_MOODY, EventAddMoody },
    { ABILITY_OVERCOAT, EventAddOvercoat },
    { ABILITY_POISON_TOUCH, EventAddPoisonTouch },
    { ABILITY_REGENERATOR, EventAddRegenerator },
    { ABILITY_BIG_PECKS, EventAddBigPecks },
    { ABILITY_SAND_RUSH, EventAddSandRush },
    { ABILITY_WONDER_SKIN, EventAddWonderSkin },
    { ABILITY_ANALYTIC, EventAddAnalytic },
    { ABILITY_ILLUSION, EventAddIllusion },
    { ABILITY_IMPOSTER, EventAddImposter },
    { ABILITY_INFILTRATOR, EventAddInfiltrator },
    { ABILITY_MUMMY, EventAddMummy },
    { ABILITY_MOXIE, EventAddMoxie },
    { ABILITY_JUSTIFIED, EventAddJustified },
    { ABILITY_RATTLED, EventAddRattled },
    { ABILITY_MAGIC_BOUNCE, EventAddMagicBounce },
    { ABILITY_SAP_SIPPER, EventAddSapSipper },
    { ABILITY_PRANKSTER, EventAddPrankster },
    { ABILITY_SAND_FORCE, EventAddSandForce },
    { ABILITY_IRON_BARBS, EventAddRoughSkin },
    { ABILITY_ZEN_MODE, EventAddZenMode },
    { ABILITY_VICTORY_STAR, EventAddVictoryStar },
    { ABILITY_TURBOBLAZE, EventAddMoldBreaker },
    { ABILITY_TERAVOLT, EventAddMoldBreaker },
};

BattleEventItem *AbilityEvent_AddItem(BattleMon *mon) {
    u16 ability;
    u32 i;
    u16 subPriority;
    u8 monId;
    const BattleEventHandlerEntry *handlers;
    u32 packed;
    u32 priority;

    ability = GetBattleMonStat(mon, BATTLEMON_ABILITY);
    for (i = 0; i < 0x9e; i++) {
        if (ability == sAbilityEventAddTable[i].ability) {
            subPriority = calculationAbilHandlerSubPriority(mon);
            monId = GetMonID(mon);
            handlers = sAbilityEventAddTable[i].eventAdd(&packed);
            priority = devideNumberHandersAndPri(&packed);
            return BattleEvent_AddItem(BATTLE_EVENT_FACTOR_ABILITY, ability, priority, subPriority, monId, handlers,
                                       packed);
        }
    }
    return NULL;
}

u32 numberHandlersWithHandlerPri(u32 priority, u32 count) {
    return (priority << 16) | count;
}

u32 devideNumberHandersAndPri(u32 *packed) {
    u32 priority;

    priority = (*packed >> 16) & 0xffff;
    if (priority == 0) {
        priority = 5;
    }
    *packed &= 0xffff;
    return priority;
}

void AbilityEvent_RemoveItem(BattleMon *mon) {
    BattleEventItem *item;
    u8 monId;

    monId = GetMonID(mon);
    item = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_ABILITY, monId);
    if (item != NULL) {
        do {
            BattleEventItem_Remove(item);
            item = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_ABILITY, monId);
        } while (item != NULL);
    }
}

void AbilityEvent_ItemRotationSleep(BattleMon *mon) {
    BattleEvent_ItemRotationSleep(GetMonID(mon), BATTLE_EVENT_FACTOR_ABILITY);
}

void AbilityEvent_ItemRotationWake(BattleMon *mon) {
    if (!BattleEvent_ItemRotationWake(GetMonID(mon), BATTLE_EVENT_FACTOR_ABILITY)) {
        AbilityEvent_AddItem(mon);
    }
}

void AbilityEvent_Swap(BattleMon *first, BattleMon *second) {
    u8 firstId;
    u8 secondId;
    BattleEventItem *firstItem;
    BattleEventItem *secondItem;

    firstId = GetMonID(first);
    secondId = GetMonID(second);
    firstItem = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_ABILITY, firstId);
    secondItem = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_ABILITY, secondId);
    if (firstItem != NULL) {
        BattleEventItem_Remove(firstItem);
    }
    if (secondItem != NULL) {
        BattleEventItem_Remove(secondItem);
    }
    AbilityEvent_AddItem(first);
    AbilityEvent_AddItem(second);
}

// Function name from swan.
u16 calculationAbilHandlerSubPriority(BattleMon *mon) {
    return RawBattleMonStat(mon, BATTLEMON_SPEED);
}

// Function name from swan.
BOOL AbilityEvent_RollEffectChance(BattleServerFlow *flow, u32 chance) {
    BOOL result;
    BOOL check;

    if (RollEffectChance(chance)) {
        return TRUE;
    }
    check = BattleServerFlow_CheckDebugFlag(flow, 1);
    result = TRUE;
    if (!check) {
        result = FALSE;
    }
    return result;
}

static const BattleEventHandlerEntry sHandlersIntimidate[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerIntimidateMemberIn },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerIntimidateMemberIn },
};

const BattleEventHandlerEntry *EventAddIntimidate(u32 *priority) {
    *priority = NELEMS(sHandlersIntimidate);
    return sHandlersIntimidate;
}

void HandlerIntimidateMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 *mons;
    u32 side;
    u32 count;
    u32 i;
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        side = BattleServerFlow_GetMonBattlePosition(flow, monId);
        mons = BattleServerFlow_GetHandlerWork(flow, 6);
        count = HandlerGetAlivePartyCount(flow, (u16)(side | 0x100), mons);
        if (count != 0) {
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            param->stat = 1;
            param->change = -1;
            param->showFail = 1;
            param->count = count;
            for (i = 0; i < count; i++) {
                param->monIds[i] = mons[i];
            }
            BattleHandler_PopWork(flow, param);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
        }
    }
}

static const BattleEventHandlerEntry sHandlersInnerFocus[] = {
    { BATTLE_EVENT_CHECK_FLINCH, HandlerInnerFocus },
};

const BattleEventHandlerEntry *EventAddInnerFocus(u32 *priority) {
    *priority = NELEMS(sHandlersInnerFocus);
    return sHandlersInnerFocus;
}

void HandlerInnerFocus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersSteadfast[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_FAIL, HandlerSteadfast },
};

const BattleEventHandlerEntry *EventAddSteadfast(u32 *priority) {
    *priority = NELEMS(sHandlersSteadfast);
    return sHandlersSteadfast;
}

void HandlerSteadfast(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_FAIL_CAUSE) == 6) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            param->popup = 1;
            param->stat = 5;
            param->change = 1;
            param->showFail = 0;
            param->count = 1;
            param->monIds[0] = monId;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersThickFat[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerThickFat },
};

const BattleEventHandlerEntry *EventAddThickFat(u32 *priority) {
    *priority = NELEMS(sHandlersThickFat);
    return sHandlersThickFat;
}

void HandlerThickFat(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 type;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        type = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE);
        if (type == TYPE_ICE || type == TYPE_FIRE) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.5));
        }
    }
}

static const BattleEventHandlerEntry sHandlersHugePower[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerHugePower },
};

const BattleEventHandlerEntry *EventAddHugePower(u32 *priority) {
    *priority = NELEMS(sHandlersHugePower);
    return sHandlersHugePower;
}

void HandlerHugePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        if (PML_MoveGetCategory(move) == 1) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
        }
    }
}

void HandlerSwiftSwim(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (GetWeather(flow) == BTL_WEATHER_RAIN) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersSwiftSwim[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerSwiftSwim },
};

const BattleEventHandlerEntry *EventAddSwiftSwim(u32 *priority) {
    *priority = NELEMS(sHandlersSwiftSwim);
    return sHandlersSwiftSwim;
}

void HandlerChlorophyll(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (GetWeather(flow) == 1) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersChlorophyll[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerChlorophyll },
};

const BattleEventHandlerEntry *EventAddChlorophyll(u32 *priority) {
    *priority = NELEMS(sHandlersChlorophyll);
    return sHandlersChlorophyll;
}

void HandlerQuickFeet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (GetBattleMonStatus(GetBattleMon(flow, monId)) != 0) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
            BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 0);
        }
    }
}

static const BattleEventHandlerEntry sHandlersQuickFeet[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerQuickFeet },
};

const BattleEventHandlerEntry *EventAddQuickFeet(u32 *priority) {
    *priority = NELEMS(sHandlersQuickFeet);
    return sHandlersQuickFeet;
}

void HandlerTangledFeet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (CheckCondition(GetBattleMon(flow, monId), 6)) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.5));
        }
    }
}

static const BattleEventHandlerEntry sHandlersTangledFeet[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerTangledFeet },
};

const BattleEventHandlerEntry *EventAddTangledFeet(u32 *priority) {
    *priority = NELEMS(sHandlersTangledFeet);
    return sHandlersTangledFeet;
}

void HandlerHustleAccuracy(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        if (PML_MoveGetCategory(move) == 1) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.8));
        }
    }
}

void HandlerHustlePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 value;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == 1) {
            value = BattleEventVar_GetValue(BATTLE_EVAR_ATTACK_POWER);
            value = fixed_round(value, (3 << 11));
            BattleEventVar_RewriteValue(BATTLE_EVAR_ATTACK_POWER, value);
        }
    }
}

static const BattleEventHandlerEntry sHandlersHustle[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerHustleAccuracy },
    { BATTLE_EVENT_ATTACK_POWER, HandlerHustlePower },
};

const BattleEventHandlerEntry *EventAddHustle(u32 *priority) {
    *priority = NELEMS(sHandlersHustle);
    return sHandlersHustle;
}

void HandlerStall(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_SPECIAL_PRIORITY, 0);
    }
}

static const BattleEventHandlerEntry sHandlersStall[] = {
    { BATTLE_EVENT_CHECK_SPECIAL_PRIORITY, HandlerStall },
};

const BattleEventHandlerEntry *EventAddStall(u32 *priority) {
    *priority = numberHandlersWithHandlerPri(7, 1);
    return sHandlersStall;
}

void HandlerSlowStartCalculationSpeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && data[3] != 0) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x800);
    }
}

void HandlerSlowStartAttackPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && data[3] != 0) {
        if (PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == 1) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x800);
        }
    }
}

void HandlerSlowStartMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        HandlerSlowStartTextSet(item, flow, monId, data);
    }
}

void HandlerSlowStartAfterRotation(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (data[0] == 0) {
        HandlerSlowStartTextSet(item, flow, monId, data);
    }
}

void HandlerSlowStartTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    data[0] = 1;
    data[1] = 0;
    data[2] = 0;
    data[3] = data[0];
    param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
    param->popup = 1;
    BattleHandler_StringSetup(&param->string, 2, 0x1f0);
    BattleHandler_AddArg(&param->string, monId);
    BattleHandler_PopWork(flow, param);
}

void HandlerSlowStartTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleAction action;
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && data[2] == 0) {
        if (data[1] < 5) {
            if (!BattleServerFlow_GetPendingAction(flow, monId, &action)) {
                return;
            }
            if (action.bits.action == BATTLE_ACTION_CHANGE) {
                return;
            }
            data[1]++;
        }
        if (data[1] >= 5) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&param->string, 2, 0x1f3);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_PopWork(flow, param);
            data[3] = 0;
            data[2] = 1;
        }
    }
}

static const BattleEventHandlerEntry sHandlersSlowStart[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerSlowStartMemberIn },
    { BATTLE_EVENT_ROTATION_IN, HandlerSlowStartAfterRotation },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerSlowStartMemberIn },
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerSlowStartCalculationSpeed },
    { BATTLE_EVENT_ATTACK_POWER, HandlerSlowStartAttackPower },
    { BATTLE_EVENT_TURN_CHECK_END, HandlerSlowStartTurnCheck },
};

const BattleEventHandlerEntry *EventAddSlowStart(u32 *priority) {
    *priority = NELEMS(sHandlersSlowStart);
    return sHandlersSlowStart;
}

void HandlerCompoundEyes(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.3));
    }
}

static const BattleEventHandlerEntry sHandlersCompoundEyes[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerCompoundEyes },
};

const BattleEventHandlerEntry *EventAddCompoundEyes(u32 *priority) {
    *priority = NELEMS(sHandlersCompoundEyes);
    return sHandlersCompoundEyes;
}

void HandlerSandVeil(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (GetWeather(flow) == BTL_WEATHER_SANDSTORM) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.8));
        }
    }
}

void HandlerSandVeilWeather(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonWeatherGuard(item, flow, monId, data, 4);
}

static const BattleEventHandlerEntry sHandlersSandVeil[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerSandVeil },
    { BATTLE_EVENT_CHECK_WEATHER_DAMAGE, HandlerSandVeilWeather },
};

const BattleEventHandlerEntry *EventAddSandVeil(u32 *priority) {
    *priority = NELEMS(sHandlersSandVeil);
    return sHandlersSandVeil;
}

void HandlerSnowCloak(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (GetWeather(flow) == BTL_WEATHER_HAIL) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.8));
        }
    }
}

void HandlerSnowCloakWeather(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonWeatherGuard(item, flow, monId, data, 3);
}

static const BattleEventHandlerEntry sHandlersSnowCloak[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerSnowCloak },
    { BATTLE_EVENT_CHECK_WEATHER_DAMAGE, HandlerSnowCloakWeather },
};

const BattleEventHandlerEntry *EventAddSnowCloak(u32 *priority) {
    *priority = NELEMS(sHandlersSnowCloak);
    return sHandlersSnowCloak;
}

void CommonWeatherGuard(BattleEventItem *item, BattleServerFlow *flow, u32 monId, u32 *data, u8 weather) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if ((s32)BattleEventVar_GetValue(BATTLE_EVAR_DAMAGE) > 0) {
            if (BattleEventVar_GetValue(BATTLE_EVAR_WEATHER) == weather) {
                BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
            }
        }
    }
}

void HandlerTintedLens(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (BattleCalculation_GetEffectivenessCategory(BattleEventVar_GetValue(BATTLE_EVAR_EFFECTIVENESS)) == 3) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersTintedLens[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerTintedLens },
};

const BattleEventHandlerEntry *EventAddTintedLens(u32 *priority) {
    *priority = NELEMS(sHandlersTintedLens);
    return sHandlersTintedLens;
}

void HandlerSolidRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (BattleCalculation_GetEffectivenessCategory(BattleEventVar_GetValue(BATTLE_EVAR_EFFECTIVENESS)) == 2) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.75));
        }
    }
}

static const BattleEventHandlerEntry sHandlersSolidRock[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerSolidRock },
};

const BattleEventHandlerEntry *EventAddSolidRock(u32 *priority) {
    *priority = NELEMS(sHandlersSolidRock);
    return sHandlersSolidRock;
}

void HandlerSniper(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (BattleEventVar_GetValue(0x45) != 0) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
        }
    }
}

static const BattleEventHandlerEntry sHandlersSniper[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerSniper },
};

const BattleEventHandlerEntry *EventAddSniper(u32 *priority) {
    *priority = NELEMS(sHandlersSniper);
    return sHandlersSniper;
}

void HandlerSpeedBoost(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (GetAdditionalConditionFlag(mon, 0)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            param->popup = 1;
            param->stat = 5;
            param->count = 1;
            param->monIds[0] = monId;
            param->change = 1;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSpeedBoost[] = {
    { BATTLE_EVENT_TURN_CHECK_END, HandlerSpeedBoost },
};

const BattleEventHandlerEntry *EventAddSpeedBoost(u32 *priority) {
    *priority = NELEMS(sHandlersSpeedBoost);
    return sHandlersSpeedBoost;
}

void HandlerAdaptability(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_SAME_TYPE_BONUS_FLAG) != 0) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_RATIO, (2 << 12));
        }
    }
}

static const BattleEventHandlerEntry sHandlersAdaptability[] = {
    { BATTLE_EVENT_SAME_TYPE_BONUS, HandlerAdaptability },
};

const BattleEventHandlerEntry *EventAddAdaptability(u32 *priority) {
    *priority = NELEMS(sHandlersAdaptability);
    return sHandlersAdaptability;
}

void HandlerBlaze(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonLowHPBoostAbility(flow, monId, 9);
}

static const BattleEventHandlerEntry sHandlersBlaze[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerBlaze },
};

const BattleEventHandlerEntry *EventAddBlaze(u32 *priority) {
    *priority = NELEMS(sHandlersBlaze);
    return sHandlersBlaze;
}

void HandlerTorrent(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonLowHPBoostAbility(flow, monId, 10);
}

static const BattleEventHandlerEntry sHandlersTorrent[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerTorrent },
};

const BattleEventHandlerEntry *EventAddTorrent(u32 *priority) {
    *priority = NELEMS(sHandlersTorrent);
    return sHandlersTorrent;
}

void HandlerOvergrow(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonLowHPBoostAbility(flow, monId, 11);
}

static const BattleEventHandlerEntry sHandlersOvergrow[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerOvergrow },
};

const BattleEventHandlerEntry *EventAddOvergrow(u32 *priority) {
    *priority = NELEMS(sHandlersOvergrow);
    return sHandlersOvergrow;
}

void HandlerSwarm(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonLowHPBoostAbility(flow, monId, 6);
}

static const BattleEventHandlerEntry sHandlersSwarm[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerSwarm },
};

const BattleEventHandlerEntry *EventAddSwarm(u32 *priority) {
    *priority = NELEMS(sHandlersSwarm);
    return sHandlersSwarm;
}

void CommonLowHPBoostAbility(BattleServerFlow *flow, u8 monId, u32 type) {
    BattleMon *mon;
    u32 threshold;
    u32 divisor;

    divisor = 3;
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        threshold = DivideMaxHp(mon, divisor);
        if (GetBattleMonStat(mon, BATTLEMON_HP) <= threshold) {
            if (BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == type) {
                BattleEventVar_MulValue(BATTLE_EVAR_RATIO, divisor << 11);
            }
        }
    }
}

void HandlerGuts(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        if (GetBattleMonStatus(mon) != 0) {
            if (PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == 1) {
                BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersGuts[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerGuts },
};

const BattleEventHandlerEntry *EventAddGuts(u32 *priority) {
    *priority = NELEMS(sHandlersGuts);
    return sHandlersGuts;
}

void HandlerPlusMinus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (CheckAllyHasAbility(flow, monId, (u8 *)data, 0x39) || CheckAllyHasAbility(flow, monId, (u8 *)data, 0x3a)) {
            if (PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == MOVE_CATEGORY_SPECIAL) {
                BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersPlusMinus[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerPlusMinus },
};

const BattleEventHandlerEntry *EventAddPlusMinus(u32 *priority) {
    *priority = NELEMS(sHandlersPlusMinus);
    return sHandlersPlusMinus;
}

BOOL CheckAllyHasAbility(BattleServerFlow *flow, u8 monId, u8 *mons, u32 ability) {
    u16 packed;
    u32 pos;
    u8 count;
    u8 i;

    pos = BattleServerFlow_MonIDToPosition(flow, monId);
    if (pos != BATTLE_POSITION_NONE) {
        packed = BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ALL_SIDE, pos);
        count = HandlerGetAlivePartyCount(flow, packed, mons);
        for (i = 0; i < count; i++) {
            if (monId != mons[i] &&
                GetBattleMonStat(GetBattleMon(flow, mons[i]), BATTLEMON_EFFECTIVE_ABILITY) == ability) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL CheckFlowerGiftEnablePokemon(BattleServerFlow *flow, u8 monId) {
    return GetBattleMonSpecies(GetBattleMon(flow, monId)) == SPECIES_CHERRIM;
}

void HandlerFlowerGiftMemberOnField(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 sunny;
    u32 weather;

    if (CheckFlowerGiftEnablePokemon(flow, monId)) {
        weather = GetWeather(flow);
        sunny = 1;
        if (weather != 1) {
            sunny = 0;
        }
        CommonFlowerGiftFormChange(item, flow, monId, sunny, 1);
        *data = 1;
    }
}

void HandlerFlowerGiftGotAbility(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        HandlerFlowerGiftMemberOnField(item, flow, monId, data);
    }
}

void CommonFlowerGiftFormChange(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u8 sunny, u8 cause) {
    BattleMon *mon;
    BattleHandlerChangeFormParam *data;

    mon = GetBattleMon(flow, monId);
    if (sunny != GetBattleMonStat(mon, BATTLEMON_FORM)) {
        data = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_FORM, monId);
        data->monIndex = monId;
        data->form = sunny;
        data->popup = cause;
        BattleHandler_StringSetup(&data->string, 2, 0xde);
        BattleHandler_AddArg(&data->string, monId);
        BattleHandler_PopWork(flow, data);
    }
}

void HandlerFlowerGiftWeather(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 weather;
    u32 sunny;

    if (*data) {
        if (CheckFlowerGiftEnablePokemon(flow, monId)) {
            weather = GetWeather(flow);
            sunny = 1;
            if (weather != 1) {
                sunny = 0;
            }
            CommonFlowerGiftFormChange(item, flow, monId, sunny, 1);
        }
    }
}

void HandlerFlowerGiftAbilityOff(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (*data) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
            if (CheckFlowerGiftEnablePokemon(flow, monId)) {
                CommonFlowerGiftFormChange(item, flow, monId, 0, 0);
            }
        }
    }
}

void HandlerFlowerGiftAirLock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (*data) {
        if (CheckFlowerGiftEnablePokemon(flow, monId)) {
            CommonFlowerGiftFormChange(item, flow, monId, 0, 0);
        }
    }
}

void HandlerFlowerGiftAbilityChange(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 ability;

    if (*data) {
        if (CheckFlowerGiftEnablePokemon(flow, monId)) {
            if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
                ability = BattleEventVar_GetValue(BATTLE_EVAR_NEW_ABILITY);
                if (ability != BattleEventItem_GetSubID(item)) {
                    CommonFlowerGiftFormChange(item, flow, monId, 0, 0);
                }
            }
        }
    }
}

void HandlerFlowerGiftPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 allyMonId;

    if (CheckFlowerGiftEnablePokemon(flow, monId)) {
        if (GetWeather(flow) == 1) {
            allyMonId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
            if (IsAllyMonID(monId, allyMonId)) {
                if (PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == 1) {
                    BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
                }
            }
        }
    }
}

void HandlerFlowerGiftSpecialDefense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 allyMonId;

    if (CheckFlowerGiftEnablePokemon(flow, monId)) {
        if (GetWeather(flow) == 1) {
            allyMonId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
            if (IsAllyMonID(monId, allyMonId)) {
                if (BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == MOVE_CATEGORY_SPECIAL) {
                    BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
                }
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersFlowerGift[] = {
    { BATTLE_EVENT_MEMBER_IN_COMPLETE, HandlerFlowerGiftMemberOnField },
    { BATTLE_EVENT_ROTATION_IN, HandlerFlowerGiftMemberOnField },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerFlowerGiftGotAbility },
    { BATTLE_EVENT_AFTER_WEATHER_CHANGE, HandlerFlowerGiftWeather },
    { BATTLE_EVENT_GASTRO_ACID_CONFIRMED, HandlerFlowerGiftAbilityOff },
    { BATTLE_EVENT_NOTIFY_AIR_LOCK, HandlerFlowerGiftAirLock },
    { BATTLE_EVENT_ACTION_END, HandlerFlowerGiftWeather },
    { BATTLE_EVENT_TURN_CHECK_DONE, HandlerFlowerGiftWeather },
    { BATTLE_EVENT_CHANGE_ABILITY_BEFORE, HandlerFlowerGiftAbilityChange },
    { BATTLE_EVENT_ATTACK_POWER, HandlerFlowerGiftPower },
    { BATTLE_EVENT_TARGET_DEFENSE, HandlerFlowerGiftSpecialDefense },
};

const BattleEventHandlerEntry *EventAddFlowerGift(u32 *priority) {
    *priority = NELEMS(sHandlersFlowerGift);
    return sHandlersFlowerGift;
}

void HandlerRivalry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *attacker;
    BattleMon *defender;
    u8 attackerGender;
    u8 defenderGender;
    u32 targetMonId;
    u32 multiplier;

    multiplier = 3;
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        attacker = GetBattleMon(flow, monId);
        targetMonId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        defender = GetBattleMon(flow, (u8)targetMonId);
        attackerGender = GetBattleMonStat(attacker, BATTLEMON_GENDER);
        defenderGender = GetBattleMonStat(defender, BATTLEMON_GENDER);
        if (attackerGender != GENDER_UNKNOWN && defenderGender != GENDER_UNKNOWN) {
            if (attackerGender == defenderGender) {
                BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(1.25));
                return;
            }
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, multiplier << 10);
        }
    }
}

static const BattleEventHandlerEntry sHandlersRivalry[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerRivalry },
};

const BattleEventHandlerEntry *EventAddRivalry(u32 *priority) {
    *priority = NELEMS(sHandlersRivalry);
    return sHandlersRivalry;
}

void HandlerTechnician(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_POWER) <= 0x3c) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(1.5));
        }
    }
}

static const BattleEventHandlerEntry sHandlersTechnician[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerTechnician },
};

const BattleEventHandlerEntry *EventAddTechnician(u32 *priority) {
    *priority = NELEMS(sHandlersTechnician);
    return sHandlersTechnician;
}

void HandlerIronFist(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 7)) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(1.2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersIronFist[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerIronFist },
};

const BattleEventHandlerEntry *EventAddIronFist(u32 *priority) {
    *priority = NELEMS(sHandlersIronFist);
    return sHandlersIronFist;
}

void HandlerReckless(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        if (PML_MoveGetParam(move, MOVE_PARAM_RECOIL) || move == MOVE_JUMP_KICK || move == MOVE_HI_JUMP_KICK) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(1.2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersReckless[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerReckless },
};

const BattleEventHandlerEntry *EventAddReckless(u32 *priority) {
    *priority = NELEMS(sHandlersReckless);
    return sHandlersReckless;
}

void HandlerMarvelScale(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        mon = GetBattleMon(flow, monId);
        if (GetBattleMonStatus(mon)) {
            BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
            if (BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == 1) {
                BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersMarvelScale[] = {
    { BATTLE_EVENT_TARGET_DEFENSE, HandlerMarvelScale },
};

const BattleEventHandlerEntry *EventAddMarvelScale(u32 *priority) {
    *priority = NELEMS(sHandlersMarvelScale);
    return sHandlersMarvelScale;
}

void HandlerSkillLink(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersSkillLink[] = {
    { BATTLE_EVENT_CHECK_MULTIHIT_HITS, HandlerSkillLink },
};

const BattleEventHandlerEntry *EventAddSkillLink(u32 *priority) {
    *priority = NELEMS(sHandlersSkillLink);
    return sHandlersSkillLink;
}

static const BattleEventHandlerEntry sHandlersHyperCutter[] = {
    { BATTLE_EVENT_CHECK_STAT_CHANGE, HandlerHyperCutterCheck },
    { BATTLE_EVENT_STAT_CHANGE_FAILED, HandlerHyperCutterGuard },
};

const BattleEventHandlerEntry *EventAddHyperCutter(u32 *priority) {
    *priority = NELEMS(sHandlersHyperCutter);
    return sHandlersHyperCutter;
}

void HandlerHyperCutterCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonStatDropGuardCheck(flow, monId, data, BATTLEMON_ATTACK_STAGE);
}

void HandlerHyperCutterGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonStatDropGuardFixed(flow, monId, data, 0xc9);
}

static const BattleEventHandlerEntry sHandlersKeenEye[] = {
    { BATTLE_EVENT_CHECK_STAT_CHANGE, HandlerKeenEyeCheck },
    { BATTLE_EVENT_STAT_CHANGE_FAILED, HandlerKeenEyeGuard },
};

const BattleEventHandlerEntry *EventAddKeenEye(u32 *priority) {
    *priority = NELEMS(sHandlersKeenEye);
    return sHandlersKeenEye;
}

void HandlerKeenEyeCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonStatDropGuardCheck(flow, monId, data, BATTLEMON_ACCURACY_STAGE);
}

void HandlerKeenEyeGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonStatDropGuardFixed(flow, monId, data, 0xcf);
}

static const BattleEventHandlerEntry sHandlersClearBody[] = {
    { BATTLE_EVENT_CHECK_STAT_CHANGE, HandlerClearBodyCheck },
    { BATTLE_EVENT_STAT_CHANGE_FAILED, HandlerClearBodyGuard },
};

const BattleEventHandlerEntry *EventAddClearBody(u32 *priority) {
    *priority = NELEMS(sHandlersClearBody);
    return sHandlersClearBody;
}

void HandlerClearBodyCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonStatDropGuardCheck(flow, monId, data, MOVE_STAT_CHANGE_MULTI);
}

void HandlerClearBodyGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonStatDropGuardFixed(flow, monId, data, 0xc6);
}

void CommonStatDropGuardCheck(BattleServerFlow *flow, u32 monId, u32 *result, u32 stat) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) != monId) {
            if (stat == MOVE_STAT_CHANGE_MULTI || BattleEventVar_GetValue(BATTLE_EVAR_STAT) == stat) {
                if ((s32)BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT) < 0) {
                    *result = BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
                }
            }
        }
    }
}

void CommonStatDropGuardFixed(BattleServerFlow *flow, u32 monId, u32 *result, u16 message) {
    u32 serial;
    BattleHandlerMessageParam *data;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && result[0]) {
        serial = BattleEventVar_GetValue(BATTLE_EVAR_STAT_CHANGE_SERIAL);
        if (serial == 0 || result[1] != serial) {
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            data = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&data->string, 2, message);
            BattleHandler_AddArg(&data->string, monId);
            BattleHandler_PopWork(flow, data);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
            result[1] = serial;
        }
        result[0] = 0;
    }
}

void HandlerSimple(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_AMOUNT, BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT) << 1);
    }
}

static const BattleEventHandlerEntry sHandlersSimple[] = {
    { BATTLE_EVENT_STAT_CHANGE_VALUE, HandlerSimple },
};

const BattleEventHandlerEntry *EventAddSimple(u32 *priority) {
    *priority = NELEMS(sHandlersSimple);
    return sHandlersSimple;
}

void HandlerLeafGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 condition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (GetWeather(flow) == 1) {
            condition = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION);
            if (IsBasicStatus(condition) || condition == CONDITION_YAWN) {
                *data = BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
            }
        }
    }
}

void HandlerLeafGuardYawnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (GetWeather(flow) == 1) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
        }
    }
}

static const BattleEventHandlerEntry sHandlersLeafGuard[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL, HandlerLeafGuard },
    { BATTLE_EVENT_ADD_CONDITION_FAILED, HandlerAddStatusFailedCommon },
    { BATTLE_EVENT_CHECK_SLEEP_PREVENTED, HandlerLeafGuardYawnCheck },
};

const BattleEventHandlerEntry *EventAddLeafGuard(u32 *priority) {
    *priority = NELEMS(sHandlersLeafGuard);
    return sHandlersLeafGuard;
}

void HandlerLimberStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    *data = HandlerCommonGuardStatus(flow, monId, 1);
}

void HandlerLimberCureStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatus(flow, monId, 1);
}

void HandlerLimberActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatusCore(flow, monId, 1);
}

static const BattleEventHandlerEntry sHandlersLimber[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL, HandlerLimberStatus },
    { BATTLE_EVENT_ADD_CONDITION_FAILED, HandlerAddStatusFailedCommon },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerLimberCureStatus },
    { BATTLE_EVENT_MEMBER_IN, HandlerLimberCureStatus },
    { BATTLE_EVENT_ACTION_END, HandlerLimberActionEnd },
};

const BattleEventHandlerEntry *EventAddLimber(u32 *priority) {
    *priority = NELEMS(sHandlersLimber);
    return sHandlersLimber;
}

void HandlerInsomniaStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    *data = HandlerCommonGuardStatus(flow, monId, 2);
    if (!*data) {
        *data = HandlerCommonGuardStatus(flow, monId, 0xe);
    }
}

void HandlerInsomniaWake(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatus(flow, monId, 2);
}

void HandlerInsomniaActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatusCore(flow, monId, 2);
}

void HandlerInsomniaYawnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersInsomnia[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL, HandlerInsomniaStatus },
    { BATTLE_EVENT_CHECK_SLEEP_PREVENTED, HandlerInsomniaYawnCheck },
    { BATTLE_EVENT_ADD_CONDITION_FAILED, HandlerAddStatusFailedCommon },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerInsomniaWake },
    { BATTLE_EVENT_MEMBER_IN, HandlerInsomniaWake },
    { BATTLE_EVENT_ACTION_END, HandlerInsomniaActionEnd },
};

const BattleEventHandlerEntry *EventAddInsomnia(u32 *priority) {
    *priority = NELEMS(sHandlersInsomnia);
    return sHandlersInsomnia;
}

void HandlerMagmaArmorStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    *data = HandlerCommonGuardStatus(flow, monId, 3);
}

void HandlerMagmaArmorCureStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatus(flow, monId, 3);
}

void HandlerMagmaArmorActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatusCore(flow, monId, 3);
}

static const BattleEventHandlerEntry sHandlersMagmaArmor[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL, HandlerMagmaArmorStatus },
    { BATTLE_EVENT_ADD_CONDITION_FAILED, HandlerAddStatusFailedCommon },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerMagmaArmorCureStatus },
    { BATTLE_EVENT_MEMBER_IN, HandlerMagmaArmorCureStatus },
    { BATTLE_EVENT_ACTION_END, HandlerMagmaArmorActionEnd },
};

const BattleEventHandlerEntry *EventAddMagmaArmor(u32 *priority) {
    *priority = NELEMS(sHandlersMagmaArmor);
    return sHandlersMagmaArmor;
}

void HandlerImmunity(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    *data = HandlerCommonGuardStatus(flow, monId, 5);
}

void HandlerImmunityCureStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatus(flow, monId, 5);
}

void HandlerImmunityActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatusCore(flow, monId, 5);
}

static const BattleEventHandlerEntry sHandlersImmunity[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL, HandlerImmunity },
    { BATTLE_EVENT_ADD_CONDITION_FAILED, HandlerAddStatusFailedCommon },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerImmunityCureStatus },
    { BATTLE_EVENT_MEMBER_IN, HandlerImmunityCureStatus },
    { BATTLE_EVENT_ACTION_END, HandlerImmunityActionEnd },
};

const BattleEventHandlerEntry *EventAddImmunity(u32 *priority) {
    *priority = NELEMS(sHandlersImmunity);
    return sHandlersImmunity;
}

void HandlerWaterVeil(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    *data = HandlerCommonGuardStatus(flow, monId, 4);
}

void HandlerWaterVeilCureStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatus(flow, monId, 4);
}

void HandlerWaterVeilActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatusCore(flow, monId, 4);
}

static const BattleEventHandlerEntry sHandlersWaterVeil[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL, HandlerWaterVeil },
    { BATTLE_EVENT_ADD_CONDITION_FAILED, HandlerAddStatusFailedCommon },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerWaterVeilCureStatus },
    { BATTLE_EVENT_MEMBER_IN, HandlerWaterVeilCureStatus },
    { BATTLE_EVENT_ACTION_END, HandlerWaterVeilActionEnd },
};

const BattleEventHandlerEntry *EventAddWaterVeil(u32 *priority) {
    *priority = NELEMS(sHandlersWaterVeil);
    return sHandlersWaterVeil;
}

void HandlerOwnTempoStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    *data = HandlerCommonGuardStatus(flow, monId, 6);
}

void HandlerOwnTempoAddStatusFailed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAddStatusFailed(item, flow, monId, data, 0x165);
}

void HandlerOwnTempoCureStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatus(flow, monId, 6);
}

void HandlerOwnTempoActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatusCore(flow, monId, 6);
}

static const BattleEventHandlerEntry sHandlersOwnTempo[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL, HandlerOwnTempoStatus },
    { BATTLE_EVENT_ADD_CONDITION_FAILED, HandlerOwnTempoAddStatusFailed },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerOwnTempoCureStatus },
    { BATTLE_EVENT_ACTION_END, HandlerOwnTempoActionEnd },
};

const BattleEventHandlerEntry *EventAddOwnTempo(u32 *priority) {
    *priority = NELEMS(sHandlersOwnTempo);
    return sHandlersOwnTempo;
}

void HandlerOblivious(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    *data = HandlerCommonGuardStatus(flow, monId, 7);
}

void HandlerObliviousCureStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatus(flow, monId, 7);
}

void HandlerObliviousActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAbilityCureStatusCore(flow, monId, 7);
}

void HandlerObliviousNoEffectCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if ((u16)BattleEventVar_GetValue(BATTLE_EVAR_MOVE) == MOVE_CAPTIVATE) {
            if (BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1)) {
                BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
                BattleHandler_StringSetup(&param->string, 2, 0xd2);
                BattleHandler_AddArg(&param->string, monId);
                BattleHandler_PopWork(flow, param);
                BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersOblivious[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL, HandlerOblivious },
    { BATTLE_EVENT_ADD_CONDITION_FAILED, HandlerAddStatusFailedCommon },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerObliviousCureStatus },
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerObliviousNoEffectCheck },
    { BATTLE_EVENT_ACTION_END, HandlerObliviousActionEnd },
};

const BattleEventHandlerEntry *EventAddOblivious(u32 *priority) {
    *priority = NELEMS(sHandlersOblivious);
    return sHandlersOblivious;
}

BOOL HandlerCommonGuardStatus(BattleServerFlow *flow, u32 monId, u32 status) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_CONDITION) == status) {
            return BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
        }
    }
    return FALSE;
}

void CommonAddStatusFailed(BattleEventItem *item, BattleServerFlow *flow, u32 monId, u32 *result, u16 message) {
    BattleHandlerMessageParam *data;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (*result == 1) {
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            data = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&data->string, 2, message);
            BattleHandler_AddArg(&data->string, monId);
            BattleHandler_PopWork(flow, data);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
            *result = 0;
        }
    }
}

void HandlerAddStatusFailedCommon(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonAddStatusFailed(item, flow, monId, data, 0xd2);
}

void CommonAbilityCureStatus(BattleServerFlow *flow, u8 monId, u32 status) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        CommonAbilityCureStatusCore(flow, monId, status);
    }
}

void CommonAbilityCureStatusCore(BattleServerFlow *flow, u8 monId, u32 status) {
    BattleMon *mon;
    BattleHandlerCureConditionParam *data;

    mon = GetBattleMon(flow, monId);
    if (CheckCondition(mon, status)) {
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
        data = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
        data->condition = status;
        data->count = 1;
        data->monIds[0] = monId;
        BattleHandler_PopWork(flow, data);
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
    }
}

void HandlerDrizzle(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonWeatherChangeAbility(flow, monId, 2);
}

static const BattleEventHandlerEntry sHandlersDrizzle[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerDrizzle },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerDrizzle },
};

const BattleEventHandlerEntry *EventAddDrizzle(u32 *priority) {
    *priority = NELEMS(sHandlersDrizzle);
    return sHandlersDrizzle;
}

void HandlerDrought(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonWeatherChangeAbility(flow, monId, 1);
}

static const BattleEventHandlerEntry sHandlersDrought[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerDrought },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerDrought },
};

const BattleEventHandlerEntry *EventAddDrought(u32 *priority) {
    *priority = NELEMS(sHandlersDrought);
    return sHandlersDrought;
}

void HandlerSandStream(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonWeatherChangeAbility(flow, monId, 4);
}

static const BattleEventHandlerEntry sHandlersSandStream[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerSandStream },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerSandStream },
};

const BattleEventHandlerEntry *EventAddSandStream(u32 *priority) {
    *priority = NELEMS(sHandlersSandStream);
    return sHandlersSandStream;
}

void HandlerSnowWarning(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonWeatherChangeAbility(flow, monId, 3);
}

static const BattleEventHandlerEntry sHandlersSnowWarning[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerSnowWarning },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerSnowWarning },
};

const BattleEventHandlerEntry *EventAddSnowWarning(u32 *priority) {
    *priority = NELEMS(sHandlersSnowWarning);
    return sHandlersSnowWarning;
}

void CommonWeatherChangeAbility(BattleServerFlow *flow, u32 monId, u32 weather) {
    BattleHandlerChangeWeatherParam *data;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        data = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_WEATHER, monId);
        data->popup = 1;
        data->weather = weather;
        data->duration = 0xff;
        BattleHandler_PopWork(flow, data);
    }
}

void HandlerAirLockMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerChangeWeatherParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_WEATHER, monId);
        param->popup = 1;
        param->weather = 0;
        param->notifyAirLock = 1;
        BattleHandler_StringSetup(&param->string, 1, 0x5e);
        BattleHandler_PopWork(flow, param);
    }
}

void HandlerAirLockChangeWeather(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
}

static const BattleEventHandlerEntry sHandlersAirLock[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerAirLockMemberIn },
    { BATTLE_EVENT_GET_WEATHER, HandlerAirLockChangeWeather },
};

const BattleEventHandlerEntry *EventAddAirLock(u32 *priority) {
    *priority = NELEMS(sHandlersAirLock);
    return sHandlersAirLock;
}

void HandlerIceBody(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonWeatherRecoveryAbility(flow, monId, 3);
}

static const BattleEventHandlerEntry sHandlersIceBody[] = {
    { BATTLE_EVENT_CHECK_WEATHER_DAMAGE, HandlerIceBody },
};

const BattleEventHandlerEntry *EventAddIceBody(u32 *priority) {
    *priority = NELEMS(sHandlersIceBody);
    return sHandlersIceBody;
}

void HandlerRainDish(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonWeatherRecoveryAbility(flow, monId, 2);
}

static const BattleEventHandlerEntry sHandlersRainDish[] = {
    { BATTLE_EVENT_CHECK_WEATHER_DAMAGE, HandlerRainDish },
};

const BattleEventHandlerEntry *EventAddRainDish(u32 *priority) {
    *priority = NELEMS(sHandlersRainDish);
    return sHandlersRainDish;
}

void CommonWeatherRecoveryAbility(BattleServerFlow *flow, u8 monId, u32 weather) {
    BattleMon *mon;
    BattleHandlerRecoverHPParam *data;

    if (BattleEventVar_GetValue(BATTLE_EVAR_WEATHER) == weather) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
            mon = GetBattleMon(flow, monId);
            data = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
            data->popup = 1;
            data->targetIndex = monId;
            data->amount = DivideMaxHPZeroCheck(mon, 0x10);
            BattleHandler_PopWork(flow, data);
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
        }
    }
}

void HandlerSolarPowerWeather(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    BattleHandlerDamageParam *param;
    u16 amount;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_WEATHER) == 1) {
            mon = GetBattleMon(flow, monId);
            amount = DivideMaxHPZeroCheck(mon, 8);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
            param->targetIndex = monId;
            param->amount = amount;
            BattleHandler_PopWork(flow, param);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
        }
    }
}

void HandlerSolarPowerPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (GetWeather(flow) == 1) {
            if (PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == MOVE_CATEGORY_SPECIAL) {
                BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersSolarPower[] = {
    { BATTLE_EVENT_CHECK_WEATHER_DAMAGE, HandlerSolarPowerWeather },
    { BATTLE_EVENT_ATTACK_POWER, HandlerSolarPowerPower },
};

const BattleEventHandlerEntry *EventAddSolarPower(u32 *priority) {
    *priority = NELEMS(sHandlersSolarPower);
    return sHandlersSolarPower;
}

void HandlerShieldDustStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) != monId) {
            if (BattleEventVar_GetValue(BATTLE_EVAR_CONDITION) != CONDITION_BIND) {
                BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
            }
        }
    }
}

void HandlerShieldDustRank(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) != monId) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
        }
    }
}

void HandlerShieldDustShrink(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

void HandlerShieldDustGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_EFFECT_BLOCKED_FLAG, 1);
    }
}

void HandlerShieldDustGuardHitEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (IsEventTargetMon(monId)) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_TARGET_COUNT) == 1) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_EFFECT_BLOCKED_FLAG, 1);
        }
    }
}

static const BattleEventHandlerEntry sHandlersShieldDust[] = {
    { BATTLE_EVENT_CHECK_MOVE_ADD_CONDITION, HandlerShieldDustStatus },
    { BATTLE_EVENT_STAT_CHANGE_CHANCE, HandlerShieldDustRank },
    { BATTLE_EVENT_CHECK_FLINCH, HandlerShieldDustShrink },
    { BATTLE_EVENT_DAMAGE_REACTION_PRE, HandlerShieldDustGuard },
    { 0x82, HandlerShieldDustGuardHitEnd },
};

const BattleEventHandlerEntry *EventAddShieldDust(u32 *priority) {
    *priority = NELEMS(sHandlersShieldDust);
    return sHandlersShieldDust;
}

void HandlerSereneGrace(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 chance;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        chance = BattleEventVar_GetValue(BATTLE_EVAR_CHANCE);
        chance = (u16)(chance << 1);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CHANCE, chance);
    }
}

void HandlerSereneGraceShrink(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(0x45, 1);
    }
}

static const BattleEventHandlerEntry sHandlersSereneGrace[] = {
    { BATTLE_EVENT_CHECK_MOVE_ADD_CONDITION, HandlerSereneGrace },
    { BATTLE_EVENT_STAT_CHANGE_CHANCE, HandlerSereneGrace },
    { BATTLE_EVENT_GET_FLINCH_CHANCE, HandlerSereneGraceShrink },
};

const BattleEventHandlerEntry *EventAddSereneGrace(u32 *priority) {
    *priority = NELEMS(sHandlersSereneGrace);
    return sHandlersSereneGrace;
}

void HandlerHydration(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    BattleHandlerCureConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (GetWeather(flow) == BTL_WEATHER_RAIN) {
            mon = GetBattleMon(flow, monId);
            if (GetBattleMonStatus(mon)) {
                BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
                param->condition = CONDITION_ANY_STATUS;
                param->monIds[0] = monId;
                param->count = 1;
                param->checkFainted = 1;
                BattleHandler_PopWork(flow, param);
                BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersHydration[] = {
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerHydration },
};

const BattleEventHandlerEntry *EventAddHydration(u32 *priority) {
    *priority = NELEMS(sHandlersHydration);
    return sHandlersHydration;
}

void HandlerShedSkin(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    BattleHandlerCureConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (GetBattleMonStatus(mon)) {
            if (AbilityEvent_RollEffectChance(flow, 0x21)) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
                param->popup = 1;
                param->checkFainted = 1;
                param->condition = CONDITION_ANY_STATUS;
                param->monIds[0] = monId;
                param->count = 1;
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersShedSkin[] = {
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerShedSkin },
};

const BattleEventHandlerEntry *EventAddShedSkin(u32 *priority) {
    *priority = NELEMS(sHandlersShedSkin);
    return sHandlersShedSkin;
}

void HandlerPoisonHeal(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    BattleHandlerRecoverHPParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_CONDITION) == CONDITION_POISON) {
            mon = GetBattleMon(flow, monId);
            BattleEventVar_RewriteValue(BATTLE_EVAR_DAMAGE, 0);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
            param->amount = DivideMaxHPZeroCheck(mon, 8);
            param->targetIndex = monId;
            param->popup = 1;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersPoisonHeal[] = {
    { BATTLE_EVENT_CONDITION_DAMAGE, HandlerPoisonHeal },
};

const BattleEventHandlerEntry *EventAddPoisonHeal(u32 *priority) {
    *priority = NELEMS(sHandlersPoisonHeal);
    return sHandlersPoisonHeal;
}

void HandlerBattleArmor(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersBattleArmor[] = {
    { BATTLE_EVENT_CHECK_CRITICAL, HandlerBattleArmor },
};

const BattleEventHandlerEntry *EventAddBattleArmor(u32 *priority) {
    *priority = NELEMS(sHandlersBattleArmor);
    return sHandlersBattleArmor;
}

void HandlerSuperLuck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 level;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        level = BattleEventVar_GetValue(BATTLE_EVAR_CRITICAL_STAGE);
        level = (u8)(level + 1);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CRITICAL_STAGE, level);
    }
}

static const BattleEventHandlerEntry sHandlersSuperLuck[] = {
    { BATTLE_EVENT_CHECK_CRITICAL, HandlerSuperLuck },
};

const BattleEventHandlerEntry *EventAddSuperLuck(u32 *priority) {
    *priority = NELEMS(sHandlersSuperLuck);
    return sHandlersSuperLuck;
}

void HandlerAngerPoint(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    BattleHandlerStatChangeParam *param;
    s32 amount;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0) {
            if (BattleEventVar_GetValue(0x45) != 0) {
                mon = GetBattleMon(flow, monId);
                if (BattleMon_GetStatRaiseRoom(mon, 1) > 0) {
                    param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
                    param->stat = 1;
                    amount = BattleMon_GetStatRaiseRoom(mon, 1);
                    param->change = amount;
                    param->showFail = 1;
                    param->count = 1;
                    param->monIds[0] = monId;
                    param->flag = 1;
                    param->popup = 1;
                    BattleHandler_StringSetup(&param->string, 2, 0x1e1);
                    BattleHandler_AddArg(&param->string, monId);
                    BattleHandler_PopWork(flow, param);
                }
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersAngerPoint[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerAngerPoint },
};

const BattleEventHandlerEntry *EventAddAngerPoint(u32 *priority) {
    *priority = NELEMS(sHandlersAngerPoint);
    return sHandlersAngerPoint;
}

void HandlerPoisonPoint(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleCondition condition;

    condition = BattleCalculation_MakeStatusCondition(5);
    CommonContactStatusAbility(flow, monId, 5, condition, 0x1e);
}

// Function name from swan.
static const BattleEventHandlerEntry sHandlersPoisonPoint[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerPoisonPoint },
};

const BattleEventHandlerEntry *EventAddPoisonPoint(u32 *priority) {
    *priority = NELEMS(sHandlersPoisonPoint);
    return sHandlersPoisonPoint;
}

void HandlerStatic(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleCondition condition;

    condition = BattleCalculation_MakeStatusCondition(1);
    CommonContactStatusAbility(flow, monId, 1, condition, 0x1e);
}

// Function name from swan.
static const BattleEventHandlerEntry sHandlersStatic[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerStatic },
};

const BattleEventHandlerEntry *EventAddStatic(u32 *priority) {
    *priority = NELEMS(sHandlersStatic);
    return sHandlersStatic;
}

void HandlerFlameBody(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleCondition condition;

    condition = BattleCalculation_MakeStatusCondition(4);
    CommonContactStatusAbility(flow, monId, 4, condition, 0x1e);
}

// Function name from swan.
static const BattleEventHandlerEntry sHandlersFlameBody[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerFlameBody },
};

const BattleEventHandlerEntry *EventAddFlameBody(u32 *priority) {
    *priority = NELEMS(sHandlersFlameBody);
    return sHandlersFlameBody;
}

void HandlerCuteCharm(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    BattleMon *attacker;
    u8 sex;
    u8 attackerSex;
    BattleCondition condition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 && !BattleServerFlow_CheckMatchup(flow)) {
        mon = GetBattleMon(flow, monId);
        attacker = GetBattleMon(flow, (u8)BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER));
        sex = GetBattleMonStat(mon, BATTLEMON_GENDER);
        attackerSex = GetBattleMonStat(attacker, BATTLEMON_GENDER);
        if (sex != GENDER_UNKNOWN && attackerSex != GENDER_UNKNOWN && sex != attackerSex) {
            BattleCalculation_MakeDefaultCondition(7, mon, &condition);
            CommonContactStatusAbility(flow, monId, 7, condition, 30);
        }
    }
}

static const BattleEventHandlerEntry sHandlersCuteCharm[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerCuteCharm },
};

const BattleEventHandlerEntry *EventAddCuteCharm(u32 *priority) {
    *priority = NELEMS(sHandlersCuteCharm);
    return sHandlersCuteCharm;
}

void HandlerEffectSpore(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 rand;
    u32 status;
    BattleCondition condition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0) {
        rand = BattleRandom(30);
        if (rand > 20) {
            status = 5;
        } else if (rand > 10) {
            status = 1;
        } else {
            status = 2;
        }
        condition = BattleCalculation_MakeStatusCondition(status);
        CommonContactStatusAbility(flow, monId, status, condition, 30);
    }
}

static const BattleEventHandlerEntry sHandlersEffectSpore[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerEffectSpore },
};

const BattleEventHandlerEntry *EventAddEffectSpore(u32 *priority) {
    *priority = NELEMS(sHandlersEffectSpore);
    return sHandlersEffectSpore;
}

void CommonContactStatusAbility(BattleServerFlow *flow, u32 monId, u32 status, BattleCondition condition, u8 chance) {
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0) {
        if (getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 0) && AbilityEvent_RollEffectChance(flow, chance)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            param->popup = 1;
            param->condition = status;
            param->value = condition;
            param->showFail = 0;
            param->targetIndex = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
            BattleHandler_PopWork(flow, param);
        }
    }
}

void HandlerRoughSkin(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 attackerId;
    BattleMon *attacker;
    BattleHandlerDamageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0) {
        if (getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 0)) {
            attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
            attacker = GetBattleMon(flow, attackerId);
            if (!IsFainted(attacker)) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
                param->popup = 1;
                param->targetIndex = attackerId;
                param->amount = DivideMaxHPZeroCheck(attacker, 8);
                BattleHandler_StringSetup(&param->string, 2, 0x1ae);
                BattleHandler_AddArg(&param->string, attackerId);
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersRoughSkin[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerRoughSkin },
};

const BattleEventHandlerEntry *EventAddRoughSkin(u32 *priority) {
    *priority = NELEMS(sHandlersRoughSkin);
    return sHandlersRoughSkin;
}

void HandlerAftermath(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 attackerId;
    BattleMon *attacker;
    BattleHandlerDamageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId && IsFainted(GetBattleMon(flow, monId))) {
        if (getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 0)) {
            attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
            attacker = GetBattleMon(flow, attackerId);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
            param->popup = 1;
            param->targetIndex = attackerId;
            param->amount = DivideMaxHPZeroCheck(attacker, 4);
            param->checkSemi = 1;
            BattleHandler_StringSetup(&param->string, 2, 0x192);
            BattleHandler_AddArg(&param->string, attackerId);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersAftermath[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerAftermath },
};

const BattleEventHandlerEntry *EventAddAftermath(u32 *priority) {
    *priority = NELEMS(sHandlersAftermath);
    return sHandlersAftermath;
}

void HandlerColorChange(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    u8 type;
    BattleHandlerChangeTypeParam *param;

    if (IsEventTargetMon(monId) && !BattleServerFlow_CheckMatchup(flow)) {
        mon = GetBattleMon(flow, monId);
        if (!IsFainted(mon)) {
            type = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE);
            if (type != TYPE_NULL && !DoesMonHaveType(mon, type)) {
                BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_TYPE, monId);
                param->type = PokemonTypePair_MakeMonotype(type);
                param->monIndex = monId;
                BattleHandler_PopWork(flow, param);
                BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersColorChange[] = {
    { 0x83, HandlerColorChange },
};

const BattleEventHandlerEntry *EventAddColorChange(u32 *priority) {
    *priority = NELEMS(sHandlersColorChange);
    return sHandlersColorChange;
}

void HandlerSynchronize(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleConditionCont cont;
    u8 attackerId;
    BattleMon *mon;
    BattleHandlerAddConditionParam *param;
    u32 status;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        status = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION);
        if (status == CONDITION_POISON || status == CONDITION_PARALYSIS || status == CONDITION_BURN) {
            attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
            if (attackerId != BATTLE_POSITION_POKEMON_NO_MON && attackerId != monId) {
                mon = GetBattleMon(flow, monId);
                cont.raw = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION_PARAM);
                BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
                param->targetIndex = attackerId;
                param->condition = status;
                if (status == CONDITION_POISON && Condition_IsBadlyPoisoned(cont)) {
                    param->value = cont;
                } else {
                    BattleCalculation_MakeDefaultCondition(status, mon, &param->value);
                }
                param->showFail = 1;
                BattleHandler_PopWork(flow, param);
                BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersSynchronize[] = {
    { BATTLE_EVENT_CONDITION_CONFIRMED, HandlerSynchronize },
};

const BattleEventHandlerEntry *EventAddSynchronize(u32 *priority) {
    *priority = NELEMS(sHandlersSynchronize);
    return sHandlersSynchronize;
}

void HandlerRockHead(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersRockHead[] = {
    { BATTLE_EVENT_CALCULATION_RECOIL, HandlerRockHead },
};

const BattleEventHandlerEntry *EventAddRockHead(u32 *priority) {
    *priority = NELEMS(sHandlersRockHead);
    return sHandlersRockHead;
}

void HandlerNormalize(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE_TYPE, 0);
    }
}

static const BattleEventHandlerEntry sHandlersNormalize[] = {
    { BATTLE_EVENT_GET_MOVE_PARAM, HandlerNormalize },
};

const BattleEventHandlerEntry *EventAddNormalize(u32 *priority) {
    *priority = NELEMS(sHandlersNormalize);
    return sHandlersNormalize;
}

static const BattleEventHandlerEntry sHandlersTrace[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerTrace },
};

const BattleEventHandlerEntry *EventAddTrace(u32 *priority) {
    *priority = NELEMS(sHandlersTrace);
    return sHandlersTrace;
}

void HandlerTrace(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 enteringId;
    u32 targetId;
    u32 ability;
    u8 pos;
    u8 myPosition;
    u32 count;
    u8 numberCandidates;
    u8 i;
    BattleMon *mon;
    u8 mons[5];
    u8 candidates[3];

    enteringId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    targetId = BATTLE_MONID_NONE;
    ability = 0;
    if (enteringId == monId) {
        myPosition = BattleServerFlow_GetMonBattlePosition(flow, monId);
        count = HandlerGetAlivePartyCount(flow, myPosition | 0x100, mons);
        numberCandidates = 0;
        for (i = 0; i < count; i++) {
            if (!IsTraceExcludedAbility(GetBattleMonStat(GetBattleMon(flow, mons[i]), BATTLEMON_ABILITY))) {
                candidates[numberCandidates++] = mons[i];
            }
        }
        if (numberCandidates != 0) {
            i = (numberCandidates == 1) ? 0 : BattleRandom(numberCandidates);
            mon = GetBattleMon(flow, candidates[i]);
            ability = GetBattleMonStat(mon, BATTLEMON_ABILITY);
            targetId = GetMonID(mon);
        } else {
            data[0] = 1;
        }
    } else if (!IsAllyMonID(enteringId, monId) && data[0] == 1) {
        pos = BattleServerFlow_MonIDToPosition(flow, enteringId);
        myPosition = BattleServerFlow_GetMonBattlePosition(flow, monId);
        if (pos != BATTLE_POSITION_NONE &&
            (BattleServerFlow_GetBattleStyle(flow) != BTL_STYLE_TRIPLE || IsAdjacentOpponent(myPosition, pos))) {
            count = GetBattleMonStat(GetBattleMon(flow, enteringId), BATTLEMON_ABILITY);
            if (!IsTraceExcludedAbility(count)) {
                ability = count;
                targetId = enteringId;
            }
        }
    }
    if (ability != 0 && monId != BATTLE_POSITION_POKEMON_NO_MON) {
        BattleHandlerAbilityChangeParam *param;

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ABILITY_CHANGE, monId);
        param->targetIndex = monId;
        param->ability = ability;
        param->announce = 1;
        param->popup = 1;
        BattleHandler_StringSetup(&param->string, 2, 0x17d);
        BattleHandler_AddArg(&param->string, targetId);
        BattleHandler_AddArg(&param->string, param->ability);
        BattleHandler_PopWork(flow, param);
    }
}

void HandlerNaturalCure(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerCureConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
        param->condition = CONDITION_ANY_STATUS;
        param->count = 1;
        param->monIds[0] = monId;
        param->useString = 1;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersNaturalCure[] = {
    { BATTLE_EVENT_SWITCH_OUT, HandlerNaturalCure },
};

const BattleEventHandlerEntry *EventAddNaturalCure(u32 *priority) {
    *priority = NELEMS(sHandlersNaturalCure);
    return sHandlersNaturalCure;
}

void HandlerDownload(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 count;
    u16 defense;
    u16 specialDefense;
    u8 i;
    BattleMon *mon;
    u32 stat;
    BattleHandlerStatChangeParam *param;
    u8 mons[4];

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        count = BattleServerFlow_GetOpposingMonIDs(flow, monId, mons);
        if (count != 0) {
            defense = 0;
            specialDefense = 0;
            for (i = 0; i < count; i++) {
                mon = GetBattleMon(flow, mons[i]);
                defense += (u16)GetBattleMonStat(mon, BATTLEMON_DEFENSE);
                specialDefense += (u16)GetBattleMonStat(mon, BATTLEMON_SP_DEFENSE);
            }
            if (defense >= specialDefense) {
                stat = 3;
            } else {
                stat = 1;
            }
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            param->popup = 1;
            param->count = 1;
            param->monIds[0] = monId;
            param->stat = stat;
            param->change = 1;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersDownload[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerDownload },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerDownload },
};

const BattleEventHandlerEntry *EventAddDownload(u32 *priority) {
    *priority = NELEMS(sHandlersDownload);
    return sHandlersDownload;
}

void HandlerForewarn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    ForewarnEntry *entries;
    u8 count;
    u8 moveCount;
    u8 i;
    u8 j;
    u16 move;
    u8 numberEntries;
    u32 best;
    u32 power;
    BattleHandlerMessageParam *param;
    u8 mons[4];

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        count = BattleServerFlow_GetOpposingMonIDs(flow, monId, mons);
        best = 0;
        numberEntries = 0;
        entries = (ForewarnEntry *)BattleServerFlow_GetHandlerWork(flow, 0xc);
        for (i = 0; i < count; i++) {
            mon = GetBattleMon(flow, mons[i]);
            moveCount = GetBattleMonMoveCount(mon);
            for (j = 0; j < moveCount; j++) {
                move = MoveGetID(mon, j);
                if (PML_MoveGetCategory(move) != 0) {
                    power = (u8)PML_MoveGetBasePower(move);
                    if (power == 1) {
                        if (PML_MoveGetQuality(move) == MOVE_QUALITY_OHKO) {
                            power = 150;
                        } else if (move == MOVE_COUNTER || move == MOVE_MIRROR_COAT || move == MOVE_METAL_BURST) {
                            power = 120;
                        } else {
                            power = 80;
                        }
                    }
                } else {
                    power = 1;
                }
                if (power >= best) {
                    if (power > best) {
                        best = power;
                        numberEntries = 0;
                    }
                    entries[numberEntries].monId = GetMonID(mon);
                    entries[numberEntries].move = move;
                    numberEntries++;
                }
            }
        }
        if (numberEntries != 0) {
            i = BattleRandom(numberEntries);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&param->string, 2, 0x1b1);
            BattleHandler_AddArg(&param->string, entries[i].monId);
            BattleHandler_AddArg(&param->string, entries[i].move);
            BattleHandler_PopWork(flow, param);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
        }
    }
}

static const BattleEventHandlerEntry sHandlersForewarn[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerForewarn },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerForewarn },
};

const BattleEventHandlerEntry *EventAddForewarn(u32 *priority) {
    *priority = NELEMS(sHandlersForewarn);
    return sHandlersForewarn;
}

void HandlerAnticipation(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 count;
    BattleMon *mon;
    u8 i;
    BattleHandlerMessageParam *param;
    u8 mons[4];

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        count = BattleServerFlow_GetOpposingMonIDs(flow, monId, mons);
        mon = GetBattleMon(flow, monId);
        for (i = 0; i < count; i++) {
            if (CheckAnticipationMon(mon, GetBattleMon(flow, mons[i]))) {
                break;
            }
        }
        if (i != count) {
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&param->string, 2, 0x1b4);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_PopWork(flow, param);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
        }
    }
}

BOOL CheckAnticipationMon(BattleMon *mon, BattleMon *opponent) {
    PokemonTypePair types;
    u32 moveCount;
    u8 i;
    u16 move;

    types = GetPokemonType(mon);
    moveCount = GetBattleMonMoveCount(opponent);
    for (i = 0; i < moveCount; i++) {
        move = MoveGetID(opponent, i);
        if (PML_MoveGetQuality(move) == MOVE_QUALITY_OHKO) {
            return TRUE;
        }
        if (PML_MoveIsDamaging(move) && BattleCalculation_GetTypePairEffectiveness(PML_MoveGetType(move), types) > 3) {
            return TRUE;
        }
    }
    return FALSE;
}

static const BattleEventHandlerEntry sHandlersAnticipation[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerAnticipation },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerAnticipation },
};

const BattleEventHandlerEntry *EventAddAnticipation(u32 *priority) {
    *priority = NELEMS(sHandlersAnticipation);
    return sHandlersAnticipation;
}

void HandlerFrisk(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 count;
    u8 numberItems;
    u8 i;
    BattleMon *mon;
    BattleHandlerMessageParam *param;
    u16 items[4];
    u8 mons[4];

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        count = BattleServerFlow_GetOpposingMonIDs(flow, monId, mons);
        numberItems = 0;
        for (i = 0; i < count; i++) {
            mon = GetBattleMon(flow, mons[i]);
            items[numberItems] = GetBattleMonHeldItem(mon);
            if (items[numberItems] != 0) {
                numberItems++;
            }
        }
        if (numberItems != 0) {
            i = BattleRandom(numberItems);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&param->string, 2, 0x1b7);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_AddArg(&param->string, items[i]);
            BattleHandler_PopWork(flow, param);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
        }
    }
}

static const BattleEventHandlerEntry sHandlersFrisk[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerFrisk },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerFrisk },
};

const BattleEventHandlerEntry *EventAddFrisk(u32 *priority) {
    *priority = NELEMS(sHandlersFrisk);
    return sHandlersFrisk;
}

static const BattleEventHandlerEntry sHandlersSturdy[] = {
    { BATTLE_EVENT_CHECK_OHKO_HIT, HandlerSturdyOneshotCheck },
    { BATTLE_EVENT_CHECK_ENDURE, HandlerSturdyEndureCheck },
    { BATTLE_EVENT_ENDURE_USED, HandlerSturdySurvive },
};

const BattleEventHandlerEntry *EventAddSturdy(u32 *priority) {
    *priority = NELEMS(sHandlersSturdy);
    return sHandlersSturdy;
}

void HandlerSturdyOneshotCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1)) {
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&param->string, 2, 0xd2);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_PopWork(flow, param);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
        }
    }
}

void HandlerSturdyEndureCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (IsMonFullHP(GetBattleMon(flow, monId))) {
            *data = BattleEventVar_RewriteValue(BATTLE_EVAR_ENDURE_CAUSE, 4);
        } else {
            *data = 0;
        }
    }
}

void HandlerSturdySurvive(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (*data) {
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&param->string, 2, 0x202);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_PopWork(flow, param);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
            *data = 0;
        }
    }
}

void HandlerUnawareHitRank(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_EVASION_STAGE, 6);
    } else if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_ACCURACY_STAGE, 6);
    }
}

void HandlerUnawareAttackRank(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

void HandlerUnawareDefenseRank(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersUnaware[] = {
    { BATTLE_EVENT_CHECK_HIT, HandlerUnawareHitRank },
    { BATTLE_EVENT_DECIDE_ATTACK_STAT, HandlerUnawareAttackRank },
    { BATTLE_EVENT_DECIDE_DEFENSE_STAT, HandlerUnawareDefenseRank },
};

const BattleEventHandlerEntry *EventAddUnaware(u32 *priority) {
    *priority = NELEMS(sHandlersUnaware);
    return sHandlersUnaware;
}

void HandlerHeatproofPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == TYPE_FIRE) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(0.5));
        }
    }
}

void HandlerHeatproofStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    s32 damage;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_CONDITION) == CONDITION_BURN) {
            damage = BattleEventVar_GetValue(BATTLE_EVAR_DAMAGE);
            damage = BattleCalculation_AtLeast(damage / 2, 1);
            BattleEventVar_RewriteValue(BATTLE_EVAR_DAMAGE, damage);
        }
    }
}

static const BattleEventHandlerEntry sHandlersHeatproof[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerHeatproofPower },
    { BATTLE_EVENT_CONDITION_DAMAGE, HandlerHeatproofStatus },
};

const BattleEventHandlerEntry *EventAddHeatproof(u32 *priority) {
    *priority = NELEMS(sHandlersHeatproof);
    return sHandlersHeatproof;
}

BOOL CommonDamageRecoverCheck(BattleServerFlow *flow, u32 monId, u32 type) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) != monId) {
            if (BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == type) {
                return BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
            }
        }
    }
    return FALSE;
}

void CommonTypeRecoverHP(BattleServerFlow *flow, u8 monId, u32 divisor) {
    BattleMon *mon;
    BattleHandlerRecoverHPParam *data;
    BattleHandlerMessageParam *message;

    mon = GetBattleMon(flow, monId);
    if (!IsMonFullHP(mon)) {
        data = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
        data->targetIndex = monId;
        data->amount = DivideMaxHPZeroCheck(mon, divisor);
        data->popup = 1;
        BattleHandler_StringSetup(&data->string, 2, 0x183);
        BattleHandler_AddArg(&data->string, monId);
        BattleHandler_PopWork(flow, data);
    } else {
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0xd2);
        BattleHandler_AddArg(&message->string, monId);
        message->popup = 1;
        BattleHandler_PopWork(flow, message);
    }
    BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
}

void CommonTypeNoEffectRankUp(BattleServerFlow *flow, u8 monId, u32 stat, u32 amount) {
    BattleMon *mon;
    BattleHandlerStatChangeParam *data;
    BattleHandlerMessageParam *message;

    mon = GetBattleMon(flow, monId);
    if (IsStatChangeValid(mon, stat, amount)) {
        data = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        data->count = 1;
        data->monIds[0] = monId;
        data->showFail = 1;
        data->stat = stat;
        data->change = amount;
        data->popup = 1;
        BattleHandler_PopWork(flow, data);
    } else {
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0xd2);
        BattleHandler_AddArg(&message->string, monId);
        message->popup = 1;
        BattleHandler_PopWork(flow, message);
    }
}

void HandlerDrySkinWeather(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    BattleHandlerDamageParam *damage;
    BattleHandlerRecoverHPParam *recover;
    u8 weather;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        weather = BattleEventVar_GetValue(BATTLE_EVAR_WEATHER);
        if (weather == 1) {
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            damage = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
            damage->targetIndex = monId;
            damage->amount = DivideMaxHPZeroCheck(mon, 8);
            BattleHandler_PopWork(flow, damage);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
        } else if (weather == BTL_WEATHER_RAIN) {
            recover = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
            recover->popup = 1;
            recover->targetIndex = monId;
            recover->amount = DivideMaxHPZeroCheck(mon, 8);
            BattleHandler_PopWork(flow, recover);
        }
    }
}

void HandlerDrySkinDamageRecover(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == TYPE_FIRE) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(1.25));
        }
    }
}

void HandlerDrySkinCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (CommonDamageRecoverCheck(flow, monId, 10)) {
        CommonTypeRecoverHP(flow, monId, 4);
    }
}

static const BattleEventHandlerEntry sHandlersDrySkin[] = {
    { BATTLE_EVENT_CHECK_WEATHER_DAMAGE, HandlerDrySkinWeather },
    { BATTLE_EVENT_MOVE_POWER, HandlerDrySkinDamageRecover },
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerDrySkinCheck },
};

const BattleEventHandlerEntry *EventAddDrySkin(u32 *priority) {
    *priority = NELEMS(sHandlersDrySkin);
    return sHandlersDrySkin;
}

void HandlerWaterAbsorbCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (CommonDamageRecoverCheck(flow, monId, 10)) {
        CommonTypeRecoverHP(flow, monId, 4);
    }
}

static const BattleEventHandlerEntry sHandlersWaterAbsorb[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerWaterAbsorbCheck },
};

const BattleEventHandlerEntry *EventAddWaterAbsorb(u32 *priority) {
    *priority = NELEMS(sHandlersWaterAbsorb);
    return sHandlersWaterAbsorb;
}

void HandlerVoltAbsorbCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (CommonDamageRecoverCheck(flow, monId, 12)) {
        CommonTypeRecoverHP(flow, monId, 4);
    }
}

static const BattleEventHandlerEntry sHandlersVoltAbsorb[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerVoltAbsorbCheck },
};

const BattleEventHandlerEntry *EventAddVoltAbsorb(u32 *priority) {
    *priority = NELEMS(sHandlersVoltAbsorb);
    return sHandlersVoltAbsorb;
}

static const BattleEventHandlerEntry sHandlersMotorDrive[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerMotorDriveCheck },
};

const BattleEventHandlerEntry *EventAddMotorDrive(u32 *priority) {
    *priority = NELEMS(sHandlersMotorDrive);
    return sHandlersMotorDrive;
}

void HandlerMotorDriveCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (CommonDamageRecoverCheck(flow, monId, 12)) {
        CommonTypeNoEffectRankUp(flow, monId, 5, 1);
    }
}

void HandlerScrappy(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER_TYPE) == TYPE_GHOST) {
            BattleEventVar_RewriteValue(0x4b, 1);
        }
    }
}

static const BattleEventHandlerEntry sHandlersScrappy[] = {
    { BATTLE_EVENT_CHECK_TYPE_EFFECTIVENESS, HandlerScrappy },
};

const BattleEventHandlerEntry *EventAddScrappy(u32 *priority) {
    *priority = NELEMS(sHandlersScrappy);
    return sHandlersScrappy;
}

void HandlerSoundproof(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        if (getMoveFlag(move, 8)) {
            if (BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1)) {
                BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
                BattleHandler_StringSetup(&param->string, 2, 0xd2);
                BattleHandler_AddArg(&param->string, monId);
                BattleHandler_PopWork(flow, param);
                BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersSoundproof[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerSoundproof },
};

const BattleEventHandlerEntry *EventAddSoundproof(u32 *priority) {
    *priority = NELEMS(sHandlersSoundproof);
    return sHandlersSoundproof;
}

void HandlerLevitate(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_FLAG) == 0) {
            *data = BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
        }
    }
}

void HandlerLevitateAddImmunity(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (*data) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            param->popup = 1;
            BattleHandler_StringSetup(&param->string, 2, 0xd2);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_PopWork(flow, param);
            *data = 0;
        }
    }
}

void HandlerLevitateTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        *data = 0;
    }
}

static const BattleEventHandlerEntry sHandlersLevitate[] = {
    { BATTLE_EVENT_CHECK_FLOATING, HandlerLevitate },
    { BATTLE_EVENT_FLOATING_IMMUNE, HandlerLevitateAddImmunity },
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerLevitateTurnCheck },
};

const BattleEventHandlerEntry *EventAddLevitate(u32 *priority) {
    *priority = NELEMS(sHandlersLevitate);
    return sHandlersLevitate;
}

void HandlerWonderGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;
    u16 move;
    u32 run;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        run = 3;
        if (BattleEventVar_GetValue(run) != monId) {
            GetBattleMon(flow, monId);
            move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
            if (PML_MoveIsDamaging(move)) {
                if (move != MOVE_STRUGGLE) {
                    if ((s32)BattleEventVar_GetValue(BATTLE_EVAR_EFFECTIVENESS) <= 3) {
                        if (BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1)) {
                            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
                            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
                            BattleHandler_StringSetup(&param->string, 2, 0xd2);
                            BattleHandler_AddArg(&param->string, monId);
                            BattleHandler_PopWork(flow, param);
                            BattleHandler_PushRun(flow, run, monId);
                        }
                    }
                }
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersWonderGuard[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerWonderGuard },
};

const BattleEventHandlerEntry *EventAddWonderGuard(u32 *priority) {
    *priority = NELEMS(sHandlersWonderGuard);
    return sHandlersWonderGuard;
}

void HandlerTruant(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (data[0] != 0) {
            data[1] = BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x13);
            data[0] = 0;
        } else {
            data[0] = 1;
        }
    }
}

void HandlerTruantGet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (GetTurnFlag(GetBattleMon(flow, monId), 0)) {
            *data = 1;
        }
    }
}

void HandlerTruantFailed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (data[1] != 0) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            param->popup = 1;
            BattleHandler_StringSetup(&param->string, 2, 0x1bd);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_PopWork(flow, param);
            data[1] = 0;
        }
    }
}

void HandlerTruantEndAction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_ACTION) == BATTLE_ACTION_SKIP) {
            *data = 0;
        }
    }
}

static const BattleEventHandlerEntry sHandlersTruant[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL, HandlerTruant },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerTruantGet },
    { BATTLE_EVENT_MOVE_EXECUTE_FAIL, HandlerTruantFailed },
    { BATTLE_EVENT_ACTION_END, HandlerTruantEndAction },
};

const BattleEventHandlerEntry *EventAddTruant(u32 *priority) {
    *priority = NELEMS(sHandlersTruant);
    return sHandlersTruant;
}

void HandlerDamp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u16 move;
    u32 key;

    move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
    data[0] = 0;
    if (move == MOVE_EXPLOSION || move == MOVE_SELFDESTRUCT) {
        key = BATTLE_EVAR_FAIL_CAUSE;
        if (BattleEventVar_GetValue(key) == 0) {
            data[0] = BattleEventVar_RewriteValue(key, 0x13);
            data[1] = move;
        }
    }
}

void HandlerDampEffective(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 target;
    BattleHandlerMessageParam *param;

    if (data[0]) {
        target = BattleEventVar_GetValue(BATTLE_EVAR_MON);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        param->popup = 1;
        BattleHandler_StringSetup(&param->string, 2, 0x389);
        BattleHandler_AddArg(&param->string, target);
        BattleHandler_AddArg(&param->string, data[1]);
        BattleHandler_PopWork(flow, param);
        data[0] = 0;
    }
}

void HandlerDampStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleEventItem_AttachSkipCheckHandler(item, HandlerDampSkipCheck);
}

void HandlerDampMoveEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleEventItem_DetachSkipCheckHandler(item);
}

void HandlerDampEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventItem_DetachSkipCheckHandler(item);
    }
}

BOOL HandlerDampSkipCheck(BattleEventItem *item, BattleServerFlow *flow, u32 factorType, u32 event, u16 subId,
                          u8 monId) {
    if (factorType == BATTLE_EVENT_FACTOR_ABILITY) {
        if (subId == ABILITY_AFTERMATH) {
            return TRUE;
        }
    }
    return FALSE;
}

static const BattleEventHandlerEntry sHandlersDamp[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerDamp },     { BATTLE_EVENT_MOVE_EXECUTE_FAIL, HandlerDampEffective },
    { BATTLE_EVENT_MOVE_SEQUENCE_START, HandlerDampStart }, { BATTLE_EVENT_MOVE_SEQUENCE_END, HandlerDampMoveEnd },
    { BATTLE_EVENT_GASTRO_ACID_CONFIRMED, HandlerDampEnd },
};

const BattleEventHandlerEntry *EventAddDamp(u32 *priority) {
    *priority = NELEMS(sHandlersDamp);
    return sHandlersDamp;
}

void HandlerFlashFirePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (GetAdditionalConditionFlag(GetBattleMon(flow, monId), 0xd)) {
            if (BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == TYPE_FIRE) {
                BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
            }
        }
    }
}

void HandlerFlashFireRemove(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerFlagParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (GetAdditionalConditionFlag(GetBattleMon(flow, monId), 0xd)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_RESET_CONTINUE_FLAG, monId);
            param->monIndex = monId;
            param->flag = 0xd;
            BattleHandler_PopWork(flow, param);
        }
    }
}

void HandlerFlashFireCheckNoEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *message;
    BattleHandlerFlagParam *param;

    if (CommonDamageRecoverCheck(flow, monId, 9)) {
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
        if (!GetAdditionalConditionFlag(GetBattleMon(flow, monId), 0xd)) {
            message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&message->string, 2, 0x1ab);
            BattleHandler_AddArg(&message->string, monId);
            BattleHandler_PopWork(flow, message);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
            param->monIndex = monId;
            param->flag = 0xd;
            BattleHandler_PopWork(flow, param);
        } else {
            message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&message->string, 2, 0xd2);
            BattleHandler_AddArg(&message->string, monId);
            BattleHandler_PopWork(flow, message);
        }
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
    }
}

static const BattleEventHandlerEntry sHandlersFlashFire[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerFlashFireCheckNoEffect },
    { BATTLE_EVENT_ATTACK_POWER, HandlerFlashFirePower },
    { BATTLE_EVENT_CHANGE_ABILITY_BEFORE, HandlerFlashFireRemove },
};

const BattleEventHandlerEntry *EventAddFlashFire(u32 *priority) {
    *priority = NELEMS(sHandlersFlashFire);
    return sHandlersFlashFire;
}

void HandlerBadDreams(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    u8 count;
    u8 i;
    BOOL popup;
    u8 mons[4];
    BattleHandlerDamageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        popup = FALSE;
        count = HandlerGetAlivePartyCount(flow, BattleServerFlow_GetMonBattlePosition(flow, monId) | 0x100, mons);
        for (i = 0; i < count; i++) {
            mon = GetBattleMon(flow, mons[i]);
            if (CheckCondition(mon, CONDITION_SLEEP)) {
                if (!popup) {
                    popup = TRUE;
                    BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
                }
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
                param->targetIndex = mons[i];
                param->amount = DivideMaxHPZeroCheck(mon, 8);
                BattleHandler_StringSetup(&param->string, 2, 0x1e4);
                BattleHandler_AddArg(&param->string, mons[i]);
                BattleHandler_PopWork(flow, param);
            }
        }
        if (popup) {
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
        }
    }
}

static const BattleEventHandlerEntry sHandlersBadDreams[] = {
    { BATTLE_EVENT_TURN_CHECK_END, HandlerBadDreams },
};

const BattleEventHandlerEntry *EventAddBadDreams(u32 *priority) {
    *priority = NELEMS(sHandlersBadDreams);
    return sHandlersBadDreams;
}

void HandlerRunAway(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonRunCalculationSkip(item, flow, monId, data);
}

void HandlerRunAwayMessage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    if (CommonCheckRunMessage(item, flow, monId)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        param->popup = 1;
        BattleHandler_StringSetup(&param->string, 1, 0x48);
        BattleHandler_AddSoundEffect(&param->string, 0x56a);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersRunAway[] = {
    { BATTLE_EVENT_CHECK_SURE_ESCAPE, HandlerRunAway },
    { BATTLE_EVENT_ESCAPE_MESSAGE, HandlerRunAwayMessage },
};

const BattleEventHandlerEntry *EventAddRunAway(u32 *priority) {
    *priority = NELEMS(sHandlersRunAway);
    return sHandlersRunAway;
}

void HandlerMoldBreakerMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u16 message;
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        switch (BattleEventItem_GetSubID(item)) {
        case ABILITY_TURBOBLAZE:
            message = 0x1f9;
            break;
        case ABILITY_TERAVOLT:
            message = 0x1f6;
            break;
        default:
            message = 0x1ba;
            break;
        }
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, message);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
    }
}

BOOL HandlerMoldBreakerSkipCheck(BattleEventItem *item, BattleServerFlow *flow, u32 factorType, u32 event, u16 subId,
                                 u8 monId) {
    if (factorType == BATTLE_EVENT_FACTOR_ABILITY && IsMoldBreakerIgnoredAbility(subId)) {
        return TRUE;
    }
    return FALSE;
}

void HandlerMoldBreakerStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (*data == 0) {
            BattleEventItem_AttachSkipCheckHandler(item, HandlerMoldBreakerSkipCheck);
            *data = 1;
        }
    }
}

void HandlerMoldBreakerEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (*data == 1) {
            BattleEventItem_DetachSkipCheckHandler(item);
            *data = 0;
        }
    }
}

void HandlerMoldBreakerConfirm(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (*data == 1) {
            BattleEventItem_DetachSkipCheckHandler(item);
            *data = 0;
        }
    }
}

static const BattleEventHandlerEntry sHandlersMoldBreaker[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerMoldBreakerMemberIn },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerMoldBreakerMemberIn },
    { BATTLE_EVENT_MOVE_SEQUENCE_START, HandlerMoldBreakerStart },
    { BATTLE_EVENT_MOVE_SEQUENCE_END, HandlerMoldBreakerEnd },
    { BATTLE_EVENT_GASTRO_ACID_CONFIRMED, HandlerMoldBreakerConfirm },
};

const BattleEventHandlerEntry *EventAddMoldBreaker(u32 *priority) {
    *priority = NELEMS(sHandlersMoldBreaker);
    return sHandlersMoldBreaker;
}

void HandlerForecastMemberOnField(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 weather;

    weather = GetWeather(flow);
    CommonForecastFormChange(flow, monId, weather);
    *data = 1;
}

void HandlerForecastGetAbility(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        HandlerForecastMemberOnField(item, flow, monId, data);
    }
}

void HandlerForecastWeather(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 weather;

    if (*data) {
        weather = GetWeather(flow);
        CommonForecastFormChange(flow, monId, weather);
    }
}

void HandlerForecastAirLock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (*data) {
        CommonForecastOff(item, flow, monId);
    }
}

void HandlerForecastChangeAbility(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 subId;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        subId = BattleEventVar_GetValue(BATTLE_EVAR_NEW_ABILITY);
        if (subId != BattleEventItem_GetSubID(item)) {
            CommonForecastOff(item, flow, monId);
        }
    }
}

void HandlerForecastAbilityOff(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        CommonForecastOff(item, flow, monId);
    }
}

void CommonForecastOff(BattleEventItem *item, BattleServerFlow *flow, u8 monId) {
    BattleMon *mon;
    BattleHandlerChangeFormParam *data;

    mon = GetBattleMon(flow, monId);
    if (GetBattleMonSpecies(mon) == SPECIES_CASTFORM) {
        if (GetBattleMonStat(mon, BATTLEMON_FORM) != 0) {
            data = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_FORM, monId);
            data->monIndex = monId;
            data->form = 0;
            BattleHandler_StringSetup(&data->string, 2, 0xde);
            BattleHandler_AddArg(&data->string, monId);
            BattleHandler_PopWork(flow, data);
        }
    }
}

void CommonForecastFormChange(BattleServerFlow *flow, u8 monId, u32 weather) {
    BattleMon *mon;
    BattleHandlerChangeFormParam *data;
    u8 currentForm;
    u32 newForm;

    mon = GetBattleMon(flow, monId);
    if (GetBattleMonSpecies(mon) == SPECIES_CASTFORM) {
        currentForm = GetBattleMonStat(mon, BATTLEMON_FORM);
        switch (weather) {
        case BTL_WEATHER_NONE:
            newForm = 0;
            break;
        case BTL_WEATHER_SUN:
            newForm = 1;
            break;
        case BTL_WEATHER_RAIN:
            newForm = 2;
            break;
        case BTL_WEATHER_HAIL:
            newForm = 3;
            break;
        default:
            newForm = 0;
            break;
        }
        if (newForm != currentForm) {
            data = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_FORM, monId);
            data->popup = 1;
            data->monIndex = monId;
            data->form = newForm;
            BattleHandler_StringSetup(&data->string, 2, 0xde);
            BattleHandler_AddArg(&data->string, monId);
            BattleHandler_PopWork(flow, data);
        }
    }
}

static const BattleEventHandlerEntry sHandlersForecast[] = {
    { BATTLE_EVENT_MEMBER_IN_COMPLETE, HandlerForecastMemberOnField },
    { BATTLE_EVENT_ROTATION_IN, HandlerForecastMemberOnField },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerForecastGetAbility },
    { BATTLE_EVENT_CHANGE_ABILITY_BEFORE, HandlerForecastChangeAbility },
    { BATTLE_EVENT_GASTRO_ACID_CONFIRMED, HandlerForecastAbilityOff },
    { BATTLE_EVENT_NOTIFY_AIR_LOCK, HandlerForecastAirLock },
    { BATTLE_EVENT_ACTION_END, HandlerForecastWeather },
    { BATTLE_EVENT_TURN_CHECK_DONE, HandlerForecastWeather },
    { BATTLE_EVENT_AFTER_WEATHER_CHANGE, HandlerForecastWeather },
};

const BattleEventHandlerEntry *EventAddForecast(u32 *priority) {
    *priority = NELEMS(sHandlersForecast);
    return sHandlersForecast;
}

static const BattleEventHandlerEntry sHandlersStormDrain[] = {
    { BATTLE_EVENT_BAIT_MOVE_TARGET, HandlerStormDrain },
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerLightningRodStart },
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerStormDrainCheckNoEffect },
};

const BattleEventHandlerEntry *EventAddStormDrain(u32 *priority) {
    *priority = NELEMS(sHandlersStormDrain);
    return sHandlersStormDrain;
}

void HandlerStormDrain(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    *data = CommonMoveTargetChangeToMe(flow, monId, data, 10);
}

void HandlerStormDrainCheckNoEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (CommonDamageRecoverCheck(flow, monId, 10)) {
        CommonTypeNoEffectRankUp(flow, monId, 3, 1);
    }
}

static const BattleEventHandlerEntry sHandlersLightningRod[] = {
    { BATTLE_EVENT_BAIT_MOVE_TARGET, HandlerLightningRod },
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerLightningRodStart },
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerLightningRodCheckNoEffect },
};

const BattleEventHandlerEntry *EventAddLightningRod(u32 *priority) {
    *priority = NELEMS(sHandlersLightningRod);
    return sHandlersLightningRod;
}

void HandlerLightningRod(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    *data = CommonMoveTargetChangeToMe(flow, monId, data, 12);
}

void HandlerLightningRodStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    if (*data) {
        if (IsEventTargetMon(monId)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            param->popup = 1;
            BattleHandler_StringSetup(&param->string, 2, 7 << 6);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_PopWork(flow, param);
        }
        *data = 0;
    }
}

void HandlerLightningRodCheckNoEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (CommonDamageRecoverCheck(flow, monId, 12)) {
        CommonTypeNoEffectRankUp(flow, monId, 3, 1);
    }
}

BOOL CommonMoveTargetChangeToMe(BattleServerFlow *flow, u8 monId, s32 *data, u32 type) {
    u8 attackerId;
    u16 move;
    u8 targetId;

    attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
    if (attackerId != monId && BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == type) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        if (!BattleServerFlow_IsTargetOutOfRange(flow, attackerId, monId, move) && !IsPledgeMove(move)) {
            targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
            if (BattleEventVar_RewriteValue(BATTLE_EVAR_DEFENDER, monId) && targetId != monId) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void HandlerSuctionCups(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        param->popup = 1;
        BattleHandler_StringSetup(&param->string, 2, 0x1c6);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersSuctionCups[] = {
    { BATTLE_EVENT_CHECK_FORCE_SWITCH_BLOCKED, HandlerSuctionCups },
};

const BattleEventHandlerEntry *EventAddSuctionCups(u32 *priority) {
    *priority = NELEMS(sHandlersSuctionCups);
    return sHandlersSuctionCups;
}

void HandlerLiquidOoze(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u16 amount;
    BattleHandlerDamageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        amount = BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT);
        BattleEventVar_RewriteValue(BATTLE_EVAR_AMOUNT, 0);
        if (amount != 0) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
            param->popup = 1;
            param->targetIndex = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
            param->amount = amount;
            BattleHandler_StringSetup(&param->string, 2, 0x1c9);
            BattleHandler_AddArg(&param->string, param->targetIndex);
            BattleHandler_PopWork(flow, param);
        }
    }
}

void HandlerLiquidOozeFainted(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventItem_ConvertToIsolated(item);
    }
}

static const BattleEventHandlerEntry sHandlersLiquidOoze[] = {
    { BATTLE_EVENT_CALCULATION_DRAIN_END, HandlerLiquidOoze },
    { BATTLE_EVENT_BEFORE_FAINT, HandlerLiquidOozeFainted },
};

const BattleEventHandlerEntry *EventAddLiquidOoze(u32 *priority) {
    *priority = NELEMS(sHandlersLiquidOoze);
    return sHandlersLiquidOoze;
}

BOOL HandlerKlutzSkipCheck(BattleEventItem *item, BattleServerFlow *flow, u32 factorType, u32 event, u16 subId,
                           u8 monId) {
    static const u16 sKlutzWorkingItems[] = {
        ITEM_MACHO_BRACE, ITEM_EXP_SHARE,    ITEM_AMULET_COIN,  ITEM_LUCK_INCENSE, ITEM_CLEANSE_TAG,
        ITEM_EVERSTONE,   ITEM_LUCKY_EGG,    ITEM_POWER_BRACER, ITEM_POWER_BELT,   ITEM_POWER_LENS,
        ITEM_POWER_BAND,  ITEM_POWER_ANKLET, ITEM_POWER_WEIGHT,
    };
    u32 i;

    if (CheckCondition(GetBattleMon(flow, monId), 0x10)) {
        return FALSE;
    }
    if (factorType == BATTLE_EVENT_FACTOR_ITEM && HandlerGetMainModule(item) == monId) {
        for (i = 0; i < NELEMS(sKlutzWorkingItems); i++) {
            if (subId == sKlutzWorkingItems[i]) {
                return FALSE;
            }
        }
        return TRUE;
    }
    return FALSE;
}

void HandlerKlutzMemberInPrevious(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (data[0] == 0) {
        BattleEventItem_AttachSkipCheckHandler(item, HandlerKlutzSkipCheck);
        data[0] = 1;
    }
}

void HandlerKlutzGetAbility(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        HandlerKlutzMemberInPrevious(item, flow, monId, data);
    }
}

void HandlerKlutzPreChange(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventItem_DetachSkipCheckHandler(item);
    }
}

void HandlerKlutzGastroAcid(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerCheckHeldItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && GetBattleMonHeldItem(GetBattleMon(flow, monId)) != 0) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHECK_HELD_ITEM, monId);
        param->monIndex = monId;
        BattleHandler_PopWork(flow, param);
    }
}

void HandlerKlutzCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        data[2] = 0;
        if (move == MOVE_NATURAL_GIFT && BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
            data[2] = BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x13);
        }
    }
}

void HandlerKlutzFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 attackerId;
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && data[2] != 0) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        param->popup = 1;
        BattleHandler_StringSetup(&param->string, 2, 0x389);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventVar_GetValue(BATTLE_EVAR_MOVE));
        BattleHandler_PopWork(flow, param);
        data[2] = 0;
    }
}

static const BattleEventHandlerEntry sHandlersKlutz[] = {
    { BATTLE_EVENT_MEMBER_IN_PREVIOUS, HandlerKlutzMemberInPrevious },
    { BATTLE_EVENT_ROTATION_IN, HandlerKlutzMemberInPrevious },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerKlutzGetAbility },
    { BATTLE_EVENT_CHANGE_ABILITY_BEFORE, HandlerKlutzPreChange },
    { BATTLE_EVENT_GASTRO_ACID_CONFIRMED, HandlerKlutzGastroAcid },
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerKlutzCheck },
    { BATTLE_EVENT_MOVE_EXECUTE_FAIL, HandlerKlutzFail },
};

const BattleEventHandlerEntry *EventAddKlutz(u32 *priority) {
    *priority = NELEMS(sHandlersKlutz);
    return sHandlersKlutz;
}

void HandlerStickyHoldNoEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u16 move;
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        if ((move == MOVE_TRICK || move == MOVE_SWITCHEROO) &&
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            param->popup = 1;
            BattleHandler_StringSetup(&param->string, 2, 0xd2);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_PopWork(flow, param);
        }
    }
}

void HandlerStickyHold(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleEventVar_GetValue(BATTLE_EVAR_ITEM) == 0) {
        data[0] = BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

void HandlerStickyHoldReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && data[0] != 0) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        param->popup = 1;
        BattleHandler_StringSetup(&param->string, 2, 0x1ed);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
        data[0] = 0;
    }
}

static const BattleEventHandlerEntry sHandlersStickyHold[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerStickyHoldNoEffect },
    { BATTLE_EVENT_CHECK_ITEM_SET, HandlerStickyHold },
    { BATTLE_EVENT_ITEM_SET_FAILED, HandlerStickyHoldReaction },
};

const BattleEventHandlerEntry *EventAddStickyHold(u32 *priority) {
    *priority = NELEMS(sHandlersStickyHold);
    return sHandlersStickyHold;
}

static const BattleEventHandlerEntry sHandlersPressure[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerPressureMemberIn },
    { BATTLE_EVENT_CHANGE_ABILITY_AFTER, HandlerPressureMemberIn },
    { BATTLE_EVENT_CALCULATION_PP_DECREMENT, HandlerPressure },
};

const BattleEventHandlerEntry *EventAddPressure(u32 *priority) {
    *priority = NELEMS(sHandlersPressure);
    return sHandlersPressure;
}

void HandlerPressureMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x1e7);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
    }
}

void HandlerPressure(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BOOL apply;
    u16 move;
    u8 volume;

    if (!IsAllyMonID(BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER), monId)) {
        apply = FALSE;
        if (IsEventTargetMon(monId)) {
            apply = TRUE;
        } else {
            move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
            if (PML_MoveGetQuality(move) == MOVE_QUALITY_FIELD) {
                apply = TRUE;
            } else if (IsPressureFieldMove(move)) {
                apply = TRUE;
            }
        }
        if (apply) {
            volume = BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT) + 1;
            BattleEventVar_RewriteValue(BATTLE_EVAR_AMOUNT, volume);
        }
    }
}

static const BattleEventHandlerEntry sHandlersMagicGuard[] = {
    { BATTLE_EVENT_CHECK_SIMPLE_DAMAGE_ENABLED, HandlerMagicGuard },
};

const BattleEventHandlerEntry *EventAddMagicGuard(u32 *priority) {
    *priority = NELEMS(sHandlersMagicGuard);
    return sHandlersMagicGuard;
}

void HandlerMagicGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 0);
    }
}

static const BattleEventHandlerEntry sHandlersStench[] = {
    { BATTLE_EVENT_GET_FLINCH_CHANCE, HandlerStench },
};

const BattleEventHandlerEntry *EventAddStench(u32 *priority) {
    *priority = NELEMS(sHandlersStench);
    return sHandlersStench;
}

void HandlerStench(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 chance;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        chance = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_FLINCH_CHANCE);
        if (chance == 0) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_CHANCE, 10);
        }
    }
}

static const BattleEventHandlerEntry sHandlersShadowTag[] = {
    { BATTLE_EVENT_CHECK_ESCAPE_BLOCKED, HandlerShadowTag },
};

const BattleEventHandlerEntry *EventAddShadowTag(u32 *priority) {
    *priority = NELEMS(sHandlersShadowTag);
    return sHandlersShadowTag;
}

void HandlerShadowTag(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 count;
    u8 i;
    u8 mons[4];

    if (!IsAllyMonID(BattleEventVar_GetValue(BATTLE_EVAR_MON), monId)) {
        count = HandlerGetAlivePartyCount(flow, BattleServerFlow_GetMonBattlePosition(flow, monId) | 0x100, mons);
        for (i = 0; i < count; i++) {
            if (GetBattleMonStat(GetBattleMon(flow, mons[i]), BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_SHADOW_TAG) {
                return;
            }
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersArenaTrap[] = {
    { BATTLE_EVENT_CHECK_ESCAPE_BLOCKED, HandlerArenaTrap },
};

const BattleEventHandlerEntry *EventAddArenaTrap(u32 *priority) {
    *priority = NELEMS(sHandlersArenaTrap);
    return sHandlersArenaTrap;
}

void HandlerArenaTrap(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 count;
    u8 i;
    u8 mons[4];

    if (!IsAllyMonID(BattleEventVar_GetValue(BATTLE_EVAR_MON), monId)) {
        count = HandlerGetAlivePartyCount(flow, BattleServerFlow_GetMonBattlePosition(flow, monId) | 0x100, mons);
        for (i = 0; i < count; i++) {
            if (!BattleServerFlow_IsFloating(flow, mons[i])) {
                BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
                return;
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersMagnetPull[] = {
    { BATTLE_EVENT_CHECK_ESCAPE_BLOCKED, HandlerMagnetPull },
};

const BattleEventHandlerEntry *EventAddMagnetPull(u32 *priority) {
    *priority = NELEMS(sHandlersMagnetPull);
    return sHandlersMagnetPull;
}

void HandlerMagnetPull(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 count;
    u8 i;
    u8 mons[4];

    if (!IsAllyMonID(BattleEventVar_GetValue(BATTLE_EVAR_MON), monId)) {
        count = HandlerGetAlivePartyCount(flow, BattleServerFlow_GetMonBattlePosition(flow, monId) | 0x100, mons);
        for (i = 0; i < count; i++) {
            if (DoesMonHaveType(GetBattleMon(flow, mons[i]), 8)) {
                BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersUnburden[] = {
    { BATTLE_EVENT_ITEM_SET_DECIDE, HandlerUnburdenBeforeItemSet },
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerUnburdenSpeed },
};

const BattleEventHandlerEntry *EventAddUnburden(u32 *priority) {
    *priority = NELEMS(sHandlersUnburden);
    return sHandlersUnburden;
}

void HandlerUnburdenBeforeItemSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleEventVar_GetValue(BATTLE_EVAR_ITEM) == 0) {
        if (GetBattleMonHeldItem(GetBattleMon(flow, monId)) != 0) {
            data[0] = 1;
        }
    }
}

void HandlerUnburdenSpeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && data[0] == 1) {
        if (GetBattleMonHeldItem(GetBattleMon(flow, monId)) == 0) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x2000);
        }
    }
}

static const BattleEventHandlerEntry sHandlersPickup[] = {
    { BATTLE_EVENT_TURN_CHECK_END, HandlerPickup },
};

const BattleEventHandlerEntry *EventAddPickup(u32 *priority) {
    *priority = NELEMS(sHandlersPickup);
    return sHandlersPickup;
}

void HandlerPickup(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 pos;
    PickupWork *work;
    u8 numberCandidates;
    u8 i;
    BattleMon *mon;
    u8 targetId;
    u16 consumed;
    BattleHandlerSetItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && GetBattleMonHeldItem(GetBattleMon(flow, monId)) == 0) {
        pos = BattleServerFlow_GetMonBattlePosition(flow, monId);
        work = (PickupWork *)BattleServerFlow_GetHandlerWork(flow, 0xe);
        work->count =
            HandlerGetAlivePartyCount(flow, BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_OTHERS, pos), work->mons);
        numberCandidates = 0;
        work->numberCandidates = 0;
        for (i = 0; i < work->count; i++) {
            mon = GetBattleMon(flow, work->mons[i]);
            if (GetTurnFlag(mon, 8) && GetConsumedItem(mon) != 0) {
                work->candidates[numberCandidates++] = GetMonID(mon);
            }
        }
        if (numberCandidates != 0) {
            i = BattleRandom(numberCandidates);
            targetId = work->candidates[i];
            consumed = GetConsumedItem(GetBattleMon(flow, targetId));
            if (consumed != 0) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_ITEM, monId);
                param->popup = 1;
                param->targetIndex = monId;
                param->item = consumed;
                param->clearOtherConsumed = 1;
                param->otherIndex = targetId;
                BattleHandler_StringSetup(&param->string, 2, 0x1ea);
                BattleHandler_AddArg(&param->string, monId);
                BattleHandler_AddArg(&param->string, consumed);
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersPickpocket[] = {
    { 0x87, HandlerPickpocket },
};

const BattleEventHandlerEntry *EventAddPickpocket(u32 *priority) {
    *priority = NELEMS(sHandlersPickpocket);
    return sHandlersPickpocket;
}

void HandlerPickpocket(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 attackerId;
    BattleMon *mon;
    BattleMon *attacker;
    BattleHandlerSwapItemParam *param;

    if (IsEventTargetMon(monId)) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        if (!IsItemSwapBlocked(flow, monId, attackerId) && getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 0)) {
            mon = GetBattleMon(flow, monId);
            attacker = GetBattleMon(flow, attackerId);
            if (GetBattleMonHeldItem(mon) == 0 && GetBattleMonHeldItem(attacker) != 0) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SWAP_ITEM, monId);
                param->popup = 1;
                param->otherIndex = attackerId;
                BattleHandler_StringSetup(&param->firstString, 2, 0x1cc);
                BattleHandler_AddArg(&param->firstString, attackerId);
                BattleHandler_AddArg(&param->firstString, GetBattleMonHeldItem(attacker));
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

void HandlerCursedBody(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 attackerId;
    BattleMon *attacker;
    u16 move;
    u8 turns;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 && !BattleServerFlow_CheckMatchup(flow)) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        attacker = GetBattleMon(flow, attackerId);
        if (!CheckCondition(attacker, CONDITION_DISABLE)) {
            move = BattleEventVar_GetValue(BATTLE_EVAR_ORIGINAL_MOVE);
            if (move != MOVE_NONE && move != MOVE_STRUGGLE && !IsDelayedAttackMove(move) &&
                AbilityEvent_RollEffectChance(flow, 30)) {
                turns = 4;
                if (GetTurnFlag(attacker, 1)) {
                    turns++;
                }
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
                param->condition = CONDITION_DISABLE;
                param->value = AddTurnCondition(turns, move);
                param->targetIndex = attackerId;
                param->popup = 1;
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersCursedBody[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerCursedBody },
};

const BattleEventHandlerEntry *EventAddCursedBody(u32 *priority) {
    *priority = NELEMS(sHandlersCursedBody);
    return sHandlersCursedBody;
}

void HandlerWeakArmor(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    BOOL apply;
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == 1 &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0) {
        mon = GetBattleMon(flow, monId);
        apply = FALSE;
        if (IsStatChangeValid(mon, 2, -1) || IsStatChangeValid(mon, 5, 1)) {
            apply = TRUE;
        }
        if (apply && !IsFainted(mon)) {
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            param->count = 1;
            param->monIds[0] = monId;
            param->showFail = 1;
            param->stat = 2;
            param->change = -1;
            BattleHandler_PopWork(flow, param);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            param->count = 1;
            param->monIds[0] = monId;
            param->showFail = 1;
            param->stat = 5;
            param->change = 1;
            BattleHandler_PopWork(flow, param);
            BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
        }
    }
}

static const BattleEventHandlerEntry sHandlersWeakArmor[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerWeakArmor },
};

const BattleEventHandlerEntry *EventAddWeakArmor(u32 *priority) {
    *priority = NELEMS(sHandlersWeakArmor);
    return sHandlersWeakArmor;
}

void HandlerSheerForcePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        IsAffectedBySheerForce(BattleEventVar_GetValue(BATTLE_EVAR_MOVE))) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, 0x14cd);
    }
}

void HandlerSheerForceCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        IsAffectedBySheerForce(BattleEventVar_GetValue(BATTLE_EVAR_MOVE))) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

void HandlerSheerForceShrinkCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

void HandlerSheerForceHitCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        IsAffectedBySheerForce(BattleEventVar_GetValue(BATTLE_EVAR_MOVE))) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_SKIP_EVENT_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersSheerForce[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSheerForcePower },
    { BATTLE_EVENT_CHECK_MOVE_ADD_CONDITION, HandlerSheerForceCheckFail },
    { BATTLE_EVENT_STAT_CHANGE_CHANCE, HandlerSheerForceCheckFail },
    { BATTLE_EVENT_GET_FLINCH_CHANCE, HandlerSheerForceShrinkCheck },
    { 0x82, HandlerSheerForceHitCheck },
};

const BattleEventHandlerEntry *EventAddSheerForce(u32 *priority) {
    *priority = NELEMS(sHandlersSheerForce);
    return sHandlersSheerForce;
}

BOOL IsAffectedBySheerForce(u16 move) {
    s32 quality;
    u32 count;
    u32 i;
    s32 stage;

    quality = PML_MoveGetQuality(move);
    if (PML_MoveGetParam(move, MOVE_PARAM_FLINCH_CHANCE) != 0) {
        return TRUE;
    }
    switch (quality) {
    case MOVE_QUALITY_DAMAGE_INFLICT:
        if (PML_MoveGetParam(move, MOVE_PARAM_CONDITION) == CONDITION_BIND) {
            return FALSE;
        }
    case MOVE_QUALITY_DAMAGE_LOWER_TARGET_STATS:
        return TRUE;
    case MOVE_QUALITY_DAMAGE_USER_STAT_CHANGE:
        count = PML_MoveGetStatChangeStat(move);
        for (i = 0; i < count; i++) {
            PML_MoveGetStatChangeStage(move, i, &stage);
            if (stage < 0) {
                return FALSE;
            }
        }
        return TRUE;
    }
    if (move == MOVE_SECRET_POWER) {
        return TRUE;
    }
    return FALSE;
}

void HandlerDefiant(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 attackerId;
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        if (!IsAllyMonID(monId, attackerId) && (s32)BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT) < 0) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            param->popup = 1;
            param->stat = 1;
            param->change = 2;
            param->showFail = 1;
            param->count = 1;
            param->monIds[0] = monId;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersDefiant[] = {
    { BATTLE_EVENT_STAT_CHANGE_APPLIED, HandlerDefiant },
};

const BattleEventHandlerEntry *EventAddDefiant(u32 *priority) {
    *priority = NELEMS(sHandlersDefiant);
    return sHandlersDefiant;
}

void HandlerDefeatist(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    u32 hp;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        hp = GetBattleMonStat(mon, BATTLEMON_HP);
        if (hp <= DivideMaxHp(mon, 2)) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x800);
        }
    }
}

static const BattleEventHandlerEntry sHandlersDefeatist[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerDefeatist },
};

const BattleEventHandlerEntry *EventAddDefeatist(u32 *priority) {
    *priority = NELEMS(sHandlersDefeatist);
    return sHandlersDefeatist;
}

void HandlerMultiscale(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId && IsMonFullHP(GetBattleMon(flow, monId))) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x800);
    }
}

static const BattleEventHandlerEntry sHandlersMultiscale[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerMultiscale },
};

const BattleEventHandlerEntry *EventAddMultiscale(u32 *priority) {
    *priority = NELEMS(sHandlersMultiscale);
    return sHandlersMultiscale;
}

void HandlerFriendGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 targetId;

    targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
    if (targetId != monId && IsAllyMonID(monId, targetId)) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0xc00);
    }
}

static const BattleEventHandlerEntry sHandlersFriendGuard[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerFriendGuard },
};

const BattleEventHandlerEntry *EventAddFriendGuard(u32 *priority) {
    *priority = NELEMS(sHandlersFriendGuard);
    return sHandlersFriendGuard;
}

void HandlerHealer(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 count;
    u8 i;
    BattleHandlerCureConditionParam *param;
    u8 mons[4];

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        count = HandlerGetAlivePartyCount(
            flow, BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_ALLIES, BattleServerFlow_MonIDToPosition(flow, monId)),
            mons);
        for (i = 0; i < count; i++) {
            if (mons[i] != monId && GetBattleMonStatus(GetBattleMon(flow, mons[i])) != 0 &&
                AbilityEvent_RollEffectChance(flow, 30)) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
                param->popup = 1;
                param->checkFainted = 1;
                param->count = 1;
                param->monIds[0] = mons[i];
                param->condition = CONDITION_ANY_STATUS;
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersHealer[] = {
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerHealer },
};

const BattleEventHandlerEntry *EventAddHealer(u32 *priority) {
    *priority = NELEMS(sHandlersHealer);
    return sHandlersHealer;
}

void HandlerToxicBoost(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && CheckCondition(GetBattleMon(flow, monId), 5) &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == 1) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, 0x1800);
    }
}

static const BattleEventHandlerEntry sHandlersToxicBoost[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerToxicBoost },
};

const BattleEventHandlerEntry *EventAddToxicBoost(u32 *priority) {
    *priority = NELEMS(sHandlersToxicBoost);
    return sHandlersToxicBoost;
}

void HandlerFlareBoost(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && CheckCondition(GetBattleMon(flow, monId), 4) &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == MOVE_CATEGORY_SPECIAL) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, 0x1800);
    }
}

static const BattleEventHandlerEntry sHandlersFlareBoost[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerFlareBoost },
};

const BattleEventHandlerEntry *EventAddFlareBoost(u32 *priority) {
    *priority = NELEMS(sHandlersFlareBoost);
    return sHandlersFlareBoost;
}

void HandlerTelepathy(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 attackerId;
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        if (IsAllyMonID(monId, attackerId) && monId != attackerId &&
            PML_MoveIsDamaging(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) &&
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            param->popup = 1;
            BattleHandler_StringSetup(&param->string, 2, 0x1d5);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersTelepathy[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerTelepathy },
};

const BattleEventHandlerEntry *EventAddTelepathy(u32 *priority) {
    *priority = NELEMS(sHandlersTelepathy);
    return sHandlersTelepathy;
}

void HandlerMoody(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 i;
    u8 numberPairs;
    u8 numberUp;
    u8 upStat;
    BattleHandlerStatChangeParam *param;
    u8 downStat;
    u32 j;
    BattleMon *mon;
    u8 numberDown;
    MoodyWork *work;
    u16 pair;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        work = (MoodyWork *)BattleServerFlow_GetHandlerWork(flow, 0xb6);
        mon = GetBattleMon(flow, monId);
        numberDown = 0;
        numberUp = 0;
        for (i = 0; i < 7; i++) {
            if (IsStatChangeValid(mon, i + 1, 1)) {
                work->up[numberUp++] = i + 1;
            }
            if (IsStatChangeValid(mon, i + 1, -1)) {
                work->down[numberDown++] = i + 1;
            }
        }
        downStat = 0;
        upStat = 0;
        if (numberUp == 0 && numberDown != 0) {
            downStat = work->down[BattleRandom(numberDown)];
        } else if (numberUp != 0 && numberDown == 0) {
            upStat = work->up[BattleRandom(numberUp)];
        } else if (numberUp != 0 && numberDown != 0) {
            numberPairs = 0;
            for (i = 0; i < numberUp; i++) {
                for (j = 0; j < numberDown; j++) {
                    if (work->up[i] != work->down[j]) {
                        work->pairs[numberPairs++] = (work->up[i] << 8) | work->down[j];
                        if (numberPairs >= 0x54) {
                            break;
                        }
                    }
                }
            }
            pair = work->pairs[BattleRandom(numberPairs)];
            upStat = pair >> 8;
            downStat = pair;
        }
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
        if (upStat != 0) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            param->count = 1;
            param->monIds[0] = monId;
            param->stat = upStat;
            param->change = 2;
            BattleHandler_PopWork(flow, param);
        }
        if (downStat != 0) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            param->count = 1;
            param->monIds[0] = monId;
            param->stat = downStat;
            param->change = -1;
            BattleHandler_PopWork(flow, param);
        }
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
    }
}

static const BattleEventHandlerEntry sHandlersMoody[] = {
    { BATTLE_EVENT_TURN_CHECK_END, HandlerMoody },
};

const BattleEventHandlerEntry *EventAddMoody(u32 *priority) {
    *priority = NELEMS(sHandlersMoody);
    return sHandlersMoody;
}

void HandlerOvercoat(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && (s32)BattleEventVar_GetValue(BATTLE_EVAR_DAMAGE) > 0) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersOvercoat[] = {
    { BATTLE_EVENT_CHECK_WEATHER_DAMAGE, HandlerOvercoat },
};

const BattleEventHandlerEntry *EventAddOvercoat(u32 *priority) {
    *priority = NELEMS(sHandlersOvercoat);
    return sHandlersOvercoat;
}

void HandlerPoisonTouch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 &&
        BattleEventVar_GetValue(BATTLE_EVAR_EFFECT_BLOCKED_FLAG) == 0 &&
        getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 0) && AbilityEvent_RollEffectChance(flow, 30)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
        param->popup = 1;
        param->targetIndex = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        param->condition = CONDITION_POISON;
        param->value = BattleCalculation_MakeStatusCondition(5);
        BattleHandler_StringSetup(&param->string, 2, 0x1d8);
        BattleHandler_AddArg(&param->string, param->targetIndex);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersPoisonTouch[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerPoisonTouch },
};

const BattleEventHandlerEntry *EventAddPoisonTouch(u32 *priority) {
    *priority = numberHandlersWithHandlerPri(4, 1);
    return sHandlersPoisonTouch;
}

void HandlerRegenerator(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    u32 amount;
    u32 missing;
    BattleHandlerChangeHPParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (!IsFainted(mon) && !IsMonFullHP(mon)) {
            amount = DivideMaxHPZeroCheck(mon, 3);
            missing = GetBattleMonStat(mon, BATTLEMON_MAX_HP) - GetBattleMonStat(mon, BATTLEMON_HP);
            if (amount > missing) {
                amount = missing;
            }
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_HP, monId);
            param->monIds[0] = monId;
            param->hpChanges[0] = amount;
            param->count = 1;
            param->suppress = 1;
            BattleHandler_PopWork(flow, param);
        }
    }
}

// Function name from swan.
static const BattleEventHandlerEntry sHandlersRegenerator[] = {
    { BATTLE_EVENT_SWITCH_OUT, HandlerRegenerator },
};

const BattleEventHandlerEntry *EventAddRegenerator(u32 *priority) {
    *priority = NELEMS(sHandlersRegenerator);
    return sHandlersRegenerator;
}

static const BattleEventHandlerEntry sHandlersBigPecks[] = {
    { BATTLE_EVENT_CHECK_STAT_CHANGE, HandlerBigPecksCheck },
    { BATTLE_EVENT_STAT_CHANGE_FAILED, HandlerBigPecksGuard },
};

const BattleEventHandlerEntry *EventAddBigPecks(u32 *priority) {
    *priority = NELEMS(sHandlersBigPecks);
    return sHandlersBigPecks;
}

void HandlerBigPecksCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonStatDropGuardCheck(flow, monId, data, BATTLEMON_DEFENSE_STAGE);
}

void HandlerBigPecksGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonStatDropGuardFixed(flow, monId, data, 0xcc);
}

static const BattleEventHandlerEntry sHandlersSandRush[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerSandRush },
    { BATTLE_EVENT_CHECK_WEATHER_DAMAGE, HandlerSandVeilWeather },
};

const BattleEventHandlerEntry *EventAddSandRush(u32 *priority) {
    *priority = NELEMS(sHandlersSandRush);
    return sHandlersSandRush;
}

void HandlerSandRush(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && GetWeather(flow) == BTL_WEATHER_SANDSTORM) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x2000);
    }
}

static const BattleEventHandlerEntry sHandlersWonderSkin[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerWonderSkin },
};

const BattleEventHandlerEntry *EventAddWonderSkin(u32 *priority) {
    *priority = NELEMS(sHandlersWonderSkin);
    return sHandlersWonderSkin;
}

void HandlerWonderSkin(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == 0 && BattleEventVar_GetValue(BATTLE_EVAR_ACCURACY) > 50) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_ACCURACY, 50);
    }
}

static const BattleEventHandlerEntry sHandlersAnalytic[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerAnalytic },
};

const BattleEventHandlerEntry *EventAddAnalytic(u32 *priority) {
    *priority = NELEMS(sHandlersAnalytic);
    return sHandlersAnalytic;
}

void HandlerAnalytic(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        !IsDelayedAttackMove(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) && IsMonLastInTurnOrder(flow, monId)) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, 0x14cd);
    }
}

static const BattleEventHandlerEntry sHandlersSandForce[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSandForce },
    { BATTLE_EVENT_CHECK_WEATHER_DAMAGE, HandlerSandVeilWeather },
};

const BattleEventHandlerEntry *EventAddSandForce(u32 *priority) {
    *priority = NELEMS(sHandlersSandForce);
    return sHandlersSandForce;
}

void HandlerSandForce(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && GetWeather(flow) == BTL_WEATHER_SANDSTORM) {
        switch ((u8)BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE)) {
        case TYPE_GROUND:
        case TYPE_ROCK:
        case TYPE_STEEL:
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, 0x14cd);
            break;
        }
    }
}

void HandlerZenMode(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    u8 form;
    BattleHandlerChangeFormParam *param;
    u16 message;

    mon = GetBattleMon(flow, monId);
    if (GetBattleMonSpecies(mon) == SPECIES_DARMANITAN) {
        form = GetBattleMonStat(mon, BATTLEMON_HP) <= DivideMaxHp(mon, 2) ? 1 : 0;
        if (form != GetBattleMonStat(mon, BATTLEMON_FORM)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_FORM, monId);
            param->popup = 1;
            param->monIndex = monId;
            param->form = form;
            message = form == 1 ? 0xb9 : 0xba;
            BattleHandler_StringSetup(&param->string, 1, message);
            BattleHandler_PopWork(flow, param);
        }
    }
}

void HandlerZenModeGastroAcid(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerChangeFormParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId &&
        GetBattleMonSpecies(GetBattleMon(flow, monId)) == SPECIES_DARMANITAN) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_FORM, monId);
        param->monIndex = monId;
        param->form = 0;
        BattleHandler_StringSetup(&param->string, 1, 0xba);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersZenMode[] = {
    { BATTLE_EVENT_TURN_CHECK_DONE, HandlerZenMode },
    { BATTLE_EVENT_GASTRO_ACID_CONFIRMED, HandlerZenModeGastroAcid },
    { BATTLE_EVENT_CHANGE_ABILITY_BEFORE, HandlerZenModeGastroAcid },
};

const BattleEventHandlerEntry *EventAddZenMode(u32 *priority) {
    *priority = NELEMS(sHandlersZenMode);
    return sHandlersZenMode;
}

BOOL HandlerInfiltratorSkipCheck(BattleEventItem *item, BattleServerFlow *flow, u32 factorType, u32 event, u16 subId,
                                 u8 monId) {
    u8 side;

    if (factorType == BATTLE_EVENT_FACTOR_SIDE) {
        side = GetSideFromMonID(HandlerGetMainModule(item));
        if (side != monId && subId <= 3) {
            return TRUE;
        }
    }
    return FALSE;
}

void HandlerInfiltratorStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventItem_AttachSkipCheckHandler(item, HandlerInfiltratorSkipCheck);
    }
}

void HandlerInfiltratorEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventItem_DetachSkipCheckHandler(item);
    }
}

static const BattleEventHandlerEntry sHandlersInfiltrator[] = {
    { BATTLE_EVENT_MOVE_SEQUENCE_START, HandlerInfiltratorStart },
    { BATTLE_EVENT_MOVE_SEQUENCE_END, HandlerInfiltratorEnd },
};

const BattleEventHandlerEntry *EventAddInfiltrator(u32 *priority) {
    *priority = NELEMS(sHandlersInfiltrator);
    return sHandlersInfiltrator;
}

static const BattleEventHandlerEntry sHandlersMoxie[] = {
    { 0x83, HandlerMoxie },
};

const BattleEventHandlerEntry *EventAddMoxie(u32 *priority) {
    *priority = NELEMS(sHandlersMoxie);
    return sHandlersMoxie;
}

void HandlerMoxie(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u32 count;
    u32 i;
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        count = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_COUNT);
        for (i = 0; i < count; i++) {
            if (IsFainted(GetBattleMon(flow, (u8)BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1 + i)))) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
                param->popup = 1;
                param->count = 1;
                param->monIds[0] = monId;
                param->stat = 1;
                param->change = 1;
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersJustified[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerJustified },
};

const BattleEventHandlerEntry *EventAddJustified(u32 *priority) {
    *priority = NELEMS(sHandlersJustified);
    return sHandlersJustified;
}

void HandlerJustified(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == TYPE_DARK) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->popup = 1;
        param->count = 1;
        param->monIds[0] = monId;
        param->stat = 1;
        param->change = 1;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersRattled[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerRattled },
};

const BattleEventHandlerEntry *EventAddRattled(u32 *priority) {
    *priority = NELEMS(sHandlersRattled);
    return sHandlersRattled;
}

void HandlerRattled(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 type;
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0) {
        type = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE);
        if (type == TYPE_DARK || type == TYPE_BUG || type == TYPE_GHOST) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            param->popup = 1;
            param->count = 1;
            param->monIds[0] = monId;
            param->stat = 5;
            param->change = 1;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersMummy[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerMummy },
};

const BattleEventHandlerEntry *EventAddMummy(u32 *priority) {
    *priority = NELEMS(sHandlersMummy);
    return sHandlersMummy;
}

void HandlerMummy(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 attackerId;
    BattleHandlerAbilityChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 && !BattleServerFlow_CheckMatchup(flow) &&
        getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 0)) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        if (GetBattleMonStat(GetBattleMon(flow, attackerId), BATTLEMON_ABILITY) != ABILITY_MUMMY) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ABILITY_CHANGE, monId);
            param->ability = 0x98;
            param->targetIndex = attackerId;
            BattleHandler_StringSetup(&param->string, 2, 0x1cf);
            BattleHandler_AddArg(&param->string, param->targetIndex);
            if (!IsAllyMonID(monId, attackerId)) {
                param->popup = 1;
            }
            BattleHandler_PopWork(flow, param);
        }
    }
}

void HandlerSapSipperCheckNoEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (CommonDamageRecoverCheck(flow, monId, 0xb)) {
        CommonTypeNoEffectRankUp(flow, monId, 1, 1);
    }
}

static const BattleEventHandlerEntry sHandlersSapSipper[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerSapSipperCheckNoEffect },
};

const BattleEventHandlerEntry *EventAddSapSipper(u32 *priority) {
    *priority = NELEMS(sHandlersSapSipper);
    return sHandlersSapSipper;
}

void HandlerPrankster(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 priority;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == 0) {
        priority = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_PRIORITY);
        BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE_PRIORITY, priority + 1);
    }
}

static const BattleEventHandlerEntry sHandlersPrankster[] = {
    { BATTLE_EVENT_GET_MOVE_PRIORITY, HandlerPrankster },
};

const BattleEventHandlerEntry *EventAddPrankster(u32 *priority) {
    *priority = NELEMS(sHandlersPrankster);
    return sHandlersPrankster;
}

void HandlerMagicBounceCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonMagicCoatCheckMoveEffect(item, flow, monId, data);
}

void HandlerMagicBounceWait(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    CommonMagicCoatWait(item, flow, monId, data);
}

void HandlerMagicBounceReflect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1)) {
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
        CommonMoveProtectedMessage(item, flow, monId, data);
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
    }
}

static const BattleEventHandlerEntry sHandlersMagicBounce[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerMagicBounceCheck },
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerMagicBounceWait },
    { BATTLE_EVENT_REFLECT_MOVE, HandlerMagicBounceReflect },
};

const BattleEventHandlerEntry *EventAddMagicBounce(u32 *priority) {
    *priority = NELEMS(sHandlersMagicBounce);
    return sHandlersMagicBounce;
}

void HandlerHarvest(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    BattleMon *mon;
    u16 berry;
    BattleHandlerSetItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        berry = GetConsumedItem(mon);
        if (berry != 0 && PML_ItemIsBerry(berry) && GetBattleMonHeldItem(mon) == 0) {
            if (GetWeather(flow) == 1 || AbilityEvent_RollEffectChance(flow, 50)) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_ITEM, monId);
                param->popup = 1;
                param->item = berry;
                param->targetIndex = monId;
                param->clearConsumed = 1;
                BattleHandler_StringSetup(&param->string, 2, 0x1db);
                BattleHandler_AddArg(&param->string, monId);
                BattleHandler_AddArg(&param->string, berry);
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersHarvest[] = {
    { BATTLE_EVENT_TURN_CHECK_END, HandlerHarvest },
};

const BattleEventHandlerEntry *EventAddHarvest(u32 *priority) {
    *priority = NELEMS(sHandlersHarvest);
    return sHandlersHarvest;
}

static const BattleEventHandlerEntry sHandlersHeavyMetal[] = {
    { BATTLE_EVENT_GET_WEIGHT_RATIO, HandlerHeavyMetal },
};

const BattleEventHandlerEntry *EventAddHeavyMetal(u32 *priority) {
    *priority = NELEMS(sHandlersHeavyMetal);
    return sHandlersHeavyMetal;
}

void HandlerHeavyMetal(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x2000);
    }
}

static const BattleEventHandlerEntry sHandlersLightMetal[] = {
    { BATTLE_EVENT_GET_WEIGHT_RATIO, HandlerLightMetal },
};

const BattleEventHandlerEntry *EventAddLightMetal(u32 *priority) {
    *priority = NELEMS(sHandlersLightMetal);
    return sHandlersLightMetal;
}

void HandlerLightMetal(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x800);
    }
}

void HandlerContrary(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        data[0] = BattleEventVar_RewriteValue(BATTLE_EVAR_AMOUNT, -BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT));
    }
}

static const BattleEventHandlerEntry sHandlersContrary[] = {
    { BATTLE_EVENT_STAT_CHANGE_VALUE, HandlerContrary },
};

const BattleEventHandlerEntry *EventAddContrary(u32 *priority) {
    *priority = NELEMS(sHandlersContrary);
    return sHandlersContrary;
}

void HandlerUnnerveMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        HandlerUnnerveRotationIn(item, flow, monId, data);
    }
}

void HandlerUnnerveRotationIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 opposingSide;
    BattleHandlerMessageParam *param;

    if (data[0] == 0) {
        opposingSide = GetOpposingSide(GetSideFromMonID(monId));
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_ADD, monId);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 1, 0xb0);
        BattleHandler_AddArg(&param->string, opposingSide);
        BattleHandler_PopWork(flow, param);
        BattleHandler_PushRun(flow, BATTLE_HANDLER_ABILITY_POPUP_REMOVE, monId);
        BattleEventItem_AttachSkipCheckHandler(item, HandlerUnnerveSkipCheck);
        data[0] = 1;
    }
}

BOOL HandlerUnnerveSkipCheck(BattleEventItem *item, BattleServerFlow *flow, u32 factorType, u32 event, u16 subId,
                             u8 monId) {
    if (factorType == BATTLE_EVENT_FACTOR_ITEM && !IsAllyMonID(HandlerGetMainModule(item), monId) &&
        PML_ItemIsBerry(subId)) {
        return TRUE;
    }
    return FALSE;
}

static const BattleEventHandlerEntry sHandlersUnnerve[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerUnnerveMemberIn },
    { BATTLE_EVENT_ROTATION_IN, HandlerUnnerveRotationIn },
    { BATTLE_EVENT_MEMBER_IN_PREVIOUS, HandlerUnnerveRotationIn },
};

const BattleEventHandlerEntry *EventAddUnnerve(u32 *priority) {
    *priority = NELEMS(sHandlersUnnerve);
    return sHandlersUnnerve;
}

void HandlerImposter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 pos;
    u8 targetId;
    BattleMon *target;
    BattleHandlerTransformParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        pos = BattleServerFlow_MonIDToPosition(flow, monId);
        targetId =
            BattleServerFlow_PositionToMonID(flow, GetFacingPosition(BattleServerFlow_GetBattleStyle(flow), pos));
        target = GetBattleMon(flow, targetId);
        if (!IsFainted(GetBattleMon(flow, monId)) && !IsFainted(target)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_TRANSFORM, monId);
            param->popup = 1;
            param->targetIndex = targetId;
            BattleHandler_StringSetup(&param->string, 2, 0x284);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_AddArg(&param->string, param->targetIndex);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersImposter[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerImposter },
};

const BattleEventHandlerEntry *EventAddImposter(u32 *priority) {
    *priority = NELEMS(sHandlersImposter);
    return sHandlersImposter;
}

static const BattleEventHandlerEntry sHandlersIllusion[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerIllusionDamage },
    { BATTLE_EVENT_GASTRO_ACID_CONFIRMED, HandlerIllusionGastroAcid },
    { BATTLE_EVENT_CHANGE_ABILITY_BEFORE, HandlerIllusionChangeAbility },
};

const BattleEventHandlerEntry *EventAddIllusion(u32 *priority) {
    *priority = NELEMS(sHandlersIllusion);
    return sHandlersIllusion;
}

void HandlerIllusionDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0) {
        CommonIllusionBreak(item, flow, monId);
    }
}

void HandlerIllusionGastroAcid(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        CommonIllusionBreak(item, flow, monId);
    }
}

void HandlerIllusionChangeAbility(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_NEW_ABILITY) != BattleEventItem_GetSubID(item) &&
        BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        CommonIllusionBreak(item, flow, monId);
    }
}

void CommonIllusionBreak(BattleEventItem *item, BattleServerFlow *flow, u8 monId) {
    BattleHandlerIllusionBreakParam *param;

    if (IsIllusionEnabled(GetBattleMon(flow, monId))) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ILLUSION_BREAK, monId);
        param->monIndex = monId;
        BattleHandler_StringSetup(&param->string, 2, 0x1de);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersVictoryStar[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerVictoryStar },
};

const BattleEventHandlerEntry *EventAddVictoryStar(u32 *priority) {
    *priority = NELEMS(sHandlersVictoryStar);
    return sHandlersVictoryStar;
}

void HandlerVictoryStar(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *data) {
    u8 attackerId;

    attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
    if (IsAllyMonID(monId, attackerId)) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x119a);
    }
}
