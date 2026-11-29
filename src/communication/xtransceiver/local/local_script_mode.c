// The ROM names this file local_tvt_scriptmode.c.
#include "communication/xtransceiver/local/local_script_mode.h"
#include "types.h"
#include "communication/xtransceiver/local/local_call_data.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_person_secret.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_message_data.h"
#include "nitro/gx.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_wipe.h"

// Plays the script of a call the game's story makes on the Xtransceiver, named after the ROM's
// "local_tvt_scriptmode.c". A script names the faces and their zones, then has commands that let a face talk, wait
// or play a sound

// The steps of LocalXtransceiverScriptMode_Main
enum {
    SCRIPT_SEQUENCE_WAIT_FACES,
    SCRIPT_SEQUENCE_FADE_IN,
    SCRIPT_SEQUENCE_WAIT_FADE_IN,
    SCRIPT_SEQUENCE_END,
    SCRIPT_SEQUENCE_FADE_OUT,
    SCRIPT_SEQUENCE_WAIT_FADE_OUT,
    SCRIPT_SEQUENCE_COMMANDS,
};

// The commands of a script
enum {
    SCRIPT_COMMAND_END,
    SCRIPT_COMMAND_TALK,
    SCRIPT_COMMAND_WAIT,
    SCRIPT_COMMAND_SE,
    SCRIPT_COMMAND_WAIT_SE,
    SCRIPT_COMMAND_COUNT,
};

// The persons of a script whose face depends on the player's gender, and the one whose name does
#define SCRIPT_PERSON_6 6
#define SCRIPT_PERSON_8 8
#define SCRIPT_PERSON_9 9

struct LocalXtransceiverScriptHeader {
    u8 persons[LOCAL_XTRANSCEIVER_FACES];
    u16 zones[LOCAL_XTRANSCEIVER_FACES];
};

struct LocalXtransceiverScriptCommand {
    u8 command;
    u8 face;
    u16 param;
};

struct LocalXtransceiverScriptMode {
    u16 heapId;
    int faceCount;
    LocalXtransceiverCharacter *character;
    GameData *gameData;
    u16 scriptId;
    u8 seq;
    u8 timer;
    ArcTool *arc;
    BOOL commandStarted;
    void *file;
    LocalXtransceiverScriptHeader *header;
    LocalXtransceiverScriptCommand *commands;
    MessageData *messageData;
    u8 talker;
    u8 command;
    u16 wait;
};

struct LocalXtransceiverScriptCommandFuncs {
    void (*init)(LocalXtransceiverScriptMode *mode);
    BOOL (*main)(LocalXtransceiverScriptMode *mode);
};

static void LocalXtransceiverScriptMode_InitGraphic(LocalXtransceiverScriptMode *mode);
static void LocalXtransceiverScriptMode_ExitGraphic(LocalXtransceiverScriptMode *mode);
static void LocalXtransceiverScriptMode_LoadScript(LocalXtransceiverScriptMode *mode);
static void LocalXtransceiverScriptMode_UpdateCommand(LocalXtransceiverScriptMode *mode);
static void LocalXtransceiverScriptMode_InitTalk(LocalXtransceiverScriptMode *mode);
static BOOL LocalXtransceiverScriptMode_MainTalk(LocalXtransceiverScriptMode *mode);
static void LocalXtransceiverScriptMode_InitWait(LocalXtransceiverScriptMode *mode);
static BOOL LocalXtransceiverScriptMode_MainWait(LocalXtransceiverScriptMode *mode);
static void LocalXtransceiverScriptMode_InitSE(LocalXtransceiverScriptMode *mode);
static BOOL LocalXtransceiverScriptMode_MainSE(LocalXtransceiverScriptMode *mode);
static void LocalXtransceiverScriptMode_InitWaitSE(LocalXtransceiverScriptMode *mode);
static BOOL LocalXtransceiverScriptMode_MainWaitSE(LocalXtransceiverScriptMode *mode);

static const LocalXtransceiverScriptCommandFuncs sLocalXtransceiverScriptCommands[SCRIPT_COMMAND_COUNT] = {
    { NULL, NULL },
    { LocalXtransceiverScriptMode_InitTalk, LocalXtransceiverScriptMode_MainTalk },
    { LocalXtransceiverScriptMode_InitWait, LocalXtransceiverScriptMode_MainWait },
    { LocalXtransceiverScriptMode_InitSE, LocalXtransceiverScriptMode_MainSE },
    { LocalXtransceiverScriptMode_InitWaitSE, LocalXtransceiverScriptMode_MainWaitSE },
};

