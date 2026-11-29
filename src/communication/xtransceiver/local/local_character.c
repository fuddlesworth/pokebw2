// The ROM names this file local_tvt_chara.c.
#include "communication/xtransceiver/local/local_character.h"
#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_message.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nnsys/g2d.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The faces of the upper screen of the Xtransceiver's calls with the game's characters, named after the ROM's
// "local_tvt_chara.c". A face is a person in front of a background, both 256-color BG characters, with cell actors
// for the eyes and mouth and an object beside it. The characters of the faces are loaded over several frames into
// one of two halves of the character memory of BG2 and BG3, and the BGs switch to that half once all are there

// The states of a face's load
enum {
    FACE_STATE_IDLE,
    FACE_STATE_READ_PERSON,
    FACE_STATE_COPY_PERSON,
    FACE_STATE_READ_BACKGROUND,
    FACE_STATE_COPY_BACKGROUND,
    FACE_STATE_LOADED,
};

// The steps of LocalXtransceiverCharacter_Update
enum {
    CHARACTER_SEQUENCE_IDLE,
    CHARACTER_SEQUENCE_CREATE,
    CHARACTER_SEQUENCE_LOAD = CHARACTER_SEQUENCE_CREATE + LOCAL_XTRANSCEIVER_FACES,
    CHARACTER_SEQUENCE_SWITCH = CHARACTER_SEQUENCE_LOAD + LOCAL_XTRANSCEIVER_FACES,
};

// The characters of a face, and of the larger face of a call of two
#define FACE_CHAR_SIZE 0x3000
#define FACE_CHAR_SIZE_LARGE 0x6000
// The characters copied a frame
#define FACE_CHAR_STEP 0x3000
// The two halves of the character memory
#define FACE_CHAR_HALF 0xc000
// The character memory of the persons (BG2) and the backgrounds (BG3)
#define PERSON_CHAR_OFFSET 0x10000
#define BACKGROUND_CHAR_OFFSET 0x28000

#define BACKGROUND_COUNT 7
#define OBJECT_COUNT 3
#define FACE_RESOURCE_NONE 0xff

struct LocalXtransceiverFace {
    u8 index;
    u8 step;
    u8 person;
    u8 background;
    u8 frame;
    u8 unk5;
    u8 frameTimer;
    u8 nameWidth;
    u16 nameMessage;
    u16 object;
    u32 state;
    NNSG2dCharacterData *charData;
    void *charFile;
    BOOL namePending;
    BmpWindow *nameWindow;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    CellActor *eyes;
    CellActor *mouth;
    u16 talkTimer;
    u16 blinkTimer;
    BOOL talking;
    LocalXtransceiverCharacter *character;
    u16 heapId;
    CellActor *objectActor;
    u32 objectPalette;
    u32 objectChars;
    u32 objectCellAnims;
};

struct LocalXtransceiverCharacter {
    LocalXtransceiverFaceSetup faceSetups[LOCAL_XTRANSCEIVER_FACES];
    LocalXtransceiverCharacterSetup setup;
    // The half of the character memory the BGs show
    u32 half;
    int timer;
    int seq;
    LocalXtransceiverFace *faces[LOCAL_XTRANSCEIVER_FACES];
    // The face that is loading
    LocalXtransceiverFace *loading;
    MessageData *nameMessageData;
    int count;
    ArcTool *arc;
    u32 cursorPalette;
    u32 cursorChars;
    u32 cursorCellAnims;
    CellActor *cursor;
    u16 heapId;
    BOOL visible;
    BOOL visibleChanged;
    TCB *vblankTask;
    BOOL ready;
};

// The files of a person: the palette and the characters, which the second frame follows, and the cell actor
// resources of the eyes and mouth
struct LocalXtransceiverPersonFiles {
    u8 palette;
    u8 chars;
    u8 obj;
};

struct LocalXtransceiverBackgroundFiles {
    u16 palette;
    u16 chars;
};

struct LocalXtransceiverObjectFiles {
    u8 palette;
    u8 chars;
    u8 cells;
    u8 anims;
};

struct LocalXtransceiverNamePosition {
    u8 x;
    u8 y;
};

static void LocalXtransceiverFace_TalkCore(LocalXtransceiverFace *face, MessageData *messageData, u16 messageId,
                                           u32 keyWait);
static LocalXtransceiverFace *LocalXtransceiverFace_Create(LocalXtransceiverCharacter *character,
                                                           const LocalXtransceiverFaceSetup *setup, u32 index,
                                                           HeapID heapId);
