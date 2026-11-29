// The ROM names this file infowin.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "nitro/math.h"
#include "nitro/os.h"
#include "nitro/rtc.h"
#include "system/game/game_data.h"
#include "system/net/net_game_beacon.h"
#include "system/ui/ui_info_window.h"

// The information bar along the top of a screen: the clock, the wireless and Wi-Fi icons, the signal strength and the
// battery. Update reads their state and sets a flag for each part that changed, and a VBlank task draws the flagged
// parts into the BG's screen. The names are ours

// The parts to draw, which the VBlank task clears by subtracting them once drawn. 0x2 is set with the rest but
// draws nothing
#define INFO_WINDOW_DRAW_CLOCK 0x1
#define INFO_WINDOW_DRAW_WIRELESS 0x4
#define INFO_WINDOW_DRAW_WIFI 0x8
#define INFO_WINDOW_DRAW_SIGNAL 0x10
#define INFO_WINDOW_DRAW_BATTERY 0x20
#define INFO_WINDOW_DRAW_ALL 0x3f
// The state the icons show
#define INFO_WINDOW_WIRELESS_ON 0x200
#define INFO_WINDOW_SIGNAL_ON 0x400
#define INFO_WINDOW_SIGNAL_BLINK 0x800
#define INFO_WINDOW_BEACON_FOUND 0x1000

// The tiles the bar takes at the end of the BG's characters
#define INFO_WINDOW_CHAR_SIZE 0x1000

typedef struct {
    u32 charBase;
    u16 flags;
    u8 bg;
    u8 palette;
    // The frame of the signal icon's blinking, 5 cycles of 16 frames, the last of them dark
    u8 blinkFrame;
    WifiList *wifiList;
    // Whether the bar shows other players' beacons in the signal icon
    BOOL showBeacons;
    // Whether the colon of the clock is lit, which it is every other second
    BOOL colon;
    BOOL pm;
    u8 minute;
    u8 hour;
    u8 batteryTimer;
    u8 batteryLevel;
    // Which of the Wi-Fi icon's tiles and colors it shows
    int wifiIcon;
    TCB *vblankTask;
} InfoWindow;

static void InfoWindow_VBlankTask(TCB *tcb, void *data);
static void InfoWindow_LoadScreen(u16 tile, u8 palette, u8 x, u8 y, u8 width, u8 height);
static void InfoWindow_LoadPalette(u16 color, const u16 *colors, u16 count);
static void InfoWindow_LoadGraphics(u8 bg, u8 palette, HeapID heapId);
static void InfoWindow_UpdateClock(void);

static const u16 sBatteryColor[] = { 0x7fff, 0x0020 };
static const u16 sWirelessTiles[] = { 0x48, 0x48 };
static const u16 sWirelessColors[][2] = {
    { 0x18c6, 0x2529 },
    { 0x4e73, 0x7fff },
};
static const u16 sSignalColors[][2] = {
    { 0x18c6, 0x2529 },
    { 0x4e73, 0x7fff },
};
static const u16 sWifiTiles[] = { 0x28, 0x28, 0x28, 0x28, 0x28 };
static const u16 sWifiColors[][2] = {
    { 0x18c6, 0x2529 }, { 0x4e73, 0x7fff }, { 0x0850, 0x109f }, { 0x0170, 0x02df }, { 0x4100, 0x7e00 },
};

static InfoWindow *sInfoWindow;

static inline BOOL InfoWin_IsFlagSet(u16 flag) {
    return (sInfoWindow->flags & flag) ? TRUE : FALSE;
}

static inline const u16 *InfoWindow_GetSignalColors(u8 on) {
    return sSignalColors[on];
}

void InfoWindow_Init(u8 bg, u8 palette, GameData *gameData, HeapID heapId) {
    sInfoWindow = GFL_HeapAllocate(heapId, sizeof(InfoWindow), FALSE, "infowin.c", 259);
    MI_CpuFill8(sInfoWindow, 0, sizeof(InfoWindow));
    sInfoWindow->bg = bg;
    sInfoWindow->palette = palette;
    InfoWindow_LoadGraphics(bg, palette, heapId);
    sInfoWindow->vblankTask = GFL_VBlankTCBAdd(InfoWindow_VBlankTask, sInfoWindow, 1);
    sInfoWindow->wifiIcon = 0;
    sInfoWindow->batteryLevel = GCTX_HIDGetBatteryLevel();
    if (gameData != NULL) {
        sInfoWindow->wifiList = GameData_GetWifiList(gameData);
        sInfoWindow->showBeacons = GameData_IsCGearOn(gameData);
    } else {
        sInfoWindow->wifiList = NULL;
        sInfoWindow->showBeacons = FALSE;
    }
    sInfoWindow->blinkFrame = 0;
    InfoWindow_Update();
    sInfoWindow->flags = INFO_WINDOW_DRAW_ALL;
}

