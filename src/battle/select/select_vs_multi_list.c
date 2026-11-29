// The ROM names this file vs_multi_list.c.
#include "types.h"
#include "battle/select/select_vs_multi_list.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/mi.h"
#include "nitro/os.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/battle_party_list.h"

// vs_multi_list.c: the list of both teams' Pokémon that a multi battle shows before it starts. The Pokémon of the
// teams' first three slots show on two boards that slide in from the sides, with their icons, names, levels and HP

// The steps of the screen
enum {
    STATE_SETUP,
    STATE_TEARDOWN,
    STATE_WAIT_WIPE,
    STATE_WAIT_FRAMES,
    STATE_SLIDE,
    STATE_DONE,
};

// The steps of the slide
enum {
    SLIDE_START,
    SLIDE_MOVE,
    SLIDE_END,
};

#define POKEMON_COUNT 6
#define BOARD_POKEMON_COUNT 3
#define FRAME_COUNT 12
#define ACTOR_COUNT 24
#define CHAR_RESOURCE_COUNT 9
#define PLTT_RESOURCE_COUNT 4
#define CELL_RESOURCE_COUNT 4
#define BG_HEAP HEAPID_TAIL(HEAPID_VS_MULTI_LIST)

typedef struct {
    CellActorSetup setup;
    u32 charIndex;
    u32 palIndex;
    u32 cellIndex;
} VsMultiListActor;

typedef struct {
    VsMultiListParam *param;
    TCB *vblankTcb;
    BGWinFrame *frames;
    Font *font;
    Font *smallFont;
    MsgData *msgData;
    WordSet *wordSet;
    PrintQueue *printQueue;
    PrintWindow printWindows[POKEMON_COUNT];
    CellActorUnit *cellUnit;
    CellActor *actors[ACTOR_COUNT];
    u32 charResource[CHAR_RESOURCE_COUNT];
    u32 palRes[PLTT_RESOURCE_COUNT];
    u32 cellResource[CELL_RESOURCE_COUNT];
    PartyPkm *pkm[POKEMON_COUNT];
    int slideStep;
    int waitNext;
    int wipeNext;
    int wait;
} VsMultiListWork;

static BOOL VsMultiList_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL VsMultiList_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL VsMultiList_Exit(GameProc *proc, u32 *state, void *param, void *work);
static int VsMultiList_StateSetup(VsMultiListWork *wk);
static int VsMultiList_StateTeardown(VsMultiListWork *wk);
static int VsMultiList_StateWaitWipe(VsMultiListWork *wk);
static int VsMultiList_StateWaitFrames(VsMultiListWork *wk);
static int VsMultiList_StateSlide(VsMultiListWork *wk);
static int VsMultiList_StartWipeIn(VsMultiListWork *wk, int next);
static int VsMultiList_StartWipeOut(VsMultiListWork *wk, int next);
static int VsMultiList_StartWait(VsMultiListWork *wk, int frames, int next);
static void VsMultiList_InitVRAM(void);
static void VsMultiList_InitBG(void);
static void VsMultiList_FreeBG(void);
static void VsMultiList_LoadBG(VsMultiListWork *wk);
static void VsMultiList_InitText(VsMultiListWork *wk);
static void VsMultiList_FreeText(VsMultiListWork *wk);
static void VsMultiList_AddVBlankTask(VsMultiListWork *wk);
static void VsMultiList_RemoveVBlankTask(VsMultiListWork *wk);
static void VsMultiList_VBlank(TCB *tcb, void *data);
static void VsMultiList_InitParties(VsMultiListWork *wk);
static void VsMultiList_CreateWindows(VsMultiListWork *wk);
static void VsMultiList_FreeWindows(VsMultiListWork *wk);
static void VsMultiList_FlushText(VsMultiListWork *wk);
static void VsMultiList_DrawName(VsMultiListWork *wk, u32 index);
static void VsMultiList_DrawLevel(VsMultiListWork *wk, u32 index);
static void VsMultiList_DrawHP(VsMultiListWork *wk, u32 index);
static void VsMultiList_DrawHPBar(VsMultiListWork *wk, u32 index);
static void VsMultiList_CreateObjs(VsMultiListWork *wk);
static void VsMultiList_FreeObjs(VsMultiListWork *wk);
static void VsMultiList_InitCellActorSystem(VsMultiListWork *wk);
static void VsMultiList_FreeCellActorSystem(void);
static void VsMultiList_LoadObjResource(VsMultiListWork *wk);
static void VsMultiList_FreeObjResource(VsMultiListWork *wk);
static void VsMultiList_CreateActors(VsMultiListWork *wk);
static void VsMultiList_FreeActors(VsMultiListWork *wk);
static void VsMultiList_MoveActor(VsMultiListWork *wk, u32 index, s16 dx);
static void VsMultiList_MoveActors(VsMultiListWork *wk, u32 first, s16 dx);
static void VsMultiList_CreateFrames(VsMultiListWork *wk);
static void VsMultiList_FreeFrames(VsMultiListWork *wk);

