// The ROM names this file box_savedata.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_save_control.h"
#include "text/system/box.h"

// The PC boxes: the main block with the open box, the names, the wallpapers and how many boxes are open, and one
// block per box of 30 Pokémon. The name is the ROM's string, and trayNumber, pos, BOX_MAX_TRAY, BOX_MAX_POSITION and
// BOXDAT_TRAYNUM_CURRENT are the names its assertions keep. Blocks 0 (main) and 1 to 24 (the boxes).

// Boxes open at the start, and how many more each unlock opens
#define BOX_START_TRAY 8
#define BOX_UNLOCK_TRAY 8
#define BOX_WALLPAPER_NORMAL_COUNT 16

struct BoxMainSave {
    u32 currentTray;
    u16 names[BOX_MAX_TRAY][BOX_NAME_LENGTH];
    u8 wallpapers[BOX_MAX_TRAY];
    u8 flags;
    u8 trayCount;
    u8 padding3DE[2];
};

struct BoxSaveAccessor {
    SaveControl *save;
};

static void BoxMainSave_Init(BoxMainSave *main);
static BoxMainSave *BoxSaveAccessor_GetMainSave(BoxSaveAccessor *boxes);
static u32 howManyNormalPokesAreInBox(BoxSaveAccessor *boxes, u32 trayNumber);

void BoxMainSave_InitBlock(BoxMainSave *main) {
    BoxMainSave_Init(main);
}

u32 BoxMainSave_GetBlockSize(void) {
    return sizeof(BoxMainSave);
}

static void BoxMainSave_Init(BoxMainSave *main) {
    u32 i;
    u32 wallpaper;
    MessageData *messageData;

    for (i = 0, wallpaper = 0; i < BOX_MAX_TRAY; i++) {
        main->wallpapers[i] = wallpaper;
        wallpaper++;
        if (wallpaper >= BOX_WALLPAPER_NORMAL_COUNT) {
            wallpaper = 0;
        }
    }
    main->flags = 0;
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BOX, HEAPID_USER);
    if (messageData != NULL) {
        for (i = 0; i < BOX_MAX_TRAY; i++) {
            GFL_MessageDataLoadRawString(messageData, Box_Text_Box1 + i, main->names[i], BOX_NAME_LENGTH);
        }
        GFL_MessageDataFree(messageData);
    }
    main->currentTray = 0;
    main->trayCount = BOX_START_TRAY;
}

static BoxMainSave *BoxSaveAccessor_GetMainSave(BoxSaveAccessor *boxes) {
    return SaveControl_GetBlockPtr(boxes->save, SAVE_BLOCK_BOX_MAIN);
}

BOOL BoxSaveAccessor_InsertPkm(BoxSaveAccessor *boxes, BoxPkm *pkm) {
    u32 trayNumber;
    u32 trayCount;
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);

    trayNumber = main->currentTray;
    do {
        if (BoxSaveAccessor_InsertPkmCore(boxes, trayNumber, pkm)) {
            return TRUE;
        }
        trayNumber++;
        trayCount = main->trayCount;
        if (trayNumber >= trayCount) {
            trayNumber = 0;
        }
    } while (trayNumber != main->currentTray);
    // Every open box is full: open more and put it in the first of them
    if (trayCount != BOX_MAX_TRAY) {
        main->trayCount += BOX_UNLOCK_TRAY;
        BoxSaveAccessor_InsertPkmCore(boxes, trayCount, pkm);
        return TRUE;
    }
    return FALSE;
}

BOOL BoxSaveAccessor_InsertPkmCore(BoxSaveAccessor *boxes, u32 trayNumber, BoxPkm *pkm) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);
    u32 pos;
    BoxTraySave *tray;

    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    } else if (trayNumber >= main->trayCount) {
        GFL_ASSERT(0);
    }
    for (pos = 0; pos < BOX_MAX_POSITION; pos++) {
        tray = BoxSaveAccessor_GetBox(boxes, trayNumber);
        if (PML_PkmGetParam(&tray->pkm[pos], PKM_PARAM_SPECIES, NULL) == 0) {
            tray->pkm[pos] = *pkm;
            PML_PkmPPRecover(&tray->pkm[pos]);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL BoxSaveAccessor_SetPkm(BoxSaveAccessor *boxes, u32 trayNumber, u32 pos, BoxPkm *pkm) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);
    BoxTraySave *tray;

    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    }
    if (trayNumber < main->trayCount && pos < BOX_MAX_POSITION) {
        tray = BoxSaveAccessor_GetBox(boxes, trayNumber);
        tray->pkm[pos] = *pkm;
        PML_PkmPPRecover(&tray->pkm[pos]);
        return TRUE;
    }
    GFL_ASSERT(0);
    return FALSE;
}

