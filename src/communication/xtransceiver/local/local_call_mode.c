// The ROM names this file local_tvt_callmode.c.
#include "communication/xtransceiver/local/local_call_mode.h"
#include "types.h"
#include "communication/xtransceiver/local/local_call_data.h"
#include "communication/xtransceiver/local/local_call_select.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_person.h"
#include "communication/xtransceiver/local/local_person_cheren.h"
#include "communication/xtransceiver/local/local_person_doctor.h"
#include "communication/xtransceiver/local/local_person_mother.h"
#include "communication/xtransceiver/local/local_person_rival.h"
#include "communication/xtransceiver/local/local_person_secret.h"
#include "communication/xtransceiver/local/local_person_support.h"
#include "communication/xtransceiver/local/local_util.h"
#include "constants/sound.h"
#include "constants/zones.h"
#include "field/player/player_state.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_time_icon.h"
#include "system/zone/zone_data.h"

// The steps of LocalXtransceiverCallMode_SequenceFadeOut
enum {
    LOCAL_XTRANSCEIVER_CALL_FADE_OUT_START,
    LOCAL_XTRANSCEIVER_CALL_FADE_OUT_WAIT_FADE,
    LOCAL_XTRANSCEIVER_CALL_FADE_OUT_FINISH,
};

// The steps of LocalXtransceiverCallMode_SequenceCall
enum {
    LOCAL_XTRANSCEIVER_CALL_CALL_CREATE_PERSON,
    LOCAL_XTRANSCEIVER_CALL_CALL_WAIT_FACES,
    LOCAL_XTRANSCEIVER_CALL_CALL_CALL,
    LOCAL_XTRANSCEIVER_CALL_CALL_FREE_PERSON,
    LOCAL_XTRANSCEIVER_CALL_CALL_DELAY,
};

// The steps of LocalXtransceiverCallMode_SequenceCalling
enum {
    LOCAL_XTRANSCEIVER_CALL_CALLING_START,
    LOCAL_XTRANSCEIVER_CALL_CALLING_RING,
    LOCAL_XTRANSCEIVER_CALL_CALLING_CALL,
};

// The steps of LocalXtransceiverCallMode_SequenceSelect
enum {
    LOCAL_XTRANSCEIVER_CALL_SELECT_CREATE_LIST,
    LOCAL_XTRANSCEIVER_CALL_SELECT_SELECT,
    LOCAL_XTRANSCEIVER_CALL_SELECT_CALL,
    LOCAL_XTRANSCEIVER_CALL_SELECT_EXIT,
};

// The steps of LocalXtransceiverCallMode_SequenceFadeInCall
enum {
    LOCAL_XTRANSCEIVER_CALL_FADE_IN_CALL_CREATE_PERSON,
    LOCAL_XTRANSCEIVER_CALL_FADE_IN_CALL_WAIT_FACES,
    LOCAL_XTRANSCEIVER_CALL_FADE_IN_CALL_FADE,
    LOCAL_XTRANSCEIVER_CALL_FADE_IN_CALL_WAIT_FADE,
    LOCAL_XTRANSCEIVER_CALL_FADE_IN_CALL_CALL,
};

// The steps of LocalXtransceiverCallMode_SequenceFadeInSelect
enum {
    LOCAL_XTRANSCEIVER_CALL_FADE_IN_SELECT_CREATE_LIST,
    LOCAL_XTRANSCEIVER_CALL_FADE_IN_SELECT_WAIT_FADE,
    LOCAL_XTRANSCEIVER_CALL_FADE_IN_SELECT_SELECT,
};

// The calls the player makes on the Xtransceiver, named after the ROM's "local_tvt_callmode.c": the list of the
// persons, the ringing, and the call with the person picked

// The window that shows the Xtransceiver is ringing
struct LocalXtransceiverCalling {
    BmpWindow *window;
    WaitIcon *icon;
    LocalXtransceiverMessage *message;
    u16 ring;
    u16 ringCount;
    u16 finished;
    u16 timer;
};