static void LocalXtransceiverFace_Free(LocalXtransceiverCharacter *character, LocalXtransceiverFace *face);
static void LocalXtransceiverFace_Update(LocalXtransceiverFace *face);
static void LocalXtransceiverFace_StartLoad(LocalXtransceiverFace *face, u8 half);
static BOOL LocalXtransceiverFace_IsLoaded(LocalXtransceiverFace *face);
static void LocalXtransceiverFace_LoadPalettes(LocalXtransceiverFace *face, LocalXtransceiverCharacter *character,
                                               HeapID heapId);
static void LocalXtransceiverFace_LoadGraphics(LocalXtransceiverFace *face, LocalXtransceiverCharacter *character,
                                               HeapID heapId);
static void LocalXtransceiverFace_ReadChars(LocalXtransceiverFace *face, ArcTool *arc, u32 fileId, HeapID heapId);
static void LocalXtransceiverFace_CopyChars(LocalXtransceiverFace *face, u32 srcOffset, u32 destOffset, u32 size);
static void LocalXtransceiverFace_CreateName(LocalXtransceiverFace *face, LocalXtransceiverCharacter *character,
                                             HeapID heapId);
static u8 LocalXtransceiverFace_GetNameWidth(LocalXtransceiverFace *face);
static void LocalXtransceiverFace_SetTalking(LocalXtransceiverFace *face, BOOL talking);
static void LocalXtransceiverFace_StopTalking(LocalXtransceiverFace *face);
static void LocalXtransceiverFace_CreateObject(LocalXtransceiverFace *face, LocalXtransceiverCharacter *character,
                                               u16 object, int count, HeapID heapId);
static void LocalXtransceiverFace_FreeObject(LocalXtransceiverFace *face);
static void LocalXtransceiverFace_SetVisible(LocalXtransceiverFace *face, BOOL visible);
static void LocalXtransceiverCharacter_CreateCursor(LocalXtransceiverCharacter *character);
static void LocalXtransceiverCharacter_FreeCursor(LocalXtransceiverCharacter *character);
static void LocalXtransceiverCharacter_ShowCursor(LocalXtransceiverCharacter *character, u32 index);
static void LocalXtransceiverCharacter_HideCursor(LocalXtransceiverCharacter *character);
static void LocalXtransceiverCharacter_VBlank(TCB *tcb, void *data);

// Where the names of the faces are, in tiles
static const LocalXtransceiverNamePosition sLocalXtransceiverNamePositions[LOCAL_XTRANSCEIVER_FACES] = {
    { 0, 0 },
    { 16, 0 },
    { 0, 12 },
    { 16, 12 },
};

static const CellActorPosition sLocalXtransceiverObjectPositions[LOCAL_XTRANSCEIVER_FACES] = {
    { 128, 96 },
    { 256, 96 },
    { 128, 192 },
    { 256, 192 },
};

// The files of the objects for a call of two and for the others
static const LocalXtransceiverObjectFiles sLocalXtransceiverObjectFiles[OBJECT_COUNT][2] = {
    { { 100, 101, 102, 103 }, { 100, 104, 105, 106 } },
    { { 107, 108, 109, 110 }, { 107, 111, 112, 113 } },
    { { 114, 115, 116, 117 }, { 114, 118, 119, 120 } },
};

static const LocalXtransceiverPersonFiles sLocalXtransceiverPersonFiles[LOCAL_XTRANSCEIVER_PERSON_COUNT] = {
    { 2, 18, 56 }, { 3, 20, 60 }, { 4, 22, 64 },  { 5, 24, 68 },  { 0, 14, 44 },  { 6, 26, 48 },  { 8, 30, 76 },
    { 9, 32, 80 }, { 7, 28, 72 }, { 10, 34, 84 }, { 11, 36, 88 }, { 12, 38, 92 }, { 13, 40, 96 }, { 1, 16, 52 },
};

static const LocalXtransceiverBackgroundFiles
    sLocalXtransceiverBackgroundFiles[BACKGROUND_COUNT][LOCAL_XTRANSCEIVER_TIME_COUNT] = {
        { { 129, 130 }, { 129, 130 }, { 129, 130 } }, { { 131, 132 }, { 131, 132 }, { 131, 132 } },
        { { 133, 134 }, { 135, 136 }, { 137, 138 } }, { { 139, 140 }, { 141, 142 }, { 143, 144 } },
        { { 145, 146 }, { 147, 148 }, { 149, 150 } }, { { 151, 152 }, { 153, 154 }, { 155, 156 } },
        { { 157, 158 }, { 159, 160 }, { 161, 162 } },
    };

