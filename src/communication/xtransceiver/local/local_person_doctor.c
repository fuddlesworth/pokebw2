// The ROM names this file local_tvt_person_doctor.c.
#include "communication/xtransceiver/local/local_person_doctor.h"
#include "types.h"
#include "communication/xtransceiver/local/local_call_data.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_person.h"
#include "communication/xtransceiver/local/local_util.h"
#include "constants/arc.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/script_text_banks.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"

// The steps of LocalXtransceiverDoctor_Pokedex
enum {
    LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_COUNT,
    LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_WAIT_COUNT,
    LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_JINGLE,
    LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_WAIT_JINGLE,
    LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_FINISH_COUNT,
    LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_EVALUATE,
    LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_WAIT_EVALUATION,
    LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_AWARD,
    LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_WAIT_AWARD,
    LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_FINISH,
};

// The party selection and explanation of a selected Pokemon
enum {
    LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_PROMPT,
    LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_WAIT_PROMPT,
    LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_DELAY,
    LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_OPEN_PARTY,
    LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_SELECT,
    LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_CANCEL,
    LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_EXPLAIN,
    LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_WAIT_EXPLANATION,
};

// A message starts, waits for its face, then finishes
enum {
    LOCAL_XTRANSCEIVER_DOCTOR_TALK_START,
    LOCAL_XTRANSCEIVER_DOCTOR_TALK_WAIT,
    LOCAL_XTRANSCEIVER_DOCTOR_TALK_FINISH,
};

// What the Professor says in a call on the Xtransceiver, named after the ROM's "local_tvt_person_doctor.c": how a
// Pokémon of the party evolves, and how the Pokédex is coming along

struct LocalXtransceiverDoctor {
    int step;
    u32 timer;
    LocalXtransceiverPokemonSelect *select;
    GameData *gameData;
    MessageData *evolutionMessageData;
    MessageData *pokedexMessageData;
    ArcTool *evolutionFile;
    u16 heapId;
    // What the evaluation of the Pokédex says after the count, the count and the jingle
    u16 pokedexMessage;
    u16 pokedexCount;
    u16 pokedexJingle;
    // Whether the Pokédex has earned an award the player hasn't collected
    BOOL award;
};

// The message for a species, item or move
struct LocalXtransceiverEvolutionMessage {
    u16 key;
    u16 messageId;
};

static LocalXtransceiverDoctor *LocalXtransceiverDoctor_Create(GameData *gameData, HeapID heapId);
static void LocalXtransceiverDoctor_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);
static BOOL LocalXtransceiverDoctor_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work);
static BOOL LocalXtransceiverDoctor_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);
static BOOL LocalXtransceiverDoctor_Evolution(LocalXtransceiverPerson *person,
                                              const LocalXtransceiverPersonSetup *setup, void *work);
static BOOL LocalXtransceiverDoctor_Pokedex(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                            void *work);
static BOOL LocalXtransceiverDoctor_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work);
static u16 LocalXtransceiverDoctor_GetEvolutionMessage(ArcTool *evolutionFile, u16 species);
static BOOL LocalXtransceiverDoctor_FindEvolutionMessage(const LocalXtransceiverEvolutionMessage *table, u32 count,
                                                         u32 key, u16 *messageId);
static void LocalXtransceiverDoctor_EvaluatePokedex(PokemonDexSave *pokedex, EventWork *eventWork, HeapID heapId,
                                                    u16 *startMessage, u16 *messageId, u16 *count, u16 *jingle,
                                                    BOOL *award);

static const LocalXtransceiverEvolutionMessage sLocalXtransceiverLevelItemMsgs[] = {
    { ITEM_RAZOR_FANG, 40 },
    { ITEM_RAZOR_CLAW, 41 },
};

static const LocalXtransceiverEvolutionMessage sLocalXtransceiverLevelMoveMsgs[] = {
    { MOVE_MIMIC, 50 },
    { MOVE_DOUBLE_HIT, 51 },
    { MOVE_ROLLOUT, 52 },
    { MOVE_ANCIENT_POWER, 53 },
};

static const LocalXtransceiverEvolutionMessage sLocalXtransceiverItemMsgs[] = {
    { ITEM_THUNDERSTONE, 42 }, { ITEM_SUN_STONE, 43 },  { ITEM_MOON_STONE, 44 },  { ITEM_FIRE_STONE, 45 },
    { ITEM_WATER_STONE, 46 },  { ITEM_LEAF_STONE, 47 }, { ITEM_SHINY_STONE, 48 }, { ITEM_DUSK_STONE, 49 },
};

