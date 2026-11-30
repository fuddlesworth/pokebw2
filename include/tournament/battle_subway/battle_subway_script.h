#ifndef POKEBW2_TOURNAMENT_BATTLE_SUBWAY_BATTLE_SUBWAY_SCRIPT_H
#define POKEBW2_TOURNAMENT_BATTLE_SUBWAY_BATTLE_SUBWAY_SCRIPT_H

#include "types.h"
#include "app/battle_recorder/battle_recorder_record_select.h"
#include "communication/irc/irc_battle_match.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"
#include "system/battle/battle_setup.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/system_easy_chat.h"

// The Battle Subway's work while the player is on the subway, which GameData_GetBSubwayScriptWork returns. Overlay 33's
// bsubway_scr.c and overlay 12 keep it, and script plugin 1 (overlay 50) drives it

// A Pokémon of a Battle Subway Trainer, which genSubwayBattleInstitutePokemon makes a party Pokémon of. The fields are
// the PokemonParty fields BattleSubwayScript_PackBattleMon copies into it
struct BSubwayPokemon {
    u16 species : 11;
    u16 form : 5;
    u16 item;
    u16 moves[4];
    u32 id;
    u32 personality;
    union {
        u32 all;
        struct {
            u32 hp : 5;
            u32 attack : 5;
            u32 defense : 5;
            u32 speed : 5;
            u32 specialAttack : 5;
            u32 specialDefense : 5;
            u32 unk30 : 2;
        } stat;
    } ivs;
    u8 evs[6];
    // Two bits per move
    u8 ppUps;
    u8 region;
    u8 ability;
    u8 happiness;
    u16 nickname[11];
    u8 nature;
    u8 padding39[3];
};

// The first two Pokémon picked for a trainer, to make them again: the ID they were made with, their files of the
// Pokémon arc, personalities and natures
struct BSubwayTeamConfig {
    u32 id;
    u16 files[2];
    u32 pids[2];
    u8 natures[2];
};

// A Trainer met in the Battle Subway or the Trial House
struct BSubwayTrainer {
    // The number of the trainer's file plus 1, which a Wi-Fi player's trainer leaves 0xffff as it has no file
    u32 fileNo;
    u16 trainerId;
    u8 padding6[2];
    u16 name[8];
    // What the Trainer says before the battle, or a sentence type of 0xffff and a message of file 0x178
    EasyChatData message;
    // What the Trainer says on winning and on losing
    u16 windowWords[4];
    u16 loseWords[4];
    BSubwayPokemon pokemon[4];
};

// The commands the multi-battle partners send each other, from GFL net command 0x2c00
enum {
    BATTLE_SUBWAY_COMM_MEMBERS = 0x2c00,
    BATTLE_SUBWAY_COMM_TRAINERS,
    BATTLE_SUBWAY_COMM_RETIRE,
    BATTLE_SUBWAY_COMM_PLAYER_INFO,
    BATTLE_SUBWAY_COMM_PLAY_MODE,
    BATTLE_SUBWAY_COMM_5,
    BATTLE_SUBWAY_COMM_6,
    BATTLE_SUBWAY_COMM_7,
    BATTLE_SUBWAY_COMM_MAX,
};

// The size of a command's data, in u16s
#define BATTLE_SUBWAY_COMM_BUF_LEN 35

// The beacon of a Battle Subway multi battle
typedef struct {
    PlayerInfo playerInfo;
    u8 mac[6];
    // 0x3a0b
    u16 gameId;
} BSubwayBeacon;

