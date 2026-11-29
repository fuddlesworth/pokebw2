// The ROM names this file fld_trade.c.
#include "types.h"
#include "communication/communication_field_trade.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "demo/evolution/evolution_demo.h"
#include "field/event/event_trade.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_evolution.h"
#include "pml/pml_met_data.h"
#include "pml/pml_pokemon_party.h"
#include "struct_decls.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_pokedex.h"

FieldTradeInput *FieldTradeInput_Create(u32 heapId, u32 offerIndex) {
    u16 name[0x80];
    FieldTradeInput *input;
    StringBuf *nameBuf;

    input = GFL_HeapAllocate(heapId, sizeof(FieldTradeInput), TRUE, "fld_trade.c", 0x5f);
    input->heapId = heapId;
    input->offerIndex = offerIndex;
    input->offerData = GFL_ArcSystemReadHeapNewRange(0xa3, offerIndex, heapId, 0, sizeof(FieldTradeOfferData));
    input->tradeData = GFL_HeapAllocate(heapId, sizeof(PartyPkm), FALSE, "fld_trade.c", 0x67);
    input->trainer = PlayerInfo_Create(heapId);
    PlayerInfo_Init(input->trainer);
    nameBuf = FieldTradeInput_LoadName(heapId, input->offerData->nameMessageId);
    GFL_StringBufStoreString(nameBuf, name, 0x80);
    GFL_StringBufFree(nameBuf);
    copyTrainerName(input->trainer, name);
    setTrainerGender(input->trainer, input->offerData->trainerGender);
    return input;
}

void FieldTradeInput_Free(FieldTradeInput *input) {
    GFL_HeapFree(input->offerData);
    GFL_HeapFree(input->tradeData);
    GFL_HeapFree(input->trainer);
    GFL_HeapFree(input);
}

u32 FieldTradeInput_GetSpecies(FieldTradeInput *input) {
    return input->offerData->species;
}

u32 FieldTradeInput_GetWantedSpecies(FieldTradeInput *input) {
    return input->offerData->wantedSpecies;
}

u32 FieldTradeInput_GetWantedSex(FieldTradeInput *input) {
    return input->offerData->wantedSex;
}

StringBuf *FieldTradeInput_LoadName(u32 heapId, u32 messageId) {
    MessageData *messageData;
    StringBuf *name;

    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_TRADE_NAMES, heapId);
    name = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    GFL_MessageDataFree(messageData);
    return name;
}

void EventFieldTrade_CreatePkm(GameData *gameData, HeapID heapId, PartyPkm *pkm, FieldTradeOfferData *offer,
                               u32 offerIndex) {
    u32 sexMode = offer->sex;
    u32 pid;
    StringBuf *name;

    if (sexMode == FIELD_TRADE_VALUE_RANDOM) {
        sexMode = 2;
    }
    pid = PML_GenPID(offer->trainerId, (u16)offer->species, (u16)offer->form, sexMode, offer->abilitySlot,
                     PID_RARE_NEVER);
    PokemonParty_CreatePkm(pkm, (u16)offer->species, (u16)offer->level, offer->trainerId, PKM_IVS_RANDOM, pid);
    PokemonParty_SetParam(pkm, PKM_PARAM_FORM, offer->form);
    EventFieldTrade_DebugLogPkm(pkm);

    name = FieldTradeInput_LoadName(heapId, offer->nicknameMessageId);
    PokemonParty_SetParam(pkm, PKM_PARAM_NICKNAME, (u32)name);
    GFL_StringBufFree(name);

    if (offer->ivs[0] != FIELD_TRADE_VALUE_RANDOM) {
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_HP, offer->ivs[0]);
    }
    if (offer->ivs[1] != FIELD_TRADE_VALUE_RANDOM) {
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_ATTACK, offer->ivs[1]);
    }
    if (offer->ivs[2] != FIELD_TRADE_VALUE_RANDOM) {
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_DEFENSE, offer->ivs[2]);
    }
    if (offer->ivs[3] != FIELD_TRADE_VALUE_RANDOM) {
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_SPEED, offer->ivs[3]);
    }
    if (offer->ivs[4] != FIELD_TRADE_VALUE_RANDOM) {
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_SP_ATTACK, offer->ivs[4]);
    }
    if (offer->ivs[5] != FIELD_TRADE_VALUE_RANDOM) {
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_SP_DEFENSE, offer->ivs[5]);
    }
    if (offer->abilitySlot == ABILITY_SLOT_HIDDEN) {
        PokemonParty_SetHiddenAbil(pkm, offer->species, offer->form);
    }
    if (offer->nature != FIELD_TRADE_VALUE_RANDOM) {
        PokemonParty_SetParam(pkm, PKM_PARAM_NATURE, offer->nature);
    }

    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_COOL, offer->contest[0]);
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_BEAUTY, offer->contest[1]);
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_CUTE, offer->contest[2]);
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_SMART, offer->contest[3]);
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_TOUGH, offer->contest[4]);
    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, offer->heldItem);

    name = FieldTradeInput_LoadName(heapId, offer->nameMessageId);
    PokemonParty_SetParam(pkm, PKM_PARAM_OT_NAME, (u32)name);
    GFL_StringBufFree(name);
    PokemonParty_SetParam(pkm, PKM_PARAM_OT_GENDER, offer->trainerGender);
    PokemonParty_SetParam(pkm, PKM_PARAM_REGION, offer->region);
    PokemonParty_SetupMetData(pkm, 1, GetGameDataPlayerInfo(gameData), 0x7532, heapId);
    PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, 0x46);
    EventFieldTrade_DebugLogPkm(pkm);
    PokemonParty_RecalcStats(pkm);
}

