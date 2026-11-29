// The ROM names this file plist_plate.c.
#include "app/party_list/party_list.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "musical/musical_event.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "pml/pml_species_names.h"
#include "system/ui/ui_hp_gauge.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/party_list.h"

// A Pokémon's plate in the party list: its name, level, HP, icon, ball, item and status

// Each actor resource has its own animation sequences
enum {
    STATUS_ICON_ANIM_PARALYSIS = 1,
    STATUS_ICON_ANIM_FREEZE = 2,
    STATUS_ICON_ANIM_SLEEP = 3,
    STATUS_ICON_ANIM_POISON = 4,
    STATUS_ICON_ANIM_BURN = 5,
    STATUS_ICON_ANIM_FAINTED = 6,
};

enum {
    PARTY_BALL_ANIM_NORMAL = 0,
    PARTY_BALL_ANIM_SELECTED = 1,
};

struct PokemonListPlate {
    PartyPkm *pkm;
    u8 index;
    // The HP shown, which moves toward targetHp
    u16 hp;
    u16 targetHp;
    BOOL isEgg;
    BOOL selected;
    BOOL isEmpty;
    // Whether the window waits for its text to be printed, to be copied to the BG
    BOOL nameDirty;
    // The Pokémon's place in the battle's order from 0, POKELIST_ENTRY_* otherwise
    int entry;
    BmpWindow *window;
    CellActorRenderer *renderer;
    CellActorUnit *unit;
    u32 iconChars;
    CellActor *icon;
    CellActor *ball;
    CellActor *hpBar;
    CellActor *itemIcon;
    CellActor *statusIcon;
    // Frames into the icon's hop
    u8 bounceTimer;
};

static PokemonListPlate *PokemonListPlate_CreateCore(PokemonListWork *work, u8 index, PartyPkm *pkm);
static void PokemonListPlate_CreateActors(PokemonListWork *work, PokemonListPlate *plate);
static void PokemonListPlate_CreateIcon(PokemonListWork *work, PokemonListPlate *plate);
static void PokemonListPlate_Draw(PokemonListWork *work, PokemonListPlate *plate, BOOL numbersOnly);
static void PokemonListPlate_DrawInfo(PokemonListWork *work, PokemonListPlate *plate, BOOL numbersOnly);
static void PokemonListPlate_DrawHpBar(PokemonListWork *work, PokemonListPlate *plate);
static void PokemonListPlate_DrawEgg(PokemonListWork *work, PokemonListPlate *plate);
static void PokemonListPlate_RedrawNumbers(PokemonListWork *work, PokemonListPlate *plate);
static void PokemonListPlate_UpdateEntry(PokemonListWork *work, PokemonListPlate *plate);
static u8 PokemonListPlate_GetHpColor(PokemonListPlate *plate);
static void PokemonListPlate_GetIconPosition(PokemonListPlate *plate, int x, int y, CellActorPosition *pos);

// The tile that each plate's top left corner is at
static const u8 sPlatePosition[PARTY_LIST_PLATE_COUNT][2] = {
    { 0, 1 }, { 16, 2 }, { 0, 7 }, { 16, 8 }, { 0, 13 }, { 16, 14 },
};

// Where the plate's screen is in the plates' screen file: the first plate's, then the others'
static const u8 sPlateScreenPosition[2][2] = {
    { 0, 1 },
    { 16, 2 },
};

