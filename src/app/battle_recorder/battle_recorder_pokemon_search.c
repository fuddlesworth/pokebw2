// The ROM names this file br_pokesearch.c.
// The Battle Recorder's Pokémon search: nine buttons for the first letter of a Pokémon's name, then the list of the
// Pokémon that the Pokédex has seen with that letter. The name is the ROM's string, which GFL_HeapAllocate is given.

#include "types.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_pokemon_search.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_species_names.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu_work.h"

// The first letters, which the buttons are for
#define BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX 9

// The file of ARCID_POKEDEX_DATA with the Pokémon sorted by the first letter of their names
#define BATTLE_RECORDER_POKEMON_SEARCH_ARC_FILE 5

// BR_RES_BG_* of the letter buttons' screen and of the list's

// The steps of BattleRecorderPokemonSearch_Main
enum {
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_START,
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_WAIT,
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LETTER,
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LIST,
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_OUT_WAIT,
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_OUT,
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_CHANGE,
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_IN,
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_0,
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_1,
    BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_2,
};

// What BattleRecorderPokemonSearch_CheckTouch gives when no letter is touched
#define BATTLE_RECORDER_POKEMON_SEARCH_LETTER_NONE BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX

// Which of its two screens it shows
enum {
    BATTLE_RECORDER_POKEMON_SEARCH_MODE_LETTER,
    BATTLE_RECORDER_POKEMON_SEARCH_MODE_LIST,
};

struct BattleRecorderPokemonSearch {
    u32 seq;
    u32 nextSequence;
    // BR_POKESEARCH_SELECT_*
    u32 select;
    u32 letter;
    // The species the p_list selected
    u32 species;
    // Whether the Pokédex has seen a Pokémon of each letter
    u8 isLetterSeen[BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX];
    BOOL isEnd;
    HeapID heapId;
    BattleRecorderResource *res;
    BattleRecorderButton *button;
    BattleRecorderFade *fade;
    CellActorUnit *unit;
    BmpOamSystem *bmpoam;
    PrintQueue *que;
    BattleRecorderMessageWindow *msgwin[BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX];
    ListMenuOption *listData;
    BattleRecorderList *p_list;
    BOOL isActive;
    u32 mode;
    BattleRecorderBallEffect *ballMain;
    BattleRecorderBallEffect *ballSub;
    PokemonDexSave *pokedex;
    // The species sorted by letter, and how many
    u16 *monsnoTable;
    u32 monsnoTableNumber;
    // The species of the chosen letter that the Pokédex has seen, and how many
    u16 *monsnoBuffer;
    u32 monsnoNumber;
};

static const u16 sc_pokemonSearch_letter_index[BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX + 1] = {
    0x0000, 0x0070, 0x00b8, 0x00fd, 0x013b, 0x0188, 0x01cf, 0x0253, 0x027d, 0x0289,
};

static const BattleRecorderListParam sc_pokemonSearch_list_param = {
    NULL, 0, 8, 3, 16, 12, 14, 4, 2, BATTLE_RECORDER_LIST_TYPE_TOUCH, NULL, NULL, NULL, NULL, NULL,
};

static const TouchRect sc_pokemonSearch_touch_rects[BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX + 1] = {
    { 0x18, 0x38, 0x10, 0x30 },           { 0x18, 0x38, 0x40, 0x60 }, { 0x18, 0x38, 0x70, 0x90 },
    { 0x18, 0x38, 0xa0, 0xc0 },           { 0x18, 0x38, 0xd0, 0xf0 }, { 0x48, 0x68, 0x10, 0x30 },
    { 0x48, 0x68, 0x40, 0x60 },           { 0x48, 0x68, 0x70, 0x90 }, { 0x48, 0x68, 0xa0, 0xc0 },
    { TOUCH_RECT_END, 0xff, 0xff, 0xff },
};

static void BattleRecorderPokemonSearch_InitButton(BattleRecorderPokemonSearch *work);
static void BattleRecorderPokemonSearch_ExitButton(BattleRecorderPokemonSearch *work);
static void BattleRecorderPokemonSearch_InitLetterWindow(BattleRecorderPokemonSearch *work);
static void BattleRecorderPokemonSearch_ExitLetterWindow(BattleRecorderPokemonSearch *work);
static void BattleRecorderPokemonSearch_InitList(BattleRecorderPokemonSearch *work);
static void BattleRecorderPokemonSearch_ExitList(BattleRecorderPokemonSearch *work);
static u32 BattleRecorderPokemonSearch_CheckTouch(BattleRecorderPokemonSearch *work);
static BOOL BattleRecorderPokemonSearch_IsLetterSeen(PokemonDexSave *pokedex, unsigned int letter, const u16 *table);
static u16 *BattleRecorderPokemonSearch_CreateMonsList(PokemonDexSave *pokedex, unsigned int letter, const u16 *table,
                                                       u32 *num, HeapID heapId);
