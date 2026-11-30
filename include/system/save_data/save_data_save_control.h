#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_SAVE_CONTROL_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_SAVE_CONTROL_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/rtc.h"
#include "struct_decls.h"
#include "system/game/game_playtime.h"
#include "system/save_data/save_data_memory_link.h"
#include "system/save_data/save_data_player.h"
#include "system/save_data/save_data_time_signature.h"
#include "system/save_data/save_data_trainer_data.h"

// The game's save (save_control.c, the ROM's name): the main save with its backup copy, and the extra saves that
// follow it on the card, each loaded on its own. Names from swan (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0) where the functions have them; the fields' names are ours, except sv_extra, which an assert names

// The main save's blocks, by their IDs
enum {
    SAVE_BLOCK_BOX_MAIN,
    // The first of the 24 trays
    SAVE_BLOCK_BOX_TRAY,
    SAVE_BLOCK_BAG = 0x19,
    SAVE_BLOCK_PARTY,
    SAVE_BLOCK_TRAINER_DATA,
    SAVE_BLOCK_PLAYER,
    SAVE_BLOCK_UNITY_TOWER_SURVEY,
    SAVE_BLOCK_WIFI_LIST,
    SAVE_BLOCK_PALETTE_PAD,
    SAVE_BLOCK_CGEAR,
    SAVE_BLOCK_TIME_SIGNATURE,
    SAVE_BLOCK_MYSTERY_GIFT,
    SAVE_BLOCK_DREAM_WORLD,
    SAVE_BLOCK_CHATTER,
    SAVE_BLOCK_ADVENTURE,
    SAVE_BLOCK_RECORDS,
    SAVE_BLOCK_EASY_CHAT,
    SAVE_BLOCK_MAIL,
    SAVE_BLOCK_FIELD_ACTORS,
    SAVE_BLOCK_MUSICAL,
    SAVE_BLOCK_RESHIRAM_ZEKROM,
    SAVE_BLOCK_TRAINER_LOG,
    SAVE_BLOCK_EVENT_WORK,
    SAVE_BLOCK_WORLD_TRADE,
    SAVE_BLOCK_TOURNAMENT,
    SAVE_BLOCK_GIMMICK,
    SAVE_BLOCK_BATTLE_BOX,
    SAVE_BLOCK_DAY_CARE,
    SAVE_BLOCK_STRENGTH_ROCKS,
    SAVE_BLOCK_TRAINER_GAME_INFO,
    SAVE_BLOCK_HIGH_LINK,
    SAVE_BLOCK_POKEDEX,
    SAVE_BLOCK_ENCOUNTER,
    SAVE_BLOCK_BATTLE_SUBWAY_PLAY,
    SAVE_BLOCK_BATTLE_SUBWAY_SCORE,
    SAVE_BLOCK_BATTLE_SUBWAY_WIFI,
    SAVE_BLOCK_RECORD,
    SAVE_BLOCK_SYMBOL,
    SAVE_BLOCK_SURVEY,
    SAVE_BLOCK_UNITY_TOWER_FLOOR,
    SAVE_BLOCK_TRIAL_HOUSE,
    SAVE_BLOCK_FIRST_HALL_OF_FAME_TEAM,
    SAVE_BLOCK_TRADED_POKEMON,
    SAVE_BLOCK_MISC,
    SAVE_BLOCK_JOIN_AVENUE,
    SAVE_BLOCK_MEDAL_BOX,
    SAVE_BLOCK_KEY_DATA,
    SAVE_BLOCK_FUNFEST,
    SAVE_BLOCK_POKESTAR,
    SAVE_BLOCK_DREAM_RADAR,
    SAVE_BLOCK_MAX,
};

// The extra saves, each of one block. Only the Hall of Fame has a backup copy
typedef enum {
    SAVE_EXTRA_ID_BATTLE_RECORD_0,
    SAVE_EXTRA_ID_BATTLE_RECORD_1,
    SAVE_EXTRA_ID_BATTLE_RECORD_2,
    SAVE_EXTRA_ID_BATTLE_RECORD_3,
    SAVE_EXTRA_ID_CGEAR_PICTURE,
    SAVE_EXTRA_ID_BATTLE_EXAMINATION,
    SAVE_EXTRA_ID_MUSICAL_DISTRIBUTION,
    SAVE_EXTRA_ID_POKEDEX_SKIN,
    SAVE_EXTRA_ID_HALL_OF_FAME,
    // Eight films
    SAVE_EXTRA_ID_POKESTAR_0,
    // Three downloaded tournaments
    SAVE_EXTRA_ID_TOURNAMENT_0 = 17,
    SAVE_EXTRA_ID_TOURNAMENT_1,
    SAVE_EXTRA_ID_TOURNAMENT_2,
    // A block of 0xc8 bytes
    SAVE_EXTRA_ID_20,
    SAVE_EXTRA_ID_MAX
} SaveExtraID;

