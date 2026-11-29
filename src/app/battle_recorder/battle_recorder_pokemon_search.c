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
#define BATTLE_RECORDER_POKESEARCH_LETTER_MAX 9

// The file of ARCID_POKEDEX_DATA with the Pokémon sorted by the first letter of their names
#define BATTLE_RECORDER_POKESEARCH_ARC_FILE 5

// BR_RES_BG_* of the letter buttons' screen and of the list's

// The steps of BattleRecorderPokemonSearch_Main
enum {
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_START,
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_WAIT,
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_LETTER,
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_LIST,
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_FADE_OUT_WAIT,
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_FADE_OUT,
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_CHANGE,
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_FADE_IN,
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_END_0,
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_END_1,
    BATTLE_RECORDER_POKESEARCH_SEQUENCE_END_2,
};

// What BattleRecorderPokemonSearch_CheckTouch gives when no letter is touched
#define BATTLE_RECORDER_POKESEARCH_LETTER_NONE BATTLE_RECORDER_POKESEARCH_LETTER_MAX

// Which of its two screens it shows
enum {
    BATTLE_RECORDER_POKESEARCH_MODE_LETTER,
    BATTLE_RECORDER_POKESEARCH_MODE_LIST,
};

struct BrPokeSearch {
    u32 seq;
    u32 next_sequence;
    // BR_POKESEARCH_SELECT_*
    u32 select;
    u32 letter;
    // The species the p_list selected
    u32 species;
    // Whether the Pokédex has seen a Pokémon of each letter
    u8 is_letter_seen[BATTLE_RECORDER_POKESEARCH_LETTER_MAX];
    BOOL is_end;
    HeapID heap_id;
    BrRes *res;
    BrBtn *btn;
    BrFade *fade;
    CellActorUnit *unit;
    BmpOamSys *bmpoam;
    PrintQueue *que;
    BrMsgWin *msgwin[BATTLE_RECORDER_POKESEARCH_LETTER_MAX];
    ListMenuOption *p_list_data;
    BrList *p_list;
    BOOL is_active;
    u32 mode;
    BrBallEffect *ball_main;
    BrBallEffect *ball_sub;
    PokeDexSave *pokedex;
    // The species sorted by letter, and how many
    u16 *monsno_table;
    u32 monsno_table_number;
    // The species of the chosen letter that the Pokédex has seen, and how many
    u16 *p_monsno_buff;
    u32 monsno_number;
};

static const u16 sc_pokesearch_letter_index[BATTLE_RECORDER_POKESEARCH_LETTER_MAX + 1] = {
    0x0000, 0x0070, 0x00b8, 0x00fd, 0x013b, 0x0188, 0x01cf, 0x0253, 0x027d, 0x0289,
};

static const BattleRecorderListParam sc_pokesearch_list_param = {
    NULL, 0, 8, 3, 16, 12, 14, 4, 2, BATTLE_RECORDER_LIST_TYPE_TOUCH, NULL, NULL, NULL, NULL, NULL,
};

static const TouchRect sc_pokesearch_touch_rects[BATTLE_RECORDER_POKESEARCH_LETTER_MAX + 1] = {
    { 0x18, 0x38, 0x10, 0x30 },           { 0x18, 0x38, 0x40, 0x60 }, { 0x18, 0x38, 0x70, 0x90 },
    { 0x18, 0x38, 0xa0, 0xc0 },           { 0x18, 0x38, 0xd0, 0xf0 }, { 0x48, 0x68, 0x10, 0x30 },
    { 0x48, 0x68, 0x40, 0x60 },           { 0x48, 0x68, 0x70, 0x90 }, { 0x48, 0x68, 0xa0, 0xc0 },
    { TOUCH_RECT_END, 0xff, 0xff, 0xff },
};