// Declared in an order that gives the original layout of the data (tools/decomp/rodata_order.py)

const GameProcFunctions VS_MULTI_LIST_PROC_FUNCTIONS = {
    VsMultiList_Init,
    VsMultiList_Main,
    VsMultiList_Exit,
};

static int (*const sVsMultiListStateFuncs[])(VsMultiListWork *wk) = {
    VsMultiList_StateSetup,      VsMultiList_StateTeardown, VsMultiList_StateWaitWipe,
    VsMultiList_StateWaitFrames, VsMultiList_StateSlide,
};

static const BGSystemVRAMConfig sVsMultiListVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// The 24 actors: for each of the six Pokémon its icon, its item's icon and two more
static const VsMultiListActor sVsMultiListActors[ACTOR_COUNT] = {
    { { 16, 16, 1, 1, 1 }, 0, 0, 0 },  { { 16, 64, 1, 1, 1 }, 1, 0, 0 },  { { 16, 112, 1, 1, 1 }, 2, 0, 0 },
    { { 144, 24, 1, 1, 1 }, 3, 0, 0 }, { { 144, 72, 1, 1, 1 }, 4, 0, 0 }, { { 144, 120, 1, 1, 1 }, 5, 0, 0 },
    { { 24, 24, 0, 0, 1 }, 6, 1, 1 },  { { 24, 72, 0, 0, 1 }, 6, 1, 1 },  { { 24, 120, 0, 0, 1 }, 6, 1, 1 },
    { { 152, 32, 0, 0, 1 }, 6, 1, 1 }, { { 152, 80, 0, 0, 1 }, 6, 1, 1 }, { { 152, 128, 0, 0, 1 }, 6, 1, 1 },
    { { 28, 40, 0, 2, 1 }, 7, 2, 2 },  { { 28, 88, 0, 2, 1 }, 7, 2, 2 },  { { 28, 136, 0, 2, 1 }, 7, 2, 2 },
    { { 156, 48, 0, 2, 1 }, 7, 2, 2 }, { { 156, 96, 0, 2, 1 }, 7, 2, 2 }, { { 156, 144, 0, 2, 1 }, 7, 2, 2 },
    { { 87, 28, 0, 2, 1 }, 8, 3, 3 },  { { 87, 76, 0, 2, 1 }, 8, 3, 3 },  { { 87, 124, 0, 2, 1 }, 8, 3, 3 },
    { { 215, 36, 0, 2, 1 }, 8, 3, 3 }, { { 215, 84, 0, 2, 1 }, 8, 3, 3 }, { { 215, 132, 0, 2, 1 }, 8, 3, 3 },
};

static BOOL VsMultiList_Init(GameProc *proc, u32 *state, void *param, void *work) {
    VsMultiListWork *wk;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_VS_MULTI_LIST, 0x18000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(VsMultiListWork), HEAPID_VS_MULTI_LIST);
    MI_CpuFill8(wk, 0, sizeof(VsMultiListWork));
    wk->param = param;
    return TRUE;
}

static BOOL VsMultiList_Main(GameProc *proc, u32 *state, void *param, void *work) {
    VsMultiListWork *wk = work;

    *state = sVsMultiListStateFuncs[*state](wk);
    if (*state == STATE_DONE) {
        return TRUE;
    }
    BGWindowFrame_UpdateMoves(wk->frames);
    VsMultiList_FlushText(wk);
    CellActorSystem_Draw();
    return FALSE;
}

static BOOL VsMultiList_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_VS_MULTI_LIST);
    return TRUE;
}

