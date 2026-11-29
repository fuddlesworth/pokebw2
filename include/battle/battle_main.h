#ifndef POKEBW2_BATTLE_BATTLE_MAIN_H
#define POKEBW2_BATTLE_BATTLE_MAIN_H

#include "types.h"
#include "battle/battle_record.h"
#include "battle/server/server_calculation.h"
#include "constants/battle.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"
#include "system/battle/battle_setup.h"

// What IsAdjacentOpponent looks up for a position
struct AdjacentOpponentData {
    u16 count1;
    u16 count2;
    u8 list1[3];
    u8 list2[3];
};

// The battle positions, 0 to 5. Even positions are on one side and odd positions on the other
#define BATTLE_POSITION_MAX 6

// Layout reconstructed from the party accessors in the game code.
struct BattleParty {
    BattleMon *mons[6];
    u8 count;
    u8 padding19[3];
};

// The parties of the four clients and every BattleMon by mon ID, 0xe8 bytes as the main module holds two
struct BtlPokeCon {
    BtlMainModule *mainModule;
    BattleParty parties[4];
    // The parties the clients' Pokémon come from
    PokeParty *srcParties[4];
    BattleMon *mons[24];
    // Whether it is the server's, whose parties are copies of the clients' (GetClientSrcParty)
    u32 forServer;
};

// A buffer of the main module that BattleMain_LoadStudioData allocates with the movie's rules
typedef struct {
    u8 unk00[8];
    // The move index that replaces the AI's choice, which a scene's choice sets; -1 for none
    s8 aiMoveIndex;
    u8 unk09[0xb];
} BattleStudioWork;

// A step of the main module's setup or cleanup, run until it returns TRUE
typedef BOOL (*BattleMainSequenceFunction)(u32 *state, BtlMainModule *mainModule);

typedef struct {
    BattleMainSequenceFunction func;
    BattleMainSequenceFunction nextFunction;
    BtlMainModule *mainModule;
    u32 state;
} BattleMainSequence;

// What the clients of a link battle exchange before it starts
struct BtlMainSyncData {
    MATHRandContext32 rand;
    u16 resultCount;
    u16 gameTimeLimit;
    u16 commandTimeLimit;
    u8 textSpeed;
    u8 battleSceneOff : 4;
    u8 padding : 4;
};

// A client's trainer, 0x28 bytes
typedef struct {
    PlayerInfo *playerInfo;
    StrBuf *name;
    u16 trainerClass;
    u16 trainerId;
    u32 aiFlags;
    u16 items[4];
    // The phrases the trainer says on winning and on losing
    PMSData windowWords;
    PMSData loseWords;
} BattleTrainerData;

// A choice the player is offered in a Pokestar Studios scene
typedef struct {
    // -1 for none
    s16 messageId;
    s16 messageId2;
    // The move index the foe's AI uses once the choice is made (BattleStudioWork)
    s16 aiMoveIndex;
    // The field the choice changes to, -1 for none (Studio_SetChoiceField)
    s16 field;
    s16 points;
    s16 unk0A;
} BattleStudioChoice;

// One entry of a Pokestar Studios movie's script
typedef struct {
    // The turn the scene plays at; 100 and 101 are the endings', which score its points
    s16 turn;
    // The choice recorded before that the scene follows, -1 for any
    s16 requiredChoice;
    // What else starts it, -1 for nothing else: 0 the faint of the species triggerValue, 1 the use of the move
    // triggerValue, and at turn 101 the outcome of the battle (Studio_FindScene)
    s16 trigger;
    s16 triggerValue;
    // How the audience reacts to the scene's choices (StudioScore_AddChoicePoints)
    s16 reaction;
    // The points the scene adds to the score; 60 and more make the ending strange (Studio_DecideEnding)
    s16 points;
    // The messages of two kinds, by step, which the cut-ins' message command picks between
    s16 messages[2][10];
    // The script event each step waits for, -1 for none
    s16 events[10];
    BattleStudioChoice choices[4];
} BattleStudioScene;

typedef struct {
    s16 turn;
    s16 value;
} BattleStudioTurnEvent;

