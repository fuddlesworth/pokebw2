// The ROM names this file party_select_list.c.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0).
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "communication/union/union_message.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_word_set.h"
#include "text/system/0104.h"

#define PARTY_SELECT_LIST_MAX 6

struct PartySelectList {
    Field *field;
    PokemonParty *playerParty;
    PokemonParty *bbox;
    HeapID heapId;
    // Set when the team fails the regulation
    int partyIneligible;
    int bboxIneligible;
    CellActorUnit *unit;
    CellActor *partyIcons[PARTY_SELECT_LIST_MAX];
    CellActor *bboxIcons[PARTY_SELECT_LIST_MAX];
    CellActor *partyItems[PARTY_SELECT_LIST_MAX];
    CellActor *bboxItems[PARTY_SELECT_LIST_MAX];
    u16 iconPalette;
    u16 iconCells;
    u16 partyChars[PARTY_SELECT_LIST_MAX];
    u16 bboxChars[PARTY_SELECT_LIST_MAX];
    u16 itemPalette;
    u16 itemCells;
    u16 itemChars;
    WordSet *wordSet;
    FieldMessageBG *messageBGSystem;
    MessageData *messageData;
    ListMenuUI *list;
    FieldMessageWindow *infoWindow;
    MoneyWindow *moneyWindow;
    Font *font;
    int cursor;
    u8 state;
    u8 finish;
};

enum {
    PARTY_SELECT_STATE_PRINT,
    PARTY_SELECT_STATE_WAIT_MESSAGE,
    PARTY_SELECT_STATE_MENU,
    PARTY_SELECT_STATE_END,
};

static void PartySelectList_CreateMessages(PartySelectList *psl);
static void PartySelectList_LoadIconResources(PartySelectList *psl);
static void PartySelectList_CreateIcons(PartySelectList *psl);
static void PartySelectList_LoadItemResources(PartySelectList *psl);
static void PartySelectList_CreateItemIcons(PartySelectList *psl);
static int PartySelectList_GetResult(PartySelectList *psl, u32 *ineligible);
static void PartySelectList_DeleteItemIcons(PartySelectList *psl);
static void PartySelectList_FreeItemResources(PartySelectList *psl);
static void PartySelectList_DeleteIcons(PartySelectList *psl);
static void PartySelectList_FreeIconResources(PartySelectList *psl);
static void PartySelectList_FreeMessages(PartySelectList *psl);
static void PartySelectList_CreateMessageWindow(PartySelectList *psl);
static void PartySelectList_PrintMessage(PartySelectList *psl, u32 messageId);
static BOOL PartySelectList_IsMessageDone(PartySelectList *psl);
static void PartySelectList_CreateMenu(PartySelectList *psl);
static u32 PartySelectList_UpdateMenu(PartySelectList *psl);
static void PartySelectList_FreeMenu(PartySelectList *psl);
static void PartySelectList_ClearPreview(PartySelectList *psl);
static void PartySelectList_FreeMessageWindow(PartySelectList *psl);
static void PartySelectList_ShowIcons(PartySelectList *psl, u32 mode);
static void PartySelectList_ShowItemIcons(PartySelectList *psl, u32 mode);
static void PartySelectList_CursorCallback(BmpMenuList *list, s32 value, u8 init);
static void PartySelectList_RowColorCallback(BmpMenuList *list, s32 value, u8 y);
static void PartySelectList_ShowPreview(PartySelectList *psl, u32 mode);
static void PartySelectList_FreePreviewWindow(PartySelectList *psl);
static void PartySelectList_DrawPartyDetails(PartySelectList *psl, PokemonParty *party);
static void PartySelectList_CreatePreviewWindow(PartySelectList *psl);

static const ListMenuRow sPartySelectRows[] = {
    { Bank0104_Text_Party, { PARTY_SELECT_PARTY } },
    { Bank0104_Text_BattleBox, { PARTY_SELECT_BATTLE_BOX } },
    { Bank0104_Text_Cancel, { PARTY_SELECT_CANCEL } },
};

