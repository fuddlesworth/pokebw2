// The ROM names this file local_tvt_person_support.c.
#include "communication/xtransceiver/local/local_person_support.h"
#include "types.h"
#include "communication/xtransceiver/local/local_call_data.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_person.h"
#include "communication/xtransceiver/local/local_util.h"
#include "constants/flags.h"
#include "constants/pokemon.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"

// The party selection and explanation of a selected Pokemon
enum {
    LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_PROMPT,
    LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_WAIT_PROMPT,
    LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_DELAY,
    LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_OPEN_PARTY,
    LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_SELECT,
    LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_CANCEL,
    LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_EXPLAIN,
    LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_WAIT_EXPLANATION,
    LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_EXPLAIN_FULL_STATS,
    LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_WAIT_FULL_STATS,
};

// A message starts, waits for its face, then finishes
enum {
    LOCAL_XTRANSCEIVER_SUPPORT_TALK_START,
    LOCAL_XTRANSCEIVER_SUPPORT_TALK_WAIT,
    LOCAL_XTRANSCEIVER_SUPPORT_TALK_FINISH,
};

// What the person of LOCAL_XTRANSCEIVER_CALL_SUPPORT says in a call on the Xtransceiver, named after the ROM's
// "local_tvt_person_support.c": how friendly a Pokémon of the party is and, once a flag is set, how its effort
// values are

#define EV_STAT_COUNT 6
#define EV_TOTAL_MAX 510
#define EV_STAT_MAX 252

struct LocalXtransceiverSupport {
    int step;
    u32 timer;
    LocalXtransceiverPokemonSelect *select;
    GameData *gameData;
    u16 heapId;
};

static LocalXtransceiverSupport *LocalXtransceiverSupport_Create(GameData *gameData, HeapID heapId);
static void LocalXtransceiverSupport_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work);
static BOOL LocalXtransceiverSupport_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                           void *work);
static BOOL LocalXtransceiverSupport_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work);
static BOOL LocalXtransceiverSupport_Happiness(LocalXtransceiverPerson *person,
                                               const LocalXtransceiverPersonSetup *setup, void *work);
static BOOL LocalXtransceiverSupport_EffortValues(LocalXtransceiverPerson *person,
                                                  const LocalXtransceiverPersonSetup *setup, void *work);
static BOOL LocalXtransceiverSupport_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);

void LocalXtransceiverSupport_Setup(LocalXtransceiverPersonFuncs *funcs, MessageData *messageData, GameData *gameData,
                                    HeapID heapId) {
    MI_CpuFill8(funcs, 0, sizeof(LocalXtransceiverPersonFuncs));
    funcs->work = LocalXtransceiverSupport_Create(gameData, heapId);
    funcs->free = LocalXtransceiverSupport_Free;
    funcs->greet = LocalXtransceiverSupport_Greet;
    funcs->topics[0] = LocalXtransceiverSupport_Chat;
    funcs->topicNames[0] = 26;
    funcs->topics[1] = LocalXtransceiverSupport_Happiness;
    funcs->topicNames[1] = 27;
    if (EventWork_FlagGet(GameData_GetEventWork(gameData), EVENT_FLAG_GAME_CLEARED)) {
        funcs->topics[2] = LocalXtransceiverSupport_EffortValues;
        funcs->topicNames[2] = 28;
        funcs->topics[3] = LocalXtransceiverSupport_Bye;
        funcs->topicNames[3] = 29;
        funcs->topicCount = 4;
    } else {
        funcs->topics[2] = LocalXtransceiverSupport_Bye;
        funcs->topicNames[2] = 29;
        funcs->topicCount = 3;
    }
    funcs->menuMessage = 51;
    funcs->messageData = messageData;
}

static LocalXtransceiverSupport *LocalXtransceiverSupport_Create(GameData *gameData, HeapID heapId) {
    LocalXtransceiverSupport *support =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverSupport), TRUE, "local_tvt_person_support.c", 130);

    support->heapId = heapId;
    support->gameData = gameData;
    return support;
}

static void LocalXtransceiverSupport_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work) {
    GFL_HeapFree(work);
}

