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
struct BattlePokemonCon {
    BattleMainModule *mainModule;
    BattleParty parties[4];
    // The parties the clients' Pokémon come from
    PokemonParty *srcParties[4];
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
typedef BOOL (*BattleMainSequenceFunction)(u32 *state, BattleMainModule *mainModule);

typedef struct {
    BattleMainSequenceFunction func;
    BattleMainSequenceFunction nextFunction;
    BattleMainModule *mainModule;
    u32 state;
} BattleMainSequence;

// What the clients of a link battle exchange before it starts
struct BattleMainSyncData {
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
    StringBuf *name;
    u16 trainerClass;
    u16 trainerId;
    u32 aiFlags;
    u16 items[4];
    // The phrases the trainer says on winning and on losing
    EasyChatData windowWords;
    EasyChatData loseWords;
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

struct BattleMainModule {
    BattleSetup *setup;
    BattleViewCore *viewCore;
    BattleServer *server;
    // The server a link battle's client runs to check the commands it receives
    BattleServer *commandCheckServer;
    BattleClient *clients[4];
    BattleTrainerData trainers[4];
    PlayerInfo *playerInfo;
    // Which clients' main functions have returned TRUE, in a link battle the server runs
    u8 clientsDone[4];
    BattlePokemonCon pokemonCons[2];
    // The parties the clients' and the server's Pokémon come from (GetClientSrcParty)
    PokemonParty *clientSrcParties[4];
    PokemonParty *serverSrcParties[4];
    PokemonParty *tempParty;
    BattleField *field;
    // The Pokémon a wild Zoroark disguises itself as
    PartyPkm *wildIllusionPkm;
    BattleNetPartyPacket *partyPacket;
    BattleRecordReader recordReader;
    ChatotVoice *chatters[4];
    MATHRandContext32 rand;
    // What the clients of a link battle agree on before it starts
    BattleMainSyncData syncData;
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
    BOOL (*mainFunction)(BattleMainModule *mainModule);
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
    PokestarCutin *cutin;
};

// Swan's names for these two take the main module, whose first field points to the BattleSetup
u32 BattleSetup_GetBattleStyle(BattleMainModule *mainModule);
u32 IsBattleSceneOff(BattleMainModule *mainModule);
u8 GetBadgeCount(BattleMainModule *mainModule);
u32 BattleSetup_GetBattleType(BattleMainModule *mainModule);
u8 GetMultiMode(BattleMainModule *mainModule);
u8 GetCommMode(BattleMainModule *mainModule);
BOOL IsMultiMode(BattleMainModule *mainModule);
u16 GetWindowBGM(BattleMainModule *mainModule);
u16 GetStudioEndingBGM0(BattleMainModule *mainModule);
u16 GetStudioEndingBGM2(BattleMainModule *mainModule);
u32 BattleSetup_IsBattleType(BattleMainModule *mainModule, u32 flag);
u8 IsRecordPlayMode(BattleMainModule *mainModule);
void BattleMain_StoreSlotNthResult(BattleMainModule *mainModule, u8 pos);
void SetBattleResult(BattleMainModule *mainModule, u32 result);
u32 GetBattleResult(BattleMainModule *mainModule);
void AddBonusMoney(BattleMainModule *mainModule, u32 money);
void SetMoneyDoubled(BattleMainModule *mainModule);
void IncRecord(BattleMainModule *mainModule, u32 record);
BOOL IsGameTimeUp(BattleMainModule *mainModule);
BOOL BattleMain_CheckOwnWindowDone(BattleMainModule *mainModule);
u32 GetStudioMode(BattleMainModule *mainModule);
BOOL IsSwitchMode(BattleMainModule *mainModule);
u32 GetValidPositionMax(BattleMainModule *mainModule);
u32 GetActivePositionCount(BattleMainModule *mainModule);
BOOL IsActivePosition(BattleMainModule *mainModule, u32 pos);
// What the player's Run does (GetRunMode), each with its message
enum {
    // Tries to escape, as from a wild battle
    BATTLE_RUN_MODE_ESCAPE,
    // "There's no running from a Trainer battle!"
    BATTLE_RUN_MODE_NO_RUNNING,
    // Asks to forfeit, in a link battle, a facility's and a Pokéstar Studios movie's
    BATTLE_RUN_MODE_FORFEIT,
};

u32 GetRunMode(BattleMainModule *mainModule);
BattleFieldSituation *GetFieldEffectData(BattleMainModule *mainModule);

// The position at index on the same side as pos
u8 GetPositionOnSameSide(u8 pos, u8 index);
BOOL DoesClientExist(BattleMainModule *mainModule, u8 clientId);
u8 GetClientSide(BattleMainModule *mainModule, u8 clientId);
BOOL AreClientsOnOppositeSides(BattleMainModule *mainModule, u8 clientId1, u8 clientId2);
u8 BattlePositionToClientID(BattleMainModule *mainModule, u8 pos);
u8 MonIDToClientID(u8 monId);
u8 GetClientBattlePosition(BattleMainModule *mainModule, u8 clientId, u8 slot);
s32 PokemonCon_FindClientMonIndex(BattlePokemonCon *pokemonCon, u8 clientId, u8 monId);
u8 MonIDToBattlePosition(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, u8 monId);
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

u8 ExpandPositionFlags(BattleMainModule *mainModule, u16 positionFlags, u8 *out);
u8 GetOpposingPosition(BattleMainModule *mainModule, u8 pos, u8 index);
u8 ExpandPositionFlagsToMonIDs(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, u16 positionFlags,
                               u8 *monIds);
u8 GetClientIDFromMonID(u8 monId);
u8 GetPositionIndexInClient(BattleMainModule *mainModule, u8 pos);
u8 GetPlayerClientID(BattleMainModule *mainModule);
u8 GetPlayerAllyClientID(BattleMainModule *mainModule);
u8 GetAllyClientID(BattleMainModule *mainModule, u8 clientId);
BOOL IsAllyClientID(u8 clientId1, u8 clientId2);
u8 GetPlayerOpponentClientID(BattleMainModule *mainModule, u8 other);
u32 GetOpponentClientID(BattleMainModule *mainModule, u8 clientId, u8 other);
void BattleClient_SubItem(BattleMainModule *mainModule, u8 clientId, u16 item);
void BattleClient_AddItem(BattleMainModule *mainModule, u8 clientId, u16 item);
void ChangeFriendshipWhenFainted(BattleMainModule *mainModule, BattleMon *mon, BOOL reason);
void ChangeFriendship(BattleMainModule *mainModule, BattleMon *mon, u32 reason);
u8 GetClientIDFromPosition(BattleMainModule *mainModule, u8 pos);
BattleMon *PokemonCon_GetPositionMonInner(const BattlePokemonCon *pokemonCon, u8 pos);
BattleMon *GetClientMonData(BattlePokemonCon *pokemonCon, u8 clientId, u8 monId);
BattleMon *GetPokemonParam(BattlePokemonCon *pokemonCon, u8 monId);
const BattleMon *GetPokemonParamConst(const BattlePokemonCon *pokemonCon, u8 monId);
// Underlying battle-type-dependent count used by GetClientBattlerCount.
u8 CalculationClientBattlerCount(BattleMainModule *mainModule, u8 clientId);
// How many of the client's Pokemon are in battle at once. They come first in the party, so this is also the index of
// the first Pokemon waiting to switch in
u8 GetClientBattlerCount(BattleMainModule *mainModule, u8 clientId);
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
BattleParty *GetClientParty(BattlePokemonCon *pokemonCon, u32 clientId);
BattleParty *GetPartyData(BattlePokemonCon *pokemonCon, u32 clientId);

s32 FindPartyMon(const BattleParty *party, BattleMon *mon);
s32 GetPartyPkmnEligibleForBattle(PokemonParty *party);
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

u8 BattleMain_IsCommCompetitor(BattleSetup *setup);
void BattleMain_SetupPlayerAndParties(BattleMainModule *mainModule, BattleSetup *setup);
void BattleMain_LoadSetupParties(BattleMainModule *mainModule, BattleSetup *setup);
void BattleMain_ForceQuitClients(BattleMainModule *mainModule);
BOOL BattleMain_AreAllClientsDone(BattleMainModule *mainModule);
s32 GetTextWait(BattleMainModule *mainModule);
void SetFastestTextSpeed(BattleMainModule *mainModule);
BOOL IsExpGainEnabled(BattleMainModule *mainModule);
CommPlayerSupport *GetCommPlayerSupport(BattleMainModule *mainModule);
PlayerInfo *GetPlayerInfo(BattleMainModule *mainModule);
BOOL IsMonCaught(BattleMainModule *mainModule, BattleMon *mon);
u32 GetDexCaughtCount(BattleMainModule *mainModule);
GameData *GetGameData(BattleMainModule *mainModule);
void RegisterDexMon(BattleMainModule *mainModule, u8 clientId, BattleMon *mon);
u8 ExpandPositionFlagsSingle(BattleMainModule *mainModule, u8 type, u8 pos, u8 *out);
u8 ExpandPositionFlagsDouble(BattleMainModule *mainModule, u8 type, u8 pos, u8 *out);
u8 ExpandPositionFlagsTriple(BattleMainModule *mainModule, u8 type, u8 pos, u8 *out);
u32 GetClientPositionCount(BattleMainModule *mainModule, u8 clientId);
BOOL IsPlayerSide(BattleMainModule *mainModule, u8 side);
u8 GetOpposingPositionForStyle(u32 battleStyle, u8 pos, u8 index);
u8 GetFacingPosition(u32 battleStyle, u8 pos);
u8 GetPartnerPosition(BattleMainModule *mainModule, u8 pos);
u8 MonIDToViewPosition(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, u8 monId);
void GetPositionClientAndIndex(BattleMainModule *mainModule, u8 pos, u8 *clientId, u8 *index);
u8 BattlePositionToViewPosition(BattleMainModule *mainModule, u8 pos);
u8 ViewPositionToBattlePosition(BattleMainModule *mainModule, u8 index);
BOOL BattleMain_IsCommMulti(BattleMainModule *mainModule);
PokemonParty *GetClientPokemonParty(BattleMainModule *mainModule, u8 clientId);
PokemonParty *GetAllyPokemonParty(BattleMainModule *mainModule, u8 clientId);
u8 GetMultiTrainerIndex(BattleMainModule *mainModule, u8 clientId);
u8 GetPlayerMultiTrainerIndex(BattleMainModule *mainModule);
BagSave *GetBagSave(BattleMainModule *mainModule);
BagCursor *GetBagCursor(BattleMainModule *mainModule);
BOOL IsRecordingEnabled(BattleMainModule *mainModule);
u32 BattleSetup_GetAlternateFieldVariant(BattleMainModule *mainModule);
u8 GetStudioMovieId(BattleMainModule *mainModule);
u32 IsStudioSkipDisabled(BattleMainModule *mainModule);
void SetRecordPlayQuit(BattleMainModule *mainModule);
u32 GetScriptedRulesOutcome(BattleMainModule *mainModule);
u32 ReturnZero(BattleMainModule *mainModule, u32 flag);
void SetCommandCheckError(BattleMainModule *mainModule);
u32 FixPrizeMoney(BattleMainModule *mainModule);
u32 GetBonusMoney(BattleMainModule *mainModule);
u32 CalculationLossMoney(BattleMainModule *mainModule);
void SkipExitBGMFadeOut(BattleMainModule *mainModule);
void SyncServerMonMoves(BattleMainModule *mainModule, u8 monId);
BattleMon *GetIllusionDisguise(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, BattleMon *mon);
void PokemonCon_Init(BattlePokemonCon *pokemonCon, BattleMainModule *mainModule, u32 forServer);
void PokemonCon_Clear(BattlePokemonCon *pokemonCon);
void PokemonCon_CreateClientParty(BattlePokemonCon *pokemonCon, BattleMainModule *mainModule, u8 clientId);
void PokemonCon_FreeMons(BattlePokemonCon *pokemonCon);
void PokemonCon_StoreClientSrcParty(BattlePokemonCon *pokemonCon, BattleMainModule *mainModule, u8 clientId,
                                    BOOL keepBaseForm);
void PokemonCon_StoreClientSrcPartyInOrder(BattlePokemonCon *pokemonCon, BattleMainModule *mainModule, u8 clientId);
PokemonParty *PokemonCon_GetSrcParty(BattlePokemonCon *pokemonCon, u8 clientId);
BattleMon *PokemonCon_GetPositionMon(BattlePokemonCon *pokemonCon, u8 pos);
BattleMon *PokemonCon_GetClientPartyMon(BattlePokemonCon *pokemonCon, u8 clientId, u8 index);
BOOL GetViewPositionChatter(BattleMainModule *mainModule, u32 index, ChatotVoice **out);
u8 GetClientChatterEffect(BattleMainModule *mainModule, u8 clientId);
u8 GetClientBenchStart(BattleMainModule *mainModule, u8 clientId);
BOOL IsTripleCenterPosition(u8 pos);
BOOL GetNonAdjacentOpponentPosition(u8 pos, u8 *out);
u8 GetPositionSide(u8 pos);
u32 GetServerTurnCount(BattleMainModule *mainModule);
u8 PokemonCon_GetClientAliveCount(BattlePokemonCon *pokemonCon, u8 clientId);
void AddClientShooterEnergy(BattleMainModule *mainModule, u8 clientId, u8 value);
void UpdatePartyIllusionDisguises(BattleMainModule *mainModule, BattleParty *party, u8 clientId);
void BattleMain_InitTrainers(BattleMainModule *mainModule);
void BattleMain_FreeTrainers(BattleMainModule *mainModule);
void TrainerData_SetFromPlayer(BattleTrainerData *trainer, HeapID heapId, PlayerInfo *src);
BOOL IsClientNPCTrainer(BattleMainModule *mainModule, u8 clientId);
u16 GetClientTrainerItem(BattleMainModule *mainModule, u8 clientId, u8 index);
StringBuf *GetClientTrainerName(BattleMainModule *mainModule, u8 clientId, u32 *trainerClass);
u32 GetClientAIFlags(BattleMainModule *mainModule, u8 clientId);
u16 GetClientTrainerID(BattleMainModule *mainModule, u8 clientId);
u32 GetClientTrainerClass(BattleMainModule *mainModule, u8 clientId);
EasyChatData *GetClientTrainerMessage(BattleMainModule *mainModule, u8 clientId, u32 which);
PlayerInfo *GetClientPlayerInfo(BattleMainModule *mainModule, u8 clientId);
PlayerInfo *GetCommSupporterInfo(BattleMainModule *mainModule);
BattleField *GetBattleField(BattleMainModule *mainModule);
void BattleMain_CreateSrcParties(BattleMainModule *mainModule);
void BattleMain_FreeSrcParties(BattleMainModule *mainModule);
void SetClientSrcParty(BattleMainModule *mainModule, u8 clientId, const PokemonParty *party);
PokemonParty *GetClientSrcParty(BattleMainModule *mainModule, u8 clientId, u32 forServer);
void AddRecord(BattleMainModule *mainModule, u32 record, u32 value);
u8 *GetShooterSettings(BattleMainModule *mainModule);
BOOL IsShooterEnabled(BattleMainModule *mainModule);
BOOL IsBagEnabled(BattleMainModule *mainModule);
void NotifyMonLevelUp(BattleMainModule *mainModule, BattleMon *mon);
void ChangeFriendshipByItem(BattleMainModule *mainModule, BattleMon *mon, u16 item);
void NotifyMonCaught(BattleMainModule *mainModule, BattleMon *mon);
void BattleMain_StorePartiesToSetup(BattleMainModule *mainModule);
BOOL BattleMain_IsCommTrainerBattle(BattleMainModule *mainModule);
u32 BattleMain_DetermineResult(BattleMainModule *mainModule);
u16 GetCommandTimeLimit(BattleMainModule *mainModule);
u16 GetGameTimeLimit(BattleMainModule *mainModule);
void SetSetupParty(BattleMainModule *mainModule, u8 clientId, const PokemonParty *party);
void SetSetupPlayerInfo(BattleMainModule *mainModule, u8 clientId, const PlayerInfo *src);
void SetSetupChatterEffect(BattleMainModule *mainModule, u8 clientId);
void BattleMain_StoreRecordData(BattleMainModule *mainModule);
u8 ClientIDToSetupIndex(u8 playerClientId, u8 clientId);
void BattleMain_StartRecordSkip(BattleMainModule *mainModule, u32 chapter);
void BattleMain_EndRecordSkip(BattleMainModule *mainModule);
BattleServerFlow *GetServerFlow(BattleMainModule *mainModule);
void BattleSetup_ClearResults(BattleSetup *setup);
void BattleMain_StoreResultStats(BattleMainModule *mainModule);
u32 GetPlayerFirstActionMove(BattleMainModule *mainModule);
BattleSetup *GetBattleSetup(BattleMainModule *mainModule);
BattleSetup *GetBattleSetupParam(BattleMainModule *mainModule);
void BattleMain_LoadStudioData(BattleMainModule *mainModule, u8 movie);
void BattleMain_FreeStudioData(BattleMainModule *mainModule);
BattleScriptedRules *GetStudioRules(BattleMainModule *mainModule);
BattleStudioWork *GetStudioWork(BattleMainModule *mainModule);
PokestarCutin *GetPokestarCutin(BattleMainModule *mainModule);
void BattleScriptedRules_Init(BattleScriptedRules *data);

BOOL BattleMain_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
BOOL BattleMain_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
BOOL BattleMain_IsRecordReadComplete(BattleMainModule *mainModule);
BOOL BattleMain_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
void BattleMain_SetSetupSequence(BattleMainSequence *seq, BattleMainModule *mainModule, BattleSetup *setup);
void BattleMain_SetCleanupSequence(BattleMainSequence *seq, BattleMainModule *mainModule, BattleSetup *setup);
void BattleMain_SetupClientTrainer(BattleMainModule *mainModule, u8 clientId);
void BattleMain_SetupTrainers(BattleMainModule *mainModule, BattleSetup *setup);
void BattleMain_SetupRecordReader(BattleMainModule *mainModule, BattleSetup *setup);
void BattleMain_CreateViewCore(BattleMainModule *mainModule, BattleSetup *setup, u32 commCompetitor);
BOOL BattleMain_SetupAloneSingle(u32 *state, BattleMainModule *mainModule);
BOOL BattleMain_Cleanup(u32 *state, BattleMainModule *mainModule);
BOOL BattleMain_SetupAloneDouble(u32 *state, BattleMainModule *mainModule);
BOOL BattleMain_SetupAloneMulti(u32 *state, BattleMainModule *mainModule);
BOOL BattleMain_SetupAloneTriple(u32 *state, BattleMainModule *mainModule);
BOOL BattleMain_SetupAloneRotation(u32 *state, BattleMainModule *mainModule);
BOOL BattleMain_SetupCommSingle(u32 *state, BattleMainModule *mainModule);
BOOL BattleMain_SetupCommDouble(u32 *state, BattleMainModule *mainModule);
BOOL BattleMain_SetupCommRotation(u32 *state, BattleMainModule *mainModule);
BOOL BattleMain_SetupCommTriple(u32 *state, BattleMainModule *mainModule);
BOOL BattleMain_CommExchangeSyncData(BattleMainModule *mainModule, s32 *state);
BOOL BattleMain_CommExchangeParties(BattleMainModule *mainModule, s32 *state);
BOOL BattleMain_CommExchangeTrainers(BattleMainModule *mainModule, s32 *state);
BOOL BattleMain_CommExchangeChatter(BattleMainModule *mainModule, s32 *state);
BOOL BattleMain_CommCreateSingle(BattleMainModule *mainModule, s32 *state);
BOOL BattleMain_CommCreateDouble(BattleMainModule *mainModule, s32 *state);
BOOL BattleMain_CommCreateTriple(BattleMainModule *mainModule, s32 *state);
BOOL BattleMain_CommCreateRotation(BattleMainModule *mainModule, s32 *state);
BOOL BattleMain_CommCreateViewCore(BattleMainModule *mainModule, s32 *state);
BOOL BattleMain_MainLoopAlone(BattleMainModule *mainModule);
BOOL BattleMain_MainLoopCommServer(BattleMainModule *mainModule);
BOOL BattleMain_MainLoopCommClient(BattleMainModule *mainModule);
void TrainerData_SetFromSetup(BattleTrainerData *trainer, const BattleSetupTrainer *src);
void TrainerData_SetFromComm(BattleTrainerData *trainer, const BattleCommTrainerData *src);

#endif // POKEBW2_BATTLE_BATTLE_MAIN_H
