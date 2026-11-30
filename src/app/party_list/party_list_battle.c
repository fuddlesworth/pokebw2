// The ROM names this file plist_battle.c.
#include "app/party_list/party_list.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/party_list.h"

// The party list in a battle's team selection: the partners' teams of a multi battle shown beside the player's, the
// battle's messages, and the time left to pick

// A Pokémon of a partner's team: its icon, item, sex and level
typedef struct {
    BOOL dirty;
    BmpWindow *sexWindow;
    BmpWindow *levelWindow;
    u32 iconChars;
    CellActor *icon;
    CellActor *itemIcon;
} PokemonListPartnerPkm;

struct PokemonListPartner {
    BOOL dirty;
    BmpWindow *window;
    PokemonListPartnerPkm *pkms[6];
};

static void PokemonListBattle_CreateUnit(PokemonListWork *work);
static void PokemonListBattle_FreeUnit(PokemonListWork *work);
static void PokemonListBattle_LoadResources(PokemonListWork *work);
static void PokemonListBattle_FreeResources(PokemonListWork *work);
static PokemonListPartner *PokemonListBattle_CreatePartner(PokemonListWork *work, PokemonListPartnerParam *partnerParam,
                                                           u8 x, u8 y, u8 spacing);
static void PokemonListBattle_FreePartner(PokemonListWork *work, PokemonListPartner *partner);
static void PokemonListBattle_UpdatePartner(PokemonListWork *work, PokemonListPartner *partner);
static PokemonListPartnerPkm *PokemonListBattle_CreatePartnerPkm(PokemonListWork *work, PartyPkm *pkm, u8 x, u8 y);
static void PokemonListBattle_FreePartnerPkm(PokemonListWork *work, PokemonListPartnerPkm *partnerPkm);
static void PokemonListBattle_UpdatePartnerPkm(PokemonListWork *work, PokemonListPartnerPkm *partnerPkm);
static void PokemonListBattle_PrintMessage(PokemonListWork *work);
static void PokemonListBattle_CreateTimer(PokemonListWork *work);
static void PokemonListBattle_FreeTimer(PokemonListWork *work);
static void PokemonListBattle_UpdateTimer(PokemonListWork *work);

void PokemonListBattle_Init(PokemonListWork *work) {
    PokemonListBattle_CreateUnit(work);
    PokemonListBattle_LoadResources(work);
    if (work->param->showPartners == TRUE) {
        switch (work->param->partnerLayout) {
        case PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM:
            work->partners[1] = PokemonListBattle_CreatePartner(work, &work->param->partners[1], 10, 0, 2);
            break;
        case PARTY_LIST_PARTNER_LAYOUT_THREE_TEAMS:
            work->partners[0] = PokemonListBattle_CreatePartner(work, &work->param->partners[0], 0, 0, 0);
            work->partners[1] = PokemonListBattle_CreatePartner(work, &work->param->partners[1], 11, 0, 0);
            work->partners[2] = PokemonListBattle_CreatePartner(work, &work->param->partners[2], 22, 0, 0);
            break;
        }
    }
    work->shownBattleMessage = work->param->battleMessage;
    work->shownTime = 0;
    if (work->param->timerEnabled == TRUE) {
        PokemonListBattle_CreateTimer(work);
    }
    work->timerBlink = 0;
}

void PokemonListBattle_Exit(PokemonListWork *work) {
    if (work->param->timerEnabled == TRUE) {
        PokemonListBattle_FreeTimer(work);
    }
    if (work->param->showPartners == TRUE) {
        switch (work->param->partnerLayout) {
        case PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM:
            PokemonListBattle_FreePartner(work, work->partners[1]);
            break;
        case PARTY_LIST_PARTNER_LAYOUT_THREE_TEAMS:
            PokemonListBattle_FreePartner(work, work->partners[0]);
            PokemonListBattle_FreePartner(work, work->partners[1]);
            PokemonListBattle_FreePartner(work, work->partners[2]);
            break;
        }
    }
    PokemonListBattle_FreeResources(work);
    PokemonListBattle_FreeUnit(work);
}