static const ListMenuRequest sPartySelectRequest = {
    .count = NELEMS(sPartySelectRows),
    .maxShown = 3,
    .itemX = 13,
    .fgColor = 1,
    .bgColor = 15,
    .shadowColor = 2,
    .lineSpacing = 1,
    .fontSizeX = 12,
    .rowHeight = 16,
    .x = 18,
    .y = 11,
    .width = 13,
    .height = 6,
};

PartySelectList *PartySelectList_Create(Field *field, PokemonParty *playerParty, PokemonParty *bbox, u8 partyIneligible,
                                        u32 bboxIneligible, HeapID heapId) {
    PartySelectList *psl;

    // GFL_ASSERT written out: the game prints Game Freak's name for playerParty, temoti
    if (!(playerParty != NULL && bbox != NULL)) {
        GFL_DebugAssertFail("", 0, "temoti != NULL && bbox != NULL");
    }
    psl = GFL_HeapAllocate(heapId, sizeof(PartySelectList), TRUE, "party_select_list.c", 211);
    psl->field = field;
    psl->playerParty = playerParty;
    psl->bbox = bbox;
    psl->heapId = heapId;
    psl->partyIneligible = partyIneligible;
    psl->bboxIneligible = bboxIneligible;
    psl->unit = CellActorUnit_Create(32, 10, psl->heapId);
    psl->font = GFL_FontCreate(ARCID_FONT, 3, 0, 0, psl->heapId);
    PartySelectList_CreateMessages(psl);
    PartySelectList_LoadIconResources(psl);
    PartySelectList_CreateIcons(psl);
    PartySelectList_LoadItemResources(psl);
    PartySelectList_CreateItemIcons(psl);
    return psl;
}

int PartySelectList_Delete(PartySelectList *psl, u32 *ineligible) {
    int result = PartySelectList_GetResult(psl, ineligible);

    // clang-format off
    GFL_ASSERT(psl->finish == TRUE);
    // clang-format on
    PartySelectList_DeleteItemIcons(psl);
    PartySelectList_FreeItemResources(psl);
    PartySelectList_DeleteIcons(psl);
    PartySelectList_FreeIconResources(psl);
    PartySelectList_FreeMessages(psl);
    GFL_FontFree(psl->font);
    CellActorUnit_Delete(psl->unit);
    GFL_HeapFree(psl);
    return result;
}

BOOL PartySelectList_Main(PartySelectList *psl) {
    switch (psl->state) {
    case PARTY_SELECT_STATE_PRINT:
        PartySelectList_CreateMessageWindow(psl);
        PartySelectList_PrintMessage(psl, Bank0104_Text_PleaseSelectWhetherUse);
        psl->state++;
        break;
    case PARTY_SELECT_STATE_WAIT_MESSAGE:
        if (PartySelectList_IsMessageDone(psl) == TRUE) {
            PartySelectList_CreateMenu(psl);
            psl->state++;
        }
        break;
    case PARTY_SELECT_STATE_MENU:
        if (MessageBGPrinter_IsPrintQueFinished(psl->messageBGSystem) == TRUE) {
            u32 result = PartySelectList_UpdateMenu(psl);

            if (result != BMP_MENU_LIST_NULL) {
                PartySelectList_FreeMenu(psl);
                PartySelectList_ClearPreview(psl);
                PartySelectList_FreeMessageWindow(psl);
                // Unsigned, so the cases are tested in the order PARTY_SELECT_CANCEL, BMP_MENU_LIST_CANCEL,
                // BMP_MENU_LIST_NULL
                switch (result) {
                case PARTY_SELECT_CANCEL: // Chosen from the list or with B
                case BMP_MENU_LIST_CANCEL:
                    psl->cursor = PARTY_SELECT_CANCEL;
                    psl->state++;
                    break;
                case BMP_MENU_LIST_NULL:
                    break;
                default:
                    psl->cursor = result;
                    psl->state++;
                    break;
                }
            }
        }
        break;
    default:
        psl->finish = TRUE;
        return TRUE;
    }
    return FALSE;
}

