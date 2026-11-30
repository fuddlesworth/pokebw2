#include "types.h"
#include "field/actor/actor.h"
#include "pml/pml_chatot_voice.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_regulation.h"
#include "system/battle/battle_examination.h"
#include "system/battle/battle_record.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/game/game_event_work.h"
#include "system/game/game_record.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_mail.h"
#include "system/player/player_medal_box.h"
#include "system/player/player_mystery_data.h"
#include "system/player/player_world_trade_data.h"
#include "system/save_data/save_data_adventure.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_c_gear.h"
#include "system/save_data/save_data_c_gear_picture.h"
#include "system/save_data/save_data_cygnus_save_control.h"
#include "system/save_data/save_data_dream_world.h"
#include "system/save_data/save_data_encounter.h"
#include "system/save_data/save_data_extra_block.h"
#include "system/save_data/save_data_field_actor.h"
#include "system/save_data/save_data_funfest.h"
#include "system/save_data/save_data_gimmick.h"
#include "system/save_data/save_data_hall_of_fame.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_key_data.h"
#include "system/save_data/save_data_misc.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_musical_distribution.h"
#include "system/save_data/save_data_player.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_pokedex_skin.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/save_data/save_data_reshiram_zekrom.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_save_table.h"
#include "system/save_data/save_data_survey.h"
#include "system/save_data/save_data_symbol.h"
#include "system/save_data/save_data_time_signature.h"
#include "system/save_data/save_data_traded_pokemon.h"
#include "system/save_data/save_data_trainer_data.h"
#include "system/save_data/save_data_trainer_game_info.h"
#include "system/save_data/save_data_trainer_log.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/save_data/save_data_unity_tower_floor.h"

// The tables of the saves' blocks: the main save's, and the one block of each extra save. The file has no code and no
// name in the ROM; save_table.c is a guess. That it is a file apart from save_control.c shows in the order of its
// tables, which MWCC only gives when the file defines nothing else.

// Where the saves are on the card, and the magic number in their footers
#define SAVE_MAIN_ADDR 0
#define SAVE_BACKUP_ADDR 0x26000
#define SAVE_SIZE 0x26000
#define SAVE_MAGIC 0x31053527

typedef void (*SaveBlockInit)(void *block);

