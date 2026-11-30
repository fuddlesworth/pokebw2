#ifndef POKEBW2_BATTLE_BATTLE_HANDLER_H
#define POKEBW2_BATTLE_BATTLE_HANDLER_H

#include "types.h"
#include "battle/battle_action.h"
#include "battle/battle_action_order.h"
#include "battle/battle_pokemon_param.h"
#include "battle/record/record_battle_pokemon_set.h"
#include "battle/record/record_faint_record.h"
#include "battle/record/record_move_record.h"
#include "battle/select/select_position_pokemon.h"
#include "battle/server/server.h"
#include "battle/server/server_handler_work.h"
#include "struct_decls.h"

// The start of every handler command's parameters
typedef struct {
    u32 command : 8;
    u32 monId : 5;
    // Rounded up to 4 bytes
    u32 size : 10;
    // The bit the parameters call popup: shows the ability's popup around the command
    u32 popup : 1;
    // Skips the command when the previous one failed
    u32 checkPreviousResult : 1;
    // Skips the command when the mon has fainted
    u32 checkFainted : 1;
    u32 unk26 : 1;
    u32 unk27 : 5;
} BattleHandlerHeader;

struct BattleHandlerPopupParam {
    u32 unk00 : 8;
    u32 monId : 5;
    u32 unk13 : 19;
};

struct BattleHandlerString {
    u16 message;
    union {
        u16 flags;
        struct {
            u16 enabled : 8;
            u16 count : 7;
            u16 hasSound : 1;
        };
    };
    u32 args[8];
    u32 soundEffect;
};

// A move's parameters as the events changed them
typedef struct {
    u16 move;
    u16 originalMove;
    PokemonTypePair userType;
    u8 type;
    u8 padding07;
    u32 category;
    // How the move picks its targets, the move data's target type
    u32 targetType;
    union {
        u32 raw;
        struct {
            // Set when Magic Coat or Magic Bounce reflects the move back, which then keeps its targets
            u32 reflected : 1;
            u32 unk1 : 31;
        };
    } flags;
} BattleFlowMoveParam;

// One target's result from the damage calculation of a move
typedef struct {
    u16 damage;
    u16 monId : 5;
    u16 effectiveness : 4;
    // What let the target endure the hit (ServerEvent_CheckEndure), 0 for nothing
    u16 endureCause : 4;
    u16 critical : 1;
    u16 fixedDamage : 1;
    u16 substitute : 1;
} BattleFlowDamageEntry;

typedef struct {
    u8 count;
    u8 substituteCount;
    u8 total;
    u8 padding03;
    BattleFlowDamageEntry entries[6];
} BattleFlowDamageList;

// Where the move goes, and its effect
struct BattleMoveEffectState {
    // The move whose animation plays instead of the move's own, 0 for its own
    u16 animMove;
    u8 position1;
    u8 pos2;
    u8 index;
    u8 enabled : 1;
    // Set once ServerControl_PutMoveAnimation has queued the animation
    u8 animShown : 1;
    u8 unk052 : 6;
};

// How many times a move hits, and how its hits are checked
typedef struct {
    u8 count;
    u8 hitsDone;
    // Whether each hit checks its accuracy again
    u8 checkEachHit;
    u8 multiHit;
    u8 padding04;
    // The effectiveness the message after the hits gives: the first hit's other than normal
    u8 effectiveness;
} BattleFlowHitWork;

// The experience one party mon gets for a faint
typedef struct {
    u32 exp;
    // Set when a traded mon or a Lucky Egg raised it
    u8 boosted;
    // The effort values it gained
    u8 hp;
    u8 attack;
    u8 defense;
    u8 speed;
    u8 specialAttack;
    u8 specialDefense;
    u8 padding0B;
} BattleFlowExpEntry;

typedef struct {
    // The event work area, not read by the flow (aletheia's EventParamBuf.work)
    u8 work[0x220];
    // Cleared before the side table is initialized (ServerControl_ClearPendingCounter)
    u32 pendingCounter;
} BattleFlowEventParamBuf;