// What SaveControl_GetErrors returns: the main save had a block that only one copy had right, or was broken and has
// been initialized. An extra save that could not be loaded has the bit of its ID above them, and the data outside the
// save the last two
#define SAVE_CONTROL_ERROR_PARTIAL 0x1
#define SAVE_CONTROL_ERROR_BROKEN 0x2
#define SAVE_CONTROL_ERROR_EXTRA(extraId) (1 << ((extraId) + 2))
#define SAVE_CONTROL_ERROR_GIFTS_BROKEN 0x800000
#define SAVE_CONTROL_ERROR_KEYS_BROKEN 0x1000000

struct SaveControl {
    // No save was loaded, so the game starts anew
    u8 newGame;
    // The card holds a save
    u8 dataExists;
    // Cleared when both copies of the save loaded right
    u8 loadNotClean;
    // TrainerDataSave_IsIntroSave at the start of a save, which canceling restores
    u8 wasIntroSave;
    // What SaveOutside told of the data outside the save
    u8 giftsLoaded;
    u8 giftsBroken;
    u8 keysLoaded;
    u8 keysBroken;
    // The next save calls DreamRadar_MarkRead, which marks Dream Radar's data on the card as read
    u8 markDreamRadarRead;
    u32 errors;
    SaveData *sv;
    SaveData *sv_extra[SAVE_EXTRA_ID_MAX];
    MemoryLinkSave *memoryLink;
}; // size: 0x6c

// Loads the save, its extra saves' state and the data outside the save
SaveControl *SaveControl_Create(HeapID heapId);
SaveControl *SaveControl_GetInstance(void);
// Frees the save data and its control
void SaveControl_Free(void);
EncounterSave *SaveControl_GetEncounterSave(SaveControl *save);
u32 SaveControl_LoadExtraBlock(SaveControl *save, u32 block, HeapID heapId, void *buffer, u32 size);
// The save data Game Sync uploads, and its size
void *SaveControl_GetUploadData(SaveControl *save, u32 *size);
// The sizes of a downloaded C-Gear skin and Pokédex skin, and a Pokédex skin block's valid flag
u32 CGearPictureSave_GetSize(void);
u32 PokedexSkinSave_GetSize(void);
void PokedexSkinSave_SetValid(PokedexSkinSave *block, u32 valid);
// A Pokédex skin block's characters and palette, and whether it is valid
void *PokedexSkinSave_GetChars(PokedexSkinSave *block);
void *PokedexSkinSave_GetPalette(PokedexSkinSave *block);
BOOL PokedexSkinSave_IsValid(PokedexSkinSave *block);
// Reads the downloaded musical's save block (6) into a new work, its archive and the archive's size, and frees it
MusicalDistributionWork *MusicalDistribution_Load(GameData *gameData, HeapID heapId);
void MusicalDistribution_Free(MusicalDistributionWork *work);
void *MusicalDistribution_GetData(MusicalDistributionWork *work);
u32 MusicalDistribution_GetDataSize(MusicalDistributionWork *work);
// Imports a downloaded musical, a step a frame until it returns TRUE
MusicalDistributionWork *MusicalDistribution_StartWrite(GameData *gameData, void *data, u32 size, HeapID heapId);
BOOL MusicalDistribution_WriteStep(MusicalDistributionWork *work);
void *getAddressOfExtraSaveBlk(SaveControl *save, u32 extraId, u32 block);
void freeIntermediateSaveExtraBlksAfterLoad2(SaveControl *save, u32 block);
u32 SaveControl_GetStatus(SaveControl *save);
void SaveControl_GetChangedSize(SaveControl *save, u32 *changed, u32 *total);
// The bytes written so far of the save in progress, SaveData_GetBytesWritten of the save's SaveData
u32 SaveControl_GetBytesWritten(SaveControl *save);
u32 SaveControl_GetErrors(SaveControl *save);
void SaveControl_InitNewGame(SaveControl *save);
// Loads the save again, returning a SAVE_LOAD_RESULT_*
u32 SaveControl_Reload(SaveControl *save);
TrainerGameInfoSave *getTrainerGameInfoAddress(SaveControl *save);
u16 TrainerGameInfo_GetSurveyRank(TrainerGameInfoSave *info);
void TrainerGameInfo_SetSurveyRank(TrainerGameInfoSave *info, u32 value);
// The name at the end of the C-Gear block, its init and its getter
void CGearName_Init(u16 *name);
u16 *CGearName_GetFromSave(SaveControl *save);
const u16 *TrainerGameInfo_GetGreeting(TrainerGameInfoSave *info);
void TrainerGameInfo_SetGreeting(TrainerGameInfoSave *info, StringBuf *name);
const u16 *TrainerGameInfo_GetThanks(TrainerGameInfoSave *info);
void TrainerGameInfo_SetThanks(TrainerGameInfoSave *info, StringBuf *name);
void CGearName_Set(u16 *dest, StringBuf *name);
const u16 *CGearName_Get(u16 *name);
u16 TrainerGameInfo_GetSurveyQuestion(TrainerGameInfoSave *info);
u16 TrainerGameInfo_GetSurveyAnswer(TrainerGameInfoSave *info, u8 index);
// Adds to a survey question's count, up to 0xffff
void TrainerGameInfo_AddSurveyCount(TrainerGameInfoSave *info, u8 index, u16 count);
// Poké Transfer's high score, 28 bits
u32 TrainerGameInfo_GetPaletteParkHighScore(TrainerGameInfoSave *info);
void TrainerGameInfo_SetPaletteParkHighScore(TrainerGameInfoSave *info, u32 score);
// How the last Poké Transfer session ended, 4 bits, which the Poké Transfer Lab's scripts react to: Pokémon were
// transferred, with a new high score, or none; the connection failed, before or after some were; or the player quit,
// which is also the value set when the session starts
enum {
    PALETTE_PARK_RESULT_TRANSFERRED,
    PALETTE_PARK_RESULT_HIGH_SCORE,
    PALETTE_PARK_RESULT_NONE_TRANSFERRED,
    PALETTE_PARK_RESULT_ERROR,
    PALETTE_PARK_RESULT_CANCELED,
    PALETTE_PARK_RESULT_ERROR_AFTER_TRANSFER,
};
u8 TrainerGameInfo_GetPaletteParkResult(TrainerGameInfoSave *info);
void TrainerGameInfo_SetPaletteParkResult(TrainerGameInfoSave *info, u8 result);
u32 getCash(TrainerGameInfoSave *info);
u32 addCashToTotal(TrainerGameInfoSave *info, u32 amount);
// Stops at 0
u32 subCashFromTotal(TrainerGameInfoSave *info, u32 amount);

