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
#include "system/system_game_data.h"
#include "system/system_zone_data.h"

// A message starts, waits for its face, then finishes
enum {
    LOCAL_TVT_MOTHER_TALK_START,
    LOCAL_TVT_MOTHER_TALK_WAIT,
    LOCAL_TVT_MOTHER_TALK_FINISH,
};

// What the player's mother says in a call on the Xtransceiver, named after the ROM's "local_tvt_person_mother.c":
// she tells about the place the player is at

struct LocalTvtMother {
    int step;
    u32 timer;
    GameData *gameData;
    // The bank of what she says about each place, by the message of the place's name
    MsgData *placeMsgData;
    u16 heapId;
};

static LocalTvtMother *LocalTvtMother_Create(GameData *gameData, HeapID heapId);
static void LocalTvtMother_Free(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work);
static BOOL LocalTvtMother_Greet(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work);
static BOOL LocalTvtMother_Chat(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work);
static BOOL LocalTvtMother_Place(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work);
static BOOL LocalTvtMother_Bye(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work);

void LocalTvtMother_Setup(LocalTvtPersonFuncs *funcs, LocalTvtMessage *message, MsgData *msgData, GameData *gameData,
                          HeapID heapId) {
    MI_CpuFill8(funcs, 0, sizeof(LocalTvtPersonFuncs));
    funcs->work = LocalTvtMother_Create(gameData, heapId);
    funcs->free = LocalTvtMother_Free;
    funcs->greet = LocalTvtMother_Greet;
    funcs->msgData = msgData;
    funcs->topics[0] = LocalTvtMother_Chat;
    funcs->topicNames[0] = 52;
    funcs->topics[1] = LocalTvtMother_Place;
    funcs->topicNames[1] = 53;
    funcs->topics[2] = LocalTvtMother_Bye;
    funcs->topicNames[2] = 54;
    funcs->topicCount = 3;
    funcs->menuMsg = 55;
    LocalTvtMessage_SetPlaceName(message, gameData, 0);
}

static LocalTvtMother *LocalTvtMother_Create(GameData *gameData, HeapID heapId) {
    LocalTvtMother *mother = GFL_HeapAllocate(heapId, sizeof(LocalTvtMother), TRUE, "local_tvt_person_mother.c", 122);

    mother->heapId = heapId;
    mother->gameData = gameData;
    mother->placeMsgData = GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_XTRANSCEIVER_CALL_MOTHER, heapId);
    return mother;
}

static void LocalTvtMother_Free(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work) {
    LocalTvtMother *mother = work;

    GFL_MsgDataFree(mother->placeMsgData);
    GFL_HeapFree(mother);
}

static BOOL LocalTvtMother_Greet(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work) {
    LocalTvtMother *mother = work;
    MsgData *msgData = NULL;
    LocalTvtFace *face = LocalTvtChara_GetFace(setup->chara, 0);

    switch (mother->step) {
    case LOCAL_TVT_MOTHER_TALK_START:
        msgData = LocalTvtMessage_GetTalkMsgData(setup->message);
        LocalTvtFace_Talk(face, msgData, LocalTvtCallData_GetGreetingMsg(setup->callData, LOCAL_TVT_CALL_MOTHER));
        mother->step++;
        break;
    case LOCAL_TVT_MOTHER_TALK_WAIT:
        if (LocalTvtFace_UpdateTalk(face, setup->chara)) {
            mother->step++;
        }
        break;
    case LOCAL_TVT_MOTHER_TALK_FINISH:
        mother->step = LOCAL_TVT_MOTHER_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalTvtMother_Chat(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work) {
    LocalTvtMother *mother = work;
    MsgData *msgData = NULL;
    LocalTvtFace *face = LocalTvtChara_GetFace(setup->chara, 0);

    switch (mother->step) {
    case LOCAL_TVT_MOTHER_TALK_START:
        msgData = LocalTvtMessage_GetTalkMsgData(setup->message);
        LocalTvtFace_Talk(face, msgData, LocalTvtCallData_GetChatMsg(setup->callData, LOCAL_TVT_CALL_MOTHER));
        mother->step++;
        break;
    case LOCAL_TVT_MOTHER_TALK_WAIT:
        if (LocalTvtFace_UpdateTalk(face, setup->chara)) {
            mother->step++;
        }
        break;
    case LOCAL_TVT_MOTHER_TALK_FINISH:
        mother->step = LOCAL_TVT_MOTHER_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalTvtMother_Place(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work) {
    LocalTvtMother *mother = work;
    MsgData *msgData = NULL;
    LocalTvtFace *face = LocalTvtChara_GetFace(setup->chara, 0);

    switch (mother->step) {
    case LOCAL_TVT_MOTHER_TALK_START:
        msgData = LocalTvtMessage_GetTalkMsgData(setup->message);
        LocalTvtFace_Talk(face, mother->placeMsgData,
                          ZoneData_GetPlaceNameID(PlayerState_GetZoneID(GameData_GetPlayerState(mother->gameData))));
        mother->step++;
        break;
    case LOCAL_TVT_MOTHER_TALK_WAIT:
        if (LocalTvtFace_UpdateTalk(face, setup->chara)) {
            mother->step++;
        }
        break;
    case LOCAL_TVT_MOTHER_TALK_FINISH:
        mother->step = LOCAL_TVT_MOTHER_TALK_START;
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalTvtMother_Bye(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work) {
    LocalTvtMother *mother = work;
    LocalTvtFace *face = LocalTvtChara_GetFace(setup->chara, 0);

    switch (mother->step) {
    case LOCAL_TVT_MOTHER_TALK_START: {
        MsgData *msgData = LocalTvtMessage_GetTalkMsgData(setup->message);

        LocalTvtFace_Talk(face, msgData, LocalTvtCallData_GetByeMsg(setup->callData, LOCAL_TVT_CALL_MOTHER));
        mother->step++;
        break;
    }
    case LOCAL_TVT_MOTHER_TALK_WAIT:
        if (LocalTvtFace_UpdateTalk(face, setup->chara)) {
            mother->step++;
        }
        break;
    case LOCAL_TVT_MOTHER_TALK_FINISH:
        mother->step = LOCAL_TVT_MOTHER_TALK_START;
        LocalTvtPerson_End(person);
        return TRUE;
    }
    return FALSE;
}