void PokemonListBattle_Update(PokemonListWork *work) {
    if (work->param->showPartners == TRUE) {
        switch (work->param->partnerLayout) {
        case PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM:
            PokemonListBattle_UpdatePartner(work, work->partners[1]);
            break;
        case PARTY_LIST_PARTNER_LAYOUT_THREE_TEAMS:
            PokemonListBattle_UpdatePartner(work, work->partners[0]);
            PokemonListBattle_UpdatePartner(work, work->partners[1]);
            PokemonListBattle_UpdatePartner(work, work->partners[2]);
            break;
        }
    }
    if (work->shownBattleMessage != work->param->battleMessage && work->state == PARTY_LIST_STATE_SELECT) {
        PokemonListBattle_PrintMessage(work);
        work->shownBattleMessage = work->param->battleMessage;
    }
    if (work->param->timerEnabled == TRUE) {
        PokemonListBattle_UpdateTimer(work);
    }
    if (work->param->forceExit == TRUE) {
        PokemonList_TimeUp(work);
    }
}

static void PokemonListBattle_CreateUnit(PokemonListWork *work) {
    work->partnerUnit = CellActorUnit_Create(36, 8, work->heapId);
}

static void PokemonListBattle_FreeUnit(PokemonListWork *work) {
    CellActorUnit_Delete(work->partnerUnit);
}

static void PokemonListBattle_LoadResources(PokemonListWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PLIST, work->heapId);
    ArcTool *iconArc;
    ArcTool *commonArc;

    GFL_G2DIOLoadArcNCLR(arc, 1, 4, 0x20, 0x20, 0x20, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 4, 0x1a0, 0x20, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 9, 6, 0, 0, FALSE, work->heapId);
    if (work->param->showPartners == TRUE) {
        switch (work->param->partnerLayout) {
        case PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM:
            loadBGScreenToVramByFileNoReserveNegAlign(arc, 0x11, 6, 0, 0, FALSE, work->heapId);
            break;
        case PARTY_LIST_PARTNER_LAYOUT_THREE_TEAMS:
            loadBGScreenToVramByFileNoReserveNegAlign(arc, 0x10, 6, 0, 0, FALSE, work->heapId);
            break;
        }
    }
    GFL_ArcToolFree(arc);

    commonArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    // BUG: The common archive's graphics are loaded from the closed handle of the first archive, as in
    // PokemonList_LoadResources
#ifdef BUGFIX
    work->clResources[CELL_RESOURCE_PLTT(3)] =
        CellActorSystem_LoadPltt(commonArc, AppMenuCommon_GetItemIconPaletteFile(), 1, 0x60, work->heapId);
    work->clResources[CELL_RESOURCE_CHAR(4)] =
        CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetItemIconCharFile(), FALSE, 1, work->heapId);
    work->clResources[CELL_RESOURCE_CELL(4)] = CellActorSystem_LoadCellAnims(
        commonArc, AppMenuCommon_GetItemIconCellFile(2), AppMenuCommon_GetItemIconAnimFile(2), work->heapId);
#else
    work->clResources[CELL_RESOURCE_PLTT(3)] =
        CellActorSystem_LoadPltt(arc, AppMenuCommon_GetItemIconPaletteFile(), 1, 0x60, work->heapId);
    work->clResources[CELL_RESOURCE_CHAR(4)] =
        CellActorSystem_LoadChars(arc, AppMenuCommon_GetItemIconCharFile(), FALSE, 1, work->heapId);
    work->clResources[CELL_RESOURCE_CELL(4)] = CellActorSystem_LoadCellAnims(
        arc, AppMenuCommon_GetItemIconCellFile(2), AppMenuCommon_GetItemIconAnimFile(2), work->heapId);
#endif
    if (work->param->timerEnabled == TRUE) {
#ifdef BUGFIX
        GFL_G2DIOLoadArcNCLRDefault(commonArc, AppMenuCommon_GetBarBgPaletteFile(), 4, 0x40, 0x20, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(commonArc, AppMenuCommon_GetBarBgCharFile(), 5, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(commonArc, AppMenuCommon_GetBarScreenFile(), 5, 0, 0, FALSE,
                                                  work->heapId);
#else
        GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), 4, 0x40, 0x20, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), 5, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetBarScreenFile(), 5, 0, 0, FALSE, work->heapId);
#endif
        GFL_BGSystemSetScriptPaletteNumber(5, 0, 0, 32, 32, 2);
        GFL_BGSystemQueueScriptLoad(5);
    }
    GFL_ArcToolFree(commonArc);

    iconArc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, work->heapId);
    work->clResources[CELL_RESOURCE_PLTT(7)] =
        CellActorSystem_LoadPlttEx(iconArc, PokemonIcon_GetPaletteFile(), 1, 0xc0, work->heapId);
    GFL_ArcToolFree(iconArc);
    MIi_CpuCopy16((void *)(HW_DB_BG_PLTT + 0x40), work->timerBaseColors, sizeof(work->timerBaseColors));
}

