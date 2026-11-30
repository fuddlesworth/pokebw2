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
#include "battle/handler/handler_move_handlers.h"
#include "battle/handler/handler_side_handlers.h"
#include "battle/record/record_faint_record.h"
#include "battle/record/record_move_record.h"
#include "battle/select/select_position_pokemon.h"
#include "battle/server/server_calculation.h"
#include "battle/server/server_flow.h"
#include "battle/server/server_handler_work.h"
#include "constants/abilities.h"
#include "constants/battle.h"
#include "constants/battle_view_effects.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/types.h"
#include "gfl/gfl_gf_standard.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"

// One move's handlers: the move and the function that returns its table
typedef struct MoveEventAddEntry {
    u16 move;
    const BattleEventHandlerEntry *(*eventAdd)(u32 *numberHandlers);
} MoveEventAddEntry;

// The slot BattleMon_FindMoveSlot returns for a move the mon doesn't have, past its four

// The states BattleMon_GetSemiInvulnFlag returns for a mon out of reach, which are also the additional-condition
// flags that set them (btl_pokeparam.c: in the air, underground, under water and vanished, and 0x10 for none)
enum {
    BATTLE_SEMI_INVULN_AIR = 3,
    BATTLE_SEMI_INVULN_UNDERWATER = 4,
    BATTLE_SEMI_INVULN_UNDERGROUND = 5,
};

// The battle's terrain, BattleFieldEnv.terrain: a stage of the background's data, which a wild battle's tile class
// picks (ov036's GetTileEncounterType) and which special battles set by hand, 14 by the PWT, the films and the link
// battles and 18 and 19 by Black 2's tower and White 2's tree hollow. Its values keep their numbers until that data
// names them: 15 and 16 are set nowhere. See HandlerCamouflage, CommonSecretPowerGetParams and HandlerNaturePower.