// Mons that react to a move, with their targets
typedef struct {
    u8 count;
    u8 monIds[6];
    // The targets' positions and mon IDs
    u8 targets[6];
    u8 targetIds[6];
} BattleFlowReactionList;

// Client IDs the flow collected, such as those that must switch in
typedef struct {
    u8 count;
    u8 clientIds[4];
    u8 padding05;
} BattleFlowClientList;

// One level of the flow's work, kept for each level of nested handler calls; the flow's pointers point into the
// current one
typedef struct {
    // Mon sets in overlay 169's format
    BattleMonSet monSets[7];
    BattleMoveEffectState moveEffect;
    BattleFlowMoveParam moveParams[2];
    BattleFlowHitWork hitWork;
    BattleFlowReactionList reactionLists[2];
    BattleFlowDamageList damageLists[2];
    u8 targetPosition;
    u8 onceFlag;
    u8 failMessageShown;
} BattleFlowWorkFrame;

struct BattleServerFlow {
    BattleServer *server;
    BattleMainModule *mainModule;
    BattlePokemonCon *pokemonCon;
    BattleServerCommandQueue *queue;
    u32 turnCount;
    // What the turn being run ends with, a BTL_FLOW_RESULT_*
    u32 result;
    // Whether it is a link battle's (BattleMain_IsCommCompetitor)
    u32 commCompetitor;
    BattleMoveRecord moveRecord;
    BattleFaintRecord faintRecord;
    ArcTool *evolutionData;
    BattleMoveEffectState *moveEffect;
    // The mons that steal the move being used, as with Snatch, and those that reflect it, as with Magic Coat
    BattleFlowReactionList *stealList;
    BattleFlowReactionList *reflectList;
    BattleFlowHitWork *hitWork;
    BattleClientIDList clientIdList;
    BattleMonLevelUp levelUp;
    BattleFlowClientList switchInClients;
    // The action order's scratch, cleared at init (aletheia's actOrderScratch)
    u8 actionOrderScratch[0x2a0];
    // Above 0 while the AI's damage calculations run the flow (BattleServerFlow_IsSimulating)
    u32 simulationDepth;
    u32 serial;
    // Set once a turn's or a switch's run has set up, which its next calls go on from
    u8 runStarted;
    u8 unusedFlag;
    u8 turnCheckSequence;
    // The position of the move's one target, BATTLE_POSITION_NONE when it has several or none
    u8 targetPosition;
    HeapID heapId;
    u8 actionOrderCount;
    // The index of the action order's next entry to run
    u8 nextAction;
    // The position of the Pokémon a ball caught
    u8 capturePosition;
    u8 revivedCount;
    // The player's failed escapes, which raise the chance of the next
    u8 escapeAttempts;
    u8 unusedByte;
    // The mons that strike a mon switching out, such as with Pursuit
    u8 interruptCount;
    // The target of the multi-hit move being used, whose faint message waits for the hits' end; 0x1f for none
    u8 multiHitTargetId;
    // Set while the moves of the mons that strike a mon switching out run
    u8 monSwitchingOut : 1;
    u8 windowBgmPlayed : 1;
    u8 escapeMessageShown : 1;
    // ServerControl_TrySetOnceFlag's
    u8 onceFlag : 1;
    u8 failMessageShown : 1;
    u8 healBlockMessageShown : 1;
    u8 reservedFlag6 : 1;
    u8 reservedFlag7 : 1;
    u8 interruptMonIds[6];
    u8 revivedMonIds[0x18];
    // Per mon ID, cleared when the mon is revived
    u8 faintRecorded[24];
    // Per mon ID, set when the mon switches in until ServerControl_AfterSwitchIn runs its switch-in events
    u8 switchInPending[24];
    u8 switchCounts[4];
    u8 padding7DD[3];
    ActionOrderEntry actionOrder[6];
    // Where an entry is kept while the order is reshuffled
    ActionOrderEntry tempEntry;
    // Mon sets in overlay 169's format: the move's targets, and the ones that have not fainted
    BattleMonSet *targets;
    BattleMonSet *liveTargets;
    // The targets on the attacker's side and on the other, which are damaged apart
    BattleMonSet *allyTargets;
    BattleMonSet *foeTargets;
    BattleMonSet *damagedMons;
    // The targets of a stolen or reflected move
    BattleMonSet *reactionTargets;
    // A set for one use at a time: the speed order of a field effect's end, a delayed move's one target
    BattleMonSet *tempMons;
    BattleFlowDamageList *allyDamages;
    BattleFlowDamageList *foeDamages;
    BattleFlowWorkFrame frames[7];
    u32 frameDepth;
    // The mons that came in this turn, in overlay 169's format
    BattleMonSet switchedInMons;
    // The parameters of the move being used, and of the move picked when that one calls another
    BattleFlowMoveParam *moveParam;
    BattleFlowMoveParam *selectedMoveParam;
    BattlePositionPokemon positionPokemon;
    u8 padding1AD0[0x14];
    BattleHandlerString message;
    BattleFlowExpEntry expEntries[6];
    BattleFlowEventParamBuf eventParamBuf;
    BattleActionState actionState;
    u8 padding1F70[8];
    u16 lastUsedMove;
    u8 padding1F7A[2];
    // What ServerControl_CheckObedience returned for the fight being run
    u32 obedience;
    // How often the player's mons and their opponents hit each other for no effect, super or not very effectively
    u16 effectivenessCounts[6];
    u32 effectivenessTable[24];
    // Once-per-turn flags: [0] guards ServerControl_BeforeFirstFight, [1] is reset when the hits run (aletheia's
    // turnOnceFlags)
    u8 turnOnceFlags[4];
    u8 handlerWork[0x140];
    // CheckScriptedBattleRules's result, negated
    u32 scriptedRulesOutcome;
};

struct BattleHandlerAbilityChangeParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 unk24 : 8;
    u16 ability;
    u8 targetIndex;
    u8 force;
    u8 announce;
    u8 padding09[3];
    BattleHandlerString string;
};

struct BattleHandlerAddSideEffectParam {
    BattleHandlerHeader header;
    u32 effect;
    BattleCondition cont;
    u8 side;
    BattleHandlerString string;
};

// A set of flags whose first byte is its size in bytes
static inline BOOL BattleHandler_IsFlagSet(const u8 *flags, u32 index) {
    u8 byte = (index >> 3) + 1;
    u8 bit = index & 7;

    if (byte < flags[0]) {
        if (flags[byte] & (1 << bit)) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

// Clears a set of flags whose first byte is its size in bytes
static inline void BattleHandler_InitFlags(u8 *flags, u32 size) {
    u32 i;

    flags[0] = size;
    for (i = 1; i < size; i++) {
        flags[i] = 0;
    }
}

static inline void BattleHandler_SetFlag(u8 *flags, u32 index) {
    u8 byte = (index >> 3) + 1;
    u8 bit = index & 7;

    if (byte < flags[0]) {
        flags[byte] |= 1 << bit;
    }
}

struct BattleHandlerRemoveSideEffectParam {
    BattleHandlerHeader header;
    u8 effects[3];
    u8 side;
};

struct BattleHandlerPositionEffectParam {
    BattleHandlerHeader header;
    u32 effect;
    u8 pos;
    u32 args[4];
    u8 argCount;
};

struct BattleHandlerUpdateMoveParam {
    BattleHandlerHeader header;
    u8 monIndex;
    u8 slot;
    u8 maxPP;
    u8 updateCurrent;
    u16 move;
};

struct BattleHandlerForceSwitchParam {
    BattleHandlerHeader header;
    u16 effect;
    u8 targetIndex;
    u8 forced : 4;
    u8 ignoreLevel : 4;
    BattleHandlerString string;
};

struct BattleHandlerEffectAtPositionParam {
    BattleHandlerHeader header;
    u16 effect;
    u8 position1;
    u8 pos2;
    u16 reserve;
    u8 reserved;
    u8 hideMessageWindow;
    BattleHandlerString string;
};

struct BattleHandlerDelayMoveDamageParam {
    BattleHandlerHeader header;
    u8 attackerIndex;
    u8 targetIndex;
    u16 move;
};

struct BattleHandlerSetStatStageParam {
    BattleHandlerHeader header;
    u8 monIndex;
    u8 attack;
    u8 defense;
    u8 specialAttack;
    u8 specialDefense;
    u8 speed;
    u8 accuracy;
    u8 evasion;
};

// The stats it sets, as with Power Split and Guard Split
struct BattleHandlerSetStatusParam {
    BattleHandlerHeader header;
    u16 attack;
    u16 defense;
    u16 specialAttack;
    u16 specialDefense;
    u16 speed;
    u8 monIndex;
    u8 setAttack : 1;
    u8 setDefense : 1;
    u8 setSpecialAttack : 1;
    u8 setSpecialDefense : 1;
    u8 setSpeed : 1;
    u8 unk0f5 : 3;
    BattleHandlerString string;
};

struct BattleHandlerAddConditionParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 unk24 : 8;
    u32 condition;
    BattleCondition value;
    u8 showFail;
    // Shows no message of its own when there's no string
    u8 noMessage;
    u8 skipItemReaction;
    u8 targetIndex;
    u8 overwrite;
    BattleHandlerString string;
};
struct BattleHandlerAddFieldEffectParam {
    u32 unk00;
    u32 effect;
    BattleCondition value;
    u8 duration;
    u8 padding0D[3];
    BattleHandlerString string;
};

struct BattleHandlerBatonPassParam {
    u32 unk00;
    u8 sourceMonIndex;
    u8 targetMonIndex;
};

struct BattleHandlerChangeFormParam {
    u32 unk00 : 23;
    u32 popup : 1;
    u32 unk18 : 8;
    u8 monIndex;
    u8 form;
    u8 padding06[2];
    BattleHandlerString string;
};

struct BattleHandlerChangeHPParam {
    BattleHandlerHeader header;
    u8 count;
    u8 suppress;
    u8 skipReaction;
    u8 monIds[9];
    u32 hpChanges[6];
};

struct BattleHandlerChangeTypeParam {
    u32 unk00;
    u16 type;
    u8 monIndex;
    u8 suppressMessage;
};

struct BattleHandlerChangeWeatherParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 unk24 : 8;
    u8 weather;
    u8 duration;
    u8 notifyAirLock;
    u8 padding07;
    BattleHandlerString string;
};