void BoxSaveAccessor_SwapPkms(BoxSaveAccessor *boxes, u32 trayNumber1, u32 position1, u32 trayNumber2, u32 pos2) {
    BoxTraySave *tray1 = BoxSaveAccessor_GetBox(boxes, trayNumber1);
    BoxTraySave *tray2 = BoxSaveAccessor_GetBox(boxes, trayNumber2);
    BoxPkm pkm = tray1->pkm[position1];

    tray1->pkm[position1] = tray2->pkm[pos2];
    tray2->pkm[pos2] = pkm;
}

void BoxSaveAccessor_ClearPkm(BoxSaveAccessor *boxes, u32 trayNumber, u32 pos) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);
    BoxTraySave *tray;

    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    }
    if (pos < BOX_MAX_POSITION && trayNumber < BOX_MAX_TRAY) {
        tray = BoxSaveAccessor_GetBox(boxes, trayNumber);
        PML_PkmInit(&tray->pkm[pos]);
    }
}

u32 BoxSaveAccessor_GetLastOpenedBox(BoxSaveAccessor *boxes) {
    return BoxSaveAccessor_GetMainSave(boxes)->currentTray;
}

u8 BoxSaveAccessor_GetAvailableBoxCount(BoxSaveAccessor *boxes) {
    return BoxSaveAccessor_GetMainSave(boxes)->trayCount;
}

u8 BoxSaveAccessor_UnlockMoreBoxes(BoxSaveAccessor *boxes) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);

    if (main->trayCount != BOX_MAX_TRAY) {
        main->trayCount += BOX_UNLOCK_TRAY;
    }
    return main->trayCount;
}

BOOL BoxSaveAccessor_GetNextFreeBoxSlot(BoxSaveAccessor *boxes, int *trayNumber, int *pos) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);
    int tray;
    int i;
    int trayCount;
    BoxTraySave *trayData;

    if (*trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        *trayNumber = main->currentTray;
    }
    tray = *trayNumber;
    i = *pos;
    while (TRUE) {
        trayData = BoxSaveAccessor_GetBox(boxes, tray);
        for (; i < BOX_MAX_POSITION; i++) {
            if (PML_PkmGetParam(&trayData->pkm[i], PKM_PARAM_SPECIES_VALID, NULL) == 0) {
                *trayNumber = tray;
                *pos = i;
                return TRUE;
            }
        }
        tray++;
        trayCount = main->trayCount;
        if (tray >= trayCount) {
            tray = 0;
        }
        if (tray == *trayNumber) {
            break;
        }
        i = 0;
    }
    // Every open box is full: open more
    if (trayCount != BOX_MAX_TRAY) {
        *trayNumber = trayCount;
        *pos = 0;
        main->trayCount += BOX_UNLOCK_TRAY;
        return TRUE;
    }
    return FALSE;
}

u32 BoxSaveAccessor_CountEmptySlots(BoxSaveAccessor *boxes) {
    int trayNumber;
    int pos;
    u32 count = 0;
    BoxTraySave *tray;

    for (trayNumber = 0; trayNumber < BOX_MAX_TRAY; trayNumber++) {
        tray = BoxSaveAccessor_GetBox(boxes, trayNumber);
        for (pos = 0; pos < BOX_MAX_POSITION; pos++) {
            if (PML_PkmGetParam(&tray->pkm[pos], PKM_PARAM_SPECIES_VALID, NULL) == 0) {
                count++;
            }
        }
    }
    return count;
}