static BOOL DoesMoveEventExist(u8 monId, u16 move, u8 *found);
static void RemoveHandlerForce(u8 monId, u16 move);
static const BattleEventHandlerEntry *EventAddConversion(u32 *priority);
static void HandlerConversion(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCamouflage(u32 *priority);
static void HandlerCamouflage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTrickRoom(u32 *priority);
static void HandlerTrickRoom(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGravity(u32 *priority);
static void HandlerGravity(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWaterSport(u32 *priority);
static void HandlerWaterSport(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMudSport(u32 *priority);
static void HandlerMudSport(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDefog(u32 *priority);
static void HandlerDefog(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBrickBreak(u32 *priority);
static void HandlerBrickBreakStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBrickBreakEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBrickBreakCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static BOOL HandlerBrickBreakSkipCheck(BattleEventItem *item, BattleServerFlow *flow, u32 factorType, u32 event,
                                       u16 subId, u8 monId);
static const BattleEventHandlerEntry *EventJumpKickAdd(u32 *priority);
static void HandlerJumpKickMiss(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonJumpKickEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMimic(u32 *priority);
static void HandlerMimic(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSketch(u32 *priority);
static void HandlerSketch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFollowMe(u32 *priority);
static void HandlerFollowMeCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFollowMeTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFollowMeBaitTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFollowMeTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRefresh(u32 *priority);
static void HandlerRefresh(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSpiderWeb(u32 *priority);
static void HandlerSpiderWeb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHaze(u32 *priority);
static void HandlerHaze(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSplash(u32 *priority);
static void HandlerSplash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCurse(u32 *priority);
static void HandlerCurseMoveParam(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerCurse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddThunderWave(u32 *priority);
static void HandlerThunderWave(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWorrySeed(u32 *priority);
static void HandlerWorrySeedCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWorrySeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDreamEater(u32 *priority);
static void HandlerDreamEater(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerDreamEaterSubstituteCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCaptivate(u32 *priority);
static void HandlerCaptivate(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTriAttack(u32 *priority);
static void HandlerTriAttack(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSecretPower(u32 *priority);
static u8 CommonSecretPowerGetParams(BattleServerFlow *flow, u8 *kind, u8 *arg);
static void HandlerSecretPowerStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSecretPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddChatter(u32 *priority);
static void HandlerChatter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBind(u32 *priority);
static void HandlerBind(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBindTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWhirlpool(u32 *priority);
static void HandlerWhirlpoolDiveCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWhirlpoolPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSuperFang(u32 *priority);
static void HandlerSuperFang(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDragonRage(u32 *priority);
static void HandlerDragonRage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSonicBoom(u32 *priority);
static void HandlerSonicBoom(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddEndeavor(u32 *priority);
static void HandlerEndeavorCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerEndeavor(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSeismicToss(u32 *priority);
static void HandlerSeismicToss(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPsywave(u32 *priority);
static void HandlerPsywave(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddStockpile(u32 *priority);
static void HandlerStockpileCheckCount(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerStockpileIncreaseStats(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSpitUp(u32 *priority);
static void HandlerSpitUpStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSpitUpPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSpitUpResetStats(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSwallow(u32 *priority);
static void HandlerSwallow(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCounter(u32 *priority);
static void HandlerCounterStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerCounterSetTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerCounterCalculationDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMirrorCoat(u32 *priority);
static void HandlerMirrorCoatStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMirrorCoatSetTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMirrorCoatCalculationDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMetalBurst(u32 *priority);
static void HandlerMetalBurstStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMetalBurstSetTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMetalBurstCalculationDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonCounterStart(BattleServerFlow *flow, u8 monId, s32 *work, u32 category);
static void CommonCounterSetTarget(BattleServerFlow *flow, u8 monId, s32 *work, u32 category);
static void CommonCounterCalculationDamage(BattleServerFlow *flow, u8 monId, s32 *work, u32 category, u32 ratio);
static BOOL CommonCounterCheckDamageRecieved(BattleMon *mon, u32 category, BattleMonDamageRecord *record);
static const BattleEventHandlerEntry *EventAddLastJoinAvenue(u32 *priority);
static void HandlerLastJoinAvenue(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSnore(u32 *priority);
static void HandlerSnoreCheck1(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSnoreCheck2(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddNightmare(u32 *priority);
static void HandlerNightmareNoEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSuckerPunch(u32 *priority);
static void HandlerSuckerPunch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPursuit(u32 *priority);
static void HandlerPursuitStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPursuitHitCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPursuitPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddExplosion(u32 *priority);
static void HandlerExplosionDamageDetermine(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerExplosionStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerExplosionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFocusEnergy(u32 *priority);
static void HandlerFocusEnergy(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCharge(u32 *priority);
static void HandlerCharge(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerChargePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerChargeStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerChargeEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPerishSong(u32 *priority);
static void HandlerPerishSongStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBypassSubstitute(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLeechSeed(u32 *priority);
static void HandlerLeechSeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPayDay(u32 *priority);
static void HandlerPayDay(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRage(u32 *priority);
static void HandlerRageStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerRageBuild(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerRageEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAquaRing(u32 *priority);
static void HandlerAquaRing(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddThrash(u32 *priority);
static void HandlerThrash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerThrashEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerThrashTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddUproar(u32 *priority);
static void HandlerUproar(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerUproarEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerUproarUnlock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerUproarPreventSleep(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerUproarYawnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRollout(u32 *priority);
static void HandlerRolloutStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerRolloutMiss(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerRolloutEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerRolloutUnlock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerRolloutPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTripleKick(u32 *priority);
static void HandlerTripleKickPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerTripleKickHitCount(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGyroBall(u32 *priority);
static void HandlerGyroBall(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRevenge(u32 *priority);
static void HandlerRevenge(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFlail(u32 *priority);
static void HandlerFlail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFacade(u32 *priority);
static void HandlerFacade(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPayback(u32 *priority);
static void HandlerPayback(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddEruption(u32 *priority);
static void HandlerEruption(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCrushGrip(u32 *priority);
static void HandlerCrushGrip(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBrine(u32 *priority);
static void HandlerBrine(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddReturn(u32 *priority);
static void HandlerReturn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFrustration(u32 *priority);
static void HandlerFrustration(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWakeUpSlap(u32 *priority);
static void HandlerWakeUpSlapPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWakeUpSlapSleepCure(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSmellingSalts(u32 *priority);
static void HandlerSmellingSaltsPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSmellingSaltsParaCure(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPresent(u32 *priority);
static void HandlerPresentRandomCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPresentHeal(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPresentPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTrumpCard(u32 *priority);
static void HandlerTrumpCard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPunishment(u32 *priority);
static void HandlerPunishment(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFuryCutter(u32 *priority);
static void HandlerFuryCutter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAssurance(u32 *priority);
static void HandlerAssurance(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLowKick(u32 *priority);
static void HandlerLowKick(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWeatherBall(u32 *priority);
static void HandlerWeatherBallType(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWeatherBallPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTwister(u32 *priority);
static void HandlerTwisterFlyCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerTwisterPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSkyUppercut(u32 *priority);
static void HandlerSkyUppercut(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddThunder(u32 *priority);
static void HandlerThunderFlyCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerThunderRainCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerThunderSunCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBlizzard(u32 *priority);
static void HandlerBlizzard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddEarthquake(u32 *priority);
static void HandlerEarthquakeDigCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerEarthquakeDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddJudgement(u32 *priority);
static void HandlerJudgement(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTechnoBlast(u32 *priority);
static void HandlerTechnoBlast(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHiddenPower(u32 *priority);
static void HandlerHiddenPowerType(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerHiddenPowerPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddNaturalGift(u32 *priority);
static void HandlerNaturalGiftCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerNaturalGiftType(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerNaturalGiftPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerNaturalGiftEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddKnockOff(u32 *priority);
static void HandlerKnockOff(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMagicCoat(u32 *priority);
static void HandlerMagicCoatCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMagicCoat(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMagicCoatWait(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMagicCoatReflect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMagicCoatTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSnatch(u32 *priority);
static void HandlerSnatch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSnatchCheckMoveEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSnatchStealMove(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSnatchTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddThief(u32 *priority);
static void HandlerThiefStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerThief(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTrick(u32 *priority);
static void HandlerTrick(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMagnitude(u32 *priority);
static void HandlerMagnitudeEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMagnitudePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSurf(u32 *priority);
static void HandlerSurfDiveCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSurfPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddStomp(u32 *priority);
static void HandlerStomp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFalseSwipe(u32 *priority);
static void HandlerFalseSwipe(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddEndure(u32 *priority);
static void HandlerEndure(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerEndureCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerEndureTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddProtect(u32 *priority);
static void HandlerProtectStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerProtectCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerProtectResetCounter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerProtect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void IncrementProtectCounter(BattleServerFlow *flow, u8 monId, BOOL checkPreviousResult);
static const BattleEventHandlerEntry *EventAddBide(u32 *priority);
static void HandlerBide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBideTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBideCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBideTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBideDamageRecieved(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBideCalculationDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBideFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static u8 GetBideTargetID(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void BideEnd(BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRecycle(u32 *priority);
static void HandlerRecycle(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPsychoShift(u32 *priority);
static void HandlerPsychoShift(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPainSplit(u32 *priority);
static void HandlerPainSplit(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventBellyDrum(u32 *priority);
static void HandlerBellyDrum(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFeint(u32 *priority);
static void HandlerFeintBreakProtect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFeintTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFeintResetProtectCounter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAcupressure(u32 *priority);
static void HandlerAcupressure(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRest(u32 *priority);
static void HandlerRestCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerRest(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAttract(u32 *priority);
static void HandlerAttractCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddConversion2(u32 *priority);
static void HandlerConversion2(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddEncore(u32 *priority);
static void HandlerEncore(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTaunt(u32 *priority);
static void HandlerTaunt(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTorment(u32 *priority);
static void HandlerTorment(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDisable(u32 *priority);
static void HandlerDisable(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddImprison(u32 *priority);
static void HandlerImprison(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAromatherapy(u32 *priority);
static void HandlerAromatherapy(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHealBell(u32 *priority);
static void HandlerHealBell(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonCureAllyMonStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u16 message);
static u8 CheckMonStatus(BattleParty *party, u8 pos, u8 max, u8 *monIds);
static const BattleEventHandlerEntry *EventAddMemento(u32 *priority);
static void HandlerMemento(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSpite(u32 *priority);
static void HandlerSpite(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPsychUp(u32 *priority);
static void HandlerPsychUp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHeartSwap(u32 *priority);
static void HandlerHeartSwap(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPowerSwap(u32 *priority);
static void HandlerPowerSwap(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGuardSwap(u32 *priority);
static void HandlerGuardSwap(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPowerTrick(u32 *priority);
static void HandlerPowerTrick(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPowerSplit(u32 *priority);
static void HandlerPowerSplit(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGuardSplit(u32 *priority);
static void HandlerGuardSplit(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLockOn(u32 *priority);
static void HandlerLockOn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddReflect(u32 *priority);
static void HandlerReflect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLightScreen(u32 *priority);
static void HandlerLightScreen(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSafeguard(u32 *priority);
static void HandlerSafeguard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMist(u32 *priority);
static void HandlerMist(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTailwind(u32 *priority);
static void HandlerTailwind(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLuckyChant(u32 *priority);
static void HandlerLuckyChant(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSpikes(u32 *priority);
static void HandlerSpikes(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddToxicSpikes(u32 *priority);
static void HandlerToxicSpikes(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddStealthRock(u32 *priority);
static void HandlerStealthRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWideGuard(u32 *priority);
static void HandlerWideGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonCreateSideEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u8 side,
                                   u32 effect, BattleCondition cont, u16 message);
static const BattleEventHandlerEntry *EventAddTransform(u32 *priority);
static void HandlerTransform(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLunarDance(u32 *priority);
static void HandlerLunarDance(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHealingWish(u32 *priority);
static void HandlerHealingWish(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWish(u32 *priority);
static void HandlerWish(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFutureSight(u32 *priority);
static void HandlerFutureSight(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFutureSightLand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonDelayAttack(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u8 targetPosition);
static const BattleEventHandlerEntry *EventAddDoomDesire(u32 *priority);
static void HandlerDoomDesire(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerDoomDesireLand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGastroAcid(u32 *priority);
static void HandlerGastroAcid(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRolePlay(u32 *priority);
static void HandlerRolePlay(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddUturn(u32 *priority);
static void HandlerUturn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRapidSpin(u32 *priority);
static void HandlerRapidSpin(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBatonPass(u32 *priority);
static void HandlerBatonPass(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTeleport(u32 *priority);
static void HandlerTeleportCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerTeleport(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerTeleportExitText(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFling(u32 *priority);
static void HandlerFlingCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFlingPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFlingStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFlingDamageAfter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFlingEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMagnetRise(u32 *priority);
static void HandlerMagnetRiseCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMagnetRise(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHelpingHand(u32 *priority);
static void HandlerHelpingHandSkip(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerHelpingHandCheckInvuln(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerHelpingHandReady(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerHelpingHandPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerHelpingHandTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBeatUp(u32 *priority);
static void HandlerBeatUp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBeatUpPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static BattleMon *CommonBeatUpGetParam(BattleServerFlow *flow, u8 monId, u8 index);
static const BattleEventHandlerEntry *EventAddFakeOut(u32 *priority);
static void HandlerFakeOut(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMorningSun(u32 *priority);
static void HandlerMorningSun(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFly(u32 *priority);
static void HandlerFly(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFlyRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddShadowForce(u32 *priority);
static void HandlerShadowForce(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerShadowForceRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerShadowForceEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBounce(u32 *priority);
static void HandlerBounce(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBounceRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDive(u32 *priority);
static void HandlerDive(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerDiveRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDig(u32 *priority);
static void HandlerDig(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerDigRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSolarBeam(u32 *priority);
static void HandlerSolarBeamSunCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSolarBeamCharge(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSolarBeamPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRazorWind(u32 *priority);
static void HandlerRazorWindCharge(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSkyAttack(u32 *priority);
static void HandlerSkyAttack(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSkullBash(u32 *priority);
static void HandlerSkullBash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPluck(u32 *priority);
static void HandlerPluck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddStruggle(u32 *priority);
static void HandlerStruggleRecoil(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerStruggleStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerStruggleMoveParam(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDestinyBond(u32 *priority);
static void HandlerDestinyBondReady(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerDestinyBondStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerDestinyBondDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGrudge(u32 *priority);
static void HandlerGrudgeReady(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerGrudgeReducePP(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMinimize(u32 *priority);
static void HandlerMinimize(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDefenseCurl(u32 *priority);
static void HandlerDefenseCurl(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRoost(u32 *priority);
static void HandlerRoost(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFocusPunch(u32 *priority);
static void HandlerFocuspunch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMetronome(u32 *priority);
static void HandlerMetronome(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMetronomeTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddNaturePower(u32 *priority);
static void HandlerNaturePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerNaturePowerTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAssist(u32 *priority);
static void HandlerAssist(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSleepTalk(u32 *priority);
static void HandlerSleepTalk(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMirrorMove(u32 *priority);
static void HandlerMirrorMove(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMeFirst(u32 *priority);
static void HandlerMeFirst(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMeFirstPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCopycat(u32 *priority);
static void HandlerCopycat(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAncientPower(u32 *priority);
static void HandlerAncientPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddVenoshock(u32 *priority);
static void HandlerVenoshock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHex(u32 *priority);
static void HandlerHex(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAcrobatics(u32 *priority);
static void HandlerAcrobatics(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddStoredPower(u32 *priority);
static void HandlerStoredPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHeavySlam(u32 *priority);
static void HandlerHeavySlam(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddElectroBall(u32 *priority);
static void HandlerElectroBall(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddEchoedVoice(u32 *priority);
static void HandlerEchoedVoice(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRetaliate(u32 *priority);
static void HandlerRetaliate(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFoulPlay(u32 *priority);
static void HandlerFoulPlay(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSoak(u32 *priority);
static void HandlerSoak(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSimpleBeam(u32 *priority);
static void HandlerSimpleBeam(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddEntrainment(u32 *priority);
static void HandlerEntrainment(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddClearSmog(u32 *priority);
static void HandlerClearSmog(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddIncinerate(u32 *priority);
static void HandlerIncinerate(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCircleThrow(u32 *priority);
static void HandlerCircleThrow(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSmackDown(u32 *priority);
static void HandlerSmackDown(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddShellSmash(u32 *priority);
static void HandlerShellSmash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddReflectType(u32 *priority);
static void HandlerReflectType(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAutotomize(u32 *priority);
static void HandlerAutotomize(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPsyshock(u32 *priority);
static void HandlerPsyshock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddChipAway(u32 *priority);
static void HandlerChipAwayCalculationDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerChipAwayHitCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWonderRoom(u32 *priority);
static void HandlerWonderRoom(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMagicRoom(u32 *priority);
static void HandlerMagicRoom(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFlameBurst(u32 *priority);
static void HandlerFlameBurst(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSynchronoise(u32 *priority);
static void HandlerSynchronoise(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBestow(u32 *priority);
static void HandlerBestow(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFinalGambit(u32 *priority);
static void HandlerFinalGambit(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAfterYou(u32 *priority);
static void HandlerAfterYou(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddQuash(u32 *priority);
static void HandlerQuash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRound(u32 *priority);
static void HandlerRound(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerRoundPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddQuickGuard(u32 *priority);
static void HandlerQuickGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAllySwitch(u32 *priority);
static void HandlerAllySwitch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTelekinesis(u32 *priority);
static void HandlerTelekinesisCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerTelekinesis(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSkyDrop(u32 *priority);
static void HandlerSkyDropGrabFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSkyDropGrab(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSkyDropRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSkyDropTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSkyDropCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSkyDropTypeCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRelicSong(u32 *priority);
static void HandlerRelicSong(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddForesight(u32 *priority);
static void HandlerForesight(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMiracleEye(u32 *priority);
static void HandlerMiracleEye(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGrowth(u32 *priority);
static void HandlerGrowth(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFreezeShock(u32 *priority);
static void HandlerFreezeShock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFusionFlare(u32 *priority);
static void HandlerFusionFlare(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static u32 GetPledgeComboEffect(u16 move, u16 partnerMove);
static const BattleEventHandlerEntry *EventAddWaterPledge(u32 *priority);
static void HandlerWaterPledgeCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWaterPledgeDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWaterPledgeTypeMatch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWaterPledgePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWaterPledgeChangeEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWaterPledgeFieldEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);

static const MoveEventAddEntry sMoveEventAddTable[] = {
    { MOVE_CONVERSION, EventAddConversion },
    { MOVE_CAMOUFLAGE, EventAddCamouflage },
    { MOVE_HAZE, EventAddHaze },
    { MOVE_DREAM_EATER, EventAddDreamEater },
    { MOVE_TRI_ATTACK, EventAddTriAttack },
    { MOVE_SECRET_POWER, EventAddSecretPower },
    { MOVE_CHATTER, EventAddChatter },
    { MOVE_SUPER_FANG, EventAddSuperFang },
    { MOVE_DRAGON_RAGE, EventAddDragonRage },
    { MOVE_SEISMIC_TOSS, EventAddSeismicToss },
    { MOVE_NIGHT_SHADE, EventAddSeismicToss },
    { MOVE_PSYWAVE, EventAddPsywave },
    { MOVE_SNORE, EventAddSnore },
    { MOVE_LAST_RESORT, EventAddLastJoinAvenue },
    { MOVE_FLAIL, EventAddFlail },
    { MOVE_REVERSAL, EventAddFlail },
    { MOVE_FALSE_SWIPE, EventAddFalseSwipe },
    { MOVE_SPIDER_WEB, EventAddSpiderWeb },
    { MOVE_MEAN_LOOK, EventAddSpiderWeb },
    { MOVE_BLOCK, EventAddSpiderWeb },
    { MOVE_ENDURE, EventAddEndure },
    { MOVE_SONIC_BOOM, EventAddSonicBoom },
    { MOVE_FAKE_OUT, EventAddFakeOut },
    { MOVE_ENDEAVOR, EventAddEndeavor },
    { MOVE_ERUPTION, EventAddEruption },
    { MOVE_WATER_SPOUT, EventAddEruption },
    { MOVE_REFRESH, EventAddRefresh },
    { MOVE_MORNING_SUN, EventAddMorningSun },
    { MOVE_MOONLIGHT, EventAddMorningSun },
    { MOVE_SYNTHESIS, EventAddMorningSun },
    { MOVE_WRING_OUT, EventAddCrushGrip },
    { MOVE_CRUSH_GRIP, EventAddCrushGrip },
    { MOVE_WEATHER_BALL, EventAddWeatherBall },
    { MOVE_PROTECT, EventAddProtect },
    { MOVE_DETECT, EventAddProtect },
    { MOVE_SPLASH, EventAddSplash },
    { MOVE_CURSE, EventAddCurse },
    { MOVE_THRASH, EventAddThrash },
    { MOVE_UPROAR, EventAddUproar },
    { MOVE_PETAL_DANCE, EventAddThrash },
    { MOVE_OUTRAGE, EventAddThrash },
    { MOVE_BRINE, EventAddBrine },
    { MOVE_WAKE_UP_SLAP, EventAddWakeUpSlap },
    { MOVE_SMELLING_SALT, EventAddSmellingSalts },
    { MOVE_ACUPRESSURE, EventAddAcupressure },
    { MOVE_TRUMP_CARD, EventAddTrumpCard },
    { MOVE_FLY, EventAddFly },
    { MOVE_BOUNCE, EventAddBounce },
    { MOVE_DIVE, EventAddDive },
    { MOVE_DIG, EventAddDig },
    { MOVE_SOLAR_BEAM, EventAddSolarBeam },
    { MOVE_RAZOR_WIND, EventAddRazorWind },
    { MOVE_SKY_ATTACK, EventAddSkyAttack },
    { MOVE_SKULL_BASH, EventAddSkullBash },
    { MOVE_ENCORE, EventAddEncore },
    { MOVE_TWISTER, EventAddTwister },
    { MOVE_GUST, EventAddTwister },
    { MOVE_EARTHQUAKE, EventAddEarthquake },
    { MOVE_SURF, EventAddSurf },
    { MOVE_SKY_UPPERCUT, EventAddSkyUppercut },
    { MOVE_MAGNITUDE, EventAddMagnitude },
    { MOVE_FEINT, EventAddFeint },
    { MOVE_SHADOW_FORCE, EventAddShadowForce },
    { MOVE_STRUGGLE, EventAddStruggle },
    { MOVE_PUNISHMENT, EventAddPunishment },
    { MOVE_TAUNT, EventAddTaunt },
    { MOVE_CAPTIVATE, EventAddCaptivate },
    { MOVE_BELLY_DRUM, EventBellyDrum },
    { MOVE_DESTINY_BOND, EventAddDestinyBond },
    { MOVE_FACADE, EventAddFacade },
    { MOVE_PAYBACK, EventAddPayback },
    { MOVE_HIDDEN_POWER, EventAddHiddenPower },
    { MOVE_MINIMIZE, EventAddMinimize },
    { MOVE_DEFENSE_CURL, EventAddDefenseCurl },
    { MOVE_STOMP, EventAddStomp },
    { MOVE_NIGHTMARE, EventAddNightmare },
    { MOVE_SUCKER_PUNCH, EventAddSuckerPunch },
    { MOVE_ROLLOUT, EventAddRollout },
    { MOVE_ICE_BALL, EventAddRollout },
    { MOVE_AROMATHERAPY, EventAddAromatherapy },
    { MOVE_HEAL_BELL, EventAddHealBell },
    { MOVE_MEMENTO, EventAddMemento },
    { MOVE_SPITE, EventAddSpite },
    { MOVE_REST, EventAddRest },
    { MOVE_LOCK_ON, EventAddLockOn },
    { MOVE_MIND_READER, EventAddLockOn },
    { MOVE_REFLECT, EventAddReflect },
    { MOVE_LIGHT_SCREEN, EventAddLightScreen },
    { MOVE_SAFEGUARD, EventAddSafeguard },
    { MOVE_MIST, EventAddMist },
    { MOVE_TAILWIND, EventAddTailwind },
    { MOVE_RETURN, EventAddReturn },
    { MOVE_FRUSTRATION, EventAddFrustration },
    { MOVE_PRESENT, EventAddPresent },
    { MOVE_TORMENT, EventAddTorment },
    { MOVE_IMPRISON, EventAddImprison },
    { MOVE_GRAVITY, EventAddGravity },
    { MOVE_GRUDGE, EventAddGrudge },
    { MOVE_HELPING_HAND, EventAddHelpingHand },
    { MOVE_GASTRO_ACID, EventAddGastroAcid },
    { MOVE_ROLE_PLAY, EventAddRolePlay },
    { MOVE_SPIKES, EventAddSpikes },
    { MOVE_TOXIC_SPIKES, EventAddToxicSpikes },
    { MOVE_STEALTH_ROCK, EventAddStealthRock },
    { MOVE_ROOST, EventAddRoost },
    { MOVE_MAGNET_RISE, EventAddMagnetRise },
    { MOVE_FURY_CUTTER, EventAddFuryCutter },
    { MOVE_PSYCHO_SHIFT, EventAddPsychoShift },
    { MOVE_ASSURANCE, EventAddAssurance },
    { MOVE_CONVERSION_2, EventAddConversion2 },
    { MOVE_COUNTER, EventAddCounter },
    { MOVE_MIRROR_COAT, EventAddMirrorCoat },
    { MOVE_METAL_BURST, EventAddMetalBurst },
    { MOVE_REVENGE, EventAddRevenge },
    { MOVE_AVALANCHE, EventAddRevenge },
    { MOVE_TRIPLE_KICK, EventAddTripleKick },
    { MOVE_GYRO_BALL, EventAddGyroBall },
    { MOVE_PAIN_SPLIT, EventAddPainSplit },
    { MOVE_FOLLOW_ME, EventAddFollowMe },
    { MOVE_WORRY_SEED, EventAddWorrySeed },
    { MOVE_THUNDER_WAVE, EventAddThunderWave },
    { MOVE_PSYCH_UP, EventAddPsychUp },
    { MOVE_HEART_SWAP, EventAddHeartSwap },
    { MOVE_POWER_SWAP, EventAddPowerSwap },
    { MOVE_GUARD_SWAP, EventAddGuardSwap },
    { MOVE_ATTRACT, EventAddAttract },
    { MOVE_JUDGMENT, EventAddJudgement },
    { MOVE_NATURAL_GIFT, EventAddNaturalGift },
    { MOVE_KNOCK_OFF, EventAddKnockOff },
    { MOVE_DISABLE, EventAddDisable },
    { MOVE_THIEF, EventAddThief },
    { MOVE_COVET, EventAddThief },
    { MOVE_TRICK, EventAddTrick },
    { MOVE_SWITCHEROO, EventAddTrick },
    { MOVE_MIMIC, EventAddMimic },
    { MOVE_SKETCH, EventAddSketch },
    { MOVE_JUMP_KICK, EventJumpKickAdd },
    { MOVE_HI_JUMP_KICK, EventJumpKickAdd },
    { MOVE_DEFOG, EventAddDefog },
    { MOVE_BRICK_BREAK, EventAddBrickBreak },
    { MOVE_TRICK_ROOM, EventAddTrickRoom },
    { MOVE_WATER_SPORT, EventAddWaterSport },
    { MOVE_MUD_SPORT, EventAddMudSport },
    { MOVE_CHARGE, EventAddCharge },
    { MOVE_PERISH_SONG, EventAddPerishSong },
    { MOVE_LEECH_SEED, EventAddLeechSeed },
    { MOVE_BEAT_UP, EventAddBeatUp },
    { MOVE_AQUA_RING, EventAddAquaRing },
    { MOVE_LUNAR_DANCE, EventAddLunarDance },
    { MOVE_HEALING_WISH, EventAddHealingWish },
    { MOVE_METRONOME, EventAddMetronome },
    { MOVE_NATURE_POWER, EventAddNaturePower },
    { MOVE_ASSIST, EventAddAssist },
    { MOVE_MIRROR_MOVE, EventAddMirrorMove },
    { MOVE_ME_FIRST, EventAddMeFirst },
    { MOVE_COPYCAT, EventAddCopycat },
    { MOVE_SLEEP_TALK, EventAddSleepTalk },
    { MOVE_LOW_KICK, EventAddLowKick },
    { MOVE_GRASS_KNOT, EventAddLowKick },
    { MOVE_FOCUS_PUNCH, EventAddFocusPunch },
    { MOVE_STOCKPILE, EventAddStockpile },
    { MOVE_SPIT_UP, EventAddSpitUp },
    { MOVE_SWALLOW, EventAddSwallow },
    { MOVE_FUTURE_SIGHT, EventAddFutureSight },
    { MOVE_DOOM_DESIRE, EventAddDoomDesire },
    { MOVE_RECYCLE, EventAddRecycle },
    { MOVE_PURSUIT, EventAddPursuit },
    { MOVE_PAY_DAY, EventAddPayDay },
    { MOVE_BIDE, EventAddBide },
    { MOVE_SNATCH, EventAddSnatch },
    { MOVE_MAGIC_COAT, EventAddMagicCoat },
    { MOVE_TELEPORT, EventAddTeleport },
    { MOVE_U_TURN, EventAddUturn },
    { MOVE_BATON_PASS, EventAddBatonPass },
    { MOVE_PLUCK, EventAddPluck },
    { MOVE_BUG_BITE, EventAddPluck },
    { MOVE_FLING, EventAddFling },
    { MOVE_WRAP, EventAddBind },
    { MOVE_BIND, EventAddBind },
    { MOVE_FIRE_SPIN, EventAddBind },
    { MOVE_CLAMP, EventAddBind },
    { MOVE_SAND_TOMB, EventAddBind },
    { MOVE_MAGMA_STORM, EventAddBind },
    { MOVE_WHIRLPOOL, EventAddWhirlpool },
    { MOVE_RAPID_SPIN, EventAddRapidSpin },
    { MOVE_WHIRLWIND, EventAddRapidSpin },
    { MOVE_POWER_TRICK, EventAddPowerTrick },
    { MOVE_TRANSFORM, EventAddTransform },
    { MOVE_EXPLOSION, EventAddExplosion },
    { MOVE_SELFDESTRUCT, EventAddExplosion },
    { MOVE_FOCUS_ENERGY, EventAddFocusEnergy },
    { MOVE_RAGE, EventAddRage },
    { MOVE_ANCIENT_POWER, EventAddAncientPower },
    { MOVE_OMINOUS_WIND, EventAddAncientPower },
    { MOVE_SILVER_WIND, EventAddAncientPower },
    { MOVE_THUNDER, EventAddThunder },
    { MOVE_BLIZZARD, EventAddBlizzard },
    { MOVE_WISH, EventAddWish },
    { MOVE_LUCKY_CHANT, EventAddLuckyChant },
    { MOVE_FORESIGHT, EventAddForesight },
    { MOVE_ODOR_SLEUTH, EventAddForesight },
    { MOVE_MIRACLE_EYE, EventAddMiracleEye },
    { MOVE_GROWTH, EventAddGrowth },
    { MOVE_VENOSHOCK, EventAddVenoshock },
    { MOVE_RAGE_POWDER, EventAddFollowMe },
    { MOVE_SOAK, EventAddSoak },
    { MOVE_SIMPLE_BEAM, EventAddSimpleBeam },
    { MOVE_ENTRAINMENT, EventAddEntrainment },
    { MOVE_CLEAR_SMOG, EventAddClearSmog },
    { MOVE_STORED_POWER, EventAddStoredPower },
    { MOVE_SHELL_SMASH, EventAddShellSmash },
    { MOVE_HEX, EventAddHex },
    { MOVE_ACROBATICS, EventAddAcrobatics },
    { MOVE_VOLT_SWITCH, EventAddUturn },
    { MOVE_WIDE_GUARD, EventAddWideGuard },
    { MOVE_REFLECT_TYPE, EventAddReflectType },
    { MOVE_POWER_SPLIT, EventAddPowerSplit },
    { MOVE_GUARD_SPLIT, EventAddGuardSplit },
    { MOVE_AUTOTOMIZE, EventAddAutotomize },
    { MOVE_HEAVY_SLAM, EventAddHeavySlam },
    { MOVE_HEAT_CRASH, EventAddHeavySlam },
    { MOVE_WONDER_ROOM, EventAddWonderRoom },
    { MOVE_MAGIC_ROOM, EventAddMagicRoom },
    { MOVE_PSYSHOCK, EventAddPsyshock },
    { MOVE_PSYSTRIKE, EventAddPsyshock },
    { MOVE_FLAME_BURST, EventAddFlameBurst },
    { MOVE_ELECTRO_BALL, EventAddElectroBall },
    { MOVE_SYNCHRONOISE, EventAddSynchronoise },
    { MOVE_CHIP_AWAY, EventAddChipAway },
    { MOVE_SACRED_SWORD, EventAddChipAway },
    { MOVE_ECHOED_VOICE, EventAddEchoedVoice },
    { MOVE_INCINERATE, EventAddIncinerate },
    { MOVE_BESTOW, EventAddBestow },
    { MOVE_CIRCLE_THROW, EventAddCircleThrow },
    { MOVE_DRAGON_TAIL, EventAddCircleThrow },
    { MOVE_RETALIATE, EventAddRetaliate },
    { MOVE_FOUL_PLAY, EventAddFoulPlay },
    { MOVE_SMACK_DOWN, EventAddSmackDown },
    { MOVE_FINAL_GAMBIT, EventAddFinalGambit },
    { MOVE_AFTER_YOU, EventAddAfterYou },
    { MOVE_QUASH, EventAddQuash },
    { MOVE_ROUND, EventAddRound },
    { MOVE_QUICK_GUARD, EventAddQuickGuard },
    { MOVE_ALLY_SWITCH, EventAddAllySwitch },
    { MOVE_TELEKINESIS, EventAddTelekinesis },
    { MOVE_SKY_DROP, EventAddSkyDrop },
    { MOVE_STEAMROLLER, EventAddStomp },
    { MOVE_HURRICANE, EventAddThunder },
    { MOVE_SECRET_SWORD, EventAddPsyshock },
    { MOVE_RELIC_SONG, EventAddRelicSong },
    { MOVE_TECHNO_BLAST, EventAddTechnoBlast },
    { MOVE_FREEZE_SHOCK, EventAddFreezeShock },
    { MOVE_ICE_BURN, EventAddFreezeShock },
    { MOVE_WATER_PLEDGE, EventAddWaterPledge },
    { MOVE_FIRE_PLEDGE, EventAddWaterPledge },
    { MOVE_GRASS_PLEDGE, EventAddWaterPledge },
    { MOVE_FUSION_FLARE, EventAddFusionFlare },
    { MOVE_FUSION_BOLT, EventAddFusionFlare },
};

// Doesn't match: the original keeps the status in a register, which MWCC does for an enum-typed local (see the
// report); a u32 local is folded into each use.

// Function names from swan.
BOOL MoveEvent_AddItem(BattleMon *mon, u16 move, u32 subPriority) {
    u32 i;
    u8 monId;
    u8 found;
    const BattleEventHandlerEntry *handlers;
    u32 numberHandlers;

    for (i = 0; i < NELEMS(sMoveEventAddTable); i++) {
        if (move == sMoveEventAddTable[i].move) {
            monId = GetMonID(mon);
            found = FALSE;
            if (DoesMoveEventExist(monId, move, &found)) {
                handlers = sMoveEventAddTable[i].eventAdd(&numberHandlers);
                if (handlers != NULL) {
                    BattleEvent_AddItem(BATTLE_EVENT_FACTOR_MOVE, move, 0, subPriority, monId, handlers,
                                        numberHandlers);
                    return TRUE;
                }
            }
            return FALSE;
        }
    }
    return FALSE;
}

// Whether the mon can take the move's handlers: not when it has them already, or has too many
static BOOL DoesMoveEventExist(u8 monId, u16 move, u8 *found) {
    BattleEventItem *item;
    u32 count;

    count = 0;
    item = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_MOVE, monId);
    while (item != NULL) {
        if (move == BattleEventItem_GetSubID(item)) {
            *found = TRUE;
            return FALSE;
        }
        if (++count > 8) {
            return FALSE;
        }
        item = BattleEvent_GetNextItem(item);
    }
    return TRUE;
}

// Removes the move's handlers that don't persist
void MoveEvent_RemoveItem(BattleMon *mon, u16 move) {
    BattleEventItem *item;
    BattleEventItem *next;

    item = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_MOVE, GetMonID(mon));
    while (item != NULL) {
        next = BattleEvent_GetNextItem(item);
        if (move == BattleEventItem_GetSubID(item) && BattleEventItem_GetWorkValue(item, 6) == 0) {
            BattleEventItem_Remove(item);
        }
        item = next;
    }
}

void RemoveForce(BattleMon *mon, u16 move) {
    RemoveHandlerForce(GetMonID(mon), move);
}

BOOL MoveEventItem_IsPersistent(BattleEventItem *item, s32 *work) {
    if (work[6] != 0) {
        return TRUE;
    }
    return FALSE;
}

static void RemoveHandlerForce(u8 monId, u16 move) {
    BattleEventItem *item;

    item = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_MOVE, monId);
    while (item != NULL) {
        if (move == BattleEventItem_GetSubID(item)) {
            BattleEventItem_Remove(item);
            item = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_MOVE, monId);
        } else {
            item = BattleEvent_GetNextItem(item);
        }
    }
}

void RemoveForceAll(BattleMon *mon) {
    BattleEventItem *item;
    u8 monId;

    monId = GetMonID(mon);
    item = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_MOVE, monId);
    while (item != NULL) {
        BattleEventItem_Remove(item);
        item = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_MOVE, monId);
    }
}

static const BattleEventHandlerEntry sHandlersConversion[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerConversion },
};

static const BattleEventHandlerEntry *EventAddConversion(u32 *priority) {
    *priority = 1;
    return sHandlersConversion;
}

static void HandlerConversion(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u32 moveCount;
    u16 i;
    u16 count;
    u16 move;
    u8 type;
    u8 types[4];
    BattleHandlerChangeTypeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        moveCount = GetBattleMonMoveCount(mon);
        for (i = 0, count = 0; i < moveCount; i++) {
            move = MoveGetID(mon, i);
            if (move != BattleEventItem_GetSubID(item)) {
                type = PML_MoveGetType(move);
                if (!DoesMonHaveType(mon, type)) {
                    types[count++] = type;
                }
            }
        }
        if (count != 0) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_TYPE, monId);
            param->type = PokemonTypePair_MakeMonotype(types[(u16)BattleRandom(count)]);
            param->monIndex = monId;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersCamouflage[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerCamouflage },
};

static const BattleEventHandlerEntry *EventAddCamouflage(u32 *priority) {
    *priority = 1;
    return sHandlersCamouflage;
}

static void HandlerCamouflage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 type;
    PokemonTypePair pair;
    BattleHandlerChangeTypeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        // The battle's terrain, whose values keep their numbers (see the top of the file): the type Camouflage gives
        // the mon on each
        switch (GetBattleTerrain(flow)) {
        case 1:
        case 2:
        case 3:
        case 8:
        case 9:
        case 15:
        case 17:
            type = TYPE_GROUND;
            break;
        default:
            type = TYPE_NORMAL;
            break;
        case 10:
        case 19:
            type = TYPE_ROCK;
            break;
        case 0:
        case 5:
            type = TYPE_GRASS;
            break;
        case 6:
        case 11:
        case 12:
            type = TYPE_WATER;
            break;
        case 7:
        case 13:
            type = TYPE_ICE;
            break;
        }
        pair = PokemonTypePair_MakeMonotype(type);
        if (pair != GetPokemonType(GetBattleMon(flow, monId))) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_TYPE, monId);
            param->type = pair;
            param->monIndex = monId;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersTrickRoom[] = {
    { BATTLE_EVENT_FIELD_EFFECT_MOVE, HandlerTrickRoom },
};

static const BattleEventHandlerEntry *EventAddTrickRoom(u32 *priority) {
    *priority = 1;
    return sHandlersTrickRoom;
}

static void HandlerTrickRoom(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddFieldEffectParam *add;
    BattleHandlerRemoveFieldEffectParam *remove;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (!IsFieldEffectActive(1)) {
            add = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_FIELD_EFFECT, monId);
            add->effect = 1;
            add->value = SetConditionTurns(5);
            BattleHandler_StringSetup(&add->string, 2, 0x359);
            BattleHandler_AddArg(&add->string, monId);
            BattleHandler_PopWork(flow, add);
        } else {
            remove = BattleHandler_PushWork(flow, BATTLE_HANDLER_REMOVE_FIELD_EFFECT, monId);
            remove->effect = 1;
            BattleHandler_PopWork(flow, remove);
        }
    }
}

static const BattleEventHandlerEntry sHandlersGravity[] = {
    { BATTLE_EVENT_FIELD_EFFECT_MOVE, HandlerGravity },
};

static const BattleEventHandlerEntry *EventAddGravity(u32 *priority) {
    *priority = 1;
    return sHandlersGravity;
}

static void HandlerGravity(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddFieldEffectParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && !IsFieldEffectActive(2)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_FIELD_EFFECT, monId);
        param->effect = 2;
        param->value = SetConditionTurns(5);
        param->string.enabled = 1;
        param->string.message = 0x75;
        BattleHandler_PopWork(flow, param);
        BattleHandler_PushRun(flow, BATTLE_HANDLER_GRAVITY_CHECK, monId);
    }
}

static const BattleEventHandlerEntry sHandlersWaterSport[] = {
    { BATTLE_EVENT_FIELD_EFFECT_MOVE, HandlerWaterSport },
};

static const BattleEventHandlerEntry *EventAddWaterSport(u32 *priority) {
    *priority = 1;
    return sHandlersWaterSport;
}

static void HandlerWaterSport(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddFieldEffectParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_FIELD_EFFECT, monId);
        param->effect = 4;
        param->value = MakeConditionDependPokemon(monId);
        BattleHandler_StringSetup(&param->string, 1, 0x72);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersMudSport[] = {
    { BATTLE_EVENT_FIELD_EFFECT_MOVE, HandlerMudSport },
};

static const BattleEventHandlerEntry *EventAddMudSport(u32 *priority) {
    *priority = 1;
    return sHandlersMudSport;
}

static void HandlerMudSport(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddFieldEffectParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_FIELD_EFFECT, monId);
        param->effect = 5;
        param->value = MakeConditionDependPokemon(monId);
        BattleHandler_StringSetup(&param->string, 1, 0x73);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersDefog[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerDefog },
    { 0x5, HandlerBypassSubstitute },
};

static const BattleEventHandlerEntry *EventAddDefog(u32 *priority) {
    *priority = 2;
    return sHandlersDefog;
}

static void HandlerDefog(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerStatChangeParam *stat;
    BattleHandlerRemoveSideEffectParam *remove;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        if (!IsSubstituteActive(GetBattleMon(flow, targetId))) {
            stat = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            stat->stat = BATTLEMON_EVASION_STAGE;
            stat->change = -1;
            stat->showFail = 1;
            stat->count = 1;
            stat->monIds[0] = targetId;
            BattleHandler_PopWork(flow, stat);
        }
        remove = BattleHandler_PushWork(flow, BATTLE_HANDLER_REMOVE_SIDE_EFFECT, monId);
        remove->side = GetSideFromMonID(targetId);
        BattleHandler_InitFlags(remove->effects, sizeof(remove->effects));
        BattleHandler_SetFlag(remove->effects, 0);
        BattleHandler_SetFlag(remove->effects, 1);
        BattleHandler_SetFlag(remove->effects, 3);
        BattleHandler_SetFlag(remove->effects, 2);
        BattleHandler_SetFlag(remove->effects, 6);
        BattleHandler_SetFlag(remove->effects, 7);
        BattleHandler_SetFlag(remove->effects, 8);
        BattleHandler_PopWork(flow, remove);
    }
}

static const BattleEventHandlerEntry sHandlersBrickBreak[] = {
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerBrickBreakStart },
    { BATTLE_EVENT_CALCULATION_DAMAGE_END, HandlerBrickBreakEnd },
    { BATTLE_EVENT_DAMAGE_DETERMINE, HandlerBrickBreakCheck },
};

static const BattleEventHandlerEntry *EventAddBrickBreak(u32 *priority) {
    *priority = 3;
    return sHandlersBrickBreak;
}

static void HandlerBrickBreakStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventItem_AttachSkipCheckHandler(item, HandlerBrickBreakSkipCheck);
    }
}

static void HandlerBrickBreakEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventItem_DetachSkipCheckHandler(item);
    }
}

static void HandlerBrickBreakCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 side;
    BattleHandlerRemoveSideEffectParam *remove;
    BattleHandlerMoveEffectParam *effect;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        side = GetSideFromMonID(BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER));
        if (IsSideEffectSet(side, 0) || IsSideEffectSet(side, 1)) {
            remove = BattleHandler_PushWork(flow, BATTLE_HANDLER_REMOVE_SIDE_EFFECT, monId);
            remove->side = side;
            BattleHandler_InitFlags(remove->effects, sizeof(remove->effects));
            BattleHandler_SetFlag(remove->effects, 0);
            BattleHandler_SetFlag(remove->effects, 1);
            BattleHandler_PopWork(flow, remove);
            effect = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_MOVE_EFFECT_INDEX, monId);
            effect->index = 1;
            BattleHandler_PopWork(flow, effect);
        }
    }
}

// Skips the side effects' handlers, Reflect's and Light Screen's, while Brick Break hits
static BOOL HandlerBrickBreakSkipCheck(BattleEventItem *item, BattleServerFlow *flow, u32 factorType, u32 event,
                                       u16 subId, u8 monId) {
    if (factorType == BATTLE_EVENT_FACTOR_SIDE && subId <= 1) {
        return TRUE;
    }
    return FALSE;
}

static const BattleEventHandlerEntry sHandlersJumpKick[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_NO_EFFECT, HandlerJumpKickMiss },
};

static const BattleEventHandlerEntry *EventJumpKickAdd(u32 *priority) {
    *priority = 1;
    return sHandlersJumpKick;
}

static void HandlerJumpKickMiss(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        CommonJumpKickEffect(item, flow, monId, work);
    }
}

static void CommonJumpKickEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 damage;
    BattleHandlerDamageParam *param;

    damage = DivideMaxHPZeroCheck(GetBattleMon(flow, monId), 2);
    param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
    param->targetIndex = monId;
    param->amount = damage;
    BattleHandler_StringSetup(&param->string, 2, 0x386);
    BattleHandler_AddArg(&param->string, monId);
    BattleHandler_PopWork(flow, param);
}

static const BattleEventHandlerEntry sHandlersMimic[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerMimic },
};

static const BattleEventHandlerEntry *EventAddMimic(u32 *priority) {
    *priority = 1;
    return sHandlersMimic;
}

static void HandlerMimic(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleMon *target;
    u16 move;
    u16 used;
    u8 slot;
    BattleHandlerUpdateMoveParam *update;
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        if (!TransformCheck(mon)) {
            target = GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1));
            move = GetPreviousMoveID(target);
            used = GetPreviousMoveUsed(target);
            if (used != move) {
                move = used;
            }
            if (move != MOVE_NONE && !IsMimicExcludedMove(move) &&
                BattleMon_FindMoveSlot(mon, move) == MOVE_SLOT_NONE) {
                slot = BattleMon_FindMoveSlot(mon, BattleEventItem_GetSubID(item));
                if (slot != MOVE_SLOT_NONE) {
                    update = BattleHandler_PushWork(flow, BATTLE_HANDLER_UPDATE_MOVE, monId);
                    update->monIndex = monId;
                    update->slot = slot;
                    update->move = move;
                    update->maxPP = 0;
                    update->updateCurrent = 0;
                    BattleHandler_PopWork(flow, update);
                    message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
                    BattleHandler_StringSetup(&message->string, 2, 0x2b0);
                    BattleHandler_AddArg(&message->string, monId);
                    BattleHandler_AddArg(&message->string, move);
                    BattleHandler_PopWork(flow, message);
                }
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersSketch[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerSketch },
};

static const BattleEventHandlerEntry *EventAddSketch(u32 *priority) {
    *priority = 1;
    return sHandlersSketch;
}

static void HandlerSketch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleMon *target;
    u16 move;
    u16 used;
    u8 slot;
    BattleHandlerUpdateMoveParam *update;
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        target = GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1));
        move = GetPreviousMoveID(target);
        used = GetPreviousMoveUsed(target);
        if (used != move) {
            move = used;
        }
        if (move != MOVE_NONE && move != MOVE_SKETCH && move != MOVE_STRUGGLE && move != MOVE_CHATTER &&
            !MoveIsUsable(mon, move) && !TransformCheck(mon)) {
            slot = BattleMon_FindMoveSlot(mon, BattleEventItem_GetSubID(item));
            if (slot != MOVE_SLOT_NONE) {
                update = BattleHandler_PushWork(flow, BATTLE_HANDLER_UPDATE_MOVE, monId);
                update->monIndex = monId;
                update->slot = slot;
                update->move = move;
                update->maxPP = 0;
                update->updateCurrent = 1;
                BattleHandler_PopWork(flow, update);
                message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
                BattleHandler_StringSetup(&message->string, 2, 0x2b0);
                BattleHandler_AddArg(&message->string, monId);
                BattleHandler_AddArg(&message->string, move);
                BattleHandler_PopWork(flow, message);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersFollowMe[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerFollowMeCheckFail },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerFollowMeTextSet },
    { BATTLE_EVENT_BAIT_MOVE_TARGET, HandlerFollowMeBaitTarget },
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerFollowMeTurnCheck },
};

static const BattleEventHandlerEntry *EventAddFollowMe(u32 *priority) {
    *priority = 4;
    return sHandlersFollowMe;
}

static void HandlerFollowMeCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if ((BattleServerFlow_GetBattleStyle(flow) == BTL_STYLE_SINGLE ||
         BattleServerFlow_GetBattleStyle(flow) == BTL_STYLE_ROTATION) &&
        BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleEventVar_GetValue(BATTLE_EVAR_FAIL_CAUSE) == 0) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
    }
}

static void HandlerFollowMeTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0x29e);
        BattleHandler_AddArg(&message->string, monId);
        BattleHandler_PopWork(flow, message);
        work[6] = TRUE;
    }
}

static void HandlerFollowMeBaitTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleMon *mon;
    u16 move;

    if (BattleServerFlow_GetBattleStyle(flow) != BTL_STYLE_SINGLE &&
        BattleServerFlow_GetBattleStyle(flow) != BTL_STYLE_ROTATION) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        mon = GetBattleMon(flow, monId);
        if (!IsAllyMonID(monId, attackerId) && BattleEventVar_GetValue(BATTLE_EVAR_MOVE) != MOVE_SKY_DROP &&
            !CheckCondition(mon, CONDITION_SKY_DROP) && !IsMonSwitchingOut(flow)) {
            move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
            if (!BattleServerFlow_IsTargetOutOfRange(flow, attackerId, monId, move)) {
                BattleEventVar_RewriteValue(BATTLE_EVAR_DEFENDER, monId);
            }
        }
    }
}

static void HandlerFollowMeTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    RemoveHandlerForce(monId, BattleEventItem_GetSubID(item));
}

static const BattleEventHandlerEntry sHandlersRefresh[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerRefresh },
};

static const BattleEventHandlerEntry *EventAddRefresh(u32 *priority) {
    *priority = 1;
    return sHandlersRefresh;
}

static void HandlerRefresh(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 status;
    BattleHandlerCureConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        status = GetBattleMonStatus(GetBattleMon(flow, monId));
        if (status == CONDITION_POISON || status == CONDITION_PARALYSIS || status == CONDITION_BURN) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
            param->condition = status;
            param->monIds[0] = monId;
            param->count = 1;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSpiderWeb[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerSpiderWeb },
};

static const BattleEventHandlerEntry *EventAddSpiderWeb(u32 *priority) {
    *priority = 1;
    return sHandlersSpiderWeb;
}

static void HandlerSpiderWeb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        if (!CheckCondition(GetBattleMon(flow, targetId), 0x16)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            param->targetIndex = targetId;
            param->condition = CONDITION_MEAN_LOOK;
            param->value = BattleCalculation_MakePokemonCondition(monId);
            BattleHandler_StringSetup(&param->string, 2, 0x368);
            BattleHandler_AddArg(&param->string, targetId);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersHaze[] = {
    { BATTLE_EVENT_FIELD_EFFECT_MOVE, HandlerHaze },
};

static const BattleEventHandlerEntry *EventAddHaze(u32 *priority) {
    *priority = 1;
    return sHandlersHaze;
}

static void HandlerHaze(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerResetStatStageParam *reset;
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        reset = BattleHandler_PushWork(flow, BATTLE_HANDLER_RESET_STAT_STAGE, monId);
        reset->count = HandlerGetAlivePartyCount(
            flow, BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ALL, BattleServerFlow_GetMonBattlePosition(flow, monId)),
            reset->monIndices);
        BattleHandler_PopWork(flow, reset);
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 1, 0x65);
        BattleHandler_PopWork(flow, message);
    }
}

static const BattleEventHandlerEntry sHandlersSplash[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerSplash },
};

static const BattleEventHandlerEntry *EventAddSplash(u32 *priority) {
    *priority = 1;
    return sHandlersSplash;
}

static void HandlerSplash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 1, 0x66);
        BattleHandler_PopWork(flow, message);
    }
}

static const BattleEventHandlerEntry sHandlersCurse[] = {
    { BATTLE_EVENT_GET_MOVE_PARAM, HandlerCurseMoveParam },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerCurse },
};

static const BattleEventHandlerEntry *EventAddCurse(u32 *priority) {
    *priority = 2;
    return sHandlersCurse;
}

static void HandlerCurseMoveParam(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_TARGET_TYPE,
                                    BattleCalculation_GetCurseTarget(GetBattleMon(flow, monId)));
    }
}

static void HandlerCurse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 effect;
    u8 targetId;
    BattleHandlerAddConditionParam *condition;
    BattleHandlerChangeHPParam *hp;
    BattleHandlerStatChangeParam *stat;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        effect = 0;
        if (DoesMonHaveType(mon, 7)) {
            if ((s32)GetBattleMonStat(mon, BATTLEMON_HP) > 0) {
                targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
                if (targetId != BATTLE_POSITION_POKEMON_NO_MON) {
                    condition = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
                    condition->targetIndex = targetId;
                    condition->condition = 0xa;
                    condition->value = MakeConditionPermanent();
                    BattleHandler_StringSetup(&condition->string, 2, 0x428);
                    BattleHandler_AddArg(&condition->string, monId);
                    BattleHandler_AddArg(&condition->string, targetId);
                    BattleHandler_PopWork(flow, condition);
                    hp = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_HP, monId);
                    hp->monIds[0] = monId;
                    hp->hpChanges[0] = -DivideMaxHPZeroCheck(mon, 2);
                    hp->count = 1;
                    hp->header.checkPreviousResult = TRUE;
                    BattleHandler_PopWork(flow, hp);
                }
            }
            effect = 1;
        } else {
            stat = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            stat->count = 1;
            stat->monIds[0] = monId;
            stat->stat = BATTLEMON_SPEED_STAGE;
            stat->change = -1;
            BattleHandler_PopWork(flow, stat);
            stat = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            stat->count = 1;
            stat->monIds[0] = monId;
            stat->stat = BATTLEMON_ATTACK_STAGE;
            stat->change = 1;
            BattleHandler_PopWork(flow, stat);
            stat = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            stat->count = 1;
            stat->monIds[0] = monId;
            stat->stat = BATTLEMON_DEFENSE_STAGE;
            stat->change = 1;
            BattleHandler_PopWork(flow, stat);
        }
        SetMoveEffectIndex(flow, effect);
    }
}

static const BattleEventHandlerEntry sHandlersThunderWave[] = {
    { BATTLE_EVENT_CHECK_TYPE_IMMUNITY_ENABLED, HandlerThunderWave },
};

static const BattleEventHandlerEntry *EventAddThunderWave(u32 *priority) {
    *priority = 1;
    return sHandlersThunderWave;
}

static void HandlerThunderWave(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersWorrySeed[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerWorrySeedCheckFail },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerWorrySeed },
};

static const BattleEventHandlerEntry *EventAddWorrySeed(u32 *priority) {
    *priority = 2;
    return sHandlersWorrySeed;
}

static void HandlerWorrySeedCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        target = GetBattleMon(flow, targetId);
        if (GetBattleMonStat(target, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_TRUANT ||
            GetBattleMonStat(target, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_INSOMNIA) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
        }
    }
}

static void HandlerWorrySeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerAbilityChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ABILITY_CHANGE, monId);
        param->targetIndex = targetId;
        param->ability = 0xf;
        BattleHandler_StringSetup(&param->string, 2, 0x195);
        BattleHandler_AddArg(&param->string, param->targetIndex);
        BattleHandler_AddArg(&param->string, param->ability);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersDreamEater[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerDreamEater },
    { 0x5, HandlerDreamEaterSubstituteCheck },
};

static const BattleEventHandlerEntry *EventAddDreamEater(u32 *priority) {
    *priority = 2;
    return sHandlersDreamEater;
}

static void HandlerDreamEater(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        if (!CheckCondition(GetBattleMon(flow, targetId), 2)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
        }
    }
}

static void HandlerDreamEaterSubstituteCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersCaptivate[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerCaptivate },
};

static const BattleEventHandlerEntry *EventAddCaptivate(u32 *priority) {
    *priority = 1;
    return sHandlersCaptivate;
}

static void HandlerCaptivate(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    u8 sex;
    u8 targetSex;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        target = GetBattleMon(flow, targetId);
        sex = GetBattleMonStat(GetBattleMon(flow, monId), BATTLEMON_GENDER);
        targetSex = GetBattleMonStat(target, BATTLEMON_GENDER);
        if (sex == GENDER_UNKNOWN || targetSex == GENDER_UNKNOWN || sex == targetSex) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
        }
    }
}

static const BattleEventHandlerEntry sHandlersTriAttack[] = {
    { BATTLE_EVENT_CHECK_MOVE_ADD_CONDITION, HandlerTriAttack },
};

static const BattleEventHandlerEntry *EventAddTriAttack(u32 *priority) {
    *priority = 1;
    return sHandlersTriAttack;
}

// Paralysis, burn and freeze
static void HandlerTriAttack(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    static const u32 sTriAttackStatuses[3] = { 1, 4, 3 };
    u32 status;
    BattleCondition condition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        status = sTriAttackStatuses[(u8)BattleRandom(3)];
        condition = BattleCalculation_MakeStatusCondition(status);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION, status);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION_PARAM, condition.raw);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CHANCE, 20);
    }
}

static const BattleEventHandlerEntry sHandlersSecretPower[] = {
    { 0x83, HandlerSecretPower },
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerSecretPowerStart },
};

static const BattleEventHandlerEntry *EventAddSecretPower(u32 *priority) {
    *priority = 2;
    return sHandlersSecretPower;
}

// What Secret Power does on the battle's terrain: inflict a status, lower a stat or flinch
enum {
    SECRET_POWER_EFFECT_STATUS = 0,
    SECRET_POWER_EFFECT_STAT = 1,
    SECRET_POWER_EFFECT_FLINCH = 2,
};

// The effect of Secret Power on the battle's terrain: its effect index, then what it does (a SECRET_POWER_EFFECT_*) and
// which status or stat
static u8 CommonSecretPowerGetParams(BattleServerFlow *flow, u8 *kind, u8 *arg) {
    u32 terrain;
    u8 effect;
    u8 effectKind;
    u8 effectArg;

    terrain = GetBattleTerrain(flow);
    // The battle's terrain, whose values keep their numbers (see the top of the file)
    switch (terrain) {
    case 1:
    case 2:
    case 3:
    case 8:
    case 15:
    case 17:
        effectKind = SECRET_POWER_EFFECT_STAT;
        effectArg = 6;
        effect = 1;
        break;
    default:
        effectKind = SECRET_POWER_EFFECT_STATUS;
        effectArg = CONDITION_PARALYSIS;
        effect = 0;
        break;
    case 10:
    case 19:
        effectKind = SECRET_POWER_EFFECT_FLINCH;
        effectArg = 0;
        effect = 6;
        break;
    case 0:
    case 5:
        effectKind = SECRET_POWER_EFFECT_STATUS;
        effectArg = CONDITION_SLEEP;
        effect = 7;
        break;
    case 6:
    case 11:
    case 12:
        effectKind = SECRET_POWER_EFFECT_STAT;
        effectArg = 1;
        effect = 5;
        break;
    case 9:
        effectKind = SECRET_POWER_EFFECT_STAT;
        effectArg = 5;
        effect = 2;
        break;
    case 7:
    case 13:
        effectKind = SECRET_POWER_EFFECT_STATUS;
        effectArg = CONDITION_FREEZE;
        effect = terrain == 7 ? 3 : 4;
        break;
    }
    if (kind != NULL) {
        *kind = effectKind;
    }
    if (arg != NULL) {
        *arg = effectArg;
    }
    return effect;
}

static void HandlerSecretPowerStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        SetMoveEffectIndex(flow, CommonSecretPowerGetParams(flow, NULL, NULL));
    }
}

static void HandlerSecretPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 targetId;
    u8 kind;
    u8 arg;
    BattleHandlerAddConditionParam *condition;
    BattleHandlerStatChangeParam *stat;
    BattleHandlerFlinchParam *flinch;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_EFFECT_BLOCKED_FLAG) == 0 && BattleRandom(100) < 30) {
        mon = GetBattleMon(flow, monId);
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        CommonSecretPowerGetParams(flow, &kind, &arg);
        switch (kind) {
        case SECRET_POWER_EFFECT_STATUS:
            condition = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            condition->targetIndex = targetId;
            condition->condition = arg;
            BattleCalculation_MakeDefaultCondition(arg, mon, &condition->value);
            BattleHandler_PopWork(flow, condition);
            break;
        case SECRET_POWER_EFFECT_STAT:
            stat = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            stat->count = 1;
            stat->monIds[0] = targetId;
            stat->stat = arg;
            stat->change = -1;
            BattleHandler_PopWork(flow, stat);
            break;
        case SECRET_POWER_EFFECT_FLINCH:
            flinch = BattleHandler_PushWork(flow, BATTLE_HANDLER_FLINCH, monId);
            flinch->monIndex = targetId;
            flinch->flag = 100;
            BattleHandler_PopWork(flow, flinch);
            break;
        }
    }
}

static const BattleEventHandlerEntry sHandlersChatter[] = {
    { BATTLE_EVENT_CHECK_MOVE_ADD_CONDITION, HandlerChatter },
};

static const BattleEventHandlerEntry *EventAddChatter(u32 *priority) {
    *priority = 1;
    return sHandlersChatter;
}

static void HandlerChatter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 volume;
    BattleConditionID status;
    u32 chance;
    BattleCondition condition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        if (GetBattleMonSpecies(mon) == SPECIES_CHATOT) {
            volume = BattleServerFlow_GetChatterEffect(flow, monId);
            if (volume != 0) {
                status = CONDITION_CONFUSION;
                GetSrcData(mon);
                if (volume > 2) {
                    chance = 30;
                } else {
                    chance = 10;
                }
                BattleCalculation_MakeDefaultCondition(status, mon, &condition);
                BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION, status);
                BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION_PARAM, condition.raw);
                BattleEventVar_RewriteValue(BATTLE_EVAR_CHANCE, chance);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersBind[] = {
    { BATTLE_EVENT_CHECK_MOVE_ADD_CONDITION, HandlerBind },
    { BATTLE_EVENT_ADD_MOVE_CONDITION_STRING, HandlerBindTextSet },
};

static const BattleEventHandlerEntry *EventAddBind(u32 *priority) {
    *priority = 2;
    return sHandlersBind;
}

static void HandlerBind(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 move;
    BattleCondition condition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        move = BattleEventItem_GetSubID(item);
        condition.raw = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION_PARAM);
        Condition_SetParam(&condition, move);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION_PARAM, condition.raw);
    }
}

static void HandlerBindTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerString *string;
    u8 targetId;
    u16 message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_CONDITION) == CONDITION_BIND) {
        string = (BattleHandlerString *)BattleEventVar_GetValue(BATTLE_EVAR_STRING);
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        switch (BattleEventItem_GetSubID(item)) {
        case MOVE_WRAP:
            message = 0x32a;
            break;
        case MOVE_BIND:
            message = 0x323;
            break;
        case MOVE_FIRE_SPIN:
            message = 0x33b;
            break;
        case MOVE_CLAMP:
            message = 0x331;
            break;
        case MOVE_SAND_TOMB:
            message = 0x341;
            break;
        case MOVE_MAGMA_STORM:
            message = 0x33e;
            break;
        case MOVE_WHIRLPOOL:
            message = 0x338;
            break;
        default:
            return;
        }
        BattleHandler_StringSetup(string, 2, message);
        BattleHandler_AddArg(string, targetId);
        BattleHandler_AddArg(string, monId);
    }
}

static const BattleEventHandlerEntry sHandlersWhirlpool[] = {
    { BATTLE_EVENT_CHECK_MOVE_ADD_CONDITION, HandlerBind },
    { BATTLE_EVENT_ADD_MOVE_CONDITION_STRING, HandlerBindTextSet },
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerWhirlpoolDiveCheck },
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerWhirlpoolPower },
};

static const BattleEventHandlerEntry *EventAddWhirlpool(u32 *priority) {
    *priority = 4;
    return sHandlersWhirlpool;
}

static void HandlerWhirlpoolDiveCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SEMI_INVULN_STATE) == BATTLE_SEMI_INVULN_UNDERWATER) {
        BattleEventVar_RewriteValue(0x42, 0);
    }
}

static void HandlerWhirlpoolPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetAdditionalConditionFlag(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)),
                                   BATTLE_SEMI_INVULN_UNDERWATER)) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x2000);
    }
}

static const BattleEventHandlerEntry sHandlersSuperFang[] = {
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerSuperFang },
};

static const BattleEventHandlerEntry *EventAddSuperFang(u32 *priority) {
    *priority = 1;
    return sHandlersSuperFang;
}

static void HandlerSuperFang(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    s32 hp;
    u16 damage;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        hp = GetBattleMonStat(GetBattleMon(flow, targetId), BATTLEMON_HP);
        damage = hp / 2;
        if (damage == 0) {
            damage = 1;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_FIXED_DAMAGE, damage);
    }
}

static const BattleEventHandlerEntry sHandlersDragonRage[] = {
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerDragonRage },
};

static const BattleEventHandlerEntry *EventAddDragonRage(u32 *priority) {
    *priority = 1;
    return sHandlersDragonRage;
}

static void HandlerDragonRage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FIXED_DAMAGE, 40);
    }
}

static const BattleEventHandlerEntry sHandlersSonicBoom[] = {
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerSonicBoom },
};

static const BattleEventHandlerEntry *EventAddSonicBoom(u32 *priority) {
    *priority = 1;
    return sHandlersSonicBoom;
}

static void HandlerSonicBoom(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FIXED_DAMAGE, 20);
    }
}

static const BattleEventHandlerEntry sHandlersEndeavor[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerEndeavorCheckFail },
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerEndeavor },
};

static const BattleEventHandlerEntry *EventAddEndeavor(u32 *priority) {
    *priority = 2;
    return sHandlersEndeavor;
}

static void HandlerEndeavorCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BattleMon *mon;
    s32 diff;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        target = GetBattleMon(flow, targetId);
        mon = GetBattleMon(flow, monId);
        diff = GetBattleMonStat(target, BATTLEMON_HP) - GetBattleMonStat(mon, BATTLEMON_HP);
        if (diff <= 0) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
        }
    }
}

static void HandlerEndeavor(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleMon *target;
    s32 damage;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        target = GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER));
        damage = GetBattleMonStat(target, BATTLEMON_HP) - GetBattleMonStat(mon, BATTLEMON_HP);
        if (damage < 0) {
            damage = 1;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_FIXED_DAMAGE, damage);
    }
}

static const BattleEventHandlerEntry sHandlersSeismicToss[] = {
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerSeismicToss },
};

static const BattleEventHandlerEntry *EventAddSeismicToss(u32 *priority) {
    *priority = 1;
    return sHandlersSeismicToss;
}

static void HandlerSeismicToss(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 level;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        level = GetBattleMonStat(GetBattleMon(flow, monId), BATTLEMON_LEVEL);
        BattleEventVar_RewriteValue(BATTLE_EVAR_FIXED_DAMAGE, level);
    }
}

static const BattleEventHandlerEntry sHandlersPsywave[] = {
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerPsywave },
};

static const BattleEventHandlerEntry *EventAddPsywave(u32 *priority) {
    *priority = 1;
    return sHandlersPsywave;
}

static void HandlerPsywave(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 level;
    u16 percent;
    u16 damage;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        level = GetBattleMonStat(GetBattleMon(flow, monId), BATTLEMON_LEVEL);
        percent = BattleRandom(101) + 50;
        damage = level * percent / 100;
        if (damage == 0) {
            damage = 1;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_FIXED_DAMAGE, damage);
    }
}

static const BattleEventHandlerEntry sHandlersStockpile[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerStockpileCheckCount },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerStockpileIncreaseStats },
};

static const BattleEventHandlerEntry *EventAddStockpile(u32 *priority) {
    *priority = 2;
    return sHandlersStockpile;
}

static void HandlerStockpileCheckCount(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && GetConditionCount(GetBattleMon(flow, monId), 0) >= 3) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
    }
}

static void HandlerStockpileIncreaseStats(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 count;
    BattleHandlerSetCounterParam *counter;
    BattleHandlerMessageParam *message;
    BattleHandlerStatChangeParam *stat;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        count = GetConditionCount(mon, 0);
        if (count < 3) {
            counter = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_COUNTER, monId);
            counter->monIndex = monId;
            counter->counter = 0;
            counter->value = count + 1;
            BattleHandler_PopWork(flow, counter);
            message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&message->string, 2, 0x2d1);
            BattleHandler_AddArg(&message->string, monId);
            BattleHandler_AddArg(&message->string, count + 1);
            BattleHandler_PopWork(flow, message);
            stat = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            stat->count = 1;
            stat->monIds[0] = monId;
            stat->stat = BATTLEMON_DEFENSE_STAGE;
            stat->change = 1;
            stat->showFail = 1;
            BattleHandler_PopWork(flow, stat);
            counter = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_COUNTER, monId);
            counter->header.checkPreviousResult = TRUE;
            counter->monIndex = monId;
            counter->counter = 1;
            counter->value = GetConditionCount(mon, 1) + 1;
            BattleHandler_PopWork(flow, counter);
            stat = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            stat->count = 1;
            stat->monIds[0] = monId;
            stat->stat = BATTLEMON_SP_DEFENSE_STAGE;
            stat->change = 1;
            stat->showFail = 1;
            BattleHandler_PopWork(flow, stat);
            counter = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_COUNTER, monId);
            counter->header.checkPreviousResult = TRUE;
            counter->monIndex = monId;
            counter->counter = 2;
            counter->value = GetConditionCount(mon, 2) + 1;
            BattleHandler_PopWork(flow, counter);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSpitUp[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerSpitUpStart },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerSpitUpPower },
    { BATTLE_EVENT_MOVE_EXECUTE_END, HandlerSpitUpResetStats },
};

static const BattleEventHandlerEntry *EventAddSpitUp(u32 *priority) {
    *priority = 3;
    return sHandlersSpitUp;
}

static void HandlerSpitUpStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && GetConditionCount(GetBattleMon(flow, monId), 0) == 0) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
    }
}

static void HandlerSpitUpPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        power = GetConditionCount(GetBattleMon(flow, monId), 0) * 100;
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static void HandlerSpitUpResetStats(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 defense;
    u8 specialDefense;
    u8 count;
    BattleHandlerStatChangeParam *stat;
    BattleHandlerSetCounterParam *counter;
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        defense = GetConditionCount(mon, 1);
        specialDefense = GetConditionCount(mon, 2);
        count = GetConditionCount(mon, 0);
        if (defense != 0) {
            stat = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            stat->count = 1;
            stat->monIds[0] = monId;
            stat->stat = BATTLEMON_DEFENSE_STAGE;
            stat->change = -defense;
            BattleHandler_PopWork(flow, stat);
            counter = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_COUNTER, monId);
            counter->monIndex = monId;
            counter->counter = 1;
            counter->value = 0;
            BattleHandler_PopWork(flow, counter);
        }
        if (specialDefense != 0) {
            stat = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            stat->count = 1;
            stat->monIds[0] = monId;
            stat->stat = BATTLEMON_SP_DEFENSE_STAGE;
            stat->change = -specialDefense;
            BattleHandler_PopWork(flow, stat);
            counter = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_COUNTER, monId);
            counter->monIndex = monId;
            counter->counter = 2;
            counter->value = 0;
            BattleHandler_PopWork(flow, counter);
        }
        if (count != 0) {
            counter = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_COUNTER, monId);
            counter->monIndex = monId;
            counter->counter = 0;
            counter->value = 0;
            BattleHandler_PopWork(flow, counter);
            message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&message->string, 2, 0x2d4);
            BattleHandler_AddArg(&message->string, monId);
            BattleHandler_PopWork(flow, message);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSwallow[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerSpitUpStart },
    { BATTLE_EVENT_CALCULATION_MOVE_HEAL, HandlerSwallow },
    { BATTLE_EVENT_MOVE_EXECUTE_END, HandlerSpitUpResetStats },
};

static const BattleEventHandlerEntry *EventAddSwallow(u32 *priority) {
    *priority = 3;
    return sHandlersSwallow;
}

static void HandlerSwallow(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    s32 ratio;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        // Swallow heals a quarter, half or all of the mon's HP for the one, two or three times it has stockpiled: a
        // count, not a value set
        switch (GetConditionCount(GetBattleMon(flow, monId), 0)) {
        default:
        case 1:
            ratio = 0x400;
            break;
        case 2:
            ratio = 0x800;
            break;
        case 3:
            ratio = 0x1000;
            break;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_RATIO, ratio);
    }
}

static const BattleEventHandlerEntry sHandlersCounter[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerCounterStart },
    { BATTLE_EVENT_DECIDE_MOVE_TARGET, HandlerCounterSetTarget },
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerCounterCalculationDamage },
};

static const BattleEventHandlerEntry *EventAddCounter(u32 *priority) {
    *priority = 3;
    return sHandlersCounter;
}

static void HandlerCounterStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCounterStart(flow, monId, work, 1);
}

static void HandlerCounterSetTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCounterSetTarget(flow, monId, work, 1);
}

static void HandlerCounterCalculationDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCounterCalculationDamage(flow, monId, work, 1, 0x2000);
}

static const BattleEventHandlerEntry sHandlersMirrorCoat[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerMirrorCoatStart },
    { BATTLE_EVENT_DECIDE_MOVE_TARGET, HandlerMirrorCoatSetTarget },
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerMirrorCoatCalculationDamage },
};

static const BattleEventHandlerEntry *EventAddMirrorCoat(u32 *priority) {
    *priority = 3;
    return sHandlersMirrorCoat;
}

static void HandlerMirrorCoatStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCounterStart(flow, monId, work, 2);
}

static void HandlerMirrorCoatSetTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCounterSetTarget(flow, monId, work, 2);
}

static void HandlerMirrorCoatCalculationDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCounterCalculationDamage(flow, monId, work, 2, 0x2000);
}

static const BattleEventHandlerEntry sHandlersMetalBurst[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerMetalBurstStart },
    { BATTLE_EVENT_DECIDE_MOVE_TARGET, HandlerMetalBurstSetTarget },
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerMetalBurstCalculationDamage },
};

static const BattleEventHandlerEntry *EventAddMetalBurst(u32 *priority) {
    *priority = 3;
    return sHandlersMetalBurst;
}

static void HandlerMetalBurstStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCounterStart(flow, monId, work, 0);
}

static void HandlerMetalBurstSetTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCounterSetTarget(flow, monId, work, 0);
}

static void HandlerMetalBurstCalculationDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCounterCalculationDamage(flow, monId, work, 0, 0x1800);
}

// Fails unless the mon took a hit of the category (any for 0) this turn
static void CommonCounterStart(BattleServerFlow *flow, u8 monId, s32 *work, u32 category) {
    BattleMonDamageRecord record;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId &&
        !CommonCounterCheckDamageRecieved(GetBattleMon(flow, monId), category, &record)) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
    }
}

// Targets the mon that hit, or the one now in its place
static void CommonCounterSetTarget(BattleServerFlow *flow, u8 monId, s32 *work, u32 category) {
    BattleMonDamageRecord record;
    u8 targetId;
    u8 pos;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        CommonCounterCheckDamageRecieved(GetBattleMon(flow, monId), category, &record)) {
        targetId = record.attackerId;
        if (BattleServerFlow_GetMonBattlePosition(flow, targetId) == BATTLE_POSITION_NONE) {
            targetId = BATTLE_MONID_NONE;
            if (record.attackerPosition != BATTLE_POSITION_NONE) {
                targetId = BattleServerFlow_GetMonIDAtPosition(flow, record.attackerPosition);
            }
            if (targetId == BATTLE_POSITION_POKEMON_NO_MON) {
                pos = BattleServerFlow_GetMoveTargetPosition(flow, monId, 1);
                if (pos != BATTLE_POSITION_NONE) {
                    targetId = BattleServerFlow_GetMonIDAtPosition(flow, pos);
                }
                if (targetId == BATTLE_POSITION_POKEMON_NO_MON) {
                    targetId = record.attackerId;
                }
            }
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_DEFENDER, targetId);
    }
}

static void CommonCounterCalculationDamage(BattleServerFlow *flow, u8 monId, s32 *work, u32 category, u32 ratio) {
    BattleMonDamageRecord record;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        CommonCounterCheckDamageRecieved(GetBattleMon(flow, monId), category, &record)) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FIXED_DAMAGE, FixedRound(record.damage, ratio));
    }
}

// Finds the latest hit this turn from a foe with a move of the category (any for 0)
static BOOL CommonCounterCheckDamageRecieved(BattleMon *mon, u32 category, BattleMonDamageRecord *record) {
    u8 monId;
    u8 i;

    monId = GetMonID(mon);
    i = 0;
    while (GetDamageReceived(mon, 0, i++, record)) {
        if (!IsAllyMonID(monId, record->attackerId) &&
            (category == 0 || category == PML_MoveGetCategory(record->move))) {
            return TRUE;
        }
    }
    return FALSE;
}

static const BattleEventHandlerEntry sHandlersLastJoinAvenue[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerLastJoinAvenue },
};

static const BattleEventHandlerEntry *EventAddLastJoinAvenue(u32 *priority) {
    *priority = 1;
    return sHandlersLastJoinAvenue;
}

static void HandlerLastJoinAvenue(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u32 moveCount;
    u8 used;
    u8 i;
    BOOL hasLastJoinAvenue;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        moveCount = GetBattleMonMoveCount(mon);
        used = 0;
        hasLastJoinAvenue = FALSE;
        for (i = 0; i < moveCount; i++) {
            if (MoveGetID(mon, i) == MOVE_LAST_RESORT) {
                hasLastJoinAvenue = TRUE;
            } else if (CheckIfMoveWasUsed(mon, i)) {
                used++;
            }
        }
        if (!hasLastJoinAvenue || moveCount < 2 || used < (s32)(moveCount - 1)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSnore[] = {
    { BATTLE_EVENT_CAN_USE_MOVE_ASLEEP, HandlerSnoreCheck1 },
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerSnoreCheck2 },
};

static const BattleEventHandlerEntry *EventAddSnore(u32 *priority) {
    *priority = 2;
    return sHandlersSnore;
}

static void HandlerSnoreCheck1(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    // Cause 2 is the one these checks read as asleep, which Snore may be used in (the causes' set is the flow's)
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleEventVar_GetValue(BATTLE_EVAR_FAIL_CAUSE) == 2) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static void HandlerSnoreCheck2(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (BattleEventVar_GetValue(BATTLE_EVAR_FAIL_CAUSE) == 2) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0);
        } else if (!CheckCondition(mon, CONDITION_SLEEP)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
        }
    }
}

static const BattleEventHandlerEntry sHandlersNightmare[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerNightmareNoEffect },
};

static const BattleEventHandlerEntry *EventAddNightmare(u32 *priority) {
    *priority = 1;
    return sHandlersNightmare;
}

static void HandlerNightmareNoEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        if (!CheckCondition(GetBattleMon(flow, targetId), 2)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSuckerPunch[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerSuckerPunch },
};

static const BattleEventHandlerEntry *EventAddSuckerPunch(u32 *priority) {
    *priority = 1;
    return sHandlersSuckerPunch;
}

static void HandlerSuckerPunch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BOOL attacking;
    u16 move;
    BattleAction action;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        target = GetBattleMon(flow, targetId);
        attacking = FALSE;
        if (!GetTurnFlag(target, 3) && BattleServerFlow_GetPendingAction(flow, targetId, &action)) {
            move = BattleAction_GetFightMove(&action);
            if (move != 0 && PML_MoveIsDamaging(move)) {
                attacking = TRUE;
            }
        }
        if (!attacking) {
            move = BattleAction_GetFightMove(&action);
            if (move == 0 || !PML_MoveIsDamaging(move)) {
                if (BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1)) {
                    BattleHandler_StringSetup((BattleHandlerString *)BattleEventVar_GetValue(BATTLE_EVAR_STRING), 1,
                                              0x47);
                }
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersPursuit[] = {
    { BATTLE_EVENT_INTERRUPT_SWITCH, HandlerPursuitStart },
    { BATTLE_EVENT_CHECK_ALWAYS_HIT, HandlerPursuitHitCheck },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerPursuitPower },
};

static const BattleEventHandlerEntry *EventAddPursuit(u32 *priority) {
    *priority = 3;
    return sHandlersPursuit;
}

static void HandlerPursuitStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleAction action;
    u8 targetId;

    if (BattleServerFlow_GetPendingAction(flow, monId, &action)) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        if (!IsAllyMonID(targetId, monId)) {
            BattleServerFlow_MonIDToPosition(flow, targetId);
            BattleServerFlow_MonIDToPosition(flow, monId);
            if (!BattleServerFlow_IsTargetOutOfRange(flow, monId, targetId, 0)) {
                AddSwitchOutInterrupt(flow, monId);
            }
        }
    }
}

static void HandlerPursuitHitCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && IsMonSwitchingOut(flow)) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static void HandlerPursuitPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && IsMonSwitchingOut(flow)) {
        MultiplyBasePower(2);
    }
}

static const BattleEventHandlerEntry sHandlersExplosion[] = {
    { BATTLE_EVENT_DAMAGE_DETERMINE, HandlerExplosionDamageDetermine },
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerExplosionStart },
    { BATTLE_EVENT_MOVE_EXECUTE_END, HandlerExplosionEnd },
};

static const BattleEventHandlerEntry *EventAddExplosion(u32 *priority) {
    *priority = 3;
    return sHandlersExplosion;
}

static void HandlerExplosionDamageDetermine(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFaintParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_FAINT, monId);
        param->monIndex = monId;
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerExplosionStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleHandler_PushRun(flow, BATTLE_HANDLER_SET_MOVE_EFFECT_ENABLE, monId);
    }
}

static void HandlerExplosionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFaintParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_FAINT, monId);
        param->monIndex = monId;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersFocusEnergy[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerFocusEnergy },
};

static const BattleEventHandlerEntry *EventAddFocusEnergy(u32 *priority) {
    *priority = 1;
    return sHandlersFocusEnergy;
}

static void HandlerFocusEnergy(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *flag;
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        !GetAdditionalConditionFlag(GetBattleMon(flow, monId), 9)) {
        flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        flag->monIndex = monId;
        flag->flag = 9;
        BattleHandler_PopWork(flow, flag);
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0x411);
        BattleHandler_AddArg(&message->string, monId);
        BattleHandler_PopWork(flow, message);
    }
}

// Charge's steps, the item's work[0]: nothing yet, the turn Charge itself was used, and the later move that it
// doubles
enum {
    BATTLE_CHARGE_STEP_NONE = 0,
    BATTLE_CHARGE_STEP_USED = 1,
    BATTLE_CHARGE_STEP_BOOST = 2,
};

static const BattleEventHandlerEntry sHandlersCharge[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerCharge },
    { BATTLE_EVENT_MOVE_SEQUENCE_START, HandlerChargeStart },
    { BATTLE_EVENT_MOVE_POWER, HandlerChargePower },
    { BATTLE_EVENT_MOVE_SEQUENCE_END, HandlerChargeEnd },
};

static const BattleEventHandlerEntry *EventAddCharge(u32 *priority) {
    *priority = 4;
    return sHandlersCharge;
}

static void HandlerCharge(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE) == BattleEventItem_GetSubID(item)) {
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0x298);
        BattleHandler_AddArg(&message->string, monId);
        BattleHandler_PopWork(flow, message);
        BattleEventVar_RewriteValue(0x3e, 1);
        work[6] = TRUE;
        work[0] = BATTLE_CHARGE_STEP_USED;
    }
}

static void HandlerChargePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[0] == BATTLE_CHARGE_STEP_BOOST && BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == TYPE_ELECTRIC) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, 0x2000);
    }
}