void InfoWindow_Update(void) {
    BOOL connected = FALSE;
    u8 connectNumber = 0;
    GFLNetInitData *netInit = NULL;
    u32 status;
    int beacon;
    u8 batteryLevel;

    if (sInfoWindow == NULL) {
        return;
    }
    InfoWindow_UpdateClock();
    sInfoWindow->batteryTimer++;
    if (sInfoWindow->batteryTimer > 60) {
        batteryLevel = GCTX_HIDGetBatteryLevel();
        if (sInfoWindow->batteryLevel != batteryLevel) {
            sInfoWindow->batteryLevel = batteryLevel;
            sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_BATTERY;
        }
        sInfoWindow->batteryTimer = 0;
    }
    if (GFL_NetIsInitialized() == TRUE) {
        netInit = GFL_NetGetInitData();
        connectNumber = GFL_NetGetNegotiatedCount();
        if (GFL_NetIsWifi() == TRUE) {
            connected = TRUE;
        }
    }

    if (connectNumber < 2 && connected == FALSE) {
        status = WirelessScanDwc_GetStatus(sInfoWindow->wifiList);
        beacon = 0;
        if (sInfoWindow->showBeacons == TRUE && GameBeaconSystem_GetNextNew(&beacon) != 30) {
            sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_SIGNAL;
            sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_BEACON_FOUND;
        } else {
            sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_SIGNAL;
            sInfoWindow->flags = sInfoWindow->flags & (0xffff ^ INFO_WINDOW_BEACON_FOUND);
        }
        if (!(status & 0x2) && InfoWin_IsFlagSet(INFO_WINDOW_WIRELESS_ON) == TRUE) {
            sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_WIRELESS;
            sInfoWindow->flags = sInfoWindow->flags & (0xffff ^ INFO_WINDOW_WIRELESS_ON);
        }
        if (status & 0x3c) {
            if (status & 0xc) {
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_SIGNAL;
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_SIGNAL_ON;
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_SIGNAL_BLINK;
            } else if (InfoWin_IsFlagSet(INFO_WINDOW_SIGNAL_ON) == FALSE) {
                sInfoWindow->blinkFrame = 0;
                sInfoWindow->flags = sInfoWindow->flags & (0xffff ^ INFO_WINDOW_SIGNAL_BLINK);
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_SIGNAL;
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_SIGNAL_ON;
            }
        } else if (InfoWin_IsFlagSet(INFO_WINDOW_SIGNAL_ON) == TRUE) {
            sInfoWindow->blinkFrame = 0;
            sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_SIGNAL;
            sInfoWindow->flags = sInfoWindow->flags & (0xffff ^ INFO_WINDOW_SIGNAL_ON);
            sInfoWindow->flags = sInfoWindow->flags & (0xffff ^ INFO_WINDOW_SIGNAL_BLINK);
        }
        if (status & 0x3c0) {
            if (sInfoWindow->wifiIcon == 0) {
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_WIFI;
                sInfoWindow->wifiIcon = 1;
            }
        } else if (sInfoWindow->wifiIcon != 0) {
            sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_WIFI;
            sInfoWindow->wifiIcon = 0;
        }
    } else if (netInit != NULL) {
        if (netInit->bNetType == GFL_NET_TYPE_IRC) {
            if (InfoWin_IsFlagSet(INFO_WINDOW_WIRELESS_ON) == FALSE) {
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_WIRELESS;
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_WIRELESS_ON;
            }
        } else if (InfoWin_IsFlagSet(INFO_WINDOW_WIRELESS_ON) == TRUE) {
            sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_WIRELESS;
            sInfoWindow->flags = sInfoWindow->flags & (0xffff ^ INFO_WINDOW_WIRELESS_ON);
        }
        if (netInit->bNetType == GFL_NET_TYPE_WIRELESS || netInit->bNetType == GFL_NET_TYPE_IRC_WIRELESS ||
            netInit->bNetType == GFL_NET_TYPE_WIRELESS_LISTEN) {
            if (InfoWin_IsFlagSet(INFO_WINDOW_SIGNAL_ON) == FALSE) {
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_SIGNAL;
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_SIGNAL_ON;
                sInfoWindow->flags = sInfoWindow->flags & (0xffff ^ INFO_WINDOW_SIGNAL_BLINK);
                sInfoWindow->blinkFrame = 0;
            }
            if (netInit->gameCommandBase == 0x35) {
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_SIGNAL;
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_SIGNAL_ON;
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_SIGNAL_BLINK;
            }
        } else if (InfoWin_IsFlagSet(INFO_WINDOW_SIGNAL_ON) == TRUE) {
            sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_SIGNAL;
            sInfoWindow->flags = sInfoWindow->flags & (0xffff ^ INFO_WINDOW_SIGNAL_ON);
            sInfoWindow->flags = sInfoWindow->flags & (0xffff ^ INFO_WINDOW_SIGNAL_BLINK);
            sInfoWindow->blinkFrame = 0;
        }
        if (netInit->bNetType == GFL_NET_TYPE_WIFI || netInit->bNetType == GFL_NET_TYPE_WIFI_LOBBY ||
            netInit->bNetType == GFL_NET_TYPE_WIFI_GTS) {
            if (sInfoWindow->wifiIcon == 0) {
                sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_WIFI;
                sInfoWindow->wifiIcon = 1;
            }
        } else if (sInfoWindow->wifiIcon != 0) {
            sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_WIFI;
            sInfoWindow->wifiIcon = 0;
        }
    }
}