static const SaveBlockDef SAVEDATA_INIT[SAVE_BLOCK_MAX] = {
    { SAVE_BLOCK_BOX_MAIN, BoxMainSave_GetBlockSize, (SaveBlockInit)BoxMainSave_InitBlock },
    { SAVE_BLOCK_BOX_TRAY + 0, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 1, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 2, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 3, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 4, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 5, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 6, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 7, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 8, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 9, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 10, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 11, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 12, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 13, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 14, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 15, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 16, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 17, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 18, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 19, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 20, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 21, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 22, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BOX_TRAY + 23, getSizeofBox, initFullBox },
    { SAVE_BLOCK_BAG, BagSave_GetBlockSize, (SaveBlockInit)BagSave_Init },
    { SAVE_BLOCK_PARTY, PokemonParty_GetSaveDataSize, (SaveBlockInit)PokemonParty_Init },
    { SAVE_BLOCK_TRAINER_DATA, getSizeofTrainerData, (SaveBlockInit)TrainerDataSave_Init },
    { SAVE_BLOCK_PLAYER, PlayerSave_GetBlockSize, (SaveBlockInit)PlayerSave_Init },
    { SAVE_BLOCK_UNITY_TOWER_SURVEY, UnityTower_GetSurveySaveSize, (SaveBlockInit)UnityTower_InitSurveySave },
    { SAVE_BLOCK_WIFI_LIST, getSizeofWifiData, (SaveBlockInit)initWifi },
    { SAVE_BLOCK_PALETTE_PAD, PalettePadFriendList_GetSize, (SaveBlockInit)PalettePadFriendList_Init },
    { SAVE_BLOCK_CGEAR, CGearSave_GetSize, (SaveBlockInit)CGearSave_Init },
    { SAVE_BLOCK_TIME_SIGNATURE, TimeSigSave_GetSize, (SaveBlockInit)TimeSigSave_Init },
    { SAVE_BLOCK_MYSTERY_GIFT, MysteryGiftSaveData_GetSize, (SaveBlockInit)MysteryGiftSaveData_Init },
    { SAVE_BLOCK_DREAM_WORLD, DreamWorldSave_GetSize, (SaveBlockInit)DreamWorldSave_Init },
    { SAVE_BLOCK_CHATTER, ChatotVoice_GetSize, (SaveBlockInit)initChatotChatter },
    { SAVE_BLOCK_ADVENTURE, getSizeofAdventureDataBlk, (SaveBlockInit)initAdventureDataBlk },
    { SAVE_BLOCK_RECORDS, GameRecords_GetSize, (SaveBlockInit)initTrainerCardInfoBlk },
    { SAVE_BLOCK_EASY_CHAT, EasyChatWordSave_GetSize, (SaveBlockInit)EasyChatWordSave_Init },
    { SAVE_BLOCK_MAIL, MailBox_GetSize, (SaveBlockInit)MailBox_Clear },
    { SAVE_BLOCK_FIELD_ACTORS, ActorSave_GetBlockSize, (SaveBlockInit)ActorSave_Init },
    { SAVE_BLOCK_MUSICAL, MusicalSave_GetSize, (SaveBlockInit)MusicalSave_Init },
    { SAVE_BLOCK_RESHIRAM_ZEKROM, ReshiramZekromSave_GetSize, (SaveBlockInit)ReshiramZekromSave_Init },
    { SAVE_BLOCK_TRAINER_LOG, TrainerLogSave_GetSize, (SaveBlockInit)TrainerLogSave_Init },
    { SAVE_BLOCK_EVENT_WORK, EventWork_GetBlockSize, (SaveBlockInit)EventWork_Init },
    { SAVE_BLOCK_WORLD_TRADE, WorldTradeData_GetBlockSize, (SaveBlockInit)WorldTradeData_Init },
    { SAVE_BLOCK_TOURNAMENT, getSizeofTourneyBlock, clearTournamentBlock },
    { SAVE_BLOCK_GIMMICK, GimmickSave_GetBlockSize, (SaveBlockInit)GimmickSave_Init },
    { SAVE_BLOCK_BATTLE_BOX, BattleBoxSave_GetSize, (SaveBlockInit)BattleBoxSave_Init },
    { SAVE_BLOCK_DAY_CARE, getSizeofBreedingBlock, (SaveBlockInit)setEggArea },
    // The only block whose functions are an overlay's, the field's (overlay 12)
    { SAVE_BLOCK_STRENGTH_ROCKS, StrengthRockSave_GetSize, (SaveBlockInit)StrengthRockSave_Init },
    { SAVE_BLOCK_TRAINER_GAME_INFO, TrainerGameInfo_GetSize, (SaveBlockInit)TrainerGameInfo_Init },
    { SAVE_BLOCK_HIGH_LINK, getSizeofProbabilityTable, (SaveBlockInit)probability },
    { SAVE_BLOCK_POKEDEX, getSizeofPokedexData, (SaveBlockInit)initPokedex },
    { SAVE_BLOCK_ENCOUNTER, EncounterSave_GetBlockSize, (SaveBlockInit)EncounterSave_Init },
    { SAVE_BLOCK_BATTLE_SUBWAY_PLAY, BSubwayPlayData_GetSize, (SaveBlockInit)BSubwayPlayData_Init },
    { SAVE_BLOCK_BATTLE_SUBWAY_SCORE, BSubwayScoreData_GetSize, (SaveBlockInit)BSubwayScoreData_Init },
    { SAVE_BLOCK_BATTLE_SUBWAY_WIFI, BSubwayWifiData_GetSize, (SaveBlockInit)BSubwayWifiData_Init },
    { SAVE_BLOCK_RECORD, RecordSave_GetSize, (SaveBlockInit)RecordSave_Init },
    { SAVE_BLOCK_SYMBOL, getSizeofNpcData, (SaveBlockInit)initNpcData },
    { SAVE_BLOCK_SURVEY, SurveySave_GetSize, (SaveBlockInit)SurveySave_Init },
    { SAVE_BLOCK_UNITY_TOWER_FLOOR, UnityTowerSave_GetBlockSize, (SaveBlockInit)UnityTowerSave_Init },
    { SAVE_BLOCK_TRIAL_HOUSE, TrialHouseSave_GetSize, (SaveBlockInit)TrialHouseSave_Init },
    { SAVE_BLOCK_FIRST_HALL_OF_FAME_TEAM, HallOfFameTeam_GetSize, (SaveBlockInit)HallOfFameTeam_Init },
    { SAVE_BLOCK_TRADED_POKEMON, TradedPokemonSave_GetSize, (SaveBlockInit)TradedPokemonSave_Init },
    { SAVE_BLOCK_MISC, getSizeofHollow_RivalData, (SaveBlockInit)clearHollowRivalData },
    { SAVE_BLOCK_JOIN_AVENUE, JoinAvenueSave_GetSize, (SaveBlockInit)JoinAvenueSave_Init },
    { SAVE_BLOCK_MEDAL_BOX, MedalBox_GetBlockSize, (SaveBlockInit)MedalBox_Init },
    { SAVE_BLOCK_KEY_DATA, KeyDataSave_GetSize, (SaveBlockInit)KeyDataSave_Init },
    { SAVE_BLOCK_FUNFEST, FunfestRecords_GetSize, (SaveBlockInit)FunfestRecords_Init },
    { SAVE_BLOCK_POKESTAR, PokestarSave_GetSize, (SaveBlockInit)PokestarSave_Init },
    { SAVE_BLOCK_DREAM_RADAR, getDreamRadarSaveSize, (SaveBlockInit)initDreamRadarSave },
};

// The one block of each extra save
static const SaveBlockDef sExtraBattleRecord0[] = {
    { 0, getSizeOfVSPlayer, (SaveBlockInit)clearVSPlayerBlk },
};