struct BattleHandlerCheckHeldItemParam {
    BattleHandlerHeader header;
    u8 monIndex;
    u8 padding05[3];
    u32 reaction;
};

struct BattleHandlerConsumeItemParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 19;
    u32 skipDisplay;
    BattleHandlerString string;
};

struct BattleHandlerCureConditionParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 checkPreviousResult : 1;
    u32 checkFainted : 1;
    u32 unk26 : 6;
    u32 condition;
    u8 monIds[12];
    u8 count;
    u8 useString;
    u8 padding16[2];
    BattleHandlerString string;
};

struct BattleHandlerRecoverHPParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 checkPreviousResult : 1;
    u32 unk25 : 7;
    u16 amount;
    u8 targetIndex;
    // Recovers without the checks for Heal Block and the like
    u8 skipCheck;
    BattleHandlerString string;
};

struct BattleHandlerDamageParam {
    u32 unk00 : 8;
    u32 sourceIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 unk24 : 8;
    u16 amount;
    u8 targetIndex;
    u8 checkSemi : 1;
    u8 showViewEffect : 1;
    u8 unkFlags : 6;
    u16 effect;
    u8 effectArg1;
    u8 effectArg2;
    BattleHandlerString string;
};

struct BattleHandlerPPParam {
    BattleHandlerHeader header;
    u8 amount;
    u8 monIndex;
    u8 moveIndex;
    // Changes the PP of the moves the mon has now rather than its original ones, as after Transform
    u8 currentMoves : 1;
    u8 allowFainted : 1;
    u8 unk09 : 6;
    BattleHandlerString string;
};

struct BattleHandlerDrainParam {
    BattleHandlerHeader header;
    u16 amount;
    u8 monIndex;
    u8 sourceIndex;
    BattleHandlerString string;
};

struct BattleHandlerFaintParam {
    u32 unk00;
    u8 monIndex;
    u8 force;
    u8 padding06[2];
    BattleHandlerString string;
};