static void BattleRecorderPokemonSearch_InitButton(BrPokeSearch *p_wk);
static void BattleRecorderPokemonSearch_ExitButton(BrPokeSearch *p_wk);
static void BattleRecorderPokemonSearch_InitLetterWindow(BrPokeSearch *p_wk);
static void BattleRecorderPokemonSearch_ExitLetterWindow(BrPokeSearch *p_wk);
static void BattleRecorderPokemonSearch_InitList(BrPokeSearch *p_wk);
static void BattleRecorderPokemonSearch_ExitList(BrPokeSearch *p_wk);
static u32 BattleRecorderPokemonSearch_CheckTouch(BrPokeSearch *p_wk);
static BOOL BattleRecorderPokemonSearch_IsLetterSeen(PokeDexSave *pokedex, unsigned int letter, const u16 *table);
static u16 *BattleRecorderPokemonSearch_CreateMonsList(PokeDexSave *pokedex, unsigned int letter, const u16 *table,
                                                       u32 *num, HeapID heapId);
static u16 *BattleRecorderPokemonSearch_LoadMonsTable(HeapID heapId, u32 *num);

BrPokeSearch *BattleRecorderPokemonSearch_Init(PokeDexSave *pokedex, BrRes *res, CellActorUnit *unit, BmpOamSys *bmpoam,
                                               BrFade *fade, BrBallEffect *ballMain, BrBallEffect *ballSub,
                                               HeapID heapId) {
    BrPokeSearch *p_wk;
    int i;

    p_wk = GFL_HeapAllocate(heapId, sizeof(BrPokeSearch), FALSE, "br_pokesearch.c", 298);
    MI_CpuFill8(p_wk, 0, sizeof(BrPokeSearch));

    p_wk->heap_id = heapId;
    p_wk->pokedex = pokedex;
    p_wk->res = res;
    p_wk->fade = fade;
    p_wk->unit = unit;
    p_wk->bmpoam = bmpoam;
    p_wk->que = PrintQueue_CreateDefault(p_wk->heap_id);
    p_wk->monsno_table = BattleRecorderPokemonSearch_LoadMonsTable(HEAPID_TAIL(heapId), &p_wk->monsno_table_number);
    p_wk->ball_main = ballMain;
    p_wk->ball_sub = ballSub;

    for (i = 0; i < BATTLE_RECORDER_POKESEARCH_LETTER_MAX; i++) {
        p_wk->is_letter_seen[i] = BattleRecorderPokemonSearch_IsLetterSeen(p_wk->pokedex, i, p_wk->monsno_table);
    }
    return p_wk;
}

void BattleRecorderPokemonSearch_Exit(BrPokeSearch *p_wk) {
    if (p_wk->p_monsno_buff != NULL) {
        GFL_HeapFree(p_wk->p_monsno_buff);
        p_wk->p_monsno_buff = NULL;
    }
    GFL_HeapFree(p_wk->monsno_table);
    PrintQueue_Free(p_wk->que);
    GFL_HeapFree(p_wk);
}