static const SaveBlockDef sExtraBattleRecord1[] = {
    { 0, getSizeOfVSPlayer, (SaveBlockInit)clearVSPlayerBlk },
};

static const SaveBlockDef sExtraBattleRecord2[] = {
    { 0, getSizeOfVSPlayer, (SaveBlockInit)clearVSPlayerBlk },
};

static const SaveBlockDef sExtraBattleRecord3[] = {
    { 0, getSizeOfVSPlayer, (SaveBlockInit)clearVSPlayerBlk },
};

static const SaveBlockDef sExtraCGearPicture[] = {
    { 0, CGearPictureSave_GetSize, (SaveBlockInit)CGearPictureSave_Init },
};

static const SaveBlockDef sExtraBattleExamination[] = {
    { 0, BattleExamination_GetSize, (SaveBlockInit)BattleExamination_Init },
};

static const SaveBlockDef sExtraMusicalDistribution[] = {
    { 0, MusicalDistribution_GetSaveSize, MusicalDistribution_InitBlock },
};

static const SaveBlockDef sExtraPokedexSkin[] = {
    { 0, PokedexSkinSave_GetSize, PokedexSkinSave_Init },
};

static const SaveBlockDef sExtraHallOfFame[] = {
    { 0, HallOfFameSave_GetSize, (SaveBlockInit)HallOfFameSave_Init },
};

static const SaveBlockDef sExtraPokestar[] = {
    { 0, getSizeOfPokestarBlock, (SaveBlockInit)clearPokestarBlock },
};

static const SaveBlockDef sExtraTournament0[] = {
    { 0, WorldTournamentDownloadNetData_GetSize, WorldTournamentDownloadNetData_Clear },
};

static const SaveBlockDef sExtraTournament1[] = {
    { 0, WorldTournamentDownloadNetData_GetSize, WorldTournamentDownloadNetData_Clear },
};

static const SaveBlockDef sExtraTournament2[] = {
    { 0, WorldTournamentDownloadNetData_GetSize, WorldTournamentDownloadNetData_Clear },
};

static const SaveBlockDef sExtraBlock20[] = {
    { 0, ExtraBlock20_GetSize, ExtraBlock20_Clear },
};

const SaveDataParams gSaveBlockData = {
    SAVEDATA_INIT, SAVE_BLOCK_MAX, SAVE_MAIN_ADDR, SAVE_BACKUP_ADDR, SAVE_SIZE, SAVE_MAGIC,
};

// The extra saves follow the main save's two copies. Only the Hall of Fame has a backup copy
const SaveDataParams gSaveExtraBlockData[SAVE_EXTRA_ID_MAX] = {
    { sExtraBattleRecord0, 1, 0x4c000, 0x4c000, 0x1a00, SAVE_MAGIC },
    { sExtraBattleRecord1, 1, 0x4da00, 0x4da00, 0x1a00, SAVE_MAGIC },
    { sExtraBattleRecord2, 1, 0x4f400, 0x4f400, 0x1a00, SAVE_MAGIC },
    { sExtraBattleRecord3, 1, 0x50e00, 0x50e00, 0x1a00, SAVE_MAGIC },
    { sExtraCGearPicture, 1, 0x52800, 0x52800, 0x2800, SAVE_MAGIC },
    { sExtraBattleExamination, 1, 0x55000, 0x55000, 0x800, SAVE_MAGIC },
    { sExtraMusicalDistribution, 1, 0x55800, 0x55800, 0x18000, SAVE_MAGIC },
    { sExtraPokedexSkin, 1, 0x6d800, 0x6d800, 0x6800, SAVE_MAGIC },
    { sExtraHallOfFame, 1, 0x74000, 0x75800, 0x1800, SAVE_MAGIC },
    { sExtraPokestar, 1, 0x77000, 0x77000, 0x600, SAVE_MAGIC },
    { sExtraPokestar, 1, 0x77600, 0x77600, 0x600, SAVE_MAGIC },
    { sExtraPokestar, 1, 0x77c00, 0x77c00, 0x600, SAVE_MAGIC },
    { sExtraPokestar, 1, 0x78200, 0x78200, 0x600, SAVE_MAGIC },
    { sExtraPokestar, 1, 0x78800, 0x78800, 0x600, SAVE_MAGIC },
    { sExtraPokestar, 1, 0x78e00, 0x78e00, 0x600, SAVE_MAGIC },
    { sExtraPokestar, 1, 0x79400, 0x79400, 0x600, SAVE_MAGIC },
    { sExtraPokestar, 1, 0x79a00, 0x79a00, 0x600, SAVE_MAGIC },
    { sExtraTournament0, 1, 0x7a000, 0x7a000, 0x1400, SAVE_MAGIC },
    { sExtraTournament1, 1, 0x7b400, 0x7b400, 0x1400, SAVE_MAGIC },
    { sExtraTournament2, 1, 0x7c800, 0x7c800, 0x1400, SAVE_MAGIC },
    { sExtraBlock20, 1, 0x7dc00, 0x7dc00, 0x400, SAVE_MAGIC },
};
