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
    u32 next_sequence;
    // BR_POKESEARCH_SELECT_*
    u32 select;
    u32 letter;
    // The species the p_list selected
    u32 species;
    // Whether the Pokédex has seen a Pokémon of each letter
    u8 is_letter_seen[BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX];
    BOOL is_end;
    HeapID heap_id;
    BattleRecorderResource *res;
    BattleRecorderButton *button;
    BattleRecorderFade *fade;
    CellActorUnit *unit;
    BmpOamSystem *bmpoam;
    PrintQueue *que;
    BattleRecorderMessageWindow *msgwin[BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX];
    ListMenuOption *p_list_data;
    BattleRecorderList *p_list;
    BOOL is_active;
    u32 mode;
    BattleRecorderBallEffect *ball_main;
    BattleRecorderBallEffect *ball_sub;
    PokemonDexSave *pokedex;
    // The species sorted by letter, and how many
    u16 *monsno_table;
    u32 monsno_table_number;
    // The species of the chosen letter that the Pokédex has seen, and how many
    u16 *p_monsno_buffer;
    u32 monsno_number;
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

static void BattleRecorderPokemonSearch_InitButton(BattleRecorderPokemonSearch *p_work);
static void BattleRecorderPokemonSearch_ExitButton(BattleRecorderPokemonSearch *p_work);
static void BattleRecorderPokemonSearch_InitLetterWindow(BattleRecorderPokemonSearch *p_work);
static void BattleRecorderPokemonSearch_ExitLetterWindow(BattleRecorderPokemonSearch *p_work);
static void BattleRecorderPokemonSearch_InitList(BattleRecorderPokemonSearch *p_work);
static void BattleRecorderPokemonSearch_ExitList(BattleRecorderPokemonSearch *p_work);
static u32 BattleRecorderPokemonSearch_CheckTouch(BattleRecorderPokemonSearch *p_work);
static BOOL BattleRecorderPokemonSearch_IsLetterSeen(PokemonDexSave *pokedex, unsigned int letter, const u16 *table);
static u16 *BattleRecorderPokemonSearch_CreateMonsList(PokemonDexSave *pokedex, unsigned int letter, const u16 *table,
                                                       u32 *num, HeapID heapId);
static u16 *BattleRecorderPokemonSearch_LoadMonsTable(HeapID heapId, u32 *num);

BattleRecorderPokemonSearch *BattleRecorderPokemonSearch_Init(PokemonDexSave *pokedex, BattleRecorderResource *res,
                                                              CellActorUnit *unit, BmpOamSystem *bmpoam,
                                                              BattleRecorderFade *fade,
                                                              BattleRecorderBallEffect *ballMain,
                                                              BattleRecorderBallEffect *ballSub, HeapID heapId) {
    BattleRecorderPokemonSearch *p_work;
    int i;

    p_work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderPokemonSearch), FALSE, "br_pokesearch.c", 298);
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderPokemonSearch));

    p_work->heap_id = heapId;
    p_work->pokedex = pokedex;
    p_work->res = res;
    p_work->fade = fade;
    p_work->unit = unit;
    p_work->bmpoam = bmpoam;
    p_work->que = PrintQueue_CreateDefault(p_work->heap_id);
    p_work->monsno_table = BattleRecorderPokemonSearch_LoadMonsTable(HEAPID_TAIL(heapId), &p_work->monsno_table_number);
    p_work->ball_main = ballMain;
    p_work->ball_sub = ballSub;

    for (i = 0; i < BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX; i++) {
        p_work->is_letter_seen[i] = BattleRecorderPokemonSearch_IsLetterSeen(p_work->pokedex, i, p_work->monsno_table);
    }
    return p_work;
}

void BattleRecorderPokemonSearch_Exit(BattleRecorderPokemonSearch *p_work) {
    if (p_work->p_monsno_buffer != NULL) {
        GFL_HeapFree(p_work->p_monsno_buffer);
        p_work->p_monsno_buffer = NULL;
    }
    GFL_HeapFree(p_work->monsno_table);
    PrintQueue_Free(p_work->que);
    GFL_HeapFree(p_work);
}