LocalXtransceiverCharacter *LocalXtransceiverCharacter_Create(const LocalXtransceiverCharacterSetup *setup,
                                                              HeapID heapId) {
    LocalXtransceiverCharacter *character =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverCharacter), TRUE, "local_tvt_chara.c", 309);

    character->setup = *setup;
    character->timer = 0;
    character->half = 1;
    character->seq = CHARACTER_SEQUENCE_IDLE;
    character->heapId = heapId;
    character->arc = GFL_ArcSystemCreateFileHandle(ARCID_LOCAL_TVT, character->heapId);
    character->nameMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_XTRANSCEIVER_CALL_NAMES, character->heapId);
    LocalXtransceiverCharacter_CreateCursor(character);
    GFL_BGSystemSetBGEnabled(0, FALSE);
    GFL_BGSystemSetBGEnabled(3, FALSE);
    GFL_BGSystemSetBGEnabled(2, FALSE);
    character->vblankTask = GFL_VBlankTCBAdd(LocalXtransceiverCharacter_VBlank, character, 0);
    return character;
}

void LocalXtransceiverCharacter_Free(LocalXtransceiverCharacter *character) {
    int i;

    GFL_TCBRemove(character->vblankTask);
    LocalXtransceiverCharacter_FreeCursor(character);
    GFL_MessageDataFree(character->nameMessageData);
    GFL_ArcToolFree(character->arc);
    for (i = 0; i < character->count; i++) {
        if (character->faces[i] != NULL) {
            LocalXtransceiverFace_Free(character, character->faces[i]);
            character->faces[i] = NULL;
        }
    }
    GFL_HeapFree(character);
}

void LocalXtransceiverCharacter_Update(LocalXtransceiverCharacter *character) {
    int i;

    if (character->timer < 20) {
        character->timer++;
    }
    if (character->loading == NULL && character->seq == CHARACTER_SEQUENCE_SWITCH) {
        u32 personCharBase;
        u32 backgroundCharBase;

        if (character->half == 0) {
            personCharBase = GX_BG_CHARBASE(PERSON_CHAR_OFFSET);
            backgroundCharBase = GX_BG_CHARBASE(BACKGROUND_CHAR_OFFSET);
        } else {
            personCharBase = GX_BG_CHARBASE(PERSON_CHAR_OFFSET + FACE_CHAR_HALF);
            backgroundCharBase = GX_BG_CHARBASE(BACKGROUND_CHAR_OFFSET + FACE_CHAR_HALF);
        }
        G2_SetBG2Control256x16Pltt(GX_BG_SCRSIZE_256x16PLTT_256x256, GX_BG_AREAOVER_REPEAT, GX_BG_SCRBASE(0x6800),
                                   personCharBase);
        G2_SetBG3Control256x16Pltt(GX_BG_SCRSIZE_256x16PLTT_256x256, GX_BG_AREAOVER_REPEAT, GX_BG_SCRBASE(0x7000),
                                   backgroundCharBase);
        if (character->half == 0) {
            character->half = 1;
        } else {
            character->half = 0;
        }
        character->seq = CHARACTER_SEQUENCE_LOAD;
        character->timer = 0;
    }
    if (character->loading != NULL) {
        if (LocalXtransceiverFace_IsLoaded(character->loading) == TRUE) {
            character->loading = NULL;
            if (character->seq >= CHARACTER_SEQUENCE_SWITCH - 1) {
                character->ready = TRUE;
            }
        }
    }
    if (character->loading == NULL) {
        switch (character->seq) {
        case CHARACTER_SEQUENCE_CREATE:
        case CHARACTER_SEQUENCE_CREATE + 1:
        case CHARACTER_SEQUENCE_CREATE + 2:
        case CHARACTER_SEQUENCE_CREATE + 3: {
            u8 index = character->seq - CHARACTER_SEQUENCE_CREATE;

            if (character->faceSetups[index].person != LOCAL_XTRANSCEIVER_PERSON_NONE) {
                character->faces[index] =
                    LocalXtransceiverFace_Create(character, &character->faceSetups[index], index, character->heapId);
            }
            character->seq++;
            break;
        }
        case CHARACTER_SEQUENCE_LOAD:
        case CHARACTER_SEQUENCE_LOAD + 1:
        case CHARACTER_SEQUENCE_LOAD + 2:
        case CHARACTER_SEQUENCE_LOAD + 3: {
            u8 index = character->seq - CHARACTER_SEQUENCE_LOAD;

            if (character->faces[index] != NULL) {
                LocalXtransceiverFace_StartLoad(character->faces[index], character->half);
                character->loading = character->faces[index];
                // A call of two has no more faces to load
                if (character->count == 2 && character->seq == CHARACTER_SEQUENCE_LOAD + 1) {
                    character->seq = CHARACTER_SEQUENCE_SWITCH;
                } else {
                    character->seq++;
                }
            } else {
                character->seq++;
            }
            break;
        }
        }
    }
    for (i = 0; i < character->count; i++) {
        if (character->faces[i] != NULL) {
            LocalXtransceiverFace_Update(character->faces[i]);
        }
    }
}

