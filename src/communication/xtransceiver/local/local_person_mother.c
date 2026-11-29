// The ROM names this file local_tvt_person_mother.c.
#include "communication/xtransceiver/local/local_person_mother.h"
#include "types.h"
#include "communication/xtransceiver/local/local_call_data.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_person.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "field/player/player_state.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "system/game/game_data.h"
#include "system/zone/zone_data.h"

// A message starts, waits for its face, then finishes
enum {
    LOCAL_XTRANSCEIVER_MOTHER_TALK_START,
    LOCAL_XTRANSCEIVER_MOTHER_TALK_WAIT,
    LOCAL_XTRANSCEIVER_MOTHER_TALK_FINISH,
};

// What the player's mother says in a call on the Xtransceiver, named after the ROM's "local_tvt_person_mother.c":
// she tells about the place the player is at

struct LocalXtransceiverMother {
    int step;
    u32 timer;
    GameData *gameData;
    // The bank of what she says about each place, by the message of the place's name
    MessageData *placeMessageData;
    u16 heapId;
};

static LocalXtransceiverMother *LocalXtransceiverMother_Create(GameData *gameData, HeapID heapId);
static void LocalXtransceiverMother_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);
static BOOL LocalXtransceiverMother_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work);
static BOOL LocalXtransceiverMother_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);
static BOOL LocalXtransceiverMother_Place(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work);
static BOOL LocalXtransceiverMother_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work);

void LocalXtransceiverMother_Setup(LocalXtransceiverPersonFuncs *funcs, LocalXtransceiverMessage *message,
                                   MessageData *messageData, GameData *gameData, HeapID heapId) {
    MI_CpuFill8(funcs, 0, sizeof(LocalXtransceiverPersonFuncs));
    funcs->work = LocalXtransceiverMother_Create(gameData, heapId);
    funcs->free = LocalXtransceiverMother_Free;
    funcs->greet = LocalXtransceiverMother_Greet;
    funcs->messageData = messageData;
    funcs->topics[0] = LocalXtransceiverMother_Chat;
    funcs->topicNames[0] = 52;
    funcs->topics[1] = LocalXtransceiverMother_Place;
    funcs->topicNames[1] = 53;
    funcs->topics[2] = LocalXtransceiverMother_Bye;
    funcs->topicNames[2] = 54;
    funcs->topicCount = 3;
    funcs->menuMessage = 55;
    LocalXtransceiverMessage_SetPlaceName(message, gameData, 0);
}

static LocalXtransceiverMother *LocalXtransceiverMother_Create(GameData *gameData, HeapID heapId) {
    LocalXtransceiverMother *mother =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverMother), TRUE, "local_tvt_person_mother.c", 122);

    mother->heapId = heapId;
    mother->gameData = gameData;
    mother->placeMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_XTRANSCEIVER_CALL_MOTHER, heapId);
    return mother;
}

static void LocalXtransceiverMother_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    LocalXtransceiverMother *mother = work;

    GFL_MessageDataFree(mother->placeMessageData);
    GFL_HeapFree(mother);
}

static BOOL LocalXtransceiverMother_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work) {
    LocalXtransceiverMother *mother = work;
    MessageData *messageData = NULL;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (mother->step) {
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_START:
        messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetGreetingMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_MOTHER));
        mother->step++;
        break;
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            mother->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_FINISH:
        mother->step = LOCAL_XTRANSCEIVER_MOTHER_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverMother_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    LocalXtransceiverMother *mother = work;
    MessageData *messageData = NULL;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (mother->step) {
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_START:
        messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetChatMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_MOTHER));
        mother->step++;
        break;
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            mother->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_FINISH:
        mother->step = LOCAL_XTRANSCEIVER_MOTHER_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverMother_Place(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work) {
    LocalXtransceiverMother *mother = work;
    MessageData *messageData = NULL;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (mother->step) {
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_START:
        messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        LocalXtransceiverFace_Talk(
            face, mother->placeMessageData,
            ZoneData_GetPlaceNameID(PlayerState_GetZoneID(GameData_GetPlayerState(mother->gameData))));
        mother->step++;
        break;
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            mother->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_FINISH:
        mother->step = LOCAL_XTRANSCEIVER_MOTHER_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverMother_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work) {
    LocalXtransceiverMother *mother = work;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (mother->step) {
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);

        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetByeMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_MOTHER));
        mother->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            mother->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_MOTHER_TALK_FINISH:
        mother->step = LOCAL_XTRANSCEIVER_MOTHER_TALK_START;
        LocalXtransceiverPerson_End(person);
        return TRUE;
    }
    return FALSE;
}
