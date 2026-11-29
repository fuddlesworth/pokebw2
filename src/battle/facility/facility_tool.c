// The ROM names this file fld_btl_inst_tool.c.
// The battle facilities' tools: their trainers, Pokémon and battles, for the Battle Subway and the Trial House.
// Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "battle/facility/facility_tool.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/obj_codes.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "constants/trainer_classes.h"
#include "constants/version.h"
#include "field/map/map.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/math.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_battle_subway.h"
#include "tournament/battle_subway/battle_subway_script.h"
#include "tournament/world_tournament/world_tournament.h"

#define MOVE_FRUSTRATION 218

// The clients of a battle setup: the player, the trainer, the partner and the second trainer
typedef enum {
    CLIENT_PLAYER,
    CLIENT_ENEMY,
    CLIENT_PARTNER,
    CLIENT_ENEMY_2,
} SetupClient;

static void BattleSetup_SetTrialHouseParty(BattleSetup *setup, BSubwayTrainer *trainer, int client, u32 mode, int count,
                                           HeapID heapId);
static void BattleInst_SetSetupTrainer(u32 mode, u32 trainerId, const BSubwayTrainer *trainer, BattleSetupTrainer *dest,
                                       u32 aiFlags, BOOL clearWords, BOOL copyWords);
static BattleSetup *BattleSetup_SetTrainerTrialHouse(GameSystem *gsys, u16 mode, BattleFieldStatus *status, BOOL record,
                                                     HeapID heapId);
static void RestrictPlayerParty(PokemonParty *src, PokemonParty *dest, int count, u16 level, HeapID heapId);
static void LoadTrialHouseParty(BSubwayTrainer *trainer, PokemonParty *party, u16 level, int count, HeapID heapId);
static void genSubwayBattleInstitutePokemon(const BSubwayPokemon *src, PartyPkm *pkm, u16 level);
static void BattleInst_ReadPokemonData(u32 arcId, BSubwayPokemonData *data, u32 file);
static u16 BattleInst_Random16(MATHRandContext32 *rand);
static u8 BattleInst_GetTrainerIV(u32 trainerId);
static BOOL BattleInst_TrainerHasWords(const BSubwayTrainer *trainer);

// The items of the rental Pokémon
static const u16 sRentalItems[4] = { ITEM_BRIGHT_POWDER, ITEM_LUM_BERRY, ITEM_LEFTOVERS, ITEM_QUICK_CLAW };