void LocalXtransceiverCharacter_Start(LocalXtransceiverCharacter *character, const LocalXtransceiverFaceSetup *setups,
                                      int count) {
    BOOL freed;
    int i;
    u32 screenFile;

    character->ready = FALSE;
    character->count = count;
    character->timer = 0;
    character->half = 1;
    character->seq = CHARACTER_SEQUENCE_CREATE;
    character->loading = NULL;
    screenFile = count == 2 ? 42 : 43;
    freed = FALSE;
    loadBGScreenToVramByFileNoReserveNegAlign(character->arc, screenFile, 2, 0, 0, FALSE, character->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(character->arc, screenFile, 3, 0, 0, FALSE, character->heapId);
    for (i = 0; i < LOCAL_XTRANSCEIVER_FACES; i++) {
        if (character->faces[i] != NULL) {
            LocalXtransceiverFace_Free(character, character->faces[i]);
            character->faces[i] = NULL;
            freed = TRUE;
        }
    }
    if (freed) {
        GFL_BGSystemLoadScript(0);
    }
    MI_CpuCopy8(setups, character->faceSetups, sizeof(character->faceSetups));
}

BOOL LocalXtransceiverCharacter_IsReady(LocalXtransceiverCharacter *character) {
    return character->ready;
}

void LocalXtransceiverCharacter_SetVisible(LocalXtransceiverCharacter *character, BOOL visible) {
    int i;

    character->visibleChanged = TRUE;
    character->visible = visible;
    for (i = 0; i < character->count; i++) {
        if (character->faces[i] != NULL) {
            LocalXtransceiverFace_SetVisible(character->faces[i], character->visible);
        }
    }
    if (!character->visible) {
        LocalXtransceiverCharacter_HideCursor(character);
    }
}

LocalXtransceiverFace *LocalXtransceiverCharacter_GetFace(LocalXtransceiverCharacter *character, int index) {
    return character->faces[index];
}

static void LocalXtransceiverFace_TalkCore(LocalXtransceiverFace *face, MessageData *messageData, u16 messageId,
                                           u32 keyWait) {
    // The window is on the other half of the screen than the face
    LocalXtransceiverMessage_OpenTalkWindow(
        face->character->setup.message, face->index < 2 ? LOCAL_XTRANSCEIVER_TALK_BOTTOM : LOCAL_XTRANSCEIVER_TALK_TOP);
    LocalXtransceiverCharacter_ShowCursor(face->character, face->index);
    LocalXtransceiverMessage_StartTalk(face->character->setup.message, messageData, messageId, keyWait);
}

void LocalXtransceiverFace_Talk(LocalXtransceiverFace *face, MessageData *messageData, u16 messageId) {
    LocalXtransceiverFace_TalkCore(face, messageData, messageId, FALSE);
}

void LocalXtransceiverFace_TalkKeyWait(LocalXtransceiverFace *face, MessageData *messageData, u16 messageId) {
    LocalXtransceiverFace_TalkCore(face, messageData, messageId, TRUE);
}

BOOL LocalXtransceiverFace_UpdateTalk(LocalXtransceiverFace *face, LocalXtransceiverCharacter *character) {
    if (LocalXtransceiverMessage_IsTalkFinished(face->character->setup.message)) {
        LocalXtransceiverCharacter_HideCursor(face->character);
        LocalXtransceiverFace_StopTalking(face);
        return TRUE;
    }
    // The mouth moves while characters are printed
    if (LocalXtransceiverMessage_IsTalkPaused(face->character->setup.message)) {
        LocalXtransceiverFace_SetTalking(face, FALSE);
    } else {
        LocalXtransceiverFace_SetTalking(face, TRUE);
    }
    return FALSE;
}

static LocalXtransceiverFace *LocalXtransceiverFace_Create(LocalXtransceiverCharacter *character,
                                                           const LocalXtransceiverFaceSetup *setup, u32 index,
                                                           HeapID heapId) {
    LocalXtransceiverFace *face =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverFace), TRUE, "local_tvt_chara.c", 794);

    face->character = character;
    face->heapId = heapId;
    face->index = index;
    face->person = setup->person;
    face->background = setup->background;
    face->object = setup->object;
    face->nameMessage = setup->nameMessage;
    face->frame = 0;
    face->unk5 = 0;
    face->namePending = FALSE;
    face->talking = FALSE;
    face->blinkTimer = GFL_RandomLCAlt(75);
    face->objectPalette = FACE_RESOURCE_NONE;
    face->objectChars = FACE_RESOURCE_NONE;
    face->objectCellAnims = FACE_RESOURCE_NONE;
    if (face->person == LOCAL_XTRANSCEIVER_PERSON_PLAYER && getTrainerGender(character->setup.playerInfo) == 1) {
        face->person = LOCAL_XTRANSCEIVER_PERSON_PLAYER_FEMALE;
    }
    LocalXtransceiverFace_LoadGraphics(face, character, heapId);
    LocalXtransceiverFace_LoadPalettes(face, character, heapId);
    LocalXtransceiverFace_CreateName(face, character, heapId);
    LocalXtransceiverFace_CreateObject(face, character, setup->object, character->count, heapId);
    face->state = FACE_STATE_IDLE;
    face->charFile = NULL;
    face->frameTimer = GFL_RandomLCAlt(40);
    face->talkTimer = 0;
    return face;
}