static void HandlerChargeStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE) != BattleEventItem_GetSubID(item)) {
        work[0] = BATTLE_CHARGE_STEP_BOOST;
    }
}

static void HandlerChargeEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && work[0] == BATTLE_CHARGE_STEP_BOOST) {
        BattleEventItem_Remove(item);
    }
}

static const BattleEventHandlerEntry sHandlersPerishSong[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_EFFECTIVE, HandlerPerishSongStart },
    { 0x5, HandlerBypassSubstitute },
};

static const BattleEventHandlerEntry *EventAddPerishSong(u32 *priority) {
    *priority = 2;
    return sHandlersPerishSong;
}

static void HandlerPerishSongStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 1, 0x77);
        BattleHandler_PopWork(flow, message);
    }
}

static void HandlerBypassSubstitute(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE) == BattleEventItem_GetSubID(item)) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 0);
    }
}

static const BattleEventHandlerEntry sHandlersLeechSeed[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CONTINUE, HandlerLeechSeed },
};

static const BattleEventHandlerEntry *EventAddLeechSeed(u32 *priority) {
    *priority = 1;
    return sHandlersLeechSeed;
}

static void HandlerLeechSeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(
            BATTLE_EVAR_CONDITION_PARAM,
            MakeConditionParamPermanent(BattleServerFlow_GetMonBattlePosition(flow, monId)).raw);
    }
}

static const BattleEventHandlerEntry sHandlersPayDay[] = {
    { BATTLE_EVENT_DAMAGE_DETERMINE, HandlerPayDay },
};

static const BattleEventHandlerEntry *EventAddPayDay(u32 *priority) {
    *priority = 1;
    return sHandlersPayDay;
}

static void HandlerPayDay(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleServerFlow_AddPayDayMoney(flow, GetBattleMonStat(GetBattleMon(flow, monId), BATTLEMON_LEVEL) * 5,
                                        monId)) {
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 1, 0x7a);
        BattleHandler_PopWork(flow, message);
    }
}

static const BattleEventHandlerEntry sHandlersRage[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerRageStart },
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerRageBuild },
    { BATTLE_EVENT_ACTION_START, HandlerRageEnd },
};

static const BattleEventHandlerEntry *EventAddRage(u32 *priority) {
    *priority = 3;
    return sHandlersRage;
}

static void HandlerRageStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (BattleEventVar_GetValue(BATTLE_EVAR_MOVE) == BattleEventItem_GetSubID(item)) {
            work[6] = TRUE;
        } else {
            RemoveForce(GetBattleMon(flow, monId), BattleEventItem_GetSubID(item));
        }
    }
}

static void HandlerRageBuild(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 && !IsFainted(GetBattleMon(flow, monId))) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->stat = 1;
        param->change = 1;
        param->showFail = 0;
        param->count = 1;
        param->monIds[0] = monId;
        param->flag = 1;
        BattleHandler_StringSetup(&param->string, 2, 0x214);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerRageEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && work[6] != 0) {
        RemoveForce(GetBattleMon(flow, monId), BattleEventItem_GetSubID(item));
    }
}

static const BattleEventHandlerEntry sHandlersAquaRing[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerAquaRing },
};

static const BattleEventHandlerEntry *EventAddAquaRing(u32 *priority) {
    *priority = 1;
    return sHandlersAquaRing;
}

static void HandlerAquaRing(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && !CheckCondition(GetBattleMon(flow, monId), 0x23)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
        param->condition = CONDITION_AQUA_RING;
        param->value = MakeConditionPermanent();
        param->targetIndex = monId;
        BattleHandler_StringSetup(&param->string, 2, 0x259);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersThrash[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerThrash },
    { BATTLE_EVENT_MOVE_SEQUENCE_END, HandlerThrashEnd },
    { BATTLE_EVENT_TURN_CHECK_END, HandlerThrashTurnCheck },
};

static const BattleEventHandlerEntry *EventAddThrash(u32 *priority) {
    *priority = 3;
    return sHandlersThrash;
}

static void HandlerThrash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 turns;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && !CheckCondition(GetBattleMon(flow, monId), 0x19) &&
        work[6] == 0) {
        turns = BattleRandom(2) + 2;
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
        param->condition = CONDITION_MOVE_LOCK;
        param->value = AddTurnCondition(turns, BattleEventItem_GetSubID(item));
        param->showFail = 0;
        param->targetIndex = monId;
        BattleHandler_PopWork(flow, param);
        work[6] = TRUE;
        work[0] = turns;
    }
}

static void HandlerThrashEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BOOL remove;
    BattleHandlerCureConditionParam *cure;
    BattleHandlerAddConditionParam *confuse;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (work[6] != 0) {
            remove = FALSE;
            if (work[0] != 0) {
                work[0]--;
            }
            if (BattleEventVar_GetValue(BATTLE_EVAR_FLAG) == 0) {
                cure = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
                cure->condition = 0x19;
                cure->count = 1;
                cure->monIds[0] = monId;
                BattleHandler_PopWork(flow, cure);
                remove = TRUE;
            }
            if (work[0] == 0) {
                confuse = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
                confuse->condition = 6;
                BattleCalculation_MakeDefaultCondition(6, mon, &confuse->value);
                confuse->noMessage = TRUE;
                confuse->targetIndex = monId;
                BattleHandler_StringSetup(&confuse->string, 2, 0x168);
                BattleHandler_AddArg(&confuse->string, monId);
                BattleHandler_PopWork(flow, confuse);
                remove = TRUE;
            }
            if (remove) {
                RemoveForce(mon, BattleEventItem_GetSubID(item));
            }
        }
    }
}

static void HandlerThrashTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerCureConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (CheckCondition(mon, CONDITION_SLEEP)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
            param->condition = CONDITION_MOVE_LOCK;
            param->count = 1;
            param->monIds[0] = monId;
            BattleHandler_PopWork(flow, param);
            RemoveForce(mon, BattleEventItem_GetSubID(item));
        }
    }
}

// This part

static const BattleEventHandlerEntry sHandlersUproar[] = {
    { BATTLE_EVENT_DAMAGE_DETERMINE, HandlerUproar },
    { BATTLE_EVENT_MOVE_SEQUENCE_END, HandlerUproarEnd },
    { BATTLE_EVENT_TURN_CHECK_END, HandlerUproarUnlock },
    { BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL, HandlerUproarPreventSleep },
    { BATTLE_EVENT_CHECK_SLEEP_PREVENTED, HandlerUproarYawnCheck },
};

static const BattleEventHandlerEntry *EventAddUproar(u32 *priority) {
    *priority = NELEMS(sHandlersUproar);
    return sHandlersUproar;
}

static void HandlerUproar(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddConditionParam *addParam;
    BattleHandlerMessageParam *messageParam;
    BattleHandlerCureConditionParam *cureParam;
    u8 side;
    u8 *mons;
    u32 i;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (!CheckCondition(GetBattleMon(flow, monId), 0x19) && work[6] == 0) {
            addParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            addParam->condition = 0x19;
            addParam->value = AddTurnCondition(3, BattleEventItem_GetSubID(item));
            addParam->showFail = 0;
            addParam->targetIndex = monId;
            BattleHandler_PopWork(flow, addParam);

            messageParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&messageParam->string, 2, 0x2bf);
            BattleHandler_AddArg(&messageParam->string, monId);
            BattleHandler_PopWork(flow, messageParam);

            side = BattleServerFlow_GetMonBattlePosition(flow, monId);
            mons = BattleServerFlow_GetHandlerWork(flow, 7);
            mons[0] = HandlerGetAlivePartyCount(flow, side | 0x800, &mons[1]);
            for (i = 0; i < mons[0]; i++) {
                if (CheckCondition(GetBattleMon(flow, mons[1 + i]), 2)) {
                    cureParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
                    cureParam->condition = 2;
                    cureParam->count = 1;
                    cureParam->monIds[0] = mons[1 + i];
                    BattleHandler_StringSetup(&cureParam->string, 2, 0x2c2);
                    BattleHandler_AddArg(&cureParam->string, mons[1 + i]);
                    BattleHandler_PopWork(flow, cureParam);
                }
            }
            work[6] = 1;
        }
    }
}

