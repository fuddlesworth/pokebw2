// The ROM names this file btl_main.c.
// Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "battle/battle_field.h"
#include "battle/battle_main.h"
#include "battle/battle_overlay.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_pokestar_cutin.h"
#include "battle/battle_result.h"
#include "battle/client/client.h"
#include "battle/client/client_adapter.h"
#include "battle/client/client_net.h"
#include "battle/select/select_position_pokemon.h"
#include "battle/server/server.h"
#include "battle/server/server_calculation.h"
#include "battle/server/server_command.h"
#include "battle/server/server_flow.h"
#include "battle/view/view_core.h"
#include "communication/irc/irc_infrared_check.h"
#include "constants/abilities.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/hw.h"
#include "pml/pml_chatot_voice.h"
#include "pml/pml_pokemon_friendship.h"
#include "pml/pml_pokemon_party.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_config.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/net/net_comm_player_support.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_ringtone_system.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "text/system/name_input.h"

// The name shown for a link opponent whose name is hidden: the other version's
#ifdef BLACK2
#define TEXT_HIDDEN_TRAINER_NAME NameInput_Text_Kuro
#else
#define TEXT_HIDDEN_TRAINER_NAME NameInput_Text_Shiro
#endif

// The first mon ID of each client
static const u8 sClientFirstMonIds[4] = { 0, 12, 6, 18 };

// The steps of BattleMain_ProcInit: make the battle's heaps and module, wait for the link, then run the setup
enum {
    BATTLE_MAIN_INIT_SEQUENCE_INIT,
    BATTLE_MAIN_INIT_SEQUENCE_WAIT_NET,
    BATTLE_MAIN_INIT_SEQUENCE_SETUP,
};

// The steps of BattleMain_ProcExit: start the fade, fade the brightness, wait for the music, free the battle, run its
// cleanup and release the module
enum {
    BATTLE_MAIN_EXIT_SEQUENCE_START_FADE,
    BATTLE_MAIN_EXIT_SEQUENCE_FADE_BRIGHTNESS,
    BATTLE_MAIN_EXIT_SEQUENCE_WAIT_BGM,
    BATTLE_MAIN_EXIT_SEQUENCE_FREE,
    BATTLE_MAIN_EXIT_SEQUENCE_RUN_CLEANUP,
    BATTLE_MAIN_EXIT_SEQUENCE_RELEASE,
};

// The steps of BattleMain_CommExchangeSyncData: send this machine's version, wait for the server, then send and receive
// the battle's sync data
enum {
    BATTLE_COMM_SYNC_SEQUENCE_SEND_VERSION,
    BATTLE_COMM_SYNC_SEQUENCE_WAIT_SERVER,
    BATTLE_COMM_SYNC_SEQUENCE_SEND_DATA,
    BATTLE_COMM_SYNC_SEQUENCE_RECV_DATA,
};

// The steps of BattleMain_CommExchangeParties: exchange the players' parties, then the NPC partners', and make them the
// parties the battle uses
// 8 and 9 are never reached
enum {
    BATTLE_COMM_PARTY_SEQUENCE_START_TIMING,
    BATTLE_COMM_PARTY_SEQUENCE_WAIT_TIMING,
    BATTLE_COMM_PARTY_SEQUENCE_SEND,
    BATTLE_COMM_PARTY_SEQUENCE_RECV,
    BATTLE_COMM_PARTY_SEQUENCE_NPC_START,
    BATTLE_COMM_PARTY_SEQUENCE_NPC_WAIT_TIMING,
    BATTLE_COMM_PARTY_SEQUENCE_NPC_SEND,
    BATTLE_COMM_PARTY_SEQUENCE_NPC_RECV,
    BATTLE_COMM_PARTY_SEQUENCE_INIT_CLIENT_CONS = 10,
    BATTLE_COMM_PARTY_SEQUENCE_INIT_SERVER_CONS,
    BATTLE_COMM_PARTY_SEQUENCE_END,
};

// The steps of BattleMain_CommExchangeTrainers: exchange the players' info, then the NPC partners' trainers, and end
// 9 is never reached
enum {
    BATTLE_COMM_TRAINER_SEQUENCE_START_TIMING,
    BATTLE_COMM_TRAINER_SEQUENCE_WAIT_TIMING,
    BATTLE_COMM_TRAINER_SEQUENCE_SEND_PLAYER_INFO,
    BATTLE_COMM_TRAINER_SEQUENCE_RECV_PLAYER_INFO,
    BATTLE_COMM_TRAINER_SEQUENCE_NPC_START,
    BATTLE_COMM_TRAINER_SEQUENCE_NPC_START_TIMING,
    BATTLE_COMM_TRAINER_SEQUENCE_NPC_WAIT_TIMING,
    BATTLE_COMM_TRAINER_SEQUENCE_NPC_SEND,
    BATTLE_COMM_TRAINER_SEQUENCE_NPC_RECV,
    BATTLE_COMM_TRAINER_SEQUENCE_END = 10,
};

// The steps of BattleMain_CommExchangeChatter: time the exchange, send this machine's Chatter, then take the others'
// and end it
enum {
    BATTLE_COMM_CHATTER_SEQUENCE_BEGIN,
    BATTLE_COMM_CHATTER_SEQUENCE_WAIT_TIMING,
    BATTLE_COMM_CHATTER_SEQUENCE_SEND,
    BATTLE_COMM_CHATTER_SEQUENCE_RECV_END,
};

// The step of BattleMain_CommCreateViewCore, which creates the battle's view and starts its main loop
enum {
    BATTLE_COMM_VIEW_SEQUENCE_CREATE,
};

// The battle system's proc
const GameProcFunctions BATTLE_PROC_FUNCTIONS = { BattleMain_ProcInit, BattleMain_ProcMain, BattleMain_ProcExit };

// Starts a step of the module
static inline void BattleMainSequence_Set(BattleMainSequence *seq, BattleMainSequenceFunction func,
                                          BattleMainModule *mainModule) {
    seq->func = func;
    seq->nextFunction = NULL;
    seq->mainModule = mainModule;
    seq->state = 0;
}

// Runs the module's current step, then its next one, until both are done
static inline BOOL BattleMainSequence_Run(BattleMainSequence *seq) {
    if (seq->func != NULL) {
        if (seq->func(&seq->state, seq->mainModule)) {
            seq->func = NULL;
            seq->state = 0;
        }
        return FALSE;
    }
    if (seq->nextFunction != NULL) {
        if (seq->nextFunction(&seq->state, seq->mainModule)) {
            seq->nextFunction = NULL;
        } else {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL BattleMain_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleMainModule *mainModule;
    BattleSetup *setup = param;
    BOOL notInitialized;
    BOOL isSet;
    BOOL flag;

    switch (*state) {
    case BATTLE_MAIN_INIT_SEQUENCE_INIT:
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_BATTLE, 0x20000);
        GFL_HeapCreateChild(HEAPID_USER, 0x14, 0x8000);
        GFL_HeapCreateChild(HEAPID_USER, 0x13, 0xac500);
        mainModule = GFL_ProcInitSubsystem(proc, sizeof(BattleMainModule), HEAPID_BATTLE);
        MIi_CpuClear32(0, mainModule, sizeof(BattleMainModule));
        BattleViewCore_InitSystem(0x13);
        BattleOverlay_LoadDev();
        if (!GFL_SoundIsVolumeControlCallbackSet()) {
            GFL_SoundSetVolumeControlCallbacks();
            mainModule->volumeCallbacksSet = 1;
        }
        mainModule->heapId = HEAPID_BATTLE;
        mainModule->setup = setup;
        setup->capturedSlot = BATTLE_SLOT_NONE;
        mainModule->playerInfo = mainModule->setup->playerInfo[0];
        mainModule->gameTimeLimit = mainModule->setup->gameTimeLimit;
        mainModule->commandTimeLimit = mainModule->setup->commandTimeLimit;
        mainModule->prizeMoneyFixed = 0;
        mainModule->lossMoneyCalculated = 0;
        mainModule->commError = 0;
        mainModule->setupFailed = 0;
        mainModule->skipExitBgmFadeOut = 0;
        mainModule->moneyDoubled = 0;
        mainModule->npcCount = 0;
        mainModule->mainFunction = NULL;
        notInitialized = FALSE;
        mainModule->viewCore = NULL;
        mainModule->result = BATTLE_RESULT_NOT_SET;
        mainModule->textSpeed = Config_GetTextSpeed(mainModule->setup->config);
        if (!Config_GetBattleScene(setup->config)) {
            notInitialized = TRUE;
        }
        mainModule->battleSceneOff = (u8)notInitialized;
        mainModule->field = BattleField_Create(mainModule->heapId);
        PokemonCon_Init(&mainModule->pokemonCons[0], mainModule, FALSE);
        PokemonCon_Init(&mainModule->pokemonCons[1], mainModule, TRUE);
        BattleSetup_ClearResults(mainModule->setup);
        mainModule->wildIllusionPkm = NULL;
        mainModule->partyPacket = NULL;
        if (mainModule->setup->fieldSituation.recordPlay == 0) {
            buildSeed(&mainModule->rand);
        } else {
            mainModule->rand = setup->rand;
        }
        BattleCalculation_Init(&mainModule->rand, mainModule->heapId);
        BattleServerCommand_Init();
        mainModule->prizeMoney = BattleCalculation_GetPrizeMoney(setup);
        mainModule->money = 0;
        mainModule->lossMoney = 0;
        if (mainModule->setup->fieldSituation.recordPlay == 0) {
            u32 i;

            for (i = 0; i < 4; i++) {
                mainModule->setup->chatterEffects[i] = 0;
            }
        }
        BattleClientIDList_Init(&mainModule->clientIdList);
        flag = Config_GetBattleStyle(setup->config);
        isSet = FALSE;
        if (flag) {
            isSet = TRUE;
        }
        mainModule->isSetStyle = isSet;
        BattleNet_Init(setup->fieldSituation.netHandle, setup->netClientMask, 0x14);
        BattleCalculation_SetHeapID(HEAPID_BATTLE);
        if (setup->studioMode) {
            BattleMain_LoadStudioData(mainModule, setup->studioMovie);
        }
        (*state)++;
        break;
    case BATTLE_MAIN_INIT_SEQUENCE_WAIT_NET:
        mainModule = work;
        if (mainModule->setup->fieldSituation.netHandle != NULL && BattleNet_CheckError()) {
            mainModule->commError = 1;
            mainModule->setupFailed = 1;
            return TRUE;
        }
        if (BattleNet_IsInitSynced()) {
            BattleAdapter_InitSystem(mainModule->setup->fieldSituation.commMode);
            BattleMain_SetSetupSequence(&mainModule->seq, mainModule, mainModule->setup);
            mainModule->subSequence = 0;
            BattleMain_InitTrainers(mainModule);
            BattleMain_CreateSrcParties(mainModule);
            (*state)++;
        }
        break;
    case BATTLE_MAIN_INIT_SEQUENCE_SETUP:
        mainModule = work;
        if (BattleMainSequence_Run(&mainModule->seq)) {
            if (mainModule->commError) {
                mainModule->setupFailed = 1;
                return TRUE;
            }
            if (mainModule->setup->battleType != BTL_TYPE_CAPTURE_DEMO) {
                IncRecord(mainModule, 4);
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

BOOL BattleMain_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    BattleMainModule *mainModule = work;
    u32 result;

    if (mainModule->mainFunction == NULL) {
        return TRUE;
    }
    if (mainModule->mainFunction(mainModule)) {
        if (!IsRecordPlayMode(mainModule)) {
            result = BattleMain_DetermineResult(mainModule);
            BattleMain_StoreRecordData(mainModule);
            BattleMain_StoreResultStats(mainModule);
            BattleMain_StorePartiesToSetup(mainModule);
            switch (result) {
            case BATTLE_RESULT_VICTORY:
                mainModule->setup->moneyChange = mainModule->prizeMoney + GetBonusMoney(mainModule);
                break;
            case BATTLE_RESULT_DEFEAT:
            case BATTLE_RESULT_DRAW:
                mainModule->setup->moneyChange = -mainModule->lossMoney;
                break;
            }
        } else {
            mainModule->setup->recordReadComplete = (u8)BattleMain_IsRecordReadComplete(mainModule);
        }
        return TRUE;
    }
    return FALSE;
}

BOOL BattleMain_IsRecordReadComplete(BattleMainModule *mainModule) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (DoesClientExist(mainModule, i) && !BattleRecordReader_IsReadComplete(&mainModule->recordReader, i)) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL BattleMain_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleMainModule *mainModule = work;
    s32 brightness;

    switch (*state) {
    case BATTLE_MAIN_EXIT_SEQUENCE_START_FADE:
        if (!mainModule->skipExitBgmFadeOut) {
            GFL_SoundBGMFadeOut(30);
        }
        mainModule->subSequence = 0;
        if (GetStudioMode(mainModule)) {
            BattleMain_FreeStudioData(mainModule);
        }
        if (GX_GetMasterBrightness()) {
            mainModule->subSequence = -16;
            GX_SetMasterBrightness(-16);
            GXS_SetMasterBrightness(-16);
            *state += 2;
            break;
        }
        (*state)++;
        break;
    case BATTLE_MAIN_EXIT_SEQUENCE_FADE_BRIGHTNESS:
        if (mainModule->subSequence > -16) {
            mainModule->subSequence--;
            brightness = GX_GetMasterBrightness();
            if (brightness > mainModule->subSequence) {
                GX_SetMasterBrightness(mainModule->subSequence);
            }
            brightness = GXS_GetMasterBrightness();
            if (brightness > mainModule->subSequence) {
                GXS_SetMasterBrightness(mainModule->subSequence);
            }
            break;
        }
        (*state)++;
        break;
    case BATTLE_MAIN_EXIT_SEQUENCE_WAIT_BGM:
        if (!mainModule->skipExitBgmFadeOut) {
            if (GFL_SoundBGMIsFading()) {
                break;
            }
            GFL_SoundBGMStopImmediate();
            (*state)++;
        } else {
            (*state)++;
        }
        break;
    case BATTLE_MAIN_EXIT_SEQUENCE_FREE:
        if (mainModule->field != NULL) {
            BattleField_Delete(mainModule->field);
            mainModule->field = NULL;
        }
        if (mainModule->wildIllusionPkm != NULL) {
            GFL_HeapFree(mainModule->wildIllusionPkm);
            mainModule->wildIllusionPkm = NULL;
        }
        if (mainModule->partyPacket != NULL) {
            BattleNet_FreePartyPacket(mainModule->partyPacket);
            mainModule->partyPacket = NULL;
        }
        BattleCalculation_Exit();
        BattleMain_FreeSrcParties(mainModule);
        BattleMain_FreeTrainers(mainModule);
        BattleMain_SetCleanupSequence(&mainModule->seq, mainModule, mainModule->setup);
        (*state)++;
        break;
    case BATTLE_MAIN_EXIT_SEQUENCE_RUN_CLEANUP:
        if (BattleMainSequence_Run(&mainModule->seq)) {
            BattleAdapter_QuitSystem();
            BattleNet_Exit();
            BattleCalculation_ExitItemData();
            (*state)++;
        }
        break;
    case BATTLE_MAIN_EXIT_SEQUENCE_RELEASE:
        BattleViewCore_ExitSystem();
        GFL_SoundPlayerSetMuteStateEx(1, 0x3e);
        PokemonVoice_ResetMasterVolume();
        if (mainModule->volumeCallbacksSet) {
            RingtoneSystem_RestoreLidCallbacks();
            mainModule->volumeCallbacksSet = 0;
        }
        GFL_ProcReleaseSubsystem(proc);
        GFL_HeapDelete(0x13);
        GFL_HeapDelete(0x14);
        GFL_HeapDelete(HEAPID_BATTLE);
        BattleOverlay_UnloadDev();
        return TRUE;
    }
    return FALSE;
}

void BattleMain_SetSetupSequence(BattleMainSequence *seq, BattleMainModule *mainModule, BattleSetup *setup) {
    u32 i;

    for (i = 0; i < BATTLE_POSITION_MAX; i++) {
        mainModule->positionClientIds[i] = BATTLE_CLIENT_NONE;
    }
    if (setup->fieldSituation.commMode == 0) {
        switch (setup->battleStyle) {
        case BTL_STYLE_SINGLE:
            BattleMainSequence_Set(seq, BattleMain_SetupAloneSingle, mainModule);
            return;
        case BTL_STYLE_DOUBLE:
            if (setup->fieldSituation.multiMode == BATTLE_MULTI_MODE_NONE) {
                BattleMainSequence_Set(seq, BattleMain_SetupAloneDouble, mainModule);
                return;
            }
            BattleMainSequence_Set(seq, BattleMain_SetupAloneMulti, mainModule);
            return;
        case BTL_STYLE_TRIPLE:
            BattleMainSequence_Set(seq, BattleMain_SetupAloneTriple, mainModule);
            return;
        case BTL_STYLE_ROTATION:
            BattleMainSequence_Set(seq, BattleMain_SetupAloneRotation, mainModule);
            return;
        default:
            BattleMainSequence_Set(seq, BattleMain_SetupAloneSingle, mainModule);
            return;
        }
    }
    switch (setup->battleStyle) {
    case BTL_STYLE_SINGLE:
        BattleMainSequence_Set(seq, BattleMain_SetupCommSingle, mainModule);
        return;
    case BTL_STYLE_DOUBLE:
        BattleMainSequence_Set(seq, BattleMain_SetupCommDouble, mainModule);
        return;
    case BTL_STYLE_TRIPLE:
        BattleMainSequence_Set(seq, BattleMain_SetupCommTriple, mainModule);
        return;
    case BTL_STYLE_ROTATION:
        BattleMainSequence_Set(seq, BattleMain_SetupCommRotation, mainModule);
        return;
    default:
        BattleMainSequence_Set(seq, BattleMain_SetupAloneSingle, mainModule);
        return;
    }
}

void BattleMain_SetCleanupSequence(BattleMainSequence *seq, BattleMainModule *mainModule, BattleSetup *setup) {
    BattleMainSequence_Set(seq, BattleMain_Cleanup, mainModule);
}

u8 BattleMain_IsCommCompetitor(BattleSetup *setup) {
    switch (setup->battleType) {
    case BTL_TYPE_WILD:
        return FALSE;
    case BTL_TYPE_TRAINER:
        return FALSE;
    case BTL_TYPE_FACILITY:
        return FALSE;
    case BTL_TYPE_COMM:
        return TRUE;
    default:
        return FALSE;
    }
}

void BattleMain_SetupPlayerAndParties(BattleMainModule *mainModule, BattleSetup *setup) {
    u32 i;
    ChatotVoice *chatter;
    u8 chatterFlags[4];

    mainModule->playerClientId = setup->fieldSituation.playerClientId;
    i = 0;
    mainModule->playerPosition = GetClientBattlePosition(mainModule, mainModule->playerClientId, 0);
    BattleMain_LoadSetupParties(mainModule, setup);
    if (!IsRecordPlayMode(mainModule)) {
        chatter = getChatterBlockAddress(GameData_GetSaveControl(setup->gameData));
        mainModule->chatters[0] = allocChatotChatterBlk(mainModule->heapId);
        moveChatter(mainModule->chatters[0], chatter);
        mainModule->setup->chatterEffects[0] = GetClientChatterEffect(mainModule, i);
        return;
    }
    for (; i < 4; i++) {
        chatterFlags[ClientIDToSetupIndex(mainModule->playerClientId, i)] = mainModule->setup->chatterEffects[i];
    }
    for (i = 0; i < 4; i++) {
        mainModule->setup->chatterEffects[i] = chatterFlags[i];
    }
}

void BattleMain_LoadSetupParties(BattleMainModule *mainModule, BattleSetup *setup) {
    u8 index0;
    u8 index1;
    u8 index2;
    u8 index3;

    index0 = ClientIDToSetupIndex(mainModule->playerClientId, 0);
    index1 = ClientIDToSetupIndex(mainModule->playerClientId, 1);
    SetClientSrcParty(mainModule, 0, setup->party[index0]);
    SetClientSrcParty(mainModule, 1, setup->party[index1]);
    index2 = ClientIDToSetupIndex(mainModule->playerClientId, 2);
    index3 = ClientIDToSetupIndex(mainModule->playerClientId, 3);
    if (setup->party[index2] != NULL) {
        SetClientSrcParty(mainModule, 2, setup->party[index2]);
    }
    if (setup->party[index3] != NULL) {
        SetClientSrcParty(mainModule, 3, setup->party[index3]);
    }
}

void BattleMain_SetupClientTrainer(BattleMainModule *mainModule, u8 clientId) {
    BattleSetup *setup = mainModule->setup;
    u8 index = ClientIDToSetupIndex(mainModule->playerClientId, clientId);
    BattleTrainerData *trainer = &mainModule->trainers[clientId];

    if (setup->trainers[index]->trainerId != 0) {
        TrainerData_SetFromSetup(trainer, setup->trainers[index]);
    } else {
        TrainerData_SetFromPlayer(trainer, mainModule->heapId, setup->playerInfo[index]);
    }
}

u8 CalculationClientBattlerCount(BattleMainModule *mainModule, u8 clientId) {
    BattleSetup *setup = mainModule->setup;

    switch (setup->battleStyle) {
    case BTL_STYLE_SINGLE:
        return 1;
    case BTL_STYLE_ROTATION:
        return 1;
    case BTL_STYLE_TRIPLE:
        return 3;
    case BTL_STYLE_DOUBLE:
        if (setup->fieldSituation.multiMode == BATTLE_MULTI_MODE_NONE) {
            return 2;
        }
        if (setup->battleType == BTL_TYPE_COMM) {
            return 1;
        }
        if (setup->party[(u8)((clientId + 2) & 3)] != NULL &&
            PokemonParty_GetPkmCount(setup->party[(u8)((clientId + 2) & 3)]) > 0) {
            return 1;
        }
        return 2;
    default:
        return 1;
    }
}

void BattleMain_SetupTrainers(BattleMainModule *mainModule, BattleSetup *setup) {
    if (setup->fieldSituation.recordPlay == 0) {
        TrainerData_SetFromPlayer(&mainModule->trainers[0], mainModule->heapId, mainModule->playerInfo);
        TrainerData_SetFromSetup(&mainModule->trainers[1], setup->trainers[1]);
    } else {
        BattleMain_SetupClientTrainer(mainModule, 0);
        BattleMain_SetupClientTrainer(mainModule, 1);
    }
}

void BattleMain_SetupRecordReader(BattleMainModule *mainModule, BattleSetup *setup) {
    if (setup->fieldSituation.recordPlay != 0) {
        BattleRecordReader_Init(&mainModule->recordReader, setup->recordBuffer, setup->recordSize);
        BattleClient_SetRecordPlayData(mainModule->clients[0], &mainModule->recordReader);
        BattleClient_SetRecordPlayData(mainModule->clients[1], &mainModule->recordReader);
    }
}

void BattleMain_CreateViewCore(BattleMainModule *mainModule, BattleSetup *setup, u32 commCompetitor) {
    BattleClient *client;

    if (setup->fieldSituation.recordPlay != 0) {
        client = mainModule->clients[setup->fieldSituation.playerClientId];
    } else {
        client = mainModule->clients[0];
    }
    mainModule->viewCore = BattleViewCore_Create(mainModule, client, &mainModule->pokemonCons[0], commCompetitor, 0x13);
    BattleClient_SetViewCore(client, mainModule->viewCore);
}

BOOL BattleMain_SetupAloneSingle(u32 *state, BattleMainModule *mainModule) {
    BattleSetup *setup = mainModule->setup;
    u8 commCompetitor = BattleMain_IsCommCompetitor(setup);

    mainModule->clientCount = 2;
    mainModule->positionClientIds[0] = 0;
    mainModule->positionClientIds[1] = 1;
    BattleMain_SetupPlayerAndParties(mainModule, setup);
    PokemonCon_Init(&mainModule->pokemonCons[0], mainModule, FALSE);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, 0);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, 1);
    PokemonCon_Init(&mainModule->pokemonCons[1], mainModule, TRUE);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, 0);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, 1);
    mainModule->server = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1], commCompetitor,
                                             mainModule->heapId);
    mainModule->isServer = 1;
    BattleMain_SetupTrainers(mainModule, setup);
    mainModule->clients[0] =
        BattleClient_Create(mainModule, &mainModule->pokemonCons[0], 0, setup->fieldSituation.netHandle, 0, 1, 0,
                            commCompetitor, setup->fieldSituation.recordPlay, &mainModule->rand, mainModule->heapId);
    mainModule->clients[1] =
        BattleClient_Create(mainModule, &mainModule->pokemonCons[0], 0, setup->fieldSituation.netHandle, 1, 1, 1,
                            commCompetitor, setup->fieldSituation.recordPlay, &mainModule->rand, mainModule->heapId);
    BattleMain_SetupRecordReader(mainModule, setup);
    BattleMain_CreateViewCore(mainModule, setup, commCompetitor);
    BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[0]), 0, 1);
    BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[1]), 1, 1);
    BattleServer_Start(mainModule->server);
    mainModule->mainFunction = BattleMain_MainLoopAlone;
    return TRUE;
}

