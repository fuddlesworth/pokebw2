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
#include "constants/battle_view_effects.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "constants/types.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"

// One entry of the item lookup table at the end of the file: an item and the function that returns its handlers
typedef struct ItemEventAddEntry {
    u32 item;
    const BattleEventHandlerEntry *(*eventAdd)(u32 *numberHandlers);
} ItemEventAddEntry;

static BattleEventItem *ItemEvent_AddItemCore(BattleMon *mon, u16 itemId);
static BOOL ItemEvent_RollEffectChance(BattleServerFlow *flow, u8 chance);
static u32 CommonGetItemParam(BattleEventItem *item, u32 param);
static fx32 ItemAttackValueToRatio(BattleEventItem *item);
static void ItemEvent_PushRun(BattleEventItem *item, BattleServerFlow *flow, u8 monId);
static void HandlerCheriBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerCherryBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCheriBerry(u32 *numberHandlers);
static void HandlerChestoBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerChestoBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddChestoBerry(u32 *numberHandlers);
static void HandlerRawstBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerRawstBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRawstBerry(u32 *numberHandlers);
static void HandlerAspearBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerAspearBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAspearBerry(u32 *numberHandlers);
static void HandlerPersimBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPersimBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPersimBerry(u32 *numberHandlers);
static void HandlerPechaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPechaBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPechaBerry(u32 *numberHandlers);
static void HandlerLumBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerLumBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLumBerry(u32 *numberHandlers);
static void CommonStatusReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u32 condition);
static void CommonUseForStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u32 condition);
static BOOL CommonConditionCodeMatch(BattleServerFlow *flow, u8 monId, u32 condition);
static const BattleEventHandlerEntry *EventAddLeppaBerry(u32 *numberHandlers);
static void HandlerLeppaBerryMoveEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerLeppaBerryReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerLeppaBerryGet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerLeppaBerryPPUsed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerLeppaBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerLeppaBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static u8 CommonLeppaBerryLastMoveID(BattleServerFlow *flow, u8 monId);
static u8 CommonLeppaBerryEnableMoveID(BattleServerFlow *flow, u8 monId);
static BOOL HandlerLeppaBerryCommon(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, BOOL anyUsed);
static const BattleEventHandlerEntry *EventAddOranBerry(u32 *numberHandlers);
static void HandlerOranBerryReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerOranBerryMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerOranBerryCheckActivation(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerOranBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBerryJuice(u32 *numberHandlers);
static const BattleEventHandlerEntry *EventAddSitrusBerry(u32 *numberHandlers);
static void HandlerSitrusBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFigyBerry(u32 *numberHandlers);
static void HandlerFigyBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFigyBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWikiBerry(u32 *numberHandlers);
static void HandlerWikiBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWikiBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMagoBerry(u32 *numberHandlers);
static void HandlerMagoBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMagoBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAguavBerry(u32 *numberHandlers);
static void HandlerAguavBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerAguavBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddIapapaBerry(u32 *numberHandlers);
static void HandlerIapapaBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerIapapaBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerCommonPinchBerryReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerCommonPinchBerryMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerCommonPinchBerryCheckActivation(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonPinchBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u32 flavor);
static const BattleEventHandlerEntry *EventAddLiechiBerry(u32 *numberHandlers);
static void HandlerLiechiBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGanlonBerry(u32 *numberHandlers);
static void HandlerGanlonBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSalacBerry(u32 *numberHandlers);
static void HandlerSalacBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPetayaBerry(u32 *numberHandlers);
static void HandlerPetayaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddApicotBerry(u32 *numberHandlers);
static void HandlerApicotBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLansatBerry(u32 *numberHandlers);
static void HandlerLansatBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddStarfBerry(u32 *numberHandlers);
static void HandlerStarfBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonStatBoostBerry(BattleServerFlow *flow, u8 monId, u32 stat, s8 change);
static const BattleEventHandlerEntry *EventAddEnigmaBerry(u32 *numberHandlers);
static void HandlerEnigmaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerEnigmaBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddOccaBerry(u32 *numberHandlers);
static void HandlerOccaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPasshoBerry(u32 *numberHandlers);
static void HandlerPasshoBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWacanBerry(u32 *numberHandlers);
static void HandlerWacanBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRindoBerry(u32 *numberHandlers);
static void HandlerRindoBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddYacheBerry(u32 *numberHandlers);
static void HandlerYacheBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddChopleBerry(u32 *numberHandlers);
static void HandlerChopleBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddKebiaBerry(u32 *numberHandlers);
static void HandlerKebiaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddShucaBerry(u32 *numberHandlers);
static void HandlerShucaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCobaBerry(u32 *numberHandlers);
static void HandlerCobaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPayapaBerry(u32 *numberHandlers);
static void HandlerPayapaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTangaBerry(u32 *numberHandlers);
static void HandlerTangaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddChartiBerry(u32 *numberHandlers);
static void HandlerChartiBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddKasibBerry(u32 *numberHandlers);
static void HandlerKasibBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHabanBerry(u32 *numberHandlers);
static void HandlerHabanBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddColburBerry(u32 *numberHandlers);
static void HandlerColburBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBabiriBerry(u32 *numberHandlers);
static void HandlerBabiriBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddChilanBerry(u32 *numberHandlers);
static void HandlerChilanBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static BOOL CommonResistBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u8 type,
                              BOOL anyEffectiveness);
static void HandlerCommonResistBerryDamageAfter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPinchReactionCommon(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPinchReactionMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonDamageReact(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonDamageReactCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u32 ratio,
                                   BOOL checkContext);
static BOOL CommonDamageReactCheckContext(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u32 ratio);
static BOOL CommonDamageReactCheckCore(BattleServerFlow *flow, u8 monId, u32 ratio);
static const BattleEventHandlerEntry *EventAddCustapBerry(u32 *numberHandlers);
static void HandlerCustapBerryPriorityCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerCustapBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMicleBerry(u32 *numberHandlers);
static void HandlerMicleBerryReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMicleBerryActorProcEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMicleBerryActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMicleBerryMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMicleBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMicleBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddJabocaBerry(u32 *numberHandlers);
static void HandlerJabocaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRowapBerry(u32 *numberHandlers);
static void HandlerRowapBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonJabocaRowapBerryReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work,
                                           u32 category);