void InfoWindow_Exit(void) {
    if (sInfoWindow != NULL) {
        GFL_TCBRemove(sInfoWindow->vblankTask);
        GFL_BGSystemFreeCharMemory(sInfoWindow->bg, sInfoWindow->charBase, INFO_WINDOW_CHAR_SIZE);
        GFL_HeapFree(sInfoWindow);
        sInfoWindow = NULL;
    }
}

static void InfoWindow_VBlankTask(TCB *tcb, void *data) {
    BOOL redraw = FALSE;
    BOOL on;
    u8 lit;
    u8 frame, cycle, brightness, level;

    if (sInfoWindow == NULL) {
        return;
    }
    if (sInfoWindow->flags & INFO_WINDOW_DRAW_CLOCK) {
        u16 clock[10];
        if (sInfoWindow->hour < 10) {
            clock[0] = sInfoWindow->charBase + ((sInfoWindow->palette << 12) + 0xf);
            clock[5] = sInfoWindow->charBase + ((sInfoWindow->palette << 12) + 0x1f);
        } else {
            clock[0] = sInfoWindow->charBase + ((sInfoWindow->palette << 12) + (sInfoWindow->hour / 10 + 1));
            clock[5] = clock[0] + 0x10;
        }
        clock[1] = sInfoWindow->charBase + ((sInfoWindow->palette << 12) + (sInfoWindow->hour % 10 + 1));
        clock[2] = sInfoWindow->charBase + ((sInfoWindow->palette << 12) + (sInfoWindow->colon ? 0xb : 0xf));
        clock[3] = sInfoWindow->charBase + ((sInfoWindow->palette << 12) + (sInfoWindow->minute / 10 + 1));
        clock[4] = sInfoWindow->charBase + ((sInfoWindow->palette << 12) + (sInfoWindow->minute % 10 + 1));
        clock[6] = clock[1] + 0x10;
        clock[7] = sInfoWindow->charBase + ((sInfoWindow->palette << 12) + (sInfoWindow->colon ? 0x1b : 0x1f));
        clock[8] = clock[3] + 0x10;
        clock[9] = clock[4] + 0x10;
        GFL_BGSystemLoadScriptArea(sInfoWindow->bg, 1, 0, 5, 2, clock, 0, 0, 5, 2);
        redraw = TRUE;
        sInfoWindow->flags -= INFO_WINDOW_DRAW_CLOCK;
    }
    if (sInfoWindow->flags & INFO_WINDOW_DRAW_WIRELESS) {
        lit = InfoWin_IsFlagSet(INFO_WINDOW_WIRELESS_ON);
        InfoWindow_LoadScreen(sWirelessTiles[lit], sInfoWindow->palette, 9, 0, 3, 2);
        InfoWindow_LoadPalette(6, sWirelessColors[lit], 2);
        redraw = TRUE;
        sInfoWindow->flags -= INFO_WINDOW_DRAW_WIRELESS;
    }
    if (sInfoWindow->flags & INFO_WINDOW_DRAW_WIFI) {
        InfoWindow_LoadScreen(sWifiTiles[sInfoWindow->wifiIcon], sInfoWindow->palette, 13, 0, 6, 2);
        InfoWindow_LoadPalette(8, sWifiColors[sInfoWindow->wifiIcon], 2);
        redraw = TRUE;
        sInfoWindow->flags -= INFO_WINDOW_DRAW_WIFI;
    }
    if (sInfoWindow->flags & INFO_WINDOW_DRAW_SIGNAL) {
        u16 blinkColors[2];
        InfoWindow_LoadScreen(0x20, sInfoWindow->palette, 19, 0, 7, 2);
        on = FALSE;

        if (sInfoWindow->flags & INFO_WINDOW_SIGNAL_BLINK) {
            if (GCTX_HIDGetUpdateRate() == 30) {
                sInfoWindow->blinkFrame += 2;
            } else {
                sInfoWindow->blinkFrame += 1;
            }
            if (sInfoWindow->blinkFrame >= 80) {
                sInfoWindow->blinkFrame = 0;
            }
            frame = sInfoWindow->blinkFrame % 16;
            cycle = sInfoWindow->blinkFrame / 16;
            if (cycle < 4) {
                brightness = 8 - MATH_ABS(frame - 8);
                level = brightness * 13 / 8 + 6;
                blinkColors[0] = GX_RGB(level, level, level);
                level = brightness * 22 / 8 + 9;
                blinkColors[1] = GX_RGB(level, level, level);
                InfoWindow_LoadPalette(10, blinkColors, 2);
            } else {
                InfoWindow_LoadPalette(10, sSignalColors[0], 2);
            }
        } else {
            if (sInfoWindow->flags & (INFO_WINDOW_SIGNAL_ON | INFO_WINDOW_BEACON_FOUND)) {
                on = TRUE;
            }
            InfoWindow_LoadPalette(10, InfoWindow_GetSignalColors(on), 2);
        }
        redraw = TRUE;
        sInfoWindow->flags -= INFO_WINDOW_DRAW_SIGNAL;
    }
    if (sInfoWindow->flags & INFO_WINDOW_DRAW_BATTERY) {
        u16 batteryTiles[6] = { 0x40, 0x41, 0x42, 0x43, 0x44, 0x45 };
        u8 dsiBatteryLevels[6] = { 0, 0, 1, 1, 2, 3 };
        u16 battery[4];

        if (OS_IsRunOnTwl()) {
            level = dsiBatteryLevels[sInfoWindow->batteryLevel];
        } else if (sInfoWindow->batteryLevel == 5) {
            level = 5;
        } else {
            level = 4;
        }
        battery[0] = sInfoWindow->charBase + ((sInfoWindow->palette << 12) + batteryTiles[level]);
        battery[2] = battery[0] + 0x10;
        battery[1] = battery[0] + 0x400;
        battery[3] = battery[2] + 0x400;
        GFL_BGSystemLoadScriptArea(sInfoWindow->bg, 28, 0, 2, 2, battery, 0, 0, 2, 2);
        InfoWindow_LoadPalette(13, sBatteryColor, 1);
        redraw = TRUE;
        sInfoWindow->flags -= INFO_WINDOW_DRAW_BATTERY;
    }
    if (redraw == TRUE) {
        GFL_BGSystemLoadScript(sInfoWindow->bg);
    }
}