BOOL BattleMain_Cleanup(u32 *state, BattleMainModule *mainModule) {
    u32 i;

    if (mainModule->viewCore != NULL) {
        BattleViewCore_Delete(mainModule->viewCore);
        mainModule->viewCore = NULL;
    }
    for (i = 0; i < 4; i++) {
        if (mainModule->clients[i] != NULL) {
            BattleClient_Delete(mainModule->clients[i]);
        }
    }
    PokemonCon_FreeMons(&mainModule->pokemonCons[0]);
    PokemonCon_FreeMons(&mainModule->pokemonCons[1]);
    if (mainModule->server != NULL) {
        BattleServer_Delete(mainModule->server);
    }
    if (mainModule->commandCheckServer != NULL) {
        BattleServer_Delete(mainModule->commandCheckServer);
    }
    return TRUE;
}

BOOL BattleMain_SetupAloneDouble(u32 *state, BattleMainModule *mainModule) {
    BattleSetup *setup = mainModule->setup;
    u8 commCompetitor = BattleMain_IsCommCompetitor(setup);

    mainModule->playerClientId = 0;
    mainModule->clientCount = 2;
    mainModule->positionClientIds[0] = 0;
    mainModule->positionClientIds[1] = 1;
    mainModule->positionClientIds[2] = 0;
    mainModule->positionClientIds[3] = 1;
    BattleMain_SetupPlayerAndParties(mainModule, setup);
    PokemonCon_Init(&mainModule->pokemonCons[0], mainModule, FALSE);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, 0);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, 1);
    PokemonCon_Init(&mainModule->pokemonCons[1], mainModule, TRUE);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, 0);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, 1);
    BattleMain_SetupTrainers(mainModule, setup);
    mainModule->server = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1], commCompetitor,
                                             mainModule->heapId);
    mainModule->isServer = 1;
    mainModule->clients[0] =
        BattleClient_Create(mainModule, &mainModule->pokemonCons[0], 0, setup->fieldSituation.netHandle, 0, 2, 0,
                            commCompetitor, setup->fieldSituation.recordPlay, &mainModule->rand, mainModule->heapId);
    mainModule->clients[1] =
        BattleClient_Create(mainModule, &mainModule->pokemonCons[0], 0, setup->fieldSituation.netHandle, 1, 2, 1,
                            commCompetitor, setup->fieldSituation.recordPlay, &mainModule->rand, mainModule->heapId);
    BattleMain_SetupRecordReader(mainModule, setup);
    BattleMain_CreateViewCore(mainModule, setup, commCompetitor);
    BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[0]), 0, 2);
    BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[1]), 1, 2);
    BattleServer_Start(mainModule->server);
    mainModule->mainFunction = BattleMain_MainLoopAlone;
    return TRUE;
}

BOOL BattleMain_SetupAloneMulti(u32 *state, BattleMainModule *mainModule) {
    BattleSetup *setup = mainModule->setup;
    u8 commCompetitor = BattleMain_IsCommCompetitor(setup);
    s32 i;

    mainModule->playerClientId = 0;
    mainModule->clientCount = 2;
    mainModule->positionClientIds[0] = 0;
    mainModule->positionClientIds[2] = 0;
    mainModule->positionClientIds[1] = 1;
    mainModule->positionClientIds[3] = 1;
    switch (setup->fieldSituation.multiMode) {
    case BATTLE_MULTI_MODE_NET_VS_NET:
    case BATTLE_MULTI_MODE_NET_VS_AI:
    case BATTLE_MULTI_MODE_TRAINER_2V2:
        mainModule->positionClientIds[2] = 2;
        mainModule->positionClientIds[3] = 3;
        mainModule->clientCount = 4;
        break;
    case BATTLE_MULTI_MODE_TRAINER_1V2:
        mainModule->positionClientIds[3] = 3;
        mainModule->clientCount = 3;
        break;
    case BATTLE_MULTI_MODE_WILD_MULTI:
        mainModule->positionClientIds[2] = 2;
        mainModule->clientCount = 3;
        break;
    }
    BattleMain_SetupPlayerAndParties(mainModule, setup);
    PokemonCon_Init(&mainModule->pokemonCons[0], mainModule, FALSE);
    PokemonCon_Init(&mainModule->pokemonCons[1], mainModule, TRUE);
    for (i = 0; i < 4; i++) {
        if (DoesClientExist(mainModule, i)) {
            PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, i);
            PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, i);
        }
    }
    if (setup->fieldSituation.recordPlay == 0) {
        TrainerData_SetFromPlayer(&mainModule->trainers[0], mainModule->heapId, mainModule->playerInfo);
        TrainerData_SetFromSetup(&mainModule->trainers[1], setup->trainers[1]);
        if (DoesClientExist(mainModule, 2)) {
            TrainerData_SetFromSetup(&mainModule->trainers[2], setup->trainers[2]);
        }
        if (DoesClientExist(mainModule, 3)) {
            TrainerData_SetFromSetup(&mainModule->trainers[3], setup->trainers[3]);
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (DoesClientExist(mainModule, i)) {
                BattleMain_SetupClientTrainer(mainModule, i);
            }
        }
    }
    mainModule->server = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1], commCompetitor,
                                             mainModule->heapId);
    mainModule->isServer = 1;
    for (i = 0; i < 4; i++) {
        if (DoesClientExist(mainModule, i)) {
            u8 count = GetClientPositionCount(mainModule, i);
            BOOL isAI = FALSE;

            if (i != 0) {
                isAI = TRUE;
            }

            mainModule->clients[i] = BattleClient_Create(
                mainModule, &mainModule->pokemonCons[0], 0, setup->fieldSituation.netHandle, i, count, isAI,
                commCompetitor, setup->fieldSituation.recordPlay, &mainModule->rand, mainModule->heapId);
        }
    }
    if (setup->fieldSituation.recordPlay != 0) {
        BattleRecordReader_Init(&mainModule->recordReader, setup->recordBuffer, setup->recordSize);
        for (i = 0; i < 4; i++) {
            if (DoesClientExist(mainModule, i)) {
                BattleClient_SetRecordPlayData(mainModule->clients[i], &mainModule->recordReader);
            }
        }
    }
    BattleMain_CreateViewCore(mainModule, setup, commCompetitor);
    for (i = 0; i < 4; i++) {
        if (DoesClientExist(mainModule, i)) {
            u8 count = GetClientPositionCount(mainModule, i);

            BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[i]), i, count);
        }
    }
    BattleServer_Start(mainModule->server);
    mainModule->mainFunction = BattleMain_MainLoopAlone;
    return TRUE;
}

BOOL BattleMain_SetupAloneTriple(u32 *state, BattleMainModule *mainModule) {
    BattleSetup *setup = mainModule->setup;
    u8 commCompetitor = BattleMain_IsCommCompetitor(setup);

    mainModule->clientCount = 2;
    mainModule->isServer = 1;
    mainModule->positionClientIds[0] = 0;
    mainModule->positionClientIds[1] = 1;
    mainModule->positionClientIds[2] = 0;
    mainModule->positionClientIds[3] = 1;
    mainModule->positionClientIds[4] = 0;
    mainModule->positionClientIds[5] = 1;
    BattleMain_SetupPlayerAndParties(mainModule, setup);
    PokemonCon_Init(&mainModule->pokemonCons[0], mainModule, FALSE);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, 0);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, 1);
    PokemonCon_Init(&mainModule->pokemonCons[1], mainModule, TRUE);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, 0);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, 1);
    BattleMain_SetupTrainers(mainModule, setup);
    mainModule->server = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1], commCompetitor,
                                             mainModule->heapId);
    mainModule->isServer = 1;
    mainModule->clients[0] =
        BattleClient_Create(mainModule, &mainModule->pokemonCons[0], 0, setup->fieldSituation.netHandle, 0, 3, 0,
                            commCompetitor, setup->fieldSituation.recordPlay, &mainModule->rand, mainModule->heapId);
    mainModule->clients[1] =
        BattleClient_Create(mainModule, &mainModule->pokemonCons[0], 0, setup->fieldSituation.netHandle, 1, 3, 1,
                            commCompetitor, setup->fieldSituation.recordPlay, &mainModule->rand, mainModule->heapId);
    BattleMain_SetupRecordReader(mainModule, setup);
    BattleMain_CreateViewCore(mainModule, setup, commCompetitor);
    BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[0]), 0, 3);
    BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[1]), 1, 3);
    BattleServer_Start(mainModule->server);
    mainModule->mainFunction = BattleMain_MainLoopAlone;
    return TRUE;
}

BOOL BattleMain_SetupAloneRotation(u32 *state, BattleMainModule *mainModule) {
    BattleSetup *setup = mainModule->setup;
    u8 commCompetitor = BattleMain_IsCommCompetitor(setup);

    mainModule->clientCount = 2;
    mainModule->positionClientIds[0] = 0;
    mainModule->positionClientIds[1] = 1;
    mainModule->positionClientIds[2] = 0;
    mainModule->positionClientIds[3] = 1;
    mainModule->positionClientIds[4] = 0;
    mainModule->positionClientIds[5] = 1;
    BattleMain_SetupPlayerAndParties(mainModule, setup);
    PokemonCon_Init(&mainModule->pokemonCons[0], mainModule, FALSE);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, 0);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, 1);
    PokemonCon_Init(&mainModule->pokemonCons[1], mainModule, TRUE);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, 0);
    PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, 1);
    mainModule->server = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1], commCompetitor,
                                             mainModule->heapId);
    mainModule->isServer = 1;
    BattleMain_SetupTrainers(mainModule, setup);
    mainModule->clients[0] =
        BattleClient_Create(mainModule, &mainModule->pokemonCons[0], 0, setup->fieldSituation.netHandle, 0, 1, 0,
                            commCompetitor, setup->fieldSituation.recordPlay, &mainModule->rand, mainModule->heapId);
    mainModule->clients[1] =
        BattleClient_Create(mainModule, &mainModule->pokemonCons[0], 0, setup->fieldSituation.netHandle, 1, 1, 1,
                            commCompetitor, setup->fieldSituation.recordPlay, &mainModule->rand, mainModule->heapId);
    BattleMain_SetupRecordReader(mainModule, setup);
    BattleMain_CreateViewCore(mainModule, setup, commCompetitor);
    BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[0]), 0, 1);
    BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[1]), 1, 1);
    BattleServer_Start(mainModule->server);
    mainModule->mainFunction = BattleMain_MainLoopAlone;
    return TRUE;
}