// The OBJ code of each trainer class's actor
static const struct {
    u16 trainerClass;
    u16 objCode;
} sTrainerClassObjCodes[] = {
    { TRAINER_CLASS_YOUNGSTER, OBJ_CODE_YOUNGSTER },
    { TRAINER_CLASS_LASS, OBJ_CODE_LASS },
    { TRAINER_CLASS_SCHOOL_KID_M, OBJ_CODE_SCHOOL_KID_M },
    { TRAINER_CLASS_SCHOOL_KID_F, OBJ_CODE_SCHOOL_KID_F },
    { TRAINER_CLASS_RICH_BOY, OBJ_CODE_RICH_BOY },
    { TRAINER_CLASS_LADY, OBJ_CODE_LADY },
    { TRAINER_CLASS_PRESCHOOLER_M, OBJ_CODE_PRESCHOOLER_M },
    { TRAINER_CLASS_PRESCHOOLER_F, OBJ_CODE_PRESCHOOLER_F },
    { TRAINER_CLASS_BACKPACKER_M, OBJ_CODE_BACKPACKER_M },
    { TRAINER_CLASS_BACKPACKER_F, OBJ_CODE_BACKPACKER_F },
    { TRAINER_CLASS_WAITER, OBJ_CODE_WAITER },
    { TRAINER_CLASS_WAITRESS, OBJ_CODE_WAITRESS },
    { TRAINER_CLASS_POKEFAN_M, OBJ_CODE_POKEFAN_M },
    { TRAINER_CLASS_POKEFAN_F, OBJ_CODE_POKEFAN_F },
    { TRAINER_CLASS_DOCTOR, OBJ_CODE_DOCTOR },
    { TRAINER_CLASS_NURSE, OBJ_CODE_NURSE },
    { TRAINER_CLASS_CYCLIST_M, OBJ_CODE_CYCLIST_M },
    { TRAINER_CLASS_CYCLIST_F, OBJ_CODE_CYCLIST_F },
    { TRAINER_CLASS_GENTLEMAN, OBJ_CODE_GENTLEMAN },
    { TRAINER_CLASS_SOCIALITE, OBJ_CODE_SOCIALITE },
    { TRAINER_CLASS_PKMN_BREEDER_M, OBJ_CODE_PKMN_BREEDER_M },
    { TRAINER_CLASS_PKMN_BREEDER_F, OBJ_CODE_PKMN_BREEDER_F },
    { TRAINER_CLASS_SCIENTIST_M_52, OBJ_CODE_SCIENTIST_M_52 },
    { TRAINER_CLASS_SCIENTIST_F_46, OBJ_CODE_SCIENTIST_F_46 },
    { TRAINER_CLASS_PSYCHIC_M, OBJ_CODE_PSYCHIC_M },
    { TRAINER_CLASS_PSYCHIC_F, OBJ_CODE_PSYCHIC_F },
    { TRAINER_CLASS_BLACK_BELT, OBJ_CODE_BLACK_BELT },
    { TRAINER_CLASS_BATTLE_GIRL, OBJ_CODE_BATTLE_GIRL },
    { TRAINER_CLASS_PKMN_RANGER_M, OBJ_CODE_PKMN_RANGER_M },
    { TRAINER_CLASS_PKMN_RANGER_F, OBJ_CODE_PKMN_RANGER_F },
    { TRAINER_CLASS_ACE_TRAINER_M, OBJ_CODE_ACE_TRAINER_M },
    { TRAINER_CLASS_ACE_TRAINER_F, OBJ_CODE_ACE_TRAINER_F },
    { TRAINER_CLASS_VETERAN_M, OBJ_CODE_VETERAN_M },
    { TRAINER_CLASS_VETERAN_F, OBJ_CODE_VETERAN_F },
    { TRAINER_CLASS_FISHERMAN, OBJ_CODE_FISHERMAN },
    { TRAINER_CLASS_HIKER, OBJ_CODE_HIKER },
    { TRAINER_CLASS_WORKER_44, OBJ_CODE_WORKER_44 },
    { TRAINER_CLASS_WORKER_26, OBJ_CODE_WORKER_26 },
    { TRAINER_CLASS_HARLEQUIN_32, OBJ_CODE_HARLEQUIN_233 },
    { TRAINER_CLASS_ARTIST, OBJ_CODE_ARTIST },
    { TRAINER_CLASS_POLICEMAN, OBJ_CODE_POLICEMAN },
    { TRAINER_CLASS_ROUGHNECK, OBJ_CODE_ROUGHNECK },
    { TRAINER_CLASS_BIKER, OBJ_CODE_BIKER },
    { TRAINER_CLASS_JANITOR, OBJ_CODE_JANITOR },
    { TRAINER_CLASS_DEPOT_AGENT, OBJ_CODE_DEPOT_AGENT },
    { TRAINER_CLASS_PILOT, OBJ_CODE_PILOT },
    { TRAINER_CLASS_CLERK_M_66, OBJ_CODE_CLERK_M_67 },
    { TRAINER_CLASS_CLERK_M_67, OBJ_CODE_CLERK_M_67 },
    { TRAINER_CLASS_PARASOL_LADY, OBJ_CODE_PARASOL_LADY },
    { TRAINER_CLASS_BAKER, OBJ_CODE_BAKER },
    { TRAINER_CLASS_NURSERY_AIDE, OBJ_CODE_NURSERY_AIDE },
    { TRAINER_CLASS_MAID, OBJ_CODE_65 },
    { TRAINER_CLASS_CLERK_F, OBJ_CODE_CLERK_F },
};

static void BattleSetup_SetTrialHouseParty(BattleSetup *setup, BSubwayTrainer *trainer, int client, u32 mode, int count,
                                           HeapID heapId) {
    BattleSetupTrainer *dest = setup->trainers[client];
    BOOL clearWords, copyWords;

    switch (client) {
    case CLIENT_ENEMY:
        clearWords = TRUE;
        copyWords = TRUE;
        break;
    case CLIENT_ENEMY_2:
        clearWords = FALSE;
        copyWords = FALSE;
        break;
    case CLIENT_PARTNER:
        clearWords = TRUE;
        copyWords = FALSE;
        break;
    }
    BattleInst_SetSetupTrainer(mode, trainer->fileNo, trainer, dest, 0x87, clearWords, copyWords);
    LoadTrialHouseParty(trainer, setup->party[client], 50, count, heapId);
}

