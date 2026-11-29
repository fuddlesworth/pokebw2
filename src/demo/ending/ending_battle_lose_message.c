#include "types.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "demo/ending/ending_battle_lose_message.h"
#include "field/event/event_battle_lose.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/battle_lose_message.h"

enum {
    STATE_SETUP,
    STATE_START_FADE_IN,
    STATE_WAIT_FADE_IN,
    STATE_WAIT_INPUT,
    STATE_WAIT_FADE_OUT,
    STATE_CLEANUP,
};

typedef struct {
    u16 heapId;
    // Whether the Trainer went to a Pokémon Center and not home
    BOOL returnNonLeague;
    PlayerInfo *playerInfo;
    MessageData *messageData;
    WordSet *wordSet;
    BmpWindow *window;
    Font *font;
} BattleLoseMessage;

static BOOL BattleLoseMessage_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleLoseMessage_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleLoseMessage_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void BattleLoseMessage_InitBGs(HeapID heapId);
static void BattleLoseMessage_FreeBGs(void);
static void BattleLoseMessage_PrintMessage(BattleLoseMessage *msg, u32 messageId, s16 x, s16 y);

const GameProcFunctions BATTLE_LOSE_MESSAGE_PROC_FUNCTIONS = {
    BattleLoseMessage_Init,
    BattleLoseMessage_Main,
    BattleLoseMessage_Exit,
};

static BOOL BattleLoseMessage_Init(GameProc *proc, u32 *state, void *param, void *work) {
    BattleLoseData *loseData = param;
    BattleLoseMessage *msg;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_GAME_CLEAR_SAVE, 0x40000);
    msg = GFL_ProcInitSubsystem(proc, sizeof(BattleLoseMessage), HEAPID_GAME_CLEAR_SAVE);
    MIi_CpuClear32(0, msg, sizeof(BattleLoseMessage));
    msg->heapId = HEAPID_GAME_CLEAR_SAVE;
    msg->returnNonLeague = loseData->returnNonLeague;
    msg->playerInfo = loseData->playerInfo;
    return TRUE;
}

static BOOL BattleLoseMessage_Main(GameProc *proc, u32 *state, void *param, void *work) {
    BattleLoseMessage *msg = work;
    BmpWindow *window;
    u32 keys = GCTX_HIDGetPressedKeys();

    switch (*state) {
    case STATE_SETUP:
        GX_SetBankForLCDC(GX_VRAM_LCDC_ALL);
        MIi_CpuClearFast(0, (void *)HW_LCDC_VRAM, HW_LCDC_VRAM_SIZE);
        GX_DisableBankForLCDC();
        BattleLoseMessage_InitBGs(msg->heapId);
        msg->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, msg->heapId);
        msg->messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_LOSE_MESSAGE, msg->heapId);
        msg->wordSet = GFL_WordSetSystemCreateDefault(msg->heapId);
        msg->window = BmpWindow_CreateDynamic(0, 2, 7, 27, 15, 13, 1);
        if (msg->returnNonLeague == 0) {
            BattleLoseMessage_PrintMessage(msg, BattleLoseMessage_Text_ScurriedBackHomeProtecting, 6, 0);
        } else {
            BattleLoseMessage_PrintMessage(msg, BattleLoseMessage_Text_ScurriedPokemonCenterProtecting, 6, 0);
        }
        window = msg->window;
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
        GFL_NetSetIconScreen(TRUE, msg->heapId);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
        (*state)++;
        break;
    case STATE_START_FADE_IN:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        reg_G2_BLDCNT = 0;
        (*state)++;
        break;
    case STATE_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case STATE_WAIT_INPUT:
        if ((keys & PAD_BUTTON_A) || (keys & PAD_BUTTON_B)) {
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
            (*state)++;
        }
        break;
    case STATE_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning()) {
            GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), 0);
            (*state)++;
        }
        break;
    case STATE_CLEANUP:
        BmpWindow_ClearFrame(msg->window, WINDOW_FRAME_TRANSFER_NOW);
        BmpWindow_Free(msg->window);
        GFL_WordSetSystemFree(msg->wordSet);
        GFL_MessageDataFree(msg->messageData);
        GFL_BGSystemReleaseBG(0);
        GFL_FontFree(msg->font);
        BattleLoseMessage_FreeBGs();
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleLoseMessage_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_GAME_CLEAR_SAVE);
    return TRUE;
}

static void BattleLoseMessage_InitBGs(HeapID heapId) {
    static const BGSystemVRAMConfig sVRAMConfig = {
        GX_VRAM_BG_128_B, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
        GX_VRAM_OBJ_64_E, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
        GX_VRAM_TEX_0_A,  GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_32K,
    };
    static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
    static const BGSetup sBGSetup = {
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

    GFL_BGSystemCreate(heapId);
    GFL_BGSystemSetVRAMBanks(&sVRAMConfig);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    GFL_BGSystemCreateBG(0, &sBGSetup, BGMODE_TEXT);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 7, 0, 0x1a0, 0x20, heapId);
    GFL_BGSystemResetStdPalette(0, 0);
    BmpWindow_InitAllocator(heapId);
}

static void BattleLoseMessage_FreeBGs(void) {
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void BattleLoseMessage_PrintMessage(BattleLoseMessage *msg, u32 messageId, s16 x, s16 y) {
    StringBuf *message = GFL_StringBufCreate(0x400, msg->heapId);
    StringBuf *formatted = GFL_StringBufCreate(0x400, msg->heapId);

    GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), 15);
    GFL_MessageDataLoadStringBuffer(msg->messageData, messageId, message);
    copyVarForText(msg->wordSet, 1, msg->playerInfo);
    GFL_WordSetFormatStringBuffer(msg->wordSet, formatted, message);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(msg->window), x, y, formatted, msg->font);
    GFL_StringBufFree(message);
    GFL_StringBufFree(formatted);
    BmpWindow_FlushChar(msg->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(msg->window));
}