static void HandlerJabocaRowapBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWhiteHerb(u32 *numberHandlers);
static void HandlerWhiteHerbReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWhiteHerbActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWhiteHerbTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWhiteHerbUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWhiteHerbUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMentalHerb(u32 *numberHandlers);
static void HandlerMentalHerbReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMentalHerbUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerMentalHerbUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBrightPowder(u32 *numberHandlers);
static void HandlerBrightPowder(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMachoBrace(u32 *numberHandlers);
static void HandlerMachoBrace(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddQuickClaw(u32 *numberHandlers);
static void HandlerQuickClawPriorityCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerQuickClawUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLaggingTail(u32 *numberHandlers);
static void HandlerLaggingTail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddKingsRock(u32 *numberHandlers);
static void HandlerKingsRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerKingsRockUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRazorFang(u32 *numberHandlers);
static const BattleEventHandlerEntry *EventAddWideLens(u32 *numberHandlers);
static void HandlerWideLens(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddScopeLens(u32 *numberHandlers);
static void HandlerScopeLens(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLuckyPunch(u32 *numberHandlers);
static void HandlerLuckyPunch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddStick(u32 *numberHandlers);
static void HandlerStick(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddZoomLens(u32 *numberHandlers);
static void HandlerZoomLens(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLaxIncense(u32 *numberHandlers);
static void HandlerLaxIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMuscleBand(u32 *numberHandlers);
static void HandlerMuscleBand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWiseGlasses(u32 *numberHandlers);
static void HandlerWiseGlasses(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDeepSeaTooth(u32 *numberHandlers);
static void HandlerDeepSeaTooth(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDeepSeaScale(u32 *numberHandlers);
static void HandlerDeepSeaScale(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMetalPowder(u32 *numberHandlers);
static void HandlerMetalPowder(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddQuickPowder(u32 *numberHandlers);
static void HandlerQuickPowder(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSoulDew(u32 *numberHandlers);
static void HandlerSoulDewAttacker(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSoulDewDefender(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddThickClub(u32 *priority);
static void HandlerThickClub(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddChoiceBand(u32 *priority);
static void HandlerChoiceBandPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddChoiceSpecs(u32 *priority);
static void HandlerChoiceSpecsPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddChoiceScarf(u32 *priority);
static void HandlerChoiceScarf(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerChoiceItemCommonMoveLock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerChoiceItemCommonItemChange(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFocusSash(u32 *priority);
static void HandlerFocusSash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFocusSashUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFocusBand(u32 *priority);
static void HandlerFocusBandCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFocusBand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFocusBandUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddExpertBelt(u32 *priority);
static void HandlerExpertBelt(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLifeOrb(u32 *priority);
static void HandlerLifeOrbReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerLifeOrbPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMetronomeItem(u32 *priority);
static void HandlerMetronomeItem(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGripClaw(u32 *priority);
static void HandlerGripClaw(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddShellBell(u32 *priority);
static void HandlerShellBell(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLightClay(u32 *priority);
static void HandlerLightClay(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPowerHerb(u32 *priority);
static void HandlerPowerHerbCheckChargeSkip(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPowerHerbFixChargeSkip(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPowerHerbUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddLeftovers(u32 *priority);
static void HandlerLeftoversReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerLeftoversUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBlackSludge(u32 *priority);
static void HandlerBlackSludge(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDestinyKnot(u32 *priority);
static void HandlerDestinyKnot(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddStickyBarb(u32 *priority);
static void HandlerStickyBarbDamageReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerStickyBarbTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPowerBracer(u32 *priority);
static const BattleEventHandlerEntry *EventAddPowerBelt(u32 *priority);
static const BattleEventHandlerEntry *EventAddPowerLens(u32 *priority);
static const BattleEventHandlerEntry *EventAddPowerBand(u32 *priority);
static const BattleEventHandlerEntry *EventAddPowerAnklet(u32 *priority);
static const BattleEventHandlerEntry *EventAddPowerWeight(u32 *priority);
static void HandlerPowerItemCalculationSpeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFlamePlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddSplashPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddZapPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddMeadowPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddIciclePlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddFistPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddToxicPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddEarthPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddSkyPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddMindPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddInsectPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddStonePlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddSpookyPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddDracoPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddDreadPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddIronPlate(u32 *priority);
static const BattleEventHandlerEntry *EventAddBigRoot(u32 *priority);
static void HandlerPlate(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSmokeBall(u32 *priority);
static void HandlerSmokeBall(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSmokeBallMessage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAmuletCoin(u32 *priority);
static void HandlerAmuletCoin(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerAmuletCoinAfterRotation(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGriseousOrb(u32 *priority);
static void HandlerGriseousOrb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddIcyRock(u32 *priority);
static void HandlerIcyRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSmoothRock(u32 *priority);
static void HandlerSmoothRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHeatRock(u32 *priority);
static void HandlerHeatRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDampRock(u32 *priority);
static void HandlerDampRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonWeatherMoveIncreaseTurns(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u8 weather);
static const BattleEventHandlerEntry *EventAddLightBall(u32 *priority);
static void HandlerLightBall(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerLightBallUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddToxicOrb(u32 *priority);
static void HandlerToxicOrb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerToxicOrbUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFlameOrb(u32 *priority);
static void HandlerFlameOrb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFlameOrbUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSilverPowder(u32 *priority);
static void HandlerSilverPowder(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSoftSand(u32 *priority);
static void HandlerSoftSand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddHardStone(u32 *priority);
static void HandlerHardStone(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMiracleSeed(u32 *priority);
static void HandlerMiracleSeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBlackGlasses(u32 *priority);
static void HandlerBlackGlasses(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBlackBelt(u32 *priority);
static void HandlerBlackBelt(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMagnet(u32 *priority);
static void HandlerMagnet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMetalCoat(u32 *priority);
static void HandlerMetalCoat(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddMysticWater(u32 *priority);
static void HandlerMysticWater(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSharpBeak(u32 *priority);
static void HandlerSharpBeak(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPoisonBarb(u32 *priority);
static void HandlerPoisonBarb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPoisonBarbUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddNeverMeltIce(u32 *priority);
static void HandlerNeverMeltIce(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSpellTag(u32 *priority);
static void HandlerSpellTag(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddTwistedSpoon(u32 *priority);
static void HandlerTwistedSpoon(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCharcoal(u32 *priority);
static void HandlerCharcoal(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDragonFang(u32 *priority);
static void HandlerDragonFang(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSilkScarf(u32 *priority);
static void HandlerSilkScarf(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddOddIncense(u32 *priority);
static void HandlerOddIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRockIncense(u32 *priority);
static void HandlerRockIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWaveIncense(u32 *priority);
static void HandlerWaveIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSeaIncense(u32 *priority);
static void HandlerSeaIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRoseIncense(u32 *priority);
static void HandlerRoseIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonTypeBoostingItem(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u8 type);
static const BattleEventHandlerEntry *EventAddLustrousOrb(u32 *priority);
static void HandlerLustrousOrb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAdamantOrb(u32 *priority);
static void HandlerAdamantOrb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddIronBall(u32 *priority);
static void HandlerIronBallCalculationSpeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerIronBallCheckFly(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFloatStone(u32 *priority);
static void HandlerFloatStone(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddEviolite(u32 *priority);
static void HandlerEviolite(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRockyHelmet(u32 *priority);
static void HandlerRockyHelmet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAirBalloon(u32 *priority);
static void HandlerAirBalloonMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerAirBalloonCheckFlying(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerAirBalloonDamageReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRedCard(u32 *priority);
static void HandlerRedCard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRingTarget(u32 *priority);
static void HandlerRingTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBindingBand(u32 *priority);
static void HandlerBindingBand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddAbsorbBulb(u32 *priority);
static void HandlerAbsorbBulbDamageReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerAbsorbBulbUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddCellBattery(u32 *priority);
static void HandlerCellBatteryDamageReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerCellBatteryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddEjectButton(u32 *priority);
static void HandlerEjectButtonReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerEjectButtonUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFireGem(u32 *priority);
static void HandlerFireGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFireGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddWaterGem(u32 *priority);
static void HandlerWaterGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerWaterGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddElectricGem(u32 *priority);
static void HandlerElectricGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerElectricGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGrassGem(u32 *priority);
static void HandlerGrassGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerGrassGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddIceGem(u32 *priority);
static void HandlerIceGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerIceGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFightingGem(u32 *priority);
static void HandlerFightingGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFightingGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPoisonGem(u32 *priority);
static void HandlerPoisonGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPoisonGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGroundGem(u32 *priority);
static void HandlerGroundGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerGroundGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddFlyingGem(u32 *priority);
static void HandlerFlyingGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerFlyingGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddPsychicGem(u32 *priority);
static void HandlerPsychicGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerPsychicGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddBugGem(u32 *priority);
static void HandlerBugGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerBugGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddRockGem(u32 *priority);
static void HandlerRockGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerRockGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddGhostGem(u32 *priority);
static void HandlerGhostGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerGhostGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDragonGem(u32 *priority);
static void HandlerDragonGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerDragonGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddDarkGem(u32 *priority);
static void HandlerDarkGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerDarkGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddSteelGem(u32 *priority);
static void HandlerSteelGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerSteelGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static const BattleEventHandlerEntry *EventAddNormalGem(u32 *priority);
static void HandlerNormalGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void HandlerNormalGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
static void CommonGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u8 type);
static void CommonGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u8 type);
static void HandlerGemEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);

static const ItemEventAddEntry sItemEventAddTable[] = {
    { ITEM_CHERI_BERRY, EventAddCheriBerry },
    { ITEM_CHESTO_BERRY, EventAddChestoBerry },
    { ITEM_RAWST_BERRY, EventAddRawstBerry },
    { ITEM_ASPEAR_BERRY, EventAddAspearBerry },
    { ITEM_PERSIM_BERRY, EventAddPersimBerry },
    { ITEM_PECHA_BERRY, EventAddPechaBerry },
    { ITEM_LUM_BERRY, EventAddLumBerry },
    { ITEM_LEPPA_BERRY, EventAddLeppaBerry },
    { ITEM_ORAN_BERRY, EventAddOranBerry },
    { ITEM_BERRY_JUICE, EventAddBerryJuice },
    { ITEM_SITRUS_BERRY, EventAddSitrusBerry },
    { ITEM_FIGY_BERRY, EventAddFigyBerry },
    { ITEM_WIKI_BERRY, EventAddWikiBerry },
    { ITEM_MAGO_BERRY, EventAddMagoBerry },
    { ITEM_AGUAV_BERRY, EventAddAguavBerry },
    { ITEM_IAPAPA_BERRY, EventAddIapapaBerry },
    { ITEM_LIECHI_BERRY, EventAddLiechiBerry },
    { ITEM_GANLON_BERRY, EventAddGanlonBerry },
    { ITEM_SALAC_BERRY, EventAddSalacBerry },
    { ITEM_PETAYA_BERRY, EventAddPetayaBerry },
    { ITEM_APICOT_BERRY, EventAddApicotBerry },
    { ITEM_LANSAT_BERRY, EventAddLansatBerry },
    { ITEM_STARF_BERRY, EventAddStarfBerry },
    { ITEM_ENIGMA_BERRY, EventAddEnigmaBerry },
    { ITEM_OCCA_BERRY, EventAddOccaBerry },
    { ITEM_PASSHO_BERRY, EventAddPasshoBerry },
    { ITEM_WACAN_BERRY, EventAddWacanBerry },
    { ITEM_RINDO_BERRY, EventAddRindoBerry },
    { ITEM_YACHE_BERRY, EventAddYacheBerry },
    { ITEM_CHOPLE_BERRY, EventAddChopleBerry },
    { ITEM_KEBIA_BERRY, EventAddKebiaBerry },
    { ITEM_SHUCA_BERRY, EventAddShucaBerry },
    { ITEM_COBA_BERRY, EventAddCobaBerry },
    { ITEM_PAYAPA_BERRY, EventAddPayapaBerry },
    { ITEM_TANGA_BERRY, EventAddTangaBerry },
    { ITEM_CHARTI_BERRY, EventAddChartiBerry },
    { ITEM_KASIB_BERRY, EventAddKasibBerry },
    { ITEM_HABAN_BERRY, EventAddHabanBerry },
    { ITEM_COLBUR_BERRY, EventAddColburBerry },
    { ITEM_BABIRI_BERRY, EventAddBabiriBerry },
    { ITEM_CHILAN_BERRY, EventAddChilanBerry },
    { ITEM_CUSTAP_BERRY, EventAddCustapBerry },
    { ITEM_MICLE_BERRY, EventAddMicleBerry },
    { ITEM_JABOCA_BERRY, EventAddJabocaBerry },
    { ITEM_ROWAP_BERRY, EventAddRowapBerry },
    { ITEM_WHITE_HERB, EventAddWhiteHerb },
    { ITEM_MENTAL_HERB, EventAddMentalHerb },
    { ITEM_BRIGHT_POWDER, EventAddBrightPowder },
    { ITEM_MACHO_BRACE, EventAddMachoBrace },
    { ITEM_QUICK_CLAW, EventAddQuickClaw },
    { ITEM_LAGGING_TAIL, EventAddLaggingTail },
    { ITEM_FULL_INCENSE, EventAddLaggingTail },
    { ITEM_KINGS_ROCK, EventAddKingsRock },
    { ITEM_RAZOR_CLAW, EventAddScopeLens },
    { ITEM_WIDE_LENS, EventAddWideLens },
    { ITEM_SCOPE_LENS, EventAddScopeLens },
    { ITEM_ZOOM_LENS, EventAddZoomLens },
    { ITEM_LAX_INCENSE, EventAddLaxIncense },
    { ITEM_MUSCLE_BAND, EventAddMuscleBand },
    { ITEM_WISE_GLASSES, EventAddWiseGlasses },
    { ITEM_DEEP_SEA_TOOTH, EventAddDeepSeaTooth },
    { ITEM_DEEP_SEA_SCALE, EventAddDeepSeaScale },
    { ITEM_METAL_POWDER, EventAddMetalPowder },
    { ITEM_QUICK_POWDER, EventAddQuickPowder },
    { ITEM_LIGHT_BALL, EventAddLightBall },
    { ITEM_LUCKY_PUNCH, EventAddLuckyPunch },
    { ITEM_STICK, EventAddStick },
    { ITEM_SOUL_DEW, EventAddSoulDew },
    { ITEM_THICK_CLUB, EventAddThickClub },
    { ITEM_CHOICE_BAND, EventAddChoiceBand },
    { ITEM_BLACK_SLUDGE, EventAddBlackSludge },
    { ITEM_CHOICE_SPECS, EventAddChoiceSpecs },
    { ITEM_CHOICE_SCARF, EventAddChoiceScarf },
    { ITEM_SILVER_POWDER, EventAddSilverPowder },
    { ITEM_SOFT_SAND, EventAddSoftSand },
    { ITEM_HARD_STONE, EventAddHardStone },
    { ITEM_MIRACLE_SEED, EventAddMiracleSeed },
    { ITEM_BLACK_GLASSES, EventAddBlackGlasses },
    { ITEM_BLACK_BELT, EventAddBlackBelt },
    { ITEM_MAGNET, EventAddMagnet },
    { ITEM_METAL_COAT, EventAddMetalCoat },
    { ITEM_MYSTIC_WATER, EventAddMysticWater },
    { ITEM_SHARP_BEAK, EventAddSharpBeak },
    { ITEM_RAZOR_FANG, EventAddRazorFang },
    { ITEM_POISON_BARB, EventAddPoisonBarb },
    { ITEM_NEVER_MELT_ICE, EventAddNeverMeltIce },
    { ITEM_SPELL_TAG, EventAddSpellTag },
    { ITEM_TWISTED_SPOON, EventAddTwistedSpoon },
    { ITEM_CHARCOAL, EventAddCharcoal },
    { ITEM_DRAGON_FANG, EventAddDragonFang },
    { ITEM_SILK_SCARF, EventAddSilkScarf },
    { ITEM_ODD_INCENSE, EventAddOddIncense },
    { ITEM_ROCK_INCENSE, EventAddRockIncense },
    { ITEM_WAVE_INCENSE, EventAddWaveIncense },
    { ITEM_SEA_INCENSE, EventAddSeaIncense },
    { ITEM_ROSE_INCENSE, EventAddRoseIncense },
    { ITEM_FOCUS_SASH, EventAddFocusSash },
    { ITEM_FOCUS_BAND, EventAddFocusBand },
    { ITEM_EXPERT_BELT, EventAddExpertBelt },
    { ITEM_LIFE_ORB, EventAddLifeOrb },
    { ITEM_METRONOME, EventAddMetronomeItem },
    { ITEM_GRIP_CLAW, EventAddGripClaw },
    { ITEM_SHELL_BELL, EventAddShellBell },
    { ITEM_LIGHT_CLAY, EventAddLightClay },
    { ITEM_POWER_HERB, EventAddPowerHerb },
    { ITEM_LEFTOVERS, EventAddLeftovers },
    { ITEM_TOXIC_ORB, EventAddToxicOrb },
    { ITEM_FLAME_ORB, EventAddFlameOrb },
    { ITEM_LUSTROUS_ORB, EventAddLustrousOrb },
    { ITEM_ADAMANT_ORB, EventAddAdamantOrb },
    { ITEM_IRON_BALL, EventAddIronBall },
    { ITEM_DESTINY_KNOT, EventAddDestinyKnot },
    { ITEM_ICY_ROCK, EventAddIcyRock },
    { ITEM_SMOOTH_ROCK, EventAddSmoothRock },
    { ITEM_HEAT_ROCK, EventAddHeatRock },
    { ITEM_DAMP_ROCK, EventAddDampRock },
    { ITEM_STICKY_BARB, EventAddStickyBarb },
    { ITEM_POWER_BRACER, EventAddPowerBracer },
    { ITEM_POWER_BELT, EventAddPowerBelt },
    { ITEM_POWER_LENS, EventAddPowerLens },
    { ITEM_POWER_BAND, EventAddPowerBand },
    { ITEM_POWER_ANKLET, EventAddPowerAnklet },
    { ITEM_POWER_WEIGHT, EventAddPowerWeight },
    { ITEM_FLAME_PLATE, EventAddFlamePlate },
    { ITEM_SPLASH_PLATE, EventAddSplashPlate },
    { ITEM_ZAP_PLATE, EventAddZapPlate },
    { ITEM_MEADOW_PLATE, EventAddMeadowPlate },
    { ITEM_ICICLE_PLATE, EventAddIciclePlate },
    { ITEM_FIST_PLATE, EventAddFistPlate },
    { ITEM_TOXIC_PLATE, EventAddToxicPlate },
    { ITEM_EARTH_PLATE, EventAddEarthPlate },
    { ITEM_SKY_PLATE, EventAddSkyPlate },
    { ITEM_MIND_PLATE, EventAddMindPlate },
    { ITEM_INSECT_PLATE, EventAddInsectPlate },
    { ITEM_STONE_PLATE, EventAddStonePlate },
    { ITEM_SPOOKY_PLATE, EventAddSpookyPlate },
    { ITEM_DRACO_PLATE, EventAddDracoPlate },
    { ITEM_DREAD_PLATE, EventAddDreadPlate },
    { ITEM_IRON_PLATE, EventAddIronPlate },
    { ITEM_BIG_ROOT, EventAddBigRoot },
    { ITEM_SMOKE_BALL, EventAddSmokeBall },
    { ITEM_AMULET_COIN, EventAddAmuletCoin },
    { ITEM_LUCK_INCENSE, EventAddAmuletCoin },
    { ITEM_GRISEOUS_ORB, EventAddGriseousOrb },
    { ITEM_FLOAT_STONE, EventAddFloatStone },
    { ITEM_EVIOLITE, EventAddEviolite },
    { ITEM_ROCKY_HELMET, EventAddRockyHelmet },
    { ITEM_AIR_BALLOON, EventAddAirBalloon },
    { ITEM_RED_CARD, EventAddRedCard },
    { ITEM_RING_TARGET, EventAddRingTarget },
    { ITEM_BINDING_BAND, EventAddBindingBand },
    { ITEM_ABSORB_BULB, EventAddAbsorbBulb },
    { ITEM_CELL_BATTERY, EventAddCellBattery },
    { ITEM_EJECT_BUTTON, EventAddEjectButton },
    { ITEM_FIRE_GEM, EventAddFireGem },
    { ITEM_WATER_GEM, EventAddWaterGem },
    { ITEM_ELECTRIC_GEM, EventAddElectricGem },
    { ITEM_GRASS_GEM, EventAddGrassGem },
    { ITEM_ICE_GEM, EventAddIceGem },
    { ITEM_FIGHTING_GEM, EventAddFightingGem },
    { ITEM_POISON_GEM, EventAddPoisonGem },
    { ITEM_GROUND_GEM, EventAddGroundGem },
    { ITEM_FLYING_GEM, EventAddFlyingGem },
    { ITEM_PSYCHIC_GEM, EventAddPsychicGem },
    { ITEM_BUG_GEM, EventAddBugGem },
    { ITEM_ROCK_GEM, EventAddRockGem },
    { ITEM_GHOST_GEM, EventAddGhostGem },
    { ITEM_DRAGON_GEM, EventAddDragonGem },
    { ITEM_DARK_GEM, EventAddDarkGem },
    { ITEM_STEEL_GEM, EventAddSteelGem },
    { ITEM_NORMAL_GEM, EventAddNormalGem },
    { ITEM_NONE, NULL },
};

// Function names from swan.

static BattleEventItem *ItemEvent_AddItemCore(BattleMon *mon, u16 itemId) {
    u32 i;
    u16 subPriority;
    u8 monId;
    const BattleEventHandlerEntry *handlers;
    u32 numberHandlers;

    for (i = 0; i < 0xac; i++) {
        if (itemId == sItemEventAddTable[i].item) {
            subPriority = RawBattleMonStat(mon, BATTLEMON_SPEED);
            monId = GetMonID(mon);
            handlers = sItemEventAddTable[i].eventAdd(&numberHandlers);
            return BattleEvent_AddItem(BATTLE_EVENT_FACTOR_ITEM, itemId, 6, subPriority, monId, handlers,
                                       numberHandlers);
        }
    }
    return NULL;
}

void ItemEvent_RemoveItem(BattleMon *mon) {
    BattleEventItem *item;
    BattleEventItem *next;

    item = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_ITEM, GetMonID(mon));
    while (item != NULL) {
        next = BattleEvent_GetNextItem(item);
        if (BattleEventItem_GetWorkValue(item, 6) == 0) {
            BattleEventItem_Remove(item);
        }
        item = next;
    }
}

BattleEventItem *ItemEvent_AddItem(BattleMon *mon) {
    u32 itemId;

    itemId = GetBattleMonHeldItem(mon);
    if (itemId != 0) {
        return ItemEvent_AddItemCore(mon, itemId);
    }
    return NULL;
}

BattleEventItem *ItemEvent_TempAdd(BattleMon *mon, u16 itemId) {
    BattleEventItem *item;

    if (itemId != 0) {
        item = ItemEvent_AddItemCore(mon, itemId);
        if (item != NULL) {
            BattleEventItem_SetTempItemFlag(item);
            BattleEventItem_SetWorkValue(item, 6, 1);
            return item;
        }
    }
    return NULL;
}

void ItemEvent_TempRemove(BattleEventItem *temp) {
    BattleEventItem_Remove(temp);
}

void ItemEvent_ItemRotationSleep(BattleMon *mon) {
    BattleEvent_ItemRotationSleep(GetMonID(mon), BATTLE_EVENT_FACTOR_ITEM);
}

void ItemEvent_ItemRotationWake(BattleMon *mon) {
    if (!BattleEvent_ItemRotationWake(GetMonID(mon), BATTLE_EVENT_FACTOR_ITEM)) {
        ItemEvent_AddItem(mon);
    }
}

static BOOL ItemEvent_RollEffectChance(BattleServerFlow *flow, u8 chance) {
    if (RollEffectChance(chance)) {
        return TRUE;
    }
    if (BattleServerFlow_CheckDebugFlag(flow, 2)) {
        return TRUE;
    }
    return FALSE;
}

static u32 CommonGetItemParam(BattleEventItem *item, u32 param) {
    return ItemGetParam(BattleEventItem_GetSubID(item), param);
}

static fx32 ItemAttackValueToRatio(BattleEventItem *item) {
    s32 value;

    value = CommonGetItemParam(item, 2) + 100;
    return FX32_CONST(value) / 100;
}

static void ItemEvent_PushRun(BattleEventItem *item, BattleServerFlow *flow, u8 monId) {
    BattleEventItem_SetRecallEnable(item);
    BattleHandler_PushRun(flow, BATTLE_HANDLER_USE_HELD_ITEM, monId);
}

static void HandlerCheriBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatusReaction(item, flow, monId, 1);
}

static void HandlerCherryBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonUseForStatus(item, flow, monId, 1);
}

static const BattleEventHandlerEntry sHandlersCheriBerry[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerCheriBerry },         { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerCheriBerry },
    { BATTLE_EVENT_ACTION_END, HandlerCheriBerry },        { BATTLE_EVENT_USE_ITEM, HandlerCherryBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerCherryBerryUse },
};

static const BattleEventHandlerEntry *EventAddCheriBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersCheriBerry);
    return sHandlersCheriBerry;
}

static void HandlerChestoBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatusReaction(item, flow, monId, 2);
}

static void HandlerChestoBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonUseForStatus(item, flow, monId, 2);
}

static const BattleEventHandlerEntry sHandlersChestoBerry[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerChestoBerry },        { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerChestoBerry },
    { BATTLE_EVENT_ACTION_END, HandlerChestoBerry },       { BATTLE_EVENT_USE_ITEM, HandlerChestoBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerChestoBerryUse },
};

static const BattleEventHandlerEntry *EventAddChestoBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersChestoBerry);
    return sHandlersChestoBerry;
}

static void HandlerRawstBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatusReaction(item, flow, monId, 4);
}

static void HandlerRawstBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonUseForStatus(item, flow, monId, 4);
}

static const BattleEventHandlerEntry sHandlersRawstBerry[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerRawstBerry },        { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerRawstBerry },
    { BATTLE_EVENT_ACTION_END, HandlerRawstBerry },       { BATTLE_EVENT_USE_ITEM, HandlerRawstBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerRawstBerryUse },
};

static const BattleEventHandlerEntry *EventAddRawstBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersRawstBerry);
    return sHandlersRawstBerry;
}

static void HandlerAspearBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatusReaction(item, flow, monId, 3);
}

static void HandlerAspearBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonUseForStatus(item, flow, monId, 3);
}

static const BattleEventHandlerEntry sHandlersAspearBerry[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerAspearBerry },        { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerAspearBerry },
    { BATTLE_EVENT_ACTION_END, HandlerAspearBerry },       { BATTLE_EVENT_USE_ITEM, HandlerAspearBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerAspearBerryUse },
};

static const BattleEventHandlerEntry *EventAddAspearBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersAspearBerry);
    return sHandlersAspearBerry;
}

static void HandlerPersimBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatusReaction(item, flow, monId, 6);
}

static void HandlerPersimBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonUseForStatus(item, flow, monId, 6);
}

static const BattleEventHandlerEntry sHandlersPersimBerry[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerPersimBerry },        { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerPersimBerry },
    { BATTLE_EVENT_ACTION_END, HandlerPersimBerry },       { BATTLE_EVENT_USE_ITEM, HandlerPersimBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerPersimBerryUse },
};

static const BattleEventHandlerEntry *EventAddPersimBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersPersimBerry);
    return sHandlersPersimBerry;
}

static void HandlerPechaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatusReaction(item, flow, monId, 5);
}

static void HandlerPechaBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonUseForStatus(item, flow, monId, 5);
}

static const BattleEventHandlerEntry sHandlersPechaBerry[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerPechaBerry },        { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerPechaBerry },
    { BATTLE_EVENT_ACTION_END, HandlerPechaBerry },       { BATTLE_EVENT_USE_ITEM, HandlerPechaBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerPechaBerryUse },
};

static const BattleEventHandlerEntry *EventAddPechaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersPechaBerry);
    return sHandlersPechaBerry;
}

static void HandlerLumBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatusReaction(item, flow, monId, 0x25);
}

static void HandlerLumBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonUseForStatus(item, flow, monId, 0x25);
}

static const BattleEventHandlerEntry sHandlersLumBerry[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerLumBerry },        { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerLumBerry },
    { BATTLE_EVENT_ACTION_END, HandlerLumBerry },       { BATTLE_EVENT_USE_ITEM, HandlerLumBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerLumBerryUse },
};

static const BattleEventHandlerEntry *EventAddLumBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersLumBerry);
    return sHandlersLumBerry;
}

static void CommonStatusReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u32 condition) {
    s32 context;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (!BattleEventVar_GetValueIfExist(BATTLE_EVAR_ITEM_REACTION, &context) || context == 3 || context == 0) {
            if (CommonConditionCodeMatch(flow, monId, condition)) {
                ItemEvent_PushRun(item, flow, monId);
            }
        }
    }
}

static void CommonUseForStatus(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u32 condition) {
    BattleHandlerCureConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && CommonConditionCodeMatch(flow, monId, condition)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
        param->condition = condition;
        param->count = 1;
        param->monIds[0] = monId;
        BattleHandler_PopWork(flow, param);
    }
}

static BOOL CommonConditionCodeMatch(BattleServerFlow *flow, u8 monId, u32 condition) {
    BattleMon *mon;

    mon = GetBattleMon(flow, monId);
    switch (condition) {
    case 0x25:
        if (GetBattleMonStatus(mon) != 0 || CheckCondition(mon, CONDITION_CONFUSION)) {
            return TRUE;
        }
        break;
    case 0x24:
        if (GetBattleMonStatus(mon) != 0) {
            return TRUE;
        }
        return FALSE;
    case 0x26:
        if (BattleCalculation_FindMentalHerbCondition(mon)) {
            return TRUE;
        }
        return FALSE;
    default:
        return CheckCondition(mon, condition);
    }
    return FALSE;
}

static const BattleEventHandlerEntry sHandlersLeppaBerry[] = {
    { BATTLE_EVENT_MOVE_SEQUENCE_END, HandlerLeppaBerryMoveEnd },
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerLeppaBerryReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerLeppaBerryGet },
    { BATTLE_EVENT_ITEM_SET_FIXED, HandlerLeppaBerryGet },
    { BATTLE_EVENT_DECREMENT_PP, HandlerLeppaBerryPPUsed },
    { BATTLE_EVENT_USE_ITEM, HandlerLeppaBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerLeppaBerryUseTemp },
};

static const BattleEventHandlerEntry *EventAddLeppaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersLeppaBerry);
    return sHandlersLeppaBerry;
}

static void HandlerLeppaBerryMoveEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (CommonLeppaBerryLastMoveID(flow, monId) != 4) {
            ItemEvent_PushRun(item, flow, monId);
        }
    }
}