BattleSetup *SetupTrialHouseBattle(GameSystem *gsys, PokemonParty *party, u32 mode, BSubwayTrainer *trainers,
                                   BSubwayTrainer *partner, int count) {
    GameData *gameData = GSYS_GetGameData(gsys);
    u16 type = mode;
    BattleFieldStatus status;
    BattleSetup *setup = BattleSetup_SetTrainerTrialHouse(gsys, type, &status, TRUE, 4);
    SetupClient client = CLIENT_PLAYER;
    PlayerInfo *info = GetGameDataPlayerInfo(gameData);

    setup->playerInfo[client] = info;
    RestrictPlayerParty(party, setup->party[client], count, 50, 4);
    BattleSetup_SetTrialHouseParty(setup, trainers, CLIENT_ENEMY, type, count, 4);
    if (setup->fieldSituation.multiMode != BATTLE_MULTI_MODE_NONE) {
        BattleSetup_SetTrialHouseParty(setup, &trainers[1], CLIENT_ENEMY_2, type, count, 4);
    }
    if (setup->fieldSituation.multiMode == BATTLE_MULTI_MODE_TRAINER_2V2) {
        BattleSetup_SetTrialHouseParty(setup, partner, CLIENT_PARTNER, type, count, 4);
    }
    BattleSetup_PostProcessTrialHouse(setup);
    return setup;
}

// Sets up the client's trainer from trainer, numbered from trainerIdBase
static inline void SetTrialHouseTrainer(BattleSetup *setup, SetupClient client, const BSubwayTrainer *trainer,
                                        u32 trainerIdBase) {
    setup->trainers[client]->trainerId = trainer->fileNo - 1;
    BattleInst_SetSetupTrainer(0, trainerIdBase + setup->trainers[client]->trainerId, trainer, setup->trainers[client],
                               0x87, TRUE, FALSE);
}

// A Trial House battle against one trainer, of levels between minLevel and maxLevel
BattleSetup *SetupInfinityDungeonBattle(GameSystem *gsys, PokemonParty *party, int partyCount, int mode, int count,
                                        BSubwayTrainer *trainer, u32 unused, u32 trainerIdBase, u16 maxLevel,
                                        u16 minLevel, u32 a10, u8 version, u32 bgType, Field *field,
                                        MATHRandContext32 *rand) {
    GameData *gameData = GSYS_GetGameData(gsys);
    BattleFieldStatus status;
    BattleSetup *setup;
    SetupClient client;
    PlayerInfo *info;
    u16 level;

    // Only mode 0 makes the setup, so the others use it unset
    if (mode <= 0) {
        setup = BattleSetup_SetTrainerTrialHouse(gsys, 0, &status, FALSE, 4);
    }
    client = CLIENT_PLAYER;
    info = GetGameDataPlayerInfo(gameData);
    setup->playerInfo[client] = info;
    RestrictPlayerParty(party, setup->party[client], partyCount, 0, 4);
    client = CLIENT_ENEMY;
    SetTrialHouseTrainer(setup, client, trainer, trainerIdBase);
    level = minLevel + BattleInst_Random16(rand) % (maxLevel - minLevel + 1);
    LoadTrialHouseParty(trainer, setup->party[client], level, count, 4);
    if (version == VERSION_BLACK2) {
        setup->fieldSituation.env.bgType = bgType;
        setup->fieldSituation.env.terrain = 0x12;
    } else {
        setup->fieldSituation.env.bgType = bgType;
        setup->fieldSituation.env.terrain = 0x13;
    }
    adjustPkmLvForChallengeKeys(setup, gameData, Field_GetPlayerStateZoneID(field));
    return setup;
}