static int VsMultiList_StateSetup(VsMultiListWork *wk) {
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    reg_G2_BLDCNT = 0;
    reg_G2S_DB_BLDCNT = 0;
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_MAIN_SUB);
    VsMultiList_InitParties(wk);
    VsMultiList_InitVRAM();
    VsMultiList_InitBG();
    VsMultiList_LoadBG(wk);
    VsMultiList_InitText(wk);
    VsMultiList_CreateWindows(wk);
    VsMultiList_CreateObjs(wk);
    VsMultiList_CreateFrames(wk);
    GFL_NetSetIconScreen(TRUE, HEAPID_VS_MULTI_LIST);
    GFL_BGSystemSetBGEnabledA(0x17, TRUE);
    VsMultiList_AddVBlankTask(wk);
    return VsMultiList_StartWipeIn(wk, VsMultiList_StartWait(wk, 128, STATE_SLIDE));
}

static int VsMultiList_StateTeardown(VsMultiListWork *wk) {
    VsMultiList_RemoveVBlankTask(wk);
    GFL_BGSystemSetBGEnabledA(0x17, FALSE);
    VsMultiList_FreeFrames(wk);
    VsMultiList_FreeObjs(wk);
    VsMultiList_FreeWindows(wk);
    VsMultiList_FreeText(wk);
    VsMultiList_FreeBG();
    return STATE_DONE;
}

static int VsMultiList_StateWaitWipe(VsMultiListWork *wk) {
    if (GFL_WipeIsFinished() == TRUE) {
        return wk->wipeNext;
    }
    return STATE_WAIT_WIPE;
}

static int VsMultiList_StateWaitFrames(VsMultiListWork *wk) {
    if (wk->wait == 0) {
        return wk->waitNext;
    }
    wk->wait--;
    return STATE_WAIT_FRAMES;
}

// Slides the boards in from the sides, waits, and slides the screen out
static int VsMultiList_StateSlide(VsMultiListWork *wk) {
    u32 i;

    switch (wk->slideStep) {
    case SLIDE_START:
        if (!PrintQueue_IsEmpty(wk->printQueue)) {
            break;
        }
        if (wk->param->flipped == 0) {
            for (i = 0; i < BOARD_POKEMON_COUNT; i++) {
                BGWindowFrame_StartMove(wk->frames, i + 3, -1, 0, 16);
                BGWindowFrame_StartMove(wk->frames, i + 9, -1, 0, 16);
            }
        } else {
            for (i = 0; i < BOARD_POKEMON_COUNT; i++) {
                BGWindowFrame_StartMove(wk->frames, i, 1, 0, 16);
                BGWindowFrame_StartMove(wk->frames, i + 6, 1, 0, 16);
            }
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_03);
        wk->slideStep++;
        // fall through
    case SLIDE_MOVE:
        if (wk->param->flipped == 0) {
            if (!BGWindowFrame_IsMoving(wk->frames, 3)) {
                wk->slideStep++;
                GFL_SoundSEPlay(SEQ_SE_ROTATION_B);
                return VsMultiList_StartWait(wk, 128, STATE_SLIDE);
            }
            VsMultiList_MoveActors(wk, 3, -8);
        } else {
            if (!BGWindowFrame_IsMoving(wk->frames, 0)) {
                wk->slideStep++;
                GFL_SoundSEPlay(SEQ_SE_ROTATION_B);
                return VsMultiList_StartWait(wk, 128, STATE_SLIDE);
            }
            VsMultiList_MoveActors(wk, 0, 8);
        }
        break;
    case SLIDE_END:
        return VsMultiList_StartWipeOut(wk, STATE_TEARDOWN);
    }
    return STATE_SLIDE;
}

static int VsMultiList_StartWipeIn(VsMultiListWork *wk, int next) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, TRUE, HEAPID_VS_MULTI_LIST);
    wk->wipeNext = next;
    return STATE_WAIT_WIPE;
}

static int VsMultiList_StartWipeOut(VsMultiListWork *wk, int next) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, TRUE, HEAPID_VS_MULTI_LIST);
    wk->wipeNext = next;
    return STATE_WAIT_WIPE;
}

static int VsMultiList_StartWait(VsMultiListWork *wk, int frames, int next) {
    wk->wait = frames;
    wk->waitNext = next;
    return STATE_WAIT_FRAMES;
}

static void VsMultiList_InitVRAM(void) {
    GFL_BGSystemSetVRAMBanks(&sVsMultiListVRAMConfig);
}