static void LocalXtransceiverFace_Free(LocalXtransceiverCharacter *character, LocalXtransceiverFace *face) {
    LocalXtransceiverFace_FreeObject(face);
    CellActor_Delete(face->eyes);
    CellActor_Delete(face->mouth);
    CellActorSystem_FreePltt(face->palette);
    CellActorSystem_FreeChars(face->chars);
    CellActorSystem_FreeCellAnims(face->cellAnims);
    BmpWindow_ClearScreen(face->nameWindow);
    BmpWindow_Free(face->nameWindow);
    if (face->charFile != NULL) {
        GFL_HeapFree(face->charFile);
    }
    GFL_HeapFree(face);
}

static void LocalXtransceiverFace_Update(LocalXtransceiverFace *face) {
    u32 size = face->character->count == 2 ? FACE_CHAR_SIZE_LARGE : FACE_CHAR_SIZE;
    u32 half = face->character->half == 0 ? 0 : FACE_CHAR_HALF;
    u32 srcOffset = face->character->count == 2 ? 0 : 0x1c00;

    // Load the other frame of the person and the background again into the half that isn't shown
    switch (face->state) {
    case FACE_STATE_READ_PERSON:
        face->step = 0;
        LocalXtransceiverFace_ReadChars(face, face->character->arc,
                                        face->frame + sLocalXtransceiverPersonFiles[face->person].chars, face->heapId);
        face->state = FACE_STATE_COPY_PERSON;
        break;
    case FACE_STATE_COPY_PERSON:
        LocalXtransceiverFace_CopyChars(face, srcOffset + face->step * FACE_CHAR_STEP,
                                        half + (size * face->index + PERSON_CHAR_OFFSET + face->step * FACE_CHAR_STEP),
                                        FACE_CHAR_STEP);
        face->step++;
        if (face->step * FACE_CHAR_STEP >= size) {
            face->state = FACE_STATE_READ_BACKGROUND;
            GFL_HeapFree(face->charFile);
            face->charFile = NULL;
        }
        break;
    case FACE_STATE_READ_BACKGROUND:
        face->step = 0;
        LocalXtransceiverFace_ReadChars(
            face, face->character->arc,
            sLocalXtransceiverBackgroundFiles[face->background][face->character->setup.timeOfDay].chars, face->heapId);
        face->state = FACE_STATE_COPY_BACKGROUND;
        break;
    case FACE_STATE_COPY_BACKGROUND:
        LocalXtransceiverFace_CopyChars(
            face, srcOffset + face->step * FACE_CHAR_STEP,
            half + (size * face->index + BACKGROUND_CHAR_OFFSET + face->step * FACE_CHAR_STEP), FACE_CHAR_STEP);
        face->step++;
        if (face->step * FACE_CHAR_STEP >= size) {
            face->state = FACE_STATE_LOADED;
            GFL_HeapFree(face->charFile);
            face->charFile = NULL;
        }
        break;
    }
    if (face->frameTimer < 40) {
        face->frameTimer++;
    } else if (face->state == FACE_STATE_LOADED || face->state == FACE_STATE_IDLE) {
        face->frameTimer = 0;
        face->frame = face->frame == 0;
        if (face->unk5 == 0) {
            face->unk5 = 1;
        } else {
            face->unk5 = 0;
        }
    }
    {
        PrintQueue *queue = LocalXtransceiverMessage_GetPrintQueue(face->character->setup.message);

        if (face->namePending == TRUE && PrintQueue_IsEmpty(queue) == TRUE) {
            BmpWindow_FlushChar(face->nameWindow);
            face->namePending = FALSE;
        }
    }
    face->blinkTimer += (u16)(GFL_RandomLC(2) + 1);
    if (face->blinkTimer >= 150) {
        CellActor_StartAnim(face->eyes);
        CellActor_RestartAnim(face->eyes);
        face->blinkTimer = 0;
    }
    // The mouth keeps moving for a while after the characters stop
    if (face->talking == TRUE || face->talkTimer != 0) {
        if (!CellActor_IsAnimActive(face->mouth)) {
            CellActor_StartAnim(face->mouth);
        }
    } else {
        if (CellActor_IsAnimActive(face->mouth) == TRUE) {
            if (CellActor_GetAnimFrame(face->mouth) == 0) {
                CellActor_StopAnim(face->mouth);
            }
        }
    }
    if (face->talkTimer != 0) {
        face->talkTimer--;
    }
}