// clang-format off
static const LocalXtransceiverEvolutionMessage sLocalXtransceiverTradeItemMsgs[] = {
    { ITEM_UP_GRADE, 29 },     { ITEM_KINGS_ROCK, 30 },   { ITEM_DEEP_SEA_TOOTH, 31 }, { ITEM_DEEP_SEA_SCALE, 32 },
    { ITEM_METAL_COAT, 33 },   { ITEM_DRAGON_SCALE, 34 }, { ITEM_PROTECTOR, 35 },      { ITEM_ELECTIRIZER, 36 },
    { ITEM_MAGMARIZER, 37 },   { ITEM_DUBIOUS_DISC, 38 }, { ITEM_REAPER_CLOTH, 39 },
};

// clang-format on

// The species that evolve in more than one way
static const LocalXtransceiverEvolutionMessage sLocalXtransceiverSpeciesMsgs[] = {
    { SPECIES_GLOOM, 54 },   { SPECIES_POLIWHIRL, 55 }, { SPECIES_SLOWPOKE, 56 }, { SPECIES_EEVEE, 57 },
    { SPECIES_TYROGUE, 58 }, { SPECIES_WURMPLE, 59 },   { SPECIES_KIRLIA, 60 },   { SPECIES_NINCADA, 61 },
    { SPECIES_SNORUNT, 62 }, { SPECIES_CLAMPERL, 63 },  { SPECIES_BURMY, 64 },
};

void LocalXtransceiverDoctor_Setup(LocalXtransceiverPersonFuncs *funcs, MessageData *messageData, GameData *gameData,
                                   HeapID heapId) {
    MI_CpuFill8(funcs, 0, sizeof(LocalXtransceiverPersonFuncs));
    funcs->work = LocalXtransceiverDoctor_Create(gameData, heapId);
    funcs->messageData = messageData;
    funcs->free = LocalXtransceiverDoctor_Free;
    funcs->greet = LocalXtransceiverDoctor_Greet;
    funcs->topics[0] = LocalXtransceiverDoctor_Chat;
    funcs->topicNames[0] = 9;
    funcs->topics[1] = LocalXtransceiverDoctor_Evolution;
    funcs->topicNames[1] = 10;
    funcs->topics[2] = LocalXtransceiverDoctor_Pokedex;
    funcs->topicNames[2] = 11;
    funcs->topics[3] = LocalXtransceiverDoctor_Bye;
    funcs->topicNames[3] = 12;
    funcs->topicCount = 4;
    funcs->menuMessage = 14;
}

static LocalXtransceiverDoctor *LocalXtransceiverDoctor_Create(GameData *gameData, HeapID heapId) {
    LocalXtransceiverDoctor *doctor =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverDoctor), TRUE, "local_tvt_person_doctor.c", 344);

    doctor->heapId = heapId;
    doctor->gameData = gameData;
    doctor->evolutionMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_XTRANSCEIVER_CALL_DOCTOR, heapId);
    doctor->pokedexMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_POKEDEX_RATING, heapId);
    doctor->evolutionFile = loadEvolutionFile(heapId);
    return doctor;
}

static void LocalXtransceiverDoctor_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    LocalXtransceiverDoctor *doctor = work;

    GFL_ArcToolFree(doctor->evolutionFile);
    GFL_MessageDataFree(doctor->pokedexMessageData);
    GFL_MessageDataFree(doctor->evolutionMessageData);
    GFL_HeapFree(doctor);
}

