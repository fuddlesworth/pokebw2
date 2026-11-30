// The ROM names this file btl_setup.c.
#include "types.h"
#include "battle/battle_result.h"
#include "constants/battle_bgs.h"
#include "constants/flags.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "field/event/event_one_time_gifts.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "pml/pml_trainer_tool.h"
#include "system/battle/battle_setup.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/game/game_config.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_field_event.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_trainer_data.h"
#include "system/ui/ui_key_info.h"
#include "system/zone/zone_data.h"

// The setup of a battle: its kind, parties, trainers and surroundings. The file name is the ROM's string; the function
// names are swan's where they have one.

static void BattleFieldEnv_Init(BattleFieldEnv *env);
static void TrainerBattleSetup_Free(BattleSetupTrainer *trainer);
static void BattleSetup_LoadTrainer(BattleSetup *setup, GameData *gameData, u32 client, PokemonParty **party,
                                    int trainerId, HeapID heapId);
static void BattleSetup_LoadPlayerParty(BattleSetup *setup, GameData *gameData, HeapID heapId);
static void BattleSetup_LoadGameData(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status);
static void BattleSetup_LoadTrainerBase(BattleSetup *setup, GameData *gameData, u32 style, BattleFieldStatus *status,
                                        HeapID heapId);
static void BattleSetup_SetNetImpl(BattleSetup *setup, GameData *gameData, u32 style, u8 multiMode, NetHandle *handle,
                                   u8 commMode, u8 clientId, HeapID heapId);

// The clients whose parties the difficulty changes the levels of
static const u32 DIFFICULTY_ADJUST_PARTIES[] = { 1, 3 };

BattleSetup *BattleSetup_Create(HeapID heapId) {
    BattleSetup *setup = GFL_HeapAllocate(heapId, sizeof(BattleSetup), FALSE, "btl_setup.c", 52);

    BattleSetup_Reset(setup);
    return setup;
}

void BattleSetup_Free(BattleSetup *setup) {
    BattleSetup_FreeContents(setup);
    GFL_HeapFree(setup);
}

void BattleSetup_Reset(BattleSetup *setup) {
    MI_CpuFill8(setup, 0, sizeof(BattleSetup));
    BattleFieldEnv_Init(&setup->fieldSituation.env);
}

void BattleSetup_FreeContents(BattleSetup *setup) {
    int i;

    for (i = 0; i < 4; i++) {
        if (setup->party[i] != NULL) {
            GFL_HeapFree(setup->party[i]);
        }
        if (setup->trainers[i] != NULL) {
            TrainerBattleSetup_Free(setup->trainers[i]);
        }
        if (i != 0 && setup->playerInfo[i] != NULL) {
            GFL_HeapFree(setup->playerInfo[i]);
        }
    }
    if (setup->recordBuffer != NULL) {
        GFL_HeapFree(setup->recordBuffer);
    }
    MI_CpuFill8(setup, 0, sizeof(BattleSetup));
}

void BattleSetup_SetParty(BattleSetup *setup, PokemonParty *party, u32 client) {
    PokemonParty_Copy(party, setup->party[client]);
}

PokemonParty *BattleSetup_GetParty(BattleSetup *setup, u32 index) {
    return setup->party[index];
}

void BattleSetup_SetFlag(BattleSetup *setup, u32 flag) {
    setup->flags |= flag;
}

u32 BattleSetup_CheckFlag(BattleSetup *setup, u32 flag) {
    return setup->flags & flag;
}

void BattleSetup_ApplyRegulation(BattleSetup *setup, Regulation *regulation, HeapID heapId) {
    int i;

    setup->commandTimeLimit = Regulation_GetParam(regulation, REGULATION_PARAM_COMMAND_TIME_LIMIT) * 60;
    setup->gameTimeLimit = Regulation_GetParam(regulation, REGULATION_PARAM_GAME_TIME_LIMIT) * 60;
    Regulation_GetShooterSettings(regulation, &setup->shooterSettings);
    switch (Regulation_GetParam(regulation, REGULATION_PARAM_IDLE_EFFECTS)) {
    case 0:
        break;
    case 1:
        setup->flags |= BATTLE_SETUP_FLAG_SHORT_IDLE_WAIT;
        break;
    case 2:
        setup->flags |= BATTLE_SETUP_FLAG_MESSAGE_IDLE_EFFECTS;
        break;
    case 3:
        setup->flags |= BATTLE_SETUP_FLAG_MESSAGE_IDLE_EFFECTS;
        setup->flags |= BATTLE_SETUP_FLAG_SHORT_IDLE_WAIT;
        break;
    }
    for (i = 0; i < 4; i++) {
        if (setup->party[i] != NULL) {
            PokemonRegulation_ApplyNicknamesToParty(regulation, setup->party[i], heapId);
            PokemonRegulation_ApplyLevelToParty(regulation, setup->party[i]);
        }
    }
}