BOOL BattleMain_SetupCommSingle(u32 *state, BattleMainModule *mainModule) {
    // The steps of setting up the link battle, after the first
    static BOOL (*const sCommSingleSetupSteps[7])(BattleMainModule *mainModule, s32 *state) = {
        NULL,
        BattleMain_CommExchangeSyncData,
        BattleMain_CommExchangeParties,
        BattleMain_CommExchangeTrainers,
        BattleMain_CommExchangeChatter,
        BattleMain_CommCreateSingle,
        BattleMain_CommCreateViewCore,
    };

    if (*state == 0) {
        mainModule->clientCount = 2;
        mainModule->positionClientIds[0] = 0;
        mainModule->positionClientIds[1] = 1;
        mainModule->playerClientId = mainModule->setup->fieldSituation.playerClientId;
        mainModule->playerPosition = GetClientBattlePosition(mainModule, mainModule->playerClientId, 0);
        (*state)++;
        return FALSE;
    }
    if (*state < 7) {
        if (sCommSingleSetupSteps[*state](mainModule, &mainModule->subSequence)) {
            mainModule->subSequence = 0;
            (*state)++;
        }
        return FALSE;
    }
    return TRUE;
}

BOOL BattleMain_SetupCommDouble(u32 *state, BattleMainModule *mainModule) {
    // The steps of setting up the link battle, after the first
    static BOOL (*const sCommDoubleSetupSteps[7])(BattleMainModule *mainModule, s32 *state) = {
        NULL,
        BattleMain_CommExchangeSyncData,
        BattleMain_CommExchangeParties,
        BattleMain_CommExchangeTrainers,
        BattleMain_CommExchangeChatter,
        BattleMain_CommCreateDouble,
        BattleMain_CommCreateViewCore,
    };

    if (*state == 0) {
        switch (mainModule->setup->fieldSituation.multiMode) {
        case BATTLE_MULTI_MODE_NONE:
        default:
            mainModule->clientCount = 2;
            mainModule->positionClientIds[0] = 0;
            mainModule->positionClientIds[1] = 1;
            mainModule->positionClientIds[2] = 0;
            mainModule->positionClientIds[3] = 1;
            break;
        case BATTLE_MULTI_MODE_NET_VS_AI:
            mainModule->npcCount = 2;
        case BATTLE_MULTI_MODE_NET_VS_NET:
            mainModule->clientCount = 4;
            mainModule->positionClientIds[0] = 0;
            mainModule->positionClientIds[1] = 1;
            mainModule->positionClientIds[2] = 2;
            mainModule->positionClientIds[3] = 3;
            break;
        }
        mainModule->playerClientId = mainModule->setup->fieldSituation.playerClientId;
        mainModule->playerPosition = GetClientBattlePosition(mainModule, mainModule->playerClientId, 0);
        (*state)++;
        return FALSE;
    }
    if (*state < 7) {
        if (sCommDoubleSetupSteps[*state](mainModule, &mainModule->subSequence)) {
            mainModule->subSequence = 0;
            (*state)++;
        }
        return FALSE;
    }
    return TRUE;
}

BOOL BattleMain_SetupCommRotation(u32 *state, BattleMainModule *mainModule) {
    // The steps of setting up the link battle, after the first
    static BOOL (*const sCommRotationSetupSteps[7])(BattleMainModule *mainModule, s32 *state) = {
        NULL,
        BattleMain_CommExchangeSyncData,
        BattleMain_CommExchangeParties,
        BattleMain_CommExchangeTrainers,
        BattleMain_CommExchangeChatter,
        BattleMain_CommCreateRotation,
        BattleMain_CommCreateViewCore,
    };

    if (*state == 0) {
        mainModule->clientCount = 2;
        mainModule->positionClientIds[0] = 0;
        mainModule->positionClientIds[1] = 1;
        mainModule->positionClientIds[2] = 0;
        mainModule->positionClientIds[3] = 1;
        mainModule->positionClientIds[4] = 0;
        mainModule->positionClientIds[5] = 1;
        mainModule->playerClientId = mainModule->setup->fieldSituation.playerClientId;
        mainModule->playerPosition = GetClientBattlePosition(mainModule, mainModule->playerClientId, 0);
        (*state)++;
        return FALSE;
    }
    if (*state < 7) {
        if (sCommRotationSetupSteps[*state](mainModule, &mainModule->subSequence)) {
            mainModule->subSequence = 0;
            (*state)++;
        }
        return FALSE;
    }
    return TRUE;
}

BOOL BattleMain_SetupCommTriple(u32 *state, BattleMainModule *mainModule) {
    // The steps of setting up the link battle, after the first
    static BOOL (*const sCommTripleSetupSteps[7])(BattleMainModule *mainModule, s32 *state) = {
        NULL,
        BattleMain_CommExchangeSyncData,
        BattleMain_CommExchangeParties,
        BattleMain_CommExchangeTrainers,
        BattleMain_CommExchangeChatter,
        BattleMain_CommCreateTriple,
        BattleMain_CommCreateViewCore,
    };

    if (*state == 0) {
        mainModule->clientCount = 2;
        mainModule->positionClientIds[0] = 0;
        mainModule->positionClientIds[1] = 1;
        mainModule->positionClientIds[2] = 0;
        mainModule->positionClientIds[3] = 1;
        mainModule->positionClientIds[4] = 0;
        mainModule->positionClientIds[5] = 1;
        mainModule->playerClientId = mainModule->setup->fieldSituation.playerClientId;
        mainModule->playerPosition = GetClientBattlePosition(mainModule, mainModule->playerClientId, 0);
        (*state)++;
        return FALSE;
    }
    if (*state < 7) {
        if (sCommTripleSetupSteps[*state](mainModule, &mainModule->subSequence)) {
            mainModule->subSequence = 0;
            (*state)++;
        }
        return FALSE;
    }
    return TRUE;
}

BOOL BattleMain_CommExchangeSyncData(BattleMainModule *mainModule, s32 *state) {
    if (BattleNet_CheckError()) {
        mainModule->commError = 1;
        return TRUE;
    }
    switch (*state) {
    case BATTLE_COMM_SYNC_SEQUENCE_SEND_VERSION:
        if (BattleNet_SendVersion(mainModule->playerClientId)) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_SYNC_SEQUENCE_WAIT_SERVER:
        if (BattleNet_IsServerDecided()) {
            mainModule->padding46A = 0;
            mainModule->isServer = BattleNet_IsServer();
            mainModule->setup->commonVersion = BattleNet_GetCommonVersion();
            if (BattleNet_IsServer()) {
                *state = BATTLE_COMM_SYNC_SEQUENCE_SEND_DATA;
            } else {
                *state = BATTLE_COMM_SYNC_SEQUENCE_RECV_DATA;
            }
        }
        break;
    case BATTLE_COMM_SYNC_SEQUENCE_SEND_DATA:
        mainModule->syncData.rand = mainModule->rand;
        mainModule->syncData.resultCount = mainModule->setup->resultCount;
        mainModule->syncData.gameTimeLimit = mainModule->setup->gameTimeLimit;
        mainModule->syncData.commandTimeLimit = mainModule->setup->commandTimeLimit;
        if (BattleSetup_IsBattleType(mainModule, BATTLE_SETUP_FLAG_PLAYER_CONFIG)) {
            mainModule->syncData.textSpeed = mainModule->textSpeed;
            mainModule->syncData.battleSceneOff = mainModule->battleSceneOff;
        } else {
            mainModule->syncData.textSpeed = 2;
            mainModule->syncData.battleSceneOff = 1;
        }
        if (BattleNet_SendSyncData(&mainModule->syncData)) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_SYNC_SEQUENCE_RECV_DATA:
        if (BattleNet_GetSyncData(&mainModule->syncData)) {
            BattleSetup *setup = mainModule->setup;
            setup->resultCount = mainModule->syncData.resultCount;
            setup->rand = mainModule->syncData.rand;
            mainModule->rand = mainModule->syncData.rand;
            mainModule->battleSceneOff = mainModule->syncData.battleSceneOff;
            mainModule->textSpeed = mainModule->syncData.textSpeed;
            mainModule->gameTimeLimit = mainModule->syncData.gameTimeLimit;
            mainModule->commandTimeLimit = mainModule->syncData.commandTimeLimit;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

BOOL BattleMain_CommExchangeParties(BattleMainModule *mainModule, s32 *state) {
    BattleSetup *setup = mainModule->setup;
    u32 i;
    u8 index;

    if (BattleNet_CheckError()) {
        mainModule->commError = 1;
        return TRUE;
    }
    switch (*state) {
    case BATTLE_COMM_PARTY_SEQUENCE_START_TIMING:
        BattleNet_StartTiming(2);
        (*state)++;
        break;
    case BATTLE_COMM_PARTY_SEQUENCE_WAIT_TIMING:
        if (BattleNet_CheckTiming(2)) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_PARTY_SEQUENCE_SEND:
        if (BattleNet_SendParty(setup->party[0])) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_PARTY_SEQUENCE_RECV:
        if (BattleNet_ArePartiesReceived()) {
            if (mainModule->npcCount == 0) {
                *state = BATTLE_COMM_PARTY_SEQUENCE_INIT_CLIENT_CONS;
                break;
            }
            if (mainModule->isServer) {
                mainModule->partyPacket =
                    BattleNet_CreatePartyPacket(PokemonParty_GetSaveDataSize(), HEAPID_TAIL(mainModule->heapId));
            }
            mainModule->npcIndex = 0;
            (*state)++;
        }
        break;
    case BATTLE_COMM_PARTY_SEQUENCE_NPC_START:
        index = 1;
        if (mainModule->npcIndex != 0) {
            index = 3;
        }
        mainModule->npcClientId = index;
        if (mainModule->isServer) {
            BattleNet_SetPartyPacket(mainModule->partyPacket, setup->party[mainModule->npcClientId],
                                     mainModule->npcClientId);
        }
        BattleNet_StartTiming(mainModule->npcIndex + 6);
        (*state)++;
        break;
    case BATTLE_COMM_PARTY_SEQUENCE_NPC_WAIT_TIMING:
        if (BattleNet_CheckTiming(mainModule->npcIndex + 6)) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_PARTY_SEQUENCE_NPC_SEND:
        if (!mainModule->isServer || BattleNet_SendPartyPacket(mainModule->partyPacket)) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_PARTY_SEQUENCE_NPC_RECV:
        if (BattleNet_IsClientPartyReceived(mainModule->npcClientId)) {
            mainModule->npcIndex++;
            if (mainModule->npcIndex >= mainModule->npcCount) {
                if (mainModule->isServer) {
                    BattleNet_FreePartyPacket(mainModule->partyPacket);
                    mainModule->partyPacket = NULL;
                }
                *state = BATTLE_COMM_PARTY_SEQUENCE_INIT_CLIENT_CONS;
            } else {
                *state = BATTLE_COMM_PARTY_SEQUENCE_NPC_START;
            }
        }
        break;
    case BATTLE_COMM_PARTY_SEQUENCE_INIT_CLIENT_CONS:
        PokemonCon_Init(&mainModule->pokemonCons[0], mainModule, FALSE);
        for (i = 0; i < 4; i++) {
            if (DoesClientExist(mainModule, i)) {
                SetClientSrcParty(mainModule, i, BattleNet_GetParty(i));
                SetSetupParty(mainModule, i, BattleNet_GetParty(i));
                PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, i);
            }
        }
        (*state)++;
        break;
    case BATTLE_COMM_PARTY_SEQUENCE_INIT_SERVER_CONS:
        PokemonCon_Init(&mainModule->pokemonCons[1], mainModule, TRUE);
        for (i = 0; i < 4; i++) {
            if (DoesClientExist(mainModule, i)) {
                PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, i);
            }
        }
        (*state)++;
        break;
    case BATTLE_COMM_PARTY_SEQUENCE_END:
        BattleNet_EndPartyExchange();
        (*state)++;
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

BOOL BattleMain_CommExchangeTrainers(BattleMainModule *mainModule, s32 *state) {
    BattleSetup *setup = mainModule->setup;
    u32 i;
    PlayerInfo *info;
    MessageData *messageData;
    StringBuf *stringBuf;
    const u16 *str;
    s32 j;
    u16 name[16];
    u8 index;

    if (BattleNet_CheckError()) {
        mainModule->commError = 1;
        return TRUE;
    }
    switch (*state) {
    case BATTLE_COMM_TRAINER_SEQUENCE_START_TIMING:
        BattleNet_StartTiming(4);
        (*state)++;
        break;
    case BATTLE_COMM_TRAINER_SEQUENCE_WAIT_TIMING:
        if (BattleNet_CheckTiming(4)) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_TRAINER_SEQUENCE_SEND_PLAYER_INFO:
        if (BattleNet_SendPlayerInfo(mainModule->playerInfo)) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_TRAINER_SEQUENCE_RECV_PLAYER_INFO:
        if (BattleNet_ArePlayerInfosReceived()) {
            for (i = 0; i < mainModule->clientCount; i++) {
                info = BattleNet_GetPlayerInfo(i);
                if (info != NULL) {
                    TrainerData_SetFromPlayer(&mainModule->trainers[i], mainModule->heapId, info);
                    if (i != mainModule->playerClientId && setup->hideOpponentNames) {
                        j = 0;
                        messageData = GFL_MessageSystemLoadData(0, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT,
                                                                mainModule->heapId);
                        stringBuf = GFL_MessageDataLoadStringBufferNew(messageData, TEXT_HIDDEN_TRAINER_NAME);
                        GFL_MessageDataFree(messageData);
                        str = GFL_StringBufGetStringPtr(stringBuf);
                        for (; j < 15 && j < GFL_StringBufGetCharCount(stringBuf); j++) {
                            name[j] = str[j];
                        }
                        name[j] = GFL_StringBufGetTerminator();
                        GFL_StringBufFree(stringBuf);
                        copyTrainerName(mainModule->trainers[i].playerInfo, name);
                        GFL_StringBufFree(mainModule->trainers[i].name);
                        messageData = GFL_MessageSystemLoadData(0, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT,
                                                                mainModule->heapId);
                        stringBuf = GFL_MessageDataLoadStringBufferNew(messageData, TEXT_HIDDEN_TRAINER_NAME);
                        GFL_MessageDataFree(messageData);
                        mainModule->trainers[i].name = stringBuf;
                    }
                    SetSetupPlayerInfo(mainModule, i, mainModule->trainers[i].playerInfo);
                }
            }
            (*state)++;
        }
        break;
    case BATTLE_COMM_TRAINER_SEQUENCE_NPC_START:
        if (mainModule->npcCount == 0) {
            *state = BATTLE_COMM_TRAINER_SEQUENCE_END;
            break;
        }
        mainModule->npcIndex = 0;
        (*state)++;
        break;
    case BATTLE_COMM_TRAINER_SEQUENCE_NPC_START_TIMING:
        BattleNet_StartTiming(mainModule->npcIndex + 8);
        (*state)++;
        break;
    case BATTLE_COMM_TRAINER_SEQUENCE_NPC_WAIT_TIMING:
        if (BattleNet_CheckTiming(mainModule->npcIndex + 8)) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_TRAINER_SEQUENCE_NPC_SEND:
        index = 1;
        if (mainModule->npcIndex != 0) {
            index = 3;
        }
        mainModule->npcClientId = index;
        if (mainModule->isServer && !BattleNet_SendTrainer(setup->trainers[mainModule->npcClientId])) {
            break;
        }
        (*state)++;
    case BATTLE_COMM_TRAINER_SEQUENCE_NPC_RECV:
        if (BattleNet_IsTrainerReceived()) {
            TrainerData_SetFromComm(&mainModule->trainers[mainModule->npcClientId], BattleNet_GetTrainer());
            BattleNet_FreeTrainer();
            mainModule->npcIndex++;
            if (mainModule->npcIndex >= mainModule->npcCount) {
                *state = BATTLE_COMM_TRAINER_SEQUENCE_END;
            } else {
                *state = BATTLE_COMM_TRAINER_SEQUENCE_NPC_START_TIMING;
            }
        }
        break;
    case BATTLE_COMM_TRAINER_SEQUENCE_END:
        BattleNet_EndTrainerExchange();
        (*state)++;
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

BOOL BattleMain_CommExchangeChatter(BattleMainModule *mainModule, s32 *state) {
    BattleSetup *setup = mainModule->setup;
    u32 i;
    ChatotVoice *chatter;

    if (BattleNet_CheckError()) {
        mainModule->commError = 1;
        return TRUE;
    }
    switch (*state) {
    case BATTLE_COMM_CHATTER_SEQUENCE_BEGIN:
        BattleNet_BeginChatterExchange();
        BattleNet_StartTiming(3);
        (*state)++;
        break;
    case BATTLE_COMM_CHATTER_SEQUENCE_WAIT_TIMING:
        if (BattleNet_CheckTiming(3)) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_CHATTER_SEQUENCE_SEND:
        if (BattleNet_SendChatter(getChatterBlockAddress(GameData_GetSaveControl(setup->gameData)))) {
            (*state)++;
        }
        break;
    case BATTLE_COMM_CHATTER_SEQUENCE_RECV_END:
        if (BattleNet_AreChattersReceived()) {
            for (i = 0; i < 4; i++) {
                if (DoesClientExist(mainModule, i) && !IsClientNPCTrainer(mainModule, i)) {
                    chatter = BattleNet_GetChatter(i);
                    if (chatter != NULL) {
                        mainModule->chatters[i] = allocChatotChatterBlk(mainModule->heapId);
                        MI_CpuCopy8(chatter, mainModule->chatters[i], ChatotVoice_GetSize());
                    }
                }
                SetSetupChatterEffect(mainModule, i);
            }
            BattleNet_EndChatterExchange();
            (*state)++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

BOOL BattleMain_CommCreateSingle(BattleMainModule *mainModule, s32 *state) {
    BattleSetup *setup = mainModule->setup;
    u8 clientId = mainModule->playerClientId;
    u8 commCompetitor = BattleMain_IsCommCompetitor(setup);
    u32 opponent;
    u32 i;

    if (BattleNet_CheckError()) {
        mainModule->commError = 1;
        return TRUE;
    }
    if (mainModule->isServer) {
        mainModule->server = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1],
                                                 commCompetitor, mainModule->heapId);
        mainModule->clients[clientId] = BattleClient_Create(
            mainModule, &mainModule->pokemonCons[0], setup->fieldSituation.commMode, setup->fieldSituation.netHandle,
            clientId, 1, 0, commCompetitor, 0, &mainModule->rand, mainModule->heapId);
        opponent = 1;
        BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[clientId]), clientId,
                                  1);
        if (clientId != 0) {
            opponent = 0;
        }
        BattleServer_AttachNetClient(mainModule->server, setup->fieldSituation.commMode,
                                     setup->fieldSituation.netHandle, opponent, 1);
    } else {
        mainModule->clients[clientId] = BattleClient_Create(
            mainModule, &mainModule->pokemonCons[0], setup->fieldSituation.commMode, setup->fieldSituation.netHandle,
            clientId, 1, 0, commCompetitor, 0, &mainModule->rand, mainModule->heapId);
        mainModule->commandCheckServer = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1],
                                                             commCompetitor, mainModule->heapId);
        for (i = 0; i < 4; i++) {
            if (DoesClientExist(mainModule, i)) {
                BattleServer_AttachCommandCheckClient(mainModule->commandCheckServer, i, 1);
            }
        }
        BattleClient_SetCommandCheckServer(mainModule->clients[clientId], mainModule->commandCheckServer);
    }
    return TRUE;
}

BOOL BattleMain_CommCreateDouble(BattleMainModule *mainModule, s32 *state) {
    BattleSetup *setup = mainModule->setup;
    u8 clientId = mainModule->playerClientId;
    u8 commCompetitor = BattleMain_IsCommCompetitor(setup);
    u8 positionCount = setup->fieldSituation.multiMode == BATTLE_MULTI_MODE_NONE ? 2 : 1;
    u8 ally;
    u32 i;

    if (BattleNet_CheckError()) {
        mainModule->commError = 1;
        return TRUE;
    }
    if (mainModule->isServer) {
        mainModule->server = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1],
                                                 commCompetitor, mainModule->heapId);
        mainModule->clients[clientId] = BattleClient_Create(
            mainModule, &mainModule->pokemonCons[0], setup->fieldSituation.commMode, setup->fieldSituation.netHandle,
            clientId, positionCount, 0, commCompetitor, 0, &mainModule->rand, mainModule->heapId);
        BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[clientId]), clientId,
                                  positionCount);
        if (setup->fieldSituation.multiMode == BATTLE_MULTI_MODE_NET_VS_AI) {
            ally = GetAllyClientID(mainModule, clientId);
            mainModule->clients[1] =
                BattleClient_Create(mainModule, &mainModule->pokemonCons[0], setup->fieldSituation.commMode,
                                    setup->fieldSituation.netHandle, 1, positionCount, 1, commCompetitor, 0,
                                    &mainModule->rand, mainModule->heapId);
            BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[1]), 1,
                                      positionCount);
            mainModule->clients[3] =
                BattleClient_Create(mainModule, &mainModule->pokemonCons[0], setup->fieldSituation.commMode,
                                    setup->fieldSituation.netHandle, 3, positionCount, 1, commCompetitor, 0,
                                    &mainModule->rand, mainModule->heapId);
            BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[3]), 3,
                                      positionCount);
            BattleServer_AttachNetClient(mainModule->server, setup->fieldSituation.commMode,
                                         setup->fieldSituation.netHandle, ally, positionCount);
        } else {
            for (i = 0; i < mainModule->clientCount; i++) {
                if (i != clientId) {
                    BattleServer_AttachNetClient(mainModule->server, setup->fieldSituation.commMode,
                                                 setup->fieldSituation.netHandle, i, positionCount);
                }
            }
        }
    } else {
        mainModule->clients[clientId] = BattleClient_Create(
            mainModule, &mainModule->pokemonCons[0], setup->fieldSituation.commMode, setup->fieldSituation.netHandle,
            clientId, positionCount, 0, commCompetitor, 0, &mainModule->rand, mainModule->heapId);
        mainModule->commandCheckServer = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1],
                                                             commCompetitor, mainModule->heapId);
        for (i = 0; i < 4; i++) {
            if (DoesClientExist(mainModule, i)) {
                BattleServer_AttachCommandCheckClient(mainModule->commandCheckServer, i,
                                                      CalculationClientBattlerCount(mainModule, i));
            }
        }
        BattleClient_SetCommandCheckServer(mainModule->clients[clientId], mainModule->commandCheckServer);
    }
    return TRUE;
}

