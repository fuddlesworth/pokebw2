// The ROM names this file local_tvt_person_secret.c.
#include "communication/xtransceiver/local/local_person_secret.h"
#include "types.h"
#include "communication/xtransceiver/local/local_call_data.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_person.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "constants/types.h"
#include "constants/vars.h"
#include "field/event/event_survey.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_survey.h"

// The steps of LocalXtransceiverSecret_WholeCall
enum {
    LOCAL_XTRANSCEIVER_SECRET_WHOLE_CALL_GREETING,
    LOCAL_XTRANSCEIVER_SECRET_WHOLE_CALL_CHAT,
    LOCAL_XTRANSCEIVER_SECRET_WHOLE_CALL_BYE,
    LOCAL_XTRANSCEIVER_SECRET_WHOLE_CALL_FINISH,
};

// The steps of LocalXtransceiverSecret_Chat
enum {
    LOCAL_XTRANSCEIVER_SECRET_CHAT_CHAT,
    LOCAL_XTRANSCEIVER_SECRET_CHAT_BYE,
    LOCAL_XTRANSCEIVER_SECRET_CHAT_FINISH,
};

// A message starts, waits for its face, then finishes
enum {
    LOCAL_XTRANSCEIVER_SECRET_TALK_START,
    LOCAL_XTRANSCEIVER_SECRET_TALK_WAIT,
    LOCAL_XTRANSCEIVER_SECRET_TALK_FINISH,
};

// What the person of LOCAL_XTRANSCEIVER_CALL_SECRET says in a call on the Xtransceiver, named after the ROM's
// "local_tvt_person_secret.c". The player learns who the person is over many calls: the count of calls made picks
// a stage, which has the kind of call, the face and how long the person lets it ring. The first calls each ask
// about an answer the player gave in a survey

// The last count of calls, which has no more to say
#define SECRET_CALL_MAX 51
// The first calls each talk about a survey answer
#define SECRET_SURVEY_CALLS 8
// The calls that talk about the player's badges and first Pokémon
#define SECRET_CALL_BADGES 8
#define SECRET_CALL_STARTER 21
// The messages of the other gender's person come this far after
#define SECRET_MESSAGE_OTHER_GENDER 78

// The kinds of call of a stage
enum {
    SECRET_CALL_TOPICS,
    SECRET_CALL_SURVEY,
    SECRET_CALL_SHORT,
    SECRET_CALL_RANDOM,
    SECRET_CALL_4,
};

struct LocalXtransceiverSecret {
    int step;
    int talkStep;
    BOOL chatted;
    u32 chatMessage;
    u32 unk10;
    GameData *gameData;
    BOOL unk18;
    u16 heapId;
    u8 *surveyAnswers;
};

struct LocalXtransceiverSecretStage {
    int callCountMin;
    int callCountMax;
    u32 callType;
    u32 face;
    u32 meeting;
    u32 canCall;
    u32 ringCount;
};

static LocalXtransceiverSecret *LocalXtransceiverSecret_Create(GameData *gameData, BOOL unk, HeapID heapId);
static void LocalXtransceiverSecret_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);
static BOOL LocalXtransceiverSecret_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work);
static BOOL LocalXtransceiverSecret_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work);
static BOOL LocalXtransceiverSecret_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work);
static BOOL LocalXtransceiverSecret_TalkGreeting(LocalXtransceiverPerson *person,
                                                 const LocalXtransceiverPersonSetup *setup,
                                                 LocalXtransceiverSecret *secret, int *step);
static BOOL LocalXtransceiverSecret_TalkChat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                             LocalXtransceiverSecret *secret, int *step);
static BOOL LocalXtransceiverSecret_TalkBye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                            LocalXtransceiverSecret *secret, int *step);
static BOOL LocalXtransceiverSecret_ShortCall(LocalXtransceiverPerson *person,
                                              const LocalXtransceiverPersonSetup *setup, void *work);
static BOOL LocalXtransceiverSecret_WholeCall(LocalXtransceiverPerson *person,
                                              const LocalXtransceiverPersonSetup *setup, void *work);