static void VsMultiList_InitBG(void) {
    GFL_BGSystemCreate(HEAPID_VS_MULTI_LIST);
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&lcdConfig);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(0);
        GFL_BGSystemClearCharCore(0, BGSYS_TILE_SIZE_16, 0, HEAPID_VS_MULTI_LIST);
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
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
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
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
    }
}

static void VsMultiList_FreeBG(void) {
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemFree();
}

static void VsMultiList_LoadBG(VsMultiListWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_B_PLIST, BG_HEAP);

    GFL_BGSystemLoadArcNCGRStatic(arc, 18, 2, 0, 0, TRUE, BG_HEAP);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0, 2, 0, 0, TRUE, BG_HEAP);
    // The palette is file 20 of the archive in Black 2 and file 19 in White 2
#ifdef BLACK2
    GFL_G2DIOLoadArcNCLRDefault(arc, 20, 0, 0, 0, BG_HEAP);
#else
    GFL_G2DIOLoadArcNCLRDefault(arc, 19, 0, 0, 0, BG_HEAP);
#endif
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 16, 1, 0, 0x800, TRUE, BG_HEAP);
    GFL_ArcToolFree(arc);
    GFL_BGSystemResetStdPalette(4, 0);
}

static void VsMultiList_InitText(VsMultiListWork *wk) {
    wk->msgData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_PARTY_LIST, HEAPID_VS_MULTI_LIST);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_VS_MULTI_LIST);
    wk->smallFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, HEAPID_VS_MULTI_LIST);
    wk->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_VS_MULTI_LIST);
    wk->printQueue = PrintQueue_Create(0x800, HEAPID_VS_MULTI_LIST);
}

static void VsMultiList_FreeText(VsMultiListWork *wk) {
    GFL_MessageDataFree(wk->msgData);
    GFL_FontFree(wk->font);
    GFL_FontFree(wk->smallFont);
    GFL_WordSetSystemFree(wk->wordSet);
    PrintQueue_Free(wk->printQueue);
}

static void VsMultiList_AddVBlankTask(VsMultiListWork *wk) {
    wk->vblankTcb = GFL_VBlankTCBAdd(VsMultiList_VBlank, wk, 0);
}

static void VsMultiList_RemoveVBlankTask(VsMultiListWork *wk) {
    GFL_TCBRemove(wk->vblankTcb);
}

static void VsMultiList_VBlank(TCB *tcb, void *data) {
    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

// Takes the first three Pokémon of each team, or none for a slot that the team has no Pokémon for
static void VsMultiList_InitParties(VsMultiListWork *wk) {
    PokeParty *party0;
    PokeParty *party1;
    u32 i;

    if (wk->param->flipped == 0) {
        party0 = wk->param->party0;
        party1 = wk->param->party1;
    } else {
        party0 = wk->param->party1;
        party1 = wk->param->party0;
    }
    for (i = 0; i < BOARD_POKEMON_COUNT; i++) {
        if (PokemonParty_GetPkmCount(party0) > i) {
            wk->pkm[i] = PokemonParty_GetPkm(party0, i);
        } else {
            wk->pkm[i] = NULL;
        }
        if (PokemonParty_GetPkmCount(party1) > i) {
            wk->pkm[i + BOARD_POKEMON_COUNT] = PokemonParty_GetPkm(party1, i);
        } else {
            wk->pkm[i + BOARD_POKEMON_COUNT] = NULL;
        }
    }
}

static void VsMultiList_CreateWindows(VsMultiListWork *wk) {
    u32 i;

    BmpWindow_InitAllocator(HEAPID_VS_MULTI_LIST);
    for (i = 0; i < POKEMON_COUNT; i++) {
        wk->printWindows[i].window = BmpWindow_CreateDynamic(0, 0, 0, 15, 5, 9, TRUE);
    }
    for (i = 0; i < POKEMON_COUNT; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->printWindows[i].window), 0);
        if (wk->pkm[i] != NULL) {
            VsMultiList_DrawName(wk, i);
            VsMultiList_DrawLevel(wk, i);
            VsMultiList_DrawHP(wk, i);
            VsMultiList_DrawHPBar(wk, i);
        } else {
            BmpWindow_FlushChar(wk->printWindows[i].window);
        }
    }
}

static void VsMultiList_FreeWindows(VsMultiListWork *wk) {
    u32 i;

    for (i = 0; i < POKEMON_COUNT; i++) {
        BmpWindow_Free(wk->printWindows[i].window);
    }
    BmpWindow_FreeAllocator();
}

