#include "types.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "system/game/game_dsi.h"
#include "system/game/game_main.h"
#include "system/ui/ui_error_screen.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "wifi/net/net_wfc_user_info_warning.h"

// The warning that the Nintendo Wi-Fi Connection user information may have been erased: a window on BG1 of the main
// screen with the message, until A or B is pressed. It draws the screen the way save_error.c does, with the same
// graphics. The file's name is a guess, after pokeheartgold's: the ROM has no string for it

// The messages of the warning in MESSAGE_FILE_WIFI_ERROR, for a DS and for a DSi
#define MESSAGE_USER_INFO_ERASED 16
#define MESSAGE_USER_INFO_ERASED_DSI 42

// The message file of Nintendo Wi-Fi Connection's errors in ARCID_SYSTEM_MESSAGE
#define MESSAGE_FILE_WIFI_ERROR TEXT_BANK_WIFI_ERROR

// The text area: the tiles from FIRST_TEXT_TILE, laid out in rows of the screen from TEXT_TOP, TEXT_LEFT

// The keys that close the warning
#define CLOSE_KEYS (PAD_BUTTON_A | PAD_BUTTON_B)

// The buttons and keys that PAD_Read reports, X and Y among them

static void WFCUserInfoWarning_Init(u32 message);
static void WFCUserInfoWarning_LoadWindow(void);
static void WFCUserInfoWarning_PrintMessage(u32 message);
static void WFCUserInfoWarning_Exit(void);

// NitroSDK's PAD_Read, as in key.c
static inline u16 PAD_Read(void) {
    return (u16)(((reg_PAD_KEYINPUT | *(vu16 *)HW_BUTTON_XY_BUF) ^ PAD_ALL_MASK) & PAD_ALL_MASK);
}

// The keys held, up cancelling down and left cancelling right, as key.c reads them
static inline u16 ReadKeys(void) {
    u16 keys = PAD_Read();

    keys = keys & ~((keys & PAD_KEY_UP) << 1) & ~((keys & PAD_KEY_LEFT) >> 1);
    return keys;
}

void WFCUserInfoWarning_Show(void) {
    WFCUserInfoWarning_Init(isRunningOnDSi() ? MESSAGE_USER_INFO_ERASED_DSI : MESSAGE_USER_INFO_ERASED);
    // Wait for the keys to be released, then pressed
    while (ReadKeys() & CLOSE_KEYS) {
        Machine_ProcessExitRequest();
        GCTX_HIDUpdate();
    }
    while (!(ReadKeys() & CLOSE_KEYS)) {
        Machine_ProcessExitRequest();
        GCTX_HIDUpdate();
    }
    WFCUserInfoWarning_Exit();
}

static void WFCUserInfoWarning_Init(u32 message) {
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GX_ResetBankForBG();
    GX_ResetBankForSubBG();
    GX_SetBankForBG(GX_VRAM_BG_128_C);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GX_SetVisiblePlane(GX_PLANEMASK_BG1);
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x04000,
                     GX_BG_EXTPLTT_01);
    G2_BG1Mosaic(FALSE);
    G2_SetBG1Offset(0, 0);
    G2_BlendNone();
    WFCUserInfoWarning_LoadWindow();
    WFCUserInfoWarning_PrintMessage(message);
    GX_SetMasterBrightness(0);
    GXS_SetMasterBrightness(16);
}

