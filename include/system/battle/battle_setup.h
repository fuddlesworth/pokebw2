#ifndef POKEBW2_SYSTEM_BATTLE_BATTLE_SETUP_H
#define POKEBW2_SYSTEM_BATTLE_BATTLE_SETUP_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/math.h"
#include "pml/pml_pokemon_regulation.h"
#include "struct_decls.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/game/game_config.h"
#include "system/save_data/save_data_bag.h"

// The background, place and time of a battle, which the battle view copies as one struct
typedef struct {
    u32 bgType;
    u32 terrain;
    u8 weather;
    u8 season;
    u16 zoneId;
    u8 hour;
    u8 minute;
} BattleFieldEnv;

// The party slot of none, past a party's six slots
#define BATTLE_SLOT_NONE 6

// The kind of multi battle a battle is set up as, which GetMultiMode returns and the setup's BtlSetup_Set* call
// picks
enum {
    // One player a side, or not a multi battle
    BATTLE_MULTI_MODE_NONE,
    // Two linked players against two linked players (BattleSetup_SetNetMultiVsNet)
    BATTLE_MULTI_MODE_NET_VS_NET,
    // Two linked players against two trainers (BattleSetup_SetNetMultiVsAI)
    BATTLE_MULTI_MODE_NET_VS_AI,
    // The player and a partner trainer against two trainers (BattleSetup_SetTrainer2v2)
    BATTLE_MULTI_MODE_TRAINER_2V2,
    // The player against two trainers (BattleSetup_SetTrainer1v2)
    BATTLE_MULTI_MODE_TRAINER_1V2,
    // The player and a partner trainer against two wild Pokémon (BattleSetup_SetWildMulti)
    BATTLE_MULTI_MODE_WILD_MULTI,
};

// The battle's surroundings, which GetFieldEffectData returns
struct BattleFieldSituation {
    BattleFieldEnv env;
    // The battle's music, and the music of a win
    u16 bgm;
    u16 windowBgm;
    NetHandle *netHandle;
    // The adapters' mode (BattleAdapter_InitSystem, GetCommMode), 0 for a battle alone
    u8 commMode;
    // The player's client
    u8 playerClientId;
    // The kind of multi battle, a BTL_MULTI_MODE_*, which GetMultiMode returns
    u8 multiMode;
    // Whether the battle plays a recording back (BattleSetup_InitForRecord, IsRecordPlayMode)
    u8 recordPlay;
};

// A trainer the battle is set up with
struct BattleSetupTrainer {
    u32 trainerId;
    u32 trainerClass;
    u32 aiFlags;
    u16 items[4];
    StringBuf *name;
    // The phrases the trainer says on winning and on losing
    EasyChatData windowWords;
    EasyChatData loseWords;
};

// A trainer as a link battle sends it, with the name as characters
typedef struct {
    u32 trainerId;
    u32 trainerClass;
    u32 aiFlags;
    u16 items[4];
    // The trainer's name pointer, unused in the packet: the name is sent as characters (name)
    u8 namePtrUnused[4];
    EasyChatData windowWords;
    EasyChatData loseWords;
    u16 name[0x20];
    u32 nameLength;
} BattleCommTrainerData;

// What BattleSetup.studioEnding is: how a Pokéstar Studios movie ended, which the audience reacts to
enum {
    STUDIO_ENDING_FLOP,
    STUDIO_ENDING_HIT,
    STUDIO_ENDING_STRANGE,
};

// The source kept in studioCast: usePlayerCast == 1 selects PLAYER; other values select RENTAL
enum {
    BATTLE_STUDIO_CAST_PLAYER = 0,
    BATTLE_STUDIO_CAST_RENTAL = 1,
};

