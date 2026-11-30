// The ROM names this file b_plist_anm.c.
#include "battle/select/select_party_list_anim.h"
#include "battle/select/select_party_list_main.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_party.h"
#include "system/ui/ui_palette_anim.h"

// The battle party list's buttons (b_plist_anm.c, named by the ROM's embedded string): the pieces of each button in
// each of its states, cut from the list's tilemaps, drawn onto the sub screen's BG 2, and the press animation that
// draws a button pressed and then released

// Where a button is on the screen and its size, in tiles
typedef struct {
    u8 x;
    u8 y;
    u8 width;
    u8 height;
} BattlePartyListButtonRect;

static void BattlePartyListAnim_CopyScrnRect(u16 *dst, const u16 *src, u8 x, u8 y, u8 width, u8 height);
static u16 *BattlePartyListAnim_GetButtonScrn(BattlePartyListWork *work, u8 button, u8 state, u8 mode);
static void BattlePartyListAnim_MakeButtonScrn(BattlePartyListWork *work, u16 *buf, u8 button, u8 state, u8 mode);
static void BattlePartyListAnim_PutButton(BattlePartyListWork *work, u8 button, u8 state, u8 mode);
static u8 BattlePartyListAnim_CanSwitch(BattlePartyListWork *work);

static const BattlePartyListButtonRect sBattlePartyListButtonRects[32] = {
    { 0x00, 0x00, 0x10, 0x06 }, { 0x10, 0x01, 0x10, 0x06 }, { 0x00, 0x06, 0x10, 0x06 }, { 0x10, 0x07, 0x10, 0x06 },
    { 0x00, 0x0c, 0x10, 0x06 }, { 0x10, 0x0d, 0x10, 0x06 }, { 0x1b, 0x13, 0x05, 0x05 }, { 0x00, 0x01, 0x1e, 0x11 },
    { 0x00, 0x13, 0x0d, 0x05 }, { 0x0c, 0x13, 0x0d, 0x05 }, { 0x0d, 0x13, 0x0d, 0x05 }, { 0x0c, 0x13, 0x0d, 0x05 },
    { 0x00, 0x13, 0x05, 0x05 }, { 0x05, 0x13, 0x05, 0x05 }, { 0x00, 0x06, 0x10, 0x06 }, { 0x10, 0x06, 0x10, 0x06 },
    { 0x00, 0x0c, 0x10, 0x06 }, { 0x10, 0x0c, 0x10, 0x06 }, { 0x00, 0x06, 0x10, 0x06 }, { 0x10, 0x06, 0x10, 0x06 },
    { 0x00, 0x0c, 0x10, 0x06 }, { 0x10, 0x0c, 0x10, 0x06 }, { 0x00, 0x06, 0x10, 0x06 }, { 0x10, 0x06, 0x10, 0x06 },
    { 0x00, 0x0c, 0x10, 0x06 }, { 0x10, 0x0c, 0x10, 0x06 }, { 0x08, 0x12, 0x10, 0x06 }, { 0x00, 0x13, 0x1a, 0x05 },
    { 0x0b, 0x13, 0x05, 0x02 }, { 0x10, 0x13, 0x05, 0x02 }, { 0x0b, 0x15, 0x05, 0x02 }, { 0x10, 0x15, 0x05, 0x02 },
};