BOOL BattleMain_CommCreateTriple(BattleMainModule *mainModule, s32 *state) {
    BattleSetup *setup = mainModule->setup;
    u8 clientId = mainModule->playerClientId;
    u8 commCompetitor = BattleMain_IsCommCompetitor(setup);
    u32 opponent;
    u32 i;

    if (BattleNet_CheckError()) {
        mainModule->commError = 1;
        return TRUE;
    }
    if (mainModule->isServer) {
        mainModule->server = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1],
                                                 commCompetitor, mainModule->heapId);
        mainModule->clients[clientId] = BattleClient_Create(
            mainModule, &mainModule->pokemonCons[0], setup->fieldSituation.commMode, setup->fieldSituation.netHandle,
            clientId, 3, 0, commCompetitor, 0, &mainModule->rand, mainModule->heapId);
        opponent = 0;
        BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[clientId]), clientId,
                                  3);
        if (clientId == 0) {
            opponent = 1;
        }
        BattleServer_AttachNetClient(mainModule->server, setup->fieldSituation.commMode,
                                     setup->fieldSituation.netHandle, opponent, 3);
    } else {
        mainModule->clients[clientId] = BattleClient_Create(
            mainModule, &mainModule->pokemonCons[0], setup->fieldSituation.commMode, setup->fieldSituation.netHandle,
            clientId, 3, 0, commCompetitor, 0, &mainModule->rand, mainModule->heapId);
        mainModule->commandCheckServer = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1],
                                                             commCompetitor, mainModule->heapId);
        for (i = 0; i < 4; i++) {
            if (DoesClientExist(mainModule, i)) {
                BattleServer_AttachCommandCheckClient(mainModule->commandCheckServer, i,
                                                      CalculationClientBattlerCount(mainModule, i));
            }
        }
        BattleClient_SetCommandCheckServer(mainModule->clients[clientId], mainModule->commandCheckServer);
    }
    return TRUE;
}

BOOL BattleMain_CommCreateRotation(BattleMainModule *mainModule, s32 *state) {
    BattleSetup *setup = mainModule->setup;
    u8 clientId = mainModule->playerClientId;
    u8 commCompetitor = BattleMain_IsCommCompetitor(setup);
    u32 i;

    if (BattleNet_CheckError()) {
        mainModule->commError = 1;
        return TRUE;
    }
    if (mainModule->isServer) {
        mainModule->server = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1],
                                                 commCompetitor, mainModule->heapId);
        i = 0;
        mainModule->clients[clientId] = BattleClient_Create(
            mainModule, &mainModule->pokemonCons[0], setup->fieldSituation.commMode, setup->fieldSituation.netHandle,
            clientId, 1, i, commCompetitor, i, &mainModule->rand, mainModule->heapId);
        BattleServer_AttachClient(mainModule->server, BattleClient_GetAdapter(mainModule->clients[clientId]), clientId,
                                  1);
        for (; i < mainModule->clientCount; i++) {
            if (i != clientId) {
                BattleServer_AttachNetClient(mainModule->server, setup->fieldSituation.commMode,
                                             setup->fieldSituation.netHandle, i, 1);
            }
        }
    } else {
        i = 0;
        mainModule->clients[clientId] = BattleClient_Create(
            mainModule, &mainModule->pokemonCons[0], setup->fieldSituation.commMode, setup->fieldSituation.netHandle,
            clientId, 1, i, commCompetitor, i, &mainModule->rand, mainModule->heapId);
        mainModule->commandCheckServer = BattleServer_Create(mainModule, &mainModule->rand, &mainModule->pokemonCons[1],
                                                             commCompetitor, mainModule->heapId);
        for (; i < 4; i++) {
            if (DoesClientExist(mainModule, i)) {
                BattleServer_AttachCommandCheckClient(mainModule->commandCheckServer, i,
                                                      CalculationClientBattlerCount(mainModule, i));
            }
        }
        BattleClient_SetCommandCheckServer(mainModule->clients[clientId], mainModule->commandCheckServer);
    }
    return TRUE;
}

BOOL BattleMain_CommCreateViewCore(BattleMainModule *mainModule, s32 *state) {
    if (BattleNet_CheckError()) {
        mainModule->commError = 1;
        return TRUE;
    }
    switch (*state) {
    case BATTLE_COMM_VIEW_SEQUENCE_CREATE:
        mainModule->viewCore =
            BattleViewCore_Create(mainModule, mainModule->clients[mainModule->playerClientId],
                                  &mainModule->pokemonCons[0], BattleMain_IsCommCompetitor(mainModule->setup), 0x13);
        BattleClient_SetViewCore(mainModule->clients[mainModule->playerClientId], mainModule->viewCore);
        if (mainModule->isServer) {
            mainModule->mainFunction = BattleMain_MainLoopCommServer;
            BattleServer_Start(mainModule->server);
        } else {
            mainModule->mainFunction = BattleMain_MainLoopCommClient;
        }
        (*state)++;
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

BOOL BattleMain_MainLoopAlone(BattleMainModule *mainModule) {
    BOOL done = FALSE;
    s32 i;

    BattleServer_Main(mainModule->server);
    for (i = 0; i < 4; i++) {
        if (mainModule->clients[i] != NULL && BattleClient_Main(mainModule->clients[i])) {
            BattleClient_GetClientIDList(mainModule->clients[i], &mainModule->clientIdList);
            done = TRUE;
        }
    }
    BattleViewCore_Update(mainModule->viewCore);
    return done;
}

BOOL BattleMain_MainLoopCommServer(BattleMainModule *mainModule) {
    BOOL done;
    s32 i;

    if (!mainModule->commError) {
        if (BattleNet_CheckError()) {
            mainModule->commError = 1;
            BattleMain_ForceQuitClients(mainModule);
        }
    } else if (mainModule->setupFailed) {
        return TRUE;
    }
    done = BattleServer_Main(mainModule->server);
    if (done) {
        BattleServer_GetClientIDList(mainModule->server, &mainModule->clientIdList);
    }
    for (i = 0; i < 4; i++) {
        if (mainModule->clients[i] != NULL && mainModule->clientsDone[i] == 0) {
            mainModule->clientsDone[i] = BattleClient_Main(mainModule->clients[i]);
        }
    }
    if (BattleMain_AreAllClientsDone(mainModule)) {
        BattleClient_GetClientIDList(mainModule->clients[mainModule->playerClientId], &mainModule->clientIdList);
        done = TRUE;
    }
    BattleViewCore_Update(mainModule->viewCore);
    return done;
}

BOOL BattleMain_MainLoopCommClient(BattleMainModule *mainModule) {
    BOOL done;
    s32 i;

    if (!mainModule->commError) {
        if (BattleNet_CheckError()) {
            mainModule->commError = 1;
            BattleMain_ForceQuitClients(mainModule);
        }
    } else if (mainModule->setupFailed) {
        return TRUE;
    }
    done = FALSE;
    for (i = 0; i < 4; i++) {
        if (mainModule->clients[i] != NULL && BattleClient_Main(mainModule->clients[i])) {
            BattleClient_GetClientIDList(mainModule->clients[i], &mainModule->clientIdList);
            done = TRUE;
        }
    }
    BattleViewCore_Update(mainModule->viewCore);
    return done;
}

void BattleMain_ForceQuitClients(BattleMainModule *mainModule) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (mainModule->clients[i] != NULL) {
            BattleClient_SetForceQuit(mainModule->clients[i]);
        }
    }
}