static u32 LocalXtransceiverSecret_GetMeeting(LocalXtransceiverCallData *data);
static u32 LocalXtransceiverSecret_GetChatMessage(u8 *surveyAnswers, LocalXtransceiverCallData *data,
                                                  LocalXtransceiverMessage *message);
static void LocalXtransceiverSecret_SetWords(LocalXtransceiverCallData *data, LocalXtransceiverMessage *message,
                                             u32 callCount, u32 answerMessage, BOOL answered);
static u16 LocalXtransceiverSecret_GetSurveyChatMessage(LocalXtransceiverCallData *data, u16 person, BOOL answered);
static u32 LocalXtransceiverSecret_GetRandomChatMessage(LocalXtransceiverCallData *data, u32 callCount);
static void LocalXtransceiverSecret_GetSurveyAnswer(u8 *surveyAnswers, u8 callCount, u32 *answerMessage, BOOL *answered,
                                                    BOOL *asked);
static u32 LocalXtransceiverSecret_GetStageCallType(u32 stage);
static u32 LocalXtransceiverSecret_GetStageFace(u32 stage);
static u32 LocalXtransceiverSecret_GetStageMeeting(u32 stage);
static u32 LocalXtransceiverSecret_GetStageRingCount(u32 stage);

// The types of the first Pokémon, by the work that keeps which one the player chose
static const u32 sLocalXtransceiverStarterTypes[] = { TYPE_GRASS, TYPE_FIRE, TYPE_WATER };

// The survey question each of the first calls talks about
static const u32 sLocalXtransceiverSecretQuestions[SECRET_SURVEY_CALLS] = { 1, 25, 28, 20, 7, 19, 2, 12 };

// clang-format off
static const LocalXtransceiverSecretStage sLocalXtransceiverSecretStages[] = {
    { 0, 8, SECRET_CALL_SURVEY, 0, 0, FALSE, 2 },   { 9, 9, SECRET_CALL_4, 0, 3, FALSE, 2 },
    { 10, 28, SECRET_CALL_TOPICS, 1, 0, TRUE, 2 },  { 29, 29, SECRET_CALL_TOPICS, 3, 1, TRUE, 2 },
    { 30, 38, SECRET_CALL_RANDOM, 3, 2, TRUE, 2 },  { 39, 39, SECRET_CALL_TOPICS, 0, 0, TRUE, 4 },
    { 40, 48, SECRET_CALL_RANDOM, 3, 2, TRUE, 2 },  { 49, 49, SECRET_CALL_SHORT, 2, 0, TRUE, 4 },
    { 50, 50, SECRET_CALL_TOPICS, 3, 0, TRUE, 2 },  { 51, 51, SECRET_CALL_RANDOM, 3, 2, TRUE, 2 },
};

// clang-format on

void LocalXtransceiverSecret_Setup(LocalXtransceiverPersonFuncs *funcs, MessageData *messageData, GameData *gameData,
                                   LocalXtransceiverCallData *callData, BOOL unk, HeapID heapId) {
    u32 callType;
    BOOL male;

    MI_CpuFill8(funcs, 0, sizeof(LocalXtransceiverPersonFuncs));
    funcs->work = LocalXtransceiverSecret_Create(gameData, unk, heapId);
    funcs->free = LocalXtransceiverSecret_Free;
    callType = LocalXtransceiverSecret_GetStageCallType(LocalXtransceiverSecret_GetStage(
        LocalXtransceiverCallData_GetCallCount(callData, LOCAL_XTRANSCEIVER_CALL_SECRET)));
    male = LocalXtransceiverCallData_IsPlayerMale(callData);
    if (callType == SECRET_CALL_SHORT) {
        funcs->greet = LocalXtransceiverSecret_ShortCall;
        return;
    }
    if (callType == SECRET_CALL_4 || callType == SECRET_CALL_SURVEY) {
        funcs->greet = LocalXtransceiverSecret_WholeCall;
        return;
    }
    funcs->greet = LocalXtransceiverSecret_Greet;
    funcs->topics[0] = LocalXtransceiverSecret_Chat;
    funcs->topicNames[0] = 56;
    funcs->topics[1] = LocalXtransceiverSecret_Bye;
    funcs->topicNames[1] = 57;
    funcs->topicCount = 2;
    funcs->menuMessage = LocalXtransceiverCallData_GetExtraMessage(callData, LOCAL_XTRANSCEIVER_CALL_SECRET);
    if (male == TRUE) {
        funcs->menuMessage += SECRET_MESSAGE_OTHER_GENDER;
    }
    funcs->messageData = messageData;
}