static void LocalXtransceiverFace_StartLoad(LocalXtransceiverFace *face, u8 half) {
    face->state = FACE_STATE_READ_PERSON;
}

static BOOL LocalXtransceiverFace_IsLoaded(LocalXtransceiverFace *face) {
    if (face->state == FACE_STATE_LOADED) {
        return TRUE;
    }
    return FALSE;
}

static void LocalXtransceiverFace_LoadPalettes(LocalXtransceiverFace *face, LocalXtransceiverCharacter *character,
                                               HeapID heapId) {
    u8 height = 24;

    if (character->count != 2) {
        height = 12;
    }

    GFL_G2DIOLoadArcNCLR(character->arc, sLocalXtransceiverPersonFiles[face->person].palette, 2, 0,
                         face->index * 0x200 + 0x4000, 0x200, heapId);
    GFL_G2DIOLoadArcNCLR(character->arc,
                         sLocalXtransceiverBackgroundFiles[face->background][face->character->setup.timeOfDay].palette,
                         2, 0, face->index * 0x200 + 0x6000, 0x200, heapId);
    GFL_BGSystemSetScriptPaletteNumber(2, (face->index % 2) * 16, (face->index / 2) * height, 16, height, face->index);
    GFL_BGSystemSetScriptPaletteNumber(3, (face->index % 2) * 16, (face->index / 2) * height, 16, height, face->index);
    GFL_BGSystemQueueScriptLoad(3);
    GFL_BGSystemQueueScriptLoad(2);
}

static void LocalXtransceiverFace_LoadGraphics(LocalXtransceiverFace *face, LocalXtransceiverCharacter *character,
                                               HeapID heapId) {
    u32 size;
    u32 srcOffset;
    CellActorSetup setup;

    if (character->count == 2) {
        size = FACE_CHAR_SIZE_LARGE;
        srcOffset = 0;
    } else {
        size = FACE_CHAR_SIZE;
        srcOffset = 0x1c00;
    }
    LocalXtransceiverFace_ReadChars(face, character->arc, sLocalXtransceiverPersonFiles[face->person].chars, heapId);
    LocalXtransceiverFace_CopyChars(face, srcOffset, size * face->index + PERSON_CHAR_OFFSET, size);
    GFL_HeapFree(face->charFile);
    LocalXtransceiverFace_ReadChars(
        face, character->arc, sLocalXtransceiverBackgroundFiles[face->background][character->setup.timeOfDay].chars,
        heapId);
    LocalXtransceiverFace_CopyChars(face, srcOffset, size * face->index + BACKGROUND_CHAR_OFFSET, size);
    GFL_HeapFree(face->charFile);
    face->palette = CellActorSystem_LoadPlttEx(character->arc, sLocalXtransceiverPersonFiles[face->person].obj, 0,
                                               (face->index * 2 + 3) * 0x20, heapId);
    face->chars = CellActorSystem_LoadChars(character->arc, sLocalXtransceiverPersonFiles[face->person].obj + 1, FALSE,
                                            0, heapId);
    face->cellAnims = CellActorSystem_LoadCellAnims(character->arc, sLocalXtransceiverPersonFiles[face->person].obj + 2,
                                                    sLocalXtransceiverPersonFiles[face->person].obj + 3, heapId);
    setup.priority = 10;
    setup.bgPriority = 1;
    setup.x = (face->index % 2) * 128 + 64;
    setup.y = (face->index / 2) * 96 + 48;
    if (character->count == 2) {
        setup.y += 56;
    }
    setup.sequence = 0;
    face->eyes =
        CellActor_Create(character->setup.unit, face->chars, face->palette, face->cellAnims, &setup, 0, heapId);
    CellActor_SetVisible(face->eyes, FALSE);
    CellActor_SetAutoAnim(face->eyes, TRUE);
    CellActor_StopAnim(face->eyes);
    setup.sequence = 1;
    face->mouth =
        CellActor_Create(character->setup.unit, face->chars, face->palette, face->cellAnims, &setup, 0, heapId);
    CellActor_SetVisible(face->mouth, FALSE);
    CellActor_SetAutoAnim(face->mouth, TRUE);
    CellActor_StopAnim(face->mouth);
}

static void LocalXtransceiverFace_ReadChars(LocalXtransceiverFace *face, ArcTool *arc, u32 fileId, HeapID heapId) {
    face->charFile = GFL_G2DIOReadBGNCGRArc(arc, fileId, FALSE, &face->charData, heapId);
}