void ResetBattleFieldStatus(BattleFieldStatus *status) {
    status->bgId = BATTLE_BG_INDOOR;
    status->terrain = 0;
    status->weather = 0;
    status->zoneId = 0;
    status->hour = 0;
    status->minute = 0;
    status->season = 0;
}

static void BattleFieldEnv_Init(BattleFieldEnv *env) {
    env->bgType = 0;
    env->terrain = 0;
    env->season = 0;
    env->weather = 0;
    env->zoneId = 0;
    env->hour = 10;
    env->minute = 0;
}

BattleSetupTrainer *TrainerBattleSetup_Create(HeapID heapId) {
    BattleSetupTrainer *trainer = GFL_HeapAllocate(heapId, sizeof(BattleSetupTrainer), TRUE, "btl_setup.c", 242);

    trainer->name = GFL_StringBufCreate(16, heapId);
    trainer->trainerId = 0;
    EasyChatData_Clear(&trainer->windowWords);
    EasyChatData_Clear(&trainer->loseWords);
    return trainer;
}

static void TrainerBattleSetup_Free(BattleSetupTrainer *trainer) {
    GFL_StringBufFree(trainer->name);
    GFL_HeapFree(trainer);
}

// Loads a trainer and its party for a client, and picks the music of a win by the trainer's class
static void BattleSetup_LoadTrainer(BattleSetup *setup, GameData *gameData, u32 client, PokemonParty **party,
                                    int trainerId, HeapID heapId) {
    if (*party == NULL) {
        *party = PokemonParty_Create(heapId);
    }
    if (setup->trainers[client] == NULL) {
        setup->trainers[client] = TrainerBattleSetup_Create(heapId);
    }
    if (trainerId != 0) {
        TrainerUtil_LoadTrainer(gameData, trainerId, setup->trainers[client], heapId);
        TrainerUtil_LoadParty(trainerId, *party, heapId);
        TransformVsPokemonPartyBySeason(gameData, *party, GameData_GetSeason(gameData));
        switch (GetTrainerClassBGMGroupId(setup->trainers[client]->trainerClass)) {
        case 0:
        case 1:
            setup->fieldSituation.windowBgm = SEQ_BGM_WIN3;
            break;
        case 5:
        case 9:
            setup->fieldSituation.windowBgm = SEQ_BGM_WIN4;
            break;
        case 8:
        case 14:
            setup->fieldSituation.windowBgm = SEQ_BGM_WIN5;
            break;
        case 7:
        case 10:
            setup->fieldSituation.windowBgm = SEQ_BGM_WIN6;
            break;
        default:
            setup->fieldSituation.windowBgm = SEQ_BGM_WIN2;
            break;
        }
    }
}

static void BattleSetup_LoadPlayerParty(BattleSetup *setup, GameData *gameData, HeapID heapId) {
    GameData_GetPlayerState(gameData);
    setup->party[0] = PokemonParty_Create(heapId);
    PokemonParty_Copy(GameData_GetParty(gameData), setup->party[0]);
}