static BOOL LocalXtransceiverDoctor_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work) {
    LocalXtransceiverDoctor *doctor = work;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (doctor->step) {
    case LOCAL_XTRANSCEIVER_DOCTOR_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);

        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetGreetingMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_DOCTOR));
        doctor->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_DOCTOR_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            doctor->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_TALK_FINISH:
        doctor->step = LOCAL_XTRANSCEIVER_DOCTOR_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverDoctor_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    LocalXtransceiverDoctor *doctor = work;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (doctor->step) {
    case LOCAL_XTRANSCEIVER_DOCTOR_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);

        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetChatMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_DOCTOR));
        doctor->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_DOCTOR_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            doctor->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_TALK_FINISH:
        doctor->step = LOCAL_XTRANSCEIVER_DOCTOR_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverDoctor_Evolution(LocalXtransceiverPerson *person,
                                              const LocalXtransceiverPersonSetup *setup, void *work) {
    LocalXtransceiverDoctor *doctor = work;
    u16 messageId = 0;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (doctor->step) {
    case LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_PROMPT:
        LocalXtransceiverFace_Talk(face, LocalXtransceiverMessage_GetTalkMessageData(setup->message), 13);
        doctor->step++;
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_WAIT_PROMPT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            doctor->timer = 0;
            doctor->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_DELAY:
        if (doctor->timer++ > 15) {
            doctor->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_OPEN_PARTY:
        if (doctor->select != NULL) {
            LocalXtransceiverPokemonSelect_SetActive(doctor->select, TRUE);
            LocalXtransceiverPokemonSelect_Restart(doctor->select);
        } else {
            LocalXtransceiverPokemonSelectSetup selectSetup;

            MI_CpuFill8(&selectSetup, 0, sizeof(selectSetup));
            selectSetup.message = setup->message;
            selectSetup.unit = setup->unit;
            selectSetup.party = GameData_GetParty(doctor->gameData);
            doctor->select = LocalXtransceiverPokemonSelect_Create(&selectSetup, doctor->heapId);
        }
        doctor->step++;
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_SELECT:
        LocalXtransceiverPokemonSelect_Main(doctor->select);
        switch (LocalXtransceiverPokemonSelect_GetResult(doctor->select)) {
        case LOCAL_XTRANSCEIVER_POKEMON_SELECT_DECIDE:
            LocalXtransceiverPokemonSelect_SetActive(doctor->select, FALSE);
            doctor->step = LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_EXPLAIN;
            break;
        case LOCAL_XTRANSCEIVER_POKEMON_SELECT_CANCEL:
            doctor->step = LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_CANCEL;
            break;
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_CANCEL:
        LocalXtransceiverPokemonSelect_Free(doctor->select);
        doctor->select = NULL;
        doctor->step = LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_PROMPT;
        return TRUE;
    case LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_EXPLAIN: {
        PartyPkm *pkm = LocalXtransceiverPokemonSelect_GetPkm(doctor->select);

        messageId = LocalXtransceiverDoctor_GetEvolutionMessage(doctor->evolutionFile,
                                                                PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL));
        LocalXtransceiverMessage_SetPlayerName(setup->message, doctor->gameData);
        LocalXtransceiverMessage_SetPokemonNickname(setup->message, pkm, 1);
        LocalXtransceiverFace_Talk(face, doctor->evolutionMessageData, messageId);
        doctor->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_WAIT_EXPLANATION:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            doctor->step = LOCAL_XTRANSCEIVER_DOCTOR_EXPLAIN_PROMPT;
        }
        break;
    }
    return FALSE;
}

static BOOL LocalXtransceiverDoctor_Pokedex(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                            void *work) {
    LocalXtransceiverDoctor *doctor = work;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (doctor->step) {
    case LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_COUNT: {
        PokemonDexSave *pokedex = GameData_GetPokedex(doctor->gameData);
        EventWork *eventWork = getConstDataBlock(GameData_GetSaveControl(doctor->gameData));
        u16 startMessage;

        LocalXtransceiverDoctor_EvaluatePokedex(pokedex, eventWork, doctor->heapId, &startMessage,
                                                &doctor->pokedexMessage, &doctor->pokedexCount, &doctor->pokedexJingle,
                                                &doctor->award);
        LocalXtransceiverMessage_SetNumber(setup->message, doctor->pokedexCount, 3, 0);
        LocalXtransceiverFace_TalkKeyWait(face, doctor->pokedexMessageData, startMessage);
        doctor->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_WAIT_COUNT:
        LocalXtransceiverFace_UpdateTalk(face, setup->character);
        if (LocalXtransceiverMessage_IsTalkDone(setup->message)) {
            doctor->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_JINGLE:
        GFL_SoundBGMPush();
        GFL_SoundBGMPlay(doctor->pokedexJingle, 0xffff);
        doctor->step++;
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_WAIT_JINGLE:
        if (!GFL_SoundBGMIsPlaying()) {
            LocalXtransceiverMessage_AllowTalkEnd(setup->message);
            GFL_SoundBGMPop();
            doctor->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_FINISH_COUNT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            doctor->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_EVALUATE:
        LocalXtransceiverFace_Talk(face, doctor->pokedexMessageData, doctor->pokedexMessage);
        doctor->step++;
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_WAIT_EVALUATION:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            if (doctor->award) {
                doctor->step++;
            } else {
                doctor->step = LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_FINISH;
            }
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_AWARD:
        LocalXtransceiverFace_TalkKeyWait(face, doctor->pokedexMessageData, 34);
        doctor->step++;
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_WAIT_AWARD:
        if (LocalXtransceiverMessage_IsTalkDone(setup->message)) {
            LocalXtransceiverMessage_AllowTalkEnd(setup->message);
        }
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            doctor->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_FINISH:
        doctor->step = LOCAL_XTRANSCEIVER_DOCTOR_POKEDEX_COUNT;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverDoctor_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work) {
    LocalXtransceiverDoctor *doctor = work;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (doctor->step) {
    case LOCAL_XTRANSCEIVER_DOCTOR_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);

        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetByeMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_DOCTOR));
        doctor->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_DOCTOR_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            doctor->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_DOCTOR_TALK_FINISH:
        doctor->step = LOCAL_XTRANSCEIVER_DOCTOR_TALK_START;
        LocalXtransceiverPerson_End(person);
        return TRUE;
    }
    return FALSE;
}

// The message of how a species evolves: one of its own, one for what its way to evolve needs, or the message of
// the way itself
static u16 LocalXtransceiverDoctor_GetEvolutionMessage(ArcTool *evolutionFile, u16 species) {
    u16 messageId = 0;
    int method;
    int param;

    if (LocalXtransceiverDoctor_FindEvolutionMessage(sLocalXtransceiverSpeciesMsgs,
                                                     NELEMS(sLocalXtransceiverSpeciesMsgs), species, &messageId)) {
        return messageId;
    }
    method = getEvolutionInfoParam(evolutionFile, species, 0, 0);
    param = getEvolutionInfoParam(evolutionFile, species, 0, 1);
    switch (method) {
    case EVO_METHOD_TRADE_WITH_ITEM:
        LocalXtransceiverDoctor_FindEvolutionMessage(sLocalXtransceiverTradeItemMsgs,
                                                     NELEMS(sLocalXtransceiverTradeItemMsgs), param, &messageId);
        break;
    case EVO_METHOD_ITEM:
        LocalXtransceiverDoctor_FindEvolutionMessage(sLocalXtransceiverItemMsgs, NELEMS(sLocalXtransceiverItemMsgs),
                                                     param, &messageId);
        break;
    case EVO_METHOD_HELD_ITEM_NIGHT:
        LocalXtransceiverDoctor_FindEvolutionMessage(sLocalXtransceiverLevelItemMsgs,
                                                     NELEMS(sLocalXtransceiverLevelItemMsgs), param, &messageId);
        break;
    case EVO_METHOD_KNOWS_MOVE:
        LocalXtransceiverDoctor_FindEvolutionMessage(sLocalXtransceiverLevelMoveMsgs,
                                                     NELEMS(sLocalXtransceiverLevelMoveMsgs), param, &messageId);
        break;
    default:
        messageId = method;
        break;
    }
    return messageId;
}

static BOOL LocalXtransceiverDoctor_FindEvolutionMessage(const LocalXtransceiverEvolutionMessage *table, u32 count,
                                                         u32 key, u16 *messageId) {
    u32 i;

    for (i = 0; i < count; i++) {
        const LocalXtransceiverEvolutionMessage *entry = &table[i];

        if (entry->key == key) {
            *messageId = entry->messageId;
            return TRUE;
        }
    }
    *messageId = 0;
    return FALSE;
}

static void LocalXtransceiverDoctor_EvaluatePokedex(PokemonDexSave *pokedex, EventWork *eventWork, HeapID heapId,
                                                    u16 *startMessage, u16 *messageId, u16 *count, u16 *jingle,
                                                    BOOL *award) {
    u16 evalMessage;
    u16 evalCount;
    u16 evalJingle;

    *award = FALSE;
    // The national Pokédex once the regional one has seen everything
    if (EventWork_FlagGet(eventWork, EVENT_FLAG_UNOVA_POKEDEX_SEEN_ALL)) {
        *startMessage = 2;
        PokemonDex_GetEvaluationParams(pokedex, 3, heapId, &evalMessage, &evalCount, &evalJingle);
    } else {
        *startMessage = 1;
        PokemonDex_GetEvaluationParams(pokedex, 2, heapId, &evalMessage, &evalCount, &evalJingle);
        if (PokemonDex_IsSeenAllUnova(pokedex, heapId)) {
            EventWork_FlagSet(eventWork, EVENT_FLAG_UNOVA_POKEDEX_SEEN_ALL);
        }
    }
    if (PokemonDex_IsSeenAllUnova(pokedex, heapId) &&
        !EventWork_FlagGet(eventWork, EVENT_FLAG_AWARDED_UNOVA_POKEDEX_SEEN)) {
        *award = TRUE;
    }
    if (PokemonDex_IsCompleteUnova(pokedex, heapId) &&
        !EventWork_FlagGet(eventWork, EVENT_FLAG_AWARDED_UNOVA_POKEDEX_COMPLETE)) {
        *award = TRUE;
    }
    if (PokemonDex_IsCompleteNational(pokedex) &&
        !EventWork_FlagGet(eventWork, EVENT_FLAG_AWARDED_NATIONAL_POKEDEX_COMPLETE)) {
        *award = TRUE;
    }
    if (messageId != NULL) {
        *messageId = evalMessage;
    }
    if (count != NULL) {
        *count = evalCount;
    }
    if (jingle != NULL) {
        *jingle = evalJingle;
    }
}