// What BattleSetup.flags holds, which BattleSetup_SetFlag sets and BattleSetup_CheckFlag and BattleSetup_IsBattleType
// read
enum {
    // A fishing encounter (BattleSetup_CreateFishing): the Dive Ball's bonus, and the player's reflection after it
    BATTLE_SETUP_FLAG_FISHING = 1 << 0,
    // The player has met Amanita, from the event flag that picks whose PC a caught Pokémon is sent to
    // (event_battle_return.c)
    BATTLE_SETUP_FLAG_MET_AMANITA = 1 << 1,
    // A legendary Pokémon's encounter, as the scripts ask for: its message has no "wild"
    BATTLE_SETUP_FLAG_LEGENDARY = 1 << 2,
    // A roaming Pokémon's: its own message, and an AI that flees
    BATTLE_SETUP_FLAG_ROAMING = 1 << 3,
    // Shows the message of a Pokémon seen in a dream
    BATTLE_SETUP_FLAG_DREAM = 1 << 4,
    // An encounter in dark grass, which applies its capture modifier
    BATTLE_SETUP_FLAG_DARK_GRASS = 1 << 5,
    // The party and the boxes are full, so a Poké Ball can't be thrown
    BATTLE_SETUP_FLAG_BOXES_FULL = 1 << 6,
    // Picks the third of the wild encounter messages, which reads as the first does
    BATTLE_SETUP_FLAG_AMBUSH = 1 << 7,
    // A trainer battle that can be lost without blacking out and without losing money
    BATTLE_SETUP_FLAG_NO_BLACKOUT = 1 << 8,
    // No experience and no bonus money, the foes are named as the player's Pokémon are, and their faints have no
    // message
    BATTLE_SETUP_FLAG_200 = 1 << 9,
    // From the regulation's REGULATION_PARAM_IDLE_EFFECTS: the battle view's idle effects while a message waits
    BATTLE_SETUP_FLAG_MESSAGE_IDLE_EFFECTS = 1 << 10,
    // And its idle effects that start after 300 frames rather than 900
    BATTLE_SETUP_FLAG_SHORT_IDLE_WAIT = 1 << 11,
    // A link battle keeps the players' text speed and battle scene settings rather than fast text without effects
    BATTLE_SETUP_FLAG_PLAYER_CONFIG = 1 << 12,
    // One of N's Pokémon (FieldEncounter_SetupNPokemon), with its own encounter message
    BATTLE_SETUP_FLAG_N_POKEMON = 1 << 13,
    // An encounter in rustling grass, a dust cloud or rippling water (ENCOUNTER_MODE_EFFECT), which a Funfest mission
    // counts (GameBeaconSystem_SendDefeatMission)
    BATTLE_SETUP_FLAG_EFFECT_ENCOUNTER = 1 << 14,
    // A Pokémon disguised as an item, as the scripts' Foongus and Amoonguss are, which a Funfest mission counts
    BATTLE_SETUP_FLAG_DISGUISED = 1 << 15,
    // Poké Balls can't be thrown, because of Ghetsis's device
    BATTLE_SETUP_FLAG_NO_BALLS = 1 << 16,
};