// What every battle takes from the game data, with the music of a wild battle
static void BattleSetup_LoadGameData(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status) {
    u32 i;
    SaveControl *save;
    TrainerCardSave *card;

    setup->fieldSituation.netHandle = NULL;
    setup->netClientMask = 0xffff;
    setup->fieldSituation.commMode = 0;
    setup->fieldSituation.playerClientId = 0;
    setup->fieldSituation.multiMode = BATTLE_MULTI_MODE_NONE;
    setup->recordBuffer = NULL;
    setup->fieldSituation.recordPlay = 0;
    setup->commandCheckError = FALSE;
    setup->gameData = gameData;
    setup->recordReadComplete = FALSE;
    for (i = 0; i < 4; i++) {
        setup->party[i] = NULL;
        setup->playerInfo[i] = NULL;
    }
    for (i = 0; i < 6; i++) {
        setup->appeared[i] = 0;
    }
    setup->shooterSettings.launcher = 1;
    for (i = 0; i < 7; i++) {
        setup->shooterSettings.disabledItems[i] = 0;
    }
    setup->playerInfo[0] = GetGameDataPlayerInfo(gameData);
    setup->bag = GameData_GetBag(gameData);
    setup->bagCursor = GameData_GetBagCursor(gameData);
    setup->pokedex = GameData_GetPokedex(gameData);
    setup->commSupport = GameData_GetCommPlayerSupport(gameData);
    setup->records = GameData_GetRecords(gameData);
    save = GameData_GetSaveControl(gameData);
    card = getTrainerCardData_wrapper(save);
    setup->config = &getTrainerDataBlkAddress(save)->config;
    setup->badgeCount = getBadgeCount(card);
    MI_CpuCopy8(status, &setup->fieldSituation.env, sizeof(BattleFieldEnv));
    setup->fieldSituation.bgm = SEQ_BGM_VS_NORAPOKE;
    setup->fieldSituation.windowBgm = SEQ_BGM_WIN1;
    setup->result = BATTLE_RESULT_VICTORY;
    if (EventWork_FlagGet(GameData_GetEventWork(gameData), EVENT_FLAG_RECEIVED_EEVEE_CASTELIA_CITY_30)) {
        BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_MET_AMANITA);
    }
}

void BattleSetup_SetWildNormal(BattleSetup *setup, GameData *gameData, PokemonParty *party, BattleFieldStatus *status,
                               BOOL doubleBattle, HeapID heapId) {
    BattleSetup_Reset(setup);
    BattleSetup_LoadGameData(setup, gameData, status);
    BattleSetup_LoadPlayerParty(setup, gameData, heapId);
    setup->party[1] = PokemonParty_Create(heapId);
    if (party != NULL) {
        PokemonParty_Copy(party, setup->party[1]);
    }
    setup->battleStyle = doubleBattle;
    setup->battleType = 0;
    // The party and the boxes are full
    if (PokemonParty_GetPkmCount(setup->party[0]) == PokemonParty_GetCapacity(setup->party[0])) {
        BoxSaveAccessor *boxes = GameData_GetBoxSaveAccessor(gameData);
        int box = 0;
        int slot = 0;

        if (!BoxSaveAccessor_GetNextFreeBoxSlot(boxes, &box, &slot)) {
            BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_BOXES_FULL);
        }
    }
}

void BattleSetup_SetWildMulti(BattleSetup *setup, GameData *gameData, PokemonParty *party, u32 trainerId,
                              BattleFieldStatus *status, HeapID heapId) {
    BattleSetup_Reset(setup);
    BattleSetup_LoadGameData(setup, gameData, status);
    BattleSetup_LoadPlayerParty(setup, gameData, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 2, &setup->party[2], trainerId, heapId);
    setup->party[1] = PokemonParty_Create(heapId);
    if (party != NULL) {
        PokemonParty_Copy(party, setup->party[1]);
    }
    setup->battleStyle = 1;
    setup->fieldSituation.multiMode = BATTLE_MULTI_MODE_WILD_MULTI;
    setup->battleType = 0;
    if (PokemonParty_GetPkmCount(setup->party[0]) == PokemonParty_GetCapacity(setup->party[0])) {
        BoxSaveAccessor *boxes = GameData_GetBoxSaveAccessor(gameData);
        int box = 0;
        int slot = 0;

        if (!BoxSaveAccessor_GetNextFreeBoxSlot(boxes, &box, &slot)) {
            BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_BOXES_FULL);
        }
    }
}

// What every battle against trainers starts from
static void BattleSetup_LoadTrainerBase(BattleSetup *setup, GameData *gameData, u32 style, BattleFieldStatus *status,
                                        HeapID heapId) {
    BattleSetup_Reset(setup);
    BattleSetup_LoadGameData(setup, gameData, status);
    BattleSetup_LoadPlayerParty(setup, gameData, heapId);
    setup->battleType = 1;
    setup->battleStyle = style;
    setup->fieldSituation.windowBgm = SEQ_BGM_WIN2;
}