static void VsMultiList_FlushText(VsMultiListWork *wk) {
    u32 i;

    PrintQueue_Main(wk->printQueue);
    for (i = 0; i < POKEMON_COUNT; i++) {
        PrintWindow_Flush(&wk->printWindows[i], wk->printQueue);
    }
}

// Prints the Pokémon's nickname and, unless it is an egg, its sex
static void VsMultiList_DrawName(VsMultiListWork *wk, u32 index) {
    BmpWin *window = wk->printWindows[index].window;
    StrBuf *name = GFL_StringBufCreate(12, BG_HEAP);
    StrBuf *template = GFL_MessageDataLoadStringBufferNew(wk->msgData, BattlePartyList_Text_Empty);

    loadPokemonNicknameToStringBuffer(wk->wordSet, 0, wk->pkm[index]);
    GFL_WordSetFormatStringBuffer(wk->wordSet, name, template);
    PrintWindow_Print(&wk->printWindows[index], wk->printQueue, 32, 7, name, wk->font, PRINT_COLOR(15, 14, 0));
    GFL_StringBufFree(template);
    GFL_StringBufFree(name);
    if (PokemonParty_GetParam(wk->pkm[index], PKM_PARAM_SHOW_SEX, NULL) == 1 &&
        PokemonParty_GetParam(wk->pkm[index], PKM_PARAM_IS_EGG, NULL) == 0) {
        u32 sex = PokemonParty_GetSex(wk->pkm[index]);

        if (sex == GENDER_MALE) {
            StrBuf *symbol = GFL_MessageDataLoadStringBufferNew(wk->msgData, BattlePartyList_Text_Empty_16);

            PrintWindow_Print(&wk->printWindows[index], wk->printQueue,
                              BmpWindow_GetSizeX(window) * 8 - GFL_FontGetBlockWidth(symbol, wk->font, 0), 7, symbol,
                              wk->font, PRINT_COLOR(10, 11, 0));
            GFL_StringBufFree(symbol);
        } else if (sex == GENDER_FEMALE) {
            StrBuf *symbol = GFL_MessageDataLoadStringBufferNew(wk->msgData, BattlePartyList_Text_Empty_17);

            PrintWindow_Print(&wk->printWindows[index], wk->printQueue,
                              BmpWindow_GetSizeX(window) * 8 - GFL_FontGetBlockWidth(symbol, wk->font, 0), 7, symbol,
                              wk->font, PRINT_COLOR(12, 13, 0));
            GFL_StringBufFree(symbol);
        }
    }
}

static void VsMultiList_DrawLevel(VsMultiListWork *wk, u32 index) {
    StrBuf *text = GFL_StringBufCreate(32, BG_HEAP);
    StrBuf *template = GFL_MessageDataLoadStringBufferNew(wk->msgData, BattlePartyList_Text_L);

    WordSetNumber(wk->wordSet, 0, PokemonParty_GetParam(wk->pkm[index], PKM_PARAM_LEVEL, NULL), 3, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, text, template);
    PrintWindow_Print(&wk->printWindows[index], wk->printQueue, 8, 32, text, wk->smallFont, PRINT_COLOR(15, 14, 0));
    GFL_StringBufFree(template);
    GFL_StringBufFree(text);
}

// Prints the Pokémon's HP, a slash and its maximum HP, around the middle of the window
static void VsMultiList_DrawHP(VsMultiListWork *wk, u32 index) {
    StrBuf *text = GFL_StringBufCreate(32, BG_HEAP);
    StrBuf *slash = GFL_MessageDataLoadStringBufferNew(wk->msgData, BattlePartyList_Text_Empty_8);
    u8 slashWidth = GFL_FontGetBlockWidth(slash, wk->smallFont, 0);
    u8 x = 92 - slashWidth / 2;
    StrBuf *number;

    PrintWindow_Print(&wk->printWindows[index], wk->printQueue, x, 32, slash, wk->smallFont, PRINT_COLOR(15, 14, 0));
    GFL_StringBufFree(slash);
    number = GFL_MessageDataLoadStringBufferNew(wk->msgData, BattlePartyList_Text_Empty_9);
    WordSetNumber(wk->wordSet, 0, PokemonParty_GetParam(wk->pkm[index], PKM_PARAM_HP, NULL), 3, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, text, number);
    PrintWindow_Print(&wk->printWindows[index], wk->printQueue, x - GFL_FontGetBlockWidth(text, wk->smallFont, 0), 32,
                      text, wk->smallFont, PRINT_COLOR(15, 14, 0));
    GFL_StringBufFree(number);
    number = GFL_MessageDataLoadStringBufferNew(wk->msgData, BattlePartyList_Text_Empty_9);
    WordSetNumber(wk->wordSet, 0, PokemonParty_GetParam(wk->pkm[index], PKM_PARAM_MAX_HP, NULL), 3, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, text, number);
    PrintWindow_Print(&wk->printWindows[index], wk->printQueue, x + slashWidth, 32, text, wk->smallFont,
                      PRINT_COLOR(15, 14, 0));
    GFL_StringBufFree(number);
    GFL_StringBufFree(text);
}