static u16 *BattleRecorderPokemonSearch_LoadMonsTable(HeapID heapId, u32 *num);

BattleRecorderPokemonSearch *BattleRecorderPokemonSearch_Init(PokemonDexSave *pokedex, BattleRecorderResource *res,
                                                              CellActorUnit *unit, BmpOamSystem *bmpoam,
                                                              BattleRecorderFade *fade,
                                                              BattleRecorderBallEffect *ballMain,
                                                              BattleRecorderBallEffect *ballSub, HeapID heapId) {
    BattleRecorderPokemonSearch *work;
    int i;

    work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderPokemonSearch), FALSE, "br_pokesearch.c", 298);
    MI_CpuFill8(work, 0, sizeof(BattleRecorderPokemonSearch));

    work->heapId = heapId;
    work->pokedex = pokedex;
    work->res = res;
    work->fade = fade;
    work->unit = unit;
    work->bmpoam = bmpoam;
    work->que = PrintQueue_CreateDefault(work->heapId);
    work->monsnoTable = BattleRecorderPokemonSearch_LoadMonsTable(HEAPID_TAIL(heapId), &work->monsnoTableNumber);
    work->ballMain = ballMain;
    work->ballSub = ballSub;

    for (i = 0; i < BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX; i++) {
        work->isLetterSeen[i] = BattleRecorderPokemonSearch_IsLetterSeen(work->pokedex, i, work->monsnoTable);
    }
    return work;
}

void BattleRecorderPokemonSearch_Exit(BattleRecorderPokemonSearch *work) {
    if (work->monsnoBuffer != NULL) {
        GFL_HeapFree(work->monsnoBuffer);
        work->monsnoBuffer = NULL;
    }
    GFL_HeapFree(work->monsnoTable);
    PrintQueue_Free(work->que);
    GFL_HeapFree(work);
}

void BattleRecorderPokemonSearch_Main(BattleRecorderPokemonSearch *work) {
    if (work->isActive) {
        switch (work->seq) {
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_START:
            work->seq++;
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_WAIT:
            work->seq = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LETTER;
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LETTER: {
            u32 x, y;
            BOOL isTouch;

            work->letter = BattleRecorderPokemonSearch_CheckTouch(work);
            isTouch = GFL_HIDGetTouchPressedPoint(&x, &y);
            if (BattleRecorderButton_GetTrg(work->button, x, y) & isTouch) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(work->ballSub, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                work->seq = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_0;
                work->select = BATTLE_RECORDER_POKEMON_SEARCH_SELECT_CANCEL;
            } else if (work->letter != BATTLE_RECORDER_POKEMON_SEARCH_LETTER_NONE) {
                work->seq = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_OUT_WAIT;
                work->nextSequence = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LIST;
            }
            break;
        }
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LIST: {
            u32 x, y;
            BOOL isTouch;

            BattleRecorderList_Main(work->p_list);
            work->species = BattleRecorderList_GetSelect(work->p_list);
            isTouch = GFL_HIDGetTouchPressedPoint(&x, &y);
            if (BattleRecorderButton_GetTrg(work->button, x, y) & isTouch) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(work->ballSub, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                work->seq = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_OUT_WAIT;
                work->nextSequence = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LETTER;
            } else if (work->species != BATTLE_RECORDER_LIST_SELECT_NONE) {
                work->seq = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_0;
                work->select = BATTLE_RECORDER_POKEMON_SEARCH_SELECT_DECIDE;
            }
            break;
        }
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_OUT_WAIT:
            if (BattleRecorderBallEffect_IsEnd(work->ballSub)) {
                BattleRecorderFade_StartFade(work->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                             BATTLE_RECORDER_FADE_DISPLAY_SUB, BATTLE_RECORDER_FADE_DIRECTION_OUT);
                work->seq++;
            }
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_OUT:
            if (BattleRecorderFade_IsEnd(work->fade)) {
                work->seq++;
            }
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_CHANGE:
            if (work->nextSequence == BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LIST) {
                BattleRecorderPokemonSearch_ExitLetterWindow(work);
                // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
                if (!(work->monsnoBuffer == NULL)) {
                    GFL_DebugAssertFail("", 0, "p_wk->p_monsno_buff == NULL");
                }
                work->monsnoBuffer = BattleRecorderPokemonSearch_CreateMonsList(
                    work->pokedex, work->letter, work->monsnoTable, &work->monsnoNumber, work->heapId);
                BattleRecorderPokemonSearch_InitList(work);
            } else {
                BattleRecorderPokemonSearch_ExitList(work);
                if (work->monsnoBuffer != NULL) {
                    GFL_HeapFree(work->monsnoBuffer);
                    work->monsnoBuffer = NULL;
                }
                BattleRecorderPokemonSearch_InitLetterWindow(work);
            }
            BattleRecorderFade_StartFade(work->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_SUB, BATTLE_RECORDER_FADE_DIRECTION_IN);
            work->seq++;
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_IN:
            if (BattleRecorderFade_IsEnd(work->fade)) {
                work->seq = work->nextSequence;
            }
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_0:
            work->seq++;
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_1:
            work->seq++;
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_2:
            work->isEnd = TRUE;
            break;
        }
    }
    BattleRecorderPokemonSearch_PrintMain(work);
}