void BattlePartyListAnim_CutButtonScrn(BattlePartyListWork *work, const void *scrn) {
    BattlePartyListAnim_CopyScrnRect(
        work->plateScrn[BATTLE_PARTY_LIST_PLATE_IN_BATTLE][BATTLE_PARTY_LIST_BUTTON_NORMAL], scrn, 0, 0, 16, 6);
    BattlePartyListAnim_CopyScrnRect(
        work->plateScrn[BATTLE_PARTY_LIST_PLATE_IN_BATTLE][BATTLE_PARTY_LIST_BUTTON_PRESSED], scrn, 0, 6, 16, 6);
    BattlePartyListAnim_CopyScrnRect(
        work->plateScrn[BATTLE_PARTY_LIST_PLATE_IN_BATTLE][BATTLE_PARTY_LIST_BUTTON_SELECTED], scrn, 0, 12, 16, 6);
    BattlePartyListAnim_CopyScrnRect(
        work->plateScrn[BATTLE_PARTY_LIST_PLATE_IN_BATTLE][BATTLE_PARTY_LIST_BUTTON_DISABLED], scrn, 0, 18, 16, 6);
    BattlePartyListAnim_CopyScrnRect(work->plateScrn[BATTLE_PARTY_LIST_PLATE_RESERVE][BATTLE_PARTY_LIST_BUTTON_NORMAL],
                                     scrn, 16, 0, 16, 6);
    BattlePartyListAnim_CopyScrnRect(work->plateScrn[BATTLE_PARTY_LIST_PLATE_RESERVE][BATTLE_PARTY_LIST_BUTTON_PRESSED],
                                     scrn, 16, 6, 16, 6);
    BattlePartyListAnim_CopyScrnRect(
        work->plateScrn[BATTLE_PARTY_LIST_PLATE_RESERVE][BATTLE_PARTY_LIST_BUTTON_SELECTED], scrn, 16, 12, 16, 6);
    BattlePartyListAnim_CopyScrnRect(
        work->plateScrn[BATTLE_PARTY_LIST_PLATE_RESERVE][BATTLE_PARTY_LIST_BUTTON_DISABLED], scrn, 16, 18, 16, 6);
    BattlePartyListAnim_CopyScrnRect(work->moveButtonScrn[BATTLE_PARTY_LIST_BUTTON_NORMAL], scrn, 0, 39, 13, 5);
    BattlePartyListAnim_CopyScrnRect(work->moveButtonScrn[BATTLE_PARTY_LIST_BUTTON_PRESSED], scrn, 0, 44, 13, 5);
    BattlePartyListAnim_CopyScrnRect(work->moveButtonScrn[BATTLE_PARTY_LIST_BUTTON_SELECTED], scrn, 13, 39, 13, 5);
    BattlePartyListAnim_CopyScrnRect(work->moveButtonScrn[BATTLE_PARTY_LIST_BUTTON_DISABLED], scrn, 13, 44, 13, 5);
    BattlePartyListAnim_CopyScrnRect(work->button12Scrn[BATTLE_PARTY_LIST_BUTTON_NORMAL], scrn, 0, 49, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button12Scrn[BATTLE_PARTY_LIST_BUTTON_PRESSED], scrn, 5, 49, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button12Scrn[BATTLE_PARTY_LIST_BUTTON_SELECTED], scrn, 10, 49, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button12Scrn[BATTLE_PARTY_LIST_BUTTON_DISABLED], scrn, 15, 49, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button13Scrn[BATTLE_PARTY_LIST_BUTTON_NORMAL], scrn, 0, 54, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button13Scrn[BATTLE_PARTY_LIST_BUTTON_PRESSED], scrn, 5, 54, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button13Scrn[BATTLE_PARTY_LIST_BUTTON_SELECTED], scrn, 10, 54, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button13Scrn[BATTLE_PARTY_LIST_BUTTON_DISABLED], scrn, 15, 54, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button6Scrn[BATTLE_PARTY_LIST_BUTTON_NORMAL], scrn, 26, 24, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button6Scrn[BATTLE_PARTY_LIST_BUTTON_PRESSED], scrn, 26, 29, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button6Scrn[BATTLE_PARTY_LIST_BUTTON_SELECTED], scrn, 26, 34, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button6Scrn[BATTLE_PARTY_LIST_BUTTON_DISABLED], scrn, 26, 39, 5, 5);
    BattlePartyListAnim_CopyScrnRect(work->button27Scrn[BATTLE_PARTY_LIST_BUTTON_NORMAL], scrn, 0, 24, 26, 5);
    BattlePartyListAnim_CopyScrnRect(work->button27Scrn[BATTLE_PARTY_LIST_BUTTON_PRESSED], scrn, 0, 29, 26, 5);
    BattlePartyListAnim_CopyScrnRect(work->button27Scrn[BATTLE_PARTY_LIST_BUTTON_SELECTED], scrn, 0, 34, 26, 5);
    BattlePartyListAnim_CopyScrnRect(work->button28Scrn[BATTLE_PARTY_LIST_BUTTON_NORMAL], scrn, 0, 59, 5, 2);
    BattlePartyListAnim_CopyScrnRect(work->button28Scrn[BATTLE_PARTY_LIST_BUTTON_PRESSED], scrn, 5, 59, 5, 2);
    BattlePartyListAnim_CopyScrnRect(work->button28Scrn[BATTLE_PARTY_LIST_BUTTON_SELECTED], scrn, 10, 59, 5, 2);
}