struct BSubwayScriptWork {
    // 0x12345678
    u32 magic;
    u32 heapId;
    u8 memberCount;
    u8 playMode;
    u8 gender;
    u8 partnerGender;
    // Set once the seventh round is won
    u16 winMax : 1;
    // Set by the scripts: the battle points of the round are then 10, or 30 on a super train, whatever the streak
    u16 fixedReward : 2;
    // Whether this player chose to retire, as sent to the partner: either's retiring retires both
    u16 retired : 1;
    u16 paddingC_4 : 1;
    // The partners entry of a multi train's partner, or 5 plus the gender of a wireless partner
    u16 partnerIndex : 3;
    // Whether the scripts synchronize the wireless partners before returning to Nimbasa
    u16 returnSyncRequired : 1;
    // Set when the network is already up, so that the train only adds its commands to it and removes them
    u16 useExistingNet : 1;
    // Cached presence of Battle Video slot 0: 0 unchecked, 1 empty, 2 present. Starting a save attempt marks it
    // present before that attempt finishes
    u16 videoState : 2;
    // Disables the save-video choice after the save sequence or for an incompatible partner
    u16 videoSaveDisabled : 1;
    u16 paddingC_13 : 3;
    u16 winCount;
    // The header's counter, for BattleRecord_FinishAndSaveSlot
    u16 videoCounter;
    // The BSUBWAY_COMM_* command to send
    u16 sendCommand;
    u8 padding14[4];
    // The wireless partner's stage number, the least the trainers are drawn at
    u16 partnerStageNumber;
    u16 partnerSpecies[2];
    // The party slots and species and items of the members entered
    u8 memberSlots[4];
    u16 memberSpecies[4];
    u16 memberItems[4];
    // The trainers of each round, two a round on a multi train
    u16 trainerNos[0x1d];
    GameData *gameData;
    BSubwayPlayData *playData;
    BSubwayScoreData *scoreData;
    BSubwayWifiData *wifiData;
    // Each member's chosen party slot plus 1
    u8 memberChoices[6];
    // The party screen's last index and result
    u16 pokemonSelectIndex;
    u16 pokemonSelectResult;
    u8 pad86[2];
    BSubwayTrainer trainers[2];
    // The partners to pick from on a multi train, their teams, and whether each team was made with rental items
    BSubwayTrainer partners[3];
    BSubwayTeamConfig teamConfigs[3];
    u8 partnerRentalItems[4];
    // The data of the command to send, and of the one received. Some commands write a PlayerInfo or a u32 over it,
    // which the array's 2-byte alignment and odd length rule out as a union member
    u16 sendBuf[BATTLE_SUBWAY_COMM_BUF_LEN];
    u16 recvBuf[BATTLE_SUBWAY_COMM_BUF_LEN];
    BSubwayBeacon beacon;
    // The menu that gathers the partner of a multi train over the wireless network
    CommEntryMenu *entryMenu;
    u16 *resultVar;
    // How many of the commands sent have arrived, counting this machine's own
    u8 recvCount;
    // 1 when only this machine's command is awaited
    u8 recvMode;
    u8 padding726;
    // The timing that the script waits for both machines to reach
    u8 timing;
    // What the partner's command answered
    u16 recvResult;
    // The script variable that a wait for a timing or a command gets its result in
    u16 resultVarId;
    PlayerInfo partner;
    // Opaque work the wireless-battle proc ignores (BattleSubwayScript_GetNameInputEncounterWork)
    u8 nameInputEncounterWork[0x58];
    IrcBattleMatchParam ircMatchParam;
    PokemonParty *allocatedBuffer;
    BattleSetup *battleSetup;
    BattleRecordSelectParam ov306Param;
    // BattleRecord_FinishAndSaveSlot's steps
    u16 videoSequence;
    u16 videoSaveSequence;
};

// Overlay 12's bsubway_comm.c
void BSubwayComm_InitNet(BSubwayScriptWork *bsw);
void BSubwayComm_AddCommands(BSubwayScriptWork *bsw);
void BSubwayComm_RemoveCommands(BSubwayScriptWork *bsw);
void BSubwayComm_SendTiming(u8 timing);
BOOL BSubwayComm_IsTimingRecv(u8 timing);
// Fills the send buffer for a command, mode being the command's number
void BSubwayComm_SetSendData(BSubwayScriptWork *bsw, u16 mode, u16 value);
BOOL BSubwayComm_Send(BSubwayScriptWork *bsw);
void BSubwayComm_SetRecvMode(BSubwayScriptWork *bsw, u8 mode);
BOOL BSubwayComm_CheckRecv(BSubwayScriptWork *bsw, u16 *var);
// Overlay 12
// Makes a party of count Pokémon at the level
void BattleInst_MakeParty(PokemonParty *party, const BSubwayPokemon *pkms, u16 level, int count, HeapID heapId);
// Makes a Pokémon from the file of the Battle Subway's Pokémon arc, with the personality, or one made from id when it
// is 0, the IVs and, when rentalItem is set, the rental item of the index. Returns the personality
u32 BattleInst_MakeRomPokemon(BSubwayPokemon *pkm, u32 arcId, u16 file, u32 id, u32 pid, u8 iv, u8 index,
                              BOOL rentalItem, HeapID heapId);
void *BattleInst_MakeRomTrainer(BSubwayTrainer *trainer, u32 arcId, u16 trainerId, u16 messageFile, HeapID heapId);
// Overlay 12's event_bsubway.c
// The party screen for picking the Pokémon to enter, from the rental party when rental is set
GameEvent *EventBSubwayPokemonSelect_Create(BSubwayScriptWork *bsw, GameSystem *gsys, u8 rental);
GameEvent *EventBSubwayBattle_Create(BSubwayScriptWork *bsw, GameSystem *gsys, Field *field);
// The message of a trainer of the train in a balloon over the actor
GameEvent *EventBSubwayTrainerMessage_Create(BSubwayScriptWork *bsw, GameSystem *gsys, int index, u16 actorId,
                                             u8 windowPosition);
GameEvent *EventBSubwayRecords_Create(GameSystem *gsys);
// The message of a saved leader in a balloon over the actor
GameEvent *EventBSubwayLeaderMessage_Create(GameSystem *gsys, u16 index, u16 actorId);