static int PartySelectList_GetResult(PartySelectList *psl, u32 *ineligible) {
    *ineligible = FALSE;
    if (psl->cursor == PARTY_SELECT_PARTY && psl->partyIneligible == TRUE) {
        *ineligible = TRUE;
    } else if (psl->cursor == PARTY_SELECT_BATTLE_BOX && psl->bboxIneligible == TRUE) {
        *ineligible = TRUE;
    }
    return psl->cursor;
}

static void PartySelectList_LoadIconResources(PartySelectList *psl) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, psl->heapId);
    int count;
    int i;

    psl->iconPalette =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_MAIN, 192, psl->heapId);
    psl->iconCells =
        CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Main(), getOBJTileMapping_MainEng(), psl->heapId);
    count = PokemonParty_GetPkmCount(psl->playerParty);
    for (i = 0; i < count; i++) {
        psl->partyChars[i] = CellActorSystem_LoadChars(
            arc, PokemonIcon_GetFileOfPkm(PokemonParty_GetBoxPkm(PokemonParty_GetPkm(psl->playerParty, i))), 0, 0,
            psl->heapId);
    }
    if (psl->bbox != NULL) {
        count = PokemonParty_GetPkmCount(psl->bbox);
        for (i = 0; i < count; i++) {
            psl->bboxChars[i] = CellActorSystem_LoadChars(
                arc, PokemonIcon_GetFileOfPkm(PokemonParty_GetBoxPkm(PokemonParty_GetPkm(psl->bbox, i))), 0, 0,
                psl->heapId);
        }
    }
    GFL_ArcToolFree(arc);
}

static void PartySelectList_FreeIconResources(PartySelectList *psl) {
    int count;
    int i;

    if (psl->bbox != NULL) {
        count = PokemonParty_GetPkmCount(psl->bbox);
        for (i = 0; i < count; i++) {
            CellActorSystem_FreeChars(psl->bboxChars[i]);
        }
    }
    count = PokemonParty_GetPkmCount(psl->playerParty);
    for (i = 0; i < count; i++) {
        CellActorSystem_FreeChars(psl->partyChars[i]);
    }
    CellActorSystem_FreeCellAnims(psl->iconCells);
    CellActorSystem_FreePltt(psl->iconPalette);
}

static void PartySelectList_CreateIcons(PartySelectList *psl) {
    CellActorSetup setup = { 0, 32, 0, 21, 0 };
    int count = PokemonParty_GetPkmCount(psl->playerParty);
    int bboxCount;
    u32 species;
    u32 form;
    u32 species2;
    u32 form2;
    int i;

    for (i = 0; i < count; i++) {
        PartyPkm *pkm;
        BOOL egg;
        u32 sex;
        u32 palette;

        setup.x = i * 40 + 24;
        psl->partyIcons[i] =
            CellActor_Create(psl->unit, psl->partyChars[i], psl->iconPalette, psl->iconCells, &setup, 0, psl->heapId);
        pkm = PokemonParty_GetPkm(psl->playerParty, i);
        species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        if (PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL) == SPECIES_EGG) {
            egg = TRUE;
        } else {
            egg = FALSE;
        }
        sex = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
        palette = PokemonIcon_GetPalette(species, form, sex, egg);
        CellActor_SetPalette(psl->partyIcons[i], (u8)palette, 1);
        CellActor_SetVisible(psl->partyIcons[i], FALSE);
    }
    if (psl->bbox != NULL) {
        bboxCount = PokemonParty_GetPkmCount(psl->bbox);
        for (i = 0; i < bboxCount; i++) {
            PartyPkm *pkm;
            BOOL egg;
            u32 sex;
            u32 palette;

            setup.x = i * 40 + 24;
            psl->bboxIcons[i] = CellActor_Create(psl->unit, psl->bboxChars[i], psl->iconPalette, psl->iconCells, &setup,
                                                 0, psl->heapId);
            pkm = PokemonParty_GetPkm(psl->bbox, i);
            species2 = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
            form2 = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
            if (PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL) == SPECIES_EGG) {
                egg = TRUE;
            } else {
                egg = FALSE;
            }
            sex = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
            palette = PokemonIcon_GetPalette(species2, form2, sex, egg);
            CellActor_SetPalette(psl->bboxIcons[i], (u8)palette, 1);
            CellActor_SetVisible(psl->bboxIcons[i], FALSE);
        }
    }
}