struct BattleHandlerFlagParam {
    BattleHandlerHeader header;
    u32 flag;
    u8 monIndex;
};

struct BattleHandlerFlinchParam {
    u32 unk00;
    u8 monIndex;
    u8 flag;
};

struct BattleHandlerForceUseItemParam {
    u32 unk00 : 8;
    u32 monIndex2 : 5;
    u32 unk13 : 11;
    u32 checkPreviousResult : 1;
    u32 unk25 : 7;
    u8 monIndex;
    u8 padding05;
    u16 item;
};

struct BattleHandlerGravityCheckParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 19;
};

struct BattleHandlerHideTurnParam {
    u32 unk00;
    u8 monIndex;
    u8 padding05[3];
    u32 flag;
    BattleHandlerString string;
};

struct BattleHandlerIllusionBreakParam {
    u32 unk00;
    u8 monIndex;
    u8 padding05[3];
    BattleHandlerString string;
};

struct BattleHandlerInterruptParam {
    u32 unk00;
    union {
        u8 monId;
        u16 moveId;
    };
    u16 padding06;
    BattleHandlerString string;
};

struct BattleHandlerMessageParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 checkPreviousResult : 1;
    u32 unk25 : 7;
    BattleHandlerString string;
};

struct BattleHandlerMoveEffectParam {
    BattleHandlerHeader header;
    u8 index;
};

struct BattleHandlerQuitBattleParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 19;
};

struct BattleHandlerRecoverStatStageParam {
    u32 unk00;
    u8 monIndex;
};

struct BattleHandlerRemoveFieldEffectParam {
    u32 unk00;
    u32 effect;
};

struct BattleHandlerResetStatStageParam {
    u32 unk00;
    u8 count;
    u8 monIndices[6];
};

struct BattleHandlerReviveParam {
    u32 unk00;
    u8 monIndex;
    u8 padding05;
    u16 amount;
    BattleHandlerString string;
};

struct BattleHandlerSetCounterParam {
    BattleHandlerHeader header;
    u8 monIndex;
    u8 counter;
    u8 value;
};

struct BattleHandlerSetItemParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 unk24 : 8;
    u16 item;
    u8 targetIndex;
    u8 clearConsumed;
    u8 clearOtherConsumed;
    u8 otherIndex;
    u8 padding0A[2];
    BattleHandlerString string;
};

struct BattleHandlerSetWeightParam {
    u32 unk00;
    u8 monIndex;
    u8 padding05;
    u16 weight;
    BattleHandlerString string;
};

struct BattleHandlerStatChangeParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 unk24 : 8;
    u32 stat;
    u32 value;
    s8 change;
    u8 flag;
    // Shows why the change fails (ServerControl_StatChangeCore's showFail)
    u8 showFail;
    u8 count;
    u8 monIds[8];
    BattleHandlerString string;
};

struct BattleHandlerSwapItemParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 unk24 : 8;
    u8 otherIndex;
    u8 padding05[3];
    BattleHandlerString firstString;
    BattleHandlerString secondString;
    BattleHandlerString thirdString;
};

struct BattleHandlerSwapPokemonParam {
    u32 unk00;
    u8 firstMonIndex;
    u8 secondMonIndex;
    u8 padding06[2];
    BattleHandlerString string;
};

struct BattleHandlerSwitchParam {
    BattleHandlerHeader header;
    BattleHandlerString firstString;
    BattleHandlerString secondString;
    u8 monIndex;
    u8 flag;
};

struct BattleHandlerTransformParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 10;
    u32 popup : 1;
    u32 unk24 : 8;
    u8 targetIndex;
    u8 padding05[3];
    BattleHandlerString string;
};

struct BattleHandlerUseHeldItemParam {
    u32 unk00 : 8;
    u32 monIndex : 5;
    u32 unk13 : 19;
    u32 checkFullHp : 1;
    u32 allowFainted : 1;
    u32 unk22 : 30;
};

void BattleHandler_StringClear(BattleHandlerString *string);
BOOL BattleHandler_StringIsEnabled(const BattleHandlerString *string);
void BattleHandler_StringSetup(BattleHandlerString *string, u32 enabled, u16 message);
void BattleHandler_AddArg(BattleHandlerString *string, u32 arg);
void BattleHandler_AddSoundEffect(BattleHandlerString *string, u32 soundEffect);