void BattleRecorderPokemonSearch_Main(BattleRecorderPokemonSearch *p_work) {
    if (p_work->is_active) {
        switch (p_work->seq) {
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_START:
            p_work->seq++;
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_WAIT:
            p_work->seq = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LETTER;
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LETTER: {
            u32 x, y;
            BOOL isTouch;

            p_work->letter = BattleRecorderPokemonSearch_CheckTouch(p_work);
            isTouch = GFL_HIDGetTouchPressedPoint(&x, &y);
            if (BattleRecorderButton_GetTrg(p_work->button, x, y) & isTouch) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(p_work->ball_sub, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                p_work->seq = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_0;
                p_work->select = BATTLE_RECORDER_POKEMON_SEARCH_SELECT_CANCEL;
            } else if (p_work->letter != BATTLE_RECORDER_POKEMON_SEARCH_LETTER_NONE) {
                p_work->seq = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_OUT_WAIT;
                p_work->next_sequence = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LIST;
            }
            break;
        }
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LIST: {
            u32 x, y;
            BOOL isTouch;

            BattleRecorderList_Main(p_work->p_list);
            p_work->species = BattleRecorderList_GetSelect(p_work->p_list);
            isTouch = GFL_HIDGetTouchPressedPoint(&x, &y);
            if (BattleRecorderButton_GetTrg(p_work->button, x, y) & isTouch) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(p_work->ball_sub, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                p_work->seq = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_OUT_WAIT;
                p_work->next_sequence = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LETTER;
            } else if (p_work->species != BATTLE_RECORDER_LIST_SELECT_NONE) {
                p_work->seq = BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_0;
                p_work->select = BATTLE_RECORDER_POKEMON_SEARCH_SELECT_DECIDE;
            }
            break;
        }
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_OUT_WAIT:
            if (BattleRecorderBallEffect_IsEnd(p_work->ball_sub)) {
                BattleRecorderFade_StartFade(p_work->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                             BATTLE_RECORDER_FADE_DISPLAY_SUB, BATTLE_RECORDER_FADE_DIRECTION_OUT);
                p_work->seq++;
            }
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_OUT:
            if (BattleRecorderFade_IsEnd(p_work->fade)) {
                p_work->seq++;
            }
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_CHANGE:
            if (p_work->next_sequence == BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_LIST) {
                BattleRecorderPokemonSearch_ExitLetterWindow(p_work);
                // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
                if (!(p_work->p_monsno_buffer == NULL)) {
                    GFL_DebugAssertFail("", 0, "p_wk->p_monsno_buff == NULL");
                }
                p_work->p_monsno_buffer = BattleRecorderPokemonSearch_CreateMonsList(
                    p_work->pokedex, p_work->letter, p_work->monsno_table, &p_work->monsno_number, p_work->heap_id);
                BattleRecorderPokemonSearch_InitList(p_work);
            } else {
                BattleRecorderPokemonSearch_ExitList(p_work);
                if (p_work->p_monsno_buffer != NULL) {
                    GFL_HeapFree(p_work->p_monsno_buffer);
                    p_work->p_monsno_buffer = NULL;
                }
                BattleRecorderPokemonSearch_InitLetterWindow(p_work);
            }
            BattleRecorderFade_StartFade(p_work->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_SUB, BATTLE_RECORDER_FADE_DIRECTION_IN);
            p_work->seq++;
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_FADE_IN:
            if (BattleRecorderFade_IsEnd(p_work->fade)) {
                p_work->seq = p_work->next_sequence;
            }
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_0:
            p_work->seq++;
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_1:
            p_work->seq++;
            break;
        case BATTLE_RECORDER_POKEMON_SEARCH_SEQUENCE_END_2:
            p_work->is_end = TRUE;
            break;
        }
    }
    BattleRecorderPokemonSearch_PrintMain(p_work);
}

BOOL BattleRecorderPokemonSearch_PrintMain(BattleRecorderPokemonSearch *p_work) {
    BOOL ret = TRUE;
    int i;

    for (i = 0; i < BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX; i++) {
        if (p_work->msgwin[i] != NULL) {
            ret &= BattleRecorderMessageWindow_Main(p_work->msgwin[i]);
        }
    }
    return ret & PrintQueue_Main(p_work->que);
}

void BattleRecorderPokemonSearch_StartUp(BattleRecorderPokemonSearch *p_work) {
    BattleRecorderPokemonSearch_InitButton(p_work);
    BattleRecorderPokemonSearch_InitLetterWindow(p_work);
    p_work->is_active = TRUE;
}

void BattleRecorderPokemonSearch_CleanUp(BattleRecorderPokemonSearch *p_work) {
    p_work->is_active = FALSE;
    if (p_work->mode == BATTLE_RECORDER_POKEMON_SEARCH_MODE_LIST) {
        BattleRecorderPokemonSearch_ExitList(p_work);
    } else {
        BattleRecorderPokemonSearch_ExitLetterWindow(p_work);
    }
    BattleRecorderPokemonSearch_ExitButton(p_work);
}

u32 BattleRecorderPokemonSearch_GetSelect(const BattleRecorderPokemonSearch *cp_work, u16 *species) {
    if (cp_work->is_end) {
        if (cp_work->select == BATTLE_RECORDER_POKEMON_SEARCH_SELECT_DECIDE) {
            *species = cp_work->species;
        }
        return cp_work->select;
    }
    return BATTLE_RECORDER_POKEMON_SEARCH_SELECT_NONE;
}