static PokemonListPlate *PokemonListPlate_CreateCore(PokemonListWork *work, u8 index, PartyPkm *pkm) {
    u8 i;
    u8 x = sPlatePosition[index][0];
    u8 y = sPlatePosition[index][1];
    int windowX;
    BOOL isEmpty;
    PokemonListPlate *plate;
    u8 screenX;
    u8 screenY;
    CellActorSurfaceSetup surfaceSetup;
    CellActorPosition pos;

    plate = GFL_HeapAllocate(work->heapId, sizeof(PokemonListPlate), FALSE, "plist_plate.c", 175);
    plate->index = index;
    plate->pkm = pkm;
    isEmpty = FALSE;
    if (pkm == NULL) {
        isEmpty = TRUE;
    }
    plate->isEmpty = isEmpty;
    plate->selected = FALSE;
    plate->nameDirty = FALSE;
    if (pkm != NULL) {
        screenX = sPlateScreenPosition[index != 0 ? 1 : 0][0];
        screenY = sPlateScreenPosition[index != 0 ? 1 : 0][1];
    } else {
        screenX = 0;
        screenY = 19;
    }
    windowX = x + 16;
    GFL_BGSystemLoadScriptArea(2, windowX, y, 16, 6, work->plateScreen->rawData, screenX, screenY, 32, 32);
    surfaceSetup.x = 0;
    surfaceSetup.y = 0;
    surfaceSetup.w = 256;
    surfaceSetup.h = 192;
    surfaceSetup.screen = 0;
    surfaceSetup.culling = 0;
    plate->renderer = CellActorRenderer_Create(&surfaceSetup, 1, work->heapId);
    plate->unit = CellActorUnit_Create(6, 0, work->heapId);
    CellActorUnit_SetRenderer(plate->unit, plate->renderer);
    PokemonListPlate_CreateActors(work, plate);
    PokemonListPlate_CreateIcon(work, plate);
    pos.x = -x * 8;
    pos.y = -y * 8;
    CellActorRenderer_SetSurfacePosition(plate->renderer, 0, &pos);
    plate->window = BmpWindow_CreateDynamic(1, windowX, y, 16, 6, 13, TRUE);
    if (pkm != NULL) {
        plate->isEgg = PokemonParty_GetParam(plate->pkm, PKM_PARAM_IS_EGG, NULL);
        plate->hp = PokemonParty_GetParam(plate->pkm, PKM_PARAM_HP, NULL);
        plate->targetHp = plate->hp;
        CellActor_SetVisible(plate->hpBar, TRUE);
        PokemonListPlate_UpdateEntry(work, plate);
        if (PokemonList_IsBattle(work) == TRUE) {
            for (i = 0; i < 6; i++) {
                if (plate->index + 1 == work->param->picked[i]) {
                    plate->entry = i;
                }
            }
        }
        PokemonListPlate_SetSelected(work, plate, FALSE);
        PokemonListPlate_Draw(work, plate, FALSE);
    } else {
        plate->entry = PARTY_LIST_ENTRY_EMPTY;
        GFL_BGSystemQueueScriptLoad(2);
    }
    return plate;
}

PokemonListPlate *PokemonListPlate_Create(PokemonListWork *work, u8 index, PartyPkm *pkm) {
    return PokemonListPlate_CreateCore(work, index, pkm);
}

PokemonListPlate *PokemonListPlate_CreateEmpty(PokemonListWork *work, u8 index) {
    return PokemonListPlate_CreateCore(work, index, NULL);
}

void PokemonListPlate_Free(PokemonListWork *work, PokemonListPlate *plate) {
    BmpWindow_Free(plate->window);
    CellActor_Delete(plate->icon);
    CellActor_Delete(plate->ball);
    CellActor_Delete(plate->hpBar);
    CellActorRenderer_Delete(plate->renderer);
    CellActorUnit_Delete(plate->unit);
    CellActorSystem_FreeChars(plate->iconChars);
    GFL_HeapFree(plate);
}

BOOL PokemonListPlate_IsPrinting(PokemonListPlate *plate) {
    return plate->nameDirty;
}

void PokemonListPlate_Update(PokemonListWork *work, PokemonListPlate *plate) {
    if (plate->isEmpty == FALSE) {
        if (plate->nameDirty == TRUE &&
            PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(plate->window)) == FALSE) {
            plate->nameDirty = FALSE;
            BmpWindow_Transfer(plate->window);
        }
        if (plate->selected == TRUE && GetStatusCond(plate->pkm) == CONDITION_NONE && plate->hp != 0) {
            CellActorPosition pos;

            PokemonListPlate_GetIconPosition(plate, 26, 19, &pos);
            if (plate->bounceTimer >= 10) {
                pos.y -= 6;
                if (plate->bounceTimer >= 20) {
                    plate->bounceTimer = 0;
                }
            }
            plate->bounceTimer++;
            CellActor_SetSurfacePosition(plate->icon, &pos, 0);
        }
    }
}