static void HandlerLeppaBerryReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 context;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        context = BattleEventVar_GetValue(BATTLE_EVAR_ITEM_REACTION);
        if (context == 2 || context == 0) {
            if (CommonLeppaBerryEnableMoveID(flow, monId) != 4) {
                ItemEvent_PushRun(item, flow, monId);
            }
        }
    }
}

static void HandlerLeppaBerryGet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (CommonLeppaBerryEnableMoveID(flow, monId) != 4) {
            ItemEvent_PushRun(item, flow, monId);
        }
    }
}

static void HandlerLeppaBerryPPUsed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (CommonLeppaBerryLastMoveID(flow, monId) != 4) {
            BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
        }
    }
}

static void HandlerLeppaBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        HandlerLeppaBerryCommon(item, flow, monId, work, FALSE);
    }
}

static void HandlerLeppaBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[6] != 0) {
        HandlerLeppaBerryCommon(item, flow, monId, work, TRUE);
    }
}

static u8 CommonLeppaBerryLastMoveID(BattleServerFlow *flow, u8 monId) {
    BattleMon *mon;
    u8 moveIndex;

    mon = GetBattleMon(flow, monId);
    moveIndex = BattleMon_FindMoveSlot(mon, GetPreviousMoveUsed(mon));
    if (moveIndex != 4 && GetMovePP(mon, moveIndex) == 0) {
        return moveIndex;
    }
    return 4;
}

static u8 CommonLeppaBerryEnableMoveID(BattleServerFlow *flow, u8 monId) {
    BattleMon *mon;
    u32 count;
    u32 i;

    mon = GetBattleMon(flow, monId);
    count = GetBattleMonMoveCount(mon);
    for (i = 0; i < count; i++) {
        if (GetMovePP(mon, i) == 0) {
            return i;
        }
    }
    return 4;
}

static BOOL HandlerLeppaBerryCommon(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, BOOL anyUsed) {
    BattleMon *mon;
    BattleHandlerPPParam *param;
    u32 count;
    u8 moveIndex;
    u32 i;

    mon = GetBattleMon(flow, monId);
    moveIndex = CommonLeppaBerryLastMoveID(flow, monId);
    if (moveIndex == 4) {
        moveIndex = CommonLeppaBerryEnableMoveID(flow, monId);
        if (moveIndex == 4 && anyUsed) {
            count = GetBattleMonMoveCount(mon);
            for (i = 0; i < count; i++) {
                if (GetMovePPUsed(mon, i) != 0) {
                    moveIndex = i;
                    break;
                }
            }
        }
    }
    if (moveIndex != 4) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_PP, monId);
        param->amount = 10;
        param->monIndex = monId;
        param->moveIndex = moveIndex;
        param->currentMoves = 1;
        BattleHandler_StringSetup(&param->string, 2, 0x38f);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_AddArg(&param->string, MoveGetID(mon, moveIndex));
        BattleHandler_PopWork(flow, param);
        return TRUE;
    }
    return FALSE;
}

static const BattleEventHandlerEntry sHandlersOranBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerOranBerryReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerOranBerryMemberIn },
    { BATTLE_EVENT_ROTATION_IN, HandlerOranBerryCheckActivation },
    { BATTLE_EVENT_USE_ITEM, HandlerOranBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerOranBerryUse },
};

static const BattleEventHandlerEntry *EventAddOranBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersOranBerry);
    return sHandlersOranBerry;
}

static void HandlerOranBerryReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (!CheckCondition(GetBattleMon(flow, monId), 0xf)) {
        CommonDamageReactCheck(item, flow, monId, 2, TRUE);
    }
}

static void HandlerOranBerryMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (!CheckCondition(GetBattleMon(flow, monId), 0xf)) {
        CommonDamageReactCheck(item, flow, monId, 2, FALSE);
    }
}

static void HandlerOranBerryCheckActivation(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (!CheckCondition(GetBattleMon(flow, monId), 0xf) && CommonDamageReactCheckCore(flow, monId, 2)) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerOranBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerRecoverHPParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
        param->targetIndex = monId;
        param->amount = CommonGetItemParam(item, 2);
        BattleHandler_StringSetup(&param->string, 2, 0x38c);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersBerryJuice[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerOranBerryReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerOranBerryMemberIn },
    { BATTLE_EVENT_ROTATION_IN, HandlerOranBerryCheckActivation },
    { BATTLE_EVENT_USE_ITEM, HandlerOranBerryUse },
};

static const BattleEventHandlerEntry *EventAddBerryJuice(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersBerryJuice);
    return sHandlersBerryJuice;
}

static const BattleEventHandlerEntry sHandlersSitrusBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerOranBerryReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerOranBerryMemberIn },
    { BATTLE_EVENT_ROTATION_IN, HandlerOranBerryCheckActivation },
    { BATTLE_EVENT_USE_ITEM, HandlerSitrusBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerSitrusBerryUse },
};

static const BattleEventHandlerEntry *EventAddSitrusBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSitrusBerry);
    return sHandlersSitrusBerry;
}

static void HandlerSitrusBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerRecoverHPParam *param;
    u32 maxHp;
    u8 ratio;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        maxHp = GetBattleMonStat(GetBattleMon(flow, monId), BATTLEMON_MAX_HP);
        ratio = CommonGetItemParam(item, 2);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
        param->targetIndex = monId;
        param->amount = maxHp * ratio / 100;
        BattleHandler_StringSetup(&param->string, 2, 0x38c);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersFigyBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerCommonPinchBerryReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerCommonPinchBerryMemberIn },
    { BATTLE_EVENT_ROTATION_IN, HandlerCommonPinchBerryCheckActivation },
    { BATTLE_EVENT_USE_ITEM, HandlerFigyBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerFigyBerryUseTemp },
};

static const BattleEventHandlerEntry *EventAddFigyBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersFigyBerry);
    return sHandlersFigyBerry;
}

static void HandlerFigyBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonPinchBerry(item, flow, monId, work, 0);
}

static void HandlerFigyBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[6] != 0) {
        CommonPinchBerry(item, flow, monId, work, 0);
    }
}

static const BattleEventHandlerEntry sHandlersWikiBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerCommonPinchBerryReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerCommonPinchBerryMemberIn },
    { BATTLE_EVENT_ROTATION_IN, HandlerCommonPinchBerryCheckActivation },
    { BATTLE_EVENT_USE_ITEM, HandlerWikiBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerWikiBerryUseTemp },
};

static const BattleEventHandlerEntry *EventAddWikiBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersWikiBerry);
    return sHandlersWikiBerry;
}

static void HandlerWikiBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonPinchBerry(item, flow, monId, work, 1);
}

static void HandlerWikiBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[6] != 0) {
        CommonPinchBerry(item, flow, monId, work, 1);
    }
}

static const BattleEventHandlerEntry sHandlersMagoBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerCommonPinchBerryReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerCommonPinchBerryMemberIn },
    { BATTLE_EVENT_ROTATION_IN, HandlerCommonPinchBerryCheckActivation },
    { BATTLE_EVENT_USE_ITEM, HandlerMagoBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerMagoBerryUseTemp },
};

static const BattleEventHandlerEntry *EventAddMagoBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersMagoBerry);
    return sHandlersMagoBerry;
}

static void HandlerMagoBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonPinchBerry(item, flow, monId, work, 2);
}

static void HandlerMagoBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[6] != 0) {
        CommonPinchBerry(item, flow, monId, work, 2);
    }
}

static const BattleEventHandlerEntry sHandlersAguavBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerCommonPinchBerryReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerCommonPinchBerryMemberIn },
    { BATTLE_EVENT_ROTATION_IN, HandlerCommonPinchBerryCheckActivation },
    { BATTLE_EVENT_USE_ITEM, HandlerAguavBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerAguavBerryUseTemp },
};

static const BattleEventHandlerEntry *EventAddAguavBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersAguavBerry);
    return sHandlersAguavBerry;
}

static void HandlerAguavBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonPinchBerry(item, flow, monId, work, 3);
}

static void HandlerAguavBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[6] != 0) {
        CommonPinchBerry(item, flow, monId, work, 3);
    }
}

static const BattleEventHandlerEntry sHandlersIapapaBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerCommonPinchBerryReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerCommonPinchBerryMemberIn },
    { BATTLE_EVENT_ROTATION_IN, HandlerCommonPinchBerryCheckActivation },
    { BATTLE_EVENT_USE_ITEM, HandlerIapapaBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerIapapaBerryUseTemp },
};

static const BattleEventHandlerEntry *EventAddIapapaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersIapapaBerry);
    return sHandlersIapapaBerry;
}

static void HandlerIapapaBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonPinchBerry(item, flow, monId, work, 4);
}

static void HandlerIapapaBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[6] != 0) {
        CommonPinchBerry(item, flow, monId, work, 4);
    }
}

static void HandlerCommonPinchBerryReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[0] == 0 && !CheckCondition(GetBattleMon(flow, monId), 0xf)) {
        CommonDamageReactCheck(item, flow, monId, 2, TRUE);
    }
}

static void HandlerCommonPinchBerryMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[0] == 0 && !CheckCondition(GetBattleMon(flow, monId), 0xf)) {
        CommonDamageReactCheck(item, flow, monId, 2, FALSE);
    }
}

static void HandlerCommonPinchBerryCheckActivation(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[0] == 0 && !CheckCondition(GetBattleMon(flow, monId), 0xf) && CommonDamageReactCheckCore(flow, monId, 2)) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void CommonPinchBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u32 flavor) {
    BattleMon *mon;
    BattleHandlerRecoverHPParam *param;
    BattleHandlerAddConditionParam *confuse;

    if (work[0] == 0 && BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
        param->targetIndex = monId;
        param->amount = DivideMaxHPZeroCheck(mon, CommonGetItemParam(item, 2));
        BattleHandler_StringSetup(&param->string, 2, 0x38c);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
        if (doesNatureAffectStat(GetSrcData(mon), flavor) == -1) {
            confuse = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            confuse->targetIndex = monId;
            confuse->condition = 6;
            BattleCalculation_MakeDefaultCondition(6, mon, &confuse->value);
            BattleHandler_PopWork(flow, confuse);
        }
        work[0] = 1;
    }
}

static const BattleEventHandlerEntry sHandlersLiechiBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerPinchReactionCommon },
    { BATTLE_EVENT_MEMBER_IN, HandlerPinchReactionMemberIn },
    { BATTLE_EVENT_ROTATION_IN, CommonDamageReact },
    { BATTLE_EVENT_USE_ITEM, HandlerLiechiBerry },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerLiechiBerry },
};

static const BattleEventHandlerEntry *EventAddLiechiBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersLiechiBerry);
    return sHandlersLiechiBerry;
}