// The commands of the handlers' work (BattleHandler_PushWork), each run by the BattleHandler_* function of its name
// (BattleHandler_Execute)
// 13 has no handler
enum {
    BATTLE_HANDLER_USE_HELD_ITEM,
    BATTLE_HANDLER_USE_ITEM_ANIM,
    BATTLE_HANDLER_ABILITY_POPUP_ADD,
    BATTLE_HANDLER_ABILITY_POPUP_REMOVE,
    BATTLE_HANDLER_MESSAGE,
    BATTLE_HANDLER_RECOVER_HP,
    BATTLE_HANDLER_DRAIN,
    BATTLE_HANDLER_DAMAGE,
    BATTLE_HANDLER_CHANGE_HP,
    BATTLE_HANDLER_RECOVER_PP,
    BATTLE_HANDLER_DECREMENT_PP,
    BATTLE_HANDLER_CURE_CONDITION,
    BATTLE_HANDLER_ADD_CONDITION,
    BATTLE_HANDLER_STAT_CHANGE = 14,
    BATTLE_HANDLER_SET_STAT_STAGE,
    BATTLE_HANDLER_RESET_STAT_STAGE,
    BATTLE_HANDLER_SET_STATUS,
    BATTLE_HANDLER_RECOVER_STAT_STAGE,
    BATTLE_HANDLER_FAINT,
    BATTLE_HANDLER_CHANGE_TYPE,
    BATTLE_HANDLER_SET_TURN_FLAG,
    BATTLE_HANDLER_RESET_TURN_FLAG,
    BATTLE_HANDLER_SET_CONTINUE_FLAG,
    BATTLE_HANDLER_RESET_CONTINUE_FLAG,
    BATTLE_HANDLER_ADD_SIDE_EFFECT,
    BATTLE_HANDLER_REMOVE_SIDE_EFFECT,
    BATTLE_HANDLER_ADD_FIELD_EFFECT,
    BATTLE_HANDLER_REMOVE_FIELD_EFFECT,
    BATTLE_HANDLER_CHANGE_WEATHER,
    BATTLE_HANDLER_ADD_POSITION_EFFECT,
    BATTLE_HANDLER_ABILITY_CHANGE,
    BATTLE_HANDLER_SET_ITEM,
    BATTLE_HANDLER_CHECK_HELD_ITEM,
    BATTLE_HANDLER_FORCE_USE_ITEM,
    BATTLE_HANDLER_CONSUME_ITEM,
    BATTLE_HANDLER_SWAP_ITEM,
    BATTLE_HANDLER_UPDATE_MOVE,
    BATTLE_HANDLER_SET_COUNTER,
    BATTLE_HANDLER_DELAY_MOVE_DAMAGE,
    BATTLE_HANDLER_QUIT_BATTLE,
    BATTLE_HANDLER_SWITCH,
    BATTLE_HANDLER_BATON_PASS,
    BATTLE_HANDLER_FLINCH,
    BATTLE_HANDLER_REVIVE,
    BATTLE_HANDLER_SET_WEIGHT,
    BATTLE_HANDLER_FORCE_SWITCH,
    BATTLE_HANDLER_INTERRUPT_ACTION,
    BATTLE_HANDLER_INTERRUPT_MOVE,
    BATTLE_HANDLER_SEND_LAST,
    BATTLE_HANDLER_SWAP_POKEMON,
    BATTLE_HANDLER_TRANSFORM,
    BATTLE_HANDLER_ILLUSION_BREAK,
    BATTLE_HANDLER_GRAVITY_CHECK,
    BATTLE_HANDLER_HIDE_TURN_CANCEL,
    BATTLE_HANDLER_EFFECT_AT_POSITION,
    BATTLE_HANDLER_REMOVE_MESSAGE_WINDOW,
    BATTLE_HANDLER_CHANGE_FORM,
    BATTLE_HANDLER_SET_MOVE_EFFECT_INDEX,
    BATTLE_HANDLER_SET_MOVE_EFFECT_ENABLE,
};