static void PokemonListPlate_CreateActors(PokemonListWork *work, PokemonListPlate *plate) {
    CellActorSetup ballSetup;
    CellActorSetup hpBarSetup;
    CellActorSetup itemSetup;
    CellActorSetup statusSetup;

    ballSetup.x = 16;
    ballSetup.y = 16;
    ballSetup.sequence = PARTY_BALL_ANIM_NORMAL;
    ballSetup.priority = 1;
    ballSetup.bgPriority = 2;
    plate->ball = CellActor_Create(plate->unit, work->clResources[CELL_RESOURCE_CHAR(1)],
                                   work->clResources[CELL_RESOURCE_PLTT(0)], work->clResources[CELL_RESOURCE_CELL(1)],
                                   &ballSetup, 0, work->heapId);
    CellActor_SetAutoAnim(plate->ball, TRUE);
    hpBarSetup.x = 84;
    hpBarSetup.y = 28;
    hpBarSetup.sequence = 0;
    hpBarSetup.priority = 0;
    hpBarSetup.bgPriority = 2;
    plate->hpBar = CellActor_Create(plate->unit, work->clResources[CELL_RESOURCE_CHAR(6)],
                                    work->clResources[CELL_RESOURCE_PLTT(5)], work->clResources[CELL_RESOURCE_CELL(6)],
                                    &hpBarSetup, 0, work->heapId);
    CellActor_SetVisible(plate->hpBar, FALSE);
    itemSetup.x = 32;
    itemSetup.y = 24;
    itemSetup.sequence = PARTY_LIST_HELD_ITEM_ANIM_ITEM;
    itemSetup.priority = 0;
    itemSetup.bgPriority = 2;
    plate->itemIcon = CellActor_Create(plate->unit, work->clResources[CELL_RESOURCE_CHAR(3)],
                                       work->clResources[CELL_RESOURCE_PLTT(2)],
                                       work->clResources[CELL_RESOURCE_CELL(3)], &itemSetup, 0, work->heapId);
    CellActor_SetVisible(plate->itemIcon, FALSE);
    statusSetup.x = 32;
    statusSetup.y = 42;
    statusSetup.sequence = 0;
    statusSetup.priority = 0;
    statusSetup.bgPriority = 2;
    plate->statusIcon = CellActor_Create(plate->unit, work->clResources[CELL_RESOURCE_CHAR(5)],
                                         work->clResources[CELL_RESOURCE_PLTT(4)],
                                         work->clResources[CELL_RESOURCE_CELL(5)], &statusSetup, 0, work->heapId);
    CellActor_SetVisible(plate->statusIcon, FALSE);
}

static void PokemonListPlate_CreateIcon(PokemonListWork *work, PokemonListPlate *plate) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(work->heapId));
    u32 file;
    u8 palette;
    CellActorSetup setup;

    if (plate->pkm != NULL) {
        BoxPkm *pkm = PokemonParty_ToBoxPkm(plate->pkm);

        file = PokemonIcon_GetFileOfPkm(pkm);
        palette = PokemonIcon_GetPaletteOfPkm(pkm);
    } else {
        file = PokemonParty_GetIconIndex(1, 0, 0, TRUE);
        palette = PokemonIcon_GetPalette(1, 0, 0, TRUE);
    }
    plate->iconChars = CellActorSystem_LoadChars(arc, file, FALSE, 0, work->heapId);
    GFL_ArcToolFree(arc);
    setup.x = 24;
    setup.y = 16;
    setup.sequence = PARTY_LIST_PARTY_ICON_ANIM_DEFAULT;
    setup.priority = 0;
    setup.bgPriority = 2;
    plate->icon = CellActor_Create(plate->unit, plate->iconChars, work->clResources[CELL_RESOURCE_PLTT(6)],
                                   work->clResources[CELL_RESOURCE_CELL(7)], &setup, 0, work->heapId);
    CellActor_SetPalette(plate->icon, palette, 1);
    CellActor_SetAutoAnim(plate->icon, TRUE);
    CellActor_SetVisible(plate->icon, plate->pkm != NULL ? TRUE : FALSE);
}

static void PokemonListPlate_Draw(PokemonListWork *work, PokemonListPlate *plate, BOOL numbersOnly) {
    if (plate->isEgg == FALSE) {
        PokemonListPlate_DrawInfo(work, plate, numbersOnly);
        PokemonListPlate_DrawHpBar(work, plate);
    } else {
        PokemonListPlate_DrawEgg(work, plate);
    }
}