BOOL BattleMain_AreAllClientsDone(BattleMainModule *mainModule) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (mainModule->clients[i] != NULL && mainModule->clientsDone[i] == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

// Layout reconstructed from the opponent-position lookup in the game code.
u32 BattleSetup_GetBattleStyle(BattleMainModule *mainModule) {
    return mainModule->setup->battleStyle;
}

u32 IsBattleSceneOff(BattleMainModule *mainModule) {
    return mainModule->battleSceneOff;
}

u8 GetBadgeCount(BattleMainModule *mainModule) {
    return mainModule->setup->badgeCount;
}

BOOL IsSwitchMode(BattleMainModule *mainModule) {
    if (BattleSetup_GetBattleType(mainModule) == BTL_TYPE_TRAINER &&
        BattleSetup_GetBattleStyle(mainModule) == BTL_STYLE_SINGLE && GetCommMode(mainModule) == 0 &&
        GetStudioMode(mainModule) == BTL_STUDIO_MODE_NONE && Config_GetBattleStyle(mainModule->setup->config) == 0) {
        return TRUE;
    }
    return FALSE;
}

s32 GetTextWait(BattleMainModule *mainModule) {
    return TextSpeed_GetWait(mainModule->textSpeed);
}

void SetFastestTextSpeed(BattleMainModule *mainModule) {
    mainModule->textSpeed = 3;
}

BOOL IsExpGainEnabled(BattleMainModule *mainModule) {
    BOOL result;

    if (mainModule->setup->battleType <= BTL_TYPE_TRAINER) {
        GFL_OvlLoad(OVERLAY_ID(338));
        result = InfraredCheck_IsGenuineCard();
        GFL_OvlUnload(OVERLAY_ID(338));
        if (!result) {
            return FALSE;
        }
        if (!BattleSetup_IsBattleType(mainModule, BATTLE_SETUP_FLAG_200) && !GetStudioMode(mainModule)) {
            return TRUE;
        }
    }
    return FALSE;
}

CommPlayerSupport *GetCommPlayerSupport(BattleMainModule *mainModule) {
    if (mainModule->setup->battleType <= BTL_TYPE_TRAINER) {
        return mainModule->setup->commSupport;
    }
    return NULL;
}

u32 GetValidPositionMax(BattleMainModule *mainModule) {
    switch (mainModule->setup->battleStyle) {
    case BTL_STYLE_SINGLE:
        return 1;
    case BTL_STYLE_DOUBLE:
        return 3;
    case BTL_STYLE_TRIPLE:
        return 5;
    case BTL_STYLE_ROTATION:
        return 5;
    default:
        return 5;
    }
}

u32 GetActivePositionCount(BattleMainModule *mainModule) {
    switch (mainModule->setup->battleStyle) {
    case BTL_STYLE_SINGLE:
        return 1;
    case BTL_STYLE_DOUBLE:
        return 2;
    case BTL_STYLE_TRIPLE:
        return 3;
    case BTL_STYLE_ROTATION:
        return 1;
    default:
        return 1;
    }
}

BOOL IsActivePosition(BattleMainModule *mainModule, u32 pos) {
    return pos < GetActivePositionCount(mainModule) * 2;
}

u32 BattleSetup_GetBattleType(BattleMainModule *mainModule) {
    return mainModule->setup->battleType;
}

u8 GetMultiMode(BattleMainModule *mainModule) {
    return mainModule->setup->fieldSituation.multiMode;
}

u8 GetCommMode(BattleMainModule *mainModule) {
    return mainModule->setup->fieldSituation.commMode;
}

BOOL IsMultiMode(BattleMainModule *mainModule) {
    return mainModule->setup->fieldSituation.multiMode != BATTLE_MULTI_MODE_NONE;
}

u16 GetWindowBGM(BattleMainModule *mainModule) {
    return mainModule->setup->fieldSituation.windowBgm;
}

u16 GetStudioEndingBGM0(BattleMainModule *mainModule) {
    return mainModule->setup->studioFlopEndingBgm;
}

u16 GetStudioEndingBGM2(BattleMainModule *mainModule) {
    return mainModule->setup->studioStrangeEndingBgm;
}

u32 GetRunMode(BattleMainModule *mainModule) {
    switch (mainModule->setup->battleType) {
    case BTL_TYPE_WILD:
        return BATTLE_RUN_MODE_ESCAPE;
    case BTL_TYPE_TRAINER:
        if (GetStudioMode(mainModule) == BTL_STUDIO_MODE_FILM) {
            return BATTLE_RUN_MODE_FORFEIT;
        }
        return BATTLE_RUN_MODE_NO_RUNNING;
    case BTL_TYPE_FACILITY:
        return BATTLE_RUN_MODE_FORFEIT;
    case BTL_TYPE_COMM:
        return BATTLE_RUN_MODE_FORFEIT;
    default:
        return BATTLE_RUN_MODE_NO_RUNNING;
    }
}

BattleFieldSituation *GetFieldEffectData(BattleMainModule *mainModule) {
    return &mainModule->setup->fieldSituation;
}

PlayerInfo *GetPlayerInfo(BattleMainModule *mainModule) {
    return mainModule->playerInfo;
}

BOOL IsMonCaught(BattleMainModule *mainModule, BattleMon *mon) {
    return PokemonDex_IsCaught(mainModule->setup->pokedex, GetBattleMonSpecies(mon));
}

u32 GetDexCaughtCount(BattleMainModule *mainModule) {
    return PokemonDex_GetCaughtNoNational(mainModule->setup->pokedex);
}

GameData *GetGameData(BattleMainModule *mainModule) {
    return mainModule->setup->gameData;
}

void RegisterDexMon(BattleMainModule *mainModule, u8 clientId, BattleMon *mon) {
    u32 battleType = BattleSetup_GetBattleType(mainModule);
    u32 studioMode = GetStudioMode(mainModule);

    if (mainModule->setup->noPokedexRegistration != 1 && battleType <= BTL_TYPE_TRAINER &&
        studioMode == BTL_STUDIO_MODE_NONE && clientId != 0) {
        PokemonDex_RegistPkm(mainModule->setup->pokedex, GetSrcData(mon));
    }
}

u8 ExpandPositionFlags(BattleMainModule *mainModule, u16 positionFlags, u8 *out) {
    u8 type = positionFlags >> 8;
    u8 pos = positionFlags;

    if (type == BATTLE_EXPOS_SELF) {
        *out = pos;
        return *out != BATTLE_POSITION_NONE ? 1 : 0;
    }
    if (pos != BATTLE_POSITION_NONE) {
        switch (mainModule->setup->battleStyle) {
        case BTL_STYLE_SINGLE:
        default:
            return ExpandPositionFlagsSingle(mainModule, type, pos, out);
        case BTL_STYLE_DOUBLE:
            return ExpandPositionFlagsDouble(mainModule, type, pos, out);
        case BTL_STYLE_TRIPLE:
            return ExpandPositionFlagsTriple(mainModule, type, pos, out);
        case BTL_STYLE_ROTATION:
            return ExpandPositionFlagsSingle(mainModule, type, pos, out);
        }
    }
    *out = BATTLE_POSITION_NONE;
    return 0;
}

u8 ExpandPositionFlagsSingle(BattleMainModule *mainModule, u8 type, u8 pos, u8 *out) {
    switch (type) {
    default:
        return 0;
    case BATTLE_EXPOS_ADJACENT_FOES:
    case BATTLE_EXPOS_ADJACENT_OTHERS:
    case BATTLE_EXPOS_ALL_FOES:
        *out = GetOpposingPosition(mainModule, pos, 0);
        break;
    case BATTLE_EXPOS_ADJACENT_SIDE:
        *out = pos;
        break;
    case BATTLE_EXPOS_ADJACENT_ALL:
    case BATTLE_EXPOS_ALL:
        out[0] = 0;
        out[1] = 1;
        return 2;
    }
    return 1;
}

u8 ExpandPositionFlagsDouble(BattleMainModule *mainModule, u8 type, u8 pos, u8 *out) {
    switch (type) {
    default:
        return 0;
    case BATTLE_EXPOS_ADJACENT_FOES:
    case BATTLE_EXPOS_ALL_FOES:
        out[0] = GetOpposingPosition(mainModule, pos, 0);
        out[1] = GetOpposingPosition(mainModule, pos, 1);
        return 2;
    case BATTLE_EXPOS_ADJACENT_OTHERS:
        out[0] = GetOpposingPosition(mainModule, pos, 0);
        out[1] = GetOpposingPosition(mainModule, pos, 1);
        out[2] = GetPartnerPosition(mainModule, pos);
        return 3;
    case BATTLE_EXPOS_ADJACENT_SIDE:
        out[0] = pos;
        out[1] = GetPartnerPosition(mainModule, pos);
        if (out[0] > out[1]) {
            u8 tmp = out[0];

            out[0] = out[1];
            out[1] = tmp;
        }
        return 2;
    case BATTLE_EXPOS_ADJACENT_ALLIES:
    case BATTLE_EXPOS_9:
        out[0] = GetPartnerPosition(mainModule, pos);
        return 1;
    case BATTLE_EXPOS_ALL_SIDE:
        out[0] = pos;
        out[1] = GetPartnerPosition(mainModule, pos);
        return 2;
    case BATTLE_EXPOS_ADJACENT_ALL:
    case BATTLE_EXPOS_ALL:
        out[0] = 0;
        out[1] = 1;
        out[2] = 2;
        out[3] = 3;
        return 4;
    }
}

u8 ExpandPositionFlagsTriple(BattleMainModule *mainModule, u8 type, u8 pos, u8 *out) {
    u8 isCenter = IsTripleCenterPosition(pos);
    u8 index;

    switch (type) {
    default:
    case BATTLE_EXPOS_SELF:
    case BATTLE_EXPOS_ADJACENT_FOES:
        if (isCenter) {
            out[0] = GetOpposingPosition(mainModule, pos, 0);
            out[1] = GetOpposingPosition(mainModule, pos, 1);
            out[2] = GetOpposingPosition(mainModule, pos, 2);
            return 3;
        }
        out[0] = GetOpposingPosition(mainModule, pos, 1);
        index = pos >> 1;
        if (index == 0) {
            index = 2;
        } else if (index == 2) {
            index = 0;
        }
        out[1] = GetOpposingPositionForStyle(2, pos, index);
        return 2;
    case BATTLE_EXPOS_ALL_FOES:
        out[0] = GetOpposingPosition(mainModule, pos, 0);
        out[1] = GetOpposingPosition(mainModule, pos, 1);
        out[2] = GetOpposingPosition(mainModule, pos, 2);
        return 3;
    case BATTLE_EXPOS_ALL_SIDE:
        out[0] = GetPositionOnSameSide(pos, 0);
        out[1] = GetPositionOnSameSide(pos, 1);
        out[2] = GetPositionOnSameSide(pos, 2);
        return 3;
    case BATTLE_EXPOS_ALL:
        out[0] = GetOpposingPosition(mainModule, pos, 0);
        out[1] = GetOpposingPosition(mainModule, pos, 1);
        out[2] = GetOpposingPosition(mainModule, pos, 2);
        out[3] = GetPositionOnSameSide(pos, 0);
        out[4] = GetPositionOnSameSide(pos, 1);
        out[5] = GetPositionOnSameSide(pos, 2);
        return 6;
    case BATTLE_EXPOS_ADJACENT_OTHERS:
        if (isCenter) {
            out[0] = GetOpposingPosition(mainModule, pos, 0);
            out[1] = GetOpposingPosition(mainModule, pos, 1);
            out[2] = GetOpposingPosition(mainModule, pos, 2);
            out[3] = GetPositionOnSameSide(pos, 0);
            out[4] = GetPositionOnSameSide(pos, 2);
            return 5;
        }
        out[0] = GetOpposingPosition(mainModule, pos, 1);
        index = pos >> 1;
        if (index == 0) {
            index = 2;
        } else if (index == 2) {
            index = 0;
        }
        out[1] = GetOpposingPositionForStyle(2, pos, index);
        out[2] = GetPositionOnSameSide(pos, 1);
        return 3;
    case BATTLE_EXPOS_ADJACENT_SIDE:
        if (isCenter) {
            out[0] = pos;
            out[1] = GetPositionOnSameSide(pos, 0);
            out[2] = GetPositionOnSameSide(pos, 2);
            return 3;
        }
        out[0] = pos;
        out[1] = GetPositionOnSameSide(pos, 1);
        return 2;
    case BATTLE_EXPOS_9:
        if (isCenter) {
            out[0] = GetPositionOnSameSide(pos, 0);
            out[1] = GetPositionOnSameSide(pos, 2);
            return 2;
        }
        out[0] = GetPositionOnSameSide(pos, 1);
        return 1;
    case BATTLE_EXPOS_ADJACENT_ALLIES:
        if (isCenter) {
            out[0] = GetPositionOnSameSide(pos, 0);
            out[1] = GetPositionOnSameSide(pos, 2);
            return 2;
        }
        out[0] = GetPositionOnSameSide(pos, 1);
        return 1;
    case BATTLE_EXPOS_ADJACENT_ALL:
        if (isCenter) {
            out[0] = GetOpposingPosition(mainModule, pos, 0);
            out[1] = GetOpposingPosition(mainModule, pos, 1);
            out[2] = GetOpposingPosition(mainModule, pos, 2);
            out[3] = GetPositionOnSameSide(pos, 0);
            out[4] = GetPositionOnSameSide(pos, 2);
            out[5] = pos;
            return 6;
        }
        out[0] = GetOpposingPosition(mainModule, pos, 1);
        index = pos >> 1;
        if (index == 0) {
            index = 2;
        } else if (index == 2) {
            index = 0;
        }
        out[1] = GetOpposingPositionForStyle(2, pos, index);
        out[2] = GetPositionOnSameSide(pos, 1);
        out[3] = pos;
        return 4;
    }
}

u32 GetClientPositionCount(BattleMainModule *mainModule, u8 clientId) {
    u32 count;
    u32 i;

    for (i = 0, count = 0; i < BATTLE_POSITION_MAX; i++) {
        if (clientId == mainModule->positionClientIds[i]) {
            count++;
        }
    }
    return count;
}

BOOL DoesClientExist(BattleMainModule *mainModule, u8 clientId) {
    u32 i;

    if (clientId < 4) {
        for (i = 0; i < 6; i++) {
            if (mainModule->positionClientIds[i] == clientId) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

u8 GetClientSide(BattleMainModule *mainModule, u8 clientId) {
    return clientId & 1;
}

BOOL IsPlayerSide(BattleMainModule *mainModule, u8 side) {
    if (side == GetClientSide(mainModule, mainModule->playerClientId)) {
        return TRUE;
    }
    return FALSE;
}

u8 GetClientBattlePosition(BattleMainModule *mainModule, u8 clientId, u8 slot) {
    u8 pos;

    for (pos = 0; pos < BATTLE_POSITION_MAX; pos++) {
        if (clientId == mainModule->positionClientIds[pos]) {
            if (slot == 0) {
                return pos;
            }
            slot--;
        }
    }
    return BATTLE_POSITION_MAX;
}

u8 GetOpposingPositionForStyle(u32 battleStyle, u8 pos, u8 index) {
    if ((pos & 1) == 0) {
        return index * 2 + 1;
    }
    return index * 2;
}

u8 GetPositionOnSameSide(u8 pos, u8 index) {
    if ((pos & 1) == 0) {
        return index * 2;
    }
    return index * 2 + 1;
}

u8 GetOpposingPosition(BattleMainModule *mainModule, u8 pos, u8 index) {
    return GetOpposingPositionForStyle(mainModule->setup->battleStyle, pos, index);
}

u8 GetFacingPosition(u32 battleStyle, u8 pos) {
    u8 index;

    switch (battleStyle) {
    default:
    case BTL_STYLE_SINGLE:
        return GetOpposingPositionForStyle(battleStyle, pos, 0);
    case BTL_STYLE_DOUBLE:
        return GetOpposingPositionForStyle(battleStyle, pos, (u8)(pos >> 1) ^ 1);
    case BTL_STYLE_TRIPLE:
        index = pos >> 1;
        if (index == 0) {
            index = 2;
        } else if (index == 2) {
            index = 0;
        }
        return GetOpposingPositionForStyle(battleStyle, pos, index);
    case BTL_STYLE_ROTATION:
        return GetOpposingPositionForStyle(battleStyle, pos, 0);
    }
}

u8 GetPartnerPosition(BattleMainModule *mainModule, u8 pos) {
    switch (mainModule->setup->battleStyle) {
    case BTL_STYLE_SINGLE:
        return pos;
    case BTL_STYLE_ROTATION:
        return pos;
    case BTL_STYLE_DOUBLE:
        return (pos + 2) & 3;
    case BTL_STYLE_TRIPLE:
        return pos;
    default:
        return pos;
    }
}

BOOL AreClientsOnOppositeSides(BattleMainModule *mainModule, u8 clientId1, u8 clientId2) {
    return (clientId1 & 1) != (clientId2 & 1);
}

u8 BattlePositionToClientID(BattleMainModule *mainModule, u8 pos) {
    return mainModule->positionClientIds[pos];
}

u8 MonIDToClientID(u8 monId) {
    u8 i;
    u8 first;
    u8 last;

    for (i = 0; i < 4; i++) {
        first = sClientFirstMonIds[i];
        last = first + 5;
        if (monId >= first && monId <= last) {
            return i;
        }
    }
    return 0;
}

u8 ExpandPositionFlagsToMonIDs(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, u16 positionFlags,
                               u8 *monIds) {
    u8 positions[8];
    u8 count;
    u8 found;
    u8 i;
    BattleMon *mon;

    count = ExpandPositionFlags(mainModule, positionFlags, positions);
    for (i = 0, found = 0; i < count; i++) {
        mon = PokemonCon_GetPositionMon(pokemonCon, positions[i]);
        if (mon != NULL && !IsFainted(mon)) {
            monIds[found++] = GetMonID(mon);
        }
    }
    return found;
}

u8 MonIDToBattlePosition(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, u8 monId) {
    u8 clientId;
    s32 slot;
    u8 pos;

    clientId = MonIDToClientID(monId);
    slot = PokemonCon_FindClientMonIndex(pokemonCon, clientId, monId);
    if (slot >= 0) {
        pos = GetClientBattlePosition(mainModule, clientId, slot);
        if (pos != BATTLE_POSITION_NONE) {
            return pos;
        }
    }
    return BATTLE_POSITION_NONE;
}

u8 MonIDToViewPosition(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, u8 monId) {
    u8 pos = MonIDToBattlePosition(mainModule, pokemonCon, monId);

    if (pos != BATTLE_POSITION_MAX) {
        return BattlePositionToViewPosition(mainModule, pos);
    }
    return 0xff;
}

u8 GetClientIDFromMonID(u8 monId) {
    return MonIDToClientID(monId);
}

u8 GetClientIDFromPosition(BattleMainModule *mainModule, u8 pos) {
    return BattlePositionToClientID(mainModule, pos);
}

// How many positions before pos belong to the same client
static inline u8 CountClientPositionBefore(BattleMainModule *mainModule, u8 pos) {
    u8 clientId = BattlePositionToClientID(mainModule, pos);
    u8 count = 0;

    while (pos-- != 0) {
        if (clientId == mainModule->positionClientIds[pos]) {
            count++;
        }
    }
    return count;
}

u8 GetPositionIndexInClient(BattleMainModule *mainModule, u8 pos) {
    return CountClientPositionBefore(mainModule, pos);
}

void GetPositionClientAndIndex(BattleMainModule *mainModule, u8 pos, u8 *clientId, u8 *index) {
    u8 i = pos;
    u8 count;

    *clientId = BattlePositionToClientID(mainModule, pos);
    count = 0;
    while (i-- != 0) {
        if (*clientId == mainModule->positionClientIds[i]) {
            count++;
        }
    }
    *index = count;
}

u8 BattlePositionToViewPosition(BattleMainModule *mainModule, u8 pos) {
    static const u8 sDoubleViewPositions[2][3] = {
        { 3, 5, 0 },
        { 2, 4, 0 },
    };

    static const u8 sTripleViewPositions[2][3] = {
        { 3, 5, 7 },
        { 2, 4, 6 },
    };

    u32 sameSide = TRUE;
    u8 side;
    u32 battleStyle;

    if ((mainModule->playerPosition & 1) != (pos & 1)) {
        sameSide = FALSE;
    }
    side = sameSide;
    battleStyle = mainModule->setup->battleStyle;
    if (battleStyle == BTL_STYLE_SINGLE) {
        u32 result = 0;

        if (side == 0) {
            result = 1;
        }
        return result;
    }
    if (battleStyle == BTL_STYLE_DOUBLE) {
        return sDoubleViewPositions[side][(u8)(pos >> 1)];
    }
    return sTripleViewPositions[side][(u8)(pos >> 1)];
}

u8 ViewPositionToBattlePosition(BattleMainModule *mainModule, u8 index) {
    u8 isEnemy = index & 1;
    u8 playerSide;

    if (mainModule->setup->battleStyle == BTL_STYLE_SINGLE) {
        if (isEnemy) {
            return mainModule->playerPosition == 0 ? 1 : 0;
        }
        return mainModule->playerPosition;
    }
    playerSide = mainModule->playerPosition & 1;
    if (isEnemy) {
        return (playerSide ^ 1) + (index - 3);
    }
    return playerSide + (index - 2);
}

BOOL BattleMain_IsCommMulti(BattleMainModule *mainModule) {
    if (IsMultiMode(mainModule)) {
        u32 battleType = BattleSetup_GetBattleType(mainModule);

        if (battleType != BTL_TYPE_TRAINER && battleType != BTL_TYPE_WILD) {
            return TRUE;
        }
    }
    return FALSE;
}

PokemonParty *GetClientPokemonParty(BattleMainModule *mainModule, u8 clientId) {
    PokemonCon_StoreClientSrcParty(&mainModule->pokemonCons[0], mainModule, clientId, FALSE);
    return PokemonCon_GetSrcParty(&mainModule->pokemonCons[0], clientId);
}

PokemonParty *GetAllyPokemonParty(BattleMainModule *mainModule, u8 clientId) {
    if (IsMultiMode(mainModule)) {
        clientId = (clientId + 2) & 3;
        if (DoesClientExist(mainModule, clientId)) {
            PokemonCon_StoreClientSrcParty(&mainModule->pokemonCons[0], mainModule, clientId, FALSE);
            return PokemonCon_GetSrcParty(&mainModule->pokemonCons[0], clientId);
        }
    }
    return NULL;
}

u8 GetMultiTrainerIndex(BattleMainModule *mainModule, u8 clientId) {
    if (IsMultiMode(mainModule)) {
        return (clientId & 2) ? 1 : 0;
    }
    return 0;
}

u8 GetPlayerMultiTrainerIndex(BattleMainModule *mainModule) {
    return GetMultiTrainerIndex(mainModule, mainModule->playerClientId);
}

u8 GetPlayerClientID(BattleMainModule *mainModule) {
    return mainModule->playerClientId;
}

u8 GetPlayerAllyClientID(BattleMainModule *mainModule) {
    return GetAllyClientID(mainModule, mainModule->playerClientId);
}

u8 GetAllyClientID(BattleMainModule *mainModule, u8 clientId) {
    u8 allyId = (clientId + 2) & 3;

    if (!DoesClientExist(mainModule, allyId)) {
        allyId = BATTLE_CLIENT_NONE;
    }
    return allyId;
}

BOOL IsAllyClientID(u8 clientId1, u8 clientId2) {
    if (clientId1 == clientId2) {
        return TRUE;
    }
    if (clientId1 == (u8)((clientId2 + 2) & 3)) {
        return TRUE;
    }
    return FALSE;
}

u8 GetPlayerOpponentClientID(BattleMainModule *mainModule, u8 other) {
    return GetOpponentClientID(mainModule, mainModule->playerClientId, other);
}

u32 GetOpponentClientID(BattleMainModule *mainModule, u8 clientId, u8 other) {
    u8 oppositeSide = clientId;
    oppositeSide &= 1;
    oppositeSide ^= 1;

    if (other != 0) {
        u8 candidate = oppositeSide + ((other & 1) << 1);
        if (DoesClientExist(mainModule, candidate)) {
            oppositeSide = candidate;
        }
    }
    return oppositeSide;
}

void BattleClient_SubItem(BattleMainModule *mainModule, u8 clientId, u16 item) {
    BattleSetup *setup;

    setup = mainModule->setup;
    if (setup->fieldSituation.recordPlay == 0 && clientId == mainModule->playerClientId) {
        BagSave_SubItem(setup->bag, item, 1, mainModule->heapId);
    }
}

void BattleClient_AddItem(BattleMainModule *mainModule, u8 clientId, u16 item) {
    BattleSetup *setup;

    setup = mainModule->setup;
    if (setup->fieldSituation.recordPlay == 0 && clientId == mainModule->playerClientId) {
        BagSave_AddItem(setup->bag, item, 1, mainModule->heapId);
    }
}

BagSave *GetBagSave(BattleMainModule *mainModule) {
    return mainModule->setup->bag;
}

BagCursor *GetBagCursor(BattleMainModule *mainModule) {
    return mainModule->setup->bagCursor;
}

BOOL IsRecordingEnabled(BattleMainModule *mainModule) {
    BattleSetup *setup = mainModule->setup;

    if (setup->recordBuffer != 0 && setup->fieldSituation.recordPlay == 0) {
        return TRUE;
    }
    return FALSE;
}

u8 IsRecordPlayMode(BattleMainModule *mainModule) {
    return mainModule->setup->fieldSituation.recordPlay;
}

u32 GetStudioMode(BattleMainModule *mainModule) {
    if (mainModule != NULL) {
        return mainModule->setup->studioMode;
    }
    return 0;
}

u32 BattleSetup_GetAlternateFieldVariant(BattleMainModule *mainModule) {
    if (mainModule != NULL) {
        return mainModule->setup->alternateFieldVariant;
    }
    return 0;
}

u8 GetStudioMovieId(BattleMainModule *mainModule) {
    if (mainModule != NULL) {
        return mainModule->setup->studioMovie;
    }
    return 0;
}

u32 IsStudioSkipDisabled(BattleMainModule *mainModule) {
    if (mainModule != NULL) {
        return mainModule->setup->studioSkipDisabled;
    }
    return 0;
}

void SetRecordPlayQuit(BattleMainModule *mainModule) {
    mainModule->setup->recordPlayQuit = 1;
}

u32 GetScriptedRulesOutcome(BattleMainModule *mainModule) {
    if (mainModule != NULL) {
        return BattleServerFlow_GetScriptedRulesOutcome(BattleServer_GetFlow(mainModule->server));
    }
    return 0;
}

u32 ReturnZero(BattleMainModule *mainModule, u32 flag) {
    return 0;
}

void BattleMain_StoreSlotNthResult(BattleMainModule *mainModule, u8 pos) {
    if (mainModule->setup->capturedSlot == BATTLE_SLOT_NONE) {
        mainModule->setup->capturedSlot = CountClientPositionBefore(mainModule, pos);
    }
}

void SetBattleResult(BattleMainModule *mainModule, u32 result) {
    if (mainModule->result == BATTLE_RESULT_NOT_SET) {
        mainModule->result = result;
    }
}

u32 GetBattleResult(BattleMainModule *mainModule) {
    return BattleMain_DetermineResult(mainModule);
}

void SetCommandCheckError(BattleMainModule *mainModule) {
    mainModule->setup->commandCheckError = 1;
}

u32 FixPrizeMoney(BattleMainModule *mainModule) {
    if (!mainModule->prizeMoneyFixed) {
        if (mainModule->moneyDoubled) {
            mainModule->prizeMoney *= 2;
        }
        mainModule->prizeMoney = PassPower_ApplyPrizeMoney(mainModule->prizeMoney);
        mainModule->prizeMoneyFixed = 1;
    }
    return mainModule->prizeMoney;
}

void AddBonusMoney(BattleMainModule *mainModule, u32 money) {
    if (!mainModule->prizeMoneyFixed) {
        mainModule->money += money;
        if (mainModule->money > 99999) {
            mainModule->money = 99999;
        }
    }
}

u32 GetBonusMoney(BattleMainModule *mainModule) {
    u32 money = mainModule->money;

    if (mainModule->moneyDoubled) {
        money *= 2;
        if (money > 99999) {
            money = 99999;
        }
    }
    return money;
}

void SetMoneyDoubled(BattleMainModule *mainModule) {
    mainModule->moneyDoubled = 1;
}

u32 CalculationLossMoney(BattleMainModule *mainModule) {
    u32 loss = 0;
    u32 cash;

    if (!mainModule->lossMoneyCalculated) {
        if (mainModule->setup->battleType <= BTL_TYPE_TRAINER) {
            cash = getCash(getTrainerCardDataBlkAddress(mainModule->setup->gameData));
            loss = BattleCalculation_GetLostMoney(
                mainModule->setup->badgeCount, GetClientParty(&mainModule->pokemonCons[1], mainModule->playerClientId));
            if (loss > cash) {
                loss = cash;
            }
            mainModule->lossMoney = loss;
        }
        mainModule->lossMoneyCalculated = 1;
    }
    return loss;
}

void SkipExitBGMFadeOut(BattleMainModule *mainModule) {
    mainModule->skipExitBgmFadeOut = 1;
}

void ChangeFriendshipWhenFainted(BattleMainModule *mainModule, BattleMon *mon, BOOL reason) {
    if (mainModule->setup->battleType <= BTL_TYPE_TRAINER && mainModule->setup->fieldSituation.recordPlay == 0) {
        ChangeFriendship(mainModule, mon, reason ? FRIENDSHIP_REASON_FAINT_LEVEL_GAP : FRIENDSHIP_REASON_FAINT);
    }
}

void ChangeFriendship(BattleMainModule *mainModule, BattleMon *mon, u32 reason) {
    u8 monId;
    const BattleMon *serverMon;
    const BattleMon *clientMon;
    PartyPkm *src1;
    PartyPkm *src2;
    const BattleFieldSituation *field;

    monId = GetMonID(mon);
    serverMon = GetPokemonParamConst(&mainModule->pokemonCons[1], monId);
    clientMon = GetPokemonParamConst(&mainModule->pokemonCons[0], monId);
    src1 = GetSrcData(serverMon);
    src2 = GetSrcData(clientMon);
    field = GetFieldEffectData(mainModule);
    FriendshipManagerCalculation(src1, reason, field->env.zoneId, HEAPID_TAIL(mainModule->heapId));
    FriendshipManagerCalculation(src2, reason, field->env.zoneId, HEAPID_TAIL(mainModule->heapId));
}

void SyncServerMonMoves(BattleMainModule *mainModule, u8 monId) {
    BattleMon *mon = GetPokemonParam(&mainModule->pokemonCons[1], monId);

    BattleMon_CopyMoves(GetPokemonParam(&mainModule->pokemonCons[0], monId), mon);
}

BattleMon *GetIllusionDisguise(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, BattleMon *mon) {
    u8 clientId;
    PartyPkm *disguise;
    BattleParty *party;
    u32 count;
    u32 i;
    BattleMon *member;

    if (IsIllusionEnabled(mon)) {
        clientId = GetClientIDFromMonID(GetMonID(mon));
        disguise = BattleMon_GetViewSrcData(mon);
        party = GetClientParty(pokemonCon, clientId);
        count = GetNumberMonsInParty(party);
        for (i = 0; i < count; i++) {
            member = GetBattleMonFromParty(party, i);
            if (GetSrcData(member) == disguise) {
                return member;
            }
        }
    }
    return mon;
}

void PokemonCon_Init(BattlePokemonCon *pokemonCon, BattleMainModule *mainModule, u32 forServer) {
    u32 i;

    pokemonCon->mainModule = mainModule;
    pokemonCon->forServer = forServer;
    for (i = 0; i < 4; i++) {
        BattleParty_Clear(&pokemonCon->parties[i]);
    }
    for (i = 0; i < 24; i++) {
        pokemonCon->mons[i] = NULL;
    }
    for (i = 0; i < 4; i++) {
        pokemonCon->srcParties[i] = NULL;
    }
}

void PokemonCon_Clear(BattlePokemonCon *pokemonCon) {
    u32 i;

    for (i = 0; i < 24; i++) {
        if (pokemonCon->mons[i] != NULL) {
            BattleMon_Delete(pokemonCon->mons[i]);
            pokemonCon->mons[i] = NULL;
        }
    }
    for (i = 0; i < 4; i++) {
        BattleParty_Clear(&pokemonCon->parties[i]);
    }
}

void PokemonCon_CreateClientParty(BattlePokemonCon *pokemonCon, BattleMainModule *mainModule, u8 clientId) {
    PokemonParty *srcParty;
    BattleParty *battleParty;
    u32 count;
    u8 monId;
    s32 i;
    s32 eligible;
    BattleMon *mon;
    PokemonParty *party;
    u8 partyCount;
    u8 k;
    u16 species;
    PartyPkm *pkm;
    u8 firstMonId;

    srcParty = GetClientSrcParty(mainModule, clientId, pokemonCon->forServer);
    battleParty = &pokemonCon->parties[clientId];
    count = PokemonParty_GetPkmCount(srcParty);
    firstMonId = sClientFirstMonIds[clientId];
    pokemonCon->srcParties[clientId] = srcParty;
    for (monId = firstMonId, i = 0; i < count; i++) {
        pkm = PokemonParty_GetPkm(srcParty, i);
        pokemonCon->mons[monId] = BattleMon_Create(pkm, monId, HEAPID_BATTLE);
        AddBattleMonToParty(battleParty, pokemonCon->mons[monId]);
        monId++;
    }
    eligible = GetPartyPkmnEligibleForBattle(srcParty);
    if (eligible > 0) {
        for (monId = firstMonId, i = 0; i < eligible; monId++) {
            if (GetBattleMonStat(pokemonCon->mons[monId], BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_ILLUSION) {
                SetIllusionDisguise(pokemonCon->mons[monId], PokemonParty_GetPkm(srcParty, eligible));
            }
            i++;
        }
    }
    if (BattleSetup_GetBattleType(mainModule) == BTL_TYPE_WILD && clientId == 1) {
        for (i = 0; i < count; firstMonId++) {
            mon = pokemonCon->mons[firstMonId];
            if (GetBattleMonSpecies(mon) == SPECIES_ZOROARK &&
                GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_ILLUSION) {
                party = GetClientSrcParty(mainModule, 0, pokemonCon->forServer);
                species = 0;
                partyCount = PokemonParty_GetPkmCount(party);
                for (k = 0; k < partyCount; k++) {
                    u16 partySpecies = PokemonParty_GetParam(PokemonParty_GetPkm(party, k), PKM_PARAM_SPECIES, NULL);

                    if (partySpecies == SPECIES_RAIKOU) {
                        species = SPECIES_ENTEI;
                        break;
                    }
                    if (partySpecies == SPECIES_ENTEI) {
                        species = SPECIES_SUICUNE;
                        break;
                    }
                    if (partySpecies == SPECIES_SUICUNE) {
                        species = SPECIES_RAIKOU;
                        break;
                    }
                }
                if (species != 0) {
                    if (mainModule->wildIllusionPkm == NULL) {
                        mainModule->wildIllusionPkm = PokemonParty_NewTempPkm(
                            species, GetBattleMonStat(mon, BATTLEMON_LEVEL), 0, mainModule->heapId);
                    }
                    SetIllusionDisguise(mon, mainModule->wildIllusionPkm);
                }
            }
            i++;
        }
    }
    BattleParty_MoveFaintedToEnd(battleParty);
}

s32 GetPartyPkmnEligibleForBattle(PokemonParty *party) {
    s32 index;
    PartyPkm *pkm;

    for (index = PokemonParty_GetPkmCount(party) - 1; index >= 0; index--) {
        pkm = PokemonParty_GetPkm(party, index);
        if (PokemonParty_GetParam(pkm, (PkmField)PKM_PARAM_IS_EGG, NULL) == 0 &&
            PokemonParty_GetParam(pkm, (PkmField)PKM_PARAM_HP, NULL) != 0) {
            return index;
        }
    }
    return -1;
}

void PokemonCon_FreeMons(BattlePokemonCon *pokemonCon) {
    u32 i;

    for (i = 0; i < 24; i++) {
        if (pokemonCon->mons[i] != NULL) {
            BattleMon_Delete(pokemonCon->mons[i]);
            pokemonCon->mons[i] = NULL;
        }
    }
}

void PokemonCon_StoreClientSrcParty(BattlePokemonCon *pokemonCon, BattleMainModule *mainModule, u8 clientId,
                                    BOOL keepBaseForm) {
    PokemonParty *srcParty;
    BattleParty *party;
    u32 count;
    u8 disguiseSlots[6];
    u32 i;
    u32 j;
    BattleMon *mon;
    PartyPkm *disguise;
    PartyPkm *pkm;

    srcParty = PokemonCon_GetSrcParty(pokemonCon, clientId);
    party = GetPartyData(pokemonCon, clientId);
    count = PokemonParty_GetPkmCount(srcParty);
    PokemonParty_Init(mainModule->tempParty);
    for (i = 0; i < PARTY_SIZE; i++) {
        disguiseSlots[i] = BATTLE_SLOT_NONE;
    }
    for (i = 0; i < count; i++) {
        mon = BattleParty_GetMon(party, i);
        BattleMon_WriteToSrc(mon, keepBaseForm);
        PokemonParty_AddPkm(mainModule->tempParty, GetSrcData(mon));
        if (IsIllusionEnabled(mon)) {
            disguise = BattleMon_GetViewSrcData(mon);
            for (j = 0; j < count; j++) {
                if (disguise == GetSrcData(BattleParty_GetMon(party, j))) {
                    disguiseSlots[i] = j;
                    break;
                }
            }
        }
    }
    PokemonParty_Copy(mainModule->tempParty, srcParty);
    for (i = 0; i < count; i++) {
        pkm = PokemonParty_GetPkm(srcParty, i);
        mon = BattleParty_GetMon(party, i);
        BattleMon_SetSrcData(mon, pkm);
        if (disguiseSlots[i] != BATTLE_SLOT_NONE) {
            SetIllusionDisguise(mon, PokemonParty_GetPkm(srcParty, disguiseSlots[i]));
        }
    }
}

void PokemonCon_StoreClientSrcPartyInOrder(BattlePokemonCon *pokemonCon, BattleMainModule *mainModule, u8 clientId) {
    PokemonParty *srcParty;
    BattleParty *party;
    u32 count;
    u32 firstMonId;
    u32 i;
    u32 j;
    BattleMon *mon;

    srcParty = PokemonCon_GetSrcParty(pokemonCon, clientId);
    party = GetPartyData(pokemonCon, clientId);
    count = PokemonParty_GetPkmCount(srcParty);
    PokemonParty_Init(mainModule->tempParty);
    firstMonId = sClientFirstMonIds[clientId];
    for (i = 0; i < count; i++) {
        for (j = 0; j < count; j++) {
            mon = BattleParty_GetMon(party, j);
            if (firstMonId + i == GetMonID(mon)) {
                BattleMon_WriteToSrc(mon, TRUE);
                PokemonParty_AddPkm(mainModule->tempParty, GetSrcData(mon));
                if (BattleMon_HasAppeared(mon)) {
                    mainModule->setup->appeared[i] = 1;
                }
                break;
            }
        }
    }
    PokemonParty_Copy(mainModule->tempParty, srcParty);
}

PokemonParty *PokemonCon_GetSrcParty(BattlePokemonCon *pokemonCon, u8 clientId) {
    return pokemonCon->srcParties[clientId];
}

s32 PokemonCon_FindClientMonIndex(BattlePokemonCon *pokemonCon, u8 clientId, u8 monId) {
    BattleParty *parties = pokemonCon->parties;
    u32 count = GetNumberMonsInParty(&parties[clientId]);
    u32 i;

    for (i = 0; i < count; i++) {
        if (monId == GetMonID(GetBattleMonFromParty(&parties[clientId], i))) {
            return i;
        }
    }
    return -1;
}

BattleMon *PokemonCon_GetPositionMon(BattlePokemonCon *pokemonCon, u8 pos) {
    return PokemonCon_GetPositionMonInner(pokemonCon, pos);
}

BattleMon *PokemonCon_GetPositionMonInner(const BattlePokemonCon *pokemonCon, u8 pos) {
    u8 i = pos;
    u8 clientId;
    u8 index;
    const BattleParty *parties;
    BattleMainModule *mainModule = pokemonCon->mainModule;

    clientId = BattlePositionToClientID(mainModule, pos);
    index = 0;
    while (i-- != 0) {
        if (clientId == mainModule->positionClientIds[i]) {
            index++;
        }
    }
    parties = pokemonCon->parties;
    if (index < GetNumberMonsInParty(&parties[clientId])) {
        return GetBattleMonFromParty(&parties[clientId], index);
    }
    return NULL;
}

BattleMon *PokemonCon_GetClientPartyMon(BattlePokemonCon *pokemonCon, u8 clientId, u8 index) {
    return BattleParty_GetMon(&pokemonCon->parties[clientId], index);
}

BattleMon *GetClientMonData(BattlePokemonCon *pokemonCon, u8 clientId, u8 monId) {
    return GetBattleMonFromParty(&pokemonCon->parties[clientId], monId);
}

BattleMon *GetPokemonParam(BattlePokemonCon *pokemonCon, u8 monId) {
    return pokemonCon->mons[monId];
}

const BattleMon *GetPokemonParamConst(const BattlePokemonCon *pokemonCon, u8 monId) {
    return pokemonCon->mons[monId];
}

BOOL GetViewPositionChatter(BattleMainModule *mainModule, u32 index, ChatotVoice **out) {
    u8 clientId = GetClientIDFromPosition(mainModule, ViewPositionToBattlePosition(mainModule, index));

    if (mainModule->chatters[clientId] != NULL) {
        *out = mainModule->chatters[clientId];
        return TRUE;
    }
    return FALSE;
}

u8 GetClientChatterEffect(BattleMainModule *mainModule, u8 clientId) {
    if (!IsRecordPlayMode(mainModule)) {
        if (mainModule->chatters[clientId] != NULL && doesChatotExist(mainModule->chatters[clientId])) {
            return ChatotVoice_GetChatterEffect(mainModule->chatters[clientId]);
        }
        return 0;
    }
    return mainModule->setup->chatterEffects[clientId];
}

u8 GetClientBattlerCount(BattleMainModule *mainModule, u8 clientId) {
    return CalculationClientBattlerCount(mainModule, clientId);
}

u8 GetClientBenchStart(BattleMainModule *mainModule, u8 clientId) {
    u8 count = CalculationClientBattlerCount(mainModule, clientId);

    if (BattleSetup_GetBattleStyle(mainModule) == BTL_STYLE_ROTATION) {
        count += 2;
    }
    return count;
}

const AdjacentOpponentData *GetAdjacentOpponentData(u8 pos) {
    static const AdjacentOpponentData sAdjacentOpponentData[BATTLE_POSITION_MAX] = {
        { 2, 2, { 5, 3, 6 }, { 0, 2, 6 } }, { 2, 2, { 4, 2, 6 }, { 1, 3, 6 } }, { 3, 3, { 1, 3, 5 }, { 0, 2, 4 } },
        { 3, 3, { 0, 2, 4 }, { 1, 3, 5 } }, { 2, 2, { 1, 3, 6 }, { 4, 2, 6 } }, { 2, 2, { 0, 2, 6 }, { 5, 3, 6 } },
    };

    return &sAdjacentOpponentData[pos];
}

BOOL IsTripleCenterPosition(u8 pos) {
    switch (pos) {
    case 2:
    case 3:
        return TRUE;
    default:
        return FALSE;
    }
}

BOOL GetNonAdjacentOpponentPosition(u8 pos, u8 *out) {
    if (!IsTripleCenterPosition(pos)) {
        *out = GetOpposingPositionForStyle(BTL_STYLE_TRIPLE, pos, pos >> 1);
        return TRUE;
    }
    return FALSE;
}

BOOL IsAllyMonID(u8 monId1, u8 monId2) {
    return GetSideFromMonID(monId1) == GetSideFromMonID(monId2);
}

u8 GetSideFromMonID(u8 monId) {
    BattleSide side = monId < 12 ? BATTLE_SIDE_1ST : BATTLE_SIDE_2ND;
    return side;
}

// Public function name from swan.
u8 GetSideFromOpposingMonID(u8 monId) {
    return GetOpposingSide(GetSideFromMonID(monId));
}

u8 GetOpposingSide(u8 side) {
    return side == 0;
}

BOOL IsAdjacentOpponent(u8 position1, u8 pos2) {
    const AdjacentOpponentData *data;
    u32 i;

    data = GetAdjacentOpponentData(position1);
    for (i = 0; i < data->count1; i++) {
        if (pos2 == data->list1[i]) {
            return TRUE;
        }
    }
    for (i = 0; i < data->count2; i++) {
        if (pos2 == data->list2[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

u8 GetRotationInSlot(u32 pos) {
    switch (pos) {
    case 2:
        return 1;
    case 3:
        return 2;
    default:
        return 0;
    }
}

u32 GetRotationOutSlot(u32 pos) {
    switch (pos) {
    case 2:
        return 2;
    case 3:
        return 1;
    default:
        return 0;
    }
}

u8 GetPositionSide(u8 pos) {
    return pos & 1;
}

BattleParty *GetPartyData(BattlePokemonCon *pokemonCon, u32 clientId) {
    return &pokemonCon->parties[clientId];
}

BattleParty *GetClientParty(BattlePokemonCon *pokemonCon, u32 clientId) {
    return &pokemonCon->parties[clientId];
}

u32 GetServerTurnCount(BattleMainModule *mainModule) {
    if (mainModule->server != NULL) {
        return GetTurnCounter(BattleServer_GetFlow(mainModule->server));
    }
    return 0;
}

u8 PokemonCon_GetClientAliveCount(BattlePokemonCon *pokemonCon, u8 clientId) {
    return GetAlivePartyCount(GetClientParty(pokemonCon, clientId));
}

void AddClientShooterEnergy(BattleMainModule *mainModule, u8 clientId, u8 value) {
    if (mainModule->isServer != 0 && DoesClientExist(mainModule, clientId) && mainModule->clients[clientId] != NULL) {
        BattleClient_AddShooterEnergy(mainModule->clients[clientId], value);
    }
}

void BattleParty_Clear(BattleParty *party) {
    s32 i;

    party->count = 0;
    for (i = 0; i < 6; i++) {
        party->mons[i] = NULL;
    }
}

void AddBattleMonToParty(BattleParty *party, BattleMon *mon) {
    party->mons[party->count++] = mon;
}

void BattleParty_MoveFaintedToEnd(BattleParty *party) {
    u32 i;
    u32 processed;

    processed = 0;
    i = 0;
    for (; processed < party->count; processed++) {
        if (CanPokemonBattle(party->mons[i])) {
            i++;
        } else {
            BattleParty_MoveToEnd(party, i);
        }
    }
}

u8 GetNumberMonsInParty(const BattleParty *party) {
    return party->count;
}

u8 GetAlivePartyCount(BattleParty *party) {
    s32 i;
    s32 count;

    i = 0;
    count = 0;
    for (; i < party->count; i++) {
        if (CanPokemonBattle(party->mons[i])) {
            count++;
        }
    }
    return count;
}

u8 BattleParty_CountAliveFrom(BattleParty *party, s32 index) {
    s32 i;
    u32 count;

    count = 0;
    for (i = index; i < party->count; i++) {
        if (CanPokemonBattle(party->mons[i])) {
            count++;
        }
    }
    return count;
}

BattleMon *BattleParty_GetMon(BattleParty *party, u8 index) {
    if (index < party->count) {
        return party->mons[index];
    }
    return NULL;
}

BattleMon *GetBattleMonFromParty(const BattleParty *party, u8 index) {
    if (index < party->count) {
        return party->mons[index];
    }
    return 0;
}

void BattleParty_Swap(BattleParty *party, u32 first, u32 second) {
    BattleMon *mon;

    mon = party->mons[first];
    party->mons[first] = party->mons[second];
    party->mons[second] = mon;
}

void BattleParty_MoveToEnd(BattleParty *party, u8 index) {
    BattleMon *mon;

    mon = party->mons[index];
    for (; index < party->count - 1; index++) {
        party->mons[index] = party->mons[index + 1];
    }
    party->mons[index] = mon;
}

void BattleParty_Rotate(BattleParty *party, u32 pos, BattleMon **oldOut, BattleMon **newOut) {
    BattleMon *first;
    BattleMon *next;
    BattleMon *other;
    u32 index1;
    u32 index2;

    if (pos != 0 && pos != 1) {
        first = party->mons[0];
        index1 = GetRotationInSlot(pos);
        index2 = GetRotationOutSlot(pos);
        next = party->mons[index1];
        party->mons[0] = next;
        other = party->mons[index2];
        party->mons[index1] = other;
        party->mons[index2] = first;
        if (oldOut != NULL) {
            *oldOut = first;
        }
        if (newOut != NULL) {
            *newOut = party->mons[0];
        }
    }
}

s32 FindPartyMon(const BattleParty *party, BattleMon *mon) {
    s32 i;

    for (i = 0; i < party->count; i++) {
        if (party->mons[i] == mon) {
            return i;
        }
    }
    return -1;
}

s32 BattleParty_FindMonID(const BattleParty *party, u32 monId) {
    s32 i;

    for (i = 0; i < party->count; i++) {
        if (GetMonID(party->mons[i]) == monId) {
            return i;
        }
    }
    return -1;
}

BattleMon *BattleParty_GetFirstAlive(const BattleParty *party) {
    s32 i;

    for (i = 0; i < party->count; i++) {
        if (CanPokemonBattle(party->mons[i])) {
            return party->mons[i];
        }
    }
    return NULL;
}

void UpdatePartyIllusionDisguises(BattleMainModule *mainModule, BattleParty *party, u8 clientId) {
    s32 last;
    s32 i;
    BattleMon *mon;

    for (last = party->count - 1; last > 0; last--) {
        if (CanPokemonBattle(party->mons[last])) {
            break;
        }
    }
    if (BattleSetup_GetBattleStyle(mainModule) != BTL_STYLE_ROTATION) {
        i = GetClientPositionCount(mainModule, clientId);
    } else {
        i = 3;
    }
    for (; i < party->count; i++) {
        mon = party->mons[i];
        if (GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_ILLUSION) {
            if (i < last) {
                SetIllusionDisguise(mon, GetSrcData(party->mons[last]));
            } else if (BattleMon_GetViewSrcData(mon) != mainModule->wildIllusionPkm) {
                BattleMon_ResetIllusion(mon);
            }
        }
    }
    for (i = 0; i < party->count; i++) {
        IsIllusionEnabled(party->mons[i]);
    }
}

void BattleMain_InitTrainers(BattleMainModule *mainModule) {
    u32 i;

    for (i = 0; i < 4; i++) {
        mainModule->trainers[i].playerInfo = NULL;
        mainModule->trainers[i].trainerId = 0;
        mainModule->trainers[i].aiFlags = 0;
    }
    for (i = 0; i < 4; i++) {
        mainModule->chatters[i] = NULL;
    }
}

void BattleMain_FreeTrainers(BattleMainModule *mainModule) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (mainModule->trainers[i].playerInfo != NULL) {
            GFL_HeapFree(mainModule->trainers[i].playerInfo);
            mainModule->trainers[i].playerInfo = NULL;
        }
        if (mainModule->trainers[i].name != NULL) {
            GFL_HeapFree(mainModule->trainers[i].name);
            mainModule->trainers[i].name = NULL;
        }
    }
    for (i = 0; i < 4; i++) {
        if (mainModule->chatters[i] != NULL) {
            GFL_HeapFree(mainModule->chatters[i]);
            mainModule->chatters[i] = NULL;
        }
    }
}

void TrainerData_SetFromPlayer(BattleTrainerData *trainer, HeapID heapId, PlayerInfo *src) {
    u16 trainerClass;
    u8 version;

    trainer->playerInfo = PlayerInfo_Create(heapId);
    PlayerInfo_Copy(src, trainer->playerInfo);
    trainerClass = 0;
    trainer->trainerId = 0;
    version = PlayerInfo_GetVersion(src);
    if (version == VERSION_WHITE2 || version == VERSION_BLACK2) {
        if (getTrainerGender(trainer->playerInfo)) {
            trainerClass = 1;
        }
        trainer->trainerClass = trainerClass;
    } else {
        trainer->trainerClass = getTrainerGender(trainer->playerInfo) == 0 ? 0xb6 : 0xb7;
    }
    trainer->name = copyTrainerNameToNewStringBuffer(trainer->playerInfo->name, HEAPID_BATTLE);
    EasyChatData_Clear(&trainer->windowWords);
    EasyChatData_Clear(&trainer->loseWords);
}

void TrainerData_SetFromSetup(BattleTrainerData *trainer, const BattleSetupTrainer *src) {
    u32 i;

    trainer->playerInfo = NULL;
    if (src != NULL) {
        trainer->trainerId = src->trainerId;
        trainer->trainerClass = src->trainerClass;
        trainer->name = GFL_StringBufClone(src->name, HEAPID_BATTLE);
        trainer->aiFlags = src->aiFlags;
        MI_CpuCopy8(src->items, trainer->items, sizeof(trainer->items));
        EasyChatData_Copy(&trainer->windowWords, &src->windowWords);
        EasyChatData_Copy(&trainer->loseWords, &src->loseWords);
    } else {
        trainer->trainerId = 0;
        trainer->trainerClass = 0;
        trainer->name = NULL;
        for (i = 0; i < 4; i++) {
            trainer->items[i] = 0;
        }
        EasyChatData_Clear(&trainer->windowWords);
        EasyChatData_Clear(&trainer->loseWords);
    }
}

void TrainerData_SetFromComm(BattleTrainerData *trainer, const BattleCommTrainerData *src) {
    u32 i;

    trainer->playerInfo = NULL;
    if (src != NULL) {
        trainer->trainerId = src->trainerId;
        trainer->trainerClass = src->trainerClass;
        trainer->name = GFL_StringBufCreate(0x20, HEAPID_BATTLE);
        GFL_StringBufCopyString(trainer->name, src->name, src->nameLength + 1);
        trainer->aiFlags = src->aiFlags;
        MI_CpuCopy8(src->items, trainer->items, sizeof(trainer->items));
        EasyChatData_Copy(&trainer->windowWords, &src->windowWords);
        EasyChatData_Copy(&trainer->loseWords, &src->loseWords);
    } else {
        trainer->trainerId = 0;
        trainer->trainerClass = 0;
        trainer->name = NULL;
        for (i = 0; i < 4; i++) {
            trainer->items[i] = 0;
        }
        EasyChatData_Clear(&trainer->windowWords);
        EasyChatData_Clear(&trainer->loseWords);
    }
}

BOOL IsClientNPCTrainer(BattleMainModule *mainModule, u8 clientId) {
    if (mainModule->trainers[clientId].playerInfo == NULL) {
        return TRUE;
    }
    return FALSE;
}

u16 GetClientTrainerItem(BattleMainModule *mainModule, u8 clientId, u8 index) {
    if (IsClientNPCTrainer(mainModule, clientId)) {
        BattleTrainerData *trainer = &mainModule->trainers[clientId];

        if (index < 4) {
            return trainer->items[index];
        }
    }
    return 0;
}

StringBuf *GetClientTrainerName(BattleMainModule *mainModule, u8 clientId, u32 *trainerClass) {
    *trainerClass = mainModule->trainers[clientId].trainerClass;
    return mainModule->trainers[clientId].name;
}

u32 GetClientAIFlags(BattleMainModule *mainModule, u8 clientId) {
    if (BattleSetup_GetBattleType(mainModule) == BTL_TYPE_WILD) {
        if (BattleSetup_IsBattleType(mainModule, BATTLE_SETUP_FLAG_ROAMING)) {
            return 0x800;
        }
        if (BattleSetup_GetBattleStyle(mainModule) == BTL_STYLE_DOUBLE) {
            return 0x80;
        }
    } else if (IsClientNPCTrainer(mainModule, clientId)) {
        return mainModule->trainers[clientId].aiFlags;
    }
    return 0;
}

u16 GetClientTrainerID(BattleMainModule *mainModule, u8 clientId) {
    if (IsClientNPCTrainer(mainModule, clientId)) {
        return mainModule->trainers[clientId].trainerId;
    }
    return 0;
}

u32 GetClientTrainerClass(BattleMainModule *mainModule, u8 clientId) {
    return mainModule->trainers[clientId].trainerClass;
}

EasyChatData *GetClientTrainerMessage(BattleMainModule *mainModule, u8 clientId, u32 which) {
    if (BattleSetup_GetBattleType(mainModule) == BTL_TYPE_FACILITY && IsClientNPCTrainer(mainModule, clientId)) {
        if (which == 1) {
            return &mainModule->trainers[clientId].loseWords;
        }
        return &mainModule->trainers[clientId].windowWords;
    }
    return NULL;
}

PlayerInfo *GetClientPlayerInfo(BattleMainModule *mainModule, u8 clientId) {
    if (IsClientNPCTrainer(mainModule, clientId)) {
        return NULL;
    }
    return mainModule->trainers[clientId].playerInfo;
}

PlayerInfo *GetCommSupporterInfo(BattleMainModule *mainModule) {
    return CommPlayerSupport_GetSupporter(mainModule->setup->commSupport);
}

BattleField *GetBattleField(BattleMainModule *mainModule) {
    return mainModule->field;
}

void BattleMain_CreateSrcParties(BattleMainModule *mainModule) {
    u32 i;

    for (i = 0; i < 4; i++) {
        mainModule->clientSrcParties[i] = PokemonParty_Create(HEAPID_BATTLE);
        mainModule->serverSrcParties[i] = PokemonParty_Create(HEAPID_BATTLE);
    }
    mainModule->tempParty = PokemonParty_Create(HEAPID_BATTLE);
}

void BattleMain_FreeSrcParties(BattleMainModule *mainModule) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (mainModule->clientSrcParties[i] != NULL) {
            GFL_HeapFree(mainModule->clientSrcParties[i]);
            mainModule->clientSrcParties[i] = NULL;
        }
        if (mainModule->serverSrcParties[i] != NULL) {
            GFL_HeapFree(mainModule->serverSrcParties[i]);
            mainModule->serverSrcParties[i] = NULL;
        }
    }
    if (mainModule->tempParty != NULL) {
        GFL_HeapFree(mainModule->tempParty);
        mainModule->tempParty = NULL;
    }
}

void SetClientSrcParty(BattleMainModule *mainModule, u8 clientId, const PokemonParty *party) {
    if (mainModule->clientSrcParties[clientId] != NULL) {
        PokemonParty_Init(mainModule->clientSrcParties[clientId]);
        PokemonParty_Init(mainModule->serverSrcParties[clientId]);
        PokemonParty_Copy(party, mainModule->clientSrcParties[clientId]);
        PokemonParty_Copy(party, mainModule->serverSrcParties[clientId]);
        if (PokemonParty_GetPkmCount(mainModule->serverSrcParties[clientId]) != 0) {
            PokemonParty_GetPkm(mainModule->serverSrcParties[clientId], 0);
        }
    }
}

PokemonParty *GetClientSrcParty(BattleMainModule *mainModule, u8 clientId, u32 forServer) {
    if (forServer) {
        if (PokemonParty_GetPkmCount(mainModule->serverSrcParties[clientId]) != 0) {
            PokemonParty_GetPkm(mainModule->serverSrcParties[clientId], 0);
        }
        return mainModule->serverSrcParties[clientId];
    }
    return mainModule->clientSrcParties[clientId];
}

u32 BattleSetup_IsBattleType(BattleMainModule *mainModule, u32 flag) {
    return BattleSetup_CheckFlag(mainModule->setup, flag);
}

void IncRecord(BattleMainModule *mainModule, u32 record) {
    BattleSetup *setup = mainModule->setup;

    if (setup->fieldSituation.recordPlay == 0) {
        RecordAddOne(setup->records, record);
    }
}

void AddRecord(BattleMainModule *mainModule, u32 record, u32 value) {
    BattleSetup *setup = mainModule->setup;

    if (setup->fieldSituation.recordPlay == 0) {
        RecordAdd(setup->records, record, value);
    }
}

u8 *GetShooterSettings(BattleMainModule *mainModule) {
    return mainModule->setup->shooterSettings.disabledItems;
}

BOOL IsShooterEnabled(BattleMainModule *mainModule) {
    BOOL result = FALSE;

    switch (BattleMain_IsCommCompetitor(mainModule->setup)) {
    case TRUE:
        if (mainModule->setup->shooterSettings.launcher != 0) {
            result = TRUE;
        }
        break;
    }
    return result;
}

BOOL IsBagEnabled(BattleMainModule *mainModule) {
    if (!mainModule->setup->bagDisabled) {
        if (BattleMain_IsCommCompetitor(mainModule->setup) == 1) {
            return IsShooterEnabled(mainModule);
        }
        switch (BattleSetup_GetBattleType(mainModule)) {
        case BTL_TYPE_WILD:
        case BTL_TYPE_TRAINER:
            return TRUE;
        default:
            return FALSE;
        }
    }
    return FALSE;
}

void NotifyMonLevelUp(BattleMainModule *mainModule, BattleMon *mon) {
    ChangeFriendship(mainModule, mon, FRIENDSHIP_REASON_LEVEL_UP);
    BattleServer_SendNicknameBeacon(mainModule->server, mon);
}

void ChangeFriendshipByItem(BattleMainModule *mainModule, BattleMon *mon, u16 item) {
    u8 monId;
    const BattleMon *serverMon;
    const BattleMon *clientMon;
    PartyPkm *src1;
    PartyPkm *src2;
    const BattleFieldSituation *field;

    monId = GetMonID(mon);
    serverMon = GetPokemonParamConst(&mainModule->pokemonCons[1], monId);
    clientMon = GetPokemonParamConst(&mainModule->pokemonCons[0], monId);
    src1 = GetSrcData(serverMon);
    src2 = GetSrcData(clientMon);
    field = GetFieldEffectData(mainModule);
    FriendshipManagerCalculationItem(src1, item, field->env.zoneId, HEAPID_TAIL(mainModule->heapId));
    FriendshipManagerCalculationItem(src2, item, field->env.zoneId, HEAPID_TAIL(mainModule->heapId));
}

void NotifyMonCaught(BattleMainModule *mainModule, BattleMon *mon) {
    if (mainModule->server != NULL) {
        BattleServer_NotifyCapture(mainModule->server, mon);
    }
}

void BattleMain_StorePartiesToSetup(BattleMainModule *mainModule) {
    PokemonParty *party;
    u32 count;
    u32 i;
    PartyPkm *original;
    PartyPkm *pkm;
    u16 item;
    u8 clientId;
    u32 j;
    u32 index;
    u32 k;
    BattleParty *battleParty;
    u32 monCount;
    u32 hp;
    u32 maxHP;
    u8 firstMonId;
    u8 slot;
    BattleMon *mon;

    if (mainModule->setup->fieldSituation.recordPlay != 0 || GetStudioMode(mainModule) != BTL_STUDIO_MODE_NONE) {
        return;
    }
    if (mainModule->setup->battleType <= BTL_TYPE_TRAINER) {
        PokemonCon_StoreClientSrcPartyInOrder(&mainModule->pokemonCons[1], mainModule, mainModule->playerClientId);
        party = PokemonCon_GetSrcParty(&mainModule->pokemonCons[1], mainModule->playerClientId);
        if (mainModule->setup->battleType == BTL_TYPE_TRAINER &&
            BattleCalculation_IsBossTrainerClass(GetClientTrainerClass(mainModule, 1))) {
            FriendshipManagerCalculationParty(party, GetFieldEffectData(mainModule)->env.zoneId,
                                              HEAPID_TAIL(mainModule->heapId));
        }
        if (mainModule->setup->battleType == BTL_TYPE_TRAINER) {
            count = PokemonParty_GetPkmCount(party);
            for (i = 0; i < count; i++) {
                original = PokemonParty_GetPkm(mainModule->setup->party[0], i);
                pkm = PokemonParty_GetPkm(party, i);
                item = PokemonParty_GetParam(original, PKM_PARAM_ITEM, NULL);
                if (ItemGetParam(item, 0x10) == 0) {
                    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, item);
                } else if (item != PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL)) {
                    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, 0);
                }
            }
        }
        PokemonParty_Copy(party, mainModule->setup->party[0]);
        for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
            PokemonParty_GetPkm(party, i);
        }
    }
    if (mainModule->setup->battleType == BTL_TYPE_WILD) {
        clientId = GetOpponentClientID(mainModule, mainModule->playerClientId, 0);
        PokemonCon_StoreClientSrcParty(&mainModule->pokemonCons[1], mainModule, clientId, TRUE);
        PokemonParty_Copy(PokemonCon_GetSrcParty(&mainModule->pokemonCons[1], clientId), mainModule->setup->party[1]);
    }
    if (mainModule->setup->battleType == BTL_TYPE_CAPTURE_DEMO) {
        return;
    }
    for (j = 0; j < 4; j++) {
        index = ClientIDToSetupIndex(mainModule->playerClientId, j);
        for (k = 0; k < 6; k++) {
            mainModule->setup->monStatus[index][k] = 0;
        }
        if (DoesClientExist(mainModule, index)) {
            battleParty = GetPartyData(&mainModule->pokemonCons[0], index);
            monCount = GetNumberMonsInParty(battleParty);
            maxHP = 0;
            hp = 0;
            firstMonId = sClientFirstMonIds[index];
            for (i = 0; i < monCount; i++) {
                mon = BattleParty_GetMon(battleParty, i);
                slot = GetMonID(mon) - firstMonId;
                hp += GetBattleMonStat(mon, BATTLEMON_HP);
                maxHP += GetBattleMonStat(mon, BATTLEMON_MAX_HP);
                if (IsFainted(mon)) {
                    mainModule->setup->monStatus[index][slot] = 2;
                } else if (GetBattleMonStatus(mon) != 0) {
                    mainModule->setup->monStatus[index][slot] = 1;
                }
            }
            mainModule->setup->hpPercent[index] = hp * 100 / maxHP;
        }
    }
}

BOOL BattleMain_IsCommTrainerBattle(BattleMainModule *mainModule) {
    switch (BattleSetup_GetBattleType(mainModule)) {
    case BTL_TYPE_FACILITY:
    case BTL_TYPE_COMM:
        return TRUE;
    default:
        return FALSE;
    }
}

u32 BattleMain_DetermineResult(BattleMainModule *mainModule) {
    u32 result;

    if (BattleSetup_GetBattleType(mainModule) == BTL_TYPE_CAPTURE_DEMO) {
        result = BATTLE_RESULT_VICTORY;
    } else if (mainModule->commError) {
        result = BATTLE_RESULT_6;
    } else if (mainModule->setup->capturedSlot != BATTLE_SLOT_NONE) {
        result = BATTLE_RESULT_CAPTURE;
    } else if (BattleClientIDList_GetCount(&mainModule->clientIdList)) {
        result = BattleClientIDList_GetEscapeResult(&mainModule->clientIdList, mainModule->playerClientId,
                                                    BattleSetup_GetBattleType(mainModule));
    } else {
        if (mainModule->result == BATTLE_RESULT_NOT_SET) {
            mainModule->result = BATTLE_RESULT_VICTORY;
        }
        result = mainModule->result;
    }
    mainModule->setup->result = result;
    return result;
}

u16 GetCommandTimeLimit(BattleMainModule *mainModule) {
    return mainModule->commandTimeLimit;
}

u16 GetGameTimeLimit(BattleMainModule *mainModule) {
    return mainModule->gameTimeLimit;
}

BOOL IsGameTimeUp(BattleMainModule *mainModule) {
    if (mainModule->setup->fieldSituation.recordPlay == 0) {
        if (mainModule->gameTimeLimit != 0) {
            return BattleClient_IsGameTimeUp(mainModule->clients[mainModule->playerClientId]);
        }
        return FALSE;
    }
    return BattleClient_IsGameTimeUp(mainModule->clients[mainModule->playerClientId]);
}

BOOL BattleMain_CheckOwnWindowDone(BattleMainModule *mainModule) {
    BOOL result;

    if (mainModule->setup->fieldSituation.recordPlay != 0) {
        result = BattleClient_IsRecordPlayCanceled(mainModule->clients[mainModule->playerClientId]);
        if (result) {
            mainModule->result = BATTLE_RESULT_DRAW;
        }
        return result;
    }
    return FALSE;
}

void SetSetupParty(BattleMainModule *mainModule, u8 clientId, const PokemonParty *party) {
    u8 index = ClientIDToSetupIndex(mainModule->playerClientId, clientId);

    if (mainModule->setup->party[index] != NULL) {
        PokemonParty_Copy(party, mainModule->setup->party[index]);
    }
}

void SetSetupPlayerInfo(BattleMainModule *mainModule, u8 clientId, const PlayerInfo *src) {
    u8 index = ClientIDToSetupIndex(mainModule->playerClientId, clientId);

    if (mainModule->setup->playerInfo[index] != NULL) {
        PlayerInfo_Copy(src, mainModule->setup->playerInfo[index]);
    }
}

void SetSetupChatterEffect(BattleMainModule *mainModule, u8 clientId) {
    u8 index = ClientIDToSetupIndex(mainModule->playerClientId, clientId);

    mainModule->setup->chatterEffects[index] = GetClientChatterEffect(mainModule, clientId);
}

void BattleMain_StoreRecordData(BattleMainModule *mainModule) {
    u32 size;
    void *data;

    if (IsRecordingEnabled(mainModule)) {
        data = BattleClient_GetRecordData(mainModule->clients[mainModule->playerClientId], &size);
        if (data != NULL) {
            MI_CpuCopy8(data, mainModule->setup->recordBuffer, size);
            mainModule->setup->recordSize = size;
            mainModule->setup->rand = mainModule->rand;
        }
    }
}

u8 ClientIDToSetupIndex(u8 playerClientId, u8 clientId) {
    u32 result;

    if (playerClientId == clientId) {
        return 0;
    }
    result = 1;
    if ((u8)(playerClientId & result) == (u8)(clientId & result)) {
        return 2;
    }
    if (clientId > 1) {
        result = 3;
    }
    return result;
}

void BattleMain_StartRecordSkip(BattleMainModule *mainModule, u32 chapter) {
    u8 commCompetitor;
    u32 i;

    commCompetitor = BattleMain_IsCommCompetitor(mainModule->setup);
    BattleCalculation_ResetRand(&mainModule->rand);
    BattleMain_LoadSetupParties(mainModule, mainModule->setup);
    PokemonCon_Clear(&mainModule->pokemonCons[0]);
    PokemonCon_Clear(&mainModule->pokemonCons[1]);
    for (i = 0; i < 4; i++) {
        if (DoesClientExist(mainModule, i)) {
            PokemonCon_CreateClientParty(&mainModule->pokemonCons[1], mainModule, i);
            PokemonCon_CreateClientParty(&mainModule->pokemonCons[0], mainModule, i);
            BattleClient_StartChapterSkip(mainModule->clients[i], chapter);
        }
    }
    BattleViewCore_Delete(mainModule->viewCore);
    BattleViewCore_ResetGraphics(0x13);
    mainModule->viewCore =
        BattleViewCore_Create(mainModule, mainModule->clients[mainModule->setup->fieldSituation.playerClientId],
                              &mainModule->pokemonCons[0], commCompetitor, 0x13);
    BattleClient_SetViewCore(mainModule->clients[mainModule->setup->fieldSituation.playerClientId],
                             mainModule->viewCore);
    BattleServer_Start(mainModule->server);
}

void BattleMain_EndRecordSkip(BattleMainModule *mainModule) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (DoesClientExist(mainModule, i)) {
            BattleClient_EndChapterSkip(mainModule->clients[i]);
        }
    }
}