void BattleRecorderPokemonSearch_Main(BrPokeSearch *p_wk) {
    if (p_wk->is_active) {
        switch (p_wk->seq) {
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_START:
            p_wk->seq++;
            break;
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_WAIT:
            p_wk->seq = BATTLE_RECORDER_POKESEARCH_SEQUENCE_LETTER;
            break;
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_LETTER: {
            u32 x, y;
            BOOL isTouch;

            p_wk->letter = BattleRecorderPokemonSearch_CheckTouch(p_wk);
            isTouch = GFL_HIDGetTouchPressedPoint(&x, &y);
            if (BattleRecorderButton_GetTrg(p_wk->btn, x, y) & isTouch) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(p_wk->ball_sub, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                p_wk->seq = BATTLE_RECORDER_POKESEARCH_SEQUENCE_END_0;
                p_wk->select = BATTLE_RECORDER_POKESEARCH_SELECT_CANCEL;
            } else if (p_wk->letter != BATTLE_RECORDER_POKESEARCH_LETTER_NONE) {
                p_wk->seq = BATTLE_RECORDER_POKESEARCH_SEQUENCE_FADE_OUT_WAIT;
                p_wk->next_sequence = BATTLE_RECORDER_POKESEARCH_SEQUENCE_LIST;
            }
            break;
        }
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_LIST: {
            u32 x, y;
            BOOL isTouch;

            BattleRecorderList_Main(p_wk->p_list);
            p_wk->species = BattleRecorderList_GetSelect(p_wk->p_list);
            isTouch = GFL_HIDGetTouchPressedPoint(&x, &y);
            if (BattleRecorderButton_GetTrg(p_wk->btn, x, y) & isTouch) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(p_wk->ball_sub, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                p_wk->seq = BATTLE_RECORDER_POKESEARCH_SEQUENCE_FADE_OUT_WAIT;
                p_wk->next_sequence = BATTLE_RECORDER_POKESEARCH_SEQUENCE_LETTER;
            } else if (p_wk->species != BATTLE_RECORDER_LIST_SELECT_NONE) {
                p_wk->seq = BATTLE_RECORDER_POKESEARCH_SEQUENCE_END_0;
                p_wk->select = BATTLE_RECORDER_POKESEARCH_SELECT_DECIDE;
            }
            break;
        }
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_FADE_OUT_WAIT:
            if (BattleRecorderBallEffect_IsEnd(p_wk->ball_sub)) {
                BattleRecorderFade_StartFade(p_wk->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                             BATTLE_RECORDER_FADE_DISPLAY_SUB, BATTLE_RECORDER_FADE_DIRECTION_OUT);
                p_wk->seq++;
            }
            break;
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_FADE_OUT:
            if (BattleRecorderFade_IsEnd(p_wk->fade)) {
                p_wk->seq++;
            }
            break;
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_CHANGE:
            if (p_wk->next_sequence == BATTLE_RECORDER_POKESEARCH_SEQUENCE_LIST) {
                BattleRecorderPokemonSearch_ExitLetterWindow(p_wk);
                GFL_ASSERT(p_wk->p_monsno_buff == NULL);
                p_wk->p_monsno_buff = BattleRecorderPokemonSearch_CreateMonsList(
                    p_wk->pokedex, p_wk->letter, p_wk->monsno_table, &p_wk->monsno_number, p_wk->heap_id);
                BattleRecorderPokemonSearch_InitList(p_wk);
            } else {
                BattleRecorderPokemonSearch_ExitList(p_wk);
                if (p_wk->p_monsno_buff != NULL) {
                    GFL_HeapFree(p_wk->p_monsno_buff);
                    p_wk->p_monsno_buff = NULL;
                }
                BattleRecorderPokemonSearch_InitLetterWindow(p_wk);
            }
            BattleRecorderFade_StartFade(p_wk->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_SUB, BATTLE_RECORDER_FADE_DIRECTION_IN);
            p_wk->seq++;
            break;
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_FADE_IN:
            if (BattleRecorderFade_IsEnd(p_wk->fade)) {
                p_wk->seq = p_wk->next_sequence;
            }
            break;
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_END_0:
            p_wk->seq++;
            break;
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_END_1:
            p_wk->seq++;
            break;
        case BATTLE_RECORDER_POKESEARCH_SEQUENCE_END_2:
            p_wk->is_end = TRUE;
            break;
        }
    }
    BattleRecorderPokemonSearch_PrintMain(p_wk);
}

BOOL BattleRecorderPokemonSearch_PrintMain(BrPokeSearch *p_wk) {
    BOOL ret = TRUE;
    int i;

    for (i = 0; i < BATTLE_RECORDER_POKESEARCH_LETTER_MAX; i++) {
        if (p_wk->msgwin[i] != NULL) {
            ret &= BattleRecorderMessageWindow_Main(p_wk->msgwin[i]);
        }
    }
    return ret & PrintQueue_Main(p_wk->que);
}

void BattleRecorderPokemonSearch_StartUp(BrPokeSearch *p_wk) {
    BattleRecorderPokemonSearch_InitButton(p_wk);
    BattleRecorderPokemonSearch_InitLetterWindow(p_wk);
    p_wk->is_active = TRUE;
}