// Prints the name, sex and level, and the HP or what the Pokémon can do in the mode; numbersOnly draws the numbers
// at once, as the HP changes
static void PokemonListPlate_DrawInfo(PokemonListWork *work, PokemonListPlate *plate, BOOL numbersOnly) {
    BOOL showLearn = FALSE;
    u32 item;

    if (work->param->mode == PARTY_LIST_MODE_TEACH_TM || work->wasTutorMode == TRUE) {
        showLearn = TRUE;
    }
    if (numbersOnly == FALSE) {
        WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);

        loadPokemonNicknameToStringBuffer(wordSet, 0, plate->pkm);
        PokemonList_PrintWordSetString(work, plate->window, wordSet, PartyList_Text_Empty, 41, 9, 0x440);
        GFL_WordSetSystemFree(wordSet);
    }
    if (numbersOnly == FALSE && PokemonParty_GetParam(plate->pkm, PKM_PARAM_SHOW_SEX, NULL) == TRUE) {
        u32 sex = PokemonParty_GetParam(plate->pkm, PKM_PARAM_SEX, NULL);

        if (sex == GENDER_MALE) {
            PokemonList_PrintString(work, plate->window, PartyList_Text_Empty_5, 105, 9, 0x14c0);
        } else if (sex == GENDER_FEMALE) {
            PokemonList_PrintString(work, plate->window, PartyList_Text_Empty_6, 105, 9, 0xc80);
        }
    }
    if (showLearn == FALSE) {
        if ((GetStatusCond(plate->pkm) == CONDITION_NONE && plate->hp != 0) || plate->entry != PARTY_LIST_ENTRY_EMPTY) {
            WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);

            WordSetNumber(wordSet, 0, PokemonParty_GetLevel(plate->pkm), 3, 0, TRUE);
            if (numbersOnly == FALSE) {
                PokemonList_PrintWordSetStringSmall(work, plate->window, wordSet, PartyList_Text_L, 9, 35, 0x440);
            } else {
                PokemonList_DrawWordSetStringSmall(work, plate->window, wordSet, PartyList_Text_L, 9, 35, 0x440);
            }
            GFL_WordSetSystemFree(wordSet);
            CellActor_SetVisible(plate->statusIcon, FALSE);
        } else {
            if (plate->hp == 0) {
                CellActor_SetSequence(plate->statusIcon, STATUS_ICON_ANIM_FAINTED);
            } else {
                switch (GetStatusCond(plate->pkm)) {
                case CONDITION_PARALYSIS:
                    CellActor_SetSequence(plate->statusIcon, STATUS_ICON_ANIM_PARALYSIS);
                    break;
                case CONDITION_SLEEP:
                    CellActor_SetSequence(plate->statusIcon, STATUS_ICON_ANIM_SLEEP);
                    break;
                case CONDITION_FREEZE:
                    CellActor_SetSequence(plate->statusIcon, STATUS_ICON_ANIM_FREEZE);
                    break;
                case CONDITION_BURN:
                    CellActor_SetSequence(plate->statusIcon, STATUS_ICON_ANIM_BURN);
                    break;
                case CONDITION_POISON:
                    CellActor_SetSequence(plate->statusIcon, STATUS_ICON_ANIM_POISON);
                    break;
                }
            }
            CellActor_SetVisible(plate->statusIcon, TRUE);
        }
    }
    if (plate->entry != PARTY_LIST_ENTRY_EMPTY) {
        u32 messageId;

        if (plate->entry == PARTY_LIST_ENTRY_ABLE) {
            messageId = PartyList_Text_NotEntered;
        } else if (plate->entry == PARTY_LIST_ENTRY_UNABLE) {
            messageId = PartyList_Text_Banned;
        } else {
            messageId = plate->entry + PartyList_Text_First;
        }
        PokemonList_PrintString(work, plate->window, messageId, 46, 31, 0x440);
        CellActor_SetVisible(plate->hpBar, FALSE);
    } else if (showLearn == TRUE) {
        u32 messageId;

        switch (PokemonList_CheckLearnMove(work, plate->pkm, plate->index)) {
        case PARTY_LIST_LEARN_EMPTY_SLOT:
        case PARTY_LIST_LEARN_REPLACE_MOVE:
            messageId = PartyList_Text_Able;
            break;
        case PARTY_LIST_LEARN_UNABLE:
            messageId = PartyList_Text_Unable;
            break;
        case PARTY_LIST_LEARN_KNOWN:
            messageId = PartyList_Text_Learned_2;
            break;
        }
        PokemonList_PrintString(work, plate->window, messageId, 29, 31, 0x440);
        CellActor_SetVisible(plate->hpBar, FALSE);
    } else if (work->param->mode == PARTY_LIST_MODE_EVOLUTION_ITEM) {
        u32 messageId = PokemonList_CanEvolveWithItem(work, plate->pkm, work->param->item) == FALSE
                            ? PartyList_Text_Unable_2
                            : PartyList_Text_Able_2;

        PokemonList_PrintString(work, plate->window, messageId, 46, 31, 0x440);
        CellActor_SetVisible(plate->hpBar, FALSE);
    } else if (work->wasMusicalMode == TRUE) {
        u32 messageId = MusicalSystem_CanJoin(plate->pkm) == TRUE ? PartyList_Text_Able_3 : PartyList_Text_Banned_2;

        PokemonList_PrintString(work, plate->window, messageId, 46, 31, 0x440);
    } else {
        WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);

        WordSetNumber(wordSet, 0, PokemonParty_GetParam(plate->pkm, PKM_PARAM_MAX_HP, NULL), 3, 0, TRUE);
        if (numbersOnly == FALSE) {
            PokemonList_PrintWordSetStringSmall(work, plate->window, wordSet, PartyList_Text_Empty_2, 91, 35, 0x440);
        } else {
            PokemonList_DrawWordSetStringSmall(work, plate->window, wordSet, PartyList_Text_Empty_2, 91, 35, 0x440);
        }
        GFL_WordSetSystemFree(wordSet);
        wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
        WordSetNumber(wordSet, 0, plate->hp, 3, 1, TRUE);
        if (numbersOnly == FALSE) {
            PokemonList_PrintWordSetStringSmall(work, plate->window, wordSet, PartyList_Text_Empty_3, 57, 35, 0x440);
        } else {
            PokemonList_DrawWordSetStringSmall(work, plate->window, wordSet, PartyList_Text_Empty_3, 57, 35, 0x440);
        }
        GFL_WordSetSystemFree(wordSet);
        if (numbersOnly == FALSE) {
            PokemonList_PrintStringSmall(work, plate->window, PartyList_Text_Empty_4, 82, 35, 0x440);
        } else {
            PokemonList_DrawStringSmall(work, plate->window, PartyList_Text_Empty_4, 82, 35, 0x440);
        }
    }
    item = PokemonParty_GetParam(plate->pkm, PKM_PARAM_ITEM, NULL);
    if (item != 0) {
        CellActor_SetVisible(plate->itemIcon, TRUE);
        if (PML_ItemIsMail(item) == TRUE) {
            CellActor_SetSequence(plate->itemIcon, PARTY_LIST_HELD_ITEM_ANIM_MAIL);
        } else {
            CellActor_SetSequence(plate->itemIcon, PARTY_LIST_HELD_ITEM_ANIM_ITEM);
        }
    } else {
        CellActor_SetVisible(plate->itemIcon, FALSE);
    }
    {
        u32 color = PokemonListPlate_GetHpColor(plate);
        u16 sequence = PARTY_LIST_PARTY_ICON_ANIM_DEFAULT;

        if (color == HP_GAUGE_COLOR_NONE) {
            sequence = PARTY_LIST_PARTY_ICON_ANIM_FAINTED;
        } else if (GetStatusCond(plate->pkm) != CONDITION_NONE) {
            sequence = PARTY_LIST_PARTY_ICON_ANIM_STATUS;
        } else if (color == HP_GAUGE_COLOR_RED) {
            sequence = PARTY_LIST_PARTY_ICON_ANIM_HP_RED;
        } else if (color == HP_GAUGE_COLOR_YELLOW) {
            sequence = PARTY_LIST_PARTY_ICON_ANIM_HP_YELLOW;
        } else if (color == HP_GAUGE_COLOR_GREEN) {
            sequence = PARTY_LIST_PARTY_ICON_ANIM_HP_GREEN;
        }
        CellActor_SetSequence(plate->icon, sequence);
    }
    plate->nameDirty = TRUE;
}