// Draws the bar that the HP is shown in, two lines of pixels
static void VsMultiList_DrawHPBar(VsMultiListWork *wk, u32 index) {
    GFL_BitmapFillArea(BmpWindow_GetBitmap(wk->printWindows[index].window), 64, 27, 48, 1, 1);
    GFL_BitmapFillArea(BmpWindow_GetBitmap(wk->printWindows[index].window), 64, 28, 48, 1, 2);
}

static void VsMultiList_CreateObjs(VsMultiListWork *wk) {
    VsMultiList_InitCellActorSystem(wk);
    VsMultiList_LoadObjResource(wk);
    VsMultiList_CreateActors(wk);
}

static void VsMultiList_FreeObjs(VsMultiListWork *wk) {
    VsMultiList_FreeActors(wk);
    VsMultiList_FreeObjResource(wk);
    VsMultiList_FreeCellActorSystem();
}

static void VsMultiList_InitCellActorSystem(VsMultiListWork *wk) {
    CellActorSystemSetup setup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 9, 4, 4, 0, 16, 16 };

    CellActorSystem_Create(&setup, &sVsMultiListVRAMConfig, HEAPID_VS_MULTI_LIST);
}

static void VsMultiList_FreeCellActorSystem(void) {
    CellActorSystem_Delete();
}

static void VsMultiList_LoadObjResource(VsMultiListWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, BG_HEAP);
    ArcTool *uiArc;
    u32 *charResource = wk->charResource;
    u16 i;

    for (i = 0; i < POKEMON_COUNT; i++) {
        u16 icon;

        if (wk->pkm[i] != NULL) {
            icon = PokemonIcon_GetFileOfPkm(PokemonParty_ToBoxPkm(wk->pkm[i]));
        } else {
            icon = PokemonParty_GetIconIndex(0, 0, 0, FALSE);
        }
        charResource[i] = CellActorSystem_LoadChars(arc, icon, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_VS_MULTI_LIST);
    }
    wk->palRes[0] =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_MAIN, 0, HEAPID_VS_MULTI_LIST);
    wk->cellResource[0] = CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(), getOBJTileMapping_SubEng(),
                                                        HEAPID_VS_MULTI_LIST);
    GFL_ArcToolFree(arc);
    uiArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), BG_HEAP);
    wk->charResource[7] = CellActorSystem_LoadChars(uiArc, 12, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_VS_MULTI_LIST);
    wk->palRes[2] = CellActorSystem_LoadPltt(uiArc, 11, CELL_ACTOR_VRAM_MAIN, 96, HEAPID_VS_MULTI_LIST);
    wk->cellResource[2] = CellActorSystem_LoadCellAnims(uiArc, 15, 18, HEAPID_VS_MULTI_LIST);
    wk->charResource[6] = CellActorSystem_LoadChars(uiArc, 65, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_VS_MULTI_LIST);
    wk->palRes[1] = CellActorSystem_LoadPltt(uiArc, 66, CELL_ACTOR_VRAM_MAIN, 128, HEAPID_VS_MULTI_LIST);
    wk->cellResource[1] = CellActorSystem_LoadCellAnims(uiArc, 69, 72, HEAPID_VS_MULTI_LIST);
    wk->charResource[8] = CellActorSystem_LoadChars(uiArc, AppMenuCommon_GetHpBarCharFile(2), FALSE,
                                                    CELL_ACTOR_VRAM_MAIN, HEAPID_VS_MULTI_LIST);
    wk->palRes[3] = CellActorSystem_LoadPltt(uiArc, AppMenuCommon_GetHpBarPaletteFile(), CELL_ACTOR_VRAM_MAIN, 160,
                                             HEAPID_VS_MULTI_LIST);
    wk->cellResource[3] = CellActorSystem_LoadCellAnims(uiArc, AppMenuCommon_GetHpBarCellFile(2),
                                                        AppMenuCommon_GetHpBarAnimFile(2), HEAPID_VS_MULTI_LIST);
    GFL_ArcToolFree(uiArc);
}