void BattleRecorderPokemonSearch_CleanUp(BrPokeSearch *p_wk) {
    p_wk->is_active = FALSE;
    if (p_wk->mode == BATTLE_RECORDER_POKESEARCH_MODE_LIST) {
        BattleRecorderPokemonSearch_ExitList(p_wk);
    } else {
        BattleRecorderPokemonSearch_ExitLetterWindow(p_wk);
    }
    BattleRecorderPokemonSearch_ExitButton(p_wk);
}

u32 BattleRecorderPokemonSearch_GetSelect(const BrPokeSearch *cp_work, u16 *species) {
    if (cp_work->is_end) {
        if (cp_work->select == BATTLE_RECORDER_POKESEARCH_SELECT_DECIDE) {
            *species = cp_work->species;
        }
        return cp_work->select;
    }
    return BATTLE_RECORDER_POKESEARCH_SELECT_NONE;
}

static void BattleRecorderPokemonSearch_InitButton(BrPokeSearch *p_wk) {
    Font *font = BattleRecorderResource_GetFont(p_wk->res);
    MsgData *msg = BattleRecorderResource_GetMessageData(p_wk->res);
    ClActorSetup setup;
    BattleRecorderResourceObjData obj;
    BOOL ret;

    MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
    setup.x = 80;
    setup.y = 168;
    setup.sequence = 0;
    setup.priority = 1;

    // The back button
    ret = BattleRecorderResource_GetObjData(p_wk->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
    GFL_ASSERT(ret);
    p_wk->btn = BattleRecorderButton_InitEx(&setup, 4, 96, 1, p_wk->unit, p_wk->bmpoam, font, msg, &obj, p_wk->heap_id);
}

static void BattleRecorderPokemonSearch_ExitButton(BrPokeSearch *p_wk) {
    BattleRecorderButton_Exit(p_wk->btn);
}

static void BattleRecorderPokemonSearch_InitLetterWindow(BrPokeSearch *p_wk) {
    Font *font;
    MsgData *msg;
    int i;

    p_wk->mode = BATTLE_RECORDER_POKESEARCH_MODE_LETTER;
    BattleRecorderResource_LoadBG(p_wk->res, BATTLE_RECORDER_POKESEARCH_BG_LETTER, p_wk->heap_id);
    font = BattleRecorderResource_GetFont(p_wk->res);
    msg = BattleRecorderResource_GetMessageData(p_wk->res);

    for (i = 0; i < BATTLE_RECORDER_POKESEARCH_LETTER_MAX; i++) {
        u8 x = 2 + (i % 5) * 6;
        u8 y = 4 + (i >= 5 ? 6 : 0);
        u16 color;

        p_wk->msgwin[i] = BattleRecorderMessageWindow_Init(4, x, y, 4, 2, 14, p_wk->que, p_wk->heap_id);
        color = p_wk->is_letter_seen[i] ? 0x3da0 : 0x2da0;
        BattleRecorderMessageWindow_SetPosition(p_wk->msgwin[i], 0, 0, BATTLE_RECORDER_MSGWIN_POSITION_WH_CENTER);
        BattleRecorderMessageWindow_Print(p_wk->msgwin[i], msg, 0x3a + i, font, color);
    }
}

static void BattleRecorderPokemonSearch_ExitLetterWindow(BrPokeSearch *p_wk) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_POKESEARCH_LETTER_MAX; i++) {
        BattleRecorderMessageWindow_Exit(p_wk->msgwin[i]);
        p_wk->msgwin[i] = NULL;
    }
    GFL_BGSysLoadScr(4);
    BattleRecorderResource_UnloadBG(p_wk->res, BATTLE_RECORDER_POKESEARCH_BG_LETTER);
}