static void BattleRecorderPokemonSearch_InitButton(BattleRecorderPokemonSearch *p_work) {
    Font *font = BattleRecorderResource_GetFont(p_work->res);
    MessageData *msg = BattleRecorderResource_GetMessageData(p_work->res);
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    BOOL ret;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 80;
    setup.y = 168;
    setup.sequence = 0;
    setup.priority = 1;

    // The back button
    ret = BattleRecorderResource_GetObjData(p_work->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
    GFL_ASSERT(ret);
    p_work->button =
        BattleRecorderButton_InitEx(&setup, 4, 96, 1, p_work->unit, p_work->bmpoam, font, msg, &obj, p_work->heap_id);
}

static void BattleRecorderPokemonSearch_ExitButton(BattleRecorderPokemonSearch *p_work) {
    BattleRecorderButton_Exit(p_work->button);
}

static void BattleRecorderPokemonSearch_InitLetterWindow(BattleRecorderPokemonSearch *p_work) {
    Font *font;
    MessageData *msg;
    int i;

    p_work->mode = BATTLE_RECORDER_POKEMON_SEARCH_MODE_LETTER;
    BattleRecorderResource_LoadBG(p_work->res, BATTLE_RECORDER_POKEMON_SEARCH_BG_LETTER, p_work->heap_id);
    font = BattleRecorderResource_GetFont(p_work->res);
    msg = BattleRecorderResource_GetMessageData(p_work->res);

    for (i = 0; i < BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX; i++) {
        u8 x = 2 + (i % 5) * 6;
        u8 y = 4 + (i >= 5 ? 6 : 0);
        u16 color;

        p_work->msgwin[i] = BattleRecorderMessageWindow_Init(4, x, y, 4, 2, 14, p_work->que, p_work->heap_id);
        color = p_work->is_letter_seen[i] ? 0x3da0 : 0x2da0;
        BattleRecorderMessageWindow_SetPosition(p_work->msgwin[i], 0, 0, BATTLE_RECORDER_MSGWIN_POSITION_WH_CENTER);
        BattleRecorderMessageWindow_Print(p_work->msgwin[i], msg, 0x3a + i, font, color);
    }
}

static void BattleRecorderPokemonSearch_ExitLetterWindow(BattleRecorderPokemonSearch *p_work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_POKEMON_SEARCH_LETTER_MAX; i++) {
        BattleRecorderMessageWindow_Exit(p_work->msgwin[i]);
        p_work->msgwin[i] = NULL;
    }
    GFL_BGSystemLoadScript(4);
    BattleRecorderResource_UnloadBG(p_work->res, BATTLE_RECORDER_POKEMON_SEARCH_BG_LETTER);
}

static void BattleRecorderPokemonSearch_InitList(BattleRecorderPokemonSearch *p_work) {
    BattleRecorderListParam param;
    StringBuf *buf;
    u32 i;

    p_work->mode = BATTLE_RECORDER_POKEMON_SEARCH_MODE_LIST;
    BattleRecorderResource_LoadBG(p_work->res, BATTLE_RECORDER_POKEMON_SEARCH_BG_LIST, p_work->heap_id);
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->p_list_data == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_list_data == NULL");
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->p_list == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_list == NULL");
    }

    p_work->p_list_data = ListMenuCore_CreateOptionList(p_work->monsno_number, p_work->heap_id);
    buf = GFL_StringBufCreate(11, p_work->heap_id);
    for (i = 0; i < p_work->monsno_number; i++) {
        GFL_MessageDataLoadStringBuffer(g_PMLSpeciesNamesResident, p_work->p_monsno_buffer[i], buf);
        ListMenuCore_AppendStringBufOption(&p_work->p_list_data[i], buf, p_work->p_monsno_buffer[i], p_work->heap_id);
    }
    GFL_StringBufFree(buf);

    param = sc_pokemonSearch_list_param;
    param.cp_list = (const BattleRecorderListItem *)p_work->p_list_data;
    param.list_max = p_work->monsno_number;
    param.res = p_work->res;
    param.unit = p_work->unit;
    param.ballCursor = p_work->ball_main;
    param.ballDecide = p_work->ball_sub;
    p_work->p_list = BattleRecorderList_Init(&param, p_work->heap_id);
}

static void BattleRecorderPokemonSearch_ExitList(BattleRecorderPokemonSearch *p_work) {
    BattleRecorderList_Exit(p_work->p_list);
    p_work->p_list = NULL;
    ListMenuCore_FreeOptionList(p_work->p_list_data);
    p_work->p_list_data = NULL;
    BattleRecorderResource_UnloadBG(p_work->res, BATTLE_RECORDER_POKEMON_SEARCH_BG_LIST);
}

static u32 BattleRecorderPokemonSearch_CheckTouch(BattleRecorderPokemonSearch *p_work) {
    s32 letter = GFL_HIDGetTouchPressedRect(sc_pokemonSearch_touch_rects);

    if (letter != TOUCH_RECT_NONE) {
        if (p_work->is_letter_seen[letter]) {
            u32 x, y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_work->ball_sub, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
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