void *BattleHandler_PushWork(BattleServerFlow *flow, u32 command, u32 monId);
void BattleHandler_PushRun(BattleServerFlow *flow, u32 command, u32 monId);
void BattleHandler_PopWork(BattleServerFlow *flow, void *work);
u32 BattleHandler_Result(BattleServerFlow *handler);
void BattleHandler_Execute(BattleServerFlow *flow, void *work);
u32 BattleServerFlow_GetHandlerResult(BattleServerFlow *flow);
u8 BattleHandler_UseItemAnim(BattleServerFlow *handler, BattleHandlerHeader *param);
u8 BattleHandler_AbilityPopupAdd(BattleServerFlow *handler, BattleHandlerHeader *param);
u8 BattleHandler_RecoverHP(BattleServerFlow *handler, const BattleHandlerRecoverHPParam *param, u16 itemId);
u8 BattleHandler_RecoverPP(BattleServerFlow *handler, const BattleHandlerPPParam *param, u16 itemId);
u8 BattleHandler_CureCondition(BattleServerFlow *handler, const struct BattleHandlerCureConditionParam *param,
                               u16 context);
u8 BattleHandler_AddCondition(BattleServerFlow *handler, const BattleHandlerAddConditionParam *param);
u8 BattleHandler_StatChange(BattleServerFlow *handler, const struct BattleHandlerStatChangeParam *param, u16 context);
u8 BattleHandler_SetStatStage(BattleServerFlow *handler, const BattleHandlerSetStatStageParam *param);
u8 BattleHandler_SetStatus(BattleServerFlow *handler, const BattleHandlerSetStatusParam *param);
u8 BattleHandler_AddSideEffect(BattleServerFlow *handler, const BattleHandlerAddSideEffectParam *param);
u8 BattleHandler_RemoveSideEffectCore(BattleServerFlow *handler, const BattleHandlerRemoveSideEffectParam *param);
u8 BattleHandler_AddPositionEffect(BattleServerFlow *handler, const BattleHandlerPositionEffectParam *param);
u8 BattleHandler_UpdateMove(BattleServerFlow *handler, const BattleHandlerUpdateMoveParam *param);
u8 BattleHandler_DelayMoveDamage(BattleServerFlow *handler, const BattleHandlerDelayMoveDamageParam *param);
u8 BattleHandler_ForceSwitch(BattleServerFlow *handler, const BattleHandlerForceSwitchParam *param);
u8 BattleHandler_EffectAtPosition(BattleServerFlow *handler, const BattleHandlerEffectAtPositionParam *param);