// A battle with the player's rental Pokémon
BattleSetup *BattleSetup_SetTrainerRental(GameSystem *gsys, PokemonParty *party, int mode) {
    GameData *gameData = GSYS_GetGameData(gsys);
    BattleFieldStatus status;
    BattleSetup *setup;
    SetupClient client;

    SaveBattleFieldStatus(&status, gameData, GSYS_GetField(gsys));
    setup = BattleSetup_Create(4);
    switch (mode) {
    case WORLD_TOURNAMENT_STYLE_SINGLE:
        BattleSetup_SetTrainer1v1Single(setup, gameData, &status, 0, 4);
        break;
    case WORLD_TOURNAMENT_STYLE_DOUBLE:
        BattleSetup_SetTrainer1v1Double(setup, gameData, &status, 0, 4);
        break;
    case WORLD_TOURNAMENT_STYLE_TRIPLE:
        BattleSetup_SetTrainer3v3(setup, gameData, &status, 0, 4);
        break;
    case WORLD_TOURNAMENT_STYLE_ROTATION:
        BattleSetup_SetTrainerRotation(setup, gameData, &status, 0, 4);
        break;
    }
    client = CLIENT_PLAYER;
    setup->playerInfo[client] = GetGameDataPlayerInfo(gameData);
    PokemonParty_Copy(party, setup->party[client]);
    if (setup->battleType == 1) {
        setup->battleType = 2;
    }
    return setup;
}

void BattleInst_MakeParty(PokemonParty *party, const BSubwayPokemon *pkms, u16 level, int count, HeapID heapId) {
    int i;
    PartyPkm *pkm;

    PokemonParty_InitCore(party, 6);
    pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokemonParty_GetPkmRawSize(), FALSE, "fld_btl_inst_tool.c", 796);
    for (i = 0; i < count; i++) {
        genSubwayBattleInstitutePokemon(&pkms[i], pkm, level);
        PokemonParty_AddPkm(party, pkm);
    }
    GFL_HeapFree(pkm);
}

static BattleSetup *BattleSetup_SetTrainerTrialHouse(GameSystem *gsys, u16 mode, BattleFieldStatus *status, BOOL record,
                                                     HeapID heapId) {
    GameData *gameData = GSYS_GetGameData(gsys);
    BattleSetup *setup;
    NetHandle *handle;
    int netId;

    SaveBattleFieldStatus(status, gameData, GSYS_GetField(gsys));
    setup = BattleSetup_Create(heapId);
    switch (mode) {
    case BATTLE_SUBWAY_MODE_SINGLE:
    case BATTLE_SUBWAY_MODE_WIFI:
    case BATTLE_SUBWAY_MODE_SUPER_SINGLE:
        BattleSetup_SetTrainer1v1Single(setup, gameData, status, 0, heapId);
        break;
    case BATTLE_SUBWAY_MODE_DOUBLE:
    case BATTLE_SUBWAY_MODE_SUPER_DOUBLE:
        BattleSetup_SetTrainer1v1Double(setup, gameData, status, 0, heapId);
        break;
    case BATTLE_SUBWAY_MODE_MULTI:
    case BATTLE_SUBWAY_MODE_SUPER_MULTI:
        BattleSetup_SetTrainer2v2(setup, gameData, status, 0, 0, 0, heapId);
        break;
    case BATTLE_SUBWAY_MODE_COMM_MULTI:
    case BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI:
        handle = NetHandle_GetOwn();
        netId = 0;
        if (NetSystem_GetNetId()) {
            netId = 2;
        }
        BattleSetup_SetNetMultiVsAI(setup, gameData, handle, 1, netId, 0, 0, heapId);
        break;
    }
    if (record == TRUE) {
        BattleSetup_AllocRecordBuffer(setup, heapId);
    }
    return setup;
}

static void RestrictPlayerParty(PokemonParty *src, PokemonParty *dest, int count, u16 level, HeapID heapId) {
    PartyPkm *pkm;
    PartyPkm *srcPkm;
    int i;

    PokemonParty_InitCore(dest, 6);
    pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokemonParty_GetPkmRawSize(), FALSE, "fld_btl_inst_tool.c", 921);
    PokemonParty_ClearPkm(pkm);
    for (i = 0; i < count; i++) {
        srcPkm = PokemonParty_GetPkm(src, i);
        copyPartyPkm(srcPkm, pkm);
        if (level != 0 && level != PokemonParty_GetParam(srcPkm, PKM_PARAM_LEVEL, NULL)) {
            setLevel(pkm, level);
        }
        PokemonParty_AddPkm(dest, pkm);
    }
    GFL_HeapFree(pkm);
}