static void VsMultiList_FreeObjResource(VsMultiListWork *wk) {
    u32 i;

    for (i = 0; i < CHAR_RESOURCE_COUNT; i++) {
        CellActorSystem_FreeChars(wk->charResource[i]);
    }
    for (i = 0; i < PLTT_RESOURCE_COUNT; i++) {
        CellActorSystem_FreePltt(wk->palRes[i]);
    }
    for (i = 0; i < CELL_RESOURCE_COUNT; i++) {
        CellActorSystem_FreeCellAnims(wk->cellResource[i]);
    }
}

static void VsMultiList_CreateActors(VsMultiListWork *wk) {
    u32 i;

    wk->cellUnit = CellActorUnit_Create(ACTOR_COUNT, 0, HEAPID_VS_MULTI_LIST);
    for (i = 0; i < ACTOR_COUNT; i++) {
        const VsMultiListActor *def = &sVsMultiListActors[i];

        wk->actors[i] = CellActor_Create(wk->cellUnit, wk->charResource[def->charIndex], wk->palRes[def->palIndex],
                                         wk->cellResource[def->cellIndex], &def->setup, 0, HEAPID_VS_MULTI_LIST);
    }
    for (i = 0; i < POKEMON_COUNT; i++) {
        if (wk->pkm[i] == NULL) {
            CellActor_SetVisible(wk->actors[i], FALSE);
            CellActor_SetVisible(wk->actors[i + 6], FALSE);
            CellActor_SetVisible(wk->actors[i + 18], FALSE);
        } else {
            u16 item;

            CellActor_SetAutoAnim(wk->actors[i], TRUE);
            CellActor_SetPalette(wk->actors[i], PokemonIcon_GetPaletteOfPkm(PokemonParty_ToBoxPkm(wk->pkm[i])), TRUE);
            item = PokemonParty_GetParam(wk->pkm[i], PKM_PARAM_ITEM, NULL);
            if (item == 0) {
                CellActor_SetVisible(wk->actors[i + 6], FALSE);
            } else if (PML_ItemIsMail(item) == TRUE) {
                CellActor_SetAnimTime(wk->actors[i + 6], 0);
                CellActor_SetSequence(wk->actors[i + 6], 1);
            } else {
                CellActor_SetAnimTime(wk->actors[i + 6], 0);
                CellActor_SetSequence(wk->actors[i + 6], 0);
            }
        }
        CellActor_SetVisible(wk->actors[i + 12], FALSE);
    }
    if (wk->param->flipped == 0) {
        for (i = 0; i < BOARD_POKEMON_COUNT; i++) {
            VsMultiList_MoveActor(wk, i + 3, 128);
            VsMultiList_MoveActor(wk, i + 9, 128);
            VsMultiList_MoveActor(wk, i + 15, 128);
            VsMultiList_MoveActor(wk, i + 21, 128);
        }
    } else {
        for (i = 0; i < BOARD_POKEMON_COUNT; i++) {
            VsMultiList_MoveActor(wk, i, -128);
            VsMultiList_MoveActor(wk, i + 6, -128);
            VsMultiList_MoveActor(wk, i + 12, -128);
            VsMultiList_MoveActor(wk, i + 18, -128);
        }
    }
}

static void VsMultiList_FreeActors(VsMultiListWork *wk) {
    u32 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(wk->actors[i]);
    }
    CellActorUnit_Delete(wk->cellUnit);
}

static void VsMultiList_MoveActor(VsMultiListWork *wk, u32 index, s16 dx) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(wk->actors[index], &pos, 0);
    pos.x += dx;
    CellActor_SetSurfacePosition(wk->actors[index], &pos, 0);
}

// Moves the three Pokémon's four actors each, starting at the one given
static void VsMultiList_MoveActors(VsMultiListWork *wk, u32 first, s16 dx) {
    u32 i;

    for (i = first; i < first + 3; i++) {
        VsMultiList_MoveActor(wk, i, dx);
        VsMultiList_MoveActor(wk, i + 6, dx);
        VsMultiList_MoveActor(wk, i + 12, dx);
        VsMultiList_MoveActor(wk, i + 18, dx);
    }
}