static void InfoWindow_LoadScreen(u16 tile, u8 palette, u8 x, u8 y, u8 width, u8 height) {
    u16 screen[14];
    u8 i, j;

    for (i = 0; i < width; i++) {
        for (j = 0; j < height; j++) {
            screen[i + j * width] = sInfoWindow->charBase + (tile + (palette << 12) + i + j * 16);
        }
    }
    GFL_BGSystemLoadScriptArea(sInfoWindow->bg, x, y, width, height, screen, 0, 0, width, height);
}

static void InfoWindow_LoadPalette(u16 color, const u16 *colors, u16 count) {
    u16 size = count * sizeof(u16);
    u16 offset = (color + sInfoWindow->palette * 16) * sizeof(u16);

    GFL_BGSystemUploadStdPalette(sInfoWindow->bg, colors, size, offset);
}

static void InfoWindow_LoadGraphics(u8 bg, u8 palette, HeapID heapId) {
    u32 paletteType = PALTYPE_MAIN_BG;
    ArcTool *arc;

    // BGs 4 to 7 are the sub engine's
    if (bg > 3) {
        paletteType = PALTYPE_SUB_BG;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_INFOWIN, heapId);
    sInfoWindow->charBase = GFL_BGSystemAllocChar(bg, INFO_WINDOW_CHAR_SIZE, TRUE);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, paletteType, palette * 32, 32, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 1, bg, sInfoWindow->charBase, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemFillScriptArea(bg, sInfoWindow->charBase + 0xf, 0, 0, 32, 1, palette);
    GFL_BGSystemFillScriptArea(bg, sInfoWindow->charBase + 0x1f, 0, 1, 32, 1, palette);
    GFL_BGSystemLoadScript(bg);
}

static void InfoWindow_UpdateClock(void) {
    RTCTime time;
    BOOL colon;

    RTC_GetCachedTime(&time);
    colon = time.second & 1;
    if (time.hour != sInfoWindow->hour) {
        sInfoWindow->hour = time.hour;
        if (sInfoWindow->hour >= 12) {
            sInfoWindow->pm = TRUE;
        } else {
            sInfoWindow->pm = FALSE;
        }
        sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_CLOCK;
    }
    if (time.minute != sInfoWindow->minute) {
        sInfoWindow->minute = time.minute;
        sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_CLOCK;
    }
    if (colon != sInfoWindow->colon) {
        sInfoWindow->colon = colon;
        sInfoWindow->flags = sInfoWindow->flags | INFO_WINDOW_DRAW_CLOCK;
    }
}