struct LocalXtransceiverCallMode {
    u16 heapId;
    LocalXtransceiverCallModeSetup setup;
    LocalXtransceiverCallSelect *select;
    LocalXtransceiverSequence *seq;
    LocalXtransceiverPerson *person;
    LocalXtransceiverCallData *callData;
    LocalXtransceiverCalling calling;
    // The persons of the list
    u16 persons[LOCAL_XTRANSCEIVER_SELECT_MAX];
    int selected;
    u32 timer;
    u32 ringCount;
};

struct LocalXtransceiverCallPerson {
    u16 person;
    u16 nameMessage;
};

static void LocalXtransceiverCallMode_SetMode(LocalXtransceiverCallMode *mode, u32 callMode);
static void LocalXtransceiverCallMode_GetSelectSetup(LocalXtransceiverCallMode *mode,
                                                     LocalXtransceiverCallSelectSetup *setup);
static void LocalXtransceiverCallMode_StartPerson(LocalXtransceiverCallMode *mode, LocalXtransceiverPersonFuncs *funcs);
static void LocalXtransceiverCallMode_SequenceFadeInSelect(LocalXtransceiverSequence *seq, int *step, void *work);
static void LocalXtransceiverCallMode_SequenceFadeInCall(LocalXtransceiverSequence *seq, int *step, void *work);
static void LocalXtransceiverCallMode_SequenceSelect(LocalXtransceiverSequence *seq, int *step, void *work);
static void LocalXtransceiverCallMode_SequenceCalling(LocalXtransceiverSequence *seq, int *step, void *work);
static void LocalXtransceiverCallMode_SequenceCall(LocalXtransceiverSequence *seq, int *step, void *work);
static void LocalXtransceiverCallMode_SequenceFadeOut(LocalXtransceiverSequence *seq, int *step, void *work);
static void LocalXtransceiverCalling_Init(LocalXtransceiverCalling *calling, LocalXtransceiverMessage *message,
                                          u32 ringCount, HeapID heapId);
static void LocalXtransceiverCalling_Exit(LocalXtransceiverCalling *calling);
static void LocalXtransceiverCalling_Main(LocalXtransceiverCalling *calling);
static BOOL LocalXtransceiverCalling_IsFinished(LocalXtransceiverCalling *calling);

// The persons in the order of the list, and the messages of their names
static const LocalXtransceiverCallPerson sLocalXtransceiverCallPersons[LOCAL_XTRANSCEIVER_CALL_COUNT] = {
    { LOCAL_XTRANSCEIVER_CALL_DOCTOR, 4 }, { LOCAL_XTRANSCEIVER_CALL_RIVAL, 1 },
    { LOCAL_XTRANSCEIVER_CALL_CHEREN, 2 }, { LOCAL_XTRANSCEIVER_CALL_SUPPORT, 3 },
    { LOCAL_XTRANSCEIVER_CALL_MOTHER, 5 }, { LOCAL_XTRANSCEIVER_CALL_SECRET, 6 },
};

LocalXtransceiverCallMode *LocalXtransceiverCallMode_Create(const LocalXtransceiverCallModeSetup *setup,
                                                            HeapID heapId) {
    LocalXtransceiverCallMode *mode =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverCallMode), TRUE, "local_tvt_callmode.c", 127);

    mode->setup = *setup;
    mode->heapId = heapId;
    mode->ringCount = 2;
    mode->callData = LocalXtransceiverCallData_Create(mode->setup.gsys, mode->setup.gameData, heapId);
    mode->seq = LocalXtransceiverSequence_Create(mode, NULL, heapId);
    LocalXtransceiverCallMode_SetMode(mode, mode->setup.mode);
    return mode;
}

void LocalXtransceiverCallMode_Free(LocalXtransceiverCallMode *mode) {
    LocalXtransceiverSequence_Free(mode->seq);
    LocalXtransceiverCallData_Free(mode->callData);
    GFL_HeapFree(mode);
}