// The rules of a scripted battle, which seem to be the Pokestar Studios movies
typedef struct {
    s16 movie;
    u8 unk02[2];
    // What the score's sum is multiplied by (StudioScore_CalculationTotal)
    s16 scoreMultiplier;
    s16 unk06;
    // Which of the studio's message files the movie uses
    s16 messageFile;
    s16 turnLimit;
    // The turns the movie should take: each turn away from it costs a point, and the turn messages change past it
    s16 targetTurnCount;
    // The scene whose end is the bad ending
    s16 badEndingScene;
    s16 rule;
    s16 species1;
    s16 species2;
    // The move the player's first action must use for rule 2's win (CheckScriptedBattleRules)
    s16 requiredMove;
    u8 unk18[0xc];
    // The field of the movie, which btlv_effect.c passes to BattleViewField_Create
    s16 field;
    u8 unk26[0xa];
    BattleStudioTurnEvent turnEvents[3];
    u8 unk3C[0x6c];
    // The two messages of each turn, -1 for none (Studio_PlayTurnMessages)
    s16 turnMessageIds1[20];
    s16 turnMessageIds2[20];
    BattleStudioScene scenes[];
} BattleScriptedRules;

struct BtlMainModule {
    BtlSetup *setup;
    BtlvCore *viewCore;
    BtlServer *server;
    // The server a link battle's client runs to check the commands it receives
    BtlServer *commandCheckServer;
    BtlClient *clients[4];
    BattleTrainerData trainers[4];
    PlayerInfo *playerInfo;
    // Which clients' main functions have returned TRUE, in a link battle the server runs
    u8 clientsDone[4];
    BtlPokeCon pokemonCons[2];
    // The parties the clients' and the server's Pokémon come from (GetClientSrcParty)
    PokeParty *clientSrcParties[4];
    PokeParty *serverSrcParties[4];
    PokeParty *tempParty;
    BtlField *field;
    // The Pokémon a wild Zoroark disguises itself as
    PartyPkm *wildIllusionPkm;
    BtlNetPartyPacket *partyPacket;
    BattleRecordReader recordReader;
    PerapVoice *chatters[4];
    MATHRandContext32 rand;
    // What the clients of a link battle agree on before it starts
    BtlMainSyncData syncData;
    u8 positionClientIds[6];
    u8 padding42E[2];
    // The prize money, which FixPrizeMoney doubles and finalizes
    u32 prizeMoney;
    u32 money;
    u32 lossMoney;
    u32 textSpeed;
    u16 gameTimeLimit;
    u16 commandTimeLimit;
    u32 result;
    BattleClientIDList clientIdList;
    BattleMainSequence seq;
    // The sequence of the link battle's setup step being run, and the brightness of the exit's fade
    s32 subSequence;
    BOOL (*mainFunction)(BtlMainModule *mainModule);
    u16 heapId;
    u8 padding46A;
    u8 clientCount;
    u8 playerClientId;
    u8 playerPosition;
    // Whether this machine runs the battle's server
    u8 isServer;
    // The player's battle style is "Set" (Config_GetBattleStyle), else "Switch"
    u8 isSetStyle;
    // The link battle's server sends the parties and trainers of npcCount NPC partners, one at a time
    u8 npcIndex;
    u8 npcCount;
    u8 npcClientId;
    u8 commError : 1;
    // Set when a link error ended the setup
    u8 setupFailed : 1;
    u8 battleSceneOff : 1;
    u8 prizeMoneyFixed : 1;
    u8 lossMoneyCalculated : 1;
    u8 skipExitBgmFadeOut : 1;
    u8 moneyDoubled : 1;
    // Set when the module set the sound volume callbacks, which it restores on exit
    u8 volumeCallbacksSet : 1;
    BattleScriptedRules *studioRules;
    BattleStudioWork *studioWork;
    PokewoodCutin *cutin;
};