LocalXtransceiverScriptMode *LocalXtransceiverScriptMode_Create(HeapID heapId, GameSystem *gsys, GameData *gameData,
                                                                u16 scriptId, LocalXtransceiverCharacter *character) {
    LocalXtransceiverScriptMode *mode =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverScriptMode), TRUE, "local_tvt_scriptmode.c", 137);
    LocalXtransceiverFaceSetup setups[LOCAL_XTRANSCEIVER_FACES];
    LocalXtransceiverCallData *callData;
    u32 gender;
    int i;

    mode->scriptId = scriptId;
    mode->gameData = gameData;
    mode->heapId = heapId;
    mode->character = character;
    LocalXtransceiverScriptMode_InitGraphic(mode);
    mode->arc = GFL_ArcSystemCreateFileHandle(ARCID_LOCAL_TVT_SCRIPT, mode->heapId);
    LocalXtransceiverScriptMode_LoadScript(mode);
    // Each script has a bank of its own
    mode->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE,
                                                  TEXT_BANK_XTRANSCEIVER_CALL_TALK + scriptId, mode->heapId);
    gender = getTrainerGender(GetGameDataPlayerInfo(gameData));
    callData = LocalXtransceiverCallData_Create(gsys, gameData, heapId);
    MI_CpuFill8(setups, 0, sizeof(setups));
    for (i = 0; i < LOCAL_XTRANSCEIVER_FACES; i++) {
        u16 zoneId = mode->header->zones[i];
        u32 person;

        setups[i].nameMessage = LOCAL_XTRANSCEIVER_NAME_DEFAULT;
        person = mode->header->persons[i];
        switch (person) {
        case SCRIPT_PERSON_6:
            if (gender == 1) {
                setups[i].person = 6;
            } else {
                setups[i].person = 7;
            }
            break;
        case SCRIPT_PERSON_9:
            if (gender == 1) {
                setups[i].person = 9;
            } else {
                setups[i].person = 10;
            }
            break;
        case SCRIPT_PERSON_8:
            setups[i].person = person;
            setups[i].nameMessage = LocalXtransceiverSecret_GetNameMessage(callData);
            break;
        default:
            setups[i].person = person;
            break;
        }
        setups[i].background = LocalXtransceiverCallData_GetZoneBackground(callData, zoneId);
        setups[i].object = LocalXtransceiverCallData_GetZoneObject(callData, zoneId);
    }
    LocalXtransceiverCallData_Free(callData);
    LocalXtransceiverCharacter_Start(mode->character, setups, mode->faceCount);
    mode->seq = SCRIPT_SEQUENCE_WAIT_FACES;
    mode->commandStarted = TRUE;
    mode->command = 0;
    GFL_NetSetIconScreen(FALSE, mode->heapId);
    return mode;
}

void LocalXtransceiverScriptMode_Free(LocalXtransceiverScriptMode *mode) {
    GFL_MessageDataFree(mode->messageData);
    GFL_ArcToolFree(mode->arc);
    LocalXtransceiverScriptMode_ExitGraphic(mode);
    GFL_HeapFree(mode->file);
    GFL_HeapFree(mode);
}

BOOL LocalXtransceiverScriptMode_Main(LocalXtransceiverScriptMode *mode) {
    switch (mode->seq) {
    case SCRIPT_SEQUENCE_WAIT_FACES:
        if (LocalXtransceiverCharacter_IsReady(mode->character)) {
            LocalXtransceiverCharacter_SetVisible(mode->character, TRUE);
            mode->seq = SCRIPT_SEQUENCE_FADE_IN;
        }
        break;
    case SCRIPT_SEQUENCE_FADE_IN:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, mode->heapId);
        mode->seq = SCRIPT_SEQUENCE_WAIT_FADE_IN;
        break;
    case SCRIPT_SEQUENCE_WAIT_FADE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            mode->seq = SCRIPT_SEQUENCE_COMMANDS;
        }
        break;
    case SCRIPT_SEQUENCE_END:
        if (mode->timer++ > 30) {
            GFL_SoundSEPlay(SEQ_SE_SYS_72);
            mode->seq = SCRIPT_SEQUENCE_FADE_OUT;
        }
        break;
    case SCRIPT_SEQUENCE_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, mode->heapId);
        mode->seq = SCRIPT_SEQUENCE_WAIT_FADE_OUT;
        break;
    case SCRIPT_SEQUENCE_WAIT_FADE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            return TRUE;
        }
        break;
    case SCRIPT_SEQUENCE_COMMANDS:
        LocalXtransceiverScriptMode_UpdateCommand(mode);
        break;
    }
    return FALSE;
}