static void HandlerLiechiBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatBoostBerry(flow, monId, 1, 1);
}

static const BattleEventHandlerEntry sHandlersGanlonBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerPinchReactionCommon },
    { BATTLE_EVENT_MEMBER_IN, HandlerPinchReactionMemberIn },
    { BATTLE_EVENT_ROTATION_IN, CommonDamageReact },
    { BATTLE_EVENT_USE_ITEM, HandlerGanlonBerry },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerGanlonBerry },
};

static const BattleEventHandlerEntry *EventAddGanlonBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersGanlonBerry);
    return sHandlersGanlonBerry;
}

static void HandlerGanlonBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatBoostBerry(flow, monId, 2, 1);
}

static const BattleEventHandlerEntry sHandlersSalacBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerPinchReactionCommon },
    { BATTLE_EVENT_MEMBER_IN, HandlerPinchReactionMemberIn },
    { BATTLE_EVENT_ROTATION_IN, CommonDamageReact },
    { BATTLE_EVENT_USE_ITEM, HandlerSalacBerry },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerSalacBerry },
};

static const BattleEventHandlerEntry *EventAddSalacBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSalacBerry);
    return sHandlersSalacBerry;
}

static void HandlerSalacBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatBoostBerry(flow, monId, 5, 1);
}

static const BattleEventHandlerEntry sHandlersPetayaBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerPinchReactionCommon },
    { BATTLE_EVENT_MEMBER_IN, HandlerPinchReactionMemberIn },
    { BATTLE_EVENT_ROTATION_IN, CommonDamageReact },
    { BATTLE_EVENT_USE_ITEM, HandlerPetayaBerry },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerPetayaBerry },
};

static const BattleEventHandlerEntry *EventAddPetayaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersPetayaBerry);
    return sHandlersPetayaBerry;
}

static void HandlerPetayaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatBoostBerry(flow, monId, 3, 1);
}

static const BattleEventHandlerEntry sHandlersApicotBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerPinchReactionCommon },
    { BATTLE_EVENT_MEMBER_IN, HandlerPinchReactionMemberIn },
    { BATTLE_EVENT_ROTATION_IN, CommonDamageReact },
    { BATTLE_EVENT_USE_ITEM, HandlerApicotBerry },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerApicotBerry },
};

static const BattleEventHandlerEntry *EventAddApicotBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersApicotBerry);
    return sHandlersApicotBerry;
}

static void HandlerApicotBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonStatBoostBerry(flow, monId, 4, 1);
}

static const BattleEventHandlerEntry sHandlersLansatBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerPinchReactionCommon },
    { BATTLE_EVENT_MEMBER_IN, HandlerPinchReactionMemberIn },
    { BATTLE_EVENT_ROTATION_IN, CommonDamageReact },
    { BATTLE_EVENT_USE_ITEM, HandlerLansatBerry },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerLansatBerry },
};

static const BattleEventHandlerEntry *EventAddLansatBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersLansatBerry);
    return sHandlersLansatBerry;
}

static void HandlerLansatBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlagParam *flag;
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId &&
        !GetAdditionalConditionFlag(GetBattleMon(flow, monId), 9)) {
        flag = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_CONTINUE_FLAG, monId);
        flag->monIndex = monId;
        flag->flag = 9;
        BattleHandler_PopWork(flow, flag);
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0x3e9);
        BattleHandler_AddArg(&message->string, monId);
        BattleHandler_AddArg(&message->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, message);
    }
}

static const BattleEventHandlerEntry sHandlersStarfBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerPinchReactionCommon },
    { BATTLE_EVENT_MEMBER_IN, HandlerPinchReactionMemberIn },
    { BATTLE_EVENT_ROTATION_IN, CommonDamageReact },
    { BATTLE_EVENT_USE_ITEM, HandlerStarfBerry },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerStarfBerry },
};

static const BattleEventHandlerEntry *EventAddStarfBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersStarfBerry);
    return sHandlersStarfBerry;
}

static const u8 sStarfBerryStats[] = { 1, 2, 3, 4, 5 };

static void HandlerStarfBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 *stats;
    u32 i;
    u32 count;
    u8 stat;

    mon = GetBattleMon(flow, monId);
    stats = BattleServerFlow_GetHandlerWork(flow, 5);
    for (i = 0, count = 0; i < 5; i++) {
        stat = sStarfBerryStats[i];
        if (IsStatChangeValid(mon, stat, 1)) {
            stats[count++] = stat;
        }
    }
    if (count != 0) {
        CommonStatBoostBerry(flow, monId, stats[BattleRandom(count)], 2);
    }
}

static void CommonStatBoostBerry(BattleServerFlow *flow, u8 monId, u32 stat, s8 change) {
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->stat = stat;
        param->change = change;
        param->count = 1;
        param->monIds[0] = monId;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersEnigmaBerry[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerEnigmaBerry },
    { BATTLE_EVENT_USE_ITEM, HandlerEnigmaBerryUse },
};

static const BattleEventHandlerEntry *EventAddEnigmaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersEnigmaBerry);
    return sHandlersEnigmaBerry;
}

static void HandlerEnigmaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 &&
        (s32)BattleEventVar_GetValue(BATTLE_EVAR_EFFECTIVENESS) > 3 &&
        !CheckCondition(GetBattleMon(flow, monId), 0xf)) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerEnigmaBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 ratio;
    BattleHandlerRecoverHPParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        ratio = CommonGetItemParam(item, 2);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
        param->targetIndex = monId;
        param->amount = DivideMaxHPZeroCheck(mon, ratio);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersOccaBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerOccaBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddOccaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersOccaBerry);
    return sHandlersOccaBerry;
}

static void HandlerOccaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 9, FALSE);
}

static const BattleEventHandlerEntry sHandlersPasshoBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerPasshoBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddPasshoBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersPasshoBerry);
    return sHandlersPasshoBerry;
}

static void HandlerPasshoBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 10, FALSE);
}

static const BattleEventHandlerEntry sHandlersWacanBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerWacanBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddWacanBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersWacanBerry);
    return sHandlersWacanBerry;
}

static void HandlerWacanBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 12, FALSE);
}

static const BattleEventHandlerEntry sHandlersRindoBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerRindoBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddRindoBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersRindoBerry);
    return sHandlersRindoBerry;
}

static void HandlerRindoBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 11, FALSE);
}

static const BattleEventHandlerEntry sHandlersYacheBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerYacheBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddYacheBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersYacheBerry);
    return sHandlersYacheBerry;
}

static void HandlerYacheBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 14, FALSE);
}

static const BattleEventHandlerEntry sHandlersChopleBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerChopleBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddChopleBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersChopleBerry);
    return sHandlersChopleBerry;
}

static void HandlerChopleBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 1, FALSE);
}

static const BattleEventHandlerEntry sHandlersKebiaBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerKebiaBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddKebiaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersKebiaBerry);
    return sHandlersKebiaBerry;
}

static void HandlerKebiaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 3, FALSE);
}

static const BattleEventHandlerEntry sHandlersShucaBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerShucaBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddShucaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersShucaBerry);
    return sHandlersShucaBerry;
}

static void HandlerShucaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 4, FALSE);
}

static const BattleEventHandlerEntry sHandlersCobaBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerCobaBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddCobaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersCobaBerry);
    return sHandlersCobaBerry;
}

static void HandlerCobaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 2, FALSE);
}

static const BattleEventHandlerEntry sHandlersPayapaBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerPayapaBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddPayapaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersPayapaBerry);
    return sHandlersPayapaBerry;
}

static void HandlerPayapaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 13, FALSE);
}

static const BattleEventHandlerEntry sHandlersTangaBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerTangaBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddTangaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersTangaBerry);
    return sHandlersTangaBerry;
}

static void HandlerTangaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 6, FALSE);
}

static const BattleEventHandlerEntry sHandlersChartiBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerChartiBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddChartiBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersChartiBerry);
    return sHandlersChartiBerry;
}

static void HandlerChartiBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 5, FALSE);
}

static const BattleEventHandlerEntry sHandlersKasibBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerKasibBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddKasibBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersKasibBerry);
    return sHandlersKasibBerry;
}

static void HandlerKasibBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 7, FALSE);
}

static const BattleEventHandlerEntry sHandlersHabanBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerHabanBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddHabanBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersHabanBerry);
    return sHandlersHabanBerry;
}

static void HandlerHabanBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 15, FALSE);
}

static const BattleEventHandlerEntry sHandlersColburBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerColburBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddColburBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersColburBerry);
    return sHandlersColburBerry;
}

static void HandlerColburBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 16, FALSE);
}

static const BattleEventHandlerEntry sHandlersBabiriBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerBabiriBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddBabiriBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersBabiriBerry);
    return sHandlersBabiriBerry;
}

static void HandlerBabiriBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 8, FALSE);
}

static const BattleEventHandlerEntry sHandlersChilanBerry[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerChilanBerry },
    { BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY, HandlerCommonResistBerryDamageAfter },
};

static const BattleEventHandlerEntry *EventAddChilanBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersChilanBerry);
    return sHandlersChilanBerry;
}

static void HandlerChilanBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonResistBerry(item, flow, monId, work, 0, TRUE);
}

static BOOL CommonResistBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u8 type,
                              BOOL anyEffectiveness) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == type) {
        if (anyEffectiveness || (s32)BattleEventVar_GetValue(BATTLE_EVAR_EFFECTIVENESS) > 3) {
            if (!IsSubstituteActive(GetBattleMon(flow, monId))) {
                BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.5));
                if (!BattleServerFlow_IsSimulating(flow)) {
                    work[0] = 1;
                }
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void HandlerCommonResistBerryDamageAfter(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerConsumeItemParam *param;

    if (work[0] != 0 && IsEventTargetMon(monId)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CONSUME_ITEM, monId);
        BattleHandler_StringSetup(&param->string, 2, 0xdb);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerPinchReactionCommon(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        CommonDamageReactCheck(item, flow, monId, CommonGetItemParam(item, 2), TRUE);
    }
}

static void HandlerPinchReactionMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        CommonDamageReactCheck(item, flow, monId, CommonGetItemParam(item, 2), FALSE);
    }
}

static void CommonDamageReact(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;

    mon = GetBattleMon(flow, monId);
    if (CommonDamageReactCheckCore(flow, monId, CommonGetItemParam(item, 2))) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void CommonDamageReactCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u32 ratio,
                                   BOOL checkContext) {
    BOOL react;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        if (checkContext) {
            react = CommonDamageReactCheckContext(item, flow, monId, ratio);
        } else {
            react = CommonDamageReactCheckCore(flow, monId, ratio);
        }
        if (react) {
            ItemEvent_PushRun(item, flow, monId);
        }
    }
}

static BOOL CommonDamageReactCheckContext(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u32 ratio) {
    u8 context;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        context = BattleEventVar_GetValue(BATTLE_EVAR_ITEM_REACTION);
        if (context == 0 || context == 1) {
            return CommonDamageReactCheckCore(flow, monId, ratio);
        }
    }
    return FALSE;
}

static BOOL CommonDamageReactCheckCore(BattleServerFlow *flow, u8 monId, u32 ratio) {
    BattleMon *mon;
    u32 hp;

    mon = GetBattleMon(flow, monId);
    if (GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_GLUTTONY && ratio > 2) {
        ratio /= 2;
    }
    if (ratio == 0) {
        ratio = 1;
    }
    if (GetBattleMonStat(mon, BATTLEMON_MAX_HP) > 1) {
        hp = GetBattleMonStat(mon, BATTLEMON_HP);
        if (hp <= DivideMaxHp(mon, ratio)) {
            return TRUE;
        }
    }
    return FALSE;
}

static const BattleEventHandlerEntry sHandlersCustapBerry[] = {
    { BATTLE_EVENT_CHECK_SPECIAL_PRIORITY, HandlerCustapBerryPriorityCheck },
    { BATTLE_EVENT_USE_ITEM, HandlerCustapBerryUse },
};

static const BattleEventHandlerEntry *EventAddCustapBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersCustapBerry);
    return sHandlersCustapBerry;
}

static void HandlerCustapBerryPriorityCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && CommonDamageReactCheckCore(flow, monId, 4) &&
        BattleEventVar_RewriteValue(BATTLE_EVAR_SPECIAL_PRIORITY, 2)) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerCustapBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x401);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
        work[0] = 0;
    }
}

static const BattleEventHandlerEntry sHandlersMicleBerry[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerMicleBerryReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerMicleBerryActorProcEnd },
    { BATTLE_EVENT_ACTION_END, HandlerMicleBerryActionEnd },
    { BATTLE_EVENT_ROTATION_IN, HandlerMicleBerryMemberIn },
    { BATTLE_EVENT_USE_ITEM, HandlerMicleBerryUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerMicleBerryUseTemp },
};

static const BattleEventHandlerEntry *EventAddMicleBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersMicleBerry);
    return sHandlersMicleBerry;
}

static void HandlerMicleBerryReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 ratio;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        ratio = CommonGetItemParam(item, 2);
        if (CommonDamageReactCheckContext(item, flow, monId, ratio)) {
            ItemEvent_PushRun(item, flow, monId);
        }
    }
}

static void HandlerMicleBerryActorProcEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        HandlerMicleBerryMemberIn(item, flow, monId, work);
    }
}

static void HandlerMicleBerryActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ACTION) != BATTLE_ACTION_ROTATION) {
        HandlerMicleBerryActorProcEnd(item, flow, monId, work);
    }
}

static void HandlerMicleBerryMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u8 ratio;

    mon = GetBattleMon(flow, monId);
    ratio = CommonGetItemParam(item, 2);
    if (CommonDamageReactCheckCore(flow, monId, ratio)) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerMicleBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
        param->targetIndex = monId;
        param->condition = CONDITION_MICLE_BERRY;
        param->value = MakeConditionParamPermanent(0x78);
        BattleHandler_StringSetup(&param->string, 2, 0x404);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerMicleBerryUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[6] != 0) {
        HandlerMicleBerryUse(item, flow, monId, work);
    }
}

static const BattleEventHandlerEntry sHandlersJabocaBerry[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerJabocaBerry },
    { BATTLE_EVENT_USE_ITEM, HandlerJabocaRowapBerryUse },
};

static const BattleEventHandlerEntry *EventAddJabocaBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersJabocaBerry);
    return sHandlersJabocaBerry;
}

static void HandlerJabocaBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonJabocaRowapBerryReaction(item, flow, monId, work, 1);
}

static const BattleEventHandlerEntry sHandlersRowapBerry[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerRowapBerry },
    { BATTLE_EVENT_USE_ITEM, HandlerJabocaRowapBerryUse },
};

static const BattleEventHandlerEntry *EventAddRowapBerry(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersRowapBerry);
    return sHandlersRowapBerry;
}

static void HandlerRowapBerry(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonJabocaRowapBerryReaction(item, flow, monId, work, 2);
}

static void CommonJabocaRowapBerryReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work,
                                           u32 category) {
    BattleHandlerUseHeldItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 &&
        !IsDelayedAttackMove(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == category) {
        BattleEventItem_SetRecallEnable(item);
        work[0] = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) + 1;
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_USE_HELD_ITEM, monId);
        param->allowFainted = 1;
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerJabocaRowapBerryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleMon *attacker;
    u8 ratio;
    BattleHandlerDamageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && work[0] != 0) {
        attackerId = work[0] - 1;
        attacker = GetBattleMon(flow, attackerId);
        if (!IsFainted(attacker)) {
            ratio = CommonGetItemParam(item, 2);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
            param->targetIndex = attackerId;
            param->amount = DivideMaxHPZeroCheck(attacker, ratio);
            BattleHandler_StringSetup(&param->string, 2, 0x407);
            BattleHandler_AddArg(&param->string, param->targetIndex);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersWhiteHerb[] = {
    { BATTLE_EVENT_MEMBER_IN_COMPLETE, HandlerWhiteHerbReaction },
    { BATTLE_EVENT_ACTION_END, HandlerWhiteHerbActionEnd },
    { BATTLE_EVENT_ROTATION_IN, HandlerWhiteHerbReaction },
    { BATTLE_EVENT_TURN_CHECK_END, HandlerWhiteHerbTurnCheck },
    { BATTLE_EVENT_USE_ITEM, HandlerWhiteHerbUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerWhiteHerbUseTemp },
};

static const BattleEventHandlerEntry *EventAddWhiteHerb(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersWhiteHerb);
    return sHandlersWhiteHerb;
}

static void HandlerWhiteHerbReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (AreStatsLowered(GetBattleMon(flow, monId))) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerWhiteHerbActionEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ACTION) != BATTLE_ACTION_ROTATION) {
        HandlerWhiteHerbReaction(item, flow, monId, work);
    }
}