BattleServerFlow *GetServerFlow(BattleMainModule *mainModule) {
    return BattleServer_GetFlow(mainModule->server);
}

void BattleSetup_ClearResults(BattleSetup *setup) {
    setup->turnCount = 0;
    setup->switchCount = 0;
    setup->playerImmuneHitCount = 0;
    setup->playerSuperEffectiveHitCount = 0;
    setup->playerNotVeryEffectiveHitCount = 0;
    setup->foeImmuneHitCount = 0;
    setup->foeNotVeryEffectiveHitCount = 0;
    setup->won = 0;
    setup->foeFaintedCount = 0;
    setup->playerFaintedCount = 0;
    setup->usedMoveKindCount = 0;
    setup->playerHp = 0;
}

void BattleMain_StoreResultStats(BattleMainModule *mainModule) {
    BattleServerFlow *flow;
    BattleSetup *setup;
    BattleParty *party;
    u32 count;
    u32 alive;
    u32 i;
    BattleMon *mon;

    if (mainModule->server == NULL) {
        return;
    }
    flow = BattleServer_GetFlow(mainModule->server);
    setup = mainModule->setup;
    setup->turnCount = GetTurnCounter(flow);
    setup->switchCount = BattleServerFlow_GetSwitchCount(flow, 0);
    setup->playerImmuneHitCount = BattleServerFlow_GetPlayerImmuneHitCount(flow);
    setup->playerSuperEffectiveHitCount = BattleServerFlow_GetPlayerSuperEffectiveHitCount(flow);
    setup->playerNotVeryEffectiveHitCount = BattleServerFlow_GetPlayerNotVeryEffectiveHitCount(flow);
    setup->foeImmuneHitCount = BattleServerFlow_GetFoeImmuneHitCount(flow);
    setup->foeNotVeryEffectiveHitCount = BattleServerFlow_GetFoeNotVeryEffectiveHitCount(flow);
    if (setup->result == BATTLE_RESULT_VICTORY) {
        setup->won = 1;
    }
    party = GetPartyData(&mainModule->pokemonCons[1], 0);
    count = GetNumberMonsInParty(party);
    alive = GetAlivePartyCount(party);
    for (i = 0; i < count; i++) {
        mon = BattleParty_GetMon(party, i);
        setup->usedMoveKindCount += BattleMon_GetUsedMoveKindCount(mon);
        setup->playerHp += GetBattleMonStat(mon, BATTLEMON_HP);
    }
    setup->playerFaintedCount = count - alive;
    party = GetPartyData(&mainModule->pokemonCons[1], 1);
    count = GetNumberMonsInParty(party);
    setup->foeFaintedCount = count - GetAlivePartyCount(party);
    if (DoesClientExist(mainModule, 3)) {
        party = GetPartyData(&mainModule->pokemonCons[1], 3);
        if (party != NULL) {
            count = GetNumberMonsInParty(party);
            setup->foeFaintedCount += (u8)(count - GetAlivePartyCount(party));
        }
    }
}