void BattlePartyListAnim_CutPageScrn(BattlePartyListWork *work, const void *scrn) {
    BattlePartyListAnim_CopyScrnRect(work->button7Scrn[BATTLE_PARTY_LIST_BUTTON_NORMAL], scrn, 0, 0, 30, 17);
    BattlePartyListAnim_CopyScrnRect(work->button7Scrn[BATTLE_PARTY_LIST_BUTTON_PRESSED], scrn, 0, 17, 30, 17);
    BattlePartyListAnim_CopyScrnRect(work->button7Scrn[BATTLE_PARTY_LIST_BUTTON_SELECTED], scrn, 0, 34, 30, 17);
    BattlePartyListAnim_CopyScrnRect(work->button14Scrn[BATTLE_PARTY_LIST_BUTTON_NORMAL], scrn, 0, 51, 16, 6);
    BattlePartyListAnim_CopyScrnRect(work->button14Scrn[BATTLE_PARTY_LIST_BUTTON_PRESSED], scrn, 16, 51, 16, 6);
    BattlePartyListAnim_CopyScrnRect(work->button14Scrn[BATTLE_PARTY_LIST_BUTTON_SELECTED], scrn, 0, 57, 16, 6);
    BattlePartyListAnim_CopyScrnRect(work->button14Scrn[BATTLE_PARTY_LIST_BUTTON_DISABLED], scrn, 16, 57, 16, 6);
}

// Copies a width by height piece of a 32-tile-wide tilemap
static void BattlePartyListAnim_CopyScrnRect(u16 *dst, const u16 *src, u8 x, u8 y, u8 width, u8 height) {
    u16 i, j;

    for (i = 0; i < height; i++) {
        for (j = 0; j < width; j++) {
            dst[i * width + j] = src[(y + i) * 32 + x + j];
        }
    }
}

static u16 *BattlePartyListAnim_GetButtonScrn(BattlePartyListWork *work, u8 button, u8 state, u8 mode) {
    switch (button) {
    case BATTLE_PARTY_LIST_BUTTON_PARTY_0:
    case BATTLE_PARTY_LIST_BUTTON_PARTY_1:
    case BATTLE_PARTY_LIST_BUTTON_PARTY_2:
    case BATTLE_PARTY_LIST_BUTTON_PARTY_3:
    case BATTLE_PARTY_LIST_BUTTON_PARTY_4:
    case BATTLE_PARTY_LIST_BUTTON_PARTY_5:
        if (mode == BATTLE_PARTY_LIST_PLATE_IN_BATTLE) {
            return work->plateScrn[BATTLE_PARTY_LIST_PLATE_IN_BATTLE][state];
        }
        return work->plateScrn[BATTLE_PARTY_LIST_PLATE_RESERVE][state];
    case BATTLE_PARTY_LIST_BUTTON_BACK:
        return work->button6Scrn[state];
    case BATTLE_PARTY_LIST_BUTTON_SWITCH:
        return work->button7Scrn[state];
    case BATTLE_PARTY_LIST_BUTTON_SELECTED_SUMMARY:
    case BATTLE_PARTY_LIST_BUTTON_MOVES_SUMMARY:
    case BATTLE_PARTY_LIST_BUTTON_SELECTED_MOVES:
    case BATTLE_PARTY_LIST_BUTTON_SUMMARY_MOVES:
        return work->moveButtonScrn[state];
    case BATTLE_PARTY_LIST_BUTTON_PREVIOUS_POKEMON:
        return work->button12Scrn[state];
    case BATTLE_PARTY_LIST_BUTTON_NEXT_POKEMON:
        return work->button13Scrn[state];
    case BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_0:
    case BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_1:
    case BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_2:
    case BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_3:
    case BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_0:
    case BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_1:
    case BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_2:
    case BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_3:
    case BATTLE_PARTY_LIST_BUTTON_FORGET_0:
    case BATTLE_PARTY_LIST_BUTTON_FORGET_1:
    case BATTLE_PARTY_LIST_BUTTON_FORGET_2:
    case BATTLE_PARTY_LIST_BUTTON_FORGET_3:
    case BATTLE_PARTY_LIST_BUTTON_FORGET_NEW_MOVE:
        return work->button14Scrn[state];
    case BATTLE_PARTY_LIST_BUTTON_CONFIRM_FORGET:
        return work->button27Scrn[state];
    case BATTLE_PARTY_LIST_BUTTON_MOVE_TAB_0:
    case BATTLE_PARTY_LIST_BUTTON_MOVE_TAB_1:
    case BATTLE_PARTY_LIST_BUTTON_MOVE_TAB_2:
    case BATTLE_PARTY_LIST_BUTTON_MOVE_TAB_3:
        return work->button28Scrn[state];
    }
    return NULL;
}