static void HandlerUproarEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerCureConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleEventVar_GetValue(BATTLE_EVAR_FLAG) == 0) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
        param->condition = CONDITION_MOVE_LOCK;
        param->count = 1;
        param->monIds[0] = monId;
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerUproarUnlock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && work[6] != 0) {
        mon = GetBattleMon(flow, monId);
        if (!IsFainted(mon)) {
            if (!CheckCondition(mon, CONDITION_MOVE_LOCK)) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
                BattleHandler_StringSetup(&param->string, 2, 0x2ce);
                BattleHandler_AddArg(&param->string, monId);
                BattleHandler_PopWork(flow, param);
                RemoveForce(mon, BattleEventItem_GetSubID(item));
            } else {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
                BattleHandler_StringSetup(&param->string, 2, 0x2cb);
                BattleHandler_AddArg(&param->string, monId);
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static void HandlerUproarPreventSleep(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;
    u8 targetId;

    if (work[6] != 0 && BattleEventVar_GetValue(BATTLE_EVAR_CONDITION) == CONDITION_SLEEP &&
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        BattleHandler_StringSetup(&param->string, 2, targetId == monId ? 0x2c8 : 0x2c5);
        BattleHandler_AddArg(&param->string, targetId);
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerUproarYawnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[6] != 0) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersRollout[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerRolloutStart },    { BATTLE_EVENT_MOVE_EXECUTE_FAIL, HandlerRolloutMiss },
    { BATTLE_EVENT_MOVE_EXECUTE_NO_EFFECT, HandlerRolloutMiss }, { BATTLE_EVENT_MOVE_SEQUENCE_END, HandlerRolloutEnd },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerRolloutPower },
};

static const BattleEventHandlerEntry *EventAddRollout(u32 *priority) {
    *priority = NELEMS(sHandlersRollout);
    return sHandlersRollout;
}

static void HandlerRolloutStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (!CheckCondition(mon, CONDITION_MOVE_LOCK) && !CheckCondition(mon, CONDITION_SLEEP) && work[6] == 0) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            param->condition = CONDITION_MOVE_LOCK;
            param->value = AddTurnCondition(5, BattleEventItem_GetSubID(item));
            param->showFail = 0;
            param->targetIndex = monId;
            BattleHandler_PopWork(flow, param);
            work[0] = 0;
            work[1] = 5;
            work[6] = 1;
        }
    }
}

static void HandlerRolloutMiss(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        HandlerRolloutUnlock(item, flow, monId, work);
    }
}

static void HandlerRolloutEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleEventVar_GetValue(BATTLE_EVAR_FLAG) == 0) {
        HandlerRolloutUnlock(item, flow, monId, work);
    }
}

static void HandlerRolloutUnlock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerCureConditionParam *param;

    param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
    param->monIds[0] = monId;
    param->count = 1;
    param->condition = CONDITION_MOVE_LOCK;
    BattleHandler_PopWork(flow, param);
    work[6] = 0;
    RemoveHandlerForce(monId, BattleEventItem_GetSubID(item));
}

static void HandlerRolloutPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u32 i;
    u32 ratio;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        ratio = 1;
        for (i = 0; i < work[0]; i++) {
            ratio *= 2;
        }
        if (GetAdditionalConditionFlag(mon, 7)) {
            ratio *= 2;
        }
        MultiplyBasePower(ratio);
        work[0]++;
        if (work[0] >= work[1]) {
            RemoveHandlerForce(monId, BattleEventItem_GetSubID(item));
        }
    }
}

static const BattleEventHandlerEntry sHandlersTripleKick[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerTripleKickPower },
    { BATTLE_EVENT_CHECK_MULTIHIT_HITS, HandlerTripleKickHitCount },
};

static const BattleEventHandlerEntry *EventAddTripleKick(u32 *priority) {
    *priority = NELEMS(sHandlersTripleKick);
    return sHandlersTripleKick;
}

static void HandlerTripleKickPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        work[0]++;
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, work[0] * 10);
    }
}

static void HandlerTripleKickHitCount(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(0x42, 1);
    }
}

static const BattleEventHandlerEntry sHandlersGyroBall[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerGyroBall },
};

static const BattleEventHandlerEntry *EventAddGyroBall(u32 *priority) {
    *priority = NELEMS(sHandlersGyroBall);
    return sHandlersGyroBall;
}

static void HandlerGyroBall(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *attacker;
    BattleMon *target;
    u16 attackerSpeed;
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        attacker = GetBattleMon(flow, monId);
        target = GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER));
        attackerSpeed = BattleServerFlow_CalculationSpeed(flow, attacker, FALSE);
        power = 25 * BattleServerFlow_CalculationSpeed(flow, target, FALSE) / attackerSpeed + 1;
        if (power > 150) {
            power = 150;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static const BattleEventHandlerEntry sHandlersRevenge[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerRevenge },
};

static const BattleEventHandlerEntry *EventAddRevenge(u32 *priority) {
    *priority = NELEMS(sHandlersRevenge);
    return sHandlersRevenge;
}

static void HandlerRevenge(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 targetId;
    u8 i;
    BattleMonDamageRecord record;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        i = 0;
        while (GetDamageReceived(mon, 0, i++, &record)) {
            if (record.attackerId == targetId && record.damage != 0) {
                MultiplyBasePower(2);
                return;
            }
        }
    }
}

// Flail's and Reversal's power for HP left, in 48ths of the maximum (table name from swan)
typedef struct FlailPowerEntry {
    u16 ratio;
    u16 power;
} FlailPowerEntry;

static const BattleEventHandlerEntry sHandlersFlail[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerFlail },
};

static const BattleEventHandlerEntry *EventAddFlail(u32 *priority) {
    *priority = NELEMS(sHandlersFlail);
    return sHandlersFlail;
}

static void HandlerFlail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    static const FlailPowerEntry FLAIL_POWER_TABLE[] = {
        { 1, 200 }, { 4, 150 }, { 9, 100 }, { 16, 80 }, { 32, 40 }, { 48, 20 },
    };
    BattleMon *mon;
    s32 hp;
    s32 maxHp;
    u32 ratio;
    u32 i;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        hp = GetBattleMonStat(mon, BATTLEMON_HP);
        maxHp = GetBattleMonStat(mon, BATTLEMON_MAX_HP);
        ratio = hp * 48 / maxHp;
        if (ratio == 0) {
            ratio = 1;
        }
        for (i = 0; i < NELEMS(FLAIL_POWER_TABLE) - 1; i++) {
            if (ratio <= FLAIL_POWER_TABLE[i].ratio) {
                break;
            }
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, FLAIL_POWER_TABLE[i].power);
    }
}

static const BattleEventHandlerEntry sHandlersFacade[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerFacade },
};

static const BattleEventHandlerEntry *EventAddFacade(u32 *priority) {
    *priority = NELEMS(sHandlersFacade);
    return sHandlersFacade;
}

static void HandlerFacade(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 status;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        status = GetBattleMonStatus(GetBattleMon(flow, monId));
        if (status == CONDITION_POISON || status == CONDITION_PARALYSIS || status == CONDITION_BURN) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersPayback[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerPayback },
};

static const BattleEventHandlerEntry *EventAddPayback(u32 *priority) {
    *priority = NELEMS(sHandlersPayback);
    return sHandlersPayback;
}

static void HandlerPayback(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (GetTurnFlag(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)), 1)) {
            MultiplyBasePower(2);
        }
    }
}

static const BattleEventHandlerEntry sHandlersEruption[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerEruption },
};

static const BattleEventHandlerEntry *EventAddEruption(u32 *priority) {
    *priority = NELEMS(sHandlersEruption);
    return sHandlersEruption;
}

static void HandlerEruption(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u32 hp;
    u32 maxHp;
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        hp = GetBattleMonStat(mon, BATTLEMON_HP);
        maxHp = GetBattleMonStat(mon, BATTLEMON_MAX_HP);
        power = PML_MoveGetBasePower(BattleEventItem_GetSubID(item));
        power = power * hp / maxHp;
        if (power == 0) {
            power = 1;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static const BattleEventHandlerEntry sHandlersCrushGrip[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerCrushGrip },
};

static const BattleEventHandlerEntry *EventAddCrushGrip(u32 *priority) {
    *priority = NELEMS(sHandlersCrushGrip);
    return sHandlersCrushGrip;
}

static void HandlerCrushGrip(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        power =
            GetRatioOverZero(120, GetHPRatio(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)))) / 100;
        if (power == 0) {
            power = 1;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static const BattleEventHandlerEntry sHandlersBrine[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerBrine },
};

static const BattleEventHandlerEntry *EventAddBrine(u32 *priority) {
    *priority = NELEMS(sHandlersBrine);
    return sHandlersBrine;
}

static void HandlerBrine(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (GetHPRatio(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER))) <= FX32_CONST(50)) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersReturn[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerReturn },
};

static const BattleEventHandlerEntry *EventAddReturn(u32 *priority) {
    *priority = NELEMS(sHandlersReturn);
    return sHandlersReturn;
}

static void HandlerReturn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        power = PokemonParty_GetParam(GetSrcData(GetBattleMon(flow, monId)), 9, NULL) * 10 / 25;
        if (power == 0) {
            power = 1;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static const BattleEventHandlerEntry sHandlersFrustration[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerFrustration },
};

static const BattleEventHandlerEntry *EventAddFrustration(u32 *priority) {
    *priority = NELEMS(sHandlersFrustration);
    return sHandlersFrustration;
}

static void HandlerFrustration(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        power = (255 - PokemonParty_GetParam(GetSrcData(GetBattleMon(flow, monId)), 9, NULL)) * 10 / 25;
        if (power == 0) {
            power = 1;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static const BattleEventHandlerEntry sHandlersWakeUpSlap[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerWakeUpSlapPower },
    { 0x83, HandlerWakeUpSlapSleepCure },
};

static const BattleEventHandlerEntry *EventAddWakeUpSlap(u32 *priority) {
    *priority = NELEMS(sHandlersWakeUpSlap);
    return sHandlersWakeUpSlap;
}

static void HandlerWakeUpSlapPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *target;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        target = GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER));
        if (!IsSubstituteActive(target) && CheckCondition(target, CONDITION_SLEEP)) {
            MultiplyBasePower(2);
        }
    }
}

static void HandlerWakeUpSlapSleepCure(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerCureConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        if (CheckCondition(GetBattleMon(flow, targetId), 2)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
            param->monIds[0] = targetId;
            param->count = 1;
            param->condition = CONDITION_SLEEP;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSmellingSalts[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerSmellingSaltsPower },
    { 0x83, HandlerSmellingSaltsParaCure },
};

static const BattleEventHandlerEntry *EventAddSmellingSalts(u32 *priority) {
    *priority = NELEMS(sHandlersSmellingSalts);
    return sHandlersSmellingSalts;
}

static void HandlerSmellingSaltsPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *target;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        target = GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER));
        if (!IsSubstituteActive(target) && CheckCondition(target, CONDITION_PARALYSIS)) {
            MultiplyBasePower(2);
        }
    }
}

static void HandlerSmellingSaltsParaCure(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerCureConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        if (targetId != BATTLE_POSITION_POKEMON_NO_MON && CheckCondition(GetBattleMon(flow, targetId), 1)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
            param->monIds[0] = targetId;
            param->count = 1;
            param->condition = CONDITION_PARALYSIS;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersPresent[] = {
    { BATTLE_EVENT_CHECK_DAMAGE_TO_RECOVER, HandlerPresentRandomCheck },
    { BATTLE_EVENT_APPLY_DAMAGE_TO_RECOVER, HandlerPresentHeal },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerPresentPower },
};

static const BattleEventHandlerEntry *EventAddPresent(u32 *priority) {
    *priority = NELEMS(sHandlersPresent);
    return sHandlersPresent;
}

static void HandlerPresentRandomCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (RollEffectChance(20)) {
            work[0] = BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
        }
        SetMoveEffectIndex(flow, work[0] != 0 ? 1 : 0);
    }
}

static void HandlerPresentHeal(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BattleHandlerRecoverHPParam *healParam;
    BattleHandlerMessageParam *messageParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && work[0] != 0) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        target = GetBattleMon(flow, targetId);
        if (!IsMonFullHP(target)) {
            healParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
            healParam->targetIndex = targetId;
            healParam->amount = DivideMaxHPZeroCheck(target, 4);
            BattleHandler_StringSetup(&healParam->string, 2, 0x183);
            BattleHandler_AddArg(&healParam->string, targetId);
            BattleHandler_PopWork(flow, healParam);
        } else {
            messageParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&messageParam->string, 2, 0xd2);
            BattleHandler_AddArg(&messageParam->string, targetId);
            BattleHandler_PopWork(flow, messageParam);
        }
    }
}

static void HandlerPresentPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 rand;
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        power = 80;
        rand = BattleRandom(80);
        if (rand < 40) {
            power = 40;
        } else if (rand >= 70) {
            power = 120;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

// Trump Card's power for the PP left after it is used
static const BattleEventHandlerEntry sHandlersTrumpCard[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerTrumpCard },
};

static const BattleEventHandlerEntry *EventAddTrumpCard(u32 *priority) {
    *priority = NELEMS(sHandlersTrumpCard);
    return sHandlersTrumpCard;
}

static void HandlerTrumpCard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    static const u16 sTrumpCardPower[] = { 200, 80, 60, 50, 40 };
    BattleMon *mon;
    u8 slot;
    u8 pp;
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        slot = BattleMon_FindMoveSlot(mon, BattleEventItem_GetSubID(item));
        if (slot != MOVE_SLOT_NONE) {
            pp = GetMovePP(mon, slot);
            if (pp >= NELEMS(sTrumpCardPower)) {
                pp = 4;
            }
            power = sTrumpCardPower[pp];
        } else {
            power = 40;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

// The stat stages whose raises Punishment counts
static const BattleEventHandlerEntry sHandlersPunishment[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerPunishment },
};

static const BattleEventHandlerEntry *EventAddPunishment(u32 *priority) {
    *priority = NELEMS(sHandlersPunishment);
    return sHandlersPunishment;
}

static void HandlerPunishment(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    static const u32 sPunishmentStats[] = { 1, 2, 3, 4, 5, 6, 7 };
    BattleMon *target;
    u32 i;
    u32 count;
    s32 stage;
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        target = GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER));
        count = 0;
        for (i = 0; i < NELEMS(sPunishmentStats); i++) {
            stage = GetBattleMonStat(target, sPunishmentStats[i]);
            if (stage > 6) {
                count += stage - 6;
            }
        }
        power = 60 + count * 20;
        if (power > 200) {
            power = 200;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static const BattleEventHandlerEntry sHandlersFuryCutter[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerFuryCutter },
};

static const BattleEventHandlerEntry *EventAddFuryCutter(u32 *priority) {
    *priority = NELEMS(sHandlersFuryCutter);
    return sHandlersFuryCutter;
}

static void HandlerFuryCutter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u32 power;
    u32 count;
    u32 i;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        if (GetPreviousMoveID(mon) == BattleEventItem_GetSubID(item)) {
            power = BattleEventVar_GetValue(BATTLE_EVAR_POWER);
            count = GetConsecutiveMoveCount(mon);
            for (i = 0; i < count; i++) {
                power *= 2;
                if (power > 160) {
                    power = 160;
                    break;
                }
            }
            BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
        }
    }
}

static const BattleEventHandlerEntry sHandlersAssurance[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerAssurance },
};

static const BattleEventHandlerEntry *EventAddAssurance(u32 *priority) {
    *priority = NELEMS(sHandlersAssurance);
    return sHandlersAssurance;
}

static void HandlerAssurance(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (GetTurnFlag(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)), 2)) {
            MultiplyBasePower(2);
        }
    }
}

static const BattleEventHandlerEntry sHandlersLowKick[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerLowKick },
};

static const BattleEventHandlerEntry *EventAddLowKick(u32 *priority) {
    *priority = NELEMS(sHandlersLowKick);
    return sHandlersLowKick;
}

static void HandlerLowKick(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 weight;
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        weight = BattleServerFlow_GetMonWeight(
            flow, GetMonID(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER))));
        if (weight >= 2000) {
            power = 120;
        } else if (weight >= 1000) {
            power = 100;
        } else if (weight >= 500) {
            power = 80;
        } else if (weight >= 250) {
            power = 60;
        } else if (weight >= 100) {
            power = 40;
        } else {
            power = 20;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static const BattleEventHandlerEntry sHandlersWeatherBall[] = {
    { BATTLE_EVENT_GET_MOVE_PARAM, HandlerWeatherBallType },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerWeatherBallPower },
};

static const BattleEventHandlerEntry *EventAddWeatherBall(u32 *priority) {
    *priority = NELEMS(sHandlersWeatherBall);
    return sHandlersWeatherBall;
}

static void HandlerWeatherBallType(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 weather;
    u8 type;
    u8 effect;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        weather = GetWeather(flow);
        type = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE);
        effect = 0;
        switch (weather) {
        case BTL_WEATHER_SUN:
            type = TYPE_FIRE;
            effect = 1;
            break;
        case BTL_WEATHER_RAIN:
            type = TYPE_WATER;
            effect = 4;
            break;
        case BTL_WEATHER_SANDSTORM:
            type = TYPE_ROCK;
            effect = 3;
            break;
        case BTL_WEATHER_HAIL:
            type = TYPE_ICE;
            effect = 2;
            break;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE_TYPE, type);
        SetMoveEffectIndex(flow, effect);
    }
}

static void HandlerWeatherBallPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (GetWeather(flow) != 0) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, BattleEventVar_GetValue(BATTLE_EVAR_POWER) * 2);
        }
    }
}

static const BattleEventHandlerEntry sHandlersTwister[] = {
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerTwisterFlyCheck },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerTwisterPower },
};

static const BattleEventHandlerEntry *EventAddTwister(u32 *priority) {
    *priority = NELEMS(sHandlersTwister);
    return sHandlersTwister;
}

static void HandlerTwisterFlyCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SEMI_INVULN_STATE) == BATTLE_SEMI_INVULN_AIR) {
        BattleEventVar_RewriteValue(0x42, 0);
    }
}

static void HandlerTwisterPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (GetAdditionalConditionFlag(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)),
                                       BATTLE_SEMI_INVULN_AIR)) {
            MultiplyBasePower(2);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSkyUppercut[] = {
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerSkyUppercut },
};

static const BattleEventHandlerEntry *EventAddSkyUppercut(u32 *priority) {
    *priority = NELEMS(sHandlersSkyUppercut);
    return sHandlersSkyUppercut;
}

static void HandlerSkyUppercut(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SEMI_INVULN_STATE) == BATTLE_SEMI_INVULN_AIR) {
        BattleEventVar_RewriteValue(0x42, 0);
    }
}

static const BattleEventHandlerEntry sHandlersThunder[] = {
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerThunderFlyCheck },
    { BATTLE_EVENT_CHECK_ALWAYS_HIT, HandlerThunderRainCheck },
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerThunderSunCheck },
};

static const BattleEventHandlerEntry *EventAddThunder(u32 *priority) {
    *priority = NELEMS(sHandlersThunder);
    return sHandlersThunder;
}

static void HandlerThunderFlyCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SEMI_INVULN_STATE) == BATTLE_SEMI_INVULN_AIR) {
        BattleEventVar_RewriteValue(0x42, 0);
    }
}

static void HandlerThunderRainCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && GetWeather(flow) == BTL_WEATHER_RAIN) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static void HandlerThunderSunCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && GetWeather(flow) == 1) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_ACCURACY, 50);
    }
}

static const BattleEventHandlerEntry sHandlersBlizzard[] = {
    { BATTLE_EVENT_CHECK_ALWAYS_HIT, HandlerBlizzard },
};

static const BattleEventHandlerEntry *EventAddBlizzard(u32 *priority) {
    *priority = NELEMS(sHandlersBlizzard);
    return sHandlersBlizzard;
}

static void HandlerBlizzard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && GetWeather(flow) == BTL_WEATHER_HAIL) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersEarthquake[] = {
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerEarthquakeDigCheck },
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerEarthquakeDamage },
};

static const BattleEventHandlerEntry *EventAddEarthquake(u32 *priority) {
    *priority = NELEMS(sHandlersEarthquake);
    return sHandlersEarthquake;
}

static void HandlerEarthquakeDigCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SEMI_INVULN_STATE) == BATTLE_SEMI_INVULN_UNDERGROUND) {
        BattleEventVar_RewriteValue(0x42, 0);
    }
}

static void HandlerEarthquakeDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (GetAdditionalConditionFlag(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)), 5)) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersJudgement[] = {
    { BATTLE_EVENT_GET_MOVE_PARAM, HandlerJudgement },
};

static const BattleEventHandlerEntry *EventAddJudgement(u32 *priority) {
    *priority = NELEMS(sHandlersJudgement);
    return sHandlersJudgement;
}

static void HandlerJudgement(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 heldItem;
    u8 type;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleServerFlow_CanUseHeldItem(flow, monId)) {
        heldItem = GetBattleMonHeldItem(GetBattleMon(flow, monId));
        type = TYPE_NORMAL;
        switch (heldItem) {
        case ITEM_FLAME_PLATE:
            type = TYPE_FIRE;
            break;
        case ITEM_SPLASH_PLATE:
            type = TYPE_WATER;
            break;
        case ITEM_ZAP_PLATE:
            type = TYPE_ELECTRIC;
            break;
        case ITEM_MEADOW_PLATE:
            type = TYPE_GRASS;
            break;
        case ITEM_ICICLE_PLATE:
            type = TYPE_ICE;
            break;
        case ITEM_FIST_PLATE:
            type = TYPE_FIGHTING;
            break;
        case ITEM_TOXIC_PLATE:
            type = TYPE_POISON;
            break;
        case ITEM_EARTH_PLATE:
            type = TYPE_GROUND;
            break;
        case ITEM_SKY_PLATE:
            type = TYPE_FLYING;
            break;
        case ITEM_MIND_PLATE:
            type = TYPE_PSYCHIC;
            break;
        case ITEM_INSECT_PLATE:
            type = TYPE_BUG;
            break;
        case ITEM_STONE_PLATE:
            type = TYPE_ROCK;
            break;
        case ITEM_SPOOKY_PLATE:
            type = TYPE_GHOST;
            break;
        case ITEM_DRACO_PLATE:
            type = TYPE_DRAGON;
            break;
        case ITEM_DREAD_PLATE:
            type = TYPE_DARK;
            break;
        case ITEM_IRON_PLATE:
            type = TYPE_STEEL;
            break;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE_TYPE, type);
    }
}

static const BattleEventHandlerEntry sHandlersTechnoBlast[] = {
    { BATTLE_EVENT_GET_MOVE_PARAM, HandlerTechnoBlast },
};

static const BattleEventHandlerEntry *EventAddTechnoBlast(u32 *priority) {
    *priority = NELEMS(sHandlersTechnoBlast);
    return sHandlersTechnoBlast;
}

static void HandlerTechnoBlast(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 heldItem;
    u8 type;
    u8 effect;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleServerFlow_CanUseHeldItem(flow, monId)) {
        heldItem = GetBattleMonHeldItem(GetBattleMon(flow, monId));
        type = TYPE_NORMAL;
        effect = 0;
        switch (heldItem) {
        case ITEM_DOUSE_DRIVE:
            type = TYPE_WATER;
            effect = 1;
            break;
        case ITEM_SHOCK_DRIVE:
            type = TYPE_ELECTRIC;
            effect = 2;
            break;
        case ITEM_BURN_DRIVE:
            type = TYPE_FIRE;
            effect = 3;
            break;
        case ITEM_CHILL_DRIVE:
            type = TYPE_ICE;
            effect = 4;
            break;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE_TYPE, type);
        SetMoveEffectIndex(flow, effect);
    }
}

static const BattleEventHandlerEntry sHandlersHiddenPower[] = {
    { BATTLE_EVENT_GET_MOVE_PARAM, HandlerHiddenPowerType },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerHiddenPowerPower },
};

static const BattleEventHandlerEntry *EventAddHiddenPower(u32 *priority) {
    *priority = NELEMS(sHandlersHiddenPower);
    return sHandlersHiddenPower;
}

static void HandlerHiddenPowerType(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE_TYPE, getHiddenPowerType(GetSrcData(GetBattleMon(flow, monId))));
    }
}

static void HandlerHiddenPowerPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, getHiddenPowerBasePwr(GetSrcData(GetBattleMon(flow, monId))));
    }
}

static const BattleEventHandlerEntry sHandlersNaturalGift[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerNaturalGiftCheckFail },
    { BATTLE_EVENT_GET_MOVE_PARAM, HandlerNaturalGiftType },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerNaturalGiftPower },
    { BATTLE_EVENT_MOVE_EXECUTE_END, HandlerNaturalGiftEnd },
};

static const BattleEventHandlerEntry *EventAddNaturalGift(u32 *priority) {
    *priority = NELEMS(sHandlersNaturalGift);
    return sHandlersNaturalGift;
}

static void HandlerNaturalGiftCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 heldItem;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (!BattleServerFlow_CanUseHeldItem(flow, monId)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
            return;
        }
        heldItem = GetBattleMonHeldItem(GetBattleMon(flow, monId));
        // Read once for nothing, then again for the check
        ItemGetParam(heldItem, 0xb);
        if (heldItem == 0 || ItemGetParam(heldItem, 0xb) == 0) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
        }
    }
}

static void HandlerNaturalGiftType(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE_TYPE,
                                    ItemGetParam(GetBattleMonHeldItem(GetBattleMon(flow, monId)), 0xc));
    }
}

static void HandlerNaturalGiftPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER,
                                    ItemGetParam(GetBattleMonHeldItem(GetBattleMon(flow, monId)), 0xb));
    }
}

static void HandlerNaturalGiftEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerConsumeItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CONSUME_ITEM, monId);
        param->skipDisplay = 1;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersKnockOff[] = {
    { 0x83, HandlerKnockOff },
};

static const BattleEventHandlerEntry *EventAddKnockOff(u32 *priority) {
    *priority = NELEMS(sHandlersKnockOff);
    return sHandlersKnockOff;
}

static void HandlerKnockOff(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    u16 heldItem;
    BattleHandlerSetItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        if (!IsItemSwapBlocked(flow, monId, targetId)) {
            heldItem = GetBattleMonHeldItem(GetBattleMon(flow, targetId));
            if (heldItem != 0) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_ITEM, monId);
                param->targetIndex = targetId;
                param->item = 0;
                BattleHandler_StringSetup(&param->string, 2, 0x41a);
                BattleHandler_AddArg(&param->string, monId);
                BattleHandler_AddArg(&param->string, targetId);
                BattleHandler_AddArg(&param->string, heldItem);
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersMagicCoat[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerMagicCoatCheckFail },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerMagicCoat },
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerMagicCoatWait },
    { BATTLE_EVENT_REFLECT_MOVE, HandlerMagicCoatReflect },
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerMagicCoatTurnCheck },
};

static const BattleEventHandlerEntry *EventAddMagicCoat(u32 *priority) {
    *priority = NELEMS(sHandlersMagicCoat);
    return sHandlersMagicCoat;
}

static void HandlerMagicCoatCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;

    attackerId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    if (attackerId == monId) {
        if (IsMonLastInTurnOrder(flow, monId)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
        }
    } else if (!IsAllyMonID(monId, attackerId)) {
        CommonMagicCoatCheckMoveEffect(item, flow, monId, work);
    }
}

static void HandlerMagicCoat(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && work[6] == 0) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x2f9);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
        work[6] = 1;
    }
}

static void HandlerMagicCoatWait(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonMagicCoatWait(item, flow, monId, work);
}

static void HandlerMagicCoatReflect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1)) {
        CommonMoveProtectedMessage(item, flow, monId, work);
    }
}

static void HandlerMagicCoatTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventItem_Remove(item);
    }
}

static const BattleEventHandlerEntry sHandlersSnatch[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerSnatch },
    { BATTLE_EVENT_CHECK_MOVE_STEAL, HandlerSnatchCheckMoveEffect },
    { BATTLE_EVENT_STEAL_MOVE, HandlerSnatchStealMove },
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerSnatchTurnCheck },
};

static const BattleEventHandlerEntry *EventAddSnatch(u32 *priority) {
    *priority = NELEMS(sHandlersSnatch);
    return sHandlersSnatch;
}

static void HandlerSnatch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && !IsMonLastInTurnOrder(flow, monId)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x2ef);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
        work[6] = 1;
    }
}

static void HandlerSnatchCheckMoveEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;

    attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
    if (attackerId != monId && getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 5) &&
        !CheckCondition(GetBattleMon(flow, monId), 0x21) && BattleEventVar_RewriteValue(BATTLE_EVAR_MON, monId)) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_DEFENDER, monId);
        work[0] = 1;
    }
}

static void HandlerSnatchStealMove(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && work[0] != 0) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x2f2);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER));
        BattleHandler_PopWork(flow, param);
        BattleEventItem_Remove(item);
    }
}

static void HandlerSnatchTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventItem_Remove(item);
    }
}

static const BattleEventHandlerEntry sHandlersThief[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerThiefStart },
    { 0x83, HandlerThief },
};

static const BattleEventHandlerEntry *EventAddThief(u32 *priority) {
    *priority = NELEMS(sHandlersThief);
    return sHandlersThief;
}

static void HandlerThiefStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        work[0] = GetBattleMonHeldItem(GetBattleMon(flow, monId)) != 0 ? TRUE : FALSE;
    }
}

static void HandlerThief(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BattleHandlerSwapItemParam *swapParam;
    BattleHandlerMoveEffectParam *effectParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetBattleMonHeldItem(GetBattleMon(flow, monId)) == 0 && work[0] == 0) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        if (targetId != BATTLE_POSITION_POKEMON_NO_MON) {
            target = GetBattleMon(flow, targetId);
            if (GetBattleMonHeldItem(target) != 0 && !IsItemSwapBlocked(flow, monId, targetId)) {
                swapParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_SWAP_ITEM, monId);
                swapParam->otherIndex = targetId;
                BattleHandler_StringSetup(&swapParam->firstString, 2, 0x421);
                BattleHandler_AddArg(&swapParam->firstString, monId);
                BattleHandler_AddArg(&swapParam->firstString, targetId);
                BattleHandler_AddArg(&swapParam->firstString, GetBattleMonHeldItem(target));
                BattleHandler_PopWork(flow, swapParam);

                effectParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_MOVE_EFFECT_INDEX, monId);
                effectParam->header.checkPreviousResult = 1;
                effectParam->index = 1;
                BattleHandler_PopWork(flow, effectParam);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersTrick[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerTrick },
};

static const BattleEventHandlerEntry *EventAddTrick(u32 *priority) {
    *priority = NELEMS(sHandlersTrick);
    return sHandlersTrick;
}

static void HandlerTrick(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *user;
    BattleMon *target;
    u16 userItem;
    u16 targetItem;
    u16 userSpecies;
    u16 targetSpecies;
    BattleHandlerSwapItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        if (!IsWildOpponent(flow, monId)) {
            user = GetBattleMon(flow, monId);
            target = GetBattleMon(flow, targetId);
            userItem = GetBattleMonHeldItem(user);
            targetItem = GetBattleMonHeldItem(target);
            if (userItem != 0 || targetItem != 0) {
                userSpecies = GetBattleMonSpecies(user);
                targetSpecies = GetBattleMonSpecies(target);
                if (!PML_ItemIsMail(userItem) && !PML_ItemIsMail(targetItem) &&
                    !GiratinaArceusGenesectItemCheck(userSpecies, targetItem) &&
                    !GiratinaArceusGenesectItemCheck(targetSpecies, userItem) &&
                    !GiratinaArceusGenesectItemCheck(userSpecies, userItem) &&
                    !GiratinaArceusGenesectItemCheck(targetSpecies, targetItem)) {
                    param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SWAP_ITEM, monId);
                    param->otherIndex = targetId;
                    BattleHandler_StringSetup(&param->firstString, 2, 0x2aa);
                    BattleHandler_AddArg(&param->firstString, monId);
                    if (targetItem != 0) {
                        BattleHandler_StringSetup(&param->thirdString, 2, 0x2ad);
                        BattleHandler_AddArg(&param->thirdString, monId);
                        BattleHandler_AddArg(&param->thirdString, targetItem);
                    }
                    if (userItem != 0) {
                        BattleHandler_StringSetup(&param->secondString, 2, 0x2ad);
                        BattleHandler_AddArg(&param->secondString, targetId);
                        BattleHandler_AddArg(&param->secondString, userItem);
                    }
                    BattleHandler_PopWork(flow, param);
                }
            }
        }
    }
}

// Each magnitude from 4 to 10: the roll out of 100 it is below, and its power (table name from swan)
typedef struct MagnitudeEntry {
    u8 chance;
    u8 power;
} MagnitudeEntry;

