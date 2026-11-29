// The ROM names this file local_tvt_person_rival.c.
#include "communication/xtransceiver/local/local_person_rival.h"
#include "types.h"
#include "communication/xtransceiver/local/local_call_data.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_person.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"

// A message starts, waits for its face, then finishes
enum {
    LOCAL_XTRANSCEIVER_RIVAL_TALK_START,
    LOCAL_XTRANSCEIVER_RIVAL_TALK_WAIT,
    LOCAL_XTRANSCEIVER_RIVAL_TALK_FINISH,
};

// What the rival says in a call on the Xtransceiver, named after the ROM's "local_tvt_person_rival.c"

struct LocalXtransceiverRival {
    int step;
    u32 timer;
    GameData *gameData;
    u16 heapId;
};

static LocalXtransceiverRival *LocalXtransceiverRival_Create(GameData *gameData, HeapID heapId);
static void LocalXtransceiverRival_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work);
static BOOL LocalXtransceiverRival_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);
static BOOL LocalXtransceiverRival_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work);
static BOOL LocalXtransceiverRival_Extra(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);
static BOOL LocalXtransceiverRival_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                       void *work);

void LocalXtransceiverRival_Setup(LocalXtransceiverPersonFuncs *funcs, MessageData *messageData, GameData *gameData,
                                  HeapID heapId) {
    MI_CpuFill8(funcs, 0, sizeof(LocalXtransceiverPersonFuncs));
    funcs->work = LocalXtransceiverRival_Create(gameData, heapId);
    funcs->messageData = messageData;
    funcs->free = LocalXtransceiverRival_Free;
    funcs->greet = LocalXtransceiverRival_Greet;
    funcs->topics[0] = LocalXtransceiverRival_Chat;
    funcs->topicNames[0] = 15;
    funcs->topics[1] = LocalXtransceiverRival_Extra;
    funcs->topicNames[1] = 16;
    funcs->topics[2] = LocalXtransceiverRival_Bye;
    funcs->topicNames[2] = 17;
    funcs->topicCount = 3;
    funcs->menuMessage = 18;
}

static LocalXtransceiverRival *LocalXtransceiverRival_Create(GameData *gameData, HeapID heapId) {
    LocalXtransceiverRival *rival =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverRival), TRUE, "local_tvt_person_rival.c", 108);

    rival->heapId = heapId;
    rival->gameData = gameData;
    return rival;
}

static void LocalXtransceiverRival_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work) {
    GFL_HeapFree(work);
}

static BOOL LocalXtransceiverRival_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    LocalXtransceiverRival *rival = work;
    MessageData *messageData = NULL;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (rival->step) {
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_START:
        messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetGreetingMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_RIVAL));
        rival->step++;
        break;
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            rival->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_FINISH:
        rival->step = LOCAL_XTRANSCEIVER_RIVAL_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverRival_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work) {
    LocalXtransceiverRival *rival = work;
    MessageData *messageData = NULL;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (rival->step) {
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_START:
        messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetChatMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_RIVAL));
        rival->step++;
        break;
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            rival->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_FINISH:
        rival->step = LOCAL_XTRANSCEIVER_RIVAL_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverRival_Extra(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    LocalXtransceiverRival *rival = work;
    MessageData *messageData = NULL;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (rival->step) {
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_START:
        messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        LocalXtransceiverFace_Talk(
            face, messageData,
            LocalXtransceiverCallData_GetExtraMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_RIVAL));
        rival->step++;
        break;
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            rival->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_FINISH:
        rival->step = LOCAL_XTRANSCEIVER_RIVAL_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverRival_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                       void *work) {
    LocalXtransceiverRival *rival = work;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (rival->step) {
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);

        LocalXtransceiverFace_Talk(
            face, messageData, LocalXtransceiverCallData_GetByeMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_RIVAL));
        rival->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            rival->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_RIVAL_TALK_FINISH:
        rival->step = LOCAL_XTRANSCEIVER_RIVAL_TALK_START;
        LocalXtransceiverPerson_End(person);
        return TRUE;
    }
    return FALSE;
}