static BOOL LocalXtransceiverSupport_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                           void *work) {
    LocalXtransceiverSupport *support = work;
    MessageData *messageData = NULL;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (support->step) {
    case LOCAL_XTRANSCEIVER_SUPPORT_TALK_START:
        messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetGreetingMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_SUPPORT));
        support->step++;
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            support->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_TALK_FINISH:
        support->step = LOCAL_XTRANSCEIVER_SUPPORT_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverSupport_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work) {
    LocalXtransceiverSupport *support = work;
    MessageData *messageData = NULL;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (support->step) {
    case LOCAL_XTRANSCEIVER_SUPPORT_TALK_START:
        messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetChatMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_SUPPORT));
        support->step++;
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            support->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_TALK_FINISH:
        support->step = LOCAL_XTRANSCEIVER_SUPPORT_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverSupport_Happiness(LocalXtransceiverPerson *person,
                                               const LocalXtransceiverPersonSetup *setup, void *work) {
    LocalXtransceiverSupport *support = work;
    u16 messageId = 0;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (support->step) {
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_PROMPT:
        LocalXtransceiverFace_Talk(face, LocalXtransceiverMessage_GetTalkMessageData(setup->message), 30);
        support->step++;
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_WAIT_PROMPT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            support->timer = 0;
            support->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_DELAY:
        if (support->timer++ > 15) {
            support->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_OPEN_PARTY:
        if (support->select != NULL) {
            LocalXtransceiverPokemonSelect_SetActive(support->select, TRUE);
            LocalXtransceiverPokemonSelect_Restart(support->select);
        } else {
            LocalXtransceiverPokemonSelectSetup selectSetup;

            MI_CpuFill8(&selectSetup, 0, sizeof(selectSetup));
            selectSetup.message = setup->message;
            selectSetup.unit = setup->unit;
            selectSetup.party = GameData_GetParty(support->gameData);
            support->select = LocalXtransceiverPokemonSelect_Create(&selectSetup, support->heapId);
        }
        support->step++;
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_SELECT:
        LocalXtransceiverPokemonSelect_Main(support->select);
        switch (LocalXtransceiverPokemonSelect_GetResult(support->select)) {
        case LOCAL_XTRANSCEIVER_POKEMON_SELECT_DECIDE:
            LocalXtransceiverPokemonSelect_SetActive(support->select, FALSE);
            support->step = LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_EXPLAIN;
            break;
        case LOCAL_XTRANSCEIVER_POKEMON_SELECT_CANCEL:
            support->step = LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_CANCEL;
            break;
        }
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_CANCEL:
        LocalXtransceiverPokemonSelect_Free(support->select);
        support->select = NULL;
        support->step = LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_PROMPT;
        return TRUE;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_EXPLAIN: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        PartyPkm *pkm = LocalXtransceiverPokemonSelect_GetPkm(support->select);
        u32 happiness = PokemonParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL);

        if (happiness == 0) {
            messageId = 31;
        } else if (happiness >= 1 && happiness <= 49) {
            messageId = 32;
        } else if (happiness >= 50 && happiness <= 99) {
            messageId = 33;
        } else if (happiness >= 100 && happiness <= 149) {
            messageId = 34;
        } else if (happiness >= 150 && happiness <= 199) {
            messageId = 35;
        } else if (happiness >= 200 && happiness <= 254) {
            messageId = 36;
        } else {
            messageId = 37;
        }
        LocalXtransceiverMessage_SetPlayerName(setup->message, support->gameData);
        LocalXtransceiverMessage_SetPokemonNickname(setup->message, pkm, 1);
        LocalXtransceiverFace_Talk(face, messageData, messageId);
        support->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_WAIT_EXPLANATION:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            support->step = LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_PROMPT;
        }
        break;
    }
    return FALSE;
}