static void LocalXtransceiverFace_CopyChars(LocalXtransceiverFace *face, u32 srcOffset, u32 destOffset, u32 size) {
    MIi_CpuCopy32((u8 *)face->charData->pRawData + srcOffset, (void *)(HW_BG_VRAM + destOffset), size);
}

static void LocalXtransceiverFace_CreateName(LocalXtransceiverFace *face, LocalXtransceiverCharacter *character,
                                             HeapID heapId) {
    u32 messageId;
    Font *font;
    PrintQueue *queue;
    StringBuf *name;

    face->nameWindow = BmpWindow_CreateDynamic(0, sLocalXtransceiverNamePositions[face->index].x + 2,
                                               sLocalXtransceiverNamePositions[face->index].y + 1, 12, 2, 12, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(face->nameWindow), 0);
    BmpWindow_FlushChar(face->nameWindow);
    BmpWindow_FlushMap(face->nameWindow);
    GFL_BGSystemLoadScript(0);
    messageId = face->person;
    font = LocalXtransceiverMessage_GetFont(character->setup.message);
    queue = LocalXtransceiverMessage_GetPrintQueue(character->setup.message);
    if (face->nameMessage != LOCAL_XTRANSCEIVER_NAME_DEFAULT) {
        messageId = face->nameMessage;
    }
    name = GFL_MessageDataLoadStringBufferNew(character->nameMessageData, messageId);
    // The names of the player and the rival are words of their messages
    if (messageId == LOCAL_XTRANSCEIVER_PERSON_PLAYER || messageId == LOCAL_XTRANSCEIVER_PERSON_PLAYER_FEMALE ||
        messageId == LOCAL_XTRANSCEIVER_PERSON_RIVAL) {
        StringBuf *formatted = GFL_StringBufCreate(0x80, heapId);
        PlayerInfo *playerInfo = character->setup.playerInfo;
        RivalDataSave *rival = character->setup.rival;
        WordSet *wordSet = GFL_WordSetSystemCreateDefault(heapId);

        copyVarForText(wordSet, 0, playerInfo);
        GFL_WordSetLoadString(wordSet, 1, getPtrToRivalName(rival));
        GFL_WordSetFormatStringBuffer(wordSet, formatted, name);
        GFL_StringBufFree(name);
        GFL_WordSetSystemFree(wordSet);
        name = formatted;
    }
    face->nameWidth = GFL_FontGetBlockWidth(name, font, 0);
    // The outline, then the name
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(face->nameWindow), (96 - face->nameWidth) / 2 + 1, 1, name, font,
                          PRINT_COLOR(15, 0, 0));
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(face->nameWindow), (96 - face->nameWidth) / 2 - 1, 1, name, font,
                          PRINT_COLOR(15, 0, 0));
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(face->nameWindow), (96 - face->nameWidth) / 2, 2, name, font,
                          PRINT_COLOR(15, 0, 0));
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(face->nameWindow), (96 - face->nameWidth) / 2, 0, name, font,
                          PRINT_COLOR(15, 0, 0));
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(face->nameWindow), (96 - face->nameWidth) / 2, 1, name, font,
                          PRINT_COLOR(1, 0, 0));
    GFL_StringBufFree(name);
    face->namePending = TRUE;
}

static u8 LocalXtransceiverFace_GetNameWidth(LocalXtransceiverFace *face) {
    return face->nameWidth;
}

static void LocalXtransceiverFace_SetTalking(LocalXtransceiverFace *face, BOOL talking) {
    if (face->talking == TRUE && !talking) {
        face->talkTimer = 70;
    }
    face->talking = talking;
}

static void LocalXtransceiverFace_StopTalking(LocalXtransceiverFace *face) {
    face->talkTimer = 0;
    face->talking = FALSE;
}

static void LocalXtransceiverFace_CreateObject(LocalXtransceiverFace *face, LocalXtransceiverCharacter *character,
                                               u16 object, int count, HeapID heapId) {
    u32 paletteFile;
    u32 charFile;
    u32 cellFile;
    u32 animFile;
    CellActorSetup setup;

    if (object == LOCAL_XTRANSCEIVER_OBJECT_NONE) {
        return;
    }
    if (count == 2) {
        paletteFile = sLocalXtransceiverObjectFiles[object][0].palette;
        charFile = sLocalXtransceiverObjectFiles[object][0].chars;
        cellFile = sLocalXtransceiverObjectFiles[object][0].cells;
        animFile = sLocalXtransceiverObjectFiles[object][0].anims;
    } else {
        paletteFile = sLocalXtransceiverObjectFiles[object][1].palette;
        charFile = sLocalXtransceiverObjectFiles[object][1].chars;
        cellFile = sLocalXtransceiverObjectFiles[object][1].cells;
        animFile = sLocalXtransceiverObjectFiles[object][1].anims;
    }
    face->objectPalette = CellActorSystem_LoadPlttEx(character->arc, paletteFile, 0, (face->index + 12) * 0x20, heapId);
    face->objectChars = CellActorSystem_LoadChars(character->arc, charFile, FALSE, 0, heapId);
    face->objectCellAnims = CellActorSystem_LoadCellAnims(character->arc, cellFile, animFile, heapId);
    setup.priority = 10;
    setup.bgPriority = 2;
    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.x = sLocalXtransceiverObjectPositions[face->index].x;
    setup.y = sLocalXtransceiverObjectPositions[face->index].y;
    face->objectActor = CellActor_Create(character->setup.unit, face->objectChars, face->objectPalette,
                                         face->objectCellAnims, &setup, 0, heapId);
    CellActor_SetVisible(face->objectActor, FALSE);
    CellActor_SetAutoAnim(face->objectActor, TRUE);
    CellActor_SetAnimTime(face->objectActor, GFL_RandomLCAlt(0x4000));
}