static void VsMultiList_CreateFrames(VsMultiListWork *wk) {
    u16 i;
    u16 *screen;
    u16 *buffer;

    wk->frames = BGWindowFrame_Create(BGWINFRAME_TRANSFER_VBLANK, FRAME_COUNT, HEAPID_VS_MULTI_LIST);
    for (i = 0; i < POKEMON_COUNT; i++) {
        BGWindowFrame_InitFrame(wk->frames, i, 1, 16, 6);
        BGWindowFrame_InitFrame(wk->frames, i + 6, 0, 16, 6);
        BGWindowFrame_WriteBmpWindow(wk->frames, i + 6, wk->printWindows[i].window);
    }
    screen = GFL_BGSystemIsScriptHeapExists(1);
    buffer = GFL_HeapAllocate(BG_HEAP, 0xc0, FALSE, "vs_multi_list.c", 1552);
    for (i = 0; i < POKEMON_COUNT; i++) {
        MIi_CpuCopy16(screen + i * 0x20, buffer + i * 0x10, 0x20);
    }
    for (i = 0; i < POKEMON_COUNT; i++) {
        if (wk->pkm[i] != NULL) {
            BGWindowFrame_SetScreen(wk->frames, i, buffer);
        }
    }
    for (i = 0; i < POKEMON_COUNT; i++) {
        MIi_CpuCopy16(screen + (i + 18) * 0x20, buffer + i * 0x10, 0x20);
    }
    for (i = 0; i < POKEMON_COUNT; i++) {
        if (wk->pkm[i] == NULL) {
            BGWindowFrame_SetScreen(wk->frames, i, buffer);
        }
    }
    GFL_HeapFree(buffer);
    GFL_BGSystemClearScript(1);
    if (wk->param->flipped == 0) {
        for (i = 3; i < POKEMON_COUNT; i++) {
            if (wk->pkm[i] != NULL) {
                BGWindowFrame_SetPalette(wk->frames, i, 0, 0, 16, 6, 5);
            }
        }
    } else {
        for (i = 0; i < BOARD_POKEMON_COUNT; i++) {
            if (wk->pkm[i] != NULL) {
                BGWindowFrame_SetPalette(wk->frames, i, 0, 0, 16, 6, 5);
            }
        }
    }
    if (wk->param->flipped == 0) {
        BGWindowFrame_Put(wk->frames, 0, 0, 0);
        BGWindowFrame_Put(wk->frames, 1, 0, 6);
        BGWindowFrame_Put(wk->frames, 2, 0, 12);
        BGWindowFrame_Put(wk->frames, 6, 0, 0);
        BGWindowFrame_Put(wk->frames, 7, 0, 6);
        BGWindowFrame_Put(wk->frames, 8, 0, 12);
        BGWindowFrame_Put(wk->frames, 3, 32, 1);
        BGWindowFrame_Put(wk->frames, 4, 32, 7);
        BGWindowFrame_Put(wk->frames, 5, 32, 13);
        BGWindowFrame_Put(wk->frames, 9, 32, 1);
        BGWindowFrame_Put(wk->frames, 10, 32, 7);
        BGWindowFrame_Put(wk->frames, 11, 32, 13);
    } else {
        BGWindowFrame_Put(wk->frames, 0, -16, 0);
        BGWindowFrame_Put(wk->frames, 1, -16, 6);
        BGWindowFrame_Put(wk->frames, 2, -16, 12);
        BGWindowFrame_Put(wk->frames, 6, -16, 0);
        BGWindowFrame_Put(wk->frames, 7, -16, 6);
        BGWindowFrame_Put(wk->frames, 8, -16, 12);
        BGWindowFrame_Put(wk->frames, 3, 16, 1);
        BGWindowFrame_Put(wk->frames, 4, 16, 7);
        BGWindowFrame_Put(wk->frames, 5, 16, 13);
        BGWindowFrame_Put(wk->frames, 9, 16, 1);
        BGWindowFrame_Put(wk->frames, 10, 16, 7);
        BGWindowFrame_Put(wk->frames, 11, 16, 13);
    }
}

static void VsMultiList_FreeFrames(VsMultiListWork *wk) {
    BGWindowFrame_Delete(wk->frames);
}