u32 countEmptySlotsInBox(BoxSaveAccessor *boxes, u32 trayNumber) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);
    int pos;
    u32 count;
    BoxTraySave *tray;

    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for trayNumber (trayNum)
    if (!(trayNumber < BOX_MAX_TRAY)) {
        GFL_DebugAssertFail("", 0, "trayNum < BOX_MAX_TRAY");
    }
    count = 0;
    tray = BoxSaveAccessor_GetBox(boxes, trayNumber);
    for (pos = 0; pos < BOX_MAX_POSITION; pos++) {
        if (PML_PkmGetParam(&tray->pkm[pos], PKM_PARAM_SPECIES_VALID, NULL) == 0) {
            count++;
        }
    }
    return count;
}

void saveLastOpenedBoxIdx(BoxSaveAccessor *boxes, u32 trayNumber) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);

    if (trayNumber < BOX_MAX_TRAY) {
        main->currentTray = trayNumber;
    }
}

u32 getBoxNumberFromIdx(BoxSaveAccessor *boxes, u32 trayNumber) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);

    if (trayNumber < BOX_MAX_TRAY) {
        return main->wallpapers[trayNumber];
    }
    return 0;
}

void BoxSaveAccessor_SetWallpaper(BoxSaveAccessor *boxes, u32 trayNumber, u32 wallpaper) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);

    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    }
    if (trayNumber < BOX_MAX_TRAY) {
        main->wallpapers[trayNumber] = wallpaper;
    }
}

void loadBoxNameToStringBuffer(BoxSaveAccessor *boxes, u32 trayNumber, StringBuf *str) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);

    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    }
    if (trayNumber < BOX_MAX_TRAY) {
        GFL_StringBufLoadString(str, main->names[trayNumber]);
    } else {
        GFL_ASSERT(0);
    }
}

void getBoxNameFromStringBuffer(BoxSaveAccessor *boxes, u32 trayNumber, StringBuf *name) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);

    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    }
    if (trayNumber < BOX_MAX_TRAY) {
        GFL_StringBufStoreString(name, main->names[trayNumber], BOX_NAME_LENGTH);
    }
}

u32 howManyPokesInGeneralAreInBox(BoxSaveAccessor *boxes, u32 trayNumber) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);
    int pos;
    u32 count;
    BoxTraySave *tray;

    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    }
    if (trayNumber < BOX_MAX_TRAY) {
        count = 0;
        tray = BoxSaveAccessor_GetBox(boxes, trayNumber);
        for (pos = 0; pos < BOX_MAX_POSITION; pos++) {
            if (PML_PkmGetParam(&tray->pkm[pos], PKM_PARAM_SPECIES_VALID, NULL)) {
                count++;
            }
        }
        return count;
    }
    GFL_ASSERT(0);
    return 0;
}

// How many Pokémon of a box are not eggs
static u32 howManyNormalPokesAreInBox(BoxSaveAccessor *boxes, u32 trayNumber) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);
    int pos;
    u32 count;
    BoxTraySave *tray;

    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    }
    if (trayNumber < BOX_MAX_TRAY) {
        count = 0;
        tray = BoxSaveAccessor_GetBox(boxes, trayNumber);
        for (pos = 0; pos < BOX_MAX_POSITION; pos++) {
            if (PML_PkmGetParam(&tray->pkm[pos], PKM_PARAM_SPECIES_VALID, NULL) &&
                PML_PkmGetParam(&tray->pkm[pos], PKM_PARAM_IS_EGG, NULL) == 0) {
                count++;
            }
        }
        return count;
    }
    GFL_ASSERT(0);
    return 0;
}

u32 howManyTotalPokesAreInBoxes(BoxSaveAccessor *boxes) {
    u32 count;
    u32 trayNumber;

    for (trayNumber = 0, count = 0; trayNumber < BOX_MAX_TRAY; trayNumber++) {
        count += howManyPokesInGeneralAreInBox(boxes, trayNumber);
    }
    return count;
}

u32 howManyNormalPokesAreInAllBoxes(BoxSaveAccessor *boxes) {
    u32 count;
    u32 trayNumber;

    for (trayNumber = 0, count = 0; trayNumber < BOX_MAX_TRAY; trayNumber++) {
        count += howManyNormalPokesAreInBox(boxes, trayNumber);
    }
    return count;
}