BOOL LocalXtransceiverCallMode_Main(LocalXtransceiverCallMode *mode) {
    LocalXtransceiverSequence_Main(mode->seq);
    if (LocalXtransceiverSequence_IsEnd(mode->seq)) {
        return TRUE;
    }
    return FALSE;
}

static void LocalXtransceiverCallMode_SetMode(LocalXtransceiverCallMode *mode, u32 callMode) {
    switch (callMode) {
    case LOCAL_XTRANSCEIVER_CALL_MODE_SELECT:
    default:
        LocalXtransceiverSequence_SetNext(mode->seq, LocalXtransceiverCallMode_SequenceFadeInSelect);
        break;
    case LOCAL_XTRANSCEIVER_CALL_MODE_SECRET:
        mode->persons[0] = LOCAL_XTRANSCEIVER_CALL_SECRET;
        mode->selected = 0;
        LocalXtransceiverSequence_SetNext(mode->seq, LocalXtransceiverCallMode_SequenceFadeInCall);
        break;
    }
}

static void LocalXtransceiverCallMode_GetSelectSetup(LocalXtransceiverCallMode *mode,
                                                     LocalXtransceiverCallSelectSetup *setup) {
    int count = 0;
    u32 i;

    MI_CpuFill8(setup, 0, sizeof(LocalXtransceiverCallSelectSetup));
    setup->rival = getHollow_RivalData(GameData_GetSaveControl(mode->setup.gameData));
    setup->message = mode->setup.message;
    setup->unit = mode->setup.unit;
    setup->messageData = LocalXtransceiverMessage_GetMenuMessageData(mode->setup.message);
    // Nobody can be called from the Plasma Frigate
    if (GetZoneParentZone(PlayerState_GetZoneID(GameData_GetPlayerState(mode->setup.gameData))) ==
        ZONE_PLASMA_FRIGATE) {
        return;
    }
    for (i = 0; i < LOCAL_XTRANSCEIVER_CALL_COUNT && count < LOCAL_XTRANSCEIVER_SELECT_MAX; i++) {
        u16 person = sLocalXtransceiverCallPersons[i].person;

        if (LocalXtransceiverCallData_CanCall(mode->callData, person) &&
            LocalXtransceiverCallData_IsListed(mode->callData, person)) {
            u32 name;

            if (i == LOCAL_XTRANSCEIVER_CALL_SECRET) {
                BOOL male = LocalXtransceiverCallData_IsPlayerMale(mode->callData);

                person = LOCAL_XTRANSCEIVER_CALL_SECRET;
                if (!male) {
                    name = 6;
                } else {
                    name = 7;
                }
            } else {
                name = sLocalXtransceiverCallPersons[i].nameMessage;
            }
            mode->persons[count] = person;
            setup->names[count] = name;
            setup->enabled[count] = TRUE;
            count++;
        }
    }
    setup->count = count;
}