static const BattleEventHandlerEntry sHandlersMagnitude[] = {
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerEarthquakeDigCheck },
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerEarthquakeDamage },
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerMagnitudeEffect },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerMagnitudePower },
};

static const BattleEventHandlerEntry *EventAddMagnitude(u32 *priority) {
    *priority = NELEMS(sHandlersMagnitude);
    return sHandlersMagnitude;
}

static void HandlerMagnitudeEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    static const MagnitudeEntry MAGNITUDE_POWER_TABLE[] = {
        { 5, 10 }, { 15, 30 }, { 35, 50 }, { 65, 70 }, { 85, 90 }, { 95, 110 }, { 100, 150 },
    };
    u8 rand;
    u8 i;
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        rand = BattleRandom(100);
        for (i = 0; i < NELEMS(MAGNITUDE_POWER_TABLE); i++) {
            if (rand < MAGNITUDE_POWER_TABLE[i].chance) {
                break;
            }
        }
        work[0] = MAGNITUDE_POWER_TABLE[i].power;
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 1, 0x68 + i);
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerMagnitudePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (work[0] == 0) {
            work[0] = 10;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, work[0]);
    }
}

static const BattleEventHandlerEntry sHandlersSurf[] = {
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerSurfDiveCheck },
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerSurfPower },
};

static const BattleEventHandlerEntry *EventAddSurf(u32 *priority) {
    *priority = NELEMS(sHandlersSurf);
    return sHandlersSurf;
}

static void HandlerSurfDiveCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SEMI_INVULN_STATE) == BATTLE_SEMI_INVULN_UNDERWATER) {
        BattleEventVar_RewriteValue(0x42, 0);
    }
}

static void HandlerSurfPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (GetAdditionalConditionFlag(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)), 4)) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersStomp[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerStomp },
};

static const BattleEventHandlerEntry *EventAddStomp(u32 *priority) {
    *priority = NELEMS(sHandlersStomp);
    return sHandlersStomp;
}

static void HandlerStomp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (GetAdditionalConditionFlag(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)), 8)) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersFalseSwipe[] = {
    { BATTLE_EVENT_CHECK_ENDURE, HandlerFalseSwipe },
};

static const BattleEventHandlerEntry *EventAddFalseSwipe(u32 *priority) {
    *priority = NELEMS(sHandlersFalseSwipe);
    return sHandlersFalseSwipe;
}

static void HandlerFalseSwipe(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && BattleEventVar_GetValue(BATTLE_EVAR_FLAG) != 0) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_ENDURE_CAUSE, 2);
    }
}

static const BattleEventHandlerEntry sHandlersEndure[] = {
    { BATTLE_EVENT_MOVE_SEQUENCE_START, HandlerProtectStart },
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerProtectCheckFail },
    { BATTLE_EVENT_MOVE_EXECUTE_FAIL, HandlerProtectResetCounter },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerEndure },
    { BATTLE_EVENT_CHECK_ENDURE, HandlerEndureCheck },
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerEndureTurnCheck },
};

static const BattleEventHandlerEntry *EventAddEndure(u32 *priority) {
    *priority = NELEMS(sHandlersEndure);
    return sHandlersEndure;
}

static void HandlerEndure(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x1ff);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
        work[6] = 1;
        IncrementProtectCounter(flow, monId, FALSE);
    }
}

static void HandlerEndureCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId && work[6] != 0 &&
        BattleEventVar_GetValue(BATTLE_EVAR_FLAG) != 0) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_ENDURE_CAUSE, 1);
    }
}

static void HandlerEndureTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventItem_Remove(item);
    }
}

// Protect, Detect, Endure, Wide Guard and Quick Guard
// Protecting again succeeds one time in n, n by how many protections in a row came before
static const BattleEventHandlerEntry sHandlersProtect[] = {
    { BATTLE_EVENT_MOVE_SEQUENCE_START, HandlerProtectStart },
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerProtectCheckFail },
    { BATTLE_EVENT_MOVE_EXECUTE_FAIL, HandlerProtectResetCounter },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerProtect },
};

static const BattleEventHandlerEntry *EventAddProtect(u32 *priority) {
    *priority = NELEMS(sHandlersProtect);
    return sHandlersProtect;
}

static void HandlerProtectStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    static const u16 sProtectMoves[] = { 182, 197, 203, 469, 501 };
    u16 move;
    u32 i;
    BattleHandlerSetCounterParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        move = GetPreviousMoveID(GetBattleMon(flow, monId));
        for (i = 0; i < NELEMS(sProtectMoves); i++) {
            if (move == sProtectMoves[i]) {
                return;
            }
        }
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_COUNTER, monId);
        param->monIndex = monId;
        param->counter = 3;
        param->value = 0;
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerProtectCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    static const u8 sProtectFailChance[] = { 1, 2, 4, 8, 16, 32, 64, 128, 0, 0 };
    u8 count;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        count = GetConditionCount(GetBattleMon(flow, monId), 3);
        if (count != 0) {
            if (count >= NELEMS(sProtectFailChance)) {
                count = NELEMS(sProtectFailChance) - 1;
            }
            if (BattleRandom(sProtectFailChance[count]) != 0) {
                BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
                return;
            }
        }
        if (IsMonLastInTurnOrder(flow, monId)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
        }
    }
}

static void HandlerProtectResetCounter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerSetCounterParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_COUNTER, monId);
        param->monIndex = monId;
        param->counter = 3;
        param->value = 0;
        BattleHandler_PopWork(flow, param);
        BattleEventItem_Remove(item);
    }
}

static void HandlerProtect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *flagParam;
    BattleHandlerMessageParam *messageParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        GetBattleMon(flow, monId);
        flagParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_TURN_FLAG, monId);
        flagParam->monIndex = monId;
        flagParam->flag = 7;
        BattleHandler_PopWork(flow, flagParam);
        IncrementProtectCounter(flow, monId, FALSE);
        messageParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&messageParam->string, 2, 0x205);
        BattleHandler_AddArg(&messageParam->string, monId);
        BattleHandler_PopWork(flow, messageParam);
    }
}

static void IncrementProtectCounter(BattleServerFlow *flow, u8 monId, BOOL checkPreviousResult) {
    BattleMon *mon;
    BattleHandlerSetCounterParam *param;

    mon = GetBattleMon(flow, monId);
    param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_COUNTER, monId);
    param->value = GetConditionCount(mon, 3) + 1;
    param->monIndex = monId;
    param->counter = 3;
    param->header.checkPreviousResult = checkPreviousResult;
    BattleHandler_PopWork(flow, param);
}

// Bide's steps, the item's work[0]: the turn it locks the move in and starts storing, a later storing turn, the turn
// it releases the damage, and its end once it has released it or failed
enum {
    BIDE_STEP_START = 0,
    BIDE_STEP_STORE = 1,
    BIDE_STEP_RELEASE = 2,
    BIDE_STEP_END = 3,
};

static const BattleEventHandlerEntry sHandlersBide[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerBide },
    { BATTLE_EVENT_SET_MOVE_MESSAGE, HandlerBideTextSet },
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerBideCheckFail },
    { BATTLE_EVENT_DECIDE_MOVE_TARGET, HandlerBideTarget },
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerBideCalculationDamage },
    { BATTLE_EVENT_MOVE_EXECUTE_FAIL, HandlerBideFail },
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerBideDamageRecieved },
};

static const BattleEventHandlerEntry *EventAddBide(u32 *priority) {
    *priority = NELEMS(sHandlersBide);
    return sHandlersBide;
}

static void HandlerBide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        switch (work[0]) {
        case BIDE_STEP_START:
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            param->condition = CONDITION_MOVE_LOCK;
            param->value = MakeConditionParamPermanent(BattleEventItem_GetSubID(item));
            param->targetIndex = monId;
            BattleHandler_PopWork(flow, param);
            BattleEventVar_RewriteValue(0x3e, 2);
            work[6] = 1;
            work[0] = BIDE_STEP_STORE;
            work[1] = 0;
            break;
        case BIDE_STEP_STORE:
            BattleEventVar_RewriteValue(0x3e, 2);
            work[0] = BIDE_STEP_RELEASE;
            break;
        case BIDE_STEP_RELEASE:
        default:
            SetMoveEffectIndex(flow, 1);
            BideEnd(flow, monId, work);
            break;
        }
    }
}

static void HandlerBideTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerString *string;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        string = (BattleHandlerString *)BattleEventVar_GetValue(BATTLE_EVAR_STRING);
        switch (work[0]) {
        case BIDE_STEP_STORE:
            BattleHandler_StringSetup(string, 2, 0x2e9);
            BattleHandler_AddArg(string, monId);
            BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
            break;
        case BIDE_STEP_RELEASE:
            BattleHandler_StringSetup(string, 2, 0x2ec);
            BattleHandler_AddArg(string, monId);
            BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
            break;
        }
    }
}

static void HandlerBideCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && work[0] >= BIDE_STEP_RELEASE) {
        if (work[1] == 0) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
        } else if (work[2] == BATTLE_MONID_NONE) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
        }
        work[0] = BIDE_STEP_END;
    }
}

static void HandlerBideTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && work[0] >= 2) {
        work[2] = GetBideTargetID(item, flow, monId, work);
        BattleEventVar_RewriteValue(BATTLE_EVAR_DEFENDER, work[2]);
    }
}

static void HandlerBideDamageRecieved(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 && work[6] != 0) {
        work[1] += BattleEventVar_GetValue(BATTLE_EVAR_DAMAGE);
    }
}

static void HandlerBideCalculationDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    s32 damage;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && work[0] >= BIDE_STEP_RELEASE) {
        GetBattleMon(flow, monId);
        damage = work[1];
        if (damage != 0) {
            damage *= 2;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_FIXED_DAMAGE, damage);
        work[0] = BIDE_STEP_END;
    }
}

static void HandlerBideFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BideEnd(flow, monId, work);
    }
}

static u8 GetBideTargetID(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u32 i;
    BattleMonDamageRecord record;
    u8 mons[6];
    u8 targetId;
    u8 count;

    mon = GetBattleMon(flow, monId);
    for (i = 0; i < 3; i++) {
        if (BattleMon_GetDamageRecordCount(mon, i) != 0) {
            GetDamageReceived(mon, i, 0, &record);
            targetId = record.attackerId;
            if (BattleServerFlow_GetMonBattlePosition(flow, targetId) == BATTLE_POSITION_NONE) {
                count = HandlerGetAlivePartyCount(flow, BattleServerFlow_MonIDToPosition(flow, monId) | 0x100, mons);
                if (count != 0) {
                    targetId = mons[(u8)BattleRandom(count)];
                } else {
                    targetId = BATTLE_MONID_NONE;
                }
            }
            return targetId;
        }
    }
    return BATTLE_MONID_NONE;
}

static void BideEnd(BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerCureConditionParam *param;

    if (work[6] != 0) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
        param->condition = CONDITION_MOVE_LOCK;
        param->count = 1;
        param->monIds[0] = monId;
        param->useString = 1;
        BattleHandler_PopWork(flow, param);
        work[6] = 0;
    }
}

static const BattleEventHandlerEntry sHandlersRecycle[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerRecycle },
};

static const BattleEventHandlerEntry *EventAddRecycle(u32 *priority) {
    *priority = NELEMS(sHandlersRecycle);
    return sHandlersRecycle;
}

static void HandlerRecycle(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u16 consumedItem;
    BattleHandlerSetItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        if (GetBattleMonHeldItem(mon) == 0) {
            consumedItem = GetConsumedItem(mon);
            if (consumedItem != 0) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_ITEM, monId);
                param->item = consumedItem;
                param->targetIndex = monId;
                param->clearConsumed = 1;
                BattleHandler_StringSetup(&param->string, 2, 0x2dd);
                BattleHandler_AddArg(&param->string, monId);
                BattleHandler_AddArg(&param->string, consumedItem);
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersPsychoShift[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerPsychoShift },
};

static const BattleEventHandlerEntry *EventAddPsychoShift(u32 *priority) {
    *priority = NELEMS(sHandlersPsychoShift);
    return sHandlersPsychoShift;
}

static void HandlerPsychoShift(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u32 status;
    u8 targetId;
    BattleConditionCont cont;
    BattleCondition value;
    BattleHandlerAddConditionParam *addParam;
    BattleHandlerCureConditionParam *cureParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        status = GetBattleMonStatus(mon);
        if (status != 0) {
            targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
            if (GetBattleMonStatus(GetBattleMon(flow, targetId)) == 0) {
                cont = GetConditionContinuationParam(mon, status);
                addParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
                addParam->condition = status;
                if (status == CONDITION_POISON && Condition_IsBadlyPoisoned(cont)) {
                    value = MakeConditionBadlyPoisoned();
                } else {
                    value = BattleCalculation_MakeStatusCondition(status);
                }
                addParam->value = value;
                addParam->targetIndex = targetId;
                addParam->showFail = 1;
                BattleHandler_PopWork(flow, addParam);

                cureParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
                cureParam->condition = status;
                cureParam->count = 1;
                cureParam->monIds[0] = monId;
                cureParam->checkPreviousResult = 1;
                BattleHandler_PopWork(flow, cureParam);
                BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 0);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersPainSplit[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerPainSplit },
};

static const BattleEventHandlerEntry *EventAddPainSplit(u32 *priority) {
    *priority = NELEMS(sHandlersPainSplit);
    return sHandlersPainSplit;
}

static void HandlerPainSplit(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *user;
    BattleMon *target;
    u32 userHp;
    u32 targetHp;
    u32 average;
    BattleHandlerChangeHPParam *hpParam;
    BattleHandlerMessageParam *messageParam;
    BattleHandlerCheckHeldItemParam *itemParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        user = GetBattleMon(flow, monId);
        target = GetBattleMon(flow, targetId);
        userHp = GetBattleMonStat(user, BATTLEMON_HP);
        targetHp = GetBattleMonStat(target, BATTLEMON_HP);
        average = (userHp + targetHp) / 2;

        hpParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_HP, monId);
        hpParam->count = 2;
        hpParam->monIds[0] = monId;
        hpParam->hpChanges[0] = average - userHp;
        hpParam->monIds[1] = targetId;
        hpParam->hpChanges[1] = average - targetHp;
        hpParam->skipReaction = 1;
        BattleHandler_PopWork(flow, hpParam);

        messageParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&messageParam->string, 1, 0x71);
        BattleHandler_PopWork(flow, messageParam);

        itemParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHECK_HELD_ITEM, monId);
        itemParam->monIndex = monId;
        itemParam->reaction = 1;
        BattleHandler_PopWork(flow, itemParam);

        itemParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHECK_HELD_ITEM, monId);
        itemParam->monIndex = targetId;
        itemParam->reaction = 1;
        BattleHandler_PopWork(flow, itemParam);
    }
}

static const BattleEventHandlerEntry sHandlersBellyDrum[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerBellyDrum },
};

static const BattleEventHandlerEntry *EventBellyDrum(u32 *priority) {
    *priority = NELEMS(sHandlersBellyDrum);
    return sHandlersBellyDrum;
}

static void HandlerBellyDrum(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u32 hpCost;
    s32 stages;
    BattleHandlerChangeHPParam *hpParam;
    BattleHandlerStatChangeParam *statParam;
    BattleHandlerMessageParam *messageParam;
    BattleHandlerCheckHeldItemParam *itemParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        hpCost = DivideMaxHPZeroCheck(mon, 2);
        stages = BattleMon_GetStatRaiseRoom(mon, 1);
        if (GetBattleMonStat(mon, BATTLEMON_HP) > hpCost && stages != 0) {
            hpParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_HP, monId);
            hpParam->count = 1;
            hpParam->skipReaction = 1;
            hpParam->monIds[0] = monId;
            hpParam->hpChanges[0] = -hpCost;
            BattleHandler_PopWork(flow, hpParam);

            statParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
            statParam->stat = 1;
            statParam->change = stages;
            statParam->count = 1;
            statParam->monIds[0] = monId;
            statParam->flag = 1;
            statParam->showFail = 1;
            BattleHandler_PopWork(flow, statParam);

            messageParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&messageParam->string, 2, 0x265);
            BattleHandler_AddArg(&messageParam->string, monId);
            BattleHandler_PopWork(flow, messageParam);

            itemParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHECK_HELD_ITEM, monId);
            itemParam->monIndex = monId;
            itemParam->reaction = 1;
            BattleHandler_PopWork(flow, itemParam);
        }
    }
}

static const BattleEventHandlerEntry sHandlersFeint[] = {
    { BATTLE_EVENT_CHECK_PROTECT_BREAK, HandlerFeintBreakProtect },
    { BATTLE_EVENT_DAMAGE_DETERMINE, HandlerFeintTextSet },
    { 0x23, HandlerFeintResetProtectCounter },
};

static const BattleEventHandlerEntry *EventAddFeint(u32 *priority) {
    *priority = NELEMS(sHandlersFeint);
    return sHandlersFeint;
}

static void HandlerFeintBreakProtect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static void HandlerFeintTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerFlagParam *flagParam;
    BattleHandlerMessageParam *messageParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        if (GetTurnFlag(GetBattleMon(flow, targetId), 7) || work[0] != 0) {
            flagParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_RESET_TURN_FLAG, monId);
            flagParam->monIndex = targetId;
            flagParam->flag = 7;
            BattleHandler_PopWork(flow, flagParam);

            messageParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&messageParam->string, 2, 0x20e);
            BattleHandler_AddArg(&messageParam->string, targetId);
            BattleHandler_PopWork(flow, messageParam);
        }
    }
}

static void HandlerFeintResetProtectCounter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 side;
    BattleHandlerRemoveSideEffectParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        side = GetOpposingSide(GetSideFromMonID(monId));
        if (BattleServerFlow_IsSideEffectSet(flow, side, 9) || BattleServerFlow_IsSideEffectSet(flow, side, 10)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_REMOVE_SIDE_EFFECT, monId);
            param->side = side;
            BattleHandler_InitFlags(param->effects, 3);
            BattleHandler_SetFlag(param->effects, 9);
            BattleHandler_SetFlag(param->effects, 10);
            BattleHandler_PopWork(flow, param);
            work[0] = 1;
        }
    }
}

// The stats Acupressure picks one of to raise
static const BattleEventHandlerEntry sHandlersAcupressure[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerAcupressure },
};

static const BattleEventHandlerEntry *EventAddAcupressure(u32 *priority) {
    *priority = NELEMS(sHandlersAcupressure);
    return sHandlersAcupressure;
}

static void HandlerAcupressure(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    static const u32 sAcupressureStats[] = { 1, 2, 5, 3, 4, 6, 7 };
    u8 targetId;
    BattleMon *target;
    u8 count;
    u8 i;
    u8 rand;
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        for (i = 0, count = 0; i < NELEMS(sAcupressureStats); i++) {
            if (IsStatChangeValid(target, sAcupressureStats[i], 2)) {
                count++;
            }
        }
        if (count != 0) {
            rand = BattleRandom(count);
            for (i = 0; i < NELEMS(sAcupressureStats); i++) {
                if (IsStatChangeValid(target, sAcupressureStats[i], 2)) {
                    if (rand == 0) {
                        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
                        param->monIds[0] = targetId;
                        param->count = 1;
                        param->stat = sAcupressureStats[i];
                        param->change = 2;
                        param->showFail = 0;
                        BattleHandler_PopWork(flow, param);
                        return;
                    }
                    rand--;
                }
            }
        }
    }
}

// Other parts of this file

// This part

static const BattleEventHandlerEntry sHandlersRest[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerRestCheckFail },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerRest },
};

static const BattleEventHandlerEntry *EventAddRest(u32 *priority) {
    *priority = 2;
    return sHandlersRest;
}

static void HandlerRestCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u16 ability;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleEventVar_GetValue(BATTLE_EVAR_FAIL_CAUSE) == 0) {
        mon = GetBattleMon(flow, monId);
        if (CheckCondition(mon, CONDITION_SLEEP)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
            return;
        }
        if (CheckCondition(mon, CONDITION_HEAL_BLOCK)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0xd);
            return;
        }
        if (IsMonFullHP(mon)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0xe);
            return;
        }
        ability = GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY);
        if (ability == ABILITY_INSOMNIA || ability == ABILITY_VITAL_SPIRIT) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0xf);
        }
    }
}

static void HandlerRest(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerAddConditionParam *condition;
    BattleHandlerRecoverHPParam *recover;
    BattleHandlerCheckHeldItemParam *check;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        if (!IsMonFullHP(mon)) {
            condition = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            condition->targetIndex = monId;
            condition->condition = 2;
            condition->value = BattleCalculation_MakeTurnCondition(3);
            condition->showFail = 1;
            condition->overwrite = 1;
            condition->skipItemReaction = 1;
            BattleHandler_StringSetup(&condition->string, 2, 0x27e);
            BattleHandler_AddArg(&condition->string, monId);
            BattleHandler_PopWork(flow, condition);

            recover = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
            recover->targetIndex = monId;
            recover->amount = GetBattleMonStat(mon, BATTLEMON_MAX_HP) - GetBattleMonStat(mon, BATTLEMON_HP);
            recover->checkPreviousResult = 1;
            BattleHandler_PopWork(flow, recover);

            check = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHECK_HELD_ITEM, monId);
            check->monIndex = monId;
            check->reaction = 3;
            check->header.checkPreviousResult = 1;
            BattleHandler_PopWork(flow, check);

            BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 0);
        }
    }
}

static const BattleEventHandlerEntry sHandlersAttract[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerAttractCheckFail },
};

static const BattleEventHandlerEntry *EventAddAttract(u32 *priority) {
    *priority = 1;
    return sHandlersAttract;
}

static void HandlerAttractCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *attacker;
    BattleMon *defender;
    u8 attackerSex;
    u8 defenderSex;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        attacker = GetBattleMon(flow, monId);
        defender = GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER));
        attackerSex = GetBattleMonStat(attacker, BATTLEMON_GENDER);
        defenderSex = GetBattleMonStat(defender, BATTLEMON_GENDER);
        if (attackerSex == GENDER_UNKNOWN || defenderSex == GENDER_UNKNOWN || attackerSex == defenderSex) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
        }
    }
}

static const BattleEventHandlerEntry sHandlersConversion2[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerConversion2 },
};

static const BattleEventHandlerEntry *EventAddConversion2(u32 *priority) {
    *priority = 1;
    return sHandlersConversion2;
}

static void HandlerConversion2(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 type;
    u8 *types;
    u32 count;
    BattleMon *mon;
    u32 i;
    int length;
    BattleHandlerChangeTypeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        type = BattleMon_GetPreviousMoveType(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1)));
        if (type != TYPE_NULL) {
            types = BattleServerFlow_GetHandlerWork(flow, 0x11);
            count = GetTypeWeaknesses(type, types);
            if (count != 0) {
                mon = GetBattleMon(flow, monId);
                i = 0;
                while (i < count) {
                    if (DoesMonHaveType(mon, types[i])) {
                        length = count - 1 - i;
                        if (length > 0) {
                            MI_CpuCopy8(&types[i + 1], &types[i], length);
                        }
                        count--;
                    } else {
                        i++;
                    }
                }
                if (count != 0) {
                    type = types[BattleRandom(count)];
                    param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_TYPE, monId);
                    param->type = PokemonTypePair_MakeMonotype(type);
                    param->monIndex = monId;
                    BattleHandler_PopWork(flow, param);
                }
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersEncore[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerEncore },
};

static const BattleEventHandlerEntry *EventAddEncore(u32 *priority) {
    *priority = 1;
    return sHandlersEncore;
}

static void HandlerEncore(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 turns = 3;
    u8 targetId;
    BattleMon *target;
    u16 move;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        move = GetPreviousMoveUsed(target);
        if (!CheckCondition(target, CONDITION_ENCORE) && !IsEncoreExcludedMove(move) &&
            BattleMon_GetPPOfMove(target, move)) {
            if (GetTurnFlag(target, 1)) {
                turns++;
            }
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            param->condition = CONDITION_ENCORE;
            param->value = AddTurnCondition(turns, move);
            param->targetIndex = targetId;
            param->showFail = 0;
            BattleHandler_StringSetup(&param->string, 2, 0x22f);
            BattleHandler_AddArg(&param->string, targetId);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersTaunt[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerTaunt },
};

static const BattleEventHandlerEntry *EventAddTaunt(u32 *priority) {
    *priority = 1;
    return sHandlersTaunt;
}

static void HandlerTaunt(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 turns = 3;
    u8 targetId;
    BattleMon *target;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        if (!CheckCondition(target, CONDITION_TAUNT)) {
            if (GetTurnFlag(target, 1)) {
                turns++;
            }
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            param->condition = CONDITION_TAUNT;
            param->value = BattleCalculation_MakeTurnCondition(turns);
            param->targetIndex = targetId;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersTorment[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerTorment },
    { 0x5, HandlerBypassSubstitute },
};

static const BattleEventHandlerEntry *EventAddTorment(u32 *priority) {
    *priority = 2;
    return sHandlersTorment;
}

static void HandlerTorment(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        if (!CheckCondition(GetBattleMon(flow, targetId), 0xc)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            param->condition = CONDITION_TORMENT;
            param->value = MakeConditionPermanent();
            param->targetIndex = targetId;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersDisable[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerDisable },
};

static const BattleEventHandlerEntry *EventAddDisable(u32 *priority) {
    *priority = 1;
    return sHandlersDisable;
}

static void HandlerDisable(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    u16 move;
    u8 turns;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        if (!CheckCondition(target, CONDITION_DISABLE)) {
            move = GetPreviousMoveUsed(target);
            if (move != MOVE_NONE && move != MOVE_STRUGGLE && MoveIsUsable(target, move)) {
                turns = 4;
                if (GetTurnFlag(target, 1)) {
                    turns++;
                }
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
                param->condition = CONDITION_DISABLE;
                param->value = AddTurnCondition(turns, move);
                param->targetIndex = targetId;
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersImprison[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerImprison },
};

static const BattleEventHandlerEntry *EventAddImprison(u32 *priority) {
    *priority = 1;
    return sHandlersImprison;
}

static void HandlerImprison(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddFieldEffectParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_FIELD_EFFECT, monId);
        param->effect = 3;
        param->value = MakeConditionDependPokemon(monId);
        param->duration = 1;
        param->string.enabled = 2;
        param->string.message = 0x24a;
        param->string.count = 1;
        param->string.args[0] = monId;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersAromatherapy[] = {
    { BATTLE_EVENT_SKIP_ACCURACY_CHECK, HandlerHelpingHandSkip },
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerHelpingHandCheckInvuln },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerAromatherapy },
};

static const BattleEventHandlerEntry *EventAddAromatherapy(u32 *priority) {
    *priority = 3;
    return sHandlersAromatherapy;
}

static void HandlerAromatherapy(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCureAllyMonStatus(item, flow, monId, work, 0x70);
}

static const BattleEventHandlerEntry sHandlersHealBell[] = {
    { BATTLE_EVENT_SKIP_ACCURACY_CHECK, HandlerHelpingHandSkip },
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerHelpingHandCheckInvuln },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerHealBell },
};

static const BattleEventHandlerEntry *EventAddHealBell(u32 *priority) {
    *priority = 3;
    return sHandlersHealBell;
}

static void HandlerHealBell(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonCureAllyMonStatus(item, flow, monId, work, 0x6f);
}

static void CommonCureAllyMonStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u16 message) {
    BattleParty *party;
    BattleParty *allyParty;
    u8 *monIds;
    BattleHandlerMessageParam *msg;
    u8 count;
    BattleHandlerCureConditionParam *param;
    u8 i;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        party = BattleServerFlow_GetMonParty(flow, monId);
        allyParty = BattleServerFlow_GetAllyParty(flow, monId);
        monIds = BattleServerFlow_GetHandlerWork(flow, 0xc);
        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 1, message);
        BattleHandler_PopWork(flow, msg);
        count = CheckMonStatus(party, 0, 0xc, monIds);
        if (allyParty != NULL) {
            count += CheckMonStatus(allyParty, count, 0xc, monIds);
        }
        if (count != 0) {
            if (count > 0xc) {
                count = 0xc;
            }
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
            param->count = count;
            for (i = 0; i < count; i++) {
                param->monIds[i] = monIds[i];
            }
            param->condition = CONDITION_ANY_STATUS;
            BattleHandler_PopWork(flow, param);
        }
    }
}

// Adds the IDs of the party's mons with a status condition to monIds from pos up to max, and returns how many it added
static u8 CheckMonStatus(BattleParty *party, u8 pos, u8 max, u8 *monIds) {
    u8 numberMons;
    u8 count;
    u8 i;
    BattleMon *mon;

    numberMons = GetNumberMonsInParty(party);
    count = 0;
    for (i = 0; i < numberMons; i++) {
        if (pos >= max) {
            break;
        }
        mon = GetBattleMonFromParty(party, i);
        if (GetBattleMonStatus(mon) != 0) {
            monIds[pos] = GetMonID(mon);
            pos++;
            count++;
        }
    }
    return count;
}

static const BattleEventHandlerEntry sHandlersMemento[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerMemento },
};

static const BattleEventHandlerEntry *EventAddMemento(u32 *priority) {
    *priority = 1;
    return sHandlersMemento;
}

static void HandlerMemento(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    u32 value;
    BattleHandlerStatChangeParam *param;
    BattleHandlerFaintParam *faint;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        value = BattleServerFlow_GetNextSerial(flow);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->count = 1;
        param->monIds[0] = targetId;
        param->stat = 1;
        param->change = -2;
        param->value = value;
        param->showFail = 1;
        BattleHandler_PopWork(flow, param);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->count = 1;
        param->monIds[0] = targetId;
        param->stat = 3;
        param->change = -2;
        param->value = value;
        param->showFail = 1;
        BattleHandler_PopWork(flow, param);

        faint = BattleHandler_PushWork(flow, BATTLE_HANDLER_FAINT, monId);
        faint->monIndex = monId;
        BattleHandler_PopWork(flow, faint);
    }
}

static const BattleEventHandlerEntry sHandlersSpite[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerSpite },
};

static const BattleEventHandlerEntry *EventAddSpite(u32 *priority) {
    *priority = 1;
    return sHandlersSpite;
}

static void HandlerSpite(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    u16 move;
    u8 slot;
    u8 pp;
    BattleHandlerPPParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        move = GetPreviousMoveUsed(target);
        slot = BattleMon_FindMoveSlot(target, move);
        if (slot != MOVE_SLOT_NONE) {
            pp = GetMovePP(target, slot);
            if (pp > 4) {
                pp = 4;
            }
            if (pp != 0) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DECREMENT_PP, monId);
                param->monIndex = targetId;
                param->amount = pp;
                param->moveIndex = slot;
                BattleHandler_StringSetup(&param->string, 2, 0x281);
                BattleHandler_AddArg(&param->string, targetId);
                BattleHandler_AddArg(&param->string, move);
                BattleHandler_AddArg(&param->string, pp);
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersPsychUp[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerPsychUp },
};

static const BattleEventHandlerEntry *EventAddPsychUp(u32 *priority) {
    *priority = 1;
    return sHandlersPsychUp;
}

static void HandlerPsychUp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BattleHandlerSetStatStageParam *param;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STAT_STAGE, monId);
        param->monIndex = monId;
        param->attack = GetBattleMonStat(target, BATTLEMON_ATTACK_STAGE);
        param->defense = GetBattleMonStat(target, BATTLEMON_DEFENSE_STAGE);
        param->specialAttack = GetBattleMonStat(target, BATTLEMON_SP_ATTACK_STAGE);
        param->specialDefense = GetBattleMonStat(target, BATTLEMON_SP_DEFENSE_STAGE);
        param->speed = GetBattleMonStat(target, BATTLEMON_SPEED_STAGE);
        param->accuracy = GetBattleMonStat(target, BATTLEMON_ACCURACY_STAGE);
        param->evasion = GetBattleMonStat(target, BATTLEMON_EVASION_STAGE);
        BattleHandler_PopWork(flow, param);

        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x417);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_AddArg(&msg->string, targetId);
        BattleHandler_PopWork(flow, msg);
    }
}