// Swan's names for these two take the main module, whose first field points to the BtlSetup
u32 BattleSetup_GetBattleStyle(BtlMainModule *mainModule);
u32 IsBattleSceneOff(BtlMainModule *mainModule);
u8 GetBadgeCount(BtlMainModule *mainModule);
u32 BattleSetup_GetBattleType(BtlMainModule *mainModule);
u8 GetMultiMode(BtlMainModule *mainModule);
u8 GetCommMode(BtlMainModule *mainModule);
BOOL IsMultiMode(BtlMainModule *mainModule);
u16 GetWindowBGM(BtlMainModule *mainModule);
u16 GetStudioEndingBGM0(BtlMainModule *mainModule);
u16 GetStudioEndingBGM2(BtlMainModule *mainModule);
u32 BattleSetup_IsBattleType(BtlMainModule *mainModule, u32 flag);
u8 IsRecordPlayMode(BtlMainModule *mainModule);
void BattleMain_StoreSlotNthResult(BtlMainModule *mainModule, u8 pos);
void SetBattleResult(BtlMainModule *mainModule, u32 result);
u32 GetBattleResult(BtlMainModule *mainModule);
void AddBonusMoney(BtlMainModule *mainModule, u32 money);
void SetMoneyDoubled(BtlMainModule *mainModule);
void IncRecord(BtlMainModule *mainModule, u32 record);
BOOL IsGameTimeUp(BtlMainModule *mainModule);
BOOL BattleMain_CheckOwnWindowDone(BtlMainModule *mainModule);
u32 GetStudioMode(BtlMainModule *mainModule);
BOOL IsSwitchMode(BtlMainModule *mainModule);
u32 GetValidPositionMax(BtlMainModule *mainModule);
u32 GetActivePositionCount(BtlMainModule *mainModule);
BOOL IsActivePosition(BtlMainModule *mainModule, u32 pos);
// What the player's Run does (GetRunMode), each with its message
enum {
    // Tries to escape, as from a wild battle
    BATTLE_RUN_MODE_ESCAPE,
    // "There's no running from a Trainer battle!"
    BATTLE_RUN_MODE_NO_RUNNING,
    // Asks to forfeit, in a link battle, a facility's and a Pokéstar Studios movie's
    BATTLE_RUN_MODE_FORFEIT,
};

u32 GetRunMode(BtlMainModule *mainModule);
BtlFieldSituation *GetFieldEffectData(BtlMainModule *mainModule);

// The position at index on the same side as pos
u8 GetPositionOnSameSide(u8 pos, u8 index);
BOOL DoesClientExist(BtlMainModule *mainModule, u8 clientId);
u8 GetClientSide(BtlMainModule *mainModule, u8 clientId);
BOOL AreClientsOnOppositeSides(BtlMainModule *mainModule, u8 clientId1, u8 clientId2);
u8 BattlePositionToClientID(BtlMainModule *mainModule, u8 pos);
u8 MonIDToClientID(u8 monId);
u8 GetClientBattlePosition(BtlMainModule *mainModule, u8 clientId, u8 slot);
s32 PokemonCon_FindClientMonIndex(BtlPokeCon *pokemonCon, u8 clientId, u8 monId);
u8 MonIDToBattlePosition(BtlMainModule *mainModule, BtlPokeCon *pokemonCon, u8 monId);
// What a position's flags expand to (ExpandPositionFlags), in the high byte over the position in the low one: the
// position itself, or around it the foes, the others, its side, its allies or all of them, the adjacent ones in a
// triple battle or every one
enum {
    BATTLE_EXPOS_SELF,
    BATTLE_EXPOS_ADJACENT_FOES,
    BATTLE_EXPOS_ADJACENT_OTHERS,
    // The position and its adjacent allies
    BATTLE_EXPOS_ADJACENT_SIDE,
    BATTLE_EXPOS_ADJACENT_ALLIES,
    // The position and every adjacent one
    BATTLE_EXPOS_ADJACENT_ALL,
    BATTLE_EXPOS_ALL_FOES,
    // Every position on its side
    BATTLE_EXPOS_ALL_SIDE,
    BATTLE_EXPOS_ALL,
    // Expands as BATTLE_EXPOS_ADJACENT_ALLIES does
    BATTLE_EXPOS_9,
};

// The flags of the positions of the kind type around pos
#define BATTLE_EXPOS_FLAGS(type, pos) (((type) << 8) | (pos))

// The client ID that means no client: what GetAllyClientID returns when that client does not exist, and what a
// position or a list holds while it has no client
#define BATTLE_CLIENT_NONE 4