static void BattleInst_SetSetupTrainer(u32 mode, u32 trainerId, const BSubwayTrainer *trainer, BattleSetupTrainer *dest,
                                       u32 aiFlags, BOOL clearWords, BOOL copyWords) {
    dest->trainerId = trainerId;
    dest->trainerClass = trainer->trainerId;
    dest->aiFlags = aiFlags;
    GFL_StringBufLoadString(dest->name, trainer->name);
    if (clearWords == TRUE) {
        EasyChatData_Clear(&dest->windowWords);
        EasyChatData_Clear(&dest->loseWords);
    }
    if (copyWords == TRUE) {
        // The trainer keeps its phrases as four words each, which BattleInst_TrainerHasWords checks one by one
        if (mode == BATTLE_SUBWAY_MODE_WIFI) {
            dest->windowWords = *(const EasyChatData *)trainer->windowWords;
            dest->loseWords = *(const EasyChatData *)trainer->loseWords;
        } else if (BattleInst_TrainerHasWords(trainer)) {
            dest->windowWords = *(const EasyChatData *)trainer->windowWords;
            dest->loseWords = *(const EasyChatData *)trainer->loseWords;
        }
    }
}

static void LoadTrialHouseParty(BSubwayTrainer *trainer, PokemonParty *party, u16 level, int count, HeapID heapId) {
    int i;
    PartyPkm *pkm;

    PokemonParty_InitCore(party, 6);
    pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokemonParty_GetPkmRawSize(), FALSE, "fld_btl_inst_tool.c", 1020);
    for (i = 0; i < count; i++) {
        genSubwayBattleInstitutePokemon(&trainer->pokemon[i], pkm, level);
        PokemonParty_AddPkm(party, pkm);
    }
    GFL_HeapFree(pkm);
}

u32 BattleInst_MakeRomPokemon(BSubwayPokemon *pkm, u32 arcId, u16 file, u32 id, u32 pid, u8 iv, u8 index,
                              BOOL rentalItem, HeapID heapId) {
    BSubwayPokemonData data;
    u32 personality;
    int i;
    int count;
    int ev;
    u8 happiness;
    u32 ability;
    MessageData *messageData;

    MI_CpuFill8(pkm, 0, sizeof(BSubwayPokemon));
    BattleInst_ReadPokemonData(arcId, &data, file);
    pkm->species = data.species;
    pkm->form = data.form;
    if (rentalItem) {
        pkm->item = sRentalItems[index];
    } else {
        pkm->item = data.item;
    }
    happiness = 0xff;
    for (i = 0; i < 4; i++) {
        pkm->moves[i] = data.moves[i];
        if (data.moves[i] == MOVE_FRUSTRATION) {
            happiness = 0;
        }
    }
    pkm->id = id;
    personality = pid;
    if (personality == 0) {
        personality = PML_GenPID(id, data.species, data.form, 2, 2, PID_RARE_NEVER);
        pkm->personality = personality;
    } else {
        pkm->personality = personality;
    }
    pkm->nature = data.nature;
    pkm->ivs.stat.hp = iv;
    pkm->ivs.stat.attack = iv;
    pkm->ivs.stat.defense = iv;
    pkm->ivs.stat.speed = iv;
    pkm->ivs.stat.specialAttack = iv;
    pkm->ivs.stat.specialDefense = iv;
    count = 0;
    for (i = 0; i < 6; i++) {
        if (data.evFlags & (1 << i)) {
            count++;
        }
    }
    ev = 510 / count;
    if (ev > 255) {
        ev = 255;
    }
    for (i = 0; i < 6; i++) {
        if (data.evFlags & (1 << i)) {
            pkm->evs[i] = ev;
        }
    }
    pkm->ppUps = 0;
    pkm->region = 0;
    ability = PML_PersonalGetParamSingle(pkm->species, 0, PERSONAL_ABILITY_2);
    if (ability != 0) {
        if (pkm->personality & 1) {
            pkm->ability = ability;
        } else {
            pkm->ability = PML_PersonalGetParamSingle(pkm->species, 0, PERSONAL_ABILITY_1);
        }
    } else {
        pkm->ability = PML_PersonalGetParamSingle(pkm->species, 0, PERSONAL_ABILITY_1);
    }
    pkm->happiness = happiness;
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_SPECIES_NAMES, heapId);
    GFL_MessageDataLoadRawString(messageData, pkm->species, pkm->nickname, NELEMS(pkm->nickname));
    GFL_MessageDataFree(messageData);
    return personality;
}