u8 BattleHandler_SetTurnFlag(BattleServerFlow *handler, BattleHandlerFlagParam *param);
u8 BattleHandler_ResetTurnFlag(BattleServerFlow *handler, BattleHandlerFlagParam *param);
u8 BattleHandler_SetContinueFlag(BattleServerFlow *handler, BattleHandlerFlagParam *param);
u8 BattleHandler_ResetContinueFlag(BattleServerFlow *handler, BattleHandlerFlagParam *param);
u8 BattleHandler_InterruptAction(BattleServerFlow *handler, BattleHandlerInterruptParam *param);
u8 BattleHandler_InterruptMove(BattleServerFlow *handler, BattleHandlerInterruptParam *param);
u8 BattleHandler_SendLast(BattleServerFlow *handler, BattleHandlerInterruptParam *param);
BOOL BattleHandler_SetString(BattleServerFlow *handler, const BattleHandlerString *string);
u8 BattleHandler_AbilityPopupRemove(BattleServerFlow *handler, BattleHandlerPopupParam *param);
u8 BattleHandler_HideTurnCancel(BattleServerFlow *handler, BattleHandlerHideTurnParam *param);
u8 BattleHandler_RemoveMessageWindow(BattleServerFlow *handler, BattleHandlerHeader *header);
u8 BattleHandler_ChangeForm(BattleServerFlow *handler, BattleHandlerChangeFormParam *param);
u8 BattleHandler_Flinch(BattleServerFlow *handler, BattleHandlerFlinchParam *param);
u8 BattleHandler_SetWeight(BattleServerFlow *handler, BattleHandlerSetWeightParam *param);
u8 BattleHandler_Revive(BattleServerFlow *handler, BattleHandlerReviveParam *param);
u8 BattleHandler_SetCounter(BattleServerFlow *handler, BattleHandlerSetCounterParam *param);
u8 BattleHandler_CheckHeldItem(BattleServerFlow *handler, BattleHandlerCheckHeldItemParam *param);
u8 BattleHandler_UseHeldItem(BattleServerFlow *handler, BattleHandlerUseHeldItemParam *param);
u8 BattleHandler_ConsumeItem(BattleServerFlow *handler, BattleHandlerConsumeItemParam *param);
u8 BattleHandler_QuitBattle(BattleServerFlow *handler, BattleHandlerQuitBattleParam *param);
u8 BattleHandler_Switch(BattleServerFlow *handler, BattleHandlerSwitchParam *param);
u8 BattleHandler_AddFieldEffect(BattleServerFlow *handler, BattleHandlerAddFieldEffectParam *param);
u8 BattleHandler_RemoveFieldEffect(BattleServerFlow *handler, BattleHandlerRemoveFieldEffectParam *param);
u8 BattleHandler_RecoverStatStage(BattleServerFlow *handler, BattleHandlerRecoverStatStageParam *param);
u8 BattleHandler_ResetStatStage(BattleServerFlow *handler, BattleHandlerResetStatStageParam *param);
u8 BattleHandler_Message(BattleServerFlow *handler, BattleHandlerMessageParam *param);
u8 BattleHandler_DecrementPP(BattleServerFlow *handler, BattleHandlerPPParam *param, u16 itemId);
u8 BattleHandler_ForceUseItem(BattleServerFlow *handler, BattleHandlerForceUseItemParam *param);
u8 BattleHandler_BatonPass(BattleServerFlow *handler, BattleHandlerBatonPassParam *param);
u8 BattleHandler_IllusionBreak(BattleServerFlow *handler, BattleHandlerIllusionBreakParam *param);
u8 BattleHandler_SwapPokemon(BattleServerFlow *handler, BattleHandlerSwapPokemonParam *param);
u8 BattleHandler_ChangeWeather(BattleServerFlow *handler, BattleHandlerChangeWeatherParam *param);
u8 BattleHandler_GravityCheck(BattleServerFlow *handler, BattleHandlerGravityCheckParam *param);
u8 BattleHandler_Transform(BattleServerFlow *handler, BattleHandlerTransformParam *param);
u8 BattleHandler_SetItem(BattleServerFlow *handler, BattleHandlerSetItemParam *param);
u8 BattleHandler_SwapItem(BattleServerFlow *handler, BattleHandlerSwapItemParam *param);
u8 BattleHandler_Drain(BattleServerFlow *handler, BattleHandlerDrainParam *param, u16 itemId);
u8 BattleHandler_Damage(BattleServerFlow *handler, BattleHandlerDamageParam *param);
u8 BattleHandler_ChangeHP(BattleServerFlow *handler, BattleHandlerChangeHPParam *param);
u8 BattleHandler_Faint(BattleServerFlow *handler, BattleHandlerFaintParam *param);
u8 BattleHandler_ChangeType(BattleServerFlow *handler, BattleHandlerChangeTypeParam *param);
u8 BattleHandler_AbilityChange(BattleServerFlow *handler, BattleHandlerAbilityChangeParam *param);
BOOL func_ov167_021ad204(u16 species);
u8 HandlerGetAlivePartyCount(BattleServerFlow *handler, u16 code, u8 *monIds);
u8 BattleServerFlow_GetMonBattlePosition(BattleServerFlow *flow, u8 monId);
u8 *BattleServerFlow_GetHandlerWork(BattleServerFlow *flow, u32 size);

u8 BattleHandler_SetMoveEffectIndex(BattleServerFlow *handler, BattleHandlerMoveEffectParam *param);
u8 BattleHandler_SetMoveEffectEnable(BattleServerFlow *handler, BattleHandlerHeader *header);

#endif // POKEBW2_BATTLE_BATTLE_HANDLER_H