static void LocalXtransceiverFace_FreeObject(LocalXtransceiverFace *face) {
    if (face->objectActor != NULL) {
        CellActor_Delete(face->objectActor);
        face->objectActor = NULL;
    }
    if (face->objectPalette != FACE_RESOURCE_NONE) {
        CellActorSystem_FreePltt(face->objectPalette);
        face->objectPalette = FACE_RESOURCE_NONE;
    }
    if (face->objectChars != FACE_RESOURCE_NONE) {
        CellActorSystem_FreeChars(face->objectChars);
        face->objectChars = FACE_RESOURCE_NONE;
    }
    if (face->objectCellAnims != FACE_RESOURCE_NONE) {
        CellActorSystem_FreeCellAnims(face->objectCellAnims);
        face->objectCellAnims = FACE_RESOURCE_NONE;
    }
}

static void LocalXtransceiverFace_SetVisible(LocalXtransceiverFace *face, BOOL visible) {
    if (face->objectActor != NULL) {
        CellActor_SetVisible(face->objectActor, visible);
    }
    CellActor_SetVisible(face->eyes, visible);
    CellActor_SetVisible(face->mouth, visible);
}

// The cursor that points at the name of the face that talks
static void LocalXtransceiverCharacter_CreateCursor(LocalXtransceiverCharacter *character) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_TVT, character->heapId);
    CellActorSetup setup;

    character->cursorPalette = CellActorSystem_LoadPlttEx(arc, 3, 0, 0, character->heapId);
    character->cursorChars = CellActorSystem_LoadChars(arc, 27, FALSE, 0, character->heapId);
    character->cursorCellAnims = CellActorSystem_LoadCellAnims(arc, 21, 24, character->heapId);
    GFL_ArcToolFree(arc);
    setup.priority = 10;
    setup.bgPriority = 1;
    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    character->cursor = CellActor_Create(character->setup.unit, character->cursorChars, character->cursorPalette,
                                         character->cursorCellAnims, &setup, 0, character->heapId);
    CellActor_SetVisible(character->cursor, FALSE);
    CellActor_SetAutoAnim(character->cursor, TRUE);
}

static void LocalXtransceiverCharacter_FreeCursor(LocalXtransceiverCharacter *character) {
    CellActor_Delete(character->cursor);
    CellActorSystem_FreePltt(character->cursorPalette);
    CellActorSystem_FreeChars(character->cursorChars);
    CellActorSystem_FreeCellAnims(character->cursorCellAnims);
}

static void LocalXtransceiverCharacter_ShowCursor(LocalXtransceiverCharacter *character, u32 index) {
    CellActorPosition pos;
    u8 nameWidth = LocalXtransceiverFace_GetNameWidth(LocalXtransceiverCharacter_GetFace(character, index));

    pos.x = nameWidth / 2 + (sLocalXtransceiverNamePositions[index].x * 8 + 80);
    pos.y = sLocalXtransceiverNamePositions[index].y * 8 + 16;
    CellActor_SetSurfacePosition(character->cursor, &pos, 0);
    CellActor_SetVisible(character->cursor, TRUE);
    CellActor_RestartAnim(character->cursor);
}

static void LocalXtransceiverCharacter_HideCursor(LocalXtransceiverCharacter *character) {
    CellActor_SetVisible(character->cursor, FALSE);
}

static void LocalXtransceiverCharacter_VBlank(TCB *tcb, void *data) {
    LocalXtransceiverCharacter *character = data;

    if (character->visibleChanged) {
        character->visibleChanged = FALSE;
        GFL_BGSystemSetBGEnabled(0, character->visible);
        GFL_BGSystemSetBGEnabled(3, character->visible);
        GFL_BGSystemSetBGEnabled(2, character->visible);
    }
}