u8 ExpandPositionFlags(BtlMainModule *mainModule, u16 positionFlags, u8 *out);
u8 GetOpposingPosition(BtlMainModule *mainModule, u8 pos, u8 index);
u8 ExpandPositionFlagsToMonIDs(BtlMainModule *mainModule, BtlPokeCon *pokemonCon, u16 positionFlags, u8 *monIds);
u8 GetClientIDFromMonID(u8 monId);
u8 GetPositionIndexInClient(BtlMainModule *mainModule, u8 pos);
u8 GetPlayerClientID(BtlMainModule *mainModule);
u8 GetPlayerAllyClientID(BtlMainModule *mainModule);
u8 GetAllyClientID(BtlMainModule *mainModule, u8 clientId);
BOOL IsAllyClientID(u8 clientId1, u8 clientId2);
u8 GetPlayerOpponentClientID(BtlMainModule *mainModule, u8 other);
u32 GetOpponentClientID(BtlMainModule *mainModule, u8 clientId, u8 other);
void BattleClient_SubItem(BtlMainModule *mainModule, u8 clientId, u16 item);
void BattleClient_AddItem(BtlMainModule *mainModule, u8 clientId, u16 item);
void ChangeFriendshipWhenFainted(BtlMainModule *mainModule, BattleMon *mon, BOOL reason);
void ChangeFriendship(BtlMainModule *mainModule, BattleMon *mon, u32 reason);
u8 GetClientIDFromPosition(BtlMainModule *mainModule, u8 pos);
BattleMon *PokemonCon_GetPositionMonInner(const BtlPokeCon *pokemonCon, u8 pos);
BattleMon *GetClientMonData(BtlPokeCon *pokemonCon, u8 clientId, u8 monId);
BattleMon *GetPokemonParam(BtlPokeCon *pokemonCon, u8 monId);
const BattleMon *GetPokemonParamConst(const BtlPokeCon *pokemonCon, u8 monId);
// Underlying battle-type-dependent count used by GetClientBattlerCount.
u8 CalculationClientBattlerCount(BtlMainModule *mainModule, u8 clientId);
// How many of the client's Pokemon are in battle at once. They come first in the party, so this is also the index of
// the first Pokemon waiting to switch in
u8 GetClientBattlerCount(BtlMainModule *mainModule, u8 clientId);
BOOL IsAllyMonID(u8 monId1, u8 monId2);
// The side of the battle a mon ID is on: IDs from 12 are the second side's
typedef enum { BATTLE_SIDE_1ST, BATTLE_SIDE_2ND } BattleSide;
u8 GetSideFromMonID(u8 monId);
u8 GetSideFromOpposingMonID(u8 monId);
u8 GetOpposingSide(u8 side);
// Returns the opponent-position lookup entry for a battle position.
const AdjacentOpponentData *GetAdjacentOpponentData(u8 pos);
// Whether pos2 is an opponent next to position1 in a triple battle
BOOL IsAdjacentOpponent(u8 position1, u8 pos2);
BattleParty *GetClientParty(BtlPokeCon *pokemonCon, u32 clientId);
BattleParty *GetPartyData(BtlPokeCon *pokemonCon, u32 clientId);

s32 FindPartyMon(const BattleParty *party, BattleMon *mon);
s32 GetPartyPkmnEligibleForBattle(PokeParty *party);
void AddBattleMonToParty(BattleParty *party, BattleMon *mon);
void BattleParty_Clear(BattleParty *party);
void BattleParty_MoveFaintedToEnd(BattleParty *party);
u8 BattleParty_CountAliveFrom(BattleParty *party, s32 index);
BattleMon *BattleParty_GetMon(BattleParty *party, u8 index);
void BattleParty_Swap(BattleParty *party, u32 first, u32 second);
void BattleParty_MoveToEnd(BattleParty *party, u8 index);
void BattleParty_Rotate(BattleParty *party, u32 pos, BattleMon **oldOut, BattleMon **newOut);
s32 BattleParty_FindMonID(const BattleParty *party, u32 monId);
BattleMon *BattleParty_GetFirstAlive(const BattleParty *party);
u8 GetRotationInSlot(u32 pos);
u32 GetRotationOutSlot(u32 pos);
BattleMon *GetBattleMonFromParty(const BattleParty *party, u8 index);
u8 GetNumberMonsInParty(const BattleParty *party);
u8 GetAlivePartyCount(BattleParty *party);