static void LocalXtransceiverScriptMode_InitGraphic(LocalXtransceiverScriptMode *mode) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG0,
                       GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, 16, 4);
}

static void LocalXtransceiverScriptMode_ExitGraphic(LocalXtransceiverScriptMode *mode) {
}

static void LocalXtransceiverScriptMode_LoadScript(LocalXtransceiverScriptMode *mode) {
    mode->file = GFL_ArcToolReadHeapNewLZ(mode->arc, mode->scriptId - 1, FALSE, mode->heapId);
    mode->header = mode->file;
    mode->commands = (LocalXtransceiverScriptCommand *)((u8 *)mode->file + sizeof(LocalXtransceiverScriptHeader));
    if (mode->header->persons[2] == LOCAL_XTRANSCEIVER_PERSON_NONE &&
        mode->header->persons[3] == LOCAL_XTRANSCEIVER_PERSON_NONE) {
        mode->faceCount = 2;
    } else {
        mode->faceCount = 4;
    }
}

static void LocalXtransceiverScriptMode_UpdateCommand(LocalXtransceiverScriptMode *mode) {
    u8 command = mode->commands[mode->command].command;

    if (mode->commandStarted == TRUE) {
        mode->commandStarted = FALSE;
        sLocalXtransceiverScriptCommands[command].init(mode);
    }
    if (sLocalXtransceiverScriptCommands[command].main(mode) == TRUE) {
        mode->command++;
        if (mode->commands[mode->command].command != SCRIPT_COMMAND_END) {
            sLocalXtransceiverScriptCommands[mode->commands[mode->command].command].init(mode);
        } else {
            mode->timer = 0;
            mode->seq = SCRIPT_SEQUENCE_END;
        }
    }
}

static void LocalXtransceiverScriptMode_InitTalk(LocalXtransceiverScriptMode *mode) {
    u8 face = mode->commands[mode->command].face;
    u8 messageId = mode->commands[mode->command].param;
    LocalXtransceiverFace *talker = LocalXtransceiverCharacter_GetFace(mode->character, face);

    mode->talker = face;
    LocalXtransceiverFace_Talk(talker, mode->messageData, messageId);
}

static BOOL LocalXtransceiverScriptMode_MainTalk(LocalXtransceiverScriptMode *mode) {
    LocalXtransceiverFace *talker = LocalXtransceiverCharacter_GetFace(mode->character, mode->talker);

    return LocalXtransceiverFace_UpdateTalk(talker, mode->character);
}

static void LocalXtransceiverScriptMode_InitWait(LocalXtransceiverScriptMode *mode) {
    mode->wait = 0;
}

static BOOL LocalXtransceiverScriptMode_MainWait(LocalXtransceiverScriptMode *mode) {
    u8 frames = mode->commands[mode->command].param;

    mode->wait++;
    if (mode->wait > frames) {
        return TRUE;
    }
    return FALSE;
}

static void LocalXtransceiverScriptMode_InitSE(LocalXtransceiverScriptMode *mode) {
}

static BOOL LocalXtransceiverScriptMode_MainSE(LocalXtransceiverScriptMode *mode) {
    u8 se = mode->commands[mode->command].param;

    GFL_SoundSEPlay(se);
    return TRUE;
}

static void LocalXtransceiverScriptMode_InitWaitSE(LocalXtransceiverScriptMode *mode) {
}

static BOOL LocalXtransceiverScriptMode_MainWaitSE(LocalXtransceiverScriptMode *mode) {
    if (!GFL_SoundPlayerIsActiveAny()) {
        return TRUE;
    }
    return FALSE;
}