static void HandlerWhiteHerbTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && AreStatsLowered(GetBattleMon(flow, monId))) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerWhiteHerbUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerRecoverStatStageParam *recover;
    BattleHandlerMessageParam *message;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        recover = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_STAT_STAGE, monId);
        recover->monIndex = monId;
        BattleHandler_PopWork(flow, recover);
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0x3f2);
        BattleHandler_AddArg(&message->string, monId);
        BattleHandler_AddArg(&message->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, message);
    }
}

static void HandlerWhiteHerbUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[6] != 0) {
        HandlerWhiteHerbUse(item, flow, monId, work);
    }
}

static const BattleEventHandlerEntry sHandlersMentalHerb[] = {
    { BATTLE_EVENT_CHECK_ITEM_REACTION, HandlerMentalHerbReaction },
    { BATTLE_EVENT_MEMBER_IN, HandlerMentalHerbReaction },
    { BATTLE_EVENT_USE_ITEM, HandlerMentalHerbUse },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerMentalHerbUseTemp },
};

static const BattleEventHandlerEntry *EventAddMentalHerb(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersMentalHerb);
    return sHandlersMentalHerb;
}

static void HandlerMentalHerbReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId &&
        BattleCalculation_FindMentalHerbCondition(GetBattleMon(flow, monId))) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerMentalHerbUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonUseForStatus(item, flow, monId, 0x26);
}

static void HandlerMentalHerbUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (work[6] != 0) {
        HandlerMentalHerbUse(item, flow, monId, work);
    }
}

static const BattleEventHandlerEntry sHandlersBrightPowder[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerBrightPowder },
};

static const BattleEventHandlerEntry *EventAddBrightPowder(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersBrightPowder);
    return sHandlersBrightPowder;
}

static void HandlerBrightPowder(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 ratio;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        ratio = 100 - CommonGetItemParam(item, 2);
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(ratio) / 100);
    }
}

static const BattleEventHandlerEntry sHandlersMachoBrace[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerMachoBrace },
};

static const BattleEventHandlerEntry *EventAddMachoBrace(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersMachoBrace);
    return sHandlersMachoBrace;
}

static void HandlerMachoBrace(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.5));
    }
}

static const BattleEventHandlerEntry sHandlersQuickClaw[] = {
    { BATTLE_EVENT_CHECK_SPECIAL_PRIORITY, HandlerQuickClawPriorityCheck },
    { BATTLE_EVENT_USE_ITEM, HandlerQuickClawUse },
};

static const BattleEventHandlerEntry *EventAddQuickClaw(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersQuickClaw);
    return sHandlersQuickClaw;
}

static void HandlerQuickClawPriorityCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 chance;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        chance = CommonGetItemParam(item, 2);
        if (ItemEvent_RollEffectChance(flow, chance) && BattleEventVar_RewriteValue(BATTLE_EVAR_SPECIAL_PRIORITY, 2)) {
            ItemEvent_PushRun(item, flow, monId);
        }
    }
}

static void HandlerQuickClawUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x401);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
        work[0] = 0;
    }
}

static const BattleEventHandlerEntry sHandlersLaggingTail[] = {
    { BATTLE_EVENT_CHECK_SPECIAL_PRIORITY, HandlerLaggingTail },
};

static const BattleEventHandlerEntry *EventAddLaggingTail(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersLaggingTail);
    return sHandlersLaggingTail;
}

static void HandlerLaggingTail(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_SPECIAL_PRIORITY, 0);
    }
}

static const BattleEventHandlerEntry sHandlersKingsRock[] = {
    { BATTLE_EVENT_GET_FLINCH_CHANCE, HandlerKingsRock },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerKingsRockUseTemp },
};

static const BattleEventHandlerEntry *EventAddKingsRock(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersKingsRock);
    return sHandlersKingsRock;
}

static void HandlerKingsRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 chance;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_FLINCH_CHANCE) == 0) {
        chance = CommonGetItemParam(item, 2);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CHANCE, chance);
    }
}

static void HandlerKingsRockUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerFlinchParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_FLINCH, monId);
        param->monIndex = monId;
        param->flag = 100;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersRazorFang[] = {
    { BATTLE_EVENT_GET_FLINCH_CHANCE, HandlerKingsRock },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerKingsRockUseTemp },
};

static const BattleEventHandlerEntry *EventAddRazorFang(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersRazorFang);
    return sHandlersRazorFang;
}

static const BattleEventHandlerEntry sHandlersWideLens[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerWideLens },
};

static const BattleEventHandlerEntry *EventAddWideLens(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersWideLens);
    return sHandlersWideLens;
}

static void HandlerWideLens(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, ItemAttackValueToRatio(item));
    }
}

static const BattleEventHandlerEntry sHandlersScopeLens[] = {
    { BATTLE_EVENT_CHECK_CRITICAL, HandlerScopeLens },
};

static const BattleEventHandlerEntry *EventAddScopeLens(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersScopeLens);
    return sHandlersScopeLens;
}

static void HandlerScopeLens(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 rank;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        rank = BattleEventVar_GetValue(BATTLE_EVAR_CRITICAL_STAGE);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CRITICAL_STAGE, (u8)(rank + 1));
    }
}

static const BattleEventHandlerEntry sHandlersLuckyPunch[] = {
    { BATTLE_EVENT_CHECK_CRITICAL, HandlerLuckyPunch },
};

static const BattleEventHandlerEntry *EventAddLuckyPunch(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersLuckyPunch);
    return sHandlersLuckyPunch;
}

static void HandlerLuckyPunch(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 rank;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetBattleMonSpecies(GetBattleMon(flow, monId)) == SPECIES_CHANSEY) {
        rank = BattleEventVar_GetValue(BATTLE_EVAR_CRITICAL_STAGE);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CRITICAL_STAGE, (u8)(rank + 2));
    }
}

static const BattleEventHandlerEntry sHandlersStick[] = {
    { BATTLE_EVENT_CHECK_CRITICAL, HandlerStick },
};

static const BattleEventHandlerEntry *EventAddStick(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersStick);
    return sHandlersStick;
}

static void HandlerStick(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 rank;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetBattleMonSpecies(GetBattleMon(flow, monId)) == SPECIES_FARFETCHD) {
        rank = BattleEventVar_GetValue(BATTLE_EVAR_CRITICAL_STAGE);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CRITICAL_STAGE, (u8)(rank + 2));
    }
}

static const BattleEventHandlerEntry sHandlersZoomLens[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerZoomLens },
};

static const BattleEventHandlerEntry *EventAddZoomLens(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersZoomLens);
    return sHandlersZoomLens;
}

static void HandlerZoomLens(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 targetId;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        if (GetTurnFlag(GetBattleMon(flow, targetId), 1)) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, ItemAttackValueToRatio(item));
        }
    }
}

static const BattleEventHandlerEntry sHandlersLaxIncense[] = {
    { BATTLE_EVENT_GET_MOVE_ACCURACY, HandlerLaxIncense },
};

static const BattleEventHandlerEntry *EventAddLaxIncense(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersLaxIncense);
    return sHandlersLaxIncense;
}

static void HandlerLaxIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 ratio;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        ratio = 100 - CommonGetItemParam(item, 2);
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(ratio) / 100);
    }
}

static const BattleEventHandlerEntry sHandlersMuscleBand[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerMuscleBand },
};

static const BattleEventHandlerEntry *EventAddMuscleBand(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersMuscleBand);
    return sHandlersMuscleBand;
}

static void HandlerMuscleBand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == 1) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, ItemAttackValueToRatio(item));
    }
}

static const BattleEventHandlerEntry sHandlersWiseGlasses[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerWiseGlasses },
};

static const BattleEventHandlerEntry *EventAddWiseGlasses(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersWiseGlasses);
    return sHandlersWiseGlasses;
}

static void HandlerWiseGlasses(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == MOVE_CATEGORY_SPECIAL) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, ItemAttackValueToRatio(item));
    }
}

static const BattleEventHandlerEntry sHandlersDeepSeaTooth[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerDeepSeaTooth },
};

static const BattleEventHandlerEntry *EventAddDeepSeaTooth(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersDeepSeaTooth);
    return sHandlersDeepSeaTooth;
}

static void HandlerDeepSeaTooth(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetBattleMonSpecies(GetBattleMon(flow, monId)) == SPECIES_CLAMPERL &&
        PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == MOVE_CATEGORY_SPECIAL) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
    }
}

static const BattleEventHandlerEntry sHandlersDeepSeaScale[] = {
    { BATTLE_EVENT_TARGET_DEFENSE, HandlerDeepSeaScale },
};

static const BattleEventHandlerEntry *EventAddDeepSeaScale(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersDeepSeaScale);
    return sHandlersDeepSeaScale;
}

static void HandlerDeepSeaScale(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        GetBattleMonSpecies(GetBattleMon(flow, monId)) == SPECIES_CLAMPERL &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == MOVE_CATEGORY_SPECIAL) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
    }
}

static const BattleEventHandlerEntry sHandlersMetalPowder[] = {
    { BATTLE_EVENT_TARGET_DEFENSE, HandlerMetalPowder },
};

static const BattleEventHandlerEntry *EventAddMetalPowder(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersMetalPowder);
    return sHandlersMetalPowder;
}

static void HandlerMetalPowder(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        mon = GetBattleMon(flow, monId);
        if (GetBattleMonSpecies(mon) == SPECIES_DITTO && !TransformCheck(mon) &&
            BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == MOVE_CATEGORY_PHYSICAL) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersQuickPowder[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerQuickPowder },
};

static const BattleEventHandlerEntry *EventAddQuickPowder(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersQuickPowder);
    return sHandlersQuickPowder;
}

static void HandlerQuickPowder(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (GetBattleMonSpecies(mon) == SPECIES_DITTO && !TransformCheck(mon)) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersSoulDew[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerSoulDewAttacker },
    { BATTLE_EVENT_TARGET_DEFENSE, HandlerSoulDewDefender },
};

static const BattleEventHandlerEntry *EventAddSoulDew(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSoulDew);
    return sHandlersSoulDew;
}

static void HandlerSoulDewAttacker(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 species;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        species = GetBattleMonSpecies(GetBattleMon(flow, monId));
        if ((species == SPECIES_LATIAS || species == SPECIES_LATIOS) &&
            BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == MOVE_CATEGORY_SPECIAL) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
        }
    }
}

static void HandlerSoulDewDefender(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 species;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        species = GetBattleMonSpecies(GetBattleMon(flow, monId));
        if ((species == SPECIES_LATIAS || species == SPECIES_LATIOS) &&
            BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) == MOVE_CATEGORY_SPECIAL) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
        }
    }
}

static const BattleEventHandlerEntry sHandlersThickClub[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerThickClub },
};

static const BattleEventHandlerEntry *EventAddThickClub(u32 *priority) {
    *priority = NELEMS(sHandlersThickClub);
    return sHandlersThickClub;
}

static void HandlerThickClub(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 species;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        species = GetBattleMonSpecies(GetBattleMon(flow, monId));
        if (species == SPECIES_CUBONE || species == SPECIES_MAROWAK) {
            if (PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == MOVE_CATEGORY_PHYSICAL) {
                BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersChoiceBand[] = {
    { 0x22, HandlerChoiceItemCommonMoveLock },
    { BATTLE_EVENT_ITEM_SET_DECIDE, HandlerChoiceItemCommonItemChange },
    { BATTLE_EVENT_ATTACK_POWER, HandlerChoiceBandPower },
};

static const BattleEventHandlerEntry *EventAddChoiceBand(u32 *priority) {
    *priority = NELEMS(sHandlersChoiceBand);
    return sHandlersChoiceBand;
}

static void HandlerChoiceBandPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == MOVE_CATEGORY_PHYSICAL) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
        }
    }
}

static const BattleEventHandlerEntry sHandlersChoiceSpecs[] = {
    { 0x22, HandlerChoiceItemCommonMoveLock },
    { BATTLE_EVENT_ITEM_SET_DECIDE, HandlerChoiceItemCommonItemChange },
    { BATTLE_EVENT_ATTACK_POWER, HandlerChoiceSpecsPower },
};

static const BattleEventHandlerEntry *EventAddChoiceSpecs(u32 *priority) {
    *priority = NELEMS(sHandlersChoiceSpecs);
    return sHandlersChoiceSpecs;
}

static void HandlerChoiceSpecsPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (PML_MoveGetCategory(BattleEventVar_GetValue(BATTLE_EVAR_MOVE)) == MOVE_CATEGORY_SPECIAL) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
        }
    }
}

static const BattleEventHandlerEntry sHandlersChoiceScarf[] = {
    { 0x22, HandlerChoiceItemCommonMoveLock },
    { BATTLE_EVENT_ITEM_SET_DECIDE, HandlerChoiceItemCommonItemChange },
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerChoiceScarf },
};

static const BattleEventHandlerEntry *EventAddChoiceScarf(u32 *priority) {
    *priority = NELEMS(sHandlersChoiceScarf);
    return sHandlersChoiceScarf;
}

static void HandlerChoiceScarf(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
    }
}

// Locks the holder into the move it used
static void HandlerChoiceItemCommonMoveLock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u16 move;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        if (move != MOVE_STRUGGLE) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            param->targetIndex = monId;
            param->condition = CONDITION_CHOICE_LOCK;
            param->value = MakeConditionParamPermanent(move);
            param->overwrite = 2;
            BattleHandler_PopWork(flow, param);
        }
    }
}

// Ends the move lock when the item changes
static void HandlerChoiceItemCommonItemChange(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerCureConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
        param->condition = CONDITION_CHOICE_LOCK;
        param->monIds[0] = monId;
        param->count = 1;
        param->useString = 1;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersFocusSash[] = {
    { BATTLE_EVENT_CHECK_ENDURE, HandlerFocusSash },
    { BATTLE_EVENT_ENDURE_USED, HandlerFocusSashUse },
};

static const BattleEventHandlerEntry *EventAddFocusSash(u32 *priority) {
    *priority = NELEMS(sHandlersFocusSash);
    return sHandlersFocusSash;
}

static void HandlerFocusSash(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        if (IsMonFullHP(GetBattleMon(flow, monId))) {
            *work = BattleEventVar_RewriteValue(BATTLE_EVAR_ENDURE_CAUSE, 3);
        } else {
            *work = 0;
        }
    }
}

static void HandlerFocusSashUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerConsumeItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && *work) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CONSUME_ITEM, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x3ef);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
        *work = 0;
    }
}

static const BattleEventHandlerEntry sHandlersFocusBand[] = {
    { BATTLE_EVENT_CHECK_ENDURE, HandlerFocusBandCheck },
    { BATTLE_EVENT_ENDURE_USED, HandlerFocusBand },
    { BATTLE_EVENT_USE_ITEM, HandlerFocusBandUse },
};

static const BattleEventHandlerEntry *EventAddFocusBand(u32 *priority) {
    *priority = NELEMS(sHandlersFocusBand);
    return sHandlersFocusBand;
}

static void HandlerFocusBandCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 chance;
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        chance = CommonGetItemParam(item, 2);
        if (ItemEvent_RollEffectChance(flow, chance)) {
            *work = BattleEventVar_RewriteValue(BATTLE_EVAR_ENDURE_CAUSE, 3);
        } else {
            *work = 0;
        }
    }
}