void EventFieldTrade_DebugLogPkm(PartyPkm *pkm) {
    PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_ID, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_EXP, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_ABILITY, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_NATURE, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_MARKINGS, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_REGION, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_EV_ATTACK, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_EV_DEFENSE, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_EV_SPEED, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_EV_SP_ATTACK, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_EV_SP_DEFENSE, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_CONTEST_COOL, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_CONTEST_BEAUTY, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_CONTEST_CUTE, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_CONTEST_SMART, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_CONTEST_TOUGH, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_CONTEST_SHEEN, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_IV_HP, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_IV_ATTACK, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_IV_DEFENSE, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_IV_SPEED, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_IV_SP_ATTACK, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_IV_SP_DEFENSE, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_OT_GENDER, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
    PokemonParty_GetParam(pkm, PKM_PARAM_EGG_LOCATION, NULL);
}

void FieldTradeInput_DumpTradeData(FieldTradeOfferData *param) {
}

// The trade sequence; CHECK_EVOLUTION stays dormant because UPDATE_PARTY jumps to FINISH.
enum {
    FIELD_TRADE_STEP_CREATE_OFFER = 0,
    FIELD_TRADE_STEP_START_TRADE = 1,
    FIELD_TRADE_STEP_UPDATE_PARTY = 2,
    FIELD_TRADE_STEP_CHECK_EVOLUTION = 3,
    FIELD_TRADE_STEP_FINISH = 4,
};

GameEventReturnCode EventFieldTrade_Callback(GameEvent *event, u32 *state, void *data) {
    EventFieldTradeWork *work;
    GameSystem *gsys;
    GameData *gameData;
    PokemonParty *party;
    Field *field;
    PartyPkm *pkm;
    PokemonDexSave *pokedex;
    EvolutionDemoParam *evolutionParam;
    u32 species;
    u32 method;

    work = data;
    gsys = work->gameSystem;
    gameData = work->gameData;
    party = work->party;
    field = GSYS_GetField(gsys);
    pkm = PokemonParty_GetPkm(party, work->partyIndex);

    switch (*state) {
    case FIELD_TRADE_STEP_CREATE_OFFER:
        work->input = FieldTradeInput_Create(HEAPID_GAME_EVENT, work->offerIndex);
        EventFieldTrade_CreatePkm(gameData, HEAPID_GAME_EVENT, work->input->tradeData, work->input->offerData,
                                  work->offerIndex);
        EventFieldTrade_DebugLogPkm(work->input->tradeData);
        FieldTradeInput_DumpTradeData(work->input->offerData);
        *state = FIELD_TRADE_STEP_START_TRADE;
        break;
    case FIELD_TRADE_STEP_START_TRADE:
        field = GSYS_GetField(gsys);
        work->transitionGameData = gameData;
        work->playerInfo = GetGameDataPlayerInfo(gameData);
        work->partyPkm = pkm;
        work->tradeTrainer = work->input->trainer;
        work->tradePkm = work->input->tradeData;
        GameEvent_ChainNext(event, EventFieldSubprocessTransition_Create(gsys, field, OVERLAY_ID(194),
                                                                         &POKEMON_TRADE_IRCDEMO_PROC_FUNCTIONS,
                                                                         work->subprocessData));
        *state = FIELD_TRADE_STEP_UPDATE_PARTY;
        break;
    case FIELD_TRADE_STEP_UPDATE_PARTY:
        copyPkmIntoPartyBlk(party, work->partyIndex, work->input->tradeData);
        pokedex = GameData_GetPokedex(gameData);
        PokemonDex_RegistPkm(pokedex, work->input->tradeData);
        addPkmToDex(pokedex, work->input->tradeData);
        *state = FIELD_TRADE_STEP_FINISH;
        break;
    case FIELD_TRADE_STEP_CHECK_EVOLUTION:
        species = CheckEvolveSpecies(party, pkm, 1, 0, GameData_GetSeason(gameData), &method, HEAPID_GAME_EVENT);
        if (species != 0) {
            evolutionParam =
                GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(EvolutionDemoParam), FALSE, "fld_trade.c", 0x1ff);
            evolutionParam->gameData = gameData;
            evolutionParam->party = party;
            evolutionParam->species = species;
            evolutionParam->partyIndex = work->partyIndex;
            evolutionParam->method = method;
            evolutionParam->fromField = 1;
            evolutionParam->canCancel = FALSE;
            work->evolutionParam = evolutionParam;
            GameEvent_ChainNext(event,
                                EventFieldSubprocessTransition_Create(gsys, field, OVERLAY_ID(284),
                                                                      &EVOLUTION_DEMO_PROC_FUNCTIONS, evolutionParam));
        }
        *state = FIELD_TRADE_STEP_FINISH;
        break;
    case FIELD_TRADE_STEP_FINISH:
        if (work->evolutionParam != NULL) {
            GFL_HeapFree(work->evolutionParam);
        }
        FieldTradeInput_Free(work->input);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventFieldTrade_Create(GameSystem *gsys, u8 offerIndex, u8 partyIndex) {
    GameData *gameData = GSYS_GetGameData(gsys);
    PokemonParty *party = GameData_GetParty(gameData);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventFieldTrade_Callback, sizeof(EventFieldTradeWork));
    EventFieldTradeWork *work = GameEvent_GetData(event);

    work->gameSystem = gsys;
    work->gameData = gameData;
    work->party = party;
    work->offerIndex = offerIndex;
    work->partyIndex = partyIndex;
    work->evolutionParam = NULL;
    return event;
}