static void PokemonListBattle_FreeResources(PokemonListWork *work) {
}

static inline PokemonListPartnerPkm *PokemonListBattle_CreatePartnerPkmAt(PokemonListWork *work, PartyPkm *pkm, u8 col,
                                                                          u8 row, u8 offset) {
    return PokemonListBattle_CreatePartnerPkm(work, pkm, offset + col * 8, row * 8);
}

static PokemonListPartner *PokemonListBattle_CreatePartner(PokemonListWork *work, PokemonListPartnerParam *partnerParam,
                                                           u8 x, u8 y, u8 spacing) {
    PokemonListPartner *partner =
        GFL_HeapAllocate(work->heapId, sizeof(PokemonListPartner), FALSE, "plist_battle.c", 323);
    u8 i;
    u8 count = PokemonParty_GetPkmCount(partnerParam->party);
    StringBuf *name;

    for (i = 0; i < PARTY_SIZE; i++) {
        if (i < count) {
            u8 col = x + (i % 2) * (spacing + 5);
            u8 row = y + (i / 2) * 6 + 4;
            int offset = 4;

            if (i % 2 != 0) {
                offset = 0;
            }
            partner->pkms[i] = PokemonListBattle_CreatePartnerPkmAt(work, PokemonParty_GetPkm(partnerParam->party, i),
                                                                    col, row, offset);
        } else {
            partner->pkms[i] = NULL;
        }
    }
    partner->window = BmpWindow_CreateDynamic(4, x + 1 + spacing / 2, y + 1, 10, 2, 14, TRUE);
    name = GFL_StringBufCreate(16, work->heapId);
    GFL_StringBufLoadString(name, partnerParam->name);
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(partner->window), 0, 0, name, work->font, 0x3c40);
    GFL_StringBufFree(name);
    partner->dirty = TRUE;
    return partner;
}

static void PokemonListBattle_FreePartner(PokemonListWork *work, PokemonListPartner *partner) {
    u8 i;

    for (i = 0; i < 6; i++) {
        if (partner->pkms[i] != NULL) {
            PokemonListBattle_FreePartnerPkm(work, partner->pkms[i]);
        }
    }
    BmpWindow_Free(partner->window);
    GFL_HeapFree(partner);
}

static void PokemonListBattle_UpdatePartner(PokemonListWork *work, PokemonListPartner *partner) {
    u8 i;

    for (i = 0; i < 6; i++) {
        if (partner->pkms[i] != NULL) {
            PokemonListBattle_UpdatePartnerPkm(work, partner->pkms[i]);
        }
    }
    if (partner->dirty == TRUE &&
        PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(partner->window)) == FALSE) {
        partner->dirty = FALSE;
        BmpWindow_Transfer(partner->window);
    }
}

static inline void PokemonListBattle_CreateSexWindow(PokemonListWork *work, PokemonListPartnerPkm *partnerPkm,
                                                     BOOL isEgg, u32 sex, u8 x, u8 y) {
    u8 subX = x % 8;
    u8 tileY = y / 8;
    u8 tileX = x / 8;

    partnerPkm->sexWindow = BmpWindow_CreateDynamic(4, tileX + 3, tileY, 3, 2, 13, TRUE);
    if (isEgg == FALSE) {
        if (sex == GENDER_MALE) {
            PokemonList_PrintString(work, partnerPkm->sexWindow, PartyList_Text_Empty_5, subX + 4, 0, 0x14c0);
        } else if (sex == GENDER_FEMALE) {
            PokemonList_PrintString(work, partnerPkm->sexWindow, PartyList_Text_Empty_6, subX + 4, 0, 0xc80);
        }
    }
}

static inline void PokemonListBattle_CreateLevelWindow(PokemonListWork *work, PokemonListPartnerPkm *partnerPkm,
                                                       BOOL isEgg, u32 level, u8 x, u8 y) {
    u8 subX = x % 8;
    u8 tileY = y / 8;
    u8 tileX = x / 8;

    partnerPkm->levelWindow = BmpWindow_CreateDynamic(4, tileX, tileY + 3, 6, 1, 14, TRUE);
    if (isEgg == FALSE) {
        WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);

        WordSetNumber(wordSet, 0, level, 3, 0, TRUE);
        PokemonList_PrintWordSetStringSmall(work, partnerPkm->levelWindow, wordSet, PartyList_Text_L, subX, 0, 0x3c40);
        GFL_WordSetSystemFree(wordSet);
    }
}