static void HandlerFocusBand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && *work) {
        ItemEvent_PushRun(item, flow, monId);
        *work = 0;
    }
}

static void HandlerFocusBandUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x3ef);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersExpertBelt[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerExpertBelt },
};

static const BattleEventHandlerEntry *EventAddExpertBelt(u32 *priority) {
    *priority = NELEMS(sHandlersExpertBelt);
    return sHandlersExpertBelt;
}

static void HandlerExpertBelt(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if ((s32)BattleEventVar_GetValue(BATTLE_EVAR_EFFECTIVENESS) > TYPE_EFFECTIVENESS_NORMAL) {
            BattleEventVar_MulValue(BATTLE_EVAR_RATIO, ItemAttackValueToRatio(item));
        }
    }
}

static const BattleEventHandlerEntry sHandlersLifeOrb[] = {
    { 0x85, HandlerLifeOrbReaction },
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerLifeOrbPower },
};

static const BattleEventHandlerEntry *EventAddLifeOrb(u32 *priority) {
    *priority = NELEMS(sHandlersLifeOrb);
    return sHandlersLifeOrb;
}

static void HandlerLifeOrbReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerDamageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        mon = GetBattleMon(flow, monId);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
        param->targetIndex = monId;
        param->amount = DivideMaxHPZeroCheck(mon, 10);
        BattleHandler_StringSetup(&param->string, 2, 0x3f5);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerLifeOrbPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, ItemAttackValueToRatio(item));
    }
}

static const BattleEventHandlerEntry sHandlersMetronomeItem[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerMetronomeItem },
};

static const BattleEventHandlerEntry *EventAddMetronomeItem(u32 *priority) {
    *priority = NELEMS(sHandlersMetronomeItem);
    return sHandlersMetronomeItem;
}

static void HandlerMetronomeItem(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    u16 count;
    u16 move;
    u16 ratio;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        if (!IsDelayedAttackMove(BattleEventVar_GetValue(BATTLE_EVAR_MOVE))) {
            mon = GetBattleMon(flow, monId);
            count = GetConsecutiveMoveCount(mon);
            if (count >= 1) {
                move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
                if (move == GetPreviousMoveID(mon)) {
                    ratio = 100 + CommonGetItemParam(item, 2) * count;
                    if (ratio > 200) {
                        ratio = 200;
                    }
                    BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(ratio) / 100);
                }
            }
        }
    }
}

static const BattleEventHandlerEntry sHandlersGripClaw[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CONTINUE, HandlerGripClaw },
};

static const BattleEventHandlerEntry *EventAddGripClaw(u32 *priority) {
    *priority = NELEMS(sHandlersGripClaw);
    return sHandlersGripClaw;
}

static void HandlerGripClaw(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition condition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_CONDITION) == CONDITION_BIND) {
        condition.raw = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION_PARAM);
        SetTurns(&condition, 8);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION_PARAM, condition.raw);
    }
}

static const BattleEventHandlerEntry sHandlersShellBell[] = {
    { 0x85, HandlerShellBell },
};

static const BattleEventHandlerEntry *EventAddShellBell(u32 *priority) {
    *priority = NELEMS(sHandlersShellBell);
    return sHandlersShellBell;
}

static void HandlerShellBell(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u32 damage;
    u32 amount;
    BattleHandlerRecoverHPParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_DELAYED_FLAG) == 0) {
        damage = BattleEventVar_GetValue(BATTLE_EVAR_DAMAGE);
        if (damage != 0) {
            amount = damage / CommonGetItemParam(item, 2);
            if (amount == 0) {
                amount = 1;
            }
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
            param->targetIndex = monId;
            param->amount = amount;
            BattleHandler_StringSetup(&param->string, 2, 0x392);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersLightClay[] = {
    { BATTLE_EVENT_CHECK_SIDE_EFFECT_PARAM, HandlerLightClay },
};

static const BattleEventHandlerEntry *EventAddLightClay(u32 *priority) {
    *priority = NELEMS(sHandlersLightClay);
    return sHandlersLightClay;
}

static void HandlerLightClay(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition condition;
    u8 turns;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleEventVar_GetValue(BATTLE_EVAR_SIDE_EFFECT) <= 1) {
        condition.raw = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION_PARAM);
        turns = CommonGetItemParam(item, 2);
        IncrementTurn(&condition, turns);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION_PARAM, condition.raw);
    }
}

static const BattleEventHandlerEntry sHandlersPowerHerb[] = {
    { BATTLE_EVENT_CHECK_CHARGE_SKIP, HandlerPowerHerbCheckChargeSkip },
    { BATTLE_EVENT_CHARGE_SKIP_FIXED, HandlerPowerHerbFixChargeSkip },
    { BATTLE_EVENT_USE_ITEM, HandlerPowerHerbUse },
};

static const BattleEventHandlerEntry *EventAddPowerHerb(u32 *priority) {
    *priority = NELEMS(sHandlersPowerHerb);
    return sHandlersPowerHerb;
}

static void HandlerPowerHerbCheckChargeSkip(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE) != MOVE_SKY_DROP) {
        if (BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1)) {
            *work = 1;
        }
    }
}

static void HandlerPowerHerbFixChargeSkip(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && *work) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerPowerHerbUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x3fe);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersLeftovers[] = {
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerLeftoversReaction },
    { BATTLE_EVENT_USE_ITEM, HandlerLeftoversUse },
};

static const BattleEventHandlerEntry *EventAddLeftovers(u32 *priority) {
    *priority = NELEMS(sHandlersLeftovers);
    return sHandlersLeftovers;
}

static void HandlerLeftoversReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerUseHeldItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && !IsMonFullHP(GetBattleMon(flow, monId))) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_USE_HELD_ITEM, monId);
        param->checkFullHp = 1;
        BattleEventItem_SetRecallEnable(item);
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerLeftoversUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerRecoverHPParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        if (!IsMonFullHP(mon)) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
            param->targetIndex = monId;
            param->amount = DivideMaxHPZeroCheck(mon, 16);
            BattleHandler_StringSetup(&param->string, 2, 0x392);
            BattleHandler_AddArg(&param->string, monId);
            BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersBlackSludge[] = {
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerBlackSludge },
};

static const BattleEventHandlerEntry *EventAddBlackSludge(u32 *priority) {
    *priority = NELEMS(sHandlersBlackSludge);
    return sHandlersBlackSludge;
}

static void HandlerBlackSludge(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerRecoverHPParam *recoverParam;
    BattleHandlerDamageParam *damageParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && !BattleServerFlow_CheckMatchup(flow)) {
        mon = GetBattleMon(flow, monId);
        if (PokemonTypePair_IsMatch(GetPokemonType(mon), TYPE_POISON)) {
            recoverParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
            recoverParam->targetIndex = monId;
            recoverParam->amount = DivideMaxHPZeroCheck(mon, CommonGetItemParam(item, 2));
            BattleHandler_StringSetup(&recoverParam->string, 2, 0x392);
            BattleHandler_AddArg(&recoverParam->string, monId);
            BattleHandler_AddArg(&recoverParam->string, BattleEventItem_GetSubID(item));
            BattleHandler_PopWork(flow, recoverParam);
        } else {
            damageParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
            damageParam->targetIndex = monId;
            damageParam->amount = DivideMaxHPZeroCheck(mon, 8);
            damageParam->showViewEffect = 1;
            damageParam->effect = BATTLE_VIEW_EFFECT_HELD_ITEM;
            damageParam->effectArg1 = BattleServerFlow_MonIDToPosition(flow, monId);
            damageParam->effectArg2 = 6;
            BattleHandler_StringSetup(&damageParam->string, 2, 0x40e);
            BattleHandler_AddArg(&damageParam->string, monId);
            BattleHandler_AddArg(&damageParam->string, BattleEventItem_GetSubID(item));
            BattleHandler_PopWork(flow, damageParam);
        }
    }
}

static const BattleEventHandlerEntry sHandlersDestinyKnot[] = {
    { BATTLE_EVENT_MOVE_STATUS_CONFIRMED, HandlerDestinyKnot },
};

static const BattleEventHandlerEntry *EventAddDestinyKnot(u32 *priority) {
    *priority = NELEMS(sHandlersDestinyKnot);
    return sHandlersDestinyKnot;
}

static void HandlerDestinyKnot(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_CONDITION) == CONDITION_ATTRACT) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        if (attackerId != BATTLE_POSITION_POKEMON_NO_MON) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
            param->targetIndex = attackerId;
            param->condition = CONDITION_ATTRACT;
            param->value = MakeConditionDependPokemon(monId);
            param->noMessage = 1;
            BattleHandler_StringSetup(&param->string, 2, 0x14a);
            BattleHandler_AddArg(&param->string, attackerId);
            BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
            BattleHandler_PopWork(flow, param);
        }
    }
}

static const BattleEventHandlerEntry sHandlersStickyBarb[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerStickyBarbDamageReaction },
    { BATTLE_EVENT_TURN_CHECK_END, HandlerStickyBarbTurnCheck },
};

static const BattleEventHandlerEntry *EventAddStickyBarb(u32 *priority) {
    *priority = NELEMS(sHandlersStickyBarb);
    return sHandlersStickyBarb;
}

static void HandlerStickyBarbDamageReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleHandlerSwapItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 &&
        getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 0)) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        if (GetBattleMonHeldItem(GetBattleMon(flow, attackerId)) == ITEM_NONE) {
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SWAP_ITEM, monId);
            param->otherIndex = attackerId;
            BattleHandler_PopWork(flow, param);
        }
    }
}

static void HandlerStickyBarbTurnCheck(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleMon *mon;
    BattleHandlerDamageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        mon = GetBattleMon(flow, monId);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
        param->targetIndex = monId;
        param->amount = DivideMaxHPZeroCheck(mon, CommonGetItemParam(item, 2));
        param->showViewEffect = 1;
        param->effect = BATTLE_VIEW_EFFECT_HELD_ITEM;
        param->effectArg1 = BattleServerFlow_MonIDToPosition(flow, monId);
        param->effectArg2 = 6;
        BattleHandler_StringSetup(&param->string, 2, 0x40e);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersPowerBracer[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerPowerItemCalculationSpeed },
};

static const BattleEventHandlerEntry *EventAddPowerBracer(u32 *priority) {
    *priority = NELEMS(sHandlersPowerBracer);
    return sHandlersPowerBracer;
}

static const BattleEventHandlerEntry sHandlersPowerBelt[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerPowerItemCalculationSpeed },
};

static const BattleEventHandlerEntry *EventAddPowerBelt(u32 *priority) {
    *priority = NELEMS(sHandlersPowerBelt);
    return sHandlersPowerBelt;
}

static const BattleEventHandlerEntry sHandlersPowerLens[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerPowerItemCalculationSpeed },
};

static const BattleEventHandlerEntry *EventAddPowerLens(u32 *priority) {
    *priority = NELEMS(sHandlersPowerLens);
    return sHandlersPowerLens;
}

static const BattleEventHandlerEntry sHandlersPowerBand[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerPowerItemCalculationSpeed },
};

static const BattleEventHandlerEntry *EventAddPowerBand(u32 *priority) {
    *priority = NELEMS(sHandlersPowerBand);
    return sHandlersPowerBand;
}

static const BattleEventHandlerEntry sHandlersPowerAnklet[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerPowerItemCalculationSpeed },
};

static const BattleEventHandlerEntry *EventAddPowerAnklet(u32 *priority) {
    *priority = NELEMS(sHandlersPowerAnklet);
    return sHandlersPowerAnklet;
}

static const BattleEventHandlerEntry sHandlersPowerWeight[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerPowerItemCalculationSpeed },
};

static const BattleEventHandlerEntry *EventAddPowerWeight(u32 *priority) {
    *priority = NELEMS(sHandlersPowerWeight);
    return sHandlersPowerWeight;
}

static void HandlerPowerItemCalculationSpeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.5));
    }
}

static const BattleEventHandlerEntry sHandlersFlamePlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerCharcoal },
};

static const BattleEventHandlerEntry *EventAddFlamePlate(u32 *priority) {
    *priority = NELEMS(sHandlersFlamePlate);
    return sHandlersFlamePlate;
}

static const BattleEventHandlerEntry sHandlersSplashPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerMysticWater },
};

static const BattleEventHandlerEntry *EventAddSplashPlate(u32 *priority) {
    *priority = NELEMS(sHandlersSplashPlate);
    return sHandlersSplashPlate;
}

static const BattleEventHandlerEntry sHandlersZapPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerMagnet },
};

static const BattleEventHandlerEntry *EventAddZapPlate(u32 *priority) {
    *priority = NELEMS(sHandlersZapPlate);
    return sHandlersZapPlate;
}

static const BattleEventHandlerEntry sHandlersMeadowPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerMiracleSeed },
};

static const BattleEventHandlerEntry *EventAddMeadowPlate(u32 *priority) {
    *priority = NELEMS(sHandlersMeadowPlate);
    return sHandlersMeadowPlate;
}

static const BattleEventHandlerEntry sHandlersIciclePlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerNeverMeltIce },
};

static const BattleEventHandlerEntry *EventAddIciclePlate(u32 *priority) {
    *priority = NELEMS(sHandlersIciclePlate);
    return sHandlersIciclePlate;
}

static const BattleEventHandlerEntry sHandlersFistPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerBlackBelt },
};

static const BattleEventHandlerEntry *EventAddFistPlate(u32 *priority) {
    *priority = NELEMS(sHandlersFistPlate);
    return sHandlersFistPlate;
}

static const BattleEventHandlerEntry sHandlersToxicPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerPoisonBarb },
};

static const BattleEventHandlerEntry *EventAddToxicPlate(u32 *priority) {
    *priority = NELEMS(sHandlersToxicPlate);
    return sHandlersToxicPlate;
}

static const BattleEventHandlerEntry sHandlersEarthPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSoftSand },
};

static const BattleEventHandlerEntry *EventAddEarthPlate(u32 *priority) {
    *priority = NELEMS(sHandlersEarthPlate);
    return sHandlersEarthPlate;
}

static const BattleEventHandlerEntry sHandlersSkyPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSharpBeak },
};

static const BattleEventHandlerEntry *EventAddSkyPlate(u32 *priority) {
    *priority = NELEMS(sHandlersSkyPlate);
    return sHandlersSkyPlate;
}

static const BattleEventHandlerEntry sHandlersMindPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerTwistedSpoon },
};

static const BattleEventHandlerEntry *EventAddMindPlate(u32 *priority) {
    *priority = NELEMS(sHandlersMindPlate);
    return sHandlersMindPlate;
}

static const BattleEventHandlerEntry sHandlersInsectPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSilverPowder },
};

static const BattleEventHandlerEntry *EventAddInsectPlate(u32 *priority) {
    *priority = NELEMS(sHandlersInsectPlate);
    return sHandlersInsectPlate;
}

static const BattleEventHandlerEntry sHandlersStonePlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerHardStone },
};

static const BattleEventHandlerEntry *EventAddStonePlate(u32 *priority) {
    *priority = NELEMS(sHandlersStonePlate);
    return sHandlersStonePlate;
}

static const BattleEventHandlerEntry sHandlersSpookyPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSpellTag },
};

static const BattleEventHandlerEntry *EventAddSpookyPlate(u32 *priority) {
    *priority = NELEMS(sHandlersSpookyPlate);
    return sHandlersSpookyPlate;
}

static const BattleEventHandlerEntry sHandlersDracoPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerDragonFang },
};

static const BattleEventHandlerEntry *EventAddDracoPlate(u32 *priority) {
    *priority = NELEMS(sHandlersDracoPlate);
    return sHandlersDracoPlate;
}

static const BattleEventHandlerEntry sHandlersDreadPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerBlackGlasses },
};

static const BattleEventHandlerEntry *EventAddDreadPlate(u32 *priority) {
    *priority = NELEMS(sHandlersDreadPlate);
    return sHandlersDreadPlate;
}

static const BattleEventHandlerEntry sHandlersIronPlate[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerMetalCoat },
};