static void genSubwayBattleInstitutePokemon(const BSubwayPokemon *src, PartyPkm *pkm, u16 level) {
    StringBuf *stringBuffer;
    const u16 *name;
    u16 nickname[11];
    int i;
    u8 pp;
    u16 terminator;

    PokemonParty_ClearPkm(pkm);
    PokemonParty_CreatePkm(pkm, src->species, level, PKM_ID_RANDOM, src->ivs.all & 0x3fffffff, src->personality);
    PokemonParty_SetParam(pkm, PKM_PARAM_FORM, (u8)src->form);
    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, src->item);
    for (i = 0; i < 4; i++) {
        PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1 + i, src->moves[i]);
        PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1_PP_UP + i, (u8)((src->ppUps >> (i * 2)) & 3));
        pp = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_MAX_PP + i, NULL);
        PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1_PP + i, pp);
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_ID, src->id);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP, src->evs[0]);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 1, src->evs[1]);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 2, src->evs[2]);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 3, src->evs[3]);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 4, src->evs[4]);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 5, src->evs[5]);
    PokemonParty_SetParam(pkm, PKM_PARAM_ABILITY, src->ability);
    PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, src->happiness);
    PokemonParty_SetNature(pkm, src->nature);
    stringBuffer = GFL_StringBufCreate(NELEMS(nickname), HEAPID_GAME_EVENT);
    terminator = GFL_StringBufGetTerminator();
    name = src->nickname;
    for (i = 0; i < 11; i++) {
        nickname[i] = name[i];
    }
    nickname[i - 1] = terminator;
    GFL_StringBufLoadString(stringBuffer, nickname);
    PokemonParty_SetParam(pkm, PKM_PARAM_NICKNAME, (u32)stringBuffer);
    GFL_StringBufFree(stringBuffer);
    PokemonParty_SetParam(pkm, PKM_PARAM_REGION, src->region);
    PokemonParty_SetParam(pkm, PKM_PARAM_LEVEL, PokemonParty_GetLevel(pkm));
}

static void BattleInst_ReadPokemonData(u32 arcId, BSubwayPokemonData *data, u32 file) {
    GFL_ArcSystemRead(data, arcId, file);
}

void *BattleInst_LoadTrainerData(u32 arcId, u16 file, HeapID heapId) {
    return GFL_ArcSystemReadHeapNewLZ(arcId, (u16)(file + 1), FALSE, heapId);
}

static u16 BattleInst_Random16(MATHRandContext32 *rand) {
    if (rand == NULL) {
        return GFL_RandomLC(0xffffffff) / (0xffffffff / 0x10000);
    }
    return MATH_Rand32(rand, 0xffffffff) / (0xffffffff / 0x10000);
}

static u8 BattleInst_GetTrainerIV(u32 trainerId) {
    if (trainerId < 50) {
        return 3;
    }
    if (trainerId < 70) {
        return 6;
    }
    if (trainerId < 90) {
        return 9;
    }
    if (trainerId < 110) {
        return 12;
    }
    if (trainerId < 160) {
        return 15;
    }
    if (trainerId < 180) {
        return 18;
    }
    if (trainerId < 200) {
        return 21;
    }
    return 31;
}

BOOL BattleInst_MakeRomTrainerAndTeam(BSubwayTrainer *trainer, u16 trainerId, u32 count, const u16 *species,
                                      const u16 *items, BSubwayTeamConfig *config, HeapID heapId) {
    void *trainerData = BattleInst_MakeRomTrainer(trainer, 0xd4, trainerId, 0xf, heapId);
    BOOL result = BattleInst_MakeRomTeam(trainerData, trainerId, trainer->pokemon, count, 0xd3, species, items, config,
                                         NULL, BattleInst_GetTrainerIV(trainerId), heapId);

    GFL_HeapFree(trainerData);
    return result;
}

void *BattleInst_MakeRomTrainer(BSubwayTrainer *trainer, u32 arcId, u16 trainerId, u16 messageFile, HeapID heapId) {
    MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, messageFile, heapId);
    u16 *trainerData;
    StringBuf *name;

    MI_CpuFill8(trainer, 0, sizeof(BSubwayTrainer));
    trainerData = BattleInst_LoadTrainerData(arcId, trainerId, heapId);
    trainer->fileNo = trainerId + 1;
    trainer->message.type = 0xffff;
    trainer->message.id = trainerId * 3;
    trainer->trainerId = trainerData[0];
    name = GFL_MessageDataLoadStringBufferNew(messageData, trainerId);
    // BUG: the size is in bytes, but GFL_StringBufStoreString counts characters