static const BattleEventHandlerEntry sHandlersHeartSwap[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerHeartSwap },
};

static const BattleEventHandlerEntry *EventAddHeartSwap(u32 *priority) {
    *priority = 1;
    return sHandlersHeartSwap;
}

static void HandlerHeartSwap(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BattleMon *mon;
    u32 *stages;
    int i;
    BattleHandlerSetStatStageParam *param;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        mon = GetBattleMon(flow, monId);
        stages = (u32 *)BattleServerFlow_GetHandlerWork(flow, 0x1c);
        for (i = 1; i <= 7; i++) {
            stages[i - 1] = GetBattleMonStat(mon, i);
        }

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STAT_STAGE, monId);
        param->monIndex = monId;
        param->attack = GetBattleMonStat(target, BATTLEMON_ATTACK_STAGE);
        param->defense = GetBattleMonStat(target, BATTLEMON_DEFENSE_STAGE);
        param->specialAttack = GetBattleMonStat(target, BATTLEMON_SP_ATTACK_STAGE);
        param->specialDefense = GetBattleMonStat(target, BATTLEMON_SP_DEFENSE_STAGE);
        param->speed = GetBattleMonStat(target, BATTLEMON_SPEED_STAGE);
        param->accuracy = GetBattleMonStat(target, BATTLEMON_ACCURACY_STAGE);
        param->evasion = GetBattleMonStat(target, BATTLEMON_EVASION_STAGE);
        BattleHandler_PopWork(flow, param);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STAT_STAGE, monId);
        param->monIndex = targetId;
        param->attack = stages[0];
        param->defense = stages[1];
        param->specialAttack = stages[2];
        param->specialDefense = stages[3];
        param->speed = stages[4];
        param->accuracy = stages[5];
        param->evasion = stages[6];
        BattleHandler_PopWork(flow, param);

        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x2a1);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static const BattleEventHandlerEntry sHandlersPowerSwap[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerPowerSwap },
};

static const BattleEventHandlerEntry *EventAddPowerSwap(u32 *priority) {
    *priority = 1;
    return sHandlersPowerSwap;
}

static void HandlerPowerSwap(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BattleMon *mon;
    u32 attack;
    u32 specialAttack;
    BattleHandlerSetStatStageParam *param;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        mon = GetBattleMon(flow, monId);
        attack = GetBattleMonStat(mon, BATTLEMON_ATTACK_STAGE);
        specialAttack = GetBattleMonStat(mon, BATTLEMON_SP_ATTACK_STAGE);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STAT_STAGE, monId);
        param->monIndex = monId;
        param->attack = GetBattleMonStat(target, BATTLEMON_ATTACK_STAGE);
        param->specialAttack = GetBattleMonStat(target, BATTLEMON_SP_ATTACK_STAGE);
        param->defense = GetBattleMonStat(mon, BATTLEMON_DEFENSE_STAGE);
        param->specialDefense = GetBattleMonStat(mon, BATTLEMON_SP_DEFENSE_STAGE);
        param->speed = GetBattleMonStat(mon, BATTLEMON_SPEED_STAGE);
        param->accuracy = GetBattleMonStat(mon, BATTLEMON_ACCURACY_STAGE);
        param->evasion = GetBattleMonStat(mon, BATTLEMON_EVASION_STAGE);
        BattleHandler_PopWork(flow, param);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STAT_STAGE, monId);
        param->monIndex = targetId;
        param->attack = attack;
        param->specialAttack = specialAttack;
        param->defense = GetBattleMonStat(target, BATTLEMON_DEFENSE_STAGE);
        param->specialDefense = GetBattleMonStat(target, BATTLEMON_SP_DEFENSE_STAGE);
        param->speed = GetBattleMonStat(target, BATTLEMON_SPEED_STAGE);
        param->accuracy = GetBattleMonStat(target, BATTLEMON_ACCURACY_STAGE);
        param->evasion = GetBattleMonStat(target, BATTLEMON_EVASION_STAGE);
        BattleHandler_PopWork(flow, param);

        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x2a4);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static const BattleEventHandlerEntry sHandlersGuardSwap[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerGuardSwap },
};

static const BattleEventHandlerEntry *EventAddGuardSwap(u32 *priority) {
    *priority = 1;
    return sHandlersGuardSwap;
}

static void HandlerGuardSwap(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BattleMon *mon;
    u32 defense;
    u32 specialDefense;
    BattleHandlerSetStatStageParam *param;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        mon = GetBattleMon(flow, monId);
        defense = GetBattleMonStat(mon, BATTLEMON_DEFENSE_STAGE);
        specialDefense = GetBattleMonStat(mon, BATTLEMON_SP_DEFENSE_STAGE);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STAT_STAGE, monId);
        param->monIndex = monId;
        param->attack = GetBattleMonStat(mon, BATTLEMON_ATTACK_STAGE);
        param->specialAttack = GetBattleMonStat(mon, BATTLEMON_SP_ATTACK_STAGE);
        param->defense = GetBattleMonStat(target, BATTLEMON_DEFENSE_STAGE);
        param->specialDefense = GetBattleMonStat(target, BATTLEMON_SP_DEFENSE_STAGE);
        param->speed = GetBattleMonStat(mon, BATTLEMON_SPEED_STAGE);
        param->accuracy = GetBattleMonStat(mon, BATTLEMON_ACCURACY_STAGE);
        param->evasion = GetBattleMonStat(mon, BATTLEMON_EVASION_STAGE);
        BattleHandler_PopWork(flow, param);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STAT_STAGE, monId);
        param->monIndex = targetId;
        param->attack = GetBattleMonStat(target, BATTLEMON_ATTACK_STAGE);
        param->specialAttack = GetBattleMonStat(target, BATTLEMON_SP_ATTACK_STAGE);
        param->defense = defense;
        param->specialDefense = specialDefense;
        param->speed = GetBattleMonStat(target, BATTLEMON_SPEED_STAGE);
        param->accuracy = GetBattleMonStat(target, BATTLEMON_ACCURACY_STAGE);
        param->evasion = GetBattleMonStat(target, BATTLEMON_EVASION_STAGE);
        BattleHandler_PopWork(flow, param);

        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x2a7);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static const BattleEventHandlerEntry sHandlersPowerTrick[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerPowerTrick },
};

static const BattleEventHandlerEntry *EventAddPowerTrick(u32 *priority) {
    *priority = 1;
    return sHandlersPowerTrick;
}

static void HandlerPowerTrick(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerSetStatusParam *param;
    BattleHandlerFlagParam *flag;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STATUS, monId);
        param->monIndex = monId;
        param->attack = RawBattleMonStat(mon, BATTLEMON_DEFENSE);
        param->defense = RawBattleMonStat(mon, BATTLEMON_ATTACK);
        param->setAttack = 1;
        param->setDefense = 1;
        BattleHandler_StringSetup(&param->string, 2, 0x305);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);

        flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        flag->monIndex = monId;
        flag->flag = 0xa;
        BattleHandler_PopWork(flow, flag);
    }
}

static const BattleEventHandlerEntry sHandlersPowerSplit[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerPowerSplit },
};

static const BattleEventHandlerEntry *EventAddPowerSplit(u32 *priority) {
    *priority = 1;
    return sHandlersPowerSplit;
}

static void HandlerPowerSplit(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *mon;
    BattleMon *target;
    int attack;
    int specialAttack;
    BattleHandlerSetStatusParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        mon = GetBattleMon(flow, monId);
        target = GetBattleMon(flow, targetId);
        attack = (RawBattleMonStat(mon, BATTLEMON_ATTACK) + RawBattleMonStat(target, BATTLEMON_ATTACK)) / 2;
        specialAttack =
            (RawBattleMonStat(mon, BATTLEMON_SP_ATTACK) + RawBattleMonStat(target, BATTLEMON_SP_ATTACK)) / 2;

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STATUS, monId);
        param->monIndex = targetId;
        param->attack = attack;
        param->specialAttack = specialAttack;
        param->setAttack = 1;
        param->setSpecialAttack = 1;
        BattleHandler_PopWork(flow, param);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STATUS, monId);
        param->monIndex = monId;
        param->attack = attack;
        param->specialAttack = specialAttack;
        param->setAttack = 1;
        param->setSpecialAttack = 1;
        BattleHandler_StringSetup(&param->string, 2, 0x448);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersGuardSplit[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerGuardSplit },
};

static const BattleEventHandlerEntry *EventAddGuardSplit(u32 *priority) {
    *priority = 1;
    return sHandlersGuardSplit;
}

static void HandlerGuardSplit(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *mon;
    BattleMon *target;
    int defense;
    int specialDefense;
    BattleHandlerSetStatusParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        mon = GetBattleMon(flow, monId);
        target = GetBattleMon(flow, targetId);
        defense = (RawBattleMonStat(mon, BATTLEMON_DEFENSE) + RawBattleMonStat(target, BATTLEMON_DEFENSE)) / 2;
        specialDefense =
            (RawBattleMonStat(mon, BATTLEMON_SP_DEFENSE) + RawBattleMonStat(target, BATTLEMON_SP_DEFENSE)) / 2;

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STATUS, monId);
        param->monIndex = targetId;
        param->defense = defense;
        param->specialDefense = specialDefense;
        param->setDefense = 1;
        param->setSpecialDefense = 1;
        BattleHandler_PopWork(flow, param);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_STATUS, monId);
        param->monIndex = monId;
        param->defense = defense;
        param->specialDefense = specialDefense;
        param->setDefense = 1;
        param->setSpecialDefense = 1;
        BattleHandler_StringSetup(&param->string, 2, 0x44b);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersLockOn[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerLockOn },
};

static const BattleEventHandlerEntry *EventAddLockOn(u32 *priority) {
    *priority = 1;
    return sHandlersLockOn;
}

static void HandlerLockOn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
        param->targetIndex = monId;
        param->condition = CONDITION_LOCK_ON;
        param->value = MakeConditionDependPokemonTurns(targetId, 2);
        BattleHandler_StringSetup(&param->string, 2, 0x28b);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, targetId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersReflect[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerReflect },
};

static const BattleEventHandlerEntry *EventAddReflect(u32 *priority) {
    *priority = 1;
    return sHandlersReflect;
}

static void HandlerReflect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont = SetConditionTurns(5);

    CommonCreateSideEffect(item, flow, monId, work, GetSideFromMonID(monId), 0, cont, 0x7c);
}

static const BattleEventHandlerEntry sHandlersLightScreen[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerLightScreen },
};

static const BattleEventHandlerEntry *EventAddLightScreen(u32 *priority) {
    *priority = 1;
    return sHandlersLightScreen;
}

static void HandlerLightScreen(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont = SetConditionTurns(5);

    CommonCreateSideEffect(item, flow, monId, work, GetSideFromMonID(monId), 1, cont, 0x80);
}

static const BattleEventHandlerEntry sHandlersSafeguard[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerSafeguard },
};

static const BattleEventHandlerEntry *EventAddSafeguard(u32 *priority) {
    *priority = 1;
    return sHandlersSafeguard;
}

static void HandlerSafeguard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 side = GetSideFromMonID(monId);
    BattleCondition cont = SetConditionTurns(5);

    CommonCreateSideEffect(item, flow, monId, work, side, 2, cont, 0x84);
}

static const BattleEventHandlerEntry sHandlersMist[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerMist },
};

static const BattleEventHandlerEntry *EventAddMist(u32 *priority) {
    *priority = 1;
    return sHandlersMist;
}

static void HandlerMist(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont = SetConditionTurns(5);

    CommonCreateSideEffect(item, flow, monId, work, GetSideFromMonID(monId), 3, cont, 0x88);
}

static const BattleEventHandlerEntry sHandlersTailwind[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerTailwind },
};

static const BattleEventHandlerEntry *EventAddTailwind(u32 *priority) {
    *priority = 1;
    return sHandlersTailwind;
}

static void HandlerTailwind(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont = SetConditionTurns(4);

    CommonCreateSideEffect(item, flow, monId, work, GetSideFromMonID(monId), 4, cont, 0x8c);
}

static const BattleEventHandlerEntry sHandlersLuckyChant[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerLuckyChant },
};

static const BattleEventHandlerEntry *EventAddLuckyChant(u32 *priority) {
    *priority = 1;
    return sHandlersLuckyChant;
}

static void HandlerLuckyChant(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont = SetConditionTurns(5);

    CommonCreateSideEffect(item, flow, monId, work, GetSideFromMonID(monId), 5, cont, 0x90);
}

static const BattleEventHandlerEntry sHandlersSpikes[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerSpikes },
};

static const BattleEventHandlerEntry *EventAddSpikes(u32 *priority) {
    *priority = 1;
    return sHandlersSpikes;
}

static void HandlerSpikes(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont = MakeConditionPermanent();

    CommonCreateSideEffect(item, flow, monId, work, GetSideFromOpposingMonID(monId), 6, cont, 0x94);
}

static const BattleEventHandlerEntry sHandlersToxicSpikes[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerToxicSpikes },
};

static const BattleEventHandlerEntry *EventAddToxicSpikes(u32 *priority) {
    *priority = 1;
    return sHandlersToxicSpikes;
}

static void HandlerToxicSpikes(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont = MakeConditionPermanent();

    CommonCreateSideEffect(item, flow, monId, work, GetSideFromOpposingMonID(monId), 7, cont, 0x98);
}

static const BattleEventHandlerEntry sHandlersStealthRock[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerStealthRock },
};

static const BattleEventHandlerEntry *EventAddStealthRock(u32 *priority) {
    *priority = 1;
    return sHandlersStealthRock;
}

static void HandlerStealthRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont = MakeConditionPermanent();

    CommonCreateSideEffect(item, flow, monId, work, GetSideFromOpposingMonID(monId), 8, cont, 0x9c);
}

static const BattleEventHandlerEntry sHandlersWideGuard[] = {
    { BATTLE_EVENT_MOVE_SEQUENCE_START, HandlerProtectStart },
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerProtectCheckFail },
    { BATTLE_EVENT_MOVE_EXECUTE_FAIL, HandlerProtectResetCounter },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerWideGuard },
};

static const BattleEventHandlerEntry *EventAddWideGuard(u32 *priority) {
    *priority = 4;
    return sHandlersWideGuard;
}

static void HandlerWideGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont = SetConditionTurns(1);

    CommonCreateSideEffect(item, flow, monId, work, GetSideFromMonID(monId), 9, cont, 0xa0);
    IncrementProtectCounter(flow, monId, TRUE);
}

static void CommonCreateSideEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u8 side,
                                   u32 effect, BattleCondition cont, u16 message) {
    BattleHandlerAddSideEffectParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_SIDE_EFFECT, monId);
        param->effect = effect;
        param->side = side;
        param->cont = cont;
        BattleHandler_StringSetup(&param->string, 1, message);
        BattleHandler_AddArg(&param->string, side);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersTransform[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerTransform },
};

static const BattleEventHandlerEntry *EventAddTransform(u32 *priority) {
    *priority = 1;
    return sHandlersTransform;
}

static void HandlerTransform(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerTransformParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_TRANSFORM, monId);
        param->targetIndex = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        BattleHandler_StringSetup(&param->string, 2, 0x284);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, param->targetIndex);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersLunarDance[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerLunarDance },
};

static const BattleEventHandlerEntry *EventAddLunarDance(u32 *priority) {
    *priority = 1;
    return sHandlersLunarDance;
}

static void HandlerLunarDance(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerPositionEffectParam *param;
    BattleHandlerFaintParam *faint;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && BattleServerFlow_HasReserveMon(flow, monId)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_POSITION_EFFECT, monId);
        param->effect = 1;
        param->pos = BattleServerFlow_MonIDToPosition(flow, monId);
        BattleHandler_PopWork(flow, param);

        faint = BattleHandler_PushWork(flow, BATTLE_HANDLER_FAINT, monId);
        faint->monIndex = monId;
        BattleHandler_PopWork(flow, faint);
    }
}

static const BattleEventHandlerEntry sHandlersHealingWish[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerHealingWish },
};

static const BattleEventHandlerEntry *EventAddHealingWish(u32 *priority) {
    *priority = 1;
    return sHandlersHealingWish;
}

static void HandlerHealingWish(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerPositionEffectParam *param;
    BattleHandlerFaintParam *faint;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && BattleServerFlow_HasReserveMon(flow, monId)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_POSITION_EFFECT, monId);
        param->effect = 2;
        param->pos = BattleServerFlow_MonIDToPosition(flow, monId);
        BattleHandler_PopWork(flow, param);

        faint = BattleHandler_PushWork(flow, BATTLE_HANDLER_FAINT, monId);
        faint->monIndex = monId;
        BattleHandler_PopWork(flow, faint);
    }
}

static const BattleEventHandlerEntry sHandlersWish[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerWish },
};

static const BattleEventHandlerEntry *EventAddWish(u32 *priority) {
    *priority = 1;
    return sHandlersWish;
}

static void HandlerWish(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerPositionEffectParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_POSITION_EFFECT, monId);
        param->effect = 0;
        param->pos = BattleServerFlow_MonIDToPosition(flow, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersFutureSight[] = {
    { BATTLE_EVENT_CHECK_DELAY_MOVE, HandlerFutureSight },
    { BATTLE_EVENT_DELAY_MOVE_DECIDE, HandlerFutureSightLand },
};

static const BattleEventHandlerEntry *EventAddFutureSight(u32 *priority) {
    *priority = 2;
    return sHandlersFutureSight;
}

static void HandlerFutureSight(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetPosition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetPosition = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_POSITION);
        CommonDelayAttack(item, flow, monId, targetPosition);
    }
}

static void HandlerFutureSightLand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x432);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static void CommonDelayAttack(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u8 targetPosition) {
    u8 pos;
    BattleHandlerPositionEffectParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1)) {
        if (targetPosition == BATTLE_POSITION_NONE) {
            pos = BattleServerFlow_MonIDToPosition(flow, monId);
            targetPosition = GetOpposingPositionForStyle(BattleServerFlow_GetBattleStyle(flow), pos, 0);
        }
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_POSITION_EFFECT, monId);
        param->effect = 3;
        param->pos = targetPosition;
        param->args[0] = GetTurnCounter(flow) + 2;
        param->args[1] = BattleEventItem_GetSubID(item);
        param->argCount = 2;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersDoomDesire[] = {
    { BATTLE_EVENT_CHECK_DELAY_MOVE, HandlerDoomDesire },
    { BATTLE_EVENT_DELAY_MOVE_DECIDE, HandlerDoomDesireLand },
};

static const BattleEventHandlerEntry *EventAddDoomDesire(u32 *priority) {
    *priority = 2;
    return sHandlersDoomDesire;
}

static void HandlerDoomDesire(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetPosition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetPosition = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_POSITION);
        CommonDelayAttack(item, flow, monId, targetPosition);
    }
}

static void HandlerDoomDesireLand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x435);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static const BattleEventHandlerEntry sHandlersGastroAcid[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerGastroAcid },
};

static const BattleEventHandlerEntry *EventAddGastroAcid(u32 *priority) {
    *priority = 1;
    return sHandlersGastroAcid;
}

static void HandlerGastroAcid(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
        param->targetIndex = targetId;
        param->condition = CONDITION_GASTRO_ACID;
        param->value = MakeConditionPermanent();
        BattleHandler_StringSetup(&param->string, 2, 0x235);
        BattleHandler_AddArg(&param->string, targetId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersRolePlay[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerRolePlay },
};

static const BattleEventHandlerEntry *EventAddRolePlay(u32 *priority) {
    *priority = 1;
    return sHandlersRolePlay;
}

static void HandlerRolePlay(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    u32 ability;
    BattleHandlerAbilityChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        ability = GetBattleMonStat(GetBattleMon(flow, targetId), BATTLEMON_ABILITY);
        if (!IsRolePlayExcludedAbility(ability)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ABILITY_CHANGE, monId);
            param->targetIndex = monId;
            param->ability = ability;
            BattleHandler_StringSetup(&param->string, 2, 0x26b);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_AddArg(&param->string, targetId);
            BattleHandler_AddArg(&param->string, param->ability);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersUturn[] = {
    { 0x86, HandlerUturn },
};

static const BattleEventHandlerEntry *EventAddUturn(u32 *priority) {
    *priority = 1;
    return sHandlersUturn;
}

static void HandlerUturn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 trainerId;
    BattleHandlerSwitchParam *param;
    BattleHandlerEffectAtPositionParam *effect;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && BattleServerFlow_HasReserveMon(flow, monId) &&
        ServerControl_TrySetOnceFlag(flow)) {
        trainerId = GetClientIDFromMonID(monId);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SWITCH, monId);
        param->monIndex = monId;
        BattleHandler_StringSetup(&param->firstString, 2, 0x302);
        BattleHandler_AddArg(&param->firstString, monId);
        BattleHandler_AddArg(&param->firstString, trainerId);
        BattleHandler_PopWork(flow, param);

        effect = BattleHandler_PushWork(flow, BATTLE_HANDLER_EFFECT_AT_POSITION, monId);
        effect->effect = BattleEventItem_GetSubID(item) == MOVE_U_TURN ? 0x283 : 0x284;
        effect->position1 = BattleServerFlow_MonIDToPosition(flow, monId);
        effect->pos2 = 6;
        effect->header.checkPreviousResult = 1;
        BattleHandler_PopWork(flow, effect);
    }
}

static const BattleEventHandlerEntry sHandlersRapidSpin[] = {
    { BATTLE_EVENT_AFTER_DAMAGE, HandlerRapidSpin },
};

static const BattleEventHandlerEntry *EventAddRapidSpin(u32 *priority) {
    *priority = 1;
    return sHandlersRapidSpin;
}

static void HandlerRapidSpin(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerCureConditionParam *cure;
    u8 side;
    u8 spikes;
    u8 toxicSpikes;
    u8 stealthRock;
    BattleHandlerRemoveSideEffectParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        if (CheckCondition(mon, CONDITION_LEECH_SEED)) {
            cure = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
            cure->count = 1;
            cure->monIds[0] = monId;
            cure->condition = 0x12;
            BattleHandler_PopWork(flow, cure);
        }
        if (CheckCondition(mon, CONDITION_BIND)) {
            cure = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
            cure->count = 1;
            cure->monIds[0] = monId;
            cure->condition = 8;
            BattleHandler_PopWork(flow, cure);
        }
        side = GetSideFromMonID(monId);
        spikes = IsSideEffectSet(side, 6);
        toxicSpikes = IsSideEffectSet(side, 7);
        stealthRock = IsSideEffectSet(side, 8);
        if (spikes || toxicSpikes || stealthRock) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_REMOVE_SIDE_EFFECT, monId);
            param->side = side;
            BattleHandler_InitFlags(param->effects, 3);
            if (spikes) {
                BattleHandler_SetFlag(param->effects, 6);
            }
            if (toxicSpikes) {
                BattleHandler_SetFlag(param->effects, 7);
            }
            if (stealthRock) {
                BattleHandler_SetFlag(param->effects, 8);
            }
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersBatonPass[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerBatonPass },
};

static const BattleEventHandlerEntry *EventAddBatonPass(u32 *priority) {
    *priority = 1;
    return sHandlersBatonPass;
}

static void HandlerBatonPass(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerPositionEffectParam *param;
    BattleHandlerFlagParam *flag;
    BattleHandlerSwitchParam *sw;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && BattleServerFlow_HasReserveMon(flow, monId) &&
        ServerControl_TrySetOnceFlag(flow)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_POSITION_EFFECT, monId);
        param->effect = 4;
        param->pos = BattleServerFlow_MonIDToPosition(flow, monId);
        param->args[0] = monId;
        param->argCount = 1;
        BattleHandler_PopWork(flow, param);

        flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        flag->monIndex = monId;
        flag->flag = 0xe;
        flag->header.checkPreviousResult = 1;
        BattleHandler_PopWork(flow, flag);

        sw = BattleHandler_PushWork(flow, BATTLE_HANDLER_SWITCH, monId);
        sw->monIndex = monId;
        sw->flag = 1;
        sw->header.checkPreviousResult = 1;
        BattleHandler_PopWork(flow, sw);
    }
}

static const BattleEventHandlerEntry sHandlersTeleport[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerTeleport },
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerTeleportCheckFail },
    { BATTLE_EVENT_ESCAPE_MESSAGE, HandlerTeleportExitText },
};

static const BattleEventHandlerEntry *EventAddTeleport(u32 *priority) {
    *priority = 3;
    return sHandlersTeleport;
}

static void HandlerTeleportCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;

    if (BattleServerFlow_GetBattleType(flow) != 0 || BattleServerFlow_GetBattleStyle(flow) != 0) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
    }
    mon = GetBattleMon(flow, monId);
    if (CheckCondition(mon, CONDITION_BIND) && CheckCondition(mon, CONDITION_MEAN_LOOK)) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
    }
}

static void HandlerTeleport(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventItem_SetRecallEnable(item);
        BattleHandler_PushRun(flow, BATTLE_HANDLER_QUIT_BATTLE, monId);
    }
}

static void HandlerTeleportExitText(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1)) {
        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x2ff);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static const BattleEventHandlerEntry sHandlersFling[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerFlingCheckFail },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerFlingPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerFlingStart },
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerFlingDamageAfter },
    { BATTLE_EVENT_MOVE_EXECUTE_END, HandlerFlingEnd },
};

static const BattleEventHandlerEntry *EventAddFling(u32 *priority) {
    *priority = 5;
    return sHandlersFling;
}

static void HandlerFlingCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 heldItem;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        heldItem = GetBattleMonHeldItem(GetBattleMon(flow, monId));
        if (heldItem == 0 || ItemGetParam(heldItem, 0xa) == 0 || !BattleServerFlow_CanUseHeldItem(flow, monId) ||
            IsItemUnremovable(flow, monId)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
        }
    }
}

static void HandlerFlingPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER,
                                    ItemGetParam(GetBattleMonHeldItem(GetBattleMon(flow, monId)), 0xa));
    }
}

static void HandlerFlingStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 heldItem;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        heldItem = GetBattleMonHeldItem(GetBattleMon(flow, monId));
        if (heldItem != 0) {
            msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&msg->string, 2, 0x30b);
            BattleHandler_AddArg(&msg->string, monId);
            BattleHandler_AddArg(&msg->string, heldItem);
            BattleHandler_PopWork(flow, msg);
        }
    }
}

static void HandlerFlingDamageAfter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 heldItem;
    BattleHandlerConsumeItemParam *consume;
    BattleHandlerForceUseItemParam *use;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        heldItem = GetBattleMonHeldItem(GetBattleMon(flow, monId));
        if (heldItem != 0) {
            consume = BattleHandler_PushWork(flow, BATTLE_HANDLER_CONSUME_ITEM, monId);
            consume->skipDisplay = 1;
            BattleHandler_PopWork(flow, consume);
            work[0] = 1;
            if (BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 &&
                BattleEventVar_GetValue(BATTLE_EVAR_EFFECT_BLOCKED_FLAG) == 0 && ItemGetParam(heldItem, 9) != 0) {
                use = BattleHandler_PushWork(flow, BATTLE_HANDLER_FORCE_USE_ITEM, monId);
                use->monIndex = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
                use->item = heldItem;
                BattleHandler_PopWork(flow, use);
            }
        }
    }
}

static void HandlerFlingEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 heldItem;
    BattleHandlerConsumeItemParam *consume;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && work[0] == 0) {
        heldItem = GetBattleMonHeldItem(GetBattleMon(flow, monId));
        if (heldItem != 0) {
            consume = BattleHandler_PushWork(flow, BATTLE_HANDLER_CONSUME_ITEM, monId);
            consume->skipDisplay = 1;
            BattleHandler_PopWork(flow, consume);
        }
    }
}

static const BattleEventHandlerEntry sHandlersMagnetRise[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerMagnetRiseCheckFail },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerMagnetRise },
};

static const BattleEventHandlerEntry *EventAddMagnetRise(u32 *priority) {
    *priority = 2;
    return sHandlersMagnetRise;
}

static void HandlerMagnetRiseCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (CheckCondition(mon, CONDITION_INGRAIN) || CheckCondition(mon, CONDITION_SMACK_DOWN)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
        }
    }
}

static void HandlerMagnetRise(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
        param->targetIndex = monId;
        param->condition = CONDITION_MAGNET_RISE;
        param->value = SetConditionTurns(5);
        BattleHandler_StringSetup(&param->string, 2, 0x292);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersHelpingHand[] = {
    { BATTLE_EVENT_SKIP_ACCURACY_CHECK, HandlerHelpingHandSkip },
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerHelpingHandCheckInvuln },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerHelpingHandReady },
    { BATTLE_EVENT_MOVE_POWER, HandlerHelpingHandPower },
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerHelpingHandTurnCheck },
};

static const BattleEventHandlerEntry *EventAddHelpingHand(u32 *priority) {
    *priority = 5;
    return sHandlersHelpingHand;
}

static void HandlerHelpingHandSkip(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static void HandlerHelpingHandCheckInvuln(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(0x42, 0);
    }
}

static void HandlerHelpingHandReady(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BattleHandlerMessageParam *msg;

    if (BattleServerFlow_GetFrontPositionCount(flow) > 1 && BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        if (!IsFainted(target) && !GetTurnFlag(target, 1)) {
            msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&msg->string, 2, 0x414);
            BattleHandler_AddArg(&msg->string, monId);
            BattleHandler_AddArg(&msg->string, targetId);
            BattleHandler_PopWork(flow, msg);
            work[0] = targetId;
            BattleEventItem_ConvertToIsolated(item);
        }
    }
}

static void HandlerHelpingHandPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == work[0]) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(1.5));
    }
}

static void HandlerHelpingHandTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventItem_Remove(item);
    }
}

static const BattleEventHandlerEntry sHandlersBeatUp[] = {
    { BATTLE_EVENT_CHECK_MULTIHIT_HITS, HandlerBeatUp },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerBeatUpPower },
};

static const BattleEventHandlerEntry *EventAddBeatUp(u32 *priority) {
    *priority = 2;
    return sHandlersBeatUp;
}

static void HandlerBeatUp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 hits;
    u32 i;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        hits = 0;
        for (i = 0; i < 6; i++) {
            if (CommonBeatUpGetParam(flow, monId, i) != NULL) {
                hits++;
            }
        }
        if (hits == 0) {
            hits = 1;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_HIT_COUNT, hits);
        work[0] = 0;
    }
}

static void HandlerBeatUpPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = CommonBeatUpGetParam(flow, monId, work[0]);
        if (mon == NULL) {
            mon = GetBattleMon(flow, monId);
        }
        work[0]++;
        if (work[0] >= 6) {
            work[0] = 0;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, GetBattleMonStat(mon, BATTLEMON_BASE_ATTACK) / 10 + 5);
    }
}

// Returns the index-th mon of the party that can join Beat Up, or NULL
static BattleMon *CommonBeatUpGetParam(BattleServerFlow *flow, u8 monId, u8 index) {
    BattleParty *party;
    u32 count;
    u32 i;
    BattleMon *mon;
    BOOL valid;

    party = BattleServerFlow_GetMonParty(flow, monId);
    count = GetNumberMonsInParty(party);
    if (index >= count) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        valid = FALSE;
        mon = GetBattleMonFromParty(party, i);
        if (GetMonID(mon) == monId) {
            valid = TRUE;
        } else if (CanPokemonBattle(mon) && GetBattleMonStatus(mon) == 0) {
            valid = TRUE;
        }
        if (valid) {
            if (index == 0) {
                return mon;
            }
            index--;
        }
    }
    return NULL;
}

static const BattleEventHandlerEntry sHandlersFakeOut[] = {
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerFakeOut },
};

static const BattleEventHandlerEntry *EventAddFakeOut(u32 *priority) {
    *priority = 1;
    return sHandlersFakeOut;
}

static void HandlerFakeOut(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && GetAdditionalConditionFlag(GetBattleMon(flow, monId), 0)) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
    }
}