static void PokemonListPlate_DrawHpBar(PokemonListWork *work, PokemonListPlate *plate) {
    if (PokemonList_IsBattle(work) == FALSE && work->param->mode != PARTY_LIST_MODE_TEACH_TM) {
        u8 color = PokemonListPlate_GetHpColor(plate);
        u8 width = HPGauge_GetFill(plate->hp, PokemonParty_GetParam(plate->pkm, PKM_PARAM_MAX_HP, NULL), 48);
        GFLBitmap *bitmap = BmpWindow_GetBitmap(plate->window);
        u8 topColor;
        u8 bottomColor;

        if (color == HP_GAUGE_COLOR_RED || color == HP_GAUGE_COLOR_NONE) {
            topColor = 14;
            bottomColor = 15;
        } else if (color == HP_GAUGE_COLOR_YELLOW) {
            topColor = 12;
            bottomColor = 13;
        } else {
            topColor = 10;
            bottomColor = 11;
        }
        GFL_BitmapFillArea(bitmap, 61, 27, width, 1, topColor);
        GFL_BitmapFillArea(bitmap, 61, 28, width, 1, bottomColor);
        CellActor_SetVisible(plate->hpBar, TRUE);
    }
}

static void PokemonListPlate_DrawEgg(PokemonListWork *work, PokemonListPlate *plate) {
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    StringBuf *name = GFL_MessageDataLoadStringBufferNew(g_PMLSpeciesNamesResident, SPECIES_EGG);

    GFL_WordSetSetStringBuffer(wordSet, 0, name, 0, 1, 2);
    PokemonList_PrintWordSetString(work, plate->window, wordSet, PartyList_Text_Empty, 41, 9, 0x440);
    GFL_StringBufFree(name);
    GFL_WordSetSystemFree(wordSet);
    CellActor_SetVisible(plate->hpBar, FALSE);
    CellActor_SetSequence(plate->icon, PARTY_LIST_PARTY_ICON_ANIM_DEFAULT);
    plate->nameDirty = TRUE;
}