// The area NPC data, which keeps the symbol encounters of the Entree Forest, encrypted
AreaNPCSave *getAreaNPCData(SaveControl *save);
void decryptNpcData(AreaNPCSave *npcData);
void SymbolSave_Decrypt(AreaNPCSave *npcData);
u32 SymbolSave_FindFreeSlot(AreaNPCSave *npcData, u32 kind);
u32 SymbolSave_GetKindOfSlot(u32 index);
void SymbolSave_RemoveSlot(AreaNPCSave *npcData, u32 index);
// Whether the Entree Forest Pokémon, packed as EntreeForestPokemon is, is valid, checking its form when check is set
BOOL SymbolSave_HasPokemon(SaveControl *save, u32 *pokemon, HeapID heapId, BOOL check);
void SymbolSave_UpdateDeepestArea(AreaNPCSave *npcData, u16 index);
// Puts a Pokémon from the Dream World in the Entree Forest: its species, move, sex and form, an actor type below 9,
// and size 2 for a big overworld sprite or 3
void SymbolSave_AddPokemon(AreaNPCSave *npcData, u16 species, u16 move, u8 sex, u8 form, u8 actorType, u32 size);

// Returns a pointer to one of the save's blocks
void *SaveControl_GetBlockPtr(SaveControl *save, u32 block);
u32 BattleRecord_IsSlotValid(SaveControl *save, HeapID heapId, u32 *result, u32 slot);
u32 BattleRecord_FinishAndSaveSlot(GameData *gameData, HeapID heapId, u32 modeIndex, u32 counter, u32 slot, u16 *seq,
                                   u16 *saveSequence);
u32 BattleRecord_IsVersionSupported(u8 version);
void BattleRecord_LoadToolOverlay(void);
void BattleRecord_UnloadToolOverlay(void);