BOOL BattleRecorderPokemonSearch_PrintMain(BattleRecorderPokemonSearch *work) {
    BOOL ret = TRUE;
    int i;

    for (i = 0; i < BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX; i++) {
        if (work->msgwin[i] != NULL) {
            ret &= BattleRecorderMessageWindow_Main(work->msgwin[i]);
        }
    }
    return ret & PrintQueue_Main(work->que);
}

void BattleRecorderPokemonSearch_StartUp(BattleRecorderPokemonSearch *work) {
    BattleRecorderPokemonSearch_InitButton(work);
    BattleRecorderPokemonSearch_InitLetterWindow(work);
    work->isActive = TRUE;
}

void BattleRecorderPokemonSearch_CleanUp(BattleRecorderPokemonSearch *work) {
    work->isActive = FALSE;
    if (work->mode == BATTLE_RECORDER_POKEMON_SEARCH_MODE_LIST) {
        BattleRecorderPokemonSearch_ExitList(work);
    } else {
        BattleRecorderPokemonSearch_ExitLetterWindow(work);
    }
    BattleRecorderPokemonSearch_ExitButton(work);
}

u32 BattleRecorderPokemonSearch_GetSelect(const BattleRecorderPokemonSearch *work, u16 *species) {
    if (work->isEnd) {
        if (work->select == BATTLE_RECORDER_POKEMON_SEARCH_SELECT_DECIDE) {
            *species = work->species;
        }
        return work->select;
    }
    return BATTLE_RECORDER_POKEMON_SEARCH_SELECT_NONE;
}

static void BattleRecorderPokemonSearch_InitButton(BattleRecorderPokemonSearch *work) {
    Font *font = BattleRecorderResource_GetFont(work->res);
    MessageData *msg = BattleRecorderResource_GetMessageData(work->res);
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    BOOL ret;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 80;
    setup.y = 168;
    setup.sequence = 0;
    setup.priority = 1;

    // The back button
    ret = BattleRecorderResource_GetObjData(work->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
    GFL_ASSERT(ret);
    work->button =
        BattleRecorderButton_InitEx(&setup, 4, 96, 1, work->unit, work->bmpoam, font, msg, &obj, work->heapId);
}

static void BattleRecorderPokemonSearch_ExitButton(BattleRecorderPokemonSearch *work) {
    BattleRecorderButton_Exit(work->button);
}

static void BattleRecorderPokemonSearch_InitLetterWindow(BattleRecorderPokemonSearch *work) {
    Font *font;
    MessageData *msg;
    int i;

    work->mode = BATTLE_RECORDER_POKEMON_SEARCH_MODE_LETTER;
    BattleRecorderResource_LoadBG(work->res, BATTLE_RECORDER_RESOURCE_BG_POKEMON_SEARCH_LETTER, work->heapId);
    font = BattleRecorderResource_GetFont(work->res);
    msg = BattleRecorderResource_GetMessageData(work->res);

    for (i = 0; i < BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX; i++) {
        u8 x = 2 + (i % 5) * 6;
        u8 y = 4 + (i >= 5 ? 6 : 0);
        u16 color;

        work->msgwin[i] = BattleRecorderMessageWindow_Init(4, x, y, 4, 2, 14, work->que, work->heapId);
        color = work->isLetterSeen[i] ? 0x3da0 : 0x2da0;
        BattleRecorderMessageWindow_SetPosition(work->msgwin[i], 0, 0,
                                                BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_WH_CENTER);
        BattleRecorderMessageWindow_Print(work->msgwin[i], msg, 0x3a + i, font, color);
    }
}

static void BattleRecorderPokemonSearch_ExitLetterWindow(BattleRecorderPokemonSearch *work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX; i++) {
        BattleRecorderMessageWindow_Exit(work->msgwin[i]);
        work->msgwin[i] = NULL;
    }
    GFL_BGSystemLoadScript(4);
    BattleRecorderResource_UnloadBG(work->res, BATTLE_RECORDER_RESOURCE_BG_POKEMON_SEARCH_LETTER);
}