// What every link battle starts from, with a party and a player's info for each other client
static void BattleSetup_SetNetImpl(BattleSetup *setup, GameData *gameData, u32 style, u8 multiMode, NetHandle *handle,
                                   u8 commMode, u8 clientId, HeapID heapId) {
    BattleFieldStatus status;
    u32 i;

    BattleSetup_Reset(setup);
    ResetBattleFieldStatus(&status);
    status.bgId = BATTLE_BG_INDOOR;
    status.terrain = 1;
    BattleSetup_LoadGameData(setup, gameData, &status);
    BattleSetup_LoadPlayerParty(setup, gameData, heapId);
    setup->battleType = 3;
    setup->battleStyle = style;
    setup->fieldSituation.netHandle = handle;
    setup->fieldSituation.commMode = commMode;
    setup->fieldSituation.multiMode = multiMode;
    setup->fieldSituation.playerClientId = clientId;
    setup->netClientMask = 0xff;
    setup->fieldSituation.windowBgm = SEQ_BGM_WIN2;
    for (i = 0; i < 4; i++) {
        if (i != 0) {
            if (setup->playerInfo[i] == NULL) {
                setup->playerInfo[i] = PlayerInfo_Create(heapId);
            }
            if (setup->party[i] == NULL) {
                setup->party[i] = PokemonParty_Create(heapId);
            }
        }
    }
}

void BattleSetup_SetCaptureDemo(BattleSetup *setup, GameData *gameData, PokemonParty *party, PokemonParty *enemyParty,
                                BattleFieldStatus *status, HeapID heapId) {
    BattleSetup_Reset(setup);
    BattleSetup_LoadGameData(setup, gameData, status);
    BattleSetup_LoadPlayerParty(setup, gameData, heapId);
    if (party != NULL) {
        PokemonParty_Copy(party, setup->party[0]);
    }
    setup->party[1] = PokemonParty_Create(heapId);
    if (enemyParty != NULL) {
        PokemonParty_Copy(enemyParty, setup->party[1]);
    }
    setup->battleType = 4;
    setup->battleStyle = 0;
}

void BattleSetup_SetTrainer1v1Single(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 trainerId,
                                     HeapID heapId) {
    BattleSetup_LoadTrainerBase(setup, gameData, 0, status, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 1, &setup->party[1], trainerId, heapId);
}

void BattleSetup_SetTrainer1v1Double(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 trainerId,
                                     HeapID heapId) {
    BattleSetup_LoadTrainerBase(setup, gameData, 1, status, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 1, &setup->party[1], trainerId, heapId);
}

void BattleSetup_SetTrainer3v3(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 trainerId,
                               HeapID heapId) {
    BattleSetup_LoadTrainerBase(setup, gameData, 2, status, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 1, &setup->party[1], trainerId, heapId);
}

void BattleSetup_SetTrainerRotation(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 trainerId,
                                    HeapID heapId) {
    BattleSetup_LoadTrainerBase(setup, gameData, 3, status, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 1, &setup->party[1], trainerId, heapId);
}

void BattleSetup_SetTrainer1v2(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 trainerId,
                               u32 trainerId2, HeapID heapId) {
    BattleSetup_LoadTrainerBase(setup, gameData, 1, status, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 1, &setup->party[1], trainerId, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 3, &setup->party[3], trainerId2, heapId);
    setup->fieldSituation.multiMode = BATTLE_MULTI_MODE_TRAINER_1V2;
}

// The partner's trainer and the two opponents'
void BattleSetup_SetTrainer2v2(BattleSetup *setup, GameData *gameData, BattleFieldStatus *status, u32 partnerId,
                               u32 trainerId, u32 trainerId2, HeapID heapId) {
    BattleSetup_LoadTrainerBase(setup, gameData, 1, status, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 2, &setup->party[2], partnerId, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 1, &setup->party[1], trainerId, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 3, &setup->party[3], trainerId2, heapId);
    setup->fieldSituation.multiMode = BATTLE_MULTI_MODE_TRAINER_2V2;
}

void BattleSetup_SetNet1v1Single(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode,
                                 HeapID heapId) {
    BattleSetup_SetNetImpl(setup, gameData, 0, BATTLE_MULTI_MODE_NONE, handle, commMode, GFL_NetGetHandleNetId(handle),
                           heapId);
}

void BattleSetup_SetNet1v1Double(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode,
                                 HeapID heapId) {
    BattleSetup_SetNetImpl(setup, gameData, 1, BATTLE_MULTI_MODE_NONE, handle, commMode, GFL_NetGetHandleNetId(handle),
                           heapId);
}

void BattleSetup_SetNetMultiVsNet(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode, u8 clientId,
                                  HeapID heapId) {
    BattleSetup_SetNetImpl(setup, gameData, 1, BATTLE_MULTI_MODE_NET_VS_NET, handle, commMode, clientId, heapId);
}