// Save block 0x45, which swan calls the key data. It keeps the Black Tower's and White Treehollow's progress, and the
// Trainers there that have been defeated (CheckTrainerAlreadyDefeated)
KeyDataSave *getKeyDataBlkAddress(SaveControl *save);
void KeyDataSave_ClearRun(KeyDataSave *keyData);
u8 KeyDataSave_GetProgress(KeyDataSave *keyData, u32 kind);
u32 KeyDataSave_GetSeed(KeyDataSave *keyData);
BOOL KeyDataSave_IsTrainerDefeated(KeyDataSave *keyData, u32 word, u32 bit);
u16 KeyDataSave_CountDefeatedTrainers(KeyDataSave *keyData);
u8 KeyDataSave_IsInChallenge(KeyDataSave *keyData);
u8 KeyDataSave_GetFloorInArea(KeyDataSave *keyData);
u8 KeyDataSave_GetRoom(KeyDataSave *keyData);
void KeyDataSave_SetProgress(KeyDataSave *keyData, u8 value, u32 kind);
void KeyDataSave_SetSeed(KeyDataSave *keyData, u32 value);
void KeyDataSave_SetTrainerDefeated(KeyDataSave *keyData, u32 word, u32 bit, BOOL set);
void KeyDataSave_SetInChallenge(KeyDataSave *keyData, u8 value);
void KeyDataSave_SetFloor(KeyDataSave *keyData, u8 value);
void KeyDataSave_SetRoom(KeyDataSave *keyData, u8 value);
BOOL KeyDataSave_IsFlagSet(KeyDataSave *keyData, u32 bit);
void KeyDataSave_SetFlag(KeyDataSave *keyData, u32 bit, BOOL set);
u8 KeyDataSave_GetArea(KeyDataSave *keyData);
u8 KeyDataSave_GetAreaFirstFloor(int area);
u8 KeyDataSave_GetAreaFloorCount(u8 area);
u32 KeyDataSave_GetMoney(KeyDataSave *keyData);
void KeyDataSave_SetMoney(KeyDataSave *keyData, u32 value);

// Save block 0x42, which keeps the rival's name
RivalDataSave *getHollow_RivalData(SaveControl *save);
// Save block 0x42, and setting a byte of it
HollowRivalSave *getHollow_RivalBlk(SaveControl *save);
void HollowRivalSave_SetMeetingToday(HollowRivalSave *rival, u32 value);
// The rival's hollow data: a value of an index, a flag of an index, and the hollows visited
void HollowRivalSave_SetValue(HollowRivalSave *block, u32 index, u16 value);
u16 HollowRivalSave_GetValue(HollowRivalSave *block, u16 index);
void HollowRivalSave_SetFlag(HollowRivalSave *block, u16 index, u32 value);
void HollowRivalSave_ClearMeeting(HollowRivalSave *block);
u16 HollowRivalSave_GetMeeting(HollowRivalSave *block);
void HollowRivalSave_SetHasSpecies(HollowRivalSave *block, u32 value);
void HollowRivalSave_SetSpecies(HollowRivalSave *block, u16 value);
void HollowRivalSave_SetMet(HollowRivalSave *block, u32 value);
BOOL HollowRivalSave_GetHollowFlag(HollowRivalSave *block, int index);
// The C-Gear's save block (getCGearDataBlkAddress)
// Copies the C-Gear's record at index, 4 u16
void Misc_AddMetTrainer(RivalDataSave *rivalData, u32 id);
void copyRivalNameIntoHollowBlock(RivalDataSave *data, const u16 *name);
const u16 *getPtrToRivalName(RivalDataSave *data);
u32 TrainerGameInfo_GetStartMenuFlags(TrainerGameInfoSave *info);
void TrainerGameInfo_SetStartMenuFlags(TrainerGameInfoSave *info, u32 value);
u32 TrainerGameInfo_GetKeyNotice(TrainerGameInfoSave *info);
void TrainerGameInfo_SetKeyNotice(TrainerGameInfoSave *info, u32 value);
u32 getBadgeCount(TrainerGameInfoSave *info);
// Two bits for each of the start menu's items that are added later: TrainerGameInfo_AddStartMenuItemFlags sets bits,
// and TrainerGameInfo_GetStartMenuItemFlags returns them. 1 marks the item as new
void TrainerGameInfo_AddStartMenuItemFlags(TrainerGameInfoSave *info, u32 item, u32 bits);
u8 TrainerGameInfo_GetStartMenuItemFlags(TrainerGameInfoSave *info, u32 item);
BOOL SaveControl_IsDataAlreadyPresent(SaveControl *save);
// Whether the save is of another game, which the report may not overwrite
BOOL SaveControl_IsNewGameOverSave(SaveControl *save);