u8 BattleMain_IsCommCompetitor(BtlSetup *setup);
void BattleMain_SetupPlayerAndParties(BtlMainModule *mainModule, BtlSetup *setup);
void BattleMain_LoadSetupParties(BtlMainModule *mainModule, BtlSetup *setup);
void BattleMain_ForceQuitClients(BtlMainModule *mainModule);
BOOL BattleMain_AreAllClientsDone(BtlMainModule *mainModule);
s32 GetTextWait(BtlMainModule *mainModule);
void SetFastestTextSpeed(BtlMainModule *mainModule);
BOOL IsExpGainEnabled(BtlMainModule *mainModule);
CommPlayerSupport *GetCommPlayerSupport(BtlMainModule *mainModule);
PlayerInfo *GetPlayerInfo(BtlMainModule *mainModule);
BOOL IsMonCaught(BtlMainModule *mainModule, BattleMon *mon);
u32 GetDexCaughtCount(BtlMainModule *mainModule);
GameData *GetGameData(BtlMainModule *mainModule);
void RegisterDexMon(BtlMainModule *mainModule, u8 clientId, BattleMon *mon);
u8 ExpandPositionFlagsSingle(BtlMainModule *mainModule, u8 type, u8 pos, u8 *out);
u8 ExpandPositionFlagsDouble(BtlMainModule *mainModule, u8 type, u8 pos, u8 *out);
u8 ExpandPositionFlagsTriple(BtlMainModule *mainModule, u8 type, u8 pos, u8 *out);
u32 GetClientPositionCount(BtlMainModule *mainModule, u8 clientId);
BOOL IsPlayerSide(BtlMainModule *mainModule, u8 side);
u8 GetOpposingPositionForStyle(u32 battleStyle, u8 pos, u8 index);
u8 GetFacingPosition(u32 battleStyle, u8 pos);
u8 GetPartnerPosition(BtlMainModule *mainModule, u8 pos);
u8 MonIDToViewPosition(BtlMainModule *mainModule, BtlPokeCon *pokemonCon, u8 monId);
void GetPositionClientAndIndex(BtlMainModule *mainModule, u8 pos, u8 *clientId, u8 *index);
u8 BattlePositionToViewPosition(BtlMainModule *mainModule, u8 pos);
u8 ViewPositionToBattlePosition(BtlMainModule *mainModule, u8 index);
BOOL BattleMain_IsCommMulti(BtlMainModule *mainModule);
PokeParty *GetClientPokemonParty(BtlMainModule *mainModule, u8 clientId);
PokeParty *GetAllyPokemonParty(BtlMainModule *mainModule, u8 clientId);
u8 GetMultiTrainerIndex(BtlMainModule *mainModule, u8 clientId);
u8 GetPlayerMultiTrainerIndex(BtlMainModule *mainModule);
BagSave *GetBagSave(BtlMainModule *mainModule);
BagCursor *GetBagCursor(BtlMainModule *mainModule);
BOOL IsRecordingEnabled(BtlMainModule *mainModule);
u32 BattleSetup_GetAlternateFieldVariant(BtlMainModule *mainModule);
u8 GetStudioMovieId(BtlMainModule *mainModule);
u32 IsStudioSkipDisabled(BtlMainModule *mainModule);
void SetRecordPlayQuit(BtlMainModule *mainModule);
u32 GetScriptedRulesOutcome(BtlMainModule *mainModule);
u32 ReturnZero(BtlMainModule *mainModule, u32 flag);
void SetCommandCheckError(BtlMainModule *mainModule);
u32 FixPrizeMoney(BtlMainModule *mainModule);
u32 GetBonusMoney(BtlMainModule *mainModule);
u32 CalculationLossMoney(BtlMainModule *mainModule);
void SkipExitBGMFadeOut(BtlMainModule *mainModule);
void SyncServerMonMoves(BtlMainModule *mainModule, u8 monId);
BattleMon *GetIllusionDisguise(BtlMainModule *mainModule, BtlPokeCon *pokemonCon, BattleMon *mon);
void PokemonCon_Init(BtlPokeCon *pokemonCon, BtlMainModule *mainModule, u32 forServer);
void PokemonCon_Clear(BtlPokeCon *pokemonCon);
void PokemonCon_CreateClientParty(BtlPokeCon *pokemonCon, BtlMainModule *mainModule, u8 clientId);
void PokemonCon_FreeMons(BtlPokeCon *pokemonCon);
void PokemonCon_StoreClientSrcParty(BtlPokeCon *pokemonCon, BtlMainModule *mainModule, u8 clientId, BOOL keepBaseForm);
void PokemonCon_StoreClientSrcPartyInOrder(BtlPokeCon *pokemonCon, BtlMainModule *mainModule, u8 clientId);
PokeParty *PokemonCon_GetSrcParty(BtlPokeCon *pokemonCon, u8 clientId);
BattleMon *PokemonCon_GetPositionMon(BtlPokeCon *pokemonCon, u8 pos);
BattleMon *PokemonCon_GetClientPartyMon(BtlPokeCon *pokemonCon, u8 clientId, u8 index);
BOOL GetViewPositionChatter(BtlMainModule *mainModule, u32 index, PerapVoice **out);
u8 GetClientChatterEffect(BtlMainModule *mainModule, u8 clientId);
u8 GetClientBenchStart(BtlMainModule *mainModule, u8 clientId);
BOOL IsTripleCenterPosition(u8 pos);
BOOL GetNonAdjacentOpponentPosition(u8 pos, u8 *out);
u8 GetPositionSide(u8 pos);
u32 GetServerTurnCount(BtlMainModule *mainModule);
u8 PokemonCon_GetClientAliveCount(BtlPokeCon *pokemonCon, u8 clientId);
void AddClientShooterEnergy(BtlMainModule *mainModule, u8 clientId, u8 value);
void UpdatePartyIllusionDisguises(BtlMainModule *mainModule, BattleParty *party, u8 clientId);
void BattleMain_InitTrainers(BtlMainModule *mainModule);
void BattleMain_FreeTrainers(BtlMainModule *mainModule);
void TrainerData_SetFromPlayer(BattleTrainerData *trainer, HeapID heapId, PlayerInfo *src);
BOOL IsClientNPCTrainer(BtlMainModule *mainModule, u8 clientId);
u16 GetClientTrainerItem(BtlMainModule *mainModule, u8 clientId, u8 index);
StrBuf *GetClientTrainerName(BtlMainModule *mainModule, u8 clientId, u32 *trainerClass);
u32 GetClientAIFlags(BtlMainModule *mainModule, u8 clientId);
u16 GetClientTrainerID(BtlMainModule *mainModule, u8 clientId);
u32 GetClientTrainerClass(BtlMainModule *mainModule, u8 clientId);
PMSData *GetClientTrainerMessage(BtlMainModule *mainModule, u8 clientId, u32 which);
PlayerInfo *GetClientPlayerInfo(BtlMainModule *mainModule, u8 clientId);
PlayerInfo *GetCommSupporterInfo(BtlMainModule *mainModule);
BtlField *GetBattleField(BtlMainModule *mainModule);
void BattleMain_CreateSrcParties(BtlMainModule *mainModule);
void BattleMain_FreeSrcParties(BtlMainModule *mainModule);
void SetClientSrcParty(BtlMainModule *mainModule, u8 clientId, const PokeParty *party);
PokeParty *GetClientSrcParty(BtlMainModule *mainModule, u8 clientId, u32 forServer);
void AddRecord(BtlMainModule *mainModule, u32 record, u32 value);
u8 *GetShooterSettings(BtlMainModule *mainModule);
BOOL IsShooterEnabled(BtlMainModule *mainModule);
BOOL IsBagEnabled(BtlMainModule *mainModule);
void NotifyMonLevelUp(BtlMainModule *mainModule, BattleMon *mon);
void ChangeFriendshipByItem(BtlMainModule *mainModule, BattleMon *mon, u16 item);
void NotifyMonCaught(BtlMainModule *mainModule, BattleMon *mon);
void BattleMain_StorePartiesToSetup(BtlMainModule *mainModule);
BOOL BattleMain_IsCommTrainerBattle(BtlMainModule *mainModule);
u32 BattleMain_DetermineResult(BtlMainModule *mainModule);
u16 GetCommandTimeLimit(BtlMainModule *mainModule);
u16 GetGameTimeLimit(BtlMainModule *mainModule);
void SetSetupParty(BtlMainModule *mainModule, u8 clientId, const PokeParty *party);
void SetSetupPlayerInfo(BtlMainModule *mainModule, u8 clientId, const PlayerInfo *src);
void SetSetupChatterEffect(BtlMainModule *mainModule, u8 clientId);
void BattleMain_StoreRecordData(BtlMainModule *mainModule);
u8 ClientIDToSetupIndex(u8 playerClientId, u8 clientId);
void BattleMain_StartRecordSkip(BtlMainModule *mainModule, u32 chapter);
void BattleMain_EndRecordSkip(BtlMainModule *mainModule);
BtlServerFlow *GetServerFlow(BtlMainModule *mainModule);
void BattleSetup_ClearResults(BtlSetup *setup);
void BattleMain_StoreResultStats(BtlMainModule *mainModule);
u32 GetPlayerFirstActionMove(BtlMainModule *mainModule);
BtlSetup *GetBattleSetup(BtlMainModule *mainModule);
BtlSetup *GetBattleSetupParam(BtlMainModule *mainModule);
void BattleMain_LoadStudioData(BtlMainModule *mainModule, u8 movie);
void BattleMain_FreeStudioData(BtlMainModule *mainModule);
BattleScriptedRules *GetStudioRules(BtlMainModule *mainModule);
BattleStudioWork *GetStudioWork(BtlMainModule *mainModule);
PokewoodCutin *GetPokestarCutin(BtlMainModule *mainModule);
void BattleScriptedRules_Init(BattleScriptedRules *data);