// Sets the faces of the call with the person picked: the person at the top and the player at the bottom
static void LocalXtransceiverCallMode_StartPerson(LocalXtransceiverCallMode *mode,
                                                  LocalXtransceiverPersonFuncs *funcs) {
    LocalXtransceiverFaceSetup setups[LOCAL_XTRANSCEIVER_FACES];
    int i;
    u16 zoneId;
    BOOL unk;

    MI_CpuFill8(setups, 0, sizeof(setups));
    MI_CpuFill8(funcs, 0, sizeof(LocalXtransceiverPersonFuncs));
    for (i = 0; i < LOCAL_XTRANSCEIVER_FACES; i++) {
        setups[i].nameMessage = LOCAL_XTRANSCEIVER_NAME_DEFAULT;
    }
    zoneId = PlayerState_GetZoneID(GameData_GetPlayerState(mode->setup.gameData));
    setups[1].background = LocalXtransceiverCallData_GetZoneBackground(mode->callData, zoneId);
    setups[1].object = LocalXtransceiverCallData_GetZoneObject(mode->callData, zoneId);
    setups[1].person = LOCAL_XTRANSCEIVER_PERSON_PLAYER;
    setups[2].person = LOCAL_XTRANSCEIVER_PERSON_NONE;
    setups[3].person = LOCAL_XTRANSCEIVER_PERSON_NONE;
    unk = FALSE;
    switch (mode->persons[mode->selected]) {
    case LOCAL_XTRANSCEIVER_CALL_DOCTOR:
        setups[0].person = 4;
        setups[0].background = LocalXtransceiverCallData_GetBackground(mode->callData, LOCAL_XTRANSCEIVER_CALL_DOCTOR);
        setups[0].object = LocalXtransceiverCallData_GetObject(mode->callData, LOCAL_XTRANSCEIVER_CALL_DOCTOR);
        LocalXtransceiverDoctor_Setup(funcs, LocalXtransceiverMessage_GetTalkMessageData(mode->setup.message),
                                      mode->setup.gameData, mode->heapId);
        break;
    case LOCAL_XTRANSCEIVER_CALL_RIVAL:
        setups[0].person = LOCAL_XTRANSCEIVER_PERSON_RIVAL;
        setups[0].background = LocalXtransceiverCallData_GetBackground(mode->callData, LOCAL_XTRANSCEIVER_CALL_RIVAL);
        setups[0].object = LocalXtransceiverCallData_GetObject(mode->callData, LOCAL_XTRANSCEIVER_CALL_RIVAL);
        LocalXtransceiverRival_Setup(funcs, LocalXtransceiverMessage_GetTalkMessageData(mode->setup.message),
                                     mode->setup.gameData, mode->heapId);
        break;
    case LOCAL_XTRANSCEIVER_CALL_CHEREN:
        setups[0].person = 2;
        setups[0].background = LocalXtransceiverCallData_GetBackground(mode->callData, LOCAL_XTRANSCEIVER_CALL_CHEREN);
        setups[0].object = LocalXtransceiverCallData_GetObject(mode->callData, LOCAL_XTRANSCEIVER_CALL_CHEREN);
        LocalXtransceiverCheren_Setup(funcs, LocalXtransceiverMessage_GetTalkMessageData(mode->setup.message),
                                      mode->setup.gameData, mode->heapId);
        break;
    case LOCAL_XTRANSCEIVER_CALL_SUPPORT:
        setups[0].person = 3;
        setups[0].background = LocalXtransceiverCallData_GetBackground(mode->callData, LOCAL_XTRANSCEIVER_CALL_SUPPORT);
        setups[0].object = LocalXtransceiverCallData_GetObject(mode->callData, LOCAL_XTRANSCEIVER_CALL_SUPPORT);
        LocalXtransceiverSupport_Setup(funcs, LocalXtransceiverMessage_GetTalkMessageData(mode->setup.message),
                                       mode->setup.gameData, mode->heapId);
        break;
    case LOCAL_XTRANSCEIVER_CALL_MOTHER:
        setups[0].person = 5;
        setups[0].background = LocalXtransceiverCallData_GetBackground(mode->callData, LOCAL_XTRANSCEIVER_CALL_MOTHER);
        setups[0].object = LocalXtransceiverCallData_GetObject(mode->callData, LOCAL_XTRANSCEIVER_CALL_MOTHER);
        LocalXtransceiverMother_Setup(funcs, mode->setup.message,
                                      LocalXtransceiverMessage_GetTalkMessageData(mode->setup.message),
                                      mode->setup.gameData, mode->heapId);
        break;
    case LOCAL_XTRANSCEIVER_CALL_SECRET:
        setups[0].person = LocalXtransceiverSecret_GetFacePerson(mode->callData);
        setups[0].background = LocalXtransceiverCallData_GetBackground(mode->callData, LOCAL_XTRANSCEIVER_CALL_SECRET);
        setups[0].object = LocalXtransceiverCallData_GetObject(mode->callData, LOCAL_XTRANSCEIVER_CALL_SECRET);
        setups[0].nameMessage = LocalXtransceiverSecret_GetNameMessage(mode->callData);
        if (mode->setup.mode == LOCAL_XTRANSCEIVER_CALL_MODE_2) {
            unk = TRUE;
        }
        LocalXtransceiverSecret_Setup(funcs, LocalXtransceiverMessage_GetTalkMessageData(mode->setup.message),
                                      mode->setup.gameData, mode->callData, unk, mode->heapId);
        break;
    default:
        LocalXtransceiverSupport_Setup(funcs, LocalXtransceiverMessage_GetTalkMessageData(mode->setup.message),
                                       mode->setup.gameData, mode->heapId);
        break;
    }
    LocalXtransceiverCharacter_Start(mode->setup.character, setups, 2);
}