// Saving a step at a time: SaveControl_StartSave starts, SaveControl_ContinueSave continues and returns the status, and
// SaveControl_CancelSave cancels
void SaveControl_StartSave(SaveControl *save);
u32 SaveControl_ContinueSave(SaveControl *save);
void SaveControl_CancelSave(SaveControl *save);
// The same for one block: SaveControl_StartExtraSave starts and SaveControl_ContinueExtraSave continues
void SaveControl_StartExtraSave(SaveControl *save, u32 block);
u32 SaveControl_ContinueExtraSave(SaveControl *save, u32 block);
// Four flags of the save control, at 4 to 7
u8 SaveControl_GetGiftsLoaded(SaveControl *save);
void SaveControl_SetGiftsLoaded(SaveControl *save, u32 value);
u8 SaveControl_GetGiftsBroken(SaveControl *save);
void SaveControl_SetGiftsBroken(SaveControl *save, u32 value);
u8 SaveControl_GetKeysLoaded(SaveControl *save);
void SaveControl_SetKeysLoaded(SaveControl *save, u32 value);
u8 SaveControl_GetKeysBroken(SaveControl *save);
void SaveControl_SetKeysBroken(SaveControl *save, u32 value);
// Used to delete the save data: SaveControl_OpenExtraBlock tells whether a block is in the save, and
// SaveControl_ClearExtraBlock clears it
void SaveControl_Erase(SaveControl *save);
u32 SaveControl_OpenExtraBlock(SaveControl *save, u32 block, HeapID heapId);
void SaveControl_InitExtraBlock(SaveControl *save, u32 block, u32 heapId, void *buffer, u32 size);
// Reads one of the two copies of a block from the card
BOOL SaveControl_ReadBlockCopy(SaveControl *save, u32 block, u32 copy, void *dest, u32 size);
void SaveControl_ClearExtraBlock(SaveControl *save, u32 block, HeapID heapId);
void freeIntermediateSaveExtraBlksAfterLoad(SaveControl *save, u32 block);
void DreamRadar_EraseSaveData(HeapID heapId);

DreamRadarSave *GetDreamRadarSaveBlock(SaveControl *save);
JoinAvenueSave *SaveControl_GetJoinAvenue(SaveControl *save);
EventWork *getConstDataBlock(SaveControl *save);
PokemonDexSave *getPokedexSaveAddress(SaveControl *save);
PokemonParty *SaveControl_GetPokemonPartySave(SaveControl *save);
WorldTradeData *SaveControl_GetWorldTradeData(SaveControl *save);
DreamWorldSave *getDreamWorldStuffAddress(SaveControl *save);
HighLinkSave *getHighLinkBlockAddress(SaveControl *save);
FunfestSave *FunfestRecords_GetFromSave(SaveControl *save);
// The Funfest mission records of FunfestRecords_GetFromSave's block: missions hosted, joined and completed, the most
// participants and the best score
u16 FunfestRecords_GetHosted(FunfestSave *save);
u16 FunfestRecords_GetJoined(FunfestSave *save);
// Count one more mission hosted and joined, up to 9999, and return the new count
u16 FunfestRecords_AddHosted(FunfestSave *records);
u16 FunfestRecords_AddJoined(FunfestSave *records);
u16 FunfestRecords_GetCompleted(FunfestSave *save);
u8 FunfestRecords_GetMostParticipants(FunfestSave *save);
u16 FunfestRecords_GetTopScores(FunfestSave *save);
// A Funfest mission's record in FunfestRecords_GetFromSave's block, by the mission's index, which is 0 for an index
// past the missions: a 14-bit count, another count, the highest level cleared (0 to 4) and whether the mission is new,
// which FunfestRecords_ClearMissionNew clears
u16 FunfestRecords_GetMissionCount(FunfestSave *records, u8 mission);
u16 FunfestRecords_GetMissionBest(FunfestSave *records, u8 mission);
u32 FunfestRecords_GetMissionLevel(FunfestSave *records, u8 mission);
BOOL FunfestRecords_IsMissionNew(FunfestSave *records, u8 mission);
void FunfestRecords_ClearMissionNew(FunfestSave *records, u8 mission);
KeyInfoSave *getKeyInfoSaveBlk(SaveControl *save);
// Whether a key system key is unlocked
BOOL KeyInfo_IsKeyUnlocked(KeyInfoSave *keyInfo, u32 key);
RecordSave *getRecordBlkAddress(SaveControl *save);
AdventureSave *getSaveAdventureDataBlk(SaveControl *save);
AdventureTime *getSaveAdventureTimeBlock(SaveControl *save);
TrainerCardSave *getTrainerCardDataBlkAddress(GameData *gameData);
// The same block as GameData_GetRecords
GameRecords *getTrainerCardInfoBlkAddress(SaveControl *save);
UnityTowerSurveySave *getUnityTower_SurveySaveBlkAddrress(SaveControl *save);

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_SAVE_CONTROL_H