BOOL BattleMain_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
BOOL BattleMain_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
BOOL BattleMain_IsRecordReadComplete(BtlMainModule *mainModule);
BOOL BattleMain_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
void BattleMain_SetSetupSequence(BattleMainSequence *seq, BtlMainModule *mainModule, BtlSetup *setup);
void BattleMain_SetCleanupSequence(BattleMainSequence *seq, BtlMainModule *mainModule, BtlSetup *setup);
void BattleMain_SetupClientTrainer(BtlMainModule *mainModule, u8 clientId);
void BattleMain_SetupTrainers(BtlMainModule *mainModule, BtlSetup *setup);
void BattleMain_SetupRecordReader(BtlMainModule *mainModule, BtlSetup *setup);
void BattleMain_CreateViewCore(BtlMainModule *mainModule, BtlSetup *setup, u32 commCompetitor);
BOOL BattleMain_SetupAloneSingle(u32 *state, BtlMainModule *mainModule);
BOOL BattleMain_Cleanup(u32 *state, BtlMainModule *mainModule);
BOOL BattleMain_SetupAloneDouble(u32 *state, BtlMainModule *mainModule);
BOOL BattleMain_SetupAloneMulti(u32 *state, BtlMainModule *mainModule);
BOOL BattleMain_SetupAloneTriple(u32 *state, BtlMainModule *mainModule);
BOOL BattleMain_SetupAloneRotation(u32 *state, BtlMainModule *mainModule);
BOOL BattleMain_SetupCommSingle(u32 *state, BtlMainModule *mainModule);
BOOL BattleMain_SetupCommDouble(u32 *state, BtlMainModule *mainModule);
BOOL BattleMain_SetupCommRotation(u32 *state, BtlMainModule *mainModule);
BOOL BattleMain_SetupCommTriple(u32 *state, BtlMainModule *mainModule);
BOOL BattleMain_CommExchangeSyncData(BtlMainModule *mainModule, s32 *state);
BOOL BattleMain_CommExchangeParties(BtlMainModule *mainModule, s32 *state);
BOOL BattleMain_CommExchangeTrainers(BtlMainModule *mainModule, s32 *state);
BOOL BattleMain_CommExchangeChatter(BtlMainModule *mainModule, s32 *state);
BOOL BattleMain_CommCreateSingle(BtlMainModule *mainModule, s32 *state);
BOOL BattleMain_CommCreateDouble(BtlMainModule *mainModule, s32 *state);
BOOL BattleMain_CommCreateTriple(BtlMainModule *mainModule, s32 *state);
BOOL BattleMain_CommCreateRotation(BtlMainModule *mainModule, s32 *state);
BOOL BattleMain_CommCreateViewCore(BtlMainModule *mainModule, s32 *state);
BOOL BattleMain_MainLoopAlone(BtlMainModule *mainModule);
BOOL BattleMain_MainLoopCommServer(BtlMainModule *mainModule);
BOOL BattleMain_MainLoopCommClient(BtlMainModule *mainModule);
void TrainerData_SetFromSetup(BattleTrainerData *trainer, const BtlSetupTrainer *src);
void TrainerData_SetFromComm(BattleTrainerData *trainer, const BattleCommTrainerData *src);

#endif // POKEBW2_BATTLE_BATTLE_MAIN_H