static const BattleEventHandlerEntry sHandlersMorningSun[] = {
    { BATTLE_EVENT_CALCULATION_MOVE_HEAL, HandlerMorningSun },
};

static const BattleEventHandlerEntry *EventAddMorningSun(u32 *priority) {
    *priority = 1;
    return sHandlersMorningSun;
}

static void HandlerMorningSun(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    fx32 ratio;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        switch (GetWeather(flow)) {
        case BTL_WEATHER_SUN:
            ratio = 0xaac;
            break;
        case BTL_WEATHER_RAIN:
        case BTL_WEATHER_HAIL:
        case BTL_WEATHER_SANDSTORM:
            ratio = FX32_CONST(0.25);
            break;
        default:
            ratio = FX32_CONST(0.5);
            break;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_RATIO, ratio);
    }
}

static const BattleEventHandlerEntry sHandlersFly[] = {
    { BATTLE_EVENT_CHARGE_START, HandlerFly },
    { BATTLE_EVENT_CHARGE_RELEASE, HandlerFlyRelease },
};

static const BattleEventHandlerEntry *EventAddFly(u32 *priority) {
    *priority = 2;
    return sHandlersFly;
}

static void HandlerFly(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *flag;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        flag->monIndex = monId;
        flag->flag = 3;
        BattleHandler_PopWork(flow, flag);

        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x211);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static void HandlerFlyRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
}

static const BattleEventHandlerEntry sHandlersShadowForce[] = {
    { BATTLE_EVENT_CHARGE_START, HandlerShadowForce },
    { BATTLE_EVENT_CHARGE_RELEASE, HandlerShadowForceRelease },
    { BATTLE_EVENT_CHECK_PROTECT_BREAK, HandlerFeintBreakProtect },
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerFeintResetProtectCounter },
    { 0x84, HandlerShadowForceEnd },
};

static const BattleEventHandlerEntry *EventAddShadowForce(u32 *priority) {
    *priority = 5;
    return sHandlersShadowForce;
}

static void HandlerShadowForce(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *flag;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        flag->monIndex = monId;
        flag->flag = 6;
        BattleHandler_PopWork(flow, flag);

        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x21d);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static void HandlerShadowForceRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
}

static void HandlerShadowForceEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerFlagParam *flag;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        if (GetTurnFlag(GetBattleMon(flow, targetId), 7)) {
            flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_RESET_TURN_FLAG, monId);
            flag->monIndex = targetId;
            flag->flag = 7;
            BattleHandler_PopWork(flow, flag);

            msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&msg->string, 2, 0x208);
            BattleHandler_AddArg(&msg->string, targetId);
            BattleHandler_PopWork(flow, msg);
        }
    }
}

static const BattleEventHandlerEntry sHandlersBounce[] = {
    { BATTLE_EVENT_CHARGE_START, HandlerBounce },
    { BATTLE_EVENT_CHARGE_RELEASE, HandlerBounceRelease },
};

static const BattleEventHandlerEntry *EventAddBounce(u32 *priority) {
    *priority = 2;
    return sHandlersBounce;
}

static void HandlerBounce(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *flag;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        flag->monIndex = monId;
        flag->flag = 3;
        BattleHandler_PopWork(flow, flag);

        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x220);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static void HandlerBounceRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
}

static const BattleEventHandlerEntry sHandlersDive[] = {
    { BATTLE_EVENT_CHARGE_START, HandlerDive },
    { BATTLE_EVENT_CHARGE_RELEASE, HandlerDiveRelease },
};

static const BattleEventHandlerEntry *EventAddDive(u32 *priority) {
    *priority = 2;
    return sHandlersDive;
}

static void HandlerDive(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *flag;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        flag->monIndex = monId;
        flag->flag = 4;
        BattleHandler_PopWork(flow, flag);

        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x217);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static void HandlerDiveRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
}

static const BattleEventHandlerEntry sHandlersDig[] = {
    { BATTLE_EVENT_CHARGE_START, HandlerDig },
    { BATTLE_EVENT_CHARGE_RELEASE, HandlerDigRelease },
};

static const BattleEventHandlerEntry *EventAddDig(u32 *priority) {
    *priority = 2;
    return sHandlersDig;
}

static void HandlerDig(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *flag;
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        flag->monIndex = monId;
        flag->flag = 5;
        BattleHandler_PopWork(flow, flag);

        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x21a);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static void HandlerDigRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
}

static const BattleEventHandlerEntry sHandlersSolarBeam[] = {
    { BATTLE_EVENT_CHECK_CHARGE_SKIP, HandlerSolarBeamSunCheck },
    { BATTLE_EVENT_CHARGE_START, HandlerSolarBeamCharge },
    { BATTLE_EVENT_MOVE_POWER, HandlerSolarBeamPower },
};

static const BattleEventHandlerEntry *EventAddSolarBeam(u32 *priority) {
    *priority = 3;
    return sHandlersSolarBeam;
}

static void HandlerSolarBeamSunCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && GetWeather(flow) == 1) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static void HandlerSolarBeamCharge(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x229);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static void HandlerSolarBeamPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 weather;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        weather = GetWeather(flow);
        if (weather == BTL_WEATHER_RAIN || weather == BTL_WEATHER_HAIL || weather == BTL_WEATHER_SANDSTORM) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(0.5));
        }
    }
}

static const BattleEventHandlerEntry sHandlersRazorWind[] = {
    { BATTLE_EVENT_CHARGE_START, HandlerRazorWindCharge },
};

static const BattleEventHandlerEntry *EventAddRazorWind(u32 *priority) {
    *priority = 1;
    return sHandlersRazorWind;
}

static void HandlerRazorWindCharge(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x223);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static const BattleEventHandlerEntry sHandlersSkyAttack[] = {
    { BATTLE_EVENT_CHARGE_START, HandlerSkyAttack },
};

static const BattleEventHandlerEntry *EventAddSkyAttack(u32 *priority) {
    *priority = 1;
    return sHandlersSkyAttack;
}

static void HandlerSkyAttack(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *msg;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&msg->string, 2, 0x226);
        BattleHandler_AddArg(&msg->string, monId);
        BattleHandler_PopWork(flow, msg);
    }
}

static const BattleEventHandlerEntry sSkullBashHandlers[] = {
    { BATTLE_EVENT_CHARGE_START_FIXED, HandlerSkullBash },
};

static const BattleEventHandlerEntry *EventAddSkullBash(u32 *priority) {
    *priority = NELEMS(sSkullBashHandlers);
    return sSkullBashHandlers;
}

static void HandlerSkullBash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *message;
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0x22c);
        BattleHandler_AddArg(&message->string, monId);
        BattleHandler_PopWork(flow, message);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->count = 1;
        param->monIds[0] = monId;
        param->stat = 2;
        param->change = 1;
        param->showFail = 1;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sPluckHandlers[] = {
    { 0x83, HandlerPluck },
};

static const BattleEventHandlerEntry *EventAddPluck(u32 *priority) {
    *priority = NELEMS(sPluckHandlers);
    return sPluckHandlers;
}

static void HandlerPluck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    u16 berry;
    BattleHandlerSetItemParam *param;
    BattleHandlerForceUseItemParam *useParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        berry = GetBattleMonHeldItem(GetBattleMon(flow, targetId));
        if (PML_ItemIsBerry(berry)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_ITEM, monId);
            param->targetIndex = targetId;
            param->item = 0;
            BattleHandler_StringSetup(&param->string, 2, 0x308);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_AddArg(&param->string, berry);
            BattleHandler_PopWork(flow, param);

            useParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_FORCE_USE_ITEM, monId);
            useParam->checkPreviousResult = TRUE;
            useParam->item = berry;
            useParam->monIndex = monId;
            BattleHandler_PopWork(flow, useParam);
        }
    }
}

static const BattleEventHandlerEntry sStruggleHandlers[] = {
    { 0x22, HandlerStruggleStart },
    { BATTLE_EVENT_GET_MOVE_PARAM, HandlerStruggleMoveParam },
    { BATTLE_EVENT_CALCULATION_RECOIL, HandlerStruggleRecoil },
};

static const BattleEventHandlerEntry *EventAddStruggle(u32 *priority) {
    *priority = NELEMS(sStruggleHandlers);
    return sStruggleHandlers;
}

static void HandlerStruggleRecoil(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static void HandlerStruggleStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x344);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerStruggleMoveParam(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(0x4b, 1);
    }
}

static const BattleEventHandlerEntry sDestinyBondHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerDestinyBondReady },
    { BATTLE_EVENT_ACTION_START, HandlerDestinyBondStart },
    { BATTLE_EVENT_DAMAGE_REACTION_POST, HandlerDestinyBondDamage },
};

static const BattleEventHandlerEntry *EventAddDestinyBond(u32 *priority) {
    *priority = NELEMS(sDestinyBondHandlers);
    return sDestinyBondHandlers;
}

static void HandlerDestinyBondReady(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x272);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
        work[6] = 1;
    }
}

static void HandlerDestinyBondStart(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventItem_Remove(item);
    }
}

static void HandlerDestinyBondDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleMon *attacker;
    BattleHandlerFaintParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId && IsFainted(GetBattleMon(flow, monId))) {
        if (!IsDelayedAttackMove(BattleEventVar_GetValue(BATTLE_EVAR_MOVE))) {
            attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
            attacker = GetBattleMon(flow, attackerId);
            if (!IsAllyMonID(monId, attackerId) && !IsFainted(attacker)) {
                BattleEventItem_ConvertToIsolated(item);

                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_FAINT, monId);
                param->monIndex = monId;
                param->force = 1;
                BattleHandler_PopWork(flow, param);

                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_FAINT, monId);
                param->monIndex = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
                BattleHandler_StringSetup(&param->string, 2, 0x275);
                BattleHandler_AddArg(&param->string, monId);
                BattleHandler_PopWork(flow, param);
            }
        }
        BattleEventItem_Remove(item);
    }
}

static const BattleEventHandlerEntry sGrudgeHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerGrudgeReady },
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerGrudgeReducePP },
    { BATTLE_EVENT_ACTION_START, HandlerDestinyBondStart },
};

static const BattleEventHandlerEntry *EventAddGrudge(u32 *priority) {
    *priority = NELEMS(sGrudgeHandlers);
    return sGrudgeHandlers;
}

static void HandlerGrudgeReady(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x278);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
        work[6] = 1;
    }
}

static void HandlerGrudgeReducePP(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleMon *attacker;
    u16 move;
    u32 slot;
    BattleHandlerPPParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        !IsDelayedAttackMove(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) && IsFainted(GetBattleMon(flow, monId))) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        attacker = GetBattleMon(flow, attackerId);
        move = BattleEventVar_GetValue(BATTLE_EVAR_ORIGINAL_MOVE);
        slot = BattleMon_FindMoveSlot(attacker, move);
        if (slot != MOVE_SLOT_NONE) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DECREMENT_PP, monId);
            param->monIndex = attackerId;
            param->moveIndex = slot;
            param->amount = GetMovePP(attacker, slot) * -1;
            param->allowFainted = TRUE;
            BattleHandler_StringSetup(&param->string, 2, 0x27b);
            BattleHandler_AddArg(&param->string, attackerId);
            BattleHandler_AddArg(&param->string, move);
            BattleHandler_PopWork(flow, param);
        }
        BattleEventItem_Remove(item);
    }
}

static const BattleEventHandlerEntry sMinimizeHandlers[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerMinimize },
};

static const BattleEventHandlerEntry *EventAddMinimize(u32 *priority) {
    *priority = NELEMS(sMinimizeHandlers);
    return sMinimizeHandlers;
}

static void HandlerMinimize(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        param->monIndex = monId;
        param->flag = 8;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sDefenseCurlHandlers[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerDefenseCurl },
};

static const BattleEventHandlerEntry *EventAddDefenseCurl(u32 *priority) {
    *priority = NELEMS(sDefenseCurlHandlers);
    return sDefenseCurlHandlers;
}

static void HandlerDefenseCurl(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        param->monIndex = monId;
        param->flag = 7;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sRoostHandlers[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_EFFECTIVE, HandlerRoost },
};

static const BattleEventHandlerEntry *EventAddRoost(u32 *priority) {
    *priority = NELEMS(sRoostHandlers);
    return sRoostHandlers;
}

static void HandlerRoost(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
        param->targetIndex = monId;
        param->noMessage = 1;
        param->condition = CONDITION_ROOST;
        param->value = AddTurnCondition(1, 2);
        SetConditionFlag(&param->value, 1);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sFocusPunchHandlers[] = {
    { BATTLE_EVENT_BEFORE_FIGHT, HandlerFocuspunch },
};

static const BattleEventHandlerEntry *EventAddFocusPunch(u32 *priority) {
    *priority = NELEMS(sFocusPunchHandlers);
    return sFocusPunchHandlers;
}

static void HandlerFocuspunch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *flag;
    BattleHandlerEffectAtPositionParam *effect;
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_TURN_FLAG, monId);
        flag->monIndex = monId;
        flag->flag = 5;
        BattleHandler_PopWork(flow, flag);

        if (!IsSemiInvulnMove(GetBattleMon(flow, monId))) {
            effect = BattleHandler_PushWork(flow, BATTLE_HANDLER_EFFECT_AT_POSITION, monId);
            effect->effect = BATTLE_VIEW_EFFECT_FOCUS_PUNCH_FOCUS;
            effect->position1 = BattleServerFlow_MonIDToPosition(flow, monId);
            effect->pos2 = 6;
            effect->hideMessageWindow = 1;
            BattleHandler_PopWork(flow, effect);
        }

        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0x268);
        BattleHandler_AddArg(&message->string, monId);
        BattleHandler_PopWork(flow, message);
    }
}

static const BattleEventHandlerEntry sMetronomeHandlers[] = {
    { BATTLE_EVENT_GET_CALLED_MOVE, HandlerMetronome },
    { BATTLE_EVENT_SET_MOVE_MESSAGE, HandlerMetronomeTextSet },
};

static const BattleEventHandlerEntry *EventAddMetronome(u32 *priority) {
    *priority = NELEMS(sMetronomeHandlers);
    return sMetronomeHandlers;
}

static void HandlerMetronome(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 count;
    const u16 *excluded;
    u16 move;
    u8 targetPosition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        excluded = GetMetronomeExcludedMoves(&count);
        move = BattleCalculation_PickRandomMove(excluded, count);
        targetPosition = BattleServerFlow_GetMoveTargetPosition(flow, monId, move);
        BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE, move);
        BattleEventVar_RewriteValue(BATTLE_EVAR_TARGET_POSITION, targetPosition);
    }
}

static void HandlerMetronomeTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerString *string;
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        string = (BattleHandlerString *)BattleEventVar_GetValue(BATTLE_EVAR_STRING);
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        BattleHandler_StringSetup(string, 1, 0x78);
        BattleHandler_AddArg(string, move);
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sNaturePowerHandlers[] = {
    { BATTLE_EVENT_GET_CALLED_MOVE, HandlerNaturePower },
    { BATTLE_EVENT_SET_MOVE_MESSAGE, HandlerNaturePowerTextSet },
};

static const BattleEventHandlerEntry *EventAddNaturePower(u32 *priority) {
    *priority = NELEMS(sNaturePowerHandlers);
    return sNaturePowerHandlers;
}

static void HandlerNaturePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 move;
    u8 targetPosition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        // The battle's terrain, whose values keep their numbers (see the top of the file): the move Nature Power
        // becomes on each
        switch (GetBattleTerrain(flow)) {
        case 1:
        case 2:
        case 3:
        case 8:
        case 15:
        case 17:
            move = MOVE_EARTHQUAKE;
            break;
        case 4:
        case 14:
        case 16:
        case 18:
        default:
            move = MOVE_TRI_ATTACK;
            break;
        case 10:
        case 19:
            move = MOVE_ROCK_SLIDE;
            break;
        case 0:
        case 5:
            move = MOVE_SEED_BOMB;
            break;
        case 6:
        case 11:
        case 12:
            move = MOVE_HYDRO_PUMP;
            break;
        case 9:
            move = MOVE_MUD_BOMB;
            break;
        case 7:
            move = MOVE_BLIZZARD;
            break;
        case 13:
            move = MOVE_ICE_BEAM;
            break;
        }
        targetPosition = BattleServerFlow_GetMoveTargetPosition(flow, monId, move);
        BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE, move);
        BattleEventVar_RewriteValue(BATTLE_EVAR_TARGET_POSITION, targetPosition);
    }
}

static void HandlerNaturePowerTextSet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerString *string;
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        string = (BattleHandlerString *)BattleEventVar_GetValue(BATTLE_EVAR_STRING);
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        BattleHandler_StringSetup(string, 1, 0x79);
        BattleHandler_AddArg(string, move);
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sAssistHandlers[] = {
    { BATTLE_EVENT_GET_CALLED_MOVE, HandlerAssist },
};

static const BattleEventHandlerEntry *EventAddAssist(u32 *priority) {
    *priority = NELEMS(sAssistHandlers);
    return sAssistHandlers;
}

static void HandlerAssist(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleParty *party;
    u16 *moves;
    u8 count;
    u8 numberMons;
    u8 i;
    BattleMon *mon;
    u8 numberMoves;
    u8 j;
    u16 move;
    u8 index;
    u8 targetPosition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        party = BattleServerFlow_GetMonParty(flow, monId);
        moves = (u16 *)BattleServerFlow_GetHandlerWork(flow, 0x30);
        count = 0;
        numberMons = GetNumberMonsInParty(party);
        for (i = 0; i < numberMons; i++) {
            mon = GetBattleMonFromParty(party, i);
            if (GetMonID(mon) != monId) {
                numberMoves = GetBattleMonMoveCount(mon);
                for (j = 0; j < numberMoves; j++) {
                    move = MoveGetID(mon, j);
                    if (!IsAssistExcludedMove(move)) {
                        moves[count++] = move;
                    }
                }
            }
        }
        if (count != 0) {
            index = BattleRandom(count);
            targetPosition = BattleServerFlow_GetMoveTargetPosition(flow, monId, moves[index]);
            BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE, moves[index]);
            BattleEventVar_RewriteValue(BATTLE_EVAR_TARGET_POSITION, targetPosition);
        }
    }
}

static const BattleEventHandlerEntry sSleepTalkHandlers[] = {
    { BATTLE_EVENT_CAN_USE_MOVE_ASLEEP, HandlerSnoreCheck1 },
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerSnoreCheck2 },
    { BATTLE_EVENT_GET_CALLED_MOVE, HandlerSleepTalk },
};

static const BattleEventHandlerEntry *EventAddSleepTalk(u32 *priority) {
    *priority = NELEMS(sSleepTalkHandlers);
    return sSleepTalkHandlers;
}

static void HandlerSleepTalk(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 numberMoves;
    u8 i;
    u8 count;
    u16 move;
    u8 targetPosition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (CheckCondition(mon, CONDITION_SLEEP)) {
            numberMoves = GetBattleMonMoveCount(mon);
            for (i = 0, count = 0; i < numberMoves; i++) {
                move = MoveGetID(mon, i);
                if (!IsSleepTalkExcludedMove(move) && !getMoveFlag(move, 1)) {
                    work[count++] = move;
                }
            }
            if (count != 0) {
                move = work[(u8)BattleRandom(count)];
                targetPosition = BattleServerFlow_GetMoveTargetPosition(flow, monId, move);
                BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE, move);
                BattleEventVar_RewriteValue(BATTLE_EVAR_TARGET_POSITION, targetPosition);
            } else {
                BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
            }
        }
    }
}

static const BattleEventHandlerEntry sMirrorMoveHandlers[] = {
    { BATTLE_EVENT_GET_CALLED_MOVE, HandlerMirrorMove },
};

static const BattleEventHandlerEntry *EventAddMirrorMove(u32 *priority) {
    *priority = NELEMS(sMirrorMoveHandlers);
    return sMirrorMoveHandlers;
}

static void HandlerMirrorMove(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 pos;
    u8 side;
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        pos = BattleEventVar_GetValue(BATTLE_EVAR_ORIGINAL_TARGET_POSITION);
        if (pos == BATTLE_POSITION_NONE) {
            side = BattleServerFlow_GetMonBattlePosition(flow, monId);
            pos = GetOpposingPositionForStyle(BattleServerFlow_GetBattleStyle(flow), side, 0);
        }
        if (HandlerGetAlivePartyCount(flow, pos, (u8 *)work)) {
            move = GetPreviousMoveID(GetBattleMon(flow, ((u8 *)work)[0]));
            if (move == 0 || !getMoveFlag(move, 6)) {
                BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
            } else {
                BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE, move);
                BattleEventVar_RewriteValue(BATTLE_EVAR_TARGET_POSITION, pos);
            }
        }
    }
}

static const BattleEventHandlerEntry sMeFirstHandlers[] = {
    { BATTLE_EVENT_GET_CALLED_MOVE, HandlerMeFirst },
    { BATTLE_EVENT_MOVE_POWER, HandlerMeFirstPower },
};

static const BattleEventHandlerEntry *EventAddMeFirst(u32 *priority) {
    *priority = NELEMS(sMeFirstHandlers);
    return sMeFirstHandlers;
}

static void HandlerMeFirst(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 pos;
    u8 side;
    BattleMon *target;
    u8 targetId;
    BOOL success;
    BattleAction action;
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        pos = BattleEventVar_GetValue(BATTLE_EVAR_ORIGINAL_TARGET_POSITION);
        if (pos == BATTLE_POSITION_NONE) {
            side = BattleServerFlow_GetMonBattlePosition(flow, monId);
            pos = GetOpposingPositionForStyle(BattleServerFlow_GetBattleStyle(flow), side, 0);
        }
        if (HandlerGetAlivePartyCount(flow, pos, (u8 *)work)) {
            target = GetBattleMon(flow, ((u8 *)work)[0]);
            targetId = ((u8 *)work)[0];
            success = FALSE;
            if (!GetTurnFlag(target, 3) && BattleServerFlow_GetPendingAction(flow, targetId, &action) &&
                BattleServerFlow_IsMonInBattle(flow, targetId) && !BattleServerFlow_IsInSkyDrop(flow, targetId)) {
                move = BattleAction_GetFightMove(&action);
                if (move != 0 && PML_MoveIsDamaging(move) && !IsMeFirstExcludedMove(move)) {
                    success = TRUE;
                }
            }
            if (success) {
                BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE, move);
                BattleEventVar_RewriteValue(BATTLE_EVAR_TARGET_POSITION, pos);
                return;
            }
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static void HandlerMeFirstPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, 0x1800);
    }
}

static const BattleEventHandlerEntry sCopycatHandlers[] = {
    { BATTLE_EVENT_GET_CALLED_MOVE, HandlerCopycat },
};

static const BattleEventHandlerEntry *EventAddCopycat(u32 *priority) {
    *priority = NELEMS(sCopycatHandlers);
    return sCopycatHandlers;
}

static void HandlerCopycat(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 move;
    u8 targetPosition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        move = BattleServerFlow_GetLastUsedMove(flow);
        if (move != 0 && !IsCopycatExcludedMove(move)) {
            targetPosition = BattleServerFlow_GetMoveTargetPosition(flow, monId, move);
            BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE, move);
            BattleEventVar_RewriteValue(BATTLE_EVAR_TARGET_POSITION, targetPosition);
        }
    }
}

static const BattleEventHandlerEntry sAncientPowerHandlers[] = {
    { BATTLE_EVENT_MOVE_STAT_CHANGE_VALUE, HandlerAncientPower },
};

static const BattleEventHandlerEntry *EventAddAncientPower(u32 *priority) {
    *priority = NELEMS(sAncientPowerHandlers);
    return sAncientPowerHandlers;
}

static void HandlerAncientPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_STAT, MOVE_STAT_CHANGE_ALL);
    }
}

static const BattleEventHandlerEntry sVenoshockHandlers[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerVenoshock },
};

static const BattleEventHandlerEntry *EventAddVenoshock(u32 *priority) {
    *priority = NELEMS(sVenoshockHandlers);
    return sVenoshockHandlers;
}

static void HandlerVenoshock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        CheckCondition(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)), 5)) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, 0x2000);
    }
}

static const BattleEventHandlerEntry sHexHandlers[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerHex },
};

static const BattleEventHandlerEntry *EventAddHex(u32 *priority) {
    *priority = NELEMS(sHexHandlers);
    return sHexHandlers;
}

static void HandlerHex(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetBattleMonStatus(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)))) {
        MultiplyBasePower(2);
    }
}

static const BattleEventHandlerEntry sAcrobaticsHandlers[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerAcrobatics },
};

static const BattleEventHandlerEntry *EventAddAcrobatics(u32 *priority) {
    *priority = NELEMS(sAcrobaticsHandlers);
    return sAcrobaticsHandlers;
}

static void HandlerAcrobatics(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetBattleMonHeldItem(GetBattleMon(flow, monId)) == 0) {
        MultiplyBasePower(2);
    }
}

static const BattleEventHandlerEntry sStoredPowerHandlers[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerStoredPower },
};

static const BattleEventHandlerEntry *EventAddStoredPower(u32 *priority) {
    *priority = NELEMS(sStoredPowerHandlers);
    return sStoredPowerHandlers;
}

// The stats whose raised stages add to Stored Power's power
static void HandlerStoredPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    static const u8 sStoredPowerStats[] = { 1, 2, 5, 3, 4, 6, 7 };
    BattleMon *mon;
    int total;
    u32 i;
    int stage;
    u32 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        total = 0;
        for (i = 0; i < NELEMS(sStoredPowerStats); i++) {
            stage = GetBattleMonStat(mon, sStoredPowerStats[i]) - 6;
            if (stage > 0) {
                total += stage;
            }
        }
        if (total != 0) {
            power = BattleEventVar_GetValue(BATTLE_EVAR_POWER);
            power += total * 20;
            BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
        }
    }
}

static const BattleEventHandlerEntry sHeavySlamHandlers[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerHeavySlam },
};

static const BattleEventHandlerEntry *EventAddHeavySlam(u32 *priority) {
    *priority = NELEMS(sHeavySlamHandlers);
    return sHeavySlamHandlers;
}

static void HandlerHeavySlam(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *attacker;
    BattleMon *target;
    int ratio;
    u16 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        attacker = GetBattleMon(flow, monId);
        target = GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER));
        ratio = BattleServerFlow_GetMonWeight(flow, monId) / BattleServerFlow_GetMonWeight(flow, GetMonID(target));
        // The attacker's weight against the target's, a measurement and not a value set
        if (ratio >= 5) {
            power = 120;
        } else if (ratio == 4) {
            power = 100;
        } else if (ratio == 3) {
            power = 80;
        } else if (ratio == 2) {
            power = 60;
        } else {
            power = 40;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static const BattleEventHandlerEntry sElectroBallHandlers[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerElectroBall },
};

static const BattleEventHandlerEntry *EventAddElectroBall(u32 *priority) {
    *priority = NELEMS(sElectroBallHandlers);
    return sElectroBallHandlers;
}

static void HandlerElectroBall(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *attacker;
    BattleMon *target;
    int ratio;
    u16 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        attacker = GetBattleMon(flow, monId);
        target = GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER));
        ratio = BattleServerFlow_CalculationSpeed(flow, attacker, FALSE) /
                BattleServerFlow_CalculationSpeed(flow, target, FALSE);
        if (ratio >= 4) {
            power = 150;
        } else if (ratio >= 3) {
            power = 120;
        } else if (ratio >= 2) {
            power = 80;
        } else if (ratio >= 1) {
            power = 60;
        } else {
            power = 40;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static const BattleEventHandlerEntry sEchoedVoiceHandlers[] = {
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerEchoedVoice },
};

static const BattleEventHandlerEntry *EventAddEchoedVoice(u32 *priority) {
    *priority = NELEMS(sEchoedVoiceHandlers);
    return sEchoedVoiceHandlers;
}

static void HandlerEchoedVoice(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMoveRecord *moveRecord;
    u16 move;
    int turn;
    u32 count;
    u16 power;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        moveRecord = BattleServerFlow_GetMoveRecord(flow);
        move = BattleEventItem_GetSubID(item);
        turn = GetTurnCounter(flow) - 1;
        count = 0;
        while (turn >= 0) {
            if (!BattleMoveRecord_IsUsed(moveRecord, move, turn--)) {
                break;
            }
            count++;
        }
        // The turns Echoed Voice has been used in a row: a count, not a value set
        switch (count) {
        case 0:
            power = 40;
            break;
        case 1:
            power = 80;
            break;
        case 2:
            power = 120;
            break;
        case 3:
            power = 160;
            break;
        default:
            power = 200;
            break;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, power);
    }
}

static const BattleEventHandlerEntry sRetaliateHandlers[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerRetaliate },
};

static const BattleEventHandlerEntry *EventAddRetaliate(u32 *priority) {
    *priority = NELEMS(sRetaliateHandlers);
    return sRetaliateHandlers;
}

static void HandlerRetaliate(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleFaintRecord *faintRecord;
    u32 count;
    u8 i;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        faintRecord = BattleServerFlow_GetFaintRecord(flow);
        count = BattleFaintRecord_GetCount(faintRecord, 1);
        for (i = 0; i < count; i++) {
            if (IsAllyMonID(monId, BattleFaintRecord_GetMonId(faintRecord, 1, i))) {
                BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, 0x2000);
                return;
            }
        }
    }
}

static const BattleEventHandlerEntry sFoulPlayHandlers[] = {
    { BATTLE_EVENT_DECIDE_ATTACK_STAT, HandlerFoulPlay },
};

static const BattleEventHandlerEntry *EventAddFoulPlay(u32 *priority) {
    *priority = NELEMS(sFoulPlayHandlers);
    return sFoulPlayHandlers;
}

static void HandlerFoulPlay(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        BattleEventVar_RewriteValue(BATTLE_EVAR_ATTACK_STAT_MON, targetId);
    }
}

static const BattleEventHandlerEntry sSoakHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerSoak },
};

static const BattleEventHandlerEntry *EventAddSoak(u32 *priority) {
    *priority = NELEMS(sSoakHandlers);
    return sSoakHandlers;
}

static void HandlerSoak(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 count;
    u32 i;
    BattleHandlerChangeTypeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        count = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_COUNT);
        for (i = 0; i < count; i++) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_TYPE, monId);
            param->type = PokemonTypePair_MakeMonotype(10);
            param->monIndex = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1 + i);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sSimpleBeamHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerSimpleBeam },
};

static const BattleEventHandlerEntry *EventAddSimpleBeam(u32 *priority) {
    *priority = NELEMS(sSimpleBeamHandlers);
    return sSimpleBeamHandlers;
}

static void HandlerSimpleBeam(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 count;
    u32 i;
    BattleHandlerAbilityChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        count = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_COUNT);
        for (i = 0; i < count; i++) {
            if (GetBattleMonStat(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1 + i)),
                                 BATTLEMON_ABILITY) != ABILITY_TRUANT) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ABILITY_CHANGE, monId);
                param->targetIndex = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1 + i);
                param->ability = 0x56;
                BattleHandler_StringSetup(&param->string, 2, 0x195);
                BattleHandler_AddArg(&param->string, param->targetIndex);
                BattleHandler_AddArg(&param->string, param->ability);
                BattleHandler_PopWork(flow, param);
            }
        }
    }
}

static const BattleEventHandlerEntry sEntrainmentHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerEntrainment },
};

static const BattleEventHandlerEntry *EventAddEntrainment(u32 *priority) {
    *priority = NELEMS(sEntrainmentHandlers);
    return sEntrainmentHandlers;
}

static void HandlerEntrainment(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 ability;
    u32 count;
    u32 i;
    u8 targetId;
    BattleHandlerAbilityChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        ability = GetBattleMonStat(GetBattleMon(flow, monId), BATTLEMON_ABILITY);
        if (!IsEntrainmentExcludedAbility(ability)) {
            count = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_COUNT);
            for (i = 0; i < count; i++) {
                targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1 + i);
                if (GetBattleMonStat(GetBattleMon(flow, targetId), BATTLEMON_ABILITY) != ABILITY_TRUANT) {
                    param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ABILITY_CHANGE, monId);
                    param->targetIndex = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1 + i);
                    param->ability = ability;
                    BattleHandler_StringSetup(&param->string, 2, 0x195);
                    BattleHandler_AddArg(&param->string, param->targetIndex);
                    BattleHandler_AddArg(&param->string, param->ability);
                    BattleHandler_PopWork(flow, param);
                }
            }
        }
    }
}

