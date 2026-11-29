#include "types.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_main.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_hall_of_fame.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The Hall of Fame PC's set-up: the display, the palette fade of the Pokémon, the text and the teams. The ROM doesn't
// name this file; the name is a guess, after box2_main.c

static void HallOfFamePCMain_VBlank(TCB *tcb, void *data);

static const BGSystemVRAMConfig sHallOfFamePCMainVramBanks = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

void HallOfFamePCMain_InitVBlank(HallOfFamePCWork *work) {
    work->vblankTask = GFL_VBlankTCBAdd(HallOfFamePCMain_VBlank, work, 0);
}

void HallOfFamePCMain_ExitVBlank(HallOfFamePCWork *work) {
    GFL_TCBRemove(work->vblankTask);
}

static void HallOfFamePCMain_VBlank(TCB *tcb, void *data) {
    HallOfFamePCWork *work = data;

    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    PaletteFade_Transfer(work->paletteFade);
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

void HallOfFamePCMain_InitVram(void) {
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sHallOfFamePCMainVramBanks);
}

const BGSystemVRAMConfig *HallOfFamePCMain_GetVramBanks(void) {
    return &sHallOfFamePCMainVramBanks;
}

void HallOfFamePCMain_InitBg(void) {
    GFL_BGSystemCreate(HEAPID_HALL_OF_FAME_PC);

    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
        GFL_BGSystemSetLCDConfig(&config);
    }

    // The touch screen, which the main engine drives
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x1000,
            0,
            BGRES_512x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xd800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
    }

    // The top screen
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
    }

    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1, TRUE);
}

void HallOfFamePCMain_ExitBg(void) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemFree();
}

void HallOfFamePCMain_LoadBgGraphic(void) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_HALL_OF_FAME_PC, HEAPID_TAIL(HEAPID_HALL_OF_FAME_PC));

    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_MAIN_BG, 0, 0x80, HEAPID_HALL_OF_FAME_PC);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, PALTYPE_SUB_BG, 0, 0x40, HEAPID_HALL_OF_FAME_PC);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 0, 0, 0, TRUE, HEAPID_HALL_OF_FAME_PC);
    GFL_BGSystemLoadArcNCGRStatic(arc, 5, 4, 0, 0, TRUE, HEAPID_HALL_OF_FAME_PC);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 2, 0, 0, 0, TRUE, HEAPID_HALL_OF_FAME_PC);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 3, 1, 0, 0, TRUE, HEAPID_HALL_OF_FAME_PC);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 2, 0, 0, TRUE, HEAPID_HALL_OF_FAME_PC);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 7, 4, 0, 0, TRUE, HEAPID_HALL_OF_FAME_PC);
    GFL_ArcToolFree(arc);

    // The title's window takes the bottom rows of the background's screen
    GFL_BGSystemLoadScriptAreaAll(3, (u16 *)GFL_BGSystemIsScriptHeapExists(0) + 21 * 32, 0, 21, 32, 3);

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 15 * 0x20, 0x20, HEAPID_HALL_OF_FAME_PC);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 15 * 0x20, 0x20, HEAPID_HALL_OF_FAME_PC);
}

void HallOfFamePCMain_InitPaletteFade(HallOfFamePCWork *work) {
    work->paletteFade = PaletteFade_Create(HEAPID_HALL_OF_FAME_PC);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0x200, HEAPID_HALL_OF_FAME_PC);
}

void HallOfFamePCMain_ExitPaletteFade(HallOfFamePCWork *work) {
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_Free(work->paletteFade);
}

void HallOfFamePCMain_BlendPokemonPalettes(HallOfFamePCWork *work) {
    u32 i;

    // Both sets of actors, of which one is shown
    for (i = 0; i < HALL_OF_FAME_TEAM_SIZE; i++) {
        PaletteFade_BlendPalettes(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ,
                                  (1 << i) | (1 << (i + HALL_OF_FAME_TEAM_SIZE)), work->fadeNow[i], 0);
    }
    PaletteFade_SetTransferAll(work->paletteFade, TRUE);
}

BOOL HallOfFamePCMain_IsPaletteFading(HallOfFamePCWork *work) {
    if (PaletteFade_GetActiveMask(work->paletteFade) != 0) {
        return TRUE;
    }
    PaletteFade_SetTransferAll(work->paletteFade, FALSE);
    return FALSE;
}