static void BattlePartyListAnim_MakeButtonScrn(BattlePartyListWork *work, u16 *buf, u8 button, u8 state, u8 mode) {
    u16 *src;
    u8 width;
    int size;
    u8 idx;
    u16 tiles[2];
    u8 i, j;

    src = BattlePartyListAnim_GetButtonScrn(work, button, state, mode);
    width = sBattlePartyListButtonRects[button].width;
    size = width * sBattlePartyListButtonRects[button].height;
    MI_CpuCopy8(src, buf, size * 2);

    switch (button) {
    case BATTLE_PARTY_LIST_BUTTON_PARTY_0:
    case BATTLE_PARTY_LIST_BUTTON_PARTY_1:
    case BATTLE_PARTY_LIST_BUTTON_PARTY_2:
    case BATTLE_PARTY_LIST_BUTTON_PARTY_3:
    case BATTLE_PARTY_LIST_BUTTON_PARTY_4:
    case BATTLE_PARTY_LIST_BUTTON_PARTY_5:
        idx = BattlePartyListMain_GetPartySlot(work, button);
        if (work->pokemon[idx].species == 0) {
            break;
        }
        if (work->pokemon[idx].isEgg) {
            tiles[0] = buf[width * 2 + 5];
            tiles[1] = buf[width * 3 + 5];
            for (i = 0; i < 2; i++) {
                for (j = 0; j < 9; j++) {
                    buf[(i + 2) * width + j + 6] = tiles[i];
                }
            }
        } else if (work->pokemon[idx].hp == 0) {
            for (i = 0; i < size; i++) {
                buf[i] = (buf[i] & 0xfff) | (((state & 1) + 7) << 12);
            }
        } else if (BattlePartyListMain_IsPartnerSlot(work, idx) == TRUE) {
            for (i = 0; i < size; i++) {
                buf[i] = (buf[i] & 0xfff) | (((state & 1) + 5) << 12);
            }
        }
        break;
    }
}

static void BattlePartyListAnim_PutButton(BattlePartyListWork *work, u8 button, u8 state, u8 mode) {
    u16 *buf =
        GFL_HeapAllocate(HEAPID_TAIL(work->param->heapId),
                         sBattlePartyListButtonRects[button].width * sBattlePartyListButtonRects[button].height * 2,
                         FALSE, "b_plist_anm.c", 517);

    BattlePartyListAnim_MakeButtonScrn(work, buf, button, state, mode);
    GFL_BGSystemLoadScriptAreaAll(6, buf, sBattlePartyListButtonRects[button].x, sBattlePartyListButtonRects[button].y,
                                  sBattlePartyListButtonRects[button].width,
                                  sBattlePartyListButtonRects[button].height);
    GFL_BGSystemQueueScriptLoad(6);
    GFL_HeapFree(buf);
}

void BattlePartyListAnim_StartButtonAnim(BattlePartyListWork *work, u8 button) {
    work->animMode = BATTLE_PARTY_LIST_PLATE_IN_BATTLE;
    if (button <= BATTLE_PARTY_LIST_BUTTON_PARTY_5 &&
        BattlePartyListMain_CheckPosition(work, button) == BATTLE_PARTY_LIST_POSITION_RESERVE) {
        work->animMode = BATTLE_PARTY_LIST_PLATE_RESERVE;
    }
    work->animSequence = 0;
    work->animCount = 0;
    work->animButton = button;
    work->animActive = TRUE;
}