static const BattleEventHandlerEntry *EventAddIronPlate(u32 *priority) {
    *priority = NELEMS(sHandlersIronPlate);
    return sHandlersIronPlate;
}

static const BattleEventHandlerEntry sHandlersBigRoot[] = {
    { BATTLE_EVENT_CALCULATION_DRAIN, HandlerPlate },
};

static const BattleEventHandlerEntry *EventAddBigRoot(u32 *priority) {
    *priority = NELEMS(sHandlersBigRoot);
    return sHandlersBigRoot;
}

static void HandlerPlate(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, ItemAttackValueToRatio(item));
    }
}

static const BattleEventHandlerEntry sHandlersSmokeBall[] = {
    { BATTLE_EVENT_CHECK_SURE_ESCAPE, HandlerSmokeBall },
    { BATTLE_EVENT_ESCAPE_MESSAGE, HandlerSmokeBallMessage },
};

static const BattleEventHandlerEntry *EventAddSmokeBall(u32 *priority) {
    *priority = NELEMS(sHandlersSmokeBall);
    return sHandlersSmokeBall;
}

static void HandlerSmokeBall(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonRunCalculationSkip(item, flow, monId, work);
}

static void HandlerSmokeBallMessage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (CommonCheckRunMessage(item, flow, monId)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x3ec);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_AddSoundEffect(&param->string, 0x56a);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersAmuletCoin[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerAmuletCoin },
    { BATTLE_EVENT_ROTATION_IN, HandlerAmuletCoinAfterRotation },
};

static const BattleEventHandlerEntry *EventAddAmuletCoin(u32 *priority) {
    *priority = NELEMS(sHandlersAmuletCoin);
    return sHandlersAmuletCoin;
}

static void HandlerAmuletCoin(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleServerFlow_DoublePrizeMoney(flow, monId);
    }
}

static void HandlerAmuletCoinAfterRotation(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleServerFlow_DoublePrizeMoney(flow, monId);
}

static const BattleEventHandlerEntry sHandlersGriseousOrb[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerGriseousOrb },
};

static const BattleEventHandlerEntry *EventAddGriseousOrb(u32 *priority) {
    *priority = NELEMS(sHandlersGriseousOrb);
    return sHandlersGriseousOrb;
}

static void HandlerGriseousOrb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 type;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetBattleMonSpecies(GetBattleMon(flow, monId)) == SPECIES_GIRATINA) {
        type = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE);
        if (type == TYPE_DRAGON || type == TYPE_GHOST) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(1.2));
        }
    }
}

static const BattleEventHandlerEntry sHandlersIcyRock[] = {
    { BATTLE_EVENT_MOVE_WEATHER_TURNS, HandlerIcyRock },
};

static const BattleEventHandlerEntry *EventAddIcyRock(u32 *priority) {
    *priority = NELEMS(sHandlersIcyRock);
    return sHandlersIcyRock;
}

static void HandlerIcyRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonWeatherMoveIncreaseTurns(item, flow, monId, BTL_WEATHER_HAIL);
}

static const BattleEventHandlerEntry sHandlersSmoothRock[] = {
    { BATTLE_EVENT_MOVE_WEATHER_TURNS, HandlerSmoothRock },
};

static const BattleEventHandlerEntry *EventAddSmoothRock(u32 *priority) {
    *priority = NELEMS(sHandlersSmoothRock);
    return sHandlersSmoothRock;
}

static void HandlerSmoothRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonWeatherMoveIncreaseTurns(item, flow, monId, BTL_WEATHER_SANDSTORM);
}

static const BattleEventHandlerEntry sHandlersHeatRock[] = {
    { BATTLE_EVENT_MOVE_WEATHER_TURNS, HandlerHeatRock },
};

static const BattleEventHandlerEntry *EventAddHeatRock(u32 *priority) {
    *priority = NELEMS(sHandlersHeatRock);
    return sHandlersHeatRock;
}

static void HandlerHeatRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonWeatherMoveIncreaseTurns(item, flow, monId, BTL_WEATHER_SUN);
}

static const BattleEventHandlerEntry sHandlersDampRock[] = {
    { BATTLE_EVENT_MOVE_WEATHER_TURNS, HandlerDampRock },
};

static const BattleEventHandlerEntry *EventAddDampRock(u32 *priority) {
    *priority = NELEMS(sHandlersDampRock);
    return sHandlersDampRock;
}

static void HandlerDampRock(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonWeatherMoveIncreaseTurns(item, flow, monId, BTL_WEATHER_RAIN);
}

static void CommonWeatherMoveIncreaseTurns(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u8 weather) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_WEATHER) == weather) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_WEATHER_TURNS, CommonGetItemParam(item, 2));
    }
}

static const BattleEventHandlerEntry sHandlersLightBall[] = {
    { BATTLE_EVENT_ATTACK_POWER, HandlerLightBall },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerLightBallUseTemp },
};

static const BattleEventHandlerEntry *EventAddLightBall(u32 *priority) {
    *priority = NELEMS(sHandlersLightBall);
    return sHandlersLightBall;
}

static void HandlerLightBall(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetBattleMonSpecies(GetBattleMon(flow, monId)) == SPECIES_PIKACHU) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(2));
    }
}

static void HandlerLightBallUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, attackerId);
        param->targetIndex = monId;
        param->condition = CONDITION_PARALYSIS;
        param->value = BattleCalculation_MakeStatusCondition(1);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersToxicOrb[] = {
    { BATTLE_EVENT_TURN_CHECK_END, HandlerToxicOrb },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerToxicOrbUseTemp },
};

static const BattleEventHandlerEntry *EventAddToxicOrb(u32 *priority) {
    *priority = NELEMS(sHandlersToxicOrb);
    return sHandlersToxicOrb;
}

static void HandlerToxicOrb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
        param->condition = CONDITION_POISON;
        param->value = MakeConditionBadlyPoisoned();
        param->showFail = 0;
        param->targetIndex = monId;
        BattleHandler_StringSetup(&param->string, 2, 0xf0);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerToxicOrbUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, attackerId);
        param->targetIndex = monId;
        param->condition = CONDITION_POISON;
        param->value = MakeConditionBadlyPoisoned();
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersFlameOrb[] = {
    { BATTLE_EVENT_TURN_CHECK_END, HandlerFlameOrb },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerFlameOrbUseTemp },
};

static const BattleEventHandlerEntry *EventAddFlameOrb(u32 *priority) {
    *priority = NELEMS(sHandlersFlameOrb);
    return sHandlersFlameOrb;
}

static void HandlerFlameOrb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, monId);
        param->condition = CONDITION_BURN;
        param->value = BattleCalculation_MakeStatusCondition(4);
        param->showFail = 0;
        param->targetIndex = monId;
        param->string.args[1] = BattleEventItem_GetSubID(item);
        BattleHandler_StringSetup(&param->string, 2, 0x102);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerFlameOrbUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, attackerId);
        param->targetIndex = monId;
        param->condition = CONDITION_BURN;
        param->value = BattleCalculation_MakeStatusCondition(4);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersSilverPowder[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSilverPowder },
};

static const BattleEventHandlerEntry *EventAddSilverPowder(u32 *priority) {
    *priority = NELEMS(sHandlersSilverPowder);
    return sHandlersSilverPowder;
}

static void HandlerSilverPowder(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_BUG);
}

static const BattleEventHandlerEntry sHandlersSoftSand[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSoftSand },
};

static const BattleEventHandlerEntry *EventAddSoftSand(u32 *priority) {
    *priority = NELEMS(sHandlersSoftSand);
    return sHandlersSoftSand;
}

static void HandlerSoftSand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_GROUND);
}

static const BattleEventHandlerEntry sHandlersHardStone[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerHardStone },
};

static const BattleEventHandlerEntry *EventAddHardStone(u32 *priority) {
    *priority = NELEMS(sHandlersHardStone);
    return sHandlersHardStone;
}

static void HandlerHardStone(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_ROCK);
}

static const BattleEventHandlerEntry sHandlersMiracleSeed[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerMiracleSeed },
};

static const BattleEventHandlerEntry *EventAddMiracleSeed(u32 *priority) {
    *priority = NELEMS(sHandlersMiracleSeed);
    return sHandlersMiracleSeed;
}

static void HandlerMiracleSeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_GRASS);
}

static const BattleEventHandlerEntry sHandlersBlackGlasses[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerBlackGlasses },
};

static const BattleEventHandlerEntry *EventAddBlackGlasses(u32 *priority) {
    *priority = NELEMS(sHandlersBlackGlasses);
    return sHandlersBlackGlasses;
}

static void HandlerBlackGlasses(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_DARK);
}

static const BattleEventHandlerEntry sHandlersBlackBelt[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerBlackBelt },
};

static const BattleEventHandlerEntry *EventAddBlackBelt(u32 *priority) {
    *priority = NELEMS(sHandlersBlackBelt);
    return sHandlersBlackBelt;
}

static void HandlerBlackBelt(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_FIGHTING);
}

static const BattleEventHandlerEntry sHandlersMagnet[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerMagnet },
};

static const BattleEventHandlerEntry *EventAddMagnet(u32 *priority) {
    *priority = NELEMS(sHandlersMagnet);
    return sHandlersMagnet;
}

static void HandlerMagnet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_ELECTRIC);
}

static const BattleEventHandlerEntry sHandlersMetalCoat[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerMetalCoat },
};

static const BattleEventHandlerEntry *EventAddMetalCoat(u32 *priority) {
    *priority = NELEMS(sHandlersMetalCoat);
    return sHandlersMetalCoat;
}

static void HandlerMetalCoat(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_STEEL);
}

static const BattleEventHandlerEntry sHandlersMysticWater[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerMysticWater },
};

static const BattleEventHandlerEntry *EventAddMysticWater(u32 *priority) {
    *priority = NELEMS(sHandlersMysticWater);
    return sHandlersMysticWater;
}

static void HandlerMysticWater(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_WATER);
}

static const BattleEventHandlerEntry sHandlersSharpBeak[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSharpBeak },
};

static const BattleEventHandlerEntry *EventAddSharpBeak(u32 *priority) {
    *priority = NELEMS(sHandlersSharpBeak);
    return sHandlersSharpBeak;
}

static void HandlerSharpBeak(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_FLYING);
}

static const BattleEventHandlerEntry sHandlersPoisonBarb[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerPoisonBarb },
    { BATTLE_EVENT_USE_TEMP_ITEM, HandlerPoisonBarbUseTemp },
};

static const BattleEventHandlerEntry *EventAddPoisonBarb(u32 *priority) {
    *priority = NELEMS(sHandlersPoisonBarb);
    return sHandlersPoisonBarb;
}

static void HandlerPoisonBarb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_POISON);
}

static void HandlerPoisonBarbUseTemp(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleHandlerAddConditionParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, attackerId);
        param->targetIndex = monId;
        param->condition = CONDITION_POISON;
        param->value = BattleCalculation_MakeStatusCondition(5);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersNeverMeltIce[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerNeverMeltIce },
};

static const BattleEventHandlerEntry *EventAddNeverMeltIce(u32 *priority) {
    *priority = NELEMS(sHandlersNeverMeltIce);
    return sHandlersNeverMeltIce;
}

static void HandlerNeverMeltIce(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_ICE);
}

static const BattleEventHandlerEntry sHandlersSpellTag[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSpellTag },
};

static const BattleEventHandlerEntry *EventAddSpellTag(u32 *priority) {
    *priority = NELEMS(sHandlersSpellTag);
    return sHandlersSpellTag;
}

static void HandlerSpellTag(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_GHOST);
}

static const BattleEventHandlerEntry sHandlersTwistedSpoon[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerTwistedSpoon },
};

static const BattleEventHandlerEntry *EventAddTwistedSpoon(u32 *priority) {
    *priority = NELEMS(sHandlersTwistedSpoon);
    return sHandlersTwistedSpoon;
}

static void HandlerTwistedSpoon(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_PSYCHIC);
}

static const BattleEventHandlerEntry sHandlersCharcoal[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerCharcoal },
};

static const BattleEventHandlerEntry *EventAddCharcoal(u32 *priority) {
    *priority = NELEMS(sHandlersCharcoal);
    return sHandlersCharcoal;
}

static void HandlerCharcoal(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_FIRE);
}

static const BattleEventHandlerEntry sHandlersDragonFang[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerDragonFang },
};

static const BattleEventHandlerEntry *EventAddDragonFang(u32 *priority) {
    *priority = NELEMS(sHandlersDragonFang);
    return sHandlersDragonFang;
}

static void HandlerDragonFang(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_DRAGON);
}

static const BattleEventHandlerEntry sHandlersSilkScarf[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSilkScarf },
};

static const BattleEventHandlerEntry *EventAddSilkScarf(u32 *priority) {
    *priority = NELEMS(sHandlersSilkScarf);
    return sHandlersSilkScarf;
}

static void HandlerSilkScarf(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_NORMAL);
}

static const BattleEventHandlerEntry sHandlersOddIncense[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerOddIncense },
};

static const BattleEventHandlerEntry *EventAddOddIncense(u32 *priority) {
    *priority = NELEMS(sHandlersOddIncense);
    return sHandlersOddIncense;
}

static void HandlerOddIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_PSYCHIC);
}

static const BattleEventHandlerEntry sHandlersRockIncense[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerRockIncense },
};

static const BattleEventHandlerEntry *EventAddRockIncense(u32 *priority) {
    *priority = NELEMS(sHandlersRockIncense);
    return sHandlersRockIncense;
}

static void HandlerRockIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_ROCK);
}

static const BattleEventHandlerEntry sHandlersWaveIncense[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerWaveIncense },
};

static const BattleEventHandlerEntry *EventAddWaveIncense(u32 *priority) {
    *priority = NELEMS(sHandlersWaveIncense);
    return sHandlersWaveIncense;
}

static void HandlerWaveIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_WATER);
}

static const BattleEventHandlerEntry sHandlersSeaIncense[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerSeaIncense },
};

static const BattleEventHandlerEntry *EventAddSeaIncense(u32 *priority) {
    *priority = NELEMS(sHandlersSeaIncense);
    return sHandlersSeaIncense;
}

static void HandlerSeaIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_WATER);
}

static const BattleEventHandlerEntry sHandlersRoseIncense[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerRoseIncense },
};

static const BattleEventHandlerEntry *EventAddRoseIncense(u32 *priority) {
    *priority = NELEMS(sHandlersRoseIncense);
    return sHandlersRoseIncense;
}

static void HandlerRoseIncense(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonTypeBoostingItem(item, flow, monId, TYPE_GRASS);
}

static void CommonTypeBoostingItem(BattleEventItem *item, BattleServerFlow *flow, u8 monId, u8 type) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == type) {
        BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, ItemAttackValueToRatio(item));
    }
}

static const BattleEventHandlerEntry sHandlersLustrousOrb[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerLustrousOrb },
};

static const BattleEventHandlerEntry *EventAddLustrousOrb(u32 *priority) {
    *priority = NELEMS(sHandlersLustrousOrb);
    return sHandlersLustrousOrb;
}

static void HandlerLustrousOrb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 type;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetBattleMonSpecies(GetBattleMon(flow, monId)) == SPECIES_PALKIA) {
        type = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE);
        if (type == TYPE_DRAGON || type == TYPE_WATER) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, ItemAttackValueToRatio(item));
        }
    }
}

static const BattleEventHandlerEntry sHandlersAdamantOrb[] = {
    { BATTLE_EVENT_MOVE_POWER, HandlerAdamantOrb },
};

static const BattleEventHandlerEntry *EventAddAdamantOrb(u32 *priority) {
    *priority = NELEMS(sHandlersAdamantOrb);
    return sHandlersAdamantOrb;
}

static void HandlerAdamantOrb(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 type;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        GetBattleMonSpecies(GetBattleMon(flow, monId)) == SPECIES_DIALGA) {
        type = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE);
        if (type == TYPE_DRAGON || type == TYPE_STEEL) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, ItemAttackValueToRatio(item));
        }
    }
}