static BOOL LocalXtransceiverSupport_EffortValues(LocalXtransceiverPerson *person,
                                                  const LocalXtransceiverPersonSetup *setup, void *work) {
    LocalXtransceiverSupport *support = work;
    int count = 0;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);
    int i;

    switch (support->step) {
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_PROMPT:
        LocalXtransceiverFace_Talk(face, LocalXtransceiverMessage_GetTalkMessageData(setup->message), 38);
        support->step++;
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_WAIT_PROMPT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            support->timer = 0;
            support->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_DELAY:
        if (support->timer++ > 15) {
            support->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_OPEN_PARTY:
        if (support->select != NULL) {
            LocalXtransceiverPokemonSelect_SetActive(support->select, TRUE);
            LocalXtransceiverPokemonSelect_Restart(support->select);
        } else {
            LocalXtransceiverPokemonSelectSetup selectSetup;

            MI_CpuFill8(&selectSetup, 0, sizeof(selectSetup));
            selectSetup.message = setup->message;
            selectSetup.unit = setup->unit;
            selectSetup.party = GameData_GetParty(support->gameData);
            support->select = LocalXtransceiverPokemonSelect_Create(&selectSetup, support->heapId);
        }
        support->step++;
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_SELECT:
        LocalXtransceiverPokemonSelect_Main(support->select);
        switch (LocalXtransceiverPokemonSelect_GetResult(support->select)) {
        case LOCAL_XTRANSCEIVER_POKEMON_SELECT_DECIDE:
            LocalXtransceiverPokemonSelect_SetActive(support->select, FALSE);
            support->step = LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_EXPLAIN;
            break;
        case LOCAL_XTRANSCEIVER_POKEMON_SELECT_CANCEL:
            support->step = LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_CANCEL;
            break;
        }
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_CANCEL:
        LocalXtransceiverPokemonSelect_Free(support->select);
        support->select = NULL;
        support->step = LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_PROMPT;
        return TRUE;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_EXPLAIN: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        PartyPkm *pkm = LocalXtransceiverPokemonSelect_GetPkm(support->select);

        // Whether it can still get effort values
        for (i = 0; i < EV_STAT_COUNT; i++) {
            count += PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + i, NULL);
        }
        if (count == EV_TOTAL_MAX) {
            count = 40;
        } else {
            count = 39;
        }
        LocalXtransceiverMessage_SetPlayerName(setup->message, support->gameData);
        LocalXtransceiverMessage_SetPokemonNickname(setup->message, pkm, 1);
        LocalXtransceiverFace_Talk(face, messageData, count);
        support->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_WAIT_EXPLANATION:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            support->step = LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_EXPLAIN_FULL_STATS;
        }
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_EXPLAIN_FULL_STATS: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        PartyPkm *pkm = LocalXtransceiverPokemonSelect_GetPkm(support->select);
        int total = 0;
        u32 messageId;

        // The stats that are full, of which there can be two
        for (i = 0; i < EV_STAT_COUNT; i++) {
            u32 value = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + i, NULL);
            int statMessage = 43 + i;

            total += value;
            if (value >= EV_STAT_MAX) {
                LocalXtransceiverMessage_SetWord(setup->message, messageData, statMessage, count);
                count++;
            }
        }
        if (count == 1) {
            if (total == EV_TOTAL_MAX) {
                messageId = 41;
            } else {
                messageId = 49;
            }
        } else if (count == 2) {
            if (total == EV_TOTAL_MAX) {
                messageId = 42;
            } else {
                messageId = 50;
            }
        } else {
            support->step = LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_PROMPT;
            break;
        }
        LocalXtransceiverFace_Talk(face, messageData, messageId);
        support->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_WAIT_FULL_STATS:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            support->step = LOCAL_XTRANSCEIVER_SUPPORT_EXPLAIN_PROMPT;
        }
        break;
    }
    return FALSE;
}

static BOOL LocalXtransceiverSupport_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    LocalXtransceiverSupport *support = work;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (support->step) {
    case LOCAL_XTRANSCEIVER_SUPPORT_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);

        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetByeMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_SUPPORT));
        support->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_SUPPORT_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            support->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SUPPORT_TALK_FINISH:
        support->step = LOCAL_XTRANSCEIVER_SUPPORT_TALK_START;
        LocalXtransceiverPerson_End(person);
        return TRUE;
    }
    return FALSE;
}