void BattleSetup_SetNetMultiVsAI(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode, u8 clientId,
                                 u32 trainerId, u32 trainerId2, HeapID heapId) {
    BattleSetup_SetNetImpl(setup, gameData, 1, BATTLE_MULTI_MODE_NET_VS_AI, handle, commMode, clientId, heapId);
    setup->battleType = 1;
    BattleSetup_LoadTrainer(setup, gameData, 1, &setup->party[1], trainerId, heapId);
    BattleSetup_LoadTrainer(setup, gameData, 3, &setup->party[3], trainerId2, heapId);
}

void BattleSetup_SetNetTriple(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode, HeapID heapId) {
    BattleSetup_SetNetImpl(setup, gameData, 2, BATTLE_MULTI_MODE_NONE, handle, commMode, GFL_NetGetHandleNetId(handle),
                           heapId);
}

void BattleSetup_SetNetRotation(BattleSetup *setup, GameData *gameData, NetHandle *handle, u8 commMode, HeapID heapId) {
    BattleSetup_SetNetImpl(setup, gameData, 3, BATTLE_MULTI_MODE_NONE, handle, commMode, GFL_NetGetHandleNetId(handle),
                           heapId);
}

// A setup with a party, a player's info and a trainer for every client, and its own copy of the options
void BattleSetup_InitForRecord(BattleSetup *setup, GameData *gameData, HeapID heapId) {
    u32 i;
    TrainerDataSave *trainerData;

    MI_CpuFill8(setup, 0, sizeof(BattleSetup));
    for (i = 0; i < 4; i++) {
        setup->party[i] = PokemonParty_Create(heapId);
        setup->playerInfo[i] = PlayerInfo_Create(heapId);
        setup->trainers[i] = TrainerBattleSetup_Create(heapId);
    }
    setup->gameData = gameData;
    trainerData = getTrainerDataBlkAddress(GameData_GetSaveControl(gameData));
    setup->config = Config_Create(heapId);
    initConfig(&trainerData->config, setup->config);
    setup->pokedex = GameData_GetPokedex(gameData);
    setup->fieldSituation.recordPlay = 1;
    BattleSetup_AllocRecordBuffer(setup, heapId);
}

void BattleSetup_FreeForRecord(BattleSetup *setup) {
    if (setup->config != NULL) {
        GFL_HeapFree(setup->config);
        setup->config = NULL;
    }
    BattleSetup_FreeContents(setup);
}

void adjustPkmLvForChallengeKeys(BattleSetup *setup, GameData *gameData, u16 zoneId) {
    u32 difficulty = GetGameDifficulty(getKeyInfoSaveBlk(GameData_GetSaveControl(gameData)));
    s16 adjust = GetZoneEasyChallengeModeLevelAdjust(zoneId);
    u32 i;
    int j;

    setup->levelDiff = 0;
    if (difficulty == GAME_DIFFICULTY_EASY) {
        adjust *= -1;
    }
    if (difficulty != GAME_DIFFICULTY_NORMAL) {
        setup->levelDiff = adjust;
        for (i = 0; i < NELEMS(DIFFICULTY_ADJUST_PARTIES); i++) {
            PokemonParty *party = setup->party[DIFFICULTY_ADJUST_PARTIES[i]];

            if (party != NULL) {
                for (j = 0; j < PokemonParty_GetPkmCount(party); j++) {
                    PartyPkm *pkm = PokemonParty_GetPkm(party, j);
                    s16 level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);

                    level += adjust;

                    if (level <= 0) {
                        level = 1;
                    }
                    PokemonParty_SetParam(pkm, PKM_PARAM_LEVEL, level);
                }
            }
        }
    }
}

// Makes a trainer battle a Battle Subway one, with its music
void BattleSetup_PostProcessTrialHouse(BattleSetup *setup) {
    if (setup->battleType == 1) {
        setup->battleType = 2;
        if (GetTrainerClassBGMGroupId(setup->trainers[1]->trainerClass) != 14) {
            setup->fieldSituation.bgm = SEQ_BGM_VS_SUBWAY_TRAINER;
            setup->fieldSituation.windowBgm = SEQ_BGM_WIN2;
        } else {
            setup->fieldSituation.bgm = SEQ_BGM_VS_CHAMP;
            setup->fieldSituation.windowBgm = SEQ_BGM_WIN5;
        }
    }
}

void BattleSetup_AllocRecordBuffer(BattleSetup *setup, HeapID heapId) {
    if (setup->recordBuffer == NULL) {
        setup->recordBuffer = GFL_HeapAllocate(heapId, 0xc00, FALSE, "btl_setup.c", 1035);
    }
}
