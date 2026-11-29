// The ROM names this file local_tvt_person_chelen.c.
#include "communication/xtransceiver/local/local_person_cheren.h"
#include "types.h"
#include "communication/xtransceiver/local/local_call_data.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_person.h"
#include "communication/xtransceiver/local/local_util.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"

// The party selection and explanation of a selected Pokemon
enum {
    LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_PROMPT,
    LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_WAIT_PROMPT,
    LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_DELAY,
    LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_OPEN_PARTY,
    LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_SELECT,
    LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_CANCEL,
    LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_EXPLAIN,
    LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_WAIT_EXPLANATION,
};

// A message starts, waits for its face, then finishes
enum {
    LOCAL_XTRANSCEIVER_CHEREN_TALK_START,
    LOCAL_XTRANSCEIVER_CHEREN_TALK_WAIT,
    LOCAL_XTRANSCEIVER_CHEREN_TALK_FINISH,
};

// What the person of LOCAL_XTRANSCEIVER_CALL_CHEREN says in a call on the Xtransceiver, named after the ROM's
// "local_tvt_person_chelen.c": what the types of a Pokémon of the party are weak to, and what its Ability does

// The types a Pokémon can have; a pair of types is counted with the smaller type first
#define TYPE_COUNT 17

struct LocalXtransceiverCheren {
    int step;
    u32 timer;
    LocalXtransceiverPokemonSelect *select;
    GameData *gameData;
    u16 heapId;
    // The banks with a message for each pair of types and for each Ability
    MessageData *typeMessageData;
    MessageData *abilityMessageData;
};

static LocalXtransceiverCheren *LocalXtransceiverCheren_Create(GameData *gameData, HeapID heapId);
static void LocalXtransceiverCheren_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);
static BOOL LocalXtransceiverCheren_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work);
static BOOL LocalXtransceiverCheren_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);
static BOOL LocalXtransceiverCheren_Types(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work);
static BOOL LocalXtransceiverCheren_Ability(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                            void *work);
static BOOL LocalXtransceiverCheren_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work);
static u16 LocalXtransceiverCheren_GetTypesMessage(u16 type1, u16 type2);

void LocalXtransceiverCheren_Setup(LocalXtransceiverPersonFuncs *funcs, MessageData *messageData, GameData *gameData,
                                   HeapID heapId) {
    MI_CpuFill8(funcs, 0, sizeof(LocalXtransceiverPersonFuncs));
    funcs->work = LocalXtransceiverCheren_Create(gameData, heapId);
    funcs->messageData = messageData;
    funcs->free = LocalXtransceiverCheren_Free;
    funcs->greet = LocalXtransceiverCheren_Greet;
    funcs->topics[0] = LocalXtransceiverCheren_Chat;
    funcs->topicNames[0] = 19;
    funcs->topics[1] = LocalXtransceiverCheren_Types;
    funcs->topicNames[1] = 20;
    funcs->topics[2] = LocalXtransceiverCheren_Ability;
    funcs->topicNames[2] = 21;
    funcs->topics[3] = LocalXtransceiverCheren_Bye;
    funcs->topicNames[3] = 22;
    funcs->topicCount = 4;
    funcs->menuMessage = 25;
}

static LocalXtransceiverCheren *LocalXtransceiverCheren_Create(GameData *gameData, HeapID heapId) {
    LocalXtransceiverCheren *cheren =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverCheren), TRUE, "local_tvt_person_chelen.c", 120);

    cheren->heapId = heapId;
    cheren->gameData = gameData;
    cheren->typeMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_XTRANSCEIVER_CALL_CHEREN_TYPE, heapId);
    cheren->abilityMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_XTRANSCEIVER_CALL_CHEREN_ABILITY, heapId);
    return cheren;
}

static void LocalXtransceiverCheren_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    LocalXtransceiverCheren *cheren = work;

    GFL_MessageDataFree(cheren->abilityMessageData);
    GFL_MessageDataFree(cheren->typeMessageData);
    GFL_HeapFree(cheren);
}