static const BattleEventHandlerEntry sHandlersIronBall[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerIronBallCalculationSpeed },
    { BATTLE_EVENT_CHECK_FLOATING, HandlerIronBallCheckFly },
};

static const BattleEventHandlerEntry *EventAddIronBall(u32 *priority) {
    *priority = NELEMS(sHandlersIronBall);
    return sHandlersIronBall;
}

static void HandlerIronBallCalculationSpeed(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.5));
    }
}

static void HandlerIronBallCheckFly(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersFloatStone[] = {
    { BATTLE_EVENT_GET_WEIGHT_RATIO, HandlerFloatStone },
};

static const BattleEventHandlerEntry *EventAddFloatStone(u32 *priority) {
    *priority = NELEMS(sHandlersFloatStone);
    return sHandlersFloatStone;
}

static void HandlerFloatStone(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(0.5));
    }
}

static const BattleEventHandlerEntry sHandlersEviolite[] = {
    { BATTLE_EVENT_TARGET_DEFENSE, HandlerEviolite },
};

static const BattleEventHandlerEntry *EventAddEviolite(u32 *priority) {
    *priority = NELEMS(sHandlersEviolite);
    return sHandlersEviolite;
}

static void HandlerEviolite(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId && CheckEvolution(flow, monId)) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, FX32_CONST(1.5));
    }
}

static const BattleEventHandlerEntry sHandlersRockyHelmet[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerRockyHelmet },
};

static const BattleEventHandlerEntry *EventAddRockyHelmet(u32 *priority) {
    *priority = NELEMS(sHandlersRockyHelmet);
    return sHandlersRockyHelmet;
}

static void HandlerRockyHelmet(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerDamageParam *param;
    BattleMon *attacker;
    u8 divisor;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 &&
        getMoveFlag(BattleEventVar_GetValue(BATTLE_EVAR_MOVE), 0)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, monId);
        param->targetIndex = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        attacker = GetBattleMon(flow, param->targetIndex);
        divisor = CommonGetItemParam(item, 2);
        param->amount = DivideMaxHPZeroCheck(attacker, divisor);
        BattleHandler_StringSetup(&param->string, 2, 0x1a8);
        BattleHandler_AddArg(&param->string, param->targetIndex);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersAirBalloon[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerAirBalloonMemberIn },
    { BATTLE_EVENT_CHECK_FLOATING, HandlerAirBalloonCheckFlying },
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerAirBalloonDamageReaction },
};

static const BattleEventHandlerEntry *EventAddAirBalloon(u32 *priority) {
    *priority = NELEMS(sHandlersAirBalloon);
    return sHandlersAirBalloon;
}

static void HandlerAirBalloonMemberIn(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && !IsFieldEffectActive(FIELD_CONDITION_GRAVITY)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&param->string, 2, 0x198);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static void HandlerAirBalloonCheckFlying(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FLAG, 1);
    }
}

static void HandlerAirBalloonDamageReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerSetItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_ITEM, monId);
        param->targetIndex = monId;
        param->item = ITEM_NONE;
        BattleHandler_StringSetup(&param->string, 2, 0x19b);
        BattleHandler_AddArg(&param->string, monId);
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersRedCard[] = {
    { 0x83, HandlerRedCard },
};

static const BattleEventHandlerEntry *EventAddRedCard(u32 *priority) {
    *priority = NELEMS(sHandlersRedCard);
    return sHandlersRedCard;
}

static void HandlerRedCard(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    u8 attackerId;
    BattleHandlerConsumeItemParam *consumeParam;
    BattleHandlerForceSwitchParam *switchParam;

    if (IsEventTargetMon(monId)) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
        if (BattleServerFlow_GetMonBattlePosition(flow, attackerId) != BATTLE_POSITION_NONE &&
            BattleEventVar_GetValue(BATTLE_EVAR_DELAYED_FLAG) == 0 &&
            BattleServerFlow_HasReserveMon(flow, attackerId) && !BattleServerFlow_CheckMatchup(flow)) {
            consumeParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_CONSUME_ITEM, monId);
            BattleHandler_StringSetup(&consumeParam->string, 2, 0x1a1);
            BattleHandler_AddArg(&consumeParam->string, monId);
            BattleHandler_AddArg(&consumeParam->string, attackerId);
            BattleHandler_PopWork(flow, consumeParam);
            switchParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_FORCE_SWITCH, monId);
            switchParam->targetIndex = BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER);
            switchParam->ignoreLevel = 1;
            switchParam->effect = BATTLE_VIEW_EFFECT_DRAGON_TAIL_OUT;
            BattleHandler_PopWork(flow, switchParam);
        }
    }
}

static const BattleEventHandlerEntry sHandlersRingTarget[] = {
    { BATTLE_EVENT_CHECK_TYPE_EFFECTIVENESS, HandlerRingTarget },
};

static const BattleEventHandlerEntry *EventAddRingTarget(u32 *priority) {
    *priority = NELEMS(sHandlersRingTarget);
    return sHandlersRingTarget;
}

static void HandlerRingTarget(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (!BattleServerFlow_IsSimulating(flow) && BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId) {
        BattleEventVar_RewriteValue(0x4b, 1);
    }
}

static const BattleEventHandlerEntry sHandlersBindingBand[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CONTINUE, HandlerBindingBand },
};

static const BattleEventHandlerEntry *EventAddBindingBand(u32 *priority) {
    *priority = NELEMS(sHandlersBindingBand);
    return sHandlersBindingBand;
}

static void HandlerBindingBand(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleCondition condition;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId) {
        condition.raw = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION_PARAM);
        SetConditionFlag(&condition, 1);
        BattleEventVar_RewriteValue(BATTLE_EVAR_CONDITION_PARAM, condition.raw);
    }
}

static const BattleEventHandlerEntry sHandlersAbsorbBulb[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerAbsorbBulbDamageReaction },
    { BATTLE_EVENT_USE_ITEM, HandlerAbsorbBulbUse },
};

static const BattleEventHandlerEntry *EventAddAbsorbBulb(u32 *priority) {
    *priority = NELEMS(sHandlersAbsorbBulb);
    return sHandlersAbsorbBulb;
}

static void HandlerAbsorbBulbDamageReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == TYPE_WATER &&
        IsStatChangeValid(GetBattleMon(flow, monId), BATTLEMON_SP_ATTACK_STAGE, 1)) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerAbsorbBulbUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->count = 1;
        param->monIds[0] = monId;
        param->stat = BATTLEMON_SP_ATTACK_STAGE;
        param->change = 1;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersCellBattery[] = {
    { BATTLE_EVENT_DAMAGE_REACTION, HandlerCellBatteryDamageReaction },
    { BATTLE_EVENT_USE_ITEM, HandlerCellBatteryUse },
};

static const BattleEventHandlerEntry *EventAddCellBattery(u32 *priority) {
    *priority = NELEMS(sHandlersCellBattery);
    return sHandlersCellBattery;
}

static void HandlerCellBatteryDamageReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_SUBSTITUTE_FLAG) == 0 &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == TYPE_ELECTRIC &&
        IsStatChangeValid(GetBattleMon(flow, monId), BATTLEMON_ATTACK_STAGE, 1)) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerCellBatteryUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerStatChangeParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->count = 1;
        param->monIds[0] = monId;
        param->stat = BATTLEMON_ATTACK_STAGE;
        param->change = 1;
        BattleHandler_PopWork(flow, param);
    }
}

static const BattleEventHandlerEntry sHandlersEjectButton[] = {
    { 0x83, HandlerEjectButtonReaction },
    { BATTLE_EVENT_USE_ITEM, HandlerEjectButtonUse },
};

static const BattleEventHandlerEntry *EventAddEjectButton(u32 *priority) {
    *priority = NELEMS(sHandlersEjectButton);
    return sHandlersEjectButton;
}

static void HandlerEjectButtonReaction(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (IsEventTargetMon(monId) && BattleEventVar_GetValue(BATTLE_EVAR_DELAYED_FLAG) == 0 &&
        !BattleServerFlow_IsInSkyDrop(flow, monId) && !BattleServerFlow_CheckMatchup(flow) &&
        !IsMonSwitchingOut(flow) && BattleServerFlow_HasReserveMon(flow, monId) && ServerControl_TrySetOnceFlag(flow)) {
        ItemEvent_PushRun(item, flow, monId);
    }
}

static void HandlerEjectButtonUse(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    BattleHandlerMessageParam *messageParam;
    BattleHandlerSwitchParam *switchParam;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == monId && BattleServerFlow_HasReserveMon(flow, monId)) {
        messageParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&messageParam->string, 2, 0x19e);
        BattleHandler_AddArg(&messageParam->string, monId);
        BattleHandler_PopWork(flow, messageParam);
        switchParam = BattleHandler_PushWork(flow, BATTLE_HANDLER_SWITCH, monId);
        switchParam->monIndex = monId;
        BattleHandler_PopWork(flow, switchParam);
    }
}

static const BattleEventHandlerEntry sHandlersFireGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerFireGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerFireGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddFireGem(u32 *priority) {
    *priority = NELEMS(sHandlersFireGem);
    return sHandlersFireGem;
}

static void HandlerFireGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_FIRE);
}

static void HandlerFireGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_FIRE);
}

static const BattleEventHandlerEntry sHandlersWaterGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerWaterGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerWaterGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddWaterGem(u32 *priority) {
    *priority = NELEMS(sHandlersWaterGem);
    return sHandlersWaterGem;
}

static void HandlerWaterGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_WATER);
}

static void HandlerWaterGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_WATER);
}

static const BattleEventHandlerEntry sHandlersElectricGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerElectricGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerElectricGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddElectricGem(u32 *priority) {
    *priority = NELEMS(sHandlersElectricGem);
    return sHandlersElectricGem;
}

static void HandlerElectricGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_ELECTRIC);
}

static void HandlerElectricGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_ELECTRIC);
}

static const BattleEventHandlerEntry sHandlersGrassGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerGrassGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerGrassGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddGrassGem(u32 *priority) {
    *priority = NELEMS(sHandlersGrassGem);
    return sHandlersGrassGem;
}

static void HandlerGrassGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_GRASS);
}

static void HandlerGrassGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_GRASS);
}

static const BattleEventHandlerEntry sHandlersIceGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerIceGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerIceGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddIceGem(u32 *priority) {
    *priority = NELEMS(sHandlersIceGem);
    return sHandlersIceGem;
}

static void HandlerIceGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_ICE);
}

static void HandlerIceGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_ICE);
}

static const BattleEventHandlerEntry sHandlersFightingGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerFightingGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerFightingGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddFightingGem(u32 *priority) {
    *priority = NELEMS(sHandlersFightingGem);
    return sHandlersFightingGem;
}

static void HandlerFightingGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_FIGHTING);
}

static void HandlerFightingGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_FIGHTING);
}

static const BattleEventHandlerEntry sHandlersPoisonGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerPoisonGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerPoisonGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddPoisonGem(u32 *priority) {
    *priority = NELEMS(sHandlersPoisonGem);
    return sHandlersPoisonGem;
}

static void HandlerPoisonGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_POISON);
}

static void HandlerPoisonGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_POISON);
}

static const BattleEventHandlerEntry sHandlersGroundGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerGroundGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerGroundGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddGroundGem(u32 *priority) {
    *priority = NELEMS(sHandlersGroundGem);
    return sHandlersGroundGem;
}

static void HandlerGroundGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_GROUND);
}

static void HandlerGroundGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_GROUND);
}

static const BattleEventHandlerEntry sHandlersFlyingGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerFlyingGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerFlyingGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddFlyingGem(u32 *priority) {
    *priority = NELEMS(sHandlersFlyingGem);
    return sHandlersFlyingGem;
}

static void HandlerFlyingGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_FLYING);
}

static void HandlerFlyingGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_FLYING);
}

static const BattleEventHandlerEntry sHandlersPsychicGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerPsychicGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerPsychicGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddPsychicGem(u32 *priority) {
    *priority = NELEMS(sHandlersPsychicGem);
    return sHandlersPsychicGem;
}

static void HandlerPsychicGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_PSYCHIC);
}

static void HandlerPsychicGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_PSYCHIC);
}

static const BattleEventHandlerEntry sHandlersBugGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerBugGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerBugGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddBugGem(u32 *priority) {
    *priority = NELEMS(sHandlersBugGem);
    return sHandlersBugGem;
}

static void HandlerBugGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_BUG);
}

static void HandlerBugGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_BUG);
}

static const BattleEventHandlerEntry sHandlersRockGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerRockGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerRockGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddRockGem(u32 *priority) {
    *priority = NELEMS(sHandlersRockGem);
    return sHandlersRockGem;
}

static void HandlerRockGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_ROCK);
}

static void HandlerRockGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_ROCK);
}

static const BattleEventHandlerEntry sHandlersGhostGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerGhostGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerGhostGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddGhostGem(u32 *priority) {
    *priority = NELEMS(sHandlersGhostGem);
    return sHandlersGhostGem;
}

static void HandlerGhostGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_GHOST);
}

static void HandlerGhostGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_GHOST);
}

static const BattleEventHandlerEntry sHandlersDragonGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerDragonGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerDragonGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddDragonGem(u32 *priority) {
    *priority = NELEMS(sHandlersDragonGem);
    return sHandlersDragonGem;
}

static void HandlerDragonGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_DRAGON);
}

static void HandlerDragonGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_DRAGON);
}

static const BattleEventHandlerEntry sHandlersDarkGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerDarkGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerDarkGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddDarkGem(u32 *priority) {
    *priority = NELEMS(sHandlersDarkGem);
    return sHandlersDarkGem;
}

static void HandlerDarkGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_DARK);
}

static void HandlerDarkGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_DARK);
}

static const BattleEventHandlerEntry sHandlersSteelGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerSteelGemDecide },
    { BATTLE_EVENT_MOVE_POWER, HandlerSteelGemPower },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddSteelGem(u32 *priority) {
    *priority = NELEMS(sHandlersSteelGem);
    return sHandlersSteelGem;
}

static void HandlerSteelGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_STEEL);
}

static void HandlerSteelGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_STEEL);
}

static const BattleEventHandlerEntry sHandlersNormalGem[] = {
    { BATTLE_EVENT_DAMAGE_PROCESS_START, HandlerNormalGemPower },
    { BATTLE_EVENT_MOVE_POWER, HandlerNormalGemDecide },
    { BATTLE_EVENT_DAMAGE_PROCESS_END, HandlerGemEnd },
};

static const BattleEventHandlerEntry *EventAddNormalGem(u32 *priority) {
    *priority = NELEMS(sHandlersNormalGem);
    return sHandlersNormalGem;
}

// swan's names for Normal Gem's handlers are swapped: this one decides, the next one powers up
static void HandlerNormalGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemDecide(item, flow, monId, work, TYPE_NORMAL);
}

static void HandlerNormalGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    CommonGemPower(item, flow, monId, work, TYPE_NORMAL);
}

static void CommonGemDecide(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u8 type) {
    u16 move;
    BattleHandlerConsumeItemParam *param;

    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == type) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        if (PML_MoveIsDamaging(move) && !IsPledgeMove(move) && !BattleEventItem_IsIsolated(item) &&
            !BattleServerFlow_IsSimulating(flow)) {
            BattleEventItem_ConvertToIsolated(item);
            param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CONSUME_ITEM, monId);
            BattleHandler_StringSetup(&param->string, 1, 0xb6);
            BattleHandler_AddArg(&param->string, BattleEventItem_GetSubID(item));
            BattleHandler_AddArg(&param->string, BattleEventVar_GetValue(BATTLE_EVAR_MOVE));
            BattleHandler_PopWork(flow, param);
            *work = 1;
        }
    }
}

static void CommonGemPower(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work, u8 type) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId &&
        BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE) == type) {
        if (*work == 1 || BattleServerFlow_IsSimulating(flow)) {
            BattleEventVar_MulValue(BATTLE_EVAR_POWER_RATIO, FX32_CONST(1.5));
        }
    }
}

static void HandlerGemEnd(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work) {
    if (BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER) == monId && *work == 1) {
        *work = 2;
    }
}