static void WFCUserInfoWarning_LoadWindow(void) {
    void *file;
    NNSG2dCharacterData *chars;
    NNSG2dScreenData *screen;
    NNSG2dPaletteData *palette;
    NNSG2dPaletteCompressInfo *compressInfo;

    MIi_CpuClear32(0, G2_GetBG1CharPtr(), 0x4000);

    file = GFL_ArcSystemReadHeapNewLZ(ARCID_ERROR_WINDOW_GRA, ERROR_WINDOW_GRAPHIC_CHAR, FALSE, HEAPID_USER);
    if (NNS_G2dGetUnpackedBGCharacterData(file, &chars)) {
        DC_FlushRange(chars->pRawData, chars->szByte);
        MI_CpuCopy16(chars->pRawData, G2_GetBG1CharPtr(), chars->szByte);
    }
    GFL_HeapFree(file);

    file = GFL_ArcSystemReadHeapNewLZ(ARCID_ERROR_WINDOW_GRA, ERROR_WINDOW_GRAPHIC_SCRN, FALSE, HEAPID_USER);
    if (NNS_G2dGetUnpackedScreenData(file, &screen)) {
        DC_FlushRange(screen->rawData, screen->szByte);
        MI_CpuCopy16(screen->rawData, G2_GetBG1ScrPtr(), screen->szByte);
    }
    GFL_HeapFree(file);

    file = GFL_ArcSystemReadHeapNewLZ(ARCID_ERROR_WINDOW_GRA, ERROR_WINDOW_GRAPHIC_PLTT, FALSE, HEAPID_USER);
    NNS_G2dGetUnpackedPaletteCompressInfo(file, &compressInfo);
    if (NNS_G2dGetUnpackedPaletteData(file, &palette)) {
        DC_FlushRange(palette->pRawData, 0x20);
        MI_CpuCopy16(palette->pRawData, (void *)HW_BG_PLTT, 0x20);
    }
    GFL_HeapFree(file);
}

// Lays the text area's tiles out on the screen, and prints the message in them
static void WFCUserInfoWarning_PrintMessage(u32 message) {
    u16 *screen;
    int x;
    int y;
    u16 tile;
    GFLBitmap *bitmap;
    Font *font;
    MessageData *messageData;
    StringBuf *str;

    screen = G2_GetBG1ScrPtr();
    tile = ERROR_SCREEN_FIRST_TEXT_TILE;
    for (y = ERROR_SCREEN_TEXT_TOP; y < ERROR_SCREEN_TEXT_TOP + ERROR_SCREEN_TEXT_HEIGHT; y++) {
        for (x = ERROR_SCREEN_TEXT_LEFT; x < ERROR_SCREEN_TEXT_LEFT + ERROR_SCREEN_TEXT_WIDTH; x++) {
            screen[y * 32 + x] = tile;
            tile++;
        }
    }
    MIi_CpuClear16(ERROR_SCREEN_TEXT_BACKGROUND * 0x1111,
                   (u8 *)G2_GetBG1CharPtr() + ERROR_SCREEN_FIRST_TEXT_TILE * ERROR_SCREEN_TILE_SIZE,
                   ERROR_SCREEN_TEXT_WIDTH * ERROR_SCREEN_TEXT_HEIGHT * ERROR_SCREEN_TILE_SIZE);
    bitmap = GFL_BitmapWrapVRAM((u8 *)G2_GetBG1CharPtr() + ERROR_SCREEN_FIRST_TEXT_TILE * ERROR_SCREEN_TILE_SIZE,
                                ERROR_SCREEN_TEXT_WIDTH, ERROR_SCREEN_TEXT_HEIGHT, ERROR_SCREEN_TILE_SIZE, HEAPID_USER);
    font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_USER);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, MESSAGE_FILE_WIFI_ERROR, HEAPID_USER);
    str = GFL_MessageDataLoadStringBufferNew(messageData, message);
    GFL_TextRendererDrawToBitmapEx(bitmap, 0, 0, str, font, PRINT_COLOR(4, 11, ERROR_SCREEN_TEXT_BACKGROUND));
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
    GFL_FontFree(font);
    GFL_BitmapFree(bitmap);
}

// Clears the window and gives the banks back
static void WFCUserInfoWarning_Exit(void) {
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_BGSystemSetEnabledBGsB(0);
    MIi_CpuClear16(0, G2_GetBG1CharPtr(), 0x4000);
    MIi_CpuClear16(0, G2_GetBG1ScrPtr(), 0x800);
    MIi_CpuClear16(GX_RGB(31, 31, 31), (void *)HW_BG_PLTT, 0x20);
    GX_SetVisiblePlane(0);
    GX_ResetBankForSubBG();
    GX_ResetBankForBG();
    GX_SetMasterBrightness(0);
    GXS_SetMasterBrightness(0);
}