u16 LocalXtransceiverSecret_GetFacePerson(LocalXtransceiverCallData *data) {
    BOOL male = LocalXtransceiverCallData_IsPlayerMale(data);
    u16 person;

    switch (LocalXtransceiverSecret_GetStageFace(LocalXtransceiverSecret_GetStage(
        LocalXtransceiverCallData_GetCallCount(data, LOCAL_XTRANSCEIVER_CALL_SECRET)))) {
    case 0:
    default:
        person = 8;
        break;
    case 1:
        person = 9;
        if (male) {
            person = 10;
        }
        break;
    case 2:
        person = 6;
        if (male) {
            person = 7;
        }
        break;
    case 3:
        person = 11;
        if (male) {
            person = 12;
        }
        break;
    }
    return person;
}

u16 LocalXtransceiverSecret_GetNameMessage(LocalXtransceiverCallData *data) {
    BOOL male = LocalXtransceiverCallData_IsPlayerMale(data);
    u16 messageId;

    if (LocalXtransceiverCallData_IsSecretUnknown(data)) {
        return 8;
    }
    messageId = 9;
    if (male) {
        messageId = 10;
    }
    return messageId;
}

static LocalXtransceiverSecret *LocalXtransceiverSecret_Create(GameData *gameData, BOOL unk, HeapID heapId) {
    LocalXtransceiverSecret *secret =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverSecret), TRUE, "local_tvt_person_secret.c", 248);

    secret->heapId = heapId;
    secret->gameData = gameData;
    secret->surveyAnswers = SurveySave_GetOwnAnswers(SurveySave_Get(GameData_GetSaveControl(gameData)));
    secret->unk18 = unk;
    return secret;
}

static void LocalXtransceiverSecret_Free(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    GFL_HeapFree(work);
}

static BOOL LocalXtransceiverSecret_Greet(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                          void *work) {
    LocalXtransceiverSecret *secret = work;

    return LocalXtransceiverSecret_TalkGreeting(person, setup, secret, &secret->step);
}