static void BattleRecorderPokemonSearch_InitList(BrPokeSearch *p_wk) {
    BattleRecorderListParam param;
    StrBuf *buf;
    u32 i;

    p_wk->mode = BATTLE_RECORDER_POKESEARCH_MODE_LIST;
    BattleRecorderResource_LoadBG(p_wk->res, BATTLE_RECORDER_POKESEARCH_BG_LIST, p_wk->heap_id);
    GFL_ASSERT(p_wk->p_list_data == NULL);
    GFL_ASSERT(p_wk->p_list == NULL);

    p_wk->p_list_data = ListMenuCore_CreateOptionList(p_wk->monsno_number, p_wk->heap_id);
    buf = GFL_StrBufCreate(11, p_wk->heap_id);
    for (i = 0; i < p_wk->monsno_number; i++) {
        GFL_MsgDataLoadStrbuf(g_PMLSpeciesNamesResident, p_wk->p_monsno_buff[i], buf);
        ListMenuCore_AppendStrBufOption(&p_wk->p_list_data[i], buf, p_wk->p_monsno_buff[i], p_wk->heap_id);
    }
    GFL_StrBufFree(buf);

    param = sc_pokesearch_list_param;
    param.cp_list = (const BattleRecorderListItem *)p_wk->p_list_data;
    param.list_max = p_wk->monsno_number;
    param.res = p_wk->res;
    param.unit = p_wk->unit;
    param.ballCursor = p_wk->ball_main;
    param.ballDecide = p_wk->ball_sub;
    p_wk->p_list = BattleRecorderList_Init(&param, p_wk->heap_id);
}

static void BattleRecorderPokemonSearch_ExitList(BrPokeSearch *p_wk) {
    BattleRecorderList_Exit(p_wk->p_list);
    p_wk->p_list = NULL;
    ListMenuCore_FreeOptionList(p_wk->p_list_data);
    p_wk->p_list_data = NULL;
    BattleRecorderResource_UnloadBG(p_wk->res, BATTLE_RECORDER_POKESEARCH_BG_LIST);
}

static u32 BattleRecorderPokemonSearch_CheckTouch(BrPokeSearch *p_wk) {
    s32 letter = GFL_HIDGetTouchPressedRect(sc_pokesearch_touch_rects);

    if (letter != TOUCH_RECT_NONE) {
        if (p_wk->is_letter_seen[letter]) {
            u32 x, y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_wk->ball_sub, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
            GFL_SndSEPlay(0x703);
            return letter;
        }
        GFL_SndSEPlay(0x704);
    }
    return BATTLE_RECORDER_POKESEARCH_LETTER_NONE;
}

static BOOL BattleRecorderPokemonSearch_IsLetterSeen(PokeDexSave *pokedex, unsigned int letter, const u16 *table) {
    u32 i;
    u32 end = sc_pokesearch_letter_index[letter + 1];
    BOOL ret = FALSE;

    for (i = sc_pokesearch_letter_index[letter]; i < end; i++) {
        if (PokeDex_IsSeen(pokedex, table[i])) {
            ret = TRUE;
        }
    }
    return ret;
}

static u16 *BattleRecorderPokemonSearch_CreateMonsList(PokeDexSave *pokedex, unsigned int letter, const u16 *table,
                                                       u32 *num, HeapID heapId) {
    u16 *buff;
    u32 i;
    u32 end = sc_pokesearch_letter_index[letter + 1];
    u32 count = 0;
    u32 start = sc_pokesearch_letter_index[letter];

    for (i = start; i < end; i++) {
        if (PokeDex_IsSeen(pokedex, table[i])) {
            count++;
        }
    }

    buff = GFL_HeapAllocate(heapId, count * sizeof(u16), FALSE, "br_pokesearch.c", 984);
    MI_CpuFill8(buff, 0, count * sizeof(u16));

    {
        u32 n = 0;
        for (i = start; i < end; i++) {
            if (PokeDex_IsSeen(pokedex, table[i])) {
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
    u16 *table =
        GFL_ArcSysReadHeapNewLZGetLen(ARCID_POKEDEX_DATA, BATTLE_RECORDER_POKESEARCH_ARC_FILE, FALSE, heapId, &size);

    *num = size / sizeof(u16);
    return table;
}