static void PartySelectList_DeleteIcons(PartySelectList *psl) {
    int count = PokemonParty_GetPkmCount(psl->playerParty);
    int i;

    for (i = 0; i < count; i++) {
        CellActor_Delete(psl->partyIcons[i]);
    }
    if (psl->bbox != NULL) {
        count = PokemonParty_GetPkmCount(psl->bbox);
        for (i = 0; i < count; i++) {
            CellActor_Delete(psl->bboxIcons[i]);
        }
    }
}

static void PartySelectList_ShowIcons(PartySelectList *psl, u32 mode) {
    int i;

    for (i = 0; i < PARTY_SELECT_LIST_MAX; i++) {
        if (psl->partyIcons[i] != NULL) {
            CellActor_SetVisible(psl->partyIcons[i], FALSE);
        }
        if (psl->bboxIcons[i] != NULL) {
            CellActor_SetVisible(psl->bboxIcons[i], FALSE);
        }
    }
    if (mode == PARTY_SELECT_PARTY) {
        for (i = 0; i < PARTY_SELECT_LIST_MAX; i++) {
            if (psl->partyIcons[i] != NULL) {
                CellActor_SetVisible(psl->partyIcons[i], TRUE);
            }
        }
    } else if (mode == PARTY_SELECT_BATTLE_BOX) {
        for (i = 0; i < PARTY_SELECT_LIST_MAX; i++) {
            if (psl->bboxIcons[i] != NULL) {
                CellActor_SetVisible(psl->bboxIcons[i], TRUE);
            }
        }
    }
}

static void PartySelectList_LoadItemResources(PartySelectList *psl) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, psl->heapId);

    psl->itemPalette = CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetItemIconPaletteFile(), CELL_ACTOR_VRAM_MAIN,
                                                     0x120, 0, 1, psl->heapId);
    psl->itemCells = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetItemIconCellFile(1),
                                                   AppMenuCommon_GetItemIconAnimFile(1), psl->heapId);
    psl->itemChars = CellActorSystem_LoadChars(arc, AppMenuCommon_GetItemIconCharFile(), 0, 0, psl->heapId);
    GFL_ArcToolFree(arc);
}

static void PartySelectList_FreeItemResources(PartySelectList *psl) {
    CellActorSystem_FreeChars(psl->itemChars);
    CellActorSystem_FreeCellAnims(psl->itemCells);
    CellActorSystem_FreePltt(psl->itemPalette);
}

static void PartySelectList_CreateItemIcons(PartySelectList *psl) {
    CellActorSetup setup = { 0, 40, 0, 20, 0 };
    int count = PokemonParty_GetPkmCount(psl->playerParty);
    int i;

    for (i = 0; i < count; i++) {
        u32 item = PokemonParty_GetParam(PokemonParty_GetPkm(psl->playerParty, i), PKM_PARAM_ITEM, NULL);

        if (item != ITEM_NONE) {
            if (PML_ItemIsMail(item) == TRUE) {
                setup.sequence = 1;
            } else {
                setup.sequence = 0;
            }
            setup.x = i * 40 + 32;
            psl->partyItems[i] =
                CellActor_Create(psl->unit, psl->itemChars, psl->itemPalette, psl->itemCells, &setup, 0, psl->heapId);
            CellActor_SetVisible(psl->partyItems[i], FALSE);
        }
    }
    if (psl->bbox != NULL) {
        count = PokemonParty_GetPkmCount(psl->bbox);
        for (i = 0; i < count; i++) {
            u32 item = PokemonParty_GetParam(PokemonParty_GetPkm(psl->bbox, i), PKM_PARAM_ITEM, NULL);

            if (item != ITEM_NONE) {
                if (PML_ItemIsMail(item) == TRUE) {
                    setup.sequence = 1;
                } else {
                    setup.sequence = 0;
                }
                setup.x = i * 40 + 32;
                psl->bboxItems[i] = CellActor_Create(psl->unit, psl->itemChars, psl->itemPalette, psl->itemCells,
                                                     &setup, 0, psl->heapId);
                CellActor_SetVisible(psl->bboxItems[i], FALSE);
            }
        }
    }
}