static const BattleEventHandlerEntry sClearSmogHandlers[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerClearSmog },
};

static const BattleEventHandlerEntry *EventAddClearSmog(u32 *priority) {
    *priority = NELEMS(sClearSmogHandlers);
    return sClearSmogHandlers;
}

static void HandlerClearSmog(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleHandlerResetStatStageParam *param;
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_RESET_STAT_STAGE, monId);
        param->count = 1;
        param->monIndices[0] = targetId;
        BattleHandler_PopWork(flow, param);

        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0xc3);
        BattleHandler_AddArg(&message->string, targetId);
        BattleHandler_PopWork(flow, message);
    }
}

static const BattleEventHandlerEntry sIncinerateHandlers[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerIncinerate },
};

static const BattleEventHandlerEntry *EventAddIncinerate(u32 *priority) {
    *priority = NELEMS(sIncinerateHandlers);
    return sIncinerateHandlers;
}

static void HandlerIncinerate(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    u16 berry;
    BattleHandlerSetItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        berry = GetBattleMonHeldItem(GetBattleMon(flow, targetId));
        if (PML_ItemIsBerry(berry)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_ITEM, monId);
            param->targetIndex = targetId;
            param->item = 0;
            BattleHandler_StringSetup(&param->string, 2, 0x454);
            BattleHandler_AddArg(&param->string, targetId);
            BattleHandler_AddArg(&param->string, berry);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sCircleThrowHandlers[] = {
    { 0x83, HandlerCircleThrow },
};

static const BattleEventHandlerEntry *EventAddCircleThrow(u32 *priority) {
    *priority = NELEMS(sCircleThrowHandlers);
    return sCircleThrowHandlers;
}

static void HandlerCircleThrow(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerForceSwitchParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_FORCE_SWITCH, monId);
        param->targetIndex = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        param->effect = BattleEventItem_GetSubID(item) == MOVE_CIRCLE_THROW ? 0x28b : 0x28c;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sSmackDownHandlers[] = {
    { 0x83, HandlerSmackDown },
    { BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID, HandlerThunderFlyCheck },
};

static const BattleEventHandlerEntry *EventAddSmackDown(u32 *priority) {
    *priority = NELEMS(sSmackDownHandlers);
    return sSmackDownHandlers;
}

static void HandlerSmackDown(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BOOL grounded;
    BattleHandlerAddConditionParam *param;
    BattleHandlerCureConditionParam *cure;
    BattleHandlerHideTurnParam *cancel;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        grounded = FALSE;
        if (!BattleServerFlow_IsInSkyDrop(flow, targetId)) {
            if (BattleServerFlow_IsFloating(flow, targetId) && !CheckCondition(target, CONDITION_SKY_DROP)) {
                param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
                param->targetIndex = targetId;
                param->condition = CONDITION_SMACK_DOWN;
                param->value = MakeConditionPermanent();
                BattleHandler_StringSetup(&param->string, 2, 0x468);
                BattleHandler_AddArg(&param->string, targetId);
                BattleHandler_PopWork(flow, param);
                grounded = TRUE;

                if (CheckCondition(target, CONDITION_MAGNET_RISE)) {
                    cure = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
                    cure->count = 1;
                    cure->monIds[0] = targetId;
                    cure->useString = 1;
                    cure->condition = 0x1e;
                    BattleHandler_PopWork(flow, cure);
                }
                if (CheckCondition(target, CONDITION_TELEKINESIS)) {
                    cure = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
                    cure->count = 1;
                    cure->monIds[0] = targetId;
                    cure->useString = 1;
                    cure->condition = 0x20;
                    BattleHandler_PopWork(flow, cure);
                }
            }
            if (GetAdditionalConditionFlag(target, 3)) {
                cancel = BattleHandler_PushWork(flow, BATTLE_HANDLER_HIDE_TURN_CANCEL, monId);
                cancel->monIndex = targetId;
                cancel->flag = 3;
                if (!grounded) {
                    BattleHandler_StringSetup(&cancel->string, 2, 0x468);
                    BattleHandler_AddArg(&cancel->string, targetId);
                }
                BattleHandler_PopWork(flow, cancel);
            }
        }
    }
}

static const BattleEventHandlerEntry sShellSmashHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerShellSmash },
};

static const BattleEventHandlerEntry *EventAddShellSmash(u32 *priority) {
    *priority = NELEMS(sShellSmashHandlers);
    return sShellSmashHandlers;
}

static void HandlerShellSmash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->stat = 2;
        param->change = -1;
        param->count = 1;
        param->monIds[0] = monId;
        param->showFail = 1;
        BattleHandler_PopWork(flow, param);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->stat = 4;
        param->change = -1;
        param->count = 1;
        param->monIds[0] = monId;
        param->showFail = 1;
        BattleHandler_PopWork(flow, param);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->stat = 1;
        param->change = 2;
        param->count = 1;
        param->monIds[0] = monId;
        param->showFail = 1;
        BattleHandler_PopWork(flow, param);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->stat = 3;
        param->change = 2;
        param->count = 1;
        param->monIds[0] = monId;
        param->showFail = 1;
        BattleHandler_PopWork(flow, param);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->stat = 5;
        param->change = 2;
        param->count = 1;
        param->monIds[0] = monId;
        param->showFail = 1;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sReflectTypeHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerReflectType },
};

static const BattleEventHandlerEntry *EventAddReflectType(u32 *priority) {
    *priority = NELEMS(sReflectTypeHandlers);
    return sReflectTypeHandlers;
}

static void HandlerReflectType(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    BattleHandlerChangeTypeParam *param;
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);

        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_TYPE, monId);
        param->monIndex = monId;
        param->type = GetPokemonType(target);
        param->suppressMessage = 1;
        BattleHandler_PopWork(flow, param);

        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        message->checkPreviousResult = TRUE;
        BattleHandler_StringSetup(&message->string, 2, 0x441);
        BattleHandler_AddArg(&message->string, monId);
        BattleHandler_AddArg(&message->string, targetId);
        BattleHandler_PopWork(flow, message);
    }
}

static const BattleEventHandlerEntry sAutotomizeHandlers[] = {
    { BATTLE_EVENT_MOVE_STAT_CHANGE_APPLIED, HandlerAutotomize },
};

static const BattleEventHandlerEntry *EventAddAutotomize(u32 *priority) {
    *priority = NELEMS(sAutotomizeHandlers);
    return sAutotomizeHandlers;
}

static void HandlerAutotomize(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 weight;
    BattleHandlerSetWeightParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        weight = GetBattleMonWeight(GetBattleMon(flow, monId));
        if (weight > 1) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_WEIGHT, monId);
            if (weight > 1001) {
                weight -= 1000;
            } else {
                weight = 1;
            }
            param->monIndex = monId;
            param->weight = weight;
            BattleHandler_StringSetup(&param->string, 2, 0x44e);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sPsyshockHandlers[] = {
    { BATTLE_EVENT_DECIDE_DEFENSE_STAT, HandlerPsyshock },
};

static const BattleEventHandlerEntry *EventAddPsyshock(u32 *priority) {
    *priority = NELEMS(sPsyshockHandlers);
    return sPsyshockHandlers;
}

static void HandlerPsyshock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_DEFENSE_STAT) == BATTLEMON_SP_DEFENSE) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_DEFENSE_SWAP_COUNT,
                                    BattleEventVar_GetValue(BATTLE_EVAR_DEFENSE_SWAP_COUNT) + 1);
    }
}

static const BattleEventHandlerEntry sChipAwayHandlers[] = {
    { BATTLE_EVENT_DECIDE_DEFENSE_STAT, HandlerChipAwayCalculationDamage },
    { BATTLE_EVENT_CHECK_HIT, HandlerChipAwayHitCheck },
};

static const BattleEventHandlerEntry *EventAddChipAway(u32 *priority) {
    *priority = NELEMS(sChipAwayHandlers);
    return sChipAwayHandlers;
}

static void HandlerChipAwayCalculationDamage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static void HandlerChipAwayHitCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(0x4b, 1);
    }
}

static const BattleEventHandlerEntry sWonderRoomHandlers[] = {
    { BATTLE_EVENT_FIELD_EFFECT_MOVE, HandlerWonderRoom },
};

static const BattleEventHandlerEntry *EventAddWonderRoom(u32 *priority) {
    *priority = NELEMS(sWonderRoomHandlers);
    return sWonderRoomHandlers;
}

static void HandlerWonderRoom(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddFieldEffectParam *param;
    BattleHandlerRemoveFieldEffectParam *removeParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (!IsFieldEffectActive(6)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_FIELD_EFFECT, monId);
            param->effect = 6;
            param->value = SetConditionTurns(5);
            BattleHandler_StringSetup(&param->string, 1, 0xb2);
            BattleHandler_PopWork(flow, param);
        } else {
            removeParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_REMOVE_FIELD_EFFECT, monId);
            removeParam->effect = 6;
            BattleHandler_PopWork(flow, removeParam);
        }
    }
}

static const BattleEventHandlerEntry sMagicRoomHandlers[] = {
    { BATTLE_EVENT_FIELD_EFFECT_MOVE, HandlerMagicRoom },
};

static const BattleEventHandlerEntry *EventAddMagicRoom(u32 *priority) {
    *priority = NELEMS(sMagicRoomHandlers);
    return sMagicRoomHandlers;
}

static void HandlerMagicRoom(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddFieldEffectParam *param;
    BattleHandlerRemoveFieldEffectParam *removeParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (!IsFieldEffectActive(7)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_FIELD_EFFECT, monId);
            param->effect = 7;
            param->value = SetConditionTurns(5);
            BattleHandler_StringSetup(&param->string, 1, 0xb4);
            BattleHandler_PopWork(flow, param);
        } else {
            removeParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_REMOVE_FIELD_EFFECT, monId);
            removeParam->effect = 7;
            BattleHandler_PopWork(flow, removeParam);
        }
    }
}

static const BattleEventHandlerEntry sFlameBurstHandlers[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerFlameBurst },
};

static const BattleEventHandlerEntry *EventAddFlameBurst(u32 *priority) {
    *priority = NELEMS(sFlameBurstHandlers);
    return sFlameBurstHandlers;
}

static void HandlerFlameBurst(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    u8 pos;
    u8 count;
    u8 i;
    BattleMon *mon;
    BattleHandlerDamageParam *param;
    u8 targets[3];

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        pos = BattleServerFlow_GetPositionOfMon(flow, targetId);
        if (pos != BATTLE_POSITION_NONE) {
            count = HandlerGetAlivePartyCount(flow, BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_9, pos), targets);
            for (i = 0; i < count; i++) {
                if (targets[i] != targetId) {
                    mon = GetBattleMon(flow, targets[i]);
                    param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
                    param->targetIndex = targets[i];
                    param->amount = DivideMaxHPZeroCheck(mon, 16);
                    param->checkSemi = 1;
                    BattleHandler_StringSetup(&param->string, 2, 0x451);
                    BattleHandler_AddArg(&param->string, param->targetIndex);
                    BattleHandler_PopWork(flow, param);
                }
            }
        }
    }
}

static const BattleEventHandlerEntry sSynchronoiseHandlers[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerSynchronoise },
};

static const BattleEventHandlerEntry *EventAddSynchronoise(u32 *priority) {
    *priority = NELEMS(sSynchronoiseHandlers);
    return sSynchronoiseHandlers;
}

static void HandlerSynchronoise(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        target = GetBattleMon(flow, targetId);
        if (!PokemonTypePair_IsMatchEither(GetPokemonType(GetBattleMon(flow, monId)), GetPokemonType(target))) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
        }
    }
}

static const BattleEventHandlerEntry sBestowHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerBestow },
};

static const BattleEventHandlerEntry *EventAddBestow(u32 *priority) {
    *priority = NELEMS(sBestowHandlers);
    return sBestowHandlers;
}

static void HandlerBestow(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    u16 heldItem;
    BattleHandlerSetItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        target = GetBattleMon(flow, targetId);
        heldItem = GetBattleMonHeldItem(GetBattleMon(flow, monId));
        if (heldItem != 0 && !PML_ItemIsMail(heldItem) && GetBattleMonHeldItem(target) == 0 &&
            !IsItemUnremovable(flow, monId) && !IsItemUnremovable(flow, targetId) &&
            !GiratinaArceusGenesectItemCheck(GetBattleMonSpecies(target), heldItem)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_ITEM, monId);
            param->targetIndex = monId;
            param->item = 0;
            BattleHandler_PopWork(flow, param);

            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_ITEM, monId);
            param->targetIndex = targetId;
            param->item = heldItem;
            BattleHandler_StringSetup(&param->string, 2, 0x457);
            BattleHandler_AddArg(&param->string, targetId);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_AddArg(&param->string, heldItem);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sFinalGambitHandlers[] = {
    { BATTLE_EVENT_FIXED_DAMAGE, HandlerFinalGambit },
    { BATTLE_EVENT_DAMAGE_DETERMINE, HandlerExplosionDamageDetermine },
};

static const BattleEventHandlerEntry *EventAddFinalGambit(u32 *priority) {
    *priority = NELEMS(sFinalGambitHandlers);
    return sFinalGambitHandlers;
}

static void HandlerFinalGambit(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FIXED_DAMAGE,
                                    GetBattleMonStat(GetBattleMon(flow, monId), BATTLEMON_HP));
    }
}

static const BattleEventHandlerEntry sAfterYouHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerAfterYou },
};

static const BattleEventHandlerEntry *EventAddAfterYou(u32 *priority) {
    *priority = NELEMS(sAfterYouHandlers);
    return sAfterYouHandlers;
}

static void HandlerAfterYou(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerInterruptParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_INTERRUPT_ACTION, monId);
        param->monId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        BattleHandler_StringSetup(&param->string, 2, 0x46e);
        BattleHandler_AddArg(&param->string, param->monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sQuashHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerQuash },
};

static const BattleEventHandlerEntry *EventAddQuash(u32 *priority) {
    *priority = NELEMS(sQuashHandlers);
    return sQuashHandlers;
}

static void HandlerQuash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerInterruptParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SEND_LAST, monId);
        param->monId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        BattleHandler_StringSetup(&param->string, 2, 0x46b);
        BattleHandler_AddArg(&param->string, param->monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sRoundHandlers[] = {
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerRound },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerRoundPower },
};

static const BattleEventHandlerEntry *EventAddRound(u32 *priority) {
    *priority = NELEMS(sRoundHandlers);
    return sRoundHandlers;
}

static void HandlerRound(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMoveRecord *moveRecord;
    u16 move;
    BattleHandlerInterruptParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        moveRecord = BattleServerFlow_GetMoveRecord(flow);
        move = BattleEventItem_GetSubID(item);
        if (GetUsedMoveCount(moveRecord, move, GetTurnCounter(flow)) == 1) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_INTERRUPT_MOVE, monId);
            param->moveId = move;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static void HandlerRoundPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMoveRecord *moveRecord;
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        moveRecord = BattleServerFlow_GetMoveRecord(flow);
        move = BattleEventItem_GetSubID(item);
        if (GetUsedMoveCount(moveRecord, move, GetTurnCounter(flow)) > 1) {
            MultiplyBasePower(2);
        }
    }
}

static const BattleEventHandlerEntry sQuickGuardHandlers[] = {
    { BATTLE_EVENT_MOVE_SEQUENCE_START, HandlerProtectStart },
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerProtectCheckFail },
    { BATTLE_EVENT_MOVE_EXECUTE_FAIL, HandlerProtectResetCounter },
    { BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET, HandlerQuickGuard },
};

static const BattleEventHandlerEntry *EventAddQuickGuard(u32 *priority) {
    *priority = NELEMS(sQuickGuardHandlers);
    return sQuickGuardHandlers;
}

static void HandlerQuickGuard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont;

    cont = SetConditionTurns(1);
    CommonCreateSideEffect(item, flow, monId, work, GetSideFromMonID(monId), 10, cont, 0xa2);
    IncrementProtectCounter(flow, monId, TRUE);
}

static const BattleEventHandlerEntry sAllySwitchHandlers[] = {
    { BATTLE_EVENT_UNCATEGORIZED_MOVE, HandlerAllySwitch },
};

static const BattleEventHandlerEntry *EventAddAllySwitch(u32 *priority) {
    *priority = NELEMS(sAllySwitchHandlers);
    return sAllySwitchHandlers;
}

static void HandlerAllySwitch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 pos;
    u8 allyId;
    u8 allyPosition;
    BattleHandlerSwapPokemonParam *param;

    pos = BattleServerFlow_MonIDToPosition(flow, monId);
    allyId = monId;
    switch (BattleServerFlow_GetBattleStyle(flow)) {
    case BTL_STYLE_DOUBLE:
        if (BattleServerFlow_GetAllyClientID(flow, GetClientIDFromMonID(monId)) == BATTLE_CLIENT_NONE) {
            allyPosition = GetPositionOnSameSide(pos, 0);
            if (allyPosition == pos) {
                allyPosition = GetPositionOnSameSide(pos, 1);
            }
            allyId = BattleServerFlow_PositionToMonID(flow, allyPosition);
        }
        break;
    case BTL_STYLE_TRIPLE:
        if (!IsTripleCenterPosition(pos)) {
            allyPosition = GetPositionOnSameSide(pos, 0);
            if (allyPosition == pos) {
                allyPosition = GetPositionOnSameSide(pos, 2);
            }
            allyId = BattleServerFlow_PositionToMonID(flow, allyPosition);
        }
        break;
    }
    if (allyId != monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SWAP_POKEMON, monId);
        param->firstMonIndex = monId;
        param->secondMonIndex = allyId;
        BattleHandler_StringSetup(&param->string, 2, 0x471);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, allyId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sTelekinesisHandlers[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_3, HandlerTelekinesisCheckFail },
    { BATTLE_EVENT_DECIDE_SPECIAL_MOVE_CONDITION, HandlerTelekinesis },
};

static const BattleEventHandlerEntry *EventAddTelekinesis(u32 *priority) {
    *priority = NELEMS(sTelekinesisHandlers);
    return sTelekinesisHandlers;
}

static void HandlerTelekinesisCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BattleMon *target;
    u16 species;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        target = GetBattleMon(flow, targetId);
        species = GetBattleMonSpecies(target);
        if (species == SPECIES_DIGLETT || species == SPECIES_DUGTRIO || CheckCondition(target, CONDITION_SMACK_DOWN) ||
            CheckCondition(target, CONDITION_INGRAIN)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
        }
    }
}

static void HandlerTelekinesis(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerString *string;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        string = (BattleHandlerString *)BattleEventVar_GetValue(BATTLE_EVAR_STRING);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION, 0x20);
        BattleHandler_StringSetup(string, 2, 0x474);
        BattleHandler_AddArg(string, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER));
    }
}

static const BattleEventHandlerEntry sSkyDropHandlers[] = {
    { BATTLE_EVENT_CHECK_CHARGE_FAIL, HandlerSkyDropGrabFail },
    { BATTLE_EVENT_CHARGE_START, HandlerSkyDropGrab },
    { BATTLE_EVENT_CHARGE_RELEASE, HandlerSkyDropRelease },
    { BATTLE_EVENT_BAIT_MOVE_TARGET, HandlerSkyDropTarget },
    { BATTLE_EVENT_CHECK_MOVE_FAIL_LATE, HandlerSkyDropCheckFail },
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerSkyDropTypeCheck },
};

static const BattleEventHandlerEntry *EventAddSkyDrop(u32 *priority) {
    *priority = NELEMS(sSkyDropHandlers);
    return sSkyDropHandlers;
}

static void HandlerSkyDropGrabFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        if (targetId != BATTLE_POSITION_POKEMON_NO_MON && IsAllyMonID(monId, targetId)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
        }
    }
}

static void HandlerSkyDropGrab(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;
    BOOL failed;
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
        failed = FALSE;
        if (targetId == BATTLE_POSITION_POKEMON_NO_MON ||
            !BattleServerFlow_StartSkyDrop(flow, monId, targetId, &failed)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
            if (failed) {
                BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_MESSAGE_FLAG, 1);
            }
        } else if (BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
            BattleHandler_StringSetup(&param->string, 2, 0x45e);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_AddArg(&param->string, targetId);
            BattleHandler_PopWork(flow, param);
        }
    }
}

static void HandlerSkyDropRelease(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleFlow_GetSkyDropTarget(GetBattleMon(flow, monId));
        if (targetId == BATTLE_POSITION_POKEMON_NO_MON ||
            BattleServerFlow_GetMonBattlePosition(flow, targetId) == BATTLE_POSITION_NONE) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
        }
        BattleServerFlow_SkyDropRelease(flow, monId);
    }
}

static void HandlerSkyDropTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;

    if (BattleServerFlow_GetBattleStyle(flow) != BTL_STYLE_SINGLE &&
        BattleServerFlow_GetBattleStyle(flow) != BTL_STYLE_ROTATION) {
        targetId = BattleFlow_GetSkyDropTarget(GetBattleMon(flow, monId));
        if (targetId != BATTLE_POSITION_POKEMON_NO_MON) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_DEFENDER, targetId);
        }
    }
}

static void HandlerSkyDropCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        targetId = BattleFlow_GetSkyDropTarget(GetBattleMon(flow, monId));
        if (targetId != BATTLE_POSITION_POKEMON_NO_MON && !BattleServerFlow_IsMonInBattle(flow, targetId)) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_CAUSE, 0x1a);
        }
    }
}

static void HandlerSkyDropTypeCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        DoesMonHaveType(GetBattleMon(flow, BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)), 2)) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sRelicSongHandlers[] = {
    { 0x85, HandlerRelicSong },
};

static const BattleEventHandlerEntry *EventAddRelicSong(u32 *priority) {
    *priority = NELEMS(sRelicSongHandlers);
    return sRelicSongHandlers;
}

static void HandlerRelicSong(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 form;
    BattleHandlerChangeFormParam *param;

    mon = GetBattleMon(flow, monId);
    if (GetBattleMonSpecies(mon) == SPECIES_MELOETTA && BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        form = GetBattleMonStat(mon, BATTLEMON_FORM) == 0 ? 1 : 0;
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CHANGE_FORM, monId);
        param->monIndex = monId;
        param->form = form;
        BattleHandler_StringSetup(&param->string, 2, 0xde);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sForesightHandlers[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CONTINUE, HandlerForesight },
    { 0x5, HandlerBypassSubstitute },
};

static const BattleEventHandlerEntry *EventAddForesight(u32 *priority) {
    *priority = NELEMS(sForesightHandlers);
    return sForesightHandlers;
}

static void HandlerForesight(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        cont.raw = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION_PARAM);
        Condition_SetParam(&cont, 7);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION_PARAM, cont.raw);
    }
}

static const BattleEventHandlerEntry sMiracleEyeHandlers[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CONTINUE, HandlerMiracleEye },
    { 0x5, HandlerBypassSubstitute },
};

static const BattleEventHandlerEntry *EventAddMiracleEye(u32 *priority) {
    *priority = NELEMS(sMiracleEyeHandlers);
    return sMiracleEyeHandlers;
}

static void HandlerMiracleEye(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition cont;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        cont.raw = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION_PARAM);
        Condition_SetParam(&cont, 16);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION_PARAM, cont.raw);
    }
}

static const BattleEventHandlerEntry sGrowthHandlers[] = {
    { BATTLE_EVENT_MOVE_STAT_CHANGE_VALUE, HandlerGrowth },
};

static const BattleEventHandlerEntry *EventAddGrowth(u32 *priority) {
    *priority = NELEMS(sGrowthHandlers);
    return sGrowthHandlers;
}

static void HandlerGrowth(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    int volume;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && GetWeather(flow) == 1) {
        volume = BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT);
        if (volume == 1) {
            volume++;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_AMOUNT, volume);
    }
}

static const BattleEventHandlerEntry sFreezeShockHandlers[] = {
    { BATTLE_EVENT_CHARGE_START, HandlerFreezeShock },
};

static const BattleEventHandlerEntry *EventAddFreezeShock(u32 *priority) {
    *priority = NELEMS(sFreezeShockHandlers);
    return sFreezeShockHandlers;
}

static void HandlerFreezeShock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 message;
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        message = BattleEventItem_GetSubID(item) == MOVE_FREEZE_SHOCK ? 0x35f : 0x362;
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, message);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sFusionFlareHandlers[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerFusionFlare },
};

static const BattleEventHandlerEntry *EventAddFusionFlare(u32 *priority) {
    *priority = NELEMS(sFusionFlareHandlers);
    return sFusionFlareHandlers;
}

static void HandlerFusionFlare(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMoveRecord *moveRecord;
    u16 partner;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        moveRecord = BattleServerFlow_GetMoveRecord(flow);
        switch (BattleEventItem_GetSubID(item)) {
        case MOVE_FUSION_FLARE:
            partner = MOVE_FUSION_BOLT;
            break;
        case MOVE_FUSION_BOLT:
            partner = MOVE_FUSION_FLARE;
            break;
        default:
            partner = MOVE_NONE;
            break;
        }
        if (partner != MOVE_NONE && partner == BattleMoveRecord_GetSucceededMove(moveRecord, GetTurnCounter(flow))) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, 0x2000);
            SetMoveEffectIndex(flow, 1);
        }
    }
}

// Two pledge moves used together, and the effect of the combination
typedef struct PledgeCombo {
    u16 move1;
    u16 move2;
    u32 effect;
} PledgeCombo;

// The three pledge pairs and the side effect each leaves, which GetPledgeComboEffect returns
enum {
    PLEDGE_COMBO_NONE = 0,
    // Water Pledge and Fire Pledge: the rainbow
    PLEDGE_COMBO_RAINBOW = 1,
    // Grass Pledge and Fire Pledge: the sea of fire
    PLEDGE_COMBO_SEA_OF_FIRE = 2,
    // Water Pledge and Grass Pledge: the swamp
    PLEDGE_COMBO_SWAMP = 3,
};

// The side effect of a pledge pair that leaves none, a value that no SIDE_CONDITION_* takes
#define PLEDGE_SIDE_EFFECT_NONE 0xe

static u32 GetPledgeComboEffect(u16 move, u16 partnerMove) {
    static const PledgeCombo sPledgeCombos[] = {
        { MOVE_WATER_PLEDGE, MOVE_FIRE_PLEDGE, PLEDGE_COMBO_RAINBOW },
        { MOVE_GRASS_PLEDGE, MOVE_FIRE_PLEDGE, PLEDGE_COMBO_SEA_OF_FIRE },
        { MOVE_WATER_PLEDGE, MOVE_GRASS_PLEDGE, PLEDGE_COMBO_SWAMP },
    };
    u32 i;

    for (i = 0; i < NELEMS(sPledgeCombos); i++) {
        if ((move == sPledgeCombos[i].move1 && partnerMove == sPledgeCombos[i].move2) ||
            (partnerMove == sPledgeCombos[i].move1 && move == sPledgeCombos[i].move2)) {
            return sPledgeCombos[i].effect;
        }
    }
    return PLEDGE_COMBO_NONE;
}

static const BattleEventHandlerEntry sWaterPledgeHandlers[] = {
    { BATTLE_EVENT_REWRITE_MOVE_TYPE, HandlerWaterPledgeCheck },
    { 0x23, HandlerWaterPledgeDecide },
    { BATTLE_EVENT_CHECK_SAME_TYPE_BONUS, HandlerWaterPledgeTypeMatch },
    { BATTLE_EVENT_MOVE_BASE_POWER, HandlerWaterPledgePower },
    { BATTLE_EVENT_MOVE_EXECUTE_START, HandlerWaterPledgeChangeEffect },
    { 0x85, HandlerWaterPledgeFieldEffect },
};

static const BattleEventHandlerEntry *EventAddWaterPledge(u32 *priority) {
    *priority = NELEMS(sWaterPledgeHandlers);
    return sWaterPledgeHandlers;
}

static void HandlerWaterPledgeCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 partnerMove;
    u8 partnerId;
    u32 combo;
    u8 type;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleMon_GetComboMove(GetBattleMon(flow, monId), &partnerId, &partnerMove)) {
        combo = GetPledgeComboEffect(BattleEventItem_GetSubID(item), partnerMove);
        type = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE);
        if (combo != PLEDGE_COMBO_NONE) {
            work[1] = combo;
            work[0] = 1;
            work[2] = partnerId;
            switch (combo) {
            case PLEDGE_COMBO_RAINBOW:
                type = TYPE_WATER;
                break;
            case PLEDGE_COMBO_SEA_OF_FIRE:
                type = TYPE_FIRE;
                break;
            case PLEDGE_COMBO_SWAMP:
                type = TYPE_GRASS;
                break;
            }
            BattleEventVar_RewriteValue(BATTLE_EVAR_MOVE_TYPE, type);
        }
    }
}

static void HandlerWaterPledgeDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && work[0]) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 1, 0xbb);
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerWaterPledgeTypeMatch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && work[0]) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static void HandlerWaterPledgePower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && work[0]) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_POWER, 150);
    }
}

static void HandlerWaterPledgeChangeEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 move;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && work[0]) {
        move = MOVE_NONE;
        switch (work[1]) {
        case PLEDGE_COMBO_RAINBOW:
            move = MOVE_WATER_PLEDGE;
            break;
        case PLEDGE_COMBO_SEA_OF_FIRE:
            move = MOVE_FIRE_PLEDGE;
            break;
        case PLEDGE_COMBO_SWAMP:
            move = MOVE_GRASS_PLEDGE;
            break;
        }
        BattleEventVar_RewriteValue(BATTLE_EVAR_ANIM_MOVE, move);
    }
}

static void HandlerWaterPledgeFieldEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 effect;
    u8 side;
    u8 effectSide;
    u16 positionEffect;
    u16 message;
    u8 targetSide;
    u8 positionMonId;
    u8 pos;
    BattleHandlerAddSideEffectParam *param;
    BattleHandlerEffectAtPositionParam *positionParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && work[0]) {
        effect = PLEDGE_SIDE_EFFECT_NONE;
        side = GetSideFromMonID(monId);
        targetSide = GetSideFromMonID(BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1));
        positionEffect = 0;
        message = 0;
        positionMonId = BATTLE_MONID_NONE;
        switch (work[1]) {
        case PLEDGE_COMBO_RAINBOW:
            message = 0xa4;
            effectSide = side;
            effect = SIDE_CONDITION_RAINBOW;
            positionMonId = monId;
            positionEffect = BATTLE_VIEW_EFFECT_RAINBOW;
            break;
        case PLEDGE_COMBO_SEA_OF_FIRE:
            message = 0xa8;
            effectSide = targetSide;
            effect = SIDE_CONDITION_SEA_OF_FIRE;
            positionEffect = BATTLE_VIEW_EFFECT_SEA_OF_FIRE;
            positionMonId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
            break;
        case PLEDGE_COMBO_SWAMP:
            message = 0xac;
            effectSide = targetSide;
            effect = SIDE_CONDITION_SWAMP;
            positionEffect = BATTLE_VIEW_EFFECT_SWAMP;
            positionMonId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
            break;
        }
        if (effect != PLEDGE_SIDE_EFFECT_NONE) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_SIDE_EFFECT, monId);
            param->effect = effect;
            param->side = effectSide;
            param->cont = SetConditionTurns(4);
            BattleHandler_StringSetup(&param->string, 1, message);
            BattleHandler_AddArg(&param->string, effectSide);
            BattleHandler_PopWork(flow, param);

            if (positionMonId != BATTLE_POSITION_POKEMON_NO_MON) {
                pos = BattleServerFlow_GetPositionOfMon(flow, positionMonId);
                if (pos != BATTLE_POSITION_NONE) {
                    positionParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_EFFECT_AT_POSITION, monId);
                    positionParam->position1 = pos;
                    positionParam->pos2 = 6;
                    positionParam->effect = positionEffect;
                    BattleHandler_PopWork(flow, positionParam);
                }
            }
        }
    }
}