struct BattleSetup {
    u32 battleType;
    u32 battleStyle;
    BattleFieldSituation fieldSituation;
    // The parties of the four clients
    PokemonParty *party[4];
    // The players' infos, by client
    PlayerInfo *playerInfo[4];
    // The effect of each client's Chatter recording (GetClientChatterEffect)
    u8 chatterEffects[4];
    // The trainers of the four clients
    BattleSetupTrainer *trainers[4];
    // The trainers' names, by client
    StringBuf *trainerNames[4];
    // The opponent's lines when it loses and when it wins, for a trainer ID from 0x800 (a Pokémon World Tournament
    // entrant's, wbt_battle.c), which BattleString_LoadTrainerWinLoseMessage shows
    StringBuf *trainerLoseMessage;
    StringBuf *trainerWinMessage;
    GameData *gameData;
    Config *config;
    BagSave *bag;
    BagCursor *bagCursor;
    PokemonDexSave *pokedex;
    GameRecords *records;
    CommPlayerSupport *commSupport;
    // The regulation's time limits of the battle and of each turn's command, in seconds
    u16 gameTimeLimit;
    u16 commandTimeLimit;
    // The Shooter items that can't be used, and whether the Shooter can be, from the regulation
    // (BattleSetup_ApplyRegulation)
    RegulationShooterSettings shooterSettings;
    // The player's badges
    u8 badgeCount;
    u8 padding99[3];
    // BattleSetup_SetFlag sets these
    u32 flags;
    // The clients BattleNet_Init links in a battle over the network (BattleSetup_SetNetImpl sets 0xff)
    u16 netClientMask;
    u16 resultCount;
    // The money the player wins, or negative loses
    u32 moneyChange;
    // How the battle ended, a BTL_RESULT_*
    u32 result;
    // The slot of the caught Pokémon in the second party, or 6 if none was caught
    u8 capturedSlot;
    u8 commonVersion;
    u8 paddingAE;
    u8 paddingAF;
    void *recordBuffer;
    u32 recordSize;
    // The battle's random state, which the main module copies back
    MATHRandContext32 rand;
    // What the battle stores for the Battle Institute's score (BattleMain_StoreResultStats): the HP left in the
    // player's party, the turns, the player's switches, the hits of no effect, super effective and not very
    // effective by the player's Pokémon and by the foes', whether the player won, the foes' and the player's
    // fainted Pokémon, and the kinds of moves the player's Pokémon used
    u16 playerHp;
    u8 turnCount;
    u8 switchCount;
    u8 playerImmuneHitCount;
    u8 playerSuperEffectiveHitCount;
    u8 playerNotVeryEffectiveHitCount;
    u8 foeImmuneHitCount;
    u8 foeNotVeryEffectiveHitCount;
    u8 won;
    u8 foeFaintedCount;
    u8 playerFaintedCount;
    u8 usedMoveKindCount;
    // Set when a link battle's check of the commands found an error (SetCommandCheckError)
    u8 commandCheckError : 1;
    // Whether a played recording was read to its end on every client (BattleMain_IsRecordReadComplete)
    u8 recordReadComplete : 1;
    // Shows the other players' names as the hidden trainer name
    u8 hideOpponentNames : 1;
    // 1 for a Pokéstar Studios movie's battle and 2 for one loaded from its record (GetStudioMode)
    u8 studioMode : 2;
    // The bag can't be used, as in the Infinity Dungeon (IsBagEnabled)
    u8 bagDisabled : 1;
    // Uses the alternate variant of a battle field (BattleViewField_Create's alternateFieldVariant), which the Pokémon
    // World Tournament's final round sets
    u8 alternateFieldVariant : 1;
    // A Pokéstar Studios movie not yet watched, which can't be skipped (IsStudioSkipDisabled)
    u8 studioSkipDisabled : 1;
    // Whether the battle doesn't register the foes in the Pokédex (RegisterDexMon)
    u8 noPokedexRegistration : 1;
    u8 padding : 7;
    // The Pokéstar Studios movie (GetStudioMovieId)
    u8 studioMovie;
    // Pokéstar Studios: 1 when the studio gives the cast, 0 when the player's own Pokémon act
    u8 studioCast;
    // Whether each party slot's Pokémon appeared in the battle
    u8 appeared[6];
    // The state of each client's Pokémon at the end, by party slot: 0 well, 1 with a status condition, 2 fainted
    u8 monStatus[4][6];
    u8 paddingFF;
    // Each client's remaining HP, in percent of its party's total
    u32 hpPercent[4];
    // The choice made in each scene of a Pokéstar Studios movie, which its playback shows again
    u8 studioChoices[0x14];
    // How a Pokéstar Studios movie ended, which picks its ending music
    u32 studioEnding;
    // The size of a Pokéstar Studios movie's audience, which event_pokewood.c draws from the grade
    u8 audienceCount;
    // The player's grade at the studio (PokestarSave_GetLevelOfPoints)
    u8 studioGrade;
    // One bit per member of the audience still in it
    u32 audience;
    // The Pokéstar Studios movie's score
    s32 studioScore;
    // Set when the player quits the playback of a recording (SetRecordPlayQuit)
    u32 recordPlayQuit;
    // The music of a Pokéstar Studios movie's flop and strange endings (GetStudioEndingBGM0 and 2)
    u16 studioFlopEndingBgm;
    u16 studioStrangeEndingBgm;
    // Added to the defeated mon's level for the experience it gives
    s8 levelDiff;
};