void PokemonListPlate_SetSelected(PokemonListWork *work, PokemonListPlate *plate, BOOL selected) {
    if (selected == TRUE) {
        CellActorPosition pos;

        if (work->state == PARTY_LIST_STATE_SELECT_SWAP || work->state == PARTY_LIST_STATE_SELECT_HP_SHARE ||
            work->state == PARTY_LIST_STATE_SELECT_FUSION) {
            PokemonListPlate_SetPalette(work, plate, PARTY_LIST_PLATE_PALETTE_MARKED_SELECTED);
        } else if (PokemonList_IsBattle(work) == TRUE && plate->entry < PARTY_LIST_ENTRY_ABLE) {
            PokemonListPlate_SetPalette(work, plate, PARTY_LIST_PLATE_PALETTE_MARKED_SELECTED);
        } else {
            PokemonListPlate_SetPalette(work, plate, PARTY_LIST_PLATE_PALETTE_SELECTED);
        }
        CellActor_SetSequence(plate->ball, PARTY_BALL_ANIM_SELECTED);
        PokemonListPlate_GetIconPosition(plate, 26, 19, &pos);
        CellActor_SetSurfacePosition(plate->icon, &pos, 0);
        plate->bounceTimer = 0;
    } else {
        CellActorPosition pos;

        if ((work->state == PARTY_LIST_STATE_SELECT_SWAP && work->selectPosition == plate->index) ||
            (work->state == PARTY_LIST_STATE_SELECT_FUSION && work->selectPosition == plate->index) ||
            (work->state == PARTY_LIST_STATE_SELECT_HP_SHARE && work->selectPosition2 == plate->index)) {
            PokemonListPlate_SetPalette(work, plate, PARTY_LIST_PLATE_PALETTE_MARKED);
        } else if (PokemonList_IsBattle(work) == TRUE && plate->entry < PARTY_LIST_ENTRY_ABLE) {
            PokemonListPlate_SetPalette(work, plate, PARTY_LIST_PLATE_PALETTE_MARKED);
        } else {
            PokemonListPlate_SetPalette(work, plate, PARTY_LIST_PLATE_PALETTE_NORMAL);
        }
        CellActor_SetSequence(plate->ball, PARTY_BALL_ANIM_NORMAL);
        PokemonListPlate_GetIconPosition(plate, 24, 16, &pos);
        CellActor_SetSurfacePosition(plate->icon, &pos, 0);
    }
    plate->selected = selected;
}

// The palette of a plate: the fainted ones' palette follows each of 3 and 6
void PokemonListPlate_SetPalette(PokemonListWork *work, PokemonListPlate *plate, u32 palette) {
    if (palette == PARTY_LIST_PLATE_PALETTE_NORMAL && PokemonListPlate_GetHpColor(plate) == HP_GAUGE_COLOR_NONE) {
        GFL_BGSystemSetScriptPaletteNumber(2, sPlatePosition[plate->index][0] + 16, sPlatePosition[plate->index][1], 16,
                                           6, PARTY_LIST_PLATE_PALETTE_FAINTED);
    } else if (palette == PARTY_LIST_PLATE_PALETTE_SELECTED &&
               PokemonListPlate_GetHpColor(plate) == HP_GAUGE_COLOR_NONE) {
        GFL_BGSystemSetScriptPaletteNumber(2, sPlatePosition[plate->index][0] + 16, sPlatePosition[plate->index][1], 16,
                                           6, PARTY_LIST_PLATE_PALETTE_SELECTED_FAINTED);
    } else {
        GFL_BGSystemSetScriptPaletteNumber(2, sPlatePosition[plate->index][0] + 16, sPlatePosition[plate->index][1], 16,
                                           6, palette);
    }
    GFL_BGSystemQueueScriptLoad(2);
}

// Draws the plate offset by a step of its slide, to the left for the left column and to the right for the right
void PokemonListPlate_DrawSlid(PokemonListWork *work, PokemonListPlate *plate, int step) {
    u8 x = sPlatePosition[plate->index][0];
    u8 y = sPlatePosition[plate->index][1];
    CellActorPosition pos;

    if (plate->index % 2 == 0) {
        step = -step;
    }
    BmpWindow_SetPositionX(plate->window, step + (x + 16));
    pos.x = -(x + step) * 8;
    pos.y = -y * 8;
    CellActorRenderer_SetSurfacePosition(plate->renderer, 0, &pos);
    GFL_BGSystemLoadScriptArea(2, x + 16 + step, y, 16, 6, work->plateScreen->rawData,
                               sPlateScreenPosition[plate->index != 0 ? 1 : 0][0],
                               sPlateScreenPosition[plate->index != 0 ? 1 : 0][1], 32, 32);
    GFL_BGSystemSetScriptPaletteNumber(2, x + 16 + step, y, 16, 6, PARTY_LIST_PLATE_PALETTE_MARKED);
    BmpWindow_FlushMap(plate->window);
    GFL_BGSystemQueueScriptLoad(1);
    GFL_BGSystemQueueScriptLoad(2);
}