// Overlay 33's bsubway_scr.c
void BattleSubwayScript_ClearWorkPtr(GameSystem *gsys);
BSubwayScriptWork *BattleSubwayScript_CreateWork(GameSystem *gsys, u16 resume, u16 playMode);
void BattleSubwayScript_DeleteWork(GameSystem *gsys, BSubwayScriptWork *bsw);
void BattleSubwayScript_ChangeCommMultiMode(BSubwayScriptWork *bsw);
void BattleSubwayScript_SaveRestPlayData(BSubwayScriptWork *bsw);
void BattleSubwayScript_LoadMembers(BSubwayScriptWork *bsw, GameSystem *gsys);
void BattleSubwayScript_SavePlayDataMembers(BSubwayScriptWork *bsw);
u16 BattleSubwayScript_ResetSavedPlay(GameSystem *gsys);
void BattleSubwayScript_SetLoseScore(GameSystem *gsys, BSubwayScriptWork *bsw);
u16 BattleSubwayScript_AddBattlePoints(BSubwayScriptWork *bsw);
void BattleSubwayScreen_DrawTrainerNos(BSubwayScriptWork *bsw);
u16 BattleSubwayScript_SetSelectedMembers(BSubwayScriptWork *bsw, GameSystem *gsys);
BOOL BattleSubwayScript_IsWinMax(BSubwayScriptWork *bsw);
void BattleSubwayScript_SetClearScore(BSubwayScriptWork *bsw, GameSystem *gsys);
void BattleSubwayScript_ClearStateBits(BSubwayScriptWork *bsw, GameSystem *gsys);
void BattleSubwayScript_CreateRoundTrainers(BSubwayScriptWork *bsw);
u32 BattleSubwayScript_GetTrainerObjCode(BSubwayScriptWork *bsw, u16 index);
u16 BattleSubwayScript_UpdateStageRank(BSubwayScoreData *score, GameSystem *gsys, u32 op);
void BattleSubwayScript_LoadPartyCopy(BSubwayScriptWork *bsw);
PokemonParty *BattleSubwayScript_GetParty(BSubwayScriptWork *bsw);
BOOL BattleSubwayScript_IsTrainerNoUsed(const u16 *list, u16 value, u16 count);
u16 BattleSubwayScript_GetStageNumber(s32 value);
u16 BattleSubwayScript_GetWinCount(BSubwayScriptWork *bsw);
void BattleSubwayScript_IncWinCount(BSubwayScriptWork *bsw);
void BattleSubwayScript_SetWinCount(BSubwayScriptWork *bsw, u32 score);
void BattleSubwayScript_SaveRecordParty(BSubwayScriptWork *bsw, SaveControl *save, u32 a2, u32 winCount);
void BattleSubwayScript_SaveMemberParty(BSubwayScriptWork *bsw, SaveControl *save, u32 value);
void BattleSubwayScript_ClearWinCount(BSubwayScriptWork *bsw);
void BattleSubwayScript_SetWinCountFromRound(BSubwayScriptWork *bsw, u32 count, u32 extra);
u16 BattleSubwayScript_GetMemberNumber(u16 mode);
void BattleSubwayScript_CreatePartners(BSubwayScriptWork *bsw, u8 variant);
void BattleSubwayScreen_DrawTrainerNos(BSubwayScriptWork *bsw);
void BattleSubwayScript_PackBattleMon(BSubwayPokemon *dest, PartyPkm *pkm);
void *BattleSubwayScript_GetNameInputEncounterWork(BSubwayScriptWork *bsw);
BattleSetup *BattleSubwayScript_CreateBattleSetup(BSubwayScriptWork *bsw, GameSystem *gsys);
BOOL BattleSubwayScript_CreateTrainer(BSubwayScriptWork *bsw, BSubwayTrainer *trainer, u16 trainerId, u32 count,
                                      const u16 *species, const u16 *items, BSubwayTeamConfig *config, HeapID heapId);
u16 BattleSubwayScreen_DrawTrainerNumber(BSubwayScriptWork *bsw, u16 level, u8 index, u32 mode, u8 side);
u8 BattleSubwayScript_GetMonIv(u32 value);
void BattleSubwayScript_CreatePartnerMons(BSubwayScriptWork *bsw, BSubwayTrainer *trainer, u16 trainerId, u32 count,
                                          const BSubwayTeamConfig *config, HeapID heapId);
// Function name from swan
u16 randFFFFFFFFdivFFFF(BSubwayScriptWork *bsw);

// The range of trainer IDs a train's trainers come from, by level
typedef struct {
    u16 min;
    u16 max;
} BSubwayTrainerRange;

// Operations of BattleSubwayScript_UpdateStageRank.
// 1 and 2 are unused
enum {
    BATTLE_SUBWAY_RANK_GET = 0,
    BATTLE_SUBWAY_RANK_PROMOTE = 3,
    BATTLE_SUBWAY_RANK_CHECK_DEMOTION = 4,
};

#endif // POKEBW2_TOURNAMENT_BATTLE_SUBWAY_BATTLE_SUBWAY_SCRIPT_H