static BOOL LocalXtransceiverSecret_Chat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                         void *work) {
    LocalXtransceiverSecret *secret = work;

    switch (secret->step) {
    case LOCAL_XTRANSCEIVER_SECRET_CHAT_CHAT:
        if (LocalXtransceiverSecret_TalkChat(person, setup, secret, &secret->talkStep)) {
            secret->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SECRET_CHAT_BYE:
        if (LocalXtransceiverSecret_TalkBye(person, setup, secret, &secret->talkStep)) {
            secret->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SECRET_CHAT_FINISH:
        secret->step = LOCAL_XTRANSCEIVER_SECRET_CHAT_CHAT;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverSecret_Bye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                        void *work) {
    LocalXtransceiverSecret *secret = work;

    return LocalXtransceiverSecret_TalkBye(person, setup, secret, &secret->step);
}

static BOOL LocalXtransceiverSecret_TalkGreeting(LocalXtransceiverPerson *person,
                                                 const LocalXtransceiverPersonSetup *setup,
                                                 LocalXtransceiverSecret *secret, int *step) {
    u32 messageId = 0;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (*step) {
    case LOCAL_XTRANSCEIVER_SECRET_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        BOOL male = LocalXtransceiverCallData_IsPlayerMale(setup->callData);

        messageId = LocalXtransceiverCallData_GetGreetingMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_SECRET);
        LocalXtransceiverMessage_SetPlayerName(setup->message, LocalXtransceiverCallData_GetGameData(setup->callData));
        if (male == TRUE) {
            messageId += SECRET_MESSAGE_OTHER_GENDER;
        }
        LocalXtransceiverFace_Talk(face, messageData, messageId);
        (*step)++;
        break;
    }
    case LOCAL_XTRANSCEIVER_SECRET_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SECRET_TALK_FINISH:
        *step = LOCAL_XTRANSCEIVER_SECRET_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverSecret_TalkChat(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                             LocalXtransceiverSecret *secret, int *step) {
    BOOL male = FALSE;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (*step) {
    case LOCAL_XTRANSCEIVER_SECRET_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        u32 messageId;

        male = LocalXtransceiverCallData_IsPlayerMale(setup->callData);
        LocalXtransceiverCallData_ClearMeetingIfMet(setup->callData);
        // The same message again if the player asks again in this call
        if (!secret->chatted) {
            secret->chatMessage =
                LocalXtransceiverSecret_GetChatMessage(secret->surveyAnswers, setup->callData, setup->message);
        }
        messageId = secret->chatMessage;
        if (male == TRUE) {
            messageId += SECRET_MESSAGE_OTHER_GENDER;
        }
        LocalXtransceiverFace_Talk(face, messageData, messageId);
        secret->chatted = TRUE;
        (*step)++;
        break;
    }
    case LOCAL_XTRANSCEIVER_SECRET_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SECRET_TALK_FINISH:
        *step = LOCAL_XTRANSCEIVER_SECRET_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverSecret_TalkBye(LocalXtransceiverPerson *person, const LocalXtransceiverPersonSetup *setup,
                                            LocalXtransceiverSecret *secret, int *step) {
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (*step) {
    case LOCAL_XTRANSCEIVER_SECRET_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        BOOL male = LocalXtransceiverCallData_IsPlayerMale(setup->callData);
        u16 messageId = LocalXtransceiverCallData_GetByeMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_SECRET);
        u32 meeting = LocalXtransceiverSecret_GetMeeting(setup->callData);

        if ((meeting == 1 || meeting == 2) && secret->chatted) {
            messageId = 245;
        }
        if (male == TRUE) {
            messageId += SECRET_MESSAGE_OTHER_GENDER;
        }
        LocalXtransceiverFace_Talk(face, messageData, messageId);
        (*step)++;
        break;
    }
    case LOCAL_XTRANSCEIVER_SECRET_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SECRET_TALK_FINISH:
        *step = LOCAL_XTRANSCEIVER_SECRET_TALK_START;
        // A call counts once the person has chatted
        if (secret->chatted) {
            u32 meeting;

            LocalXtransceiverSecret_GetStage(
                LocalXtransceiverCallData_GetCallCount(setup->callData, LOCAL_XTRANSCEIVER_CALL_SECRET));
            meeting = LocalXtransceiverSecret_GetMeeting(setup->callData);
            if (meeting != 0) {
                LocalXtransceiverCallData_SetMeeting(setup->callData, meeting);
                if (meeting == 1 || meeting == 2) {
                    LocalXtransceiverCallData_SetMeetingToday(setup->callData);
                }
            }
            LocalXtransceiverCallData_AddCall(setup->callData, LOCAL_XTRANSCEIVER_CALL_SECRET, SECRET_CALL_MAX);
        }
        GameData_DrawSecretCallZones(secret->gameData);
        LocalXtransceiverPerson_End(person);
        return TRUE;
    }
    return FALSE;
}

// A call that is over after one message
static BOOL LocalXtransceiverSecret_ShortCall(LocalXtransceiverPerson *person,
                                              const LocalXtransceiverPersonSetup *setup, void *work) {
    LocalXtransceiverSecret *secret = work;
    u32 messageId = 0;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(setup->character, 0);

    switch (secret->step) {
    case LOCAL_XTRANSCEIVER_SECRET_TALK_START: {
        MessageData *messageData = LocalXtransceiverMessage_GetTalkMessageData(setup->message);
        BOOL male = LocalXtransceiverCallData_IsPlayerMale(setup->callData);

        messageId = LocalXtransceiverCallData_GetChatMessage(setup->callData, LOCAL_XTRANSCEIVER_CALL_SECRET);
        if (male == TRUE) {
            messageId += SECRET_MESSAGE_OTHER_GENDER;
        }
        LocalXtransceiverFace_Talk(face, messageData, messageId);
        secret->step++;
        break;
    }
    case LOCAL_XTRANSCEIVER_SECRET_TALK_WAIT:
        if (LocalXtransceiverFace_UpdateTalk(face, setup->character)) {
            secret->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SECRET_TALK_FINISH:
        secret->step = LOCAL_XTRANSCEIVER_SECRET_TALK_START;
        LocalXtransceiverCallData_AddCall(setup->callData, LOCAL_XTRANSCEIVER_CALL_SECRET, SECRET_CALL_MAX);
        LocalXtransceiverPerson_End(person);
        return TRUE;
    }
    return FALSE;
}

// A call without a menu: the greeting, the chat and the goodbye
static BOOL LocalXtransceiverSecret_WholeCall(LocalXtransceiverPerson *person,
                                              const LocalXtransceiverPersonSetup *setup, void *work) {
    LocalXtransceiverSecret *secret = work;

    switch (secret->step) {
    case LOCAL_XTRANSCEIVER_SECRET_WHOLE_CALL_GREETING:
        if (LocalXtransceiverSecret_TalkGreeting(person, setup, secret, &secret->talkStep)) {
            secret->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SECRET_WHOLE_CALL_CHAT:
        if (LocalXtransceiverSecret_TalkChat(person, setup, secret, &secret->talkStep)) {
            secret->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SECRET_WHOLE_CALL_BYE:
        if (LocalXtransceiverSecret_TalkBye(person, setup, secret, &secret->talkStep)) {
            secret->step++;
        }
        break;
    case LOCAL_XTRANSCEIVER_SECRET_WHOLE_CALL_FINISH:
        secret->step = LOCAL_XTRANSCEIVER_SECRET_WHOLE_CALL_GREETING;
        return TRUE;
    }
    return FALSE;
}

static u32 LocalXtransceiverSecret_GetMeeting(LocalXtransceiverCallData *data) {
    u32 meeting = LocalXtransceiverSecret_GetStageMeeting(
        LocalXtransceiverSecret_GetStage(LocalXtransceiverCallData_GetCallCount(data, LOCAL_XTRANSCEIVER_CALL_SECRET)));

    if (LocalXtransceiverCallData_IsMeetingToday(data)) {
        meeting = 0;
    }
    return meeting;
}

static u32 LocalXtransceiverSecret_GetChatMessage(u8 *surveyAnswers, LocalXtransceiverCallData *data,
                                                  LocalXtransceiverMessage *message) {
    u32 callCount;
    u32 callType;
    u32 meeting;
    BOOL answered;
    BOOL asked;
    u32 answerMessage;

    LocalXtransceiverCallData_IsPlayerMale(data);
    callCount = LocalXtransceiverCallData_GetCallCount(data, LOCAL_XTRANSCEIVER_CALL_SECRET);
    callType = LocalXtransceiverSecret_GetStageCallType(LocalXtransceiverSecret_GetStage(callCount));
    meeting = LocalXtransceiverSecret_GetMeeting(data);
    LocalXtransceiverSecret_GetSurveyAnswer(surveyAnswers, callCount, &answerMessage, &answered, &asked);
    LocalXtransceiverSecret_SetWords(data, message, callCount, answerMessage, answered);
    if (meeting == 2) {
        return 244;
    }
    switch (callType) {
    case SECRET_CALL_TOPICS:
    case SECRET_CALL_SHORT:
    case SECRET_CALL_4:
    default:
        return LocalXtransceiverCallData_GetChatMessage(data, LOCAL_XTRANSCEIVER_CALL_SECRET);
    case SECRET_CALL_SURVEY:
        if (asked) {
            return LocalXtransceiverSecret_GetSurveyChatMessage(data, LOCAL_XTRANSCEIVER_CALL_SECRET, answered);
        }
        return LocalXtransceiverCallData_GetChatMessage(data, LOCAL_XTRANSCEIVER_CALL_SECRET);
    case SECRET_CALL_RANDOM:
        return LocalXtransceiverSecret_GetRandomChatMessage(data, callCount);
    }
}

static void LocalXtransceiverSecret_SetWords(LocalXtransceiverCallData *data, LocalXtransceiverMessage *message,
                                             u32 callCount, u32 answerMessage, BOOL answered) {
    GameData *gameData = LocalXtransceiverCallData_GetGameData(data);

    LocalXtransceiverMessage_SetPlayerName(message, gameData);
    if (callCount == SECRET_CALL_BADGES) {
        LocalXtransceiverMessage_SetNumber(message, LocalXtransceiverCallData_GetBadgeCount(data), 1, 1);
    } else if (callCount == SECRET_CALL_STARTER) {
        u16 *starter = EventWork_GetWorkPtr(GameData_GetEventWork(gameData), EVENT_WORK_STARTER);
        MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_TYPE_NAMES,
                                                             HEAPID_TAIL(HEAPID_LOCAL_XTRANSCEIVER));

        LocalXtransceiverMessage_SetWord(message, messageData, sLocalXtransceiverStarterTypes[*starter], 1);
        GFL_MessageDataFree(messageData);
    } else if (callCount < SECRET_SURVEY_CALLS && answered) {
        LocalXtransceiverMessage_SetSurveyAnswer(message, 1, answerMessage);
    }
}

// The message after the one of the question if the player hasn't answered it
static u16 LocalXtransceiverSecret_GetSurveyChatMessage(LocalXtransceiverCallData *data, u16 person, BOOL answered) {
    u16 messageId = LocalXtransceiverCallData_GetChatMessage(data, LOCAL_XTRANSCEIVER_CALL_SECRET);

    if (!answered) {
        messageId++;
    }
    return messageId;
}

static u32 LocalXtransceiverSecret_GetRandomChatMessage(LocalXtransceiverCallData *data, u32 callCount) {
    if (GFL_RandomLC(2) != 0) {
        return GFL_RandomLC(9) + 223;
    }
    return GFL_RandomLC(9) + 233;
}

static void LocalXtransceiverSecret_GetSurveyAnswer(u8 *surveyAnswers, u8 callCount, u32 *answerMessage, BOOL *answered,
                                                    BOOL *asked) {
    u32 question;
    u32 answer;

    if (callCount >= SECRET_SURVEY_CALLS) {
        *asked = FALSE;
        return;
    }
    question = sLocalXtransceiverSecretQuestions[callCount];
    answer = SurveySave_ReadAnswer(surveyAnswers, question);
    *asked = TRUE;
    if (answer == 0) {
        *answerMessage = 0;
        *answered = FALSE;
        return;
    }
    *answerMessage = GetSurveyAnswerMessageID(question, answer - 1);
    *answered = TRUE;
}

u32 LocalXtransceiverSecret_GetRingCount(LocalXtransceiverCallData *data) {
    return LocalXtransceiverSecret_GetStageRingCount(
        LocalXtransceiverSecret_GetStage(LocalXtransceiverCallData_GetCallCount(data, LOCAL_XTRANSCEIVER_CALL_SECRET)));
}

u32 LocalXtransceiverSecret_GetStage(int callCount) {
    u32 i;

    if (callCount >= SECRET_CALL_MAX) {
        return NELEMS(sLocalXtransceiverSecretStages) - 1;
    }
    for (i = 0; i < NELEMS(sLocalXtransceiverSecretStages); i++) {
        const LocalXtransceiverSecretStage *stage = &sLocalXtransceiverSecretStages[i];

        if (stage->callCountMin <= callCount && callCount <= stage->callCountMax) {
            return i;
        }
    }
    return 0;
}

static u32 LocalXtransceiverSecret_GetStageCallType(u32 stage) {
    return sLocalXtransceiverSecretStages[stage].callType;
}

static u32 LocalXtransceiverSecret_GetStageFace(u32 stage) {
    return sLocalXtransceiverSecretStages[stage].face;
}

static u32 LocalXtransceiverSecret_GetStageMeeting(u32 stage) {
    return sLocalXtransceiverSecretStages[stage].meeting;
}

u32 LocalXtransceiverSecret_CanCallStage(u32 stage) {
    return sLocalXtransceiverSecretStages[stage].canCall;
}

static u32 LocalXtransceiverSecret_GetStageRingCount(u32 stage) {
    return sLocalXtransceiverSecretStages[stage].ringCount;
}

u32 LocalXtransceiverSecret_GetStageCount(u32 stage) {
    return NELEMS(sLocalXtransceiverSecretStages);
}