// Clears where the plate is drawn at a step of its slide
void PokemonListPlate_ClearSlid(PokemonListWork *work, PokemonListPlate *plate, int step) {
    u8 x = sPlatePosition[plate->index][0];
    u8 y = sPlatePosition[plate->index][1];
    u32 left;

    if (plate->index % 2 == 0) {
        step = -step;
    }
    left = x + 16 + step;
    GFL_BGSystemFillScriptArea(2, 0, left, y, 16, 6, PARTY_LIST_PLATE_PALETTE_MARKED);
    GFL_BGSystemFillScriptArea(1, 0, left, y, 16, 6, PARTY_LIST_PLATE_PALETTE_MARKED);
}

// Shows another Pokémon on the plate, as swapping two does
void PokemonListPlate_SetPkm(PokemonListWork *work, PokemonListPlate *plate, PartyPkm *pkm, int step) {
    u8 x = sPlatePosition[plate->index][0];
    u8 y = sPlatePosition[plate->index][1];
    CellActorPosition origin;
    CellActorPosition pos;

    if (plate->index % 2 == 0) {
        step = -step;
    }
    plate->pkm = pkm;
    plate->nameDirty = FALSE;
    plate->isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    plate->hp = PokemonParty_GetParam(plate->pkm, PKM_PARAM_HP, NULL);
    plate->targetHp = plate->hp;
    CellActor_Delete(plate->icon);
    CellActorSystem_FreeChars(plate->iconChars);
    GFL_BitmapFill(BmpWindow_GetBitmap(plate->window), 0);
    CellActor_SetVisible(plate->itemIcon, FALSE);
    CellActor_SetVisible(plate->statusIcon, FALSE);
    origin.x = 0;
    origin.y = 0;
    CellActorRenderer_SetSurfacePosition(plate->renderer, 0, &origin);
    PokemonListPlate_CreateIcon(work, plate);
    pos.x = -(x + step) * 8;
    pos.y = -y * 8;
    CellActorRenderer_SetSurfacePosition(plate->renderer, 0, &pos);
    PokemonListPlate_Draw(work, plate, FALSE);
}

void PokemonListPlate_Redraw(PokemonListWork *work, PokemonListPlate *plate) {
    GFL_BitmapFill(BmpWindow_GetBitmap(plate->window), 0);
    PokemonListPlate_Draw(work, plate, FALSE);
}

static void PokemonListPlate_RedrawNumbers(PokemonListWork *work, PokemonListPlate *plate) {
    GFL_BitmapFillArea(BmpWindow_GetBitmap(plate->window), 0, 26, 128, 22, 0);
    PokemonListPlate_Draw(work, plate, TRUE);
}

// Starts moving the HP shown toward the Pokémon's HP, by a hundredth of the change each frame
void PokemonListPlate_StartHpChange(PokemonListWork *work, PokemonListPlate *plate) {
    plate->targetHp = PokemonParty_GetParam(plate->pkm, PKM_PARAM_HP, NULL);
    work->hpStep = (plate->targetHp - plate->hp) / 100;
    if (plate->targetHp > plate->hp) {
        work->hpStep++;
    } else {
        work->hpStep--;
    }
}

// Moves the HP shown, and returns TRUE once it is the Pokémon's
BOOL PokemonListPlate_UpdateHpChange(PokemonListWork *work, PokemonListPlate *plate) {
    if (plate->hp < plate->targetHp) {
        if (plate->hp == 0) {
            PokemonListPlate_SetPalette(work, plate, PARTY_LIST_PLATE_PALETTE_SELECTED);
        }
        if (plate->hp + work->hpStep > plate->targetHp) {
            plate->hp = plate->targetHp;
        } else {
            plate->hp += work->hpStep;
        }
        PokemonListPlate_RedrawNumbers(work, plate);
        return FALSE;
    }
    if (plate->hp > plate->targetHp) {
        if (plate->hp + work->hpStep < plate->targetHp) {
            plate->hp = plate->targetHp;
        } else {
            plate->hp += work->hpStep;
        }
        PokemonListPlate_RedrawNumbers(work, plate);
        return FALSE;
    }
    return TRUE;
}