static void LocalXtransceiverCallMode_SequenceFadeInSelect(LocalXtransceiverSequence *seq, int *step, void *work) {
    LocalXtransceiverCallMode *mode = work;

    switch (*step) {
    case LOCAL_XTRANSCEIVER_CALL_FADE_IN_SELECT_CREATE_LIST: {
        LocalXtransceiverCallSelectSetup setup;

        LocalXtransceiverCallMode_GetSelectSetup(mode, &setup);
        mode->select = LocalXtransceiverCallSelect_Create(&setup, mode->heapId);
        GFL_NetSetIconScreen(FALSE, mode->heapId);
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        (*step)++;
        break;
    }
    case LOCAL_XTRANSCEIVER_CALL_FADE_IN_SELECT_WAIT_FADE:
        if (!GFL_FadeIsRunning()) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CALL_FADE_IN_SELECT_SELECT:
        LocalXtransceiverSequence_SetNext(seq, LocalXtransceiverCallMode_SequenceSelect);
        break;
    }
}

static void LocalXtransceiverCallMode_SequenceFadeInCall(LocalXtransceiverSequence *seq, int *step, void *work) {
    LocalXtransceiverCallMode *mode = work;

    switch (*step) {
    case LOCAL_XTRANSCEIVER_CALL_FADE_IN_CALL_CREATE_PERSON: {
        LocalXtransceiverPersonFuncs funcs;
        LocalXtransceiverPersonSetup setup;

        LocalXtransceiverCallMode_StartPerson(mode, &funcs);
        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.message = mode->setup.message;
        setup.character = mode->setup.character;
        setup.unit = mode->setup.unit;
        setup.callData = mode->callData;
        mode->person = LocalXtransceiverPerson_Create(&funcs, &setup, mode->heapId);
        (*step)++;
        break;
    }
    case LOCAL_XTRANSCEIVER_CALL_FADE_IN_CALL_WAIT_FACES:
        if (LocalXtransceiverCharacter_IsReady(mode->setup.character)) {
            LocalXtransceiverCharacter_SetVisible(mode->setup.character, TRUE);
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CALL_FADE_IN_CALL_FADE:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        (*step)++;
        break;
    case LOCAL_XTRANSCEIVER_CALL_FADE_IN_CALL_WAIT_FADE:
        if (!GFL_FadeIsRunning()) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CALL_FADE_IN_CALL_CALL:
        LocalXtransceiverSequence_SetNext(seq, LocalXtransceiverCallMode_SequenceCall);
        break;
    }
}

static void LocalXtransceiverCallMode_SequenceSelect(LocalXtransceiverSequence *seq, int *step, void *work) {
    LocalXtransceiverCallMode *mode = work;

    switch (*step) {
    case LOCAL_XTRANSCEIVER_CALL_SELECT_CREATE_LIST:
        if (mode->select == NULL) {
            LocalXtransceiverCallSelectSetup setup;

            LocalXtransceiverCallMode_GetSelectSetup(mode, &setup);
            mode->select = LocalXtransceiverCallSelect_Create(&setup, mode->heapId);
            GFL_NetSetIconScreen(FALSE, mode->heapId);
        }
        (*step)++;
        break;
    case LOCAL_XTRANSCEIVER_CALL_SELECT_SELECT:
        LocalXtransceiverCallSelect_Main(mode->select);
        if (LocalXtransceiverCallSelect_GetResult(mode->select) == LOCAL_XTRANSCEIVER_SELECT_CALL) {
            *step = LOCAL_XTRANSCEIVER_CALL_SELECT_CALL;
        } else if (LocalXtransceiverCallSelect_GetResult(mode->select) == LOCAL_XTRANSCEIVER_SELECT_EXIT) {
            *step = LOCAL_XTRANSCEIVER_CALL_SELECT_EXIT;
        }
        break;
    case LOCAL_XTRANSCEIVER_CALL_SELECT_CALL:
        mode->selected = LocalXtransceiverCallSelect_GetSelected(mode->select);
        LocalXtransceiverCallSelect_Free(mode->select);
        mode->select = NULL;
        LocalXtransceiverSequence_SetNext(seq, LocalXtransceiverCallMode_SequenceCalling);
        break;
    case LOCAL_XTRANSCEIVER_CALL_SELECT_EXIT:
        LocalXtransceiverCallSelect_Free(mode->select);
        mode->select = NULL;
        LocalXtransceiverSequence_SetNext(seq, LocalXtransceiverCallMode_SequenceFadeOut);
        break;
    }
}

static void LocalXtransceiverCallMode_SequenceCalling(LocalXtransceiverSequence *seq, int *step, void *work) {
    LocalXtransceiverCallMode *mode = work;

    switch (*step) {
    case LOCAL_XTRANSCEIVER_CALL_CALLING_START:
        if (mode->persons[mode->selected] == LOCAL_XTRANSCEIVER_CALL_SECRET) {
            mode->ringCount = LocalXtransceiverSecret_GetRingCount(mode->callData);
        }
        LocalXtransceiverCalling_Init(&mode->calling, mode->setup.message, mode->ringCount, mode->heapId);
        (*step)++;
        break;
    case LOCAL_XTRANSCEIVER_CALL_CALLING_RING:
        LocalXtransceiverCalling_Main(&mode->calling);
        if (LocalXtransceiverCalling_IsFinished(&mode->calling)) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CALL_CALLING_CALL:
        LocalXtransceiverCalling_Exit(&mode->calling);
        LocalXtransceiverSequence_SetNext(seq, LocalXtransceiverCallMode_SequenceCall);
        break;
    }
}

static void LocalXtransceiverCallMode_SequenceCall(LocalXtransceiverSequence *seq, int *step, void *work) {
    LocalXtransceiverCallMode *mode = work;

    switch (*step) {
    case LOCAL_XTRANSCEIVER_CALL_CALL_CREATE_PERSON:
        if (mode->person == NULL) {
            LocalXtransceiverPersonFuncs funcs;
            LocalXtransceiverPersonSetup setup;

            LocalXtransceiverCallMode_StartPerson(mode, &funcs);
            MI_CpuFill8(&setup, 0, sizeof(setup));
            setup.message = mode->setup.message;
            setup.character = mode->setup.character;
            setup.unit = mode->setup.unit;
            setup.callData = mode->callData;
            mode->person = LocalXtransceiverPerson_Create(&funcs, &setup, mode->heapId);
            (*step)++;
        } else {
            *step = LOCAL_XTRANSCEIVER_CALL_CALL_CALL;
        }
        break;
    case LOCAL_XTRANSCEIVER_CALL_CALL_WAIT_FACES:
        if (LocalXtransceiverCharacter_IsReady(mode->setup.character)) {
            LocalXtransceiverCharacter_SetVisible(mode->setup.character, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SYS_72);
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CALL_CALL_CALL:
        LocalXtransceiverPerson_Main(mode->person);
        if (LocalXtransceiverPerson_IsEnd(mode->person)) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CALL_CALL_FREE_PERSON:
        LocalXtransceiverPerson_Free(mode->person);
        mode->person = NULL;
        mode->timer = 0;
        (*step)++;
        break;
    case LOCAL_XTRANSCEIVER_CALL_CALL_DELAY:
        if (mode->timer++ > 30) {
            GFL_SoundSEPlay(SEQ_SE_SYS_72);
            if (mode->setup.mode == LOCAL_XTRANSCEIVER_CALL_MODE_SELECT) {
                LocalXtransceiverCharacter_SetVisible(mode->setup.character, FALSE);
                LocalXtransceiverSequence_SetNext(seq, LocalXtransceiverCallMode_SequenceSelect);
            } else {
                LocalXtransceiverSequence_SetNext(seq, LocalXtransceiverCallMode_SequenceFadeOut);
            }
        }
        break;
    }
}

static void LocalXtransceiverCallMode_SequenceFadeOut(LocalXtransceiverSequence *seq, int *step, void *work) {
    switch (*step) {
    case LOCAL_XTRANSCEIVER_CALL_FADE_OUT_START:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        (*step)++;
        break;
    case LOCAL_XTRANSCEIVER_CALL_FADE_OUT_WAIT_FADE:
        if (!GFL_FadeIsRunning()) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_CALL_FADE_OUT_FINISH:
        LocalXtransceiverSequence_End(seq);
        break;
    }
}

static void LocalXtransceiverCalling_Init(LocalXtransceiverCalling *calling, LocalXtransceiverMessage *message,
                                          u32 ringCount, HeapID heapId) {
    BmpWindow *window;
    LocalXtransceiverMessage *printMessage;

    MI_CpuFill8(calling, 0, sizeof(LocalXtransceiverCalling));
    calling->message = message;
    calling->ringCount = ringCount;
    window = BmpWindow_CreateDynamic(4, 2, 9, 28, 2, 15, TRUE);
    calling->window = window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    LocalXtransceiverMessage_SetColor(calling->message, PRINT_COLOR(1, 2, 15));
    LoadSystemMessageBox(4, 0x140, 9, 0, heapId);
    printMessage = calling->message;
    window = calling->window;
    LocalXtransceiverMessage_PrintMessage(printMessage, window,
                                          LocalXtransceiverMessage_GetTalkMessageData(printMessage), 2);
    LocalXtransceiverMessage_DrawFrame(calling->message, calling->window);
    calling->icon = WaitIcon_Create(GFL_VBlankGetTCBManager(), calling->window, 15, 16, heapId);
    GFL_BGSystemLoadScript(4);
    GFL_SEPlayKeepVol(SEQ_SE_SYS_71, 2);
}

static void LocalXtransceiverCalling_Exit(LocalXtransceiverCalling *calling) {
    BmpWindow *window;

    WaitIcon_Free(calling->icon);
    LocalXtransceiverMessage_ClearFrame(calling->message, calling->window);
    window = calling->window;
    BmpWindow_ClearScreen(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    BmpWindow_Free(calling->window);
    MI_CpuFill8(calling, 0, sizeof(LocalXtransceiverCalling));
}

static void LocalXtransceiverCalling_Main(LocalXtransceiverCalling *calling) {
    if (!calling->finished) {
        if (calling->timer++ >= 80) {
            calling->timer = 0;
            calling->ring++;
            if (calling->ring >= calling->ringCount) {
                GFL_SoundStop();
                calling->finished = TRUE;
            } else {
                GFL_SEPlayKeepVol(SEQ_SE_SYS_71, 2);
            }
        }
    }
}

static BOOL LocalXtransceiverCalling_IsFinished(LocalXtransceiverCalling *calling) {
    return calling->finished;
}