static PokemonListPartnerPkm *PokemonListBattle_CreatePartnerPkm(PokemonListWork *work, PartyPkm *pkm, u8 x, u8 y) {
    PokemonListPartnerPkm *partnerPkm =
        GFL_HeapAllocate(work->heapId, sizeof(PokemonListPartnerPkm), FALSE, "plist_battle.c", 409);
    BOOL isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, work->heapId);
    BoxPkm *boxPkm = PokemonParty_ToBoxPkm(pkm);
    u32 palette;
    u32 item;
    u32 sex;
    u32 level;
    CellActorSetup iconSetup;
    CellActorSetup itemSetup;

    partnerPkm->iconChars = CellActorSystem_LoadChars(arc, PokemonIcon_GetFileOfPkm(boxPkm), FALSE, 1, work->heapId);
    GFL_ArcToolFree(arc);
    palette = PokemonIcon_GetPaletteOfPkm(boxPkm);
    iconSetup.x = x + 16;
    iconSetup.y = y + 8;
    iconSetup.sequence = PARTY_LIST_PARTY_ICON_ANIM_DEFAULT;
    iconSetup.priority = 16;
    iconSetup.bgPriority = 2;
    partnerPkm->icon =
        CellActor_Create(work->partnerUnit, partnerPkm->iconChars, work->clResources[CELL_RESOURCE_PLTT(7)],
                         work->clResources[CELL_RESOURCE_CELL(7)], &iconSetup, 1, work->heapId);
    CellActor_SetPalette(partnerPkm->icon, palette, 1);
    CellActor_SetAutoAnim(partnerPkm->icon, TRUE);
    item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
    itemSetup.x = x + 32;
    itemSetup.y = y + 16;
    itemSetup.sequence = PARTY_LIST_HELD_ITEM_ANIM_ITEM;
    itemSetup.priority = 8;
    itemSetup.bgPriority = 2;
    partnerPkm->itemIcon = CellActor_Create(work->partnerUnit, work->clResources[CELL_RESOURCE_CHAR(4)],
                                            work->clResources[CELL_RESOURCE_PLTT(3)],
                                            work->clResources[CELL_RESOURCE_CELL(4)], &itemSetup, 1, work->heapId);
    if (item != 0) {
        CellActor_SetVisible(partnerPkm->itemIcon, TRUE);
        if (PML_ItemIsMail(item) == TRUE) {
            CellActor_SetSequence(partnerPkm->itemIcon, PARTY_LIST_HELD_ITEM_ANIM_MAIL);
        } else {
            CellActor_SetSequence(partnerPkm->itemIcon, PARTY_LIST_HELD_ITEM_ANIM_ITEM);
        }
    } else {
        CellActor_SetVisible(partnerPkm->itemIcon, FALSE);
    }
    sex = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
    PokemonListBattle_CreateSexWindow(work, partnerPkm, isEgg, sex, x, y);
    level = PokemonParty_GetLevel(pkm);
    PokemonListBattle_CreateLevelWindow(work, partnerPkm, isEgg, level, x, y);
    partnerPkm->dirty = TRUE;
    return partnerPkm;
}

static void PokemonListBattle_FreePartnerPkm(PokemonListWork *work, PokemonListPartnerPkm *partnerPkm) {
    BmpWindow_Free(partnerPkm->sexWindow);
    BmpWindow_Free(partnerPkm->levelWindow);
    CellActor_Delete(partnerPkm->itemIcon);
    CellActor_Delete(partnerPkm->icon);
    CellActorSystem_FreeChars(partnerPkm->iconChars);
    GFL_HeapFree(partnerPkm);
}

static void PokemonListBattle_UpdatePartnerPkm(PokemonListWork *work, PokemonListPartnerPkm *partnerPkm) {
    if (partnerPkm->dirty == TRUE &&
        PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(partnerPkm->sexWindow)) == FALSE &&
        PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(partnerPkm->levelWindow)) == FALSE) {
        partnerPkm->dirty = FALSE;
        BmpWindow_Transfer(partnerPkm->sexWindow);
        BmpWindow_Transfer(partnerPkm->levelWindow);
    }
}

// Shows the battle's message for the selection, with the partner's name in a multi battle
void PokemonListBattle_ShowMessage(PokemonListWork *work) {
    PokemonListBattle_PrintMessage(work);
    work->shownBattleMessage = work->param->battleMessage;
}