static BOOL LocalXtransceiverCheren_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work) {
    LocalXtransceiverCheren *cheren = work;
    MessageData *messageData = NULL;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (cheren->step) {
    case LOCAL_XTRANSCEIVER_CHEREN_TALK_START:
        messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetGreetingMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_CHEREN));
        cheren->step++;
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            cheren->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_TALK_FINISH:
        cheren->step = LOCAL_XTRANSCEIVER_CHEREN_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverCheren_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    LocalXtransceiverCheren *cheren = work;
    MessageData *messageData = NULL;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (cheren->step) {
    case LOCAL_XTRANSCEIVER_CHEREN_TALK_START:
        messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetChatMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_CHEREN));
        cheren->step++;
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            cheren->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_TALK_FINISH:
        cheren->step = LOCAL_XTRANSCEIVER_CHEREN_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverCheren_Types(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work) {
    LocalXtransceiverCheren *cheren = work;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (cheren->step) {
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_PROMPT:
        LocalXtransceiverFace_Talk(face, LocalXtransceiverMessage_GetTalkMessageData(setup->message), 23);
        cheren->step++;
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_WAIT_PROMPT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            cheren->timer = 0;
            cheren->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_DELAY:
        if (cheren->timer++ > 15) {
            cheren->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_OPEN_PARTY:
        if (cheren->select != NULL) {
            LocalXtransceiverPokemonSelect_SetActive(cheren->select, TRUE);
            LocalXtransceiverPokemonSelect_Restart(cheren->select);
        } else {
            LocalXtransceiverPokemonSelectSetup selectSetup;

            MI_CpuFill8(&selectSetup, 0, sizeof(selectSetup));
            selectSetup.message = setup->message;
            selectSetup.unit = setup->unit;
            selectSetup.party = GameData_GetParty(cheren->gameData);
            cheren->select = LocalXtransceiverPokemonSelect_Create(&selectSetup, cheren->heapId);
        }
        cheren->step++;
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_SELECT:
        LocalXtransceiverPokemonSelect_Main(cheren->select);
        switch (LocalXtransceiverPokemonSelect_GetResult(cheren->select)) {
        case LOCAL_XTRANSCEIVER_POKEMON_SELECT_DECIDE:
            LocalXtransceiverPokemonSelect_SetActive(cheren->select, FALSE);
            cheren->step = LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_EXPLAIN;
            break;
        case LOCAL_XTRANSCEIVER_POKEMON_SELECT_CANCEL:
            cheren->step = LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_CANCEL;
            break;
        }
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_CANCEL:
        LocalXtransceiverPokemonSelect_Free(cheren->select);
        cheren->select = NULL;
        cheren->step = LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_PROMPT;
        return TRUE;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_EXPLAIN: {
        PartyPkm *pkm = LocalXtransceiverPokemonSelect_GetPkm(cheren->select);
        u32 type1 = PokemonParty_GetParam(pkm, PKM_PARAM_TYPE1, NULL);
        u32 type2 = PokemonParty_GetParam(pkm, PKM_PARAM_TYPE2, NULL);
        u16 messageId = LocalXtransceiverCheren_GetTypesMessage(type1, type2);

        LocalXtransceiverMessage_SetPlayerName(setup->message, cheren->gameData);
        LocalXtransceiverMessage_SetPokemonNickname(setup->message, pkm, 1);
        LocalXtransceiverFace_Talk(face, cheren->typeMessageData, messageId);
        cheren->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_WAIT_EXPLANATION:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            cheren->step = LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_PROMPT;
        }
        break;
    }
    return FALSE;
}

static BOOL LocalXtransceiverCheren_Ability(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                            void *work) {
    LocalXtransceiverCheren *cheren = work;
    u16 messageId = 0;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (cheren->step) {
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_PROMPT:
        LocalXtransceiverFace_Talk(face, LocalXtransceiverMessage_GetTalkMessageData(setup->message), 24);
        cheren->step++;
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_WAIT_PROMPT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            cheren->timer = 0;
            cheren->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_DELAY:
        if (cheren->timer++ > 15) {
            cheren->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_OPEN_PARTY:
        if (cheren->select != NULL) {
            LocalXtransceiverPokemonSelect_SetActive(cheren->select, TRUE);
            LocalXtransceiverPokemonSelect_Restart(cheren->select);
        } else {
            LocalXtransceiverPokemonSelectSetup selectSetup;

            MI_CpuFill8(&selectSetup, 0, sizeof(selectSetup));
            selectSetup.message = setup->message;
            selectSetup.unit = setup->unit;
            selectSetup.party = GameData_GetParty(cheren->gameData);
            cheren->select = LocalXtransceiverPokemonSelect_Create(&selectSetup, cheren->heapId);
        }
        cheren->step++;
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_SELECT:
        LocalXtransceiverPokemonSelect_Main(cheren->select);
        switch (LocalXtransceiverPokemonSelect_GetResult(cheren->select)) {
        case LOCAL_XTRANSCEIVER_POKEMON_SELECT_DECIDE:
            LocalXtransceiverPokemonSelect_SetActive(cheren->select, FALSE);
            cheren->step = LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_EXPLAIN;
            break;
        case LOCAL_XTRANSCEIVER_POKEMON_SELECT_CANCEL:
            cheren->step = LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_CANCEL;
            break;
        }
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_CANCEL:
        LocalXtransceiverPokemonSelect_Free(cheren->select);
        cheren->select = NULL;
        cheren->step = LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_PROMPT;
        return TRUE;
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_EXPLAIN: {
        PartyPkm *pkm = LocalXtransceiverPokemonSelect_GetPkm(cheren->select);

        messageId = PokemonParty_GetParam(pkm, PKM_PARAM_ABILITY, NULL);
        LocalXtransceiverMessage_SetPlayerName(setup->message, cheren->gameData);
        LocalXtransceiverMessage_SetPokemonNickname(setup->message, pkm, 1);
        LocalXtransceiverFace_Talk(face, cheren->abilityMessageData, messageId);
        cheren->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_WAIT_EXPLANATION:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            cheren->step = LOCAL_XTRANSCEIVER_CHEREN_EXPLAIN_PROMPT;
        }
        break;
    }
    return FALSE;
}

static BOOL LocalXtransceiverCheren_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work) {
    LocalXtransceiverCheren *cheren = work;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (cheren->step) {
    case LOCAL_XTRANSCEIVER_CHEREN_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);

        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetByeMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_CHEREN));
        cheren->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_CHEREN_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            cheren->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CHEREN_TALK_FINISH:
        cheren->step = LOCAL_XTRANSCEIVER_CHEREN_TALK_START;
        LocalXtransceiverPerson_End(person);
        return TRUE;
    }
    return FALSE;
}

// The index of a pair of types among the pairs with the smaller type first
static u16 LocalXtransceiverCheren_GetTypesMessage(u16 type1, u16 type2) {
    int i;
    int index = 0;

    if (type1 > type2) {
        int type = type1;

        type1 = type2;
        type2 = type;
    }
    for (i = 0; i < type1; i++) {
        index += TYPE_COUNT - i;
    }
    return index + (type2 - i);
}