u32 GetPlayerFirstActionMove(BattleMainModule *mainModule) {
    return BattleClient_GetFirstActionMove(mainModule->clients[0]);
}

BattleSetup *GetBattleSetup(BattleMainModule *mainModule) {
    return mainModule->setup;
}

BattleSetup *GetBattleSetupParam(BattleMainModule *mainModule) {
    return mainModule->setup;
}

void BattleMain_LoadStudioData(BattleMainModule *mainModule, u8 movie) {
    mainModule->studioRules = GFL_ArcSystemReadHeapNew(ARCID_POKEWOOD_MOVIE, movie, HEAPID_BATTLE);
    mainModule->studioWork = GFL_HeapAllocate(HEAPID_BATTLE, 0x14, FALSE, "btl_main.c", 6432);
    BattleScriptedRules_Init(mainModule->studioRules);
    mainModule->studioWork->aiMoveIndex = 0xff;
    mainModule->cutin = PokestarCutin_Create(HEAPID_BATTLE);
    if (GetStudioMode(mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
        SkipExitBGMFadeOut(mainModule);
    }
}

void BattleMain_FreeStudioData(BattleMainModule *mainModule) {
    PokestarCutin_Delete(mainModule->cutin);
    GFL_HeapFree(mainModule->studioWork);
    GFL_HeapFree(mainModule->studioRules);
}

BattleScriptedRules *GetStudioRules(BattleMainModule *mainModule) {
    if (mainModule->studioRules == NULL) {
        return NULL;
    }
    return mainModule->studioRules;
}

BattleStudioWork *GetStudioWork(BattleMainModule *mainModule) {
    if (mainModule->studioWork == NULL) {
        return NULL;
    }
    return mainModule->studioWork;
}

PokestarCutin *GetPokestarCutin(BattleMainModule *mainModule) {
    return mainModule->cutin;
}

void BattleScriptedRules_Init(BattleScriptedRules *data) {
}