static void PokemonListBattle_PrintMessage(PokemonListWork *work) {
    if (work->param->battleMessage != 0) {
        if (PokemonListMessage_IsOpen(work, work->message) == FALSE) {
            PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORTER);
        }
        if (work->param->partnerLayout == PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM) {
            StringBuf *name = GFL_StringBufCreate(16, work->heapId);

            GFL_StringBufLoadString(name, work->param->partners[1].name);
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetString(work, work->message, 0, name, work->param->partners[1].gender);
            PokemonListMessage_Print(work, work->message, PartyList_Text_StandingBy);
            PokemonListMessage_FreeWordSet(work, work->message);
            GFL_StringBufFree(name);
        } else {
            PokemonListMessage_Print(work, work->message, work->param->battleMessage + PartyList_Text_StandingBy);
        }
    }
}

static void PokemonListBattle_CreateTimer(PokemonListWork *work) {
    StringBuf *label;

    work->timerWindows[0] = BmpWindow_CreateDynamic(4, 7, 21, 11, 3, 14, TRUE);
    work->timerWindows[1] = BmpWindow_CreateDynamic(4, 20, 21, 5, 3, 14, TRUE);
    label = GFL_MessageDataLoadStringBufferNew(work->messageData, PartyList_Text_TimeLimit);
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->timerWindows[0]), 0, 4, label, work->font,
                          0x3c40);
    GFL_StringBufFree(label);
    work->timerWindowDirty[0] = TRUE;
}

static void PokemonListBattle_FreeTimer(PokemonListWork *work) {
    BmpWindow_Free(work->timerWindows[0]);
    BmpWindow_Free(work->timerWindows[1]);
}

// Prints the time left once it changes, and makes the timer blink red for the last ten seconds
static void PokemonListBattle_UpdateTimer(PokemonListWork *work) {
    if (work->shownTime != work->param->timeLeft &&
        PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(work->timerWindows[1])) == FALSE) {
        u16 time = work->param->timeLeft;
        u8 minutes = time / 60;
        u8 seconds = time % 60;
        StringBuf *str = GFL_StringBufCreate(32, work->heapId);
        WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
        StringBuf *format;
        s32 width;

        if (minutes == 0) {
            format = GFL_MessageDataLoadStringBufferNew(work->messageData, PartyList_Text_Empty_55);
            WordSetNumber(wordSet, 1, seconds, 2, 1, TRUE);
        } else {
            format = GFL_MessageDataLoadStringBufferNew(work->messageData, PartyList_Text_Empty_54);
            WordSetNumber(wordSet, 0, minutes, 2, 1, TRUE);
            WordSetNumber(wordSet, 1, seconds, 2, 2, TRUE);
        }
        GFL_BitmapFill(BmpWindow_GetBitmap(work->timerWindows[1]), 0);
        GFL_WordSetFormatStringBuffer(wordSet, str, format);
        width = GFL_FontGetBlockWidth(str, work->font, 0);
        PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->timerWindows[1]), 36 - width, 4, str,
                              work->font, 0x3c40);
        GFL_WordSetSystemFree(wordSet);
        GFL_StringBufFree(str);
        GFL_StringBufFree(format);
        work->timerWindowDirty[1] = TRUE;
        work->shownTime = work->param->timeLeft;
    }
    if (work->param->timeLeft == 0) {
        PokemonList_TimeUp(work);
    }
    if (work->timerWindowDirty[1] == TRUE &&
        PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(work->timerWindows[1])) == FALSE) {
        work->timerWindowDirty[1] = FALSE;
        BmpWindow_Transfer(work->timerWindows[1]);
    }
    if (work->timerWindowDirty[0] == TRUE &&
        PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(work->timerWindows[0])) == FALSE) {
        work->timerWindowDirty[0] = FALSE;
        BmpWindow_Transfer(work->timerWindows[0]);
    }
    if (work->param->timeLeft <= 10) {
        u8 i;
        u8 level = ((FX_CosIdx(work->timerBlink * 0x10000 / 60) + FX32_ONE) * 32) / (FX32_ONE * 2);

        for (i = 0; i < 16; i++) {
            u16 color = work->timerBaseColors[i];
            u8 g = (color & 0x3e0) >> 5;
            u8 b = (color & 0x7c00) >> 10;
            u8 r = color & 0x1f;

            r = r + level > 31 ? 31 : r + level;
            work->timerColors[i] = GX_RGB(r, g, b);
        }
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0x40, work->timerColors,
                                           sizeof(work->timerColors));
        work->timerBlink++;
        if (work->timerBlink >= 60) {
            work->timerBlink = 0;
        }
    }
}