static void BattleRecorderPokemonSearch_InitList(BattleRecorderPokemonSearch *work) {
    BattleRecorderListParam param;
    StringBuf *buf;
    u32 i;

    work->mode = BATTLE_RECORDER_POKEMON_SEARCH_MODE_LIST;
    BattleRecorderResource_LoadBG(work->res, BATTLE_RECORDER_RESOURCE_BG_POKEMON_SEARCH_LIST, work->heapId);
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(work->listData == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_list_data == NULL");
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(work->p_list == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_list == NULL");
    }

    work->listData = ListMenuCore_CreateOptionList(work->monsnoNumber, work->heapId);
    buf = GFL_StringBufCreate(11, work->heapId);
    for (i = 0; i < work->monsnoNumber; i++) {
        GFL_MessageDataLoadStringBuffer(g_PMLSpeciesNamesResident, work->monsnoBuffer[i], buf);
        ListMenuCore_AppendStringBufOption(&work->listData[i], buf, work->monsnoBuffer[i], work->heapId);
    }
    GFL_StringBufFree(buf);

    param = sc_pokemonSearch_list_param;
    param.list = (const BattleRecorderListItem *)work->listData;
    param.listMax = work->monsnoNumber;
    param.res = work->res;
    param.unit = work->unit;
    param.ballCursor = work->ballMain;
    param.ballDecide = work->ballSub;
    work->p_list = BattleRecorderList_Init(&param, work->heapId);
}

static void BattleRecorderPokemonSearch_ExitList(BattleRecorderPokemonSearch *work) {
    BattleRecorderList_Exit(work->p_list);
    work->p_list = NULL;
    ListMenuCore_FreeOptionList(work->listData);
    work->listData = NULL;
    BattleRecorderResource_UnloadBG(work->res, BATTLE_RECORDER_RESOURCE_BG_POKEMON_SEARCH_LIST);
}

static u32 BattleRecorderPokemonSearch_CheckTouch(BattleRecorderPokemonSearch *work) {
    s32 letter = GFL_HIDGetTouchPressedRect(sc_pokemonSearch_touch_rects);

    if (letter != TOUCH_RECT_NONE) {
        if (work->isLetterSeen[letter]) {
            u32 x, y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballSub, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
            GFL_SoundSEPlay(0x703);
            return letter;
        }
        GFL_SoundSEPlay(0x704);
    }
    return BATTLE_RECORDER_POKEMON_SEARCH_LETTER_NONE;
}

static BOOL BattleRecorderPokemonSearch_IsLetterSeen(PokemonDexSave *pokedex, unsigned int letter, const u16 *table) {
    u32 i;
    u32 end = sc_pokemonSearch_letter_index[letter + 1];
    BOOL ret = FALSE;

    for (i = sc_pokemonSearch_letter_index[letter]; i < end; i++) {
        if (PokemonDex_IsSeen(pokedex, table[i])) {
            ret = TRUE;
        }
    }
    return ret;
}

static u16 *BattleRecorderPokemonSearch_CreateMonsList(PokemonDexSave *pokedex, unsigned int letter, const u16 *table,
                                                       u32 *num, HeapID heapId) {
    u16 *buff;
    u32 i;
    u32 end = sc_pokemonSearch_letter_index[letter + 1];
    u32 count = 0;
    u32 start = sc_pokemonSearch_letter_index[letter];

    for (i = start; i < end; i++) {
        if (PokemonDex_IsSeen(pokedex, table[i])) {
            count++;
        }
    }

    buff = GFL_HeapAllocate(heapId, count * sizeof(u16), FALSE, "br_pokesearch.c", 984);
    MI_CpuFill8(buff, 0, count * sizeof(u16));

    {
        u32 n = 0;
        for (i = start; i < end; i++) {
            if (PokemonDex_IsSeen(pokedex, table[i])) {
                buff[n] = table[i];
                n++;
            }
        }

        if (num != NULL) {
            *num = n;
        }
    }
    return buff;
}

static u16 *BattleRecorderPokemonSearch_LoadMonsTable(HeapID heapId, u32 *num) {
    u32 size;
    u16 *table = GFL_ArcSystemReadHeapNewLZGetLen(ARCID_POKEDEX_DATA, BATTLE_RECORDER_POKEMON_SEARCH_ARC_FILE, FALSE,
                                                  heapId, &size);

    *num = size / sizeof(u16);
    return table;
}