u32 BoxSaveAccessor_GetPkmParam(BoxSaveAccessor *boxes, u32 trayNumber, u32 pos, u32 param, void *buffer) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);
    BoxTraySave *tray;

    // clang-format off
    // GFL_ASSERT written out: the game prints the names this code had before, for trayNumber (trayNum)
    if (!((trayNumber<BOX_MAX_TRAY)||(trayNumber == BOXDAT_TRAYNUM_CURRENT))) {
        GFL_DebugAssertFail("", 0, "(trayNum<BOX_MAX_TRAY)||(trayNum == BOXDAT_TRAYNUM_CURRENT)");
    }
    // clang-format on
    // clang-format off
    // GFL_ASSERT written out: the game prints the names this code had before, for BOX_MAX_POSITION (BOX_MAX_POS)
    if (!(pos<BOX_MAX_POSITION)) {
        GFL_DebugAssertFail("", 0, "pos<BOX_MAX_POS");
    }
    // clang-format on
    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    }
    tray = BoxSaveAccessor_GetBox(boxes, trayNumber);
    return PML_PkmGetParam(&tray->pkm[pos], param, buffer);
}

BoxPkm *BoxSaveAccessor_GetPkm(BoxSaveAccessor *boxes, u32 trayNumber, u32 pos) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);
    BoxTraySave *tray;

    // clang-format off
    // GFL_ASSERT written out: the game prints the names this code had before, for trayNumber (trayNum)
    if (!(((trayNumber<BOX_MAX_TRAY)||(trayNumber == BOXDAT_TRAYNUM_CURRENT)))) {
        GFL_DebugAssertFail("", 0, "((trayNum<BOX_MAX_TRAY)||(trayNum == BOXDAT_TRAYNUM_CURRENT))");
    }
    // clang-format on
    // clang-format off
    // GFL_ASSERT written out: the game prints the names this code had before, for BOX_MAX_POSITION (BOX_MAX_POS)
    if (!((pos<BOX_MAX_POSITION))) {
        GFL_DebugAssertFail("", 0, "(pos<BOX_MAX_POS)");
    }
    // clang-format on
    if (trayNumber == BOXDAT_TRAYNUM_CURRENT) {
        trayNumber = main->currentTray;
    }
    tray = BoxSaveAccessor_GetBox(boxes, trayNumber);
    return &tray->pkm[pos];
}

BoxPkm *copyBoxedPkmToBuf(BoxSaveAccessor *boxes, u32 trayNumber, u32 pos, HeapID heapId) {
    BoxPkm *pkm = GFL_HeapAllocate(heapId, sizeof(BoxPkm), FALSE, "box_savedata.c", 891);

    MI_CpuCopy8(BoxSaveAccessor_GetPkm(boxes, trayNumber, pos), pkm, sizeof(BoxPkm));
    return pkm;
}

void BoxSaveAccessor_FreePkmCopy(BoxPkm *pkm) {
    GFL_HeapFree(pkm);
}

void BoxSaveAccessor_SetFlags(BoxSaveAccessor *boxes, u32 flags) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);

    main->flags |= flags;
}

BOOL BoxSaveAccessor_CheckFlags(BoxSaveAccessor *boxes, u32 flags) {
    BoxMainSave *main = BoxSaveAccessor_GetMainSave(boxes);

    if (main->flags & flags) {
        return TRUE;
    }
    return FALSE;
}

u32 getSizeofPokemonBox(void) {
    return sizeof(BoxPkm) * BOX_MAX_POSITION;
}

BoxSaveAccessor *BoxSaveAccessor_Create(HeapID heapId, SaveControl *save) {
    BoxSaveAccessor *boxes = GFL_HeapAllocate(heapId, sizeof(BoxSaveAccessor), FALSE, "box_savedata.c", 972);

    boxes->save = save;
    return boxes;
}

void BoxSaveAccessor_Free(BoxSaveAccessor *boxes) {
    GFL_HeapFree(boxes);
}

void initFullBox(void *tray) {
    u32 pos;

    for (pos = 0; pos < BOX_MAX_POSITION; pos++) {
        PML_PkmInit(&((BoxTraySave *)tray)->pkm[pos]);
    }
}

u32 getSizeofBox(void) {
    return sizeof(BoxTraySave);
}

BoxTraySave *BoxSaveAccessor_GetBox(BoxSaveAccessor *boxes, u32 trayNumber) {
    return SaveControl_GetBlockPtr(boxes->save, SAVE_BLOCK_BOX_TRAY + trayNumber);
}