#ifdef BUGFIX
    GFL_StringBufStoreString(name, trainer->name, NELEMS(trainer->name));
#else
    GFL_StringBufStoreString(name, trainer->name, sizeof(trainer->name));
#endif
    GFL_StringBufFree(name);
    GFL_MessageDataFree(messageData);
    return trainerData;
}

BOOL BattleInst_MakeRomTeam(const u16 *trainerData, u16 trainerId, BSubwayPokemon *pkms, u8 count, u32 arcId,
                            const u16 *species, const u16 *items, BSubwayTeamConfig *config, MATHRandContext32 *rand,
                            u8 iv, HeapID heapId) {
    u32 files[4];
    u32 pids[4];
    BSubwayPokemonData other;
    BSubwayPokemonData data;
    u8 natures[4];
    u32 seed;
    u32 file;
    u8 index;
    int i;
    int n;
    int retries;
    BOOL failed;

    failed = FALSE;
    retries = 0;
    n = 0;
    while (n != count) {
        index = BattleInst_Random16(rand) % trainerData[1];
        file = trainerData[2 + index];
        BattleInst_ReadPokemonData(arcId, &data, file);
        for (i = 0; i < n; i++) {
            BattleInst_ReadPokemonData(arcId, &other, files[i]);
            if (other.species == data.species) {
                break;
            }
        }
        if (i != n) {
            continue;
        }
        if (species != NULL) {
            for (i = 0; i < count; i++) {
                if (data.species == species[i]) {
                    break;
                }
            }
            if (i != count) {
                continue;
            }
        }
        if (retries < 50) {
            for (i = 0; i < n; i++) {
                BattleInst_ReadPokemonData(arcId, &other, files[i]);
                if (other.item != 0 && other.item == data.item) {
                    break;
                }
            }
            if (i != n) {
                retries++;
                continue;
            }
            if (items != NULL) {
                for (i = 0; i < count; i++) {
                    if (data.item == items[i] && items[i] != 0) {
                        break;
                    }
                }
                if (i != count) {
                    retries++;
                    continue;
                }
            }
        }
        files[n] = file;
        natures[n] = data.nature;
        n++;
    }
    seed = BattleInst_Random16(rand) | (BattleInst_Random16(rand) << 16);
    if (retries >= 50) {
        failed = TRUE;
    }
    for (i = 0; i < n; i++) {
        pids[i] = BattleInst_MakeRomPokemon(&pkms[i], arcId, files[i], seed, 0, iv, i, failed, heapId);
    }
    if (config == NULL) {
        return failed;
    }
    config->id = seed;
    for (i = 0; i < 2; i++) {
        config->files[i] = files[i];
        config->pids[i] = pids[i];
        config->natures[i] = natures[i];
    }
    return failed;
}

static BOOL BattleInst_TrainerHasWords(const BSubwayTrainer *trainer) {
    int i;

    for (i = 0; i < 4; i++) {
        if (trainer->windowWords[i] != 0) {
            return TRUE;
        }
        if (trainer->loseWords[i] != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

u16 BattleInst_GetRomTrainerObjCode(u32 arcId, u16 file, HeapID heapId) {
    u16 *trainerData = BattleInst_LoadTrainerData(arcId, file, heapId);
    u16 value = BattleInst_GetTrainerClassObjCode(trainerData[0]);

    GFL_HeapFree(trainerData);
    return value;
}

u16 BattleInst_GetRomTrainerClass(u32 arcId, u16 file, HeapID heapId) {
    u16 *trainerData = BattleInst_LoadTrainerData(arcId, file, heapId);
    u16 trainerClass = trainerData[0];

    GFL_HeapFree(trainerData);
    return trainerClass;
}

u16 BattleInst_GetTrainerClassObjCode(u32 trainerClass) {
    u32 i;

    for (i = 0; i < NELEMS(sTrainerClassObjCodes); i++) {
        if (trainerClass == sTrainerClassObjCodes[i].trainerClass) {
            return sTrainerClassObjCodes[i].objCode;
        }
    }
    return OBJ_CODE_10;
}