BattleSetup *BattleSetup_Create(HeapID heapId);
u32 BattleSetup_CheckFlag(BattleSetup *setup, u32 flag);
void BattleSetup_Reset(BattleSetup *setup);
// Wild battles, against the party, alone or beside the trainer
void BattleSetup_SetWildNormal(BattleSetup *setup, GameData *gameData, PokemonParty *party, BattleFieldStatus *status,
                               BOOL doubleBattle, HeapID heapId);
void BattleSetup_SetWildMulti(BattleSetup *setup, GameData *gameData, PokemonParty *party, u32 trainerId,
                              BattleFieldStatus *status, HeapID heapId);
void BattleSetup_SetFlag(BattleSetup *setup, u32 flag);
void BattleSetup_Free(BattleSetup *setup);
PokemonParty *BattleSetup_GetParty(BattleSetup *setup, u32 index);
// Battles over the network: commMode is the adapters' mode (BattleAdapter_InitSystem, 0 for a battle alone) and
// clientId the player's client, its net ID where it isn't given
void BattleSetup_SetNet1v1Double(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode, HeapID heapId);
void BattleSetup_SetNet1v1Single(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode, HeapID heapId);
void BattleSetup_SetNetRotation(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode, HeapID heapId);
void BattleSetup_SetNetTriple(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode, HeapID heapId);
void BattleSetup_SetNetMultiVsNet(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode, u8 clientId,
                                  HeapID heapId);
// Battles against trainers, in the surroundings that SaveBattleFieldStatus saved
void BattleSetup_SetTrainer1v1Single(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 trainerId,
                                     HeapID heapId);
void BattleSetup_SetTrainer1v1Double(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 trainerId,
                                     HeapID heapId);
void BattleSetup_SetTrainer2v2(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 partnerId,
                               u32 trainerId, u32 trainerId2, HeapID heapId);
void BattleSetup_SetTrainer1v2(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 trainerId,
                               u32 trainerId2, HeapID heapId);
void BattleSetup_SetTrainer3v3(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 trainerId,
                               HeapID heapId);
void BattleSetup_SetTrainerRotation(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 trainerId,
                                    HeapID heapId);
// A multi battle of two linked players against trainers
void BattleSetup_SetNetMultiVsAI(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode, u8 clientId,
                                 u32 trainerId, u32 trainerId2, HeapID heapId);
void BattleSetup_PostProcessTrialHouse(BattleSetup *setup);
// The capture demonstration, between the two parties
void BattleSetup_SetCaptureDemo(BattleSetup *setup, GameData *gameData, PokemonParty *party, PokemonParty *enemyParty,
                                BattleFieldStatus *status, HeapID heapId);
// Changes the levels of the parties for the challenge mode of the zone, which the keys of Unova Link unlock
void adjustPkmLvForChallengeKeys(BattleSetup *setup, GameData *gameData, u16 zoneId);
// Frees what the setup holds and clears it
void BattleSetup_FreeContents(BattleSetup *setup);
void BattleSetup_SetParty(BattleSetup *setup, PokemonParty *party, u32 client);
void BattleSetup_ApplyRegulation(BattleSetup *setup, Regulation *regulation, HeapID heapId);
// Gives a battle's trainer a name buffer and empty words
BattleSetupTrainer *TrainerBattleSetup_Create(HeapID heapId);
// A field status with the default background
void ResetBattleFieldStatus(BattleFieldStatus *status);
void BattleSetup_InitForRecord(BattleSetup *setup, GameData *gameData, HeapID heapId);
void BattleSetup_FreeForRecord(BattleSetup *setup);
void BattleSetup_AllocRecordBuffer(BattleSetup *setup, HeapID heapId);
void BattleRecord_Init(HeapID heapId);
void freeVSPlayerBlkClearPtr(void);

#endif // POKEBW2_SYSTEM_BATTLE_BATTLE_SETUP_H