void HallOfFamePCMain_SetBlend(void) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_OBJ, 16, 8);
}

void HallOfFamePCMain_InitMessage(HallOfFamePCWork *work) {
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_HALL_OF_FAME_PC, HEAPID_HALL_OF_FAME_PC);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_HALL_OF_FAME_PC);
    work->smallFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, HEAPID_HALL_OF_FAME_PC);
    work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_HALL_OF_FAME_PC);
    work->printQueue = PrintQueue_CreateDefault(HEAPID_HALL_OF_FAME_PC);
    work->expandBuf = GFL_StringBufCreate(0x400, HEAPID_HALL_OF_FAME_PC);
}

void HallOfFamePCMain_ExitMessage(HallOfFamePCWork *work) {
    GFL_StringBufFree(work->expandBuf);
    PrintQueue_Free(work->printQueue);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_FontFree(work->smallFont);
    GFL_FontFree(work->font);
    GFL_MessageDataFree(work->messageData);
}

// The buffers that the save's functions copy the Pokémon's names into
static inline void HallOfFamePCMain_CreateTeamStrings(HallOfFamePCWork *work) {
    u16 i, j;

    for (i = 0; i < HALL_OF_FAME_TEAMS; i++) {
        for (j = 0; j < HALL_OF_FAME_TEAM_SIZE; j++) {
            work->teams[i].pokemon[j].nickname = GFL_StringBufCreate(0x20, HEAPID_HALL_OF_FAME_PC);
            work->teams[i].pokemon[j].trainerName = GFL_StringBufCreate(0x20, HEAPID_HALL_OF_FAME_PC);
        }
    }
}

void HallOfFamePCMain_LoadTeams(HallOfFamePCWork *work) {
    u16 i, j;

    HallOfFamePCMain_CreateTeamStrings(work);

    if (work->param->mode == HALL_OF_FAME_PC_MODE_FIRST_CLEAR) {
        HallOfFameTeam *team = GameData_GetHallOfFameTeam(work->param->gameData);

        work->teams[0].count = HallOfFameTeam_GetPokemonCount(team);
        HallOfFameTeam_GetDate(team, &work->teams[0].date);
        for (i = 0; i < work->teams[0].count; i++) {
            HallOfFameTeam_GetPokemon(team, i, &work->teams[0].pokemon[i]);
        }
        work->pageMax = 1;
    } else {
        SaveControl *save = GameData_GetSaveControl(work->param->gameData);

        if (SaveControl_OpenExtraBlock(save, SAVE_EXTRA_ID_HALL_OF_FAME, HEAPID_HALL_OF_FAME_PC) == 1) {
            HallOfFameSave *hallOfFame = getAddressOfExtraSaveBlk(save, SAVE_EXTRA_ID_HALL_OF_FAME, 0);

            if (hallOfFame != NULL) {
                for (i = 0; i < HALL_OF_FAME_TEAMS; i++) {
                    work->teams[i].count = HallOfFameSave_GetPokemonCount(hallOfFame, i);
                    work->teams[i].number = HallOfFameSave_GetEntryNumber(hallOfFame, i);
                    HallOfFameSave_GetDate(hallOfFame, i, &work->teams[i].date);
                    if (work->teams[i].count != 0) {
                        for (j = 0; j < work->teams[i].count; j++) {
                            HallOfFameSave_GetPokemon(hallOfFame, i, j, &work->teams[i].pokemon[j]);
                        }
                        work->pageMax++;
                    }
                }
            }
        }
        freeIntermediateSaveExtraBlksAfterLoad(save, SAVE_EXTRA_ID_HALL_OF_FAME);
    }
}

void HallOfFamePCMain_FreeTeams(HallOfFamePCWork *work) {
    u16 i, j;

    for (i = 0; i < HALL_OF_FAME_TEAMS; i++) {
        for (j = 0; j < HALL_OF_FAME_TEAM_SIZE; j++) {
            GFL_StringBufFree(work->teams[i].pokemon[j].nickname);
            GFL_StringBufFree(work->teams[i].pokemon[j].trainerName);
        }
    }
}