static void PartySelectList_DeleteItemIcons(PartySelectList *psl) {
    int count = PokemonParty_GetPkmCount(psl->playerParty);
    int i;

    for (i = 0; i < count; i++) {
        if (psl->partyItems[i] != NULL) {
            CellActor_Delete(psl->partyItems[i]);
        }
    }
    if (psl->bbox != NULL) {
        count = PokemonParty_GetPkmCount(psl->bbox);
        for (i = 0; i < count; i++) {
            if (psl->bboxItems[i] != NULL) {
                CellActor_Delete(psl->bboxItems[i]);
            }
        }
    }
}

static void PartySelectList_ShowItemIcons(PartySelectList *psl, u32 mode) {
    int i;

    for (i = 0; i < PARTY_SELECT_LIST_MAX; i++) {
        if (psl->partyItems[i] != NULL) {
            CellActor_SetVisible(psl->partyItems[i], FALSE);
        }
        if (psl->bboxItems[i] != NULL) {
            CellActor_SetVisible(psl->bboxItems[i], FALSE);
        }
    }
    if (mode == PARTY_SELECT_PARTY) {
        for (i = 0; i < PARTY_SELECT_LIST_MAX; i++) {
            if (psl->partyItems[i] != NULL) {
                CellActor_SetVisible(psl->partyItems[i], TRUE);
            }
        }
    } else if (mode == PARTY_SELECT_BATTLE_BOX) {
        for (i = 0; i < PARTY_SELECT_LIST_MAX; i++) {
            if (psl->bboxItems[i] != NULL) {
                CellActor_SetVisible(psl->bboxItems[i], TRUE);
            }
        }
    }
}

static void PartySelectList_CreateMessages(PartySelectList *psl) {
    FieldMessageBG *messageBGSystem = Field_GetMessageBGSystem(psl->field);

    psl->messageData = MessageBGPrinter_CreateMessageData(messageBGSystem, TEXT_BANK_0104);
    psl->messageBGSystem = messageBGSystem;
    psl->wordSet = GFL_WordSetSystemCreateDefault(psl->heapId);
}

static void PartySelectList_FreeMessages(PartySelectList *psl) {
    GFL_WordSetSystemFree(psl->wordSet);
    MessageBGPrinter_DeleteMessageData(psl->messageData);
}

static void PartySelectList_CreateMenu(PartySelectList *psl) {
    ListMenuOption *options = MessageBGPrinter_CreateMenuItemsFromTable(sPartySelectRows, NELEMS(sPartySelectRows),
                                                                        psl->messageData, psl->heapId);

    psl->list = MessageBGPrinter_CreateMenuFunctionCallback(psl->messageBGSystem, &sPartySelectRequest, options, 0, 0,
                                                            PartySelectList_CursorCallback,
                                                            PartySelectList_RowColorCallback, psl);
}

static void PartySelectList_FreeMenu(PartySelectList *psl) {
    MessageBGPrinter_DeleteMenuFunction(psl->list);
}

static u32 PartySelectList_UpdateMenu(PartySelectList *psl) {
    return ListMenuUI_Update(psl->list);
}

static void PartySelectList_CursorCallback(BmpMenuList *list, s32 value, u8 init) {
    PartySelectList *psl = BmpMenuList_GetWork(list);

    // The party or the Battle Box, and not a negative result
    if ((u32)value < PARTY_SELECT_CANCEL) {
        PartySelectList_ShowPreview(psl, value);
    } else {
        PartySelectList_ClearPreview(psl);
    }
}

static void PartySelectList_RowColorCallback(BmpMenuList *list, s32 value, u8 y) {
    PartySelectList *psl = BmpMenuList_GetWork(list);

    if (value == PARTY_SELECT_PARTY && psl->partyIneligible == TRUE) {
        BmpMenuList_SetOverrideColors(list, 1, 0, 2);
        return;
    }
    if (value == PARTY_SELECT_BATTLE_BOX) {
        BmpMenuList_SetOverrideColors(list, 1, 0, 2);
        return;
    }
    BmpMenuList_SetOverrideColors(list, 1, 0, 2);
}