BOOL PokemonListPlate_IsValid(PokemonListWork *work, PokemonListPlate *plate) {
    if (plate->isEmpty == TRUE) {
        return FALSE;
    }
    return TRUE;
}

// Where the cursor is shown on the plate
void PokemonListPlate_GetCursorPosition(PokemonListWork *work, PokemonListPlate *plate, CellActorPosition *pos) {
    pos->x = (sPlatePosition[plate->index][0] + 8) * 8;
    pos->y = (sPlatePosition[plate->index][1] + 3) * 8;
}

void PokemonListPlate_GetTouchRect(PokemonListWork *work, PokemonListPlate *plate, TouchRect *rect) {
    rect->left = sPlatePosition[plate->index][0] * 8;
    rect->top = sPlatePosition[plate->index][1] * 8;
    rect->right = (sPlatePosition[plate->index][0] + 16) * 8;
    rect->bottom = (sPlatePosition[plate->index][1] + 6) * 8;
}

int PokemonListPlate_GetEntry(PokemonListPlate *plate) {
    return plate->entry;
}

void PokemonListPlate_SetEntry(PokemonListWork *work, PokemonListPlate *plate, int entry) {
    if (plate->entry != entry) {
        if (entry < PARTY_LIST_ENTRY_ABLE) {
            plate->entry = entry;
        } else {
            PokemonListPlate_UpdateEntry(work, plate);
        }
        PokemonListPlate_Redraw(work, plate);
    }
}

u16 PokemonListPlate_GetHp(PokemonListWork *work, PokemonListPlate *plate) {
    return plate->hp;
}

BOOL PokemonListPlate_IsEgg(PokemonListWork *work, PokemonListPlate *plate) {
    return plate->isEgg;
}

static void PokemonListPlate_UpdateEntry(PokemonListWork *work, PokemonListPlate *plate) {
    if (PokemonList_IsBattle(work) == FALSE) {
        plate->entry = PARTY_LIST_ENTRY_EMPTY;
    } else if (PokemonRegulation_CheckPokemonExtraRule(work->param->regulation, work->param->extraRule, plate->pkm) ==
               0) {
        plate->entry = PARTY_LIST_ENTRY_ABLE;
    } else {
        plate->entry = PARTY_LIST_ENTRY_UNABLE;
    }
}

// Whether the Pokémon can join the battle's order: 0 if it can, 1 if the regulation bars it, 2 for a species and 3
// for an item already in the order, and 4 for a full order
u32 PokemonListPlate_CheckEntry(PokemonListWork *work, PokemonListPlate *plate) {
    u32 species;
    u32 item;
    u8 i;
    Regulation *regulation;

    if (plate->entry != PARTY_LIST_ENTRY_ABLE) {
        return PARTY_LIST_ENTRY_CHECK_REGULATION;
    }
    species = PokemonParty_GetParam(plate->pkm, PKM_PARAM_SPECIES, NULL);
    item = PokemonParty_GetParam(plate->pkm, PKM_PARAM_ITEM, NULL);
    regulation = work->param->regulation;
    for (i = 0; i < 6; i++) {
        u8 picked = work->param->picked[i];

        if (picked >= 1) {
            PartyPkm *other = work->plates[picked - 1]->pkm;
            u32 otherSpecies = PokemonParty_GetParam(other, PKM_PARAM_SPECIES, NULL);
            u32 otherItem = PokemonParty_GetParam(other, PKM_PARAM_ITEM, NULL);

            if (species == otherSpecies && regulation->allowSameSpecies == 0) {
                return PARTY_LIST_ENTRY_CHECK_SAME_SPECIES;
            }
            if (item == otherItem && item != 0 && regulation->allowSameItem == 0) {
                return PARTY_LIST_ENTRY_CHECK_SAME_ITEM;
            }
        }
    }
    if (work->enteredCount == regulation->maxCount) {
        return PARTY_LIST_ENTRY_CHECK_FULL;
    }
    return PARTY_LIST_ENTRY_CHECK_ALLOWED;
}

static u8 PokemonListPlate_GetHpColor(PokemonListPlate *plate) {
    return HPGauge_GetColor(plate->hp, PokemonParty_GetParam(plate->pkm, PKM_PARAM_MAX_HP, NULL));
}

// Where the icon goes for a point of the plate
static void PokemonListPlate_GetIconPosition(PokemonListPlate *plate, int x, int y, CellActorPosition *pos) {
    CellActorPosition surfacePosition;

    CellActorRenderer_GetSurfacePosition(plate->renderer, 0, &surfacePosition);
    pos->x = x - surfacePosition.x;
    pos->y = y - surfacePosition.y;
}