enum {
    STEP_BUTTON_LIGHT,
    STEP_BUTTON_UNLIGHT,
    STEP_BUTTON_END,
};

void BattlePartyListAnim_MainButtonAnim(BattlePartyListWork *work) {
    if (!work->animActive) {
        return;
    }

    switch (work->animSequence) {
    case STEP_BUTTON_LIGHT:
        BattlePartyListAnim_PutButton(work, work->animButton, BATTLE_PARTY_LIST_BUTTON_PRESSED, work->animMode);
        work->animSequence++;
        break;
    case STEP_BUTTON_UNLIGHT:
        if (work->animCount == 4) {
            BattlePartyListAnim_PutButton(work, work->animButton, BATTLE_PARTY_LIST_BUTTON_NORMAL, work->animMode);
            work->animCount = 0;
            work->animSequence++;
        } else {
            work->animCount++;
        }
        break;
    case STEP_BUTTON_END:
        if (work->animCount == 1) {
            work->animCount = 0;
            work->animSequence = STEP_BUTTON_LIGHT;
            work->animActive = FALSE;
        } else {
            work->animCount++;
        }
        break;
    }
}

void BattlePartyListAnim_PutPageButtons(BattlePartyListWork *work, u8 page) {
    u16 i;
    int state;

    switch (page) {
    case BATTLE_PARTY_LIST_PAGE_PARTY:
        for (i = 0; i < PARTY_SIZE; i++) {
            state = BattlePartyListMain_CheckPosition(work, i);
            if (state == BATTLE_PARTY_LIST_POSITION_EMPTY) {
                BattlePartyListAnim_PutButton(work, i, BATTLE_PARTY_LIST_BUTTON_DISABLED,
                                              BATTLE_PARTY_LIST_PLATE_RESERVE);
            } else if (state == BATTLE_PARTY_LIST_POSITION_IN_BATTLE) {
                BattlePartyListAnim_PutButton(work, i, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                              BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            } else if (state == BATTLE_PARTY_LIST_POSITION_RESERVE) {
                BattlePartyListAnim_PutButton(work, i, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                              BATTLE_PARTY_LIST_PLATE_RESERVE);
            }
        }
        if (work->param->mode == BATTLE_PARTY_LIST_MODE_MID_TURN ||
            work->param->mode == BATTLE_PARTY_LIST_MODE_FAINTED) {
            BattlePartyListAnim_PutReturnButton(work);
        } else {
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                          BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        }
        break;
    case BATTLE_PARTY_LIST_PAGE_SWITCH_POSITION:
        for (i = 0; i < PARTY_SIZE; i++) {
            state = BattlePartyListMain_CheckPosition(work, i);
            if (state == BATTLE_PARTY_LIST_POSITION_EMPTY) {
                BattlePartyListAnim_PutButton(work, i, BATTLE_PARTY_LIST_BUTTON_DISABLED,
                                              BATTLE_PARTY_LIST_PLATE_RESERVE);
            } else if (state == BATTLE_PARTY_LIST_POSITION_IN_BATTLE) {
                BattlePartyListAnim_PutButton(work, i, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                              BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            } else if (state == BATTLE_PARTY_LIST_POSITION_RESERVE) {
                BattlePartyListAnim_PutButton(work, i, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                              BATTLE_PARTY_LIST_PLATE_RESERVE);
            }
        }
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        break;
    case BATTLE_PARTY_LIST_PAGE_SELECTED:
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_SWITCH, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        if (work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].isEgg) {
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_SELECTED_SUMMARY,
                                          BATTLE_PARTY_LIST_BUTTON_DISABLED, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_SELECTED_MOVES,
                                          BATTLE_PARTY_LIST_BUTTON_DISABLED, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        } else {
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_SELECTED_SUMMARY,
                                          BATTLE_PARTY_LIST_BUTTON_NORMAL, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_SELECTED_MOVES,
                                          BATTLE_PARTY_LIST_BUTTON_NORMAL, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        }
        break;
    case BATTLE_PARTY_LIST_PAGE_SUMMARY:
        if (BattlePartyListAnim_CanSwitch(work) == TRUE) {
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_PREVIOUS_POKEMON,
                                          BATTLE_PARTY_LIST_BUTTON_NORMAL, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_NEXT_POKEMON, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                          BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        } else {
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_PREVIOUS_POKEMON,
                                          BATTLE_PARTY_LIST_BUTTON_DISABLED, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_NEXT_POKEMON,
                                          BATTLE_PARTY_LIST_BUTTON_DISABLED, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        }
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_SUMMARY_MOVES, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVES:
        if (BattlePartyListAnim_CanSwitch(work) == TRUE) {
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_PREVIOUS_POKEMON,
                                          BATTLE_PARTY_LIST_BUTTON_NORMAL, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_NEXT_POKEMON, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                          BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        } else {
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_PREVIOUS_POKEMON,
                                          BATTLE_PARTY_LIST_BUTTON_DISABLED, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_NEXT_POKEMON,
                                          BATTLE_PARTY_LIST_BUTTON_DISABLED, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        }
        for (i = 0; i < 4; i++) {
            if (work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].moves[i].move != 0) {
                BattlePartyListAnim_PutButton(work, i + BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_0,
                                              BATTLE_PARTY_LIST_BUTTON_NORMAL, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            } else {
                BattlePartyListAnim_PutButton(work, i + BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_0,
                                              BATTLE_PARTY_LIST_BUTTON_DISABLED, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            }
        }
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_MOVES_SUMMARY, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVE_INFO:
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        for (i = 0; i < 4; i++) {
            if (work->param->slot == i) {
                BattlePartyListAnim_PutButton(work, i + BATTLE_PARTY_LIST_BUTTON_MOVE_TAB_0,
                                              BATTLE_PARTY_LIST_BUTTON_SELECTED, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            } else {
                BattlePartyListAnim_PutButton(work, i + BATTLE_PARTY_LIST_BUTTON_MOVE_TAB_0,
                                              BATTLE_PARTY_LIST_BUTTON_NORMAL, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            }
        }
        break;
    case BATTLE_PARTY_LIST_PAGE_PP_RESTORE:
        for (i = 0; i < 4; i++) {
            if (work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].moves[i].move != 0) {
                BattlePartyListAnim_PutButton(work, i + BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_0,
                                              BATTLE_PARTY_LIST_BUTTON_NORMAL, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            } else {
                BattlePartyListAnim_PutButton(work, i + BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_0,
                                              BATTLE_PARTY_LIST_BUTTON_DISABLED, BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
            }
        }
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        break;
    case BATTLE_PARTY_LIST_PAGE_FORGET_MOVE:
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_FORGET_0, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_FORGET_1, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_FORGET_2, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_FORGET_3, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_FORGET_NEW_MOVE, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        break;
    case BATTLE_PARTY_LIST_PAGE_CONFIRM_FORGET:
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_CONFIRM_FORGET, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
        break;
    }
}

// The caller passes the page, which this does not use
void BattlePartyListAnim_RestorePalette(BattlePartyListWork *work, u8 page) {
    PaletteFade_LoadData(work->paletteFade, work->savedPalette, PALFADE_BUFFER_SUB_BG, 0xc0,
                         sizeof(work->savedPalette));
}

// Whether at least two of the party can fight
static u8 BattlePartyListAnim_CanSwitch(BattlePartyListWork *work) {
    u16 i;
    u16 count = 0;

    for (i = 0; i < 6; i++) {
        if (work->pokemon[i].species != 0 && !work->pokemon[i].isEgg) {
            count++;
        }
    }
    return count >= 2;
}

void BattlePartyListAnim_PutReturnButton(BattlePartyListWork *work) {
    u8 position1, pos2;

    if (BattlePartyListMain_PopSwap(work, &position1, &pos2, FALSE) == TRUE) {
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_NORMAL,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
    } else {
        BattlePartyListAnim_PutButton(work, BATTLE_PARTY_LIST_BUTTON_BACK, BATTLE_PARTY_LIST_BUTTON_DISABLED,
                                      BATTLE_PARTY_LIST_PLATE_IN_BATTLE);
    }
}