static void PartySelectList_CreateMessageWindow(PartySelectList *psl) {
    psl->infoWindow = MessageBGPrinter_CreateBottomSystemWindow(psl->messageBGSystem, psl->messageData);
}

static void PartySelectList_FreeMessageWindow(PartySelectList *psl) {
    MessageBGPrinter_DeleteSystemWindow(psl->infoWindow);
}

static void PartySelectList_PrintMessage(PartySelectList *psl, u32 messageId) {
    MessageBGPrinter_SystemWindowPrintMessage(psl->infoWindow, 0, 0, messageId);
}

static BOOL PartySelectList_IsMessageDone(PartySelectList *psl) {
    return MessageBGPrinter_SystemWindowMain(psl->infoWindow);
}

static void PartySelectList_CreatePreviewWindow(PartySelectList *psl) {
    if (psl->moneyWindow == NULL) {
        psl->moneyWindow = FieldMessageBG_CreateMoneyWindow(psl->messageBGSystem, psl->messageData, 1, 2, 30, 6);
    }
}

static void PartySelectList_FreePreviewWindow(PartySelectList *psl) {
    if (psl->moneyWindow != NULL) {
        MessageBGPrinter_DeleteMessageWindow(psl->moneyWindow);
        psl->moneyWindow = NULL;
    }
}

static void PartySelectList_DrawPartyDetails(PartySelectList *psl, PokemonParty *party) {
    StringBuf *text;
    StringBuf *format;
    int count;
    int i;

    PartySelectList_CreatePreviewWindow(psl);
    MessageBGPrinter_ClearMessageWindow(psl->moneyWindow);
    text = GFL_StringBufCreate(64, psl->heapId);
    format = GFL_StringBufCreate(64, psl->heapId);
    count = PokemonParty_GetPkmCount(party);
    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);
        u32 species;
        u32 sex;
        u32 level;
        u32 showSex;
        int offset;

        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
            species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
            showSex = PokemonParty_GetParam(pkm, PKM_PARAM_SHOW_SEX, NULL);
            level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
            sex = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
            GFL_MessageDataLoadStringBuffer(psl->messageData, Bank0104_Text_L, format);
            WordSetNumber(psl->wordSet, 0, level, 3, NUMBER_PAD_NONE, TRUE);
            GFL_WordSetFormatStringBuffer(psl->wordSet, text, format);
            offset = i * 40;
            MessageBGPrinter_MessageWindowPrintStringColorFont(psl->moneyWindow, offset, 32, text, 0x440, psl->font);
            if (sex != GENDER_UNKNOWN) {
                if ((species == SPECIES_NIDORAN_F || species == SPECIES_NIDORAN_M) && showSex == 0) {
                    continue;
                }
                // The male and the female sign
                if (sex == GENDER_MALE) {
                    MessageBGPrinter_MessageWindowPrintMessage(psl->moneyWindow, offset + 31, 16, Bank0104_Text_Empty);
                } else {
                    MessageBGPrinter_MessageWindowPrintMessage(psl->moneyWindow, offset + 31, 16,
                                                               Bank0104_Text_Empty_2);
                }
            }
        }
    }
    GFL_StringBufFree(text);
    GFL_StringBufFree(format);
}

static void PartySelectList_ShowPreview(PartySelectList *psl, u32 mode) {
    PokemonParty *party;

    if (mode == PARTY_SELECT_PARTY) {
        party = psl->playerParty;
    } else {
        party = psl->bbox;
    }
    PartySelectList_DrawPartyDetails(psl, party);
    PartySelectList_ShowIcons(psl, mode);
    PartySelectList_ShowItemIcons(psl, mode);
}

static void PartySelectList_ClearPreview(PartySelectList *psl) {
    PartySelectList_FreePreviewWindow(psl);
    PartySelectList_ShowIcons(psl, 2);
    PartySelectList_ShowItemIcons(psl, 2);
}
