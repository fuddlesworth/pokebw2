#include "types.h"
#include "constants/arc.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_wm_icon.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/net/net_define.h"
#include "wifi/device/device_net_device_irc.h"
#include "wifi/device/device_net_device_wifi.h"
#include "wifi/device/device_net_device_wireless.h"

// What the game gives the network library: the Wi-Fi icon's files, the device of each kind of connection with the
// overlays it needs, the network's step of each frame and the kind of the game commands. The ROM has no string for
// the file, so the name is a guess. getWifiIconNarcIdxNumber is swan's name.

// The field's overlays 12 and 27 make room for the Wi-Fi library's 11 and 29, and the GTS's 189
#define OVERLAY_DWC_WRAPPER OVERLAY_ID(11)
#define OVERLAY_NET_WIRELESS OVERLAY_ID(30)
#define OVERLAY_NET_IRC OVERLAY_ID(31)

static u8 sSkipFrame;

u32 getWifiIconNarcIdxNumber(void) {
    return ARCID_WM_ICON;
}

void WmIconFiles_Init(WmIconFiles *files) {
    files->chars[0] = 2;
    files->chars[1] = 4;
    files->pltt = 1;
}

const GFLNetDevTable *NetDefine_LoadDevice(int type) {
    switch (type) {
    case GFL_NET_TYPE_WIFI_GTS:
        GFL_OvlUnload(OVERLAY_ID(12));
        GFL_OvlUnload(OVERLAY_ID(27));
        GFL_OvlLoad(OVERLAY_DWC_WRAPPER);
        GFL_OvlLoad(OVERLAY_ID(29));
        GFL_OvlLoad(OVERLAY_ID(189));
        return NetDevWifi_GetTable();
    case GFL_NET_TYPE_WIFI:
        GFL_OvlUnload(OVERLAY_ID(12));
        GFL_OvlUnload(OVERLAY_ID(27));
        GFL_OvlLoad(OVERLAY_DWC_WRAPPER);
        GFL_OvlLoad(OVERLAY_ID(29));
        return NetDevWifi_GetTable();
    case GFL_NET_TYPE_WIFI_LOBBY:
        GFL_OvlUnload(OVERLAY_ID(12));
        GFL_OvlUnload(OVERLAY_ID(27));
        GFL_OvlLoad(OVERLAY_DWC_WRAPPER);
        GFL_OvlLoad(OVERLAY_ID(29));
        return NetDevWifi_GetTable();
    case GFL_NET_TYPE_WIRELESS:
    case GFL_NET_TYPE_WIRELESS_LISTEN:
        GFL_OvlLoad(OVERLAY_NET_WIRELESS);
        return NetDevWireless_GetTable();
    case GFL_NET_TYPE_IRC:
    case GFL_NET_TYPE_IRC_WIRELESS:
        GFL_OvlLoad(OVERLAY_NET_IRC);
        return NetDevIrc_GetTable();
    }
    return NULL;
}

void NetDefine_UnloadDevice(int type) {
    switch (type) {
    case GFL_NET_TYPE_WIFI_GTS:
        GFL_OvlUnload(OVERLAY_ID(189));
        GFL_OvlUnload(OVERLAY_DWC_WRAPPER);
        GFL_OvlUnload(OVERLAY_ID(29));
        GFL_OvlLoad(OVERLAY_ID(12));
        GFL_OvlLoad(OVERLAY_ID(27));
        break;
    case GFL_NET_TYPE_WIFI:
        GFL_OvlUnload(OVERLAY_DWC_WRAPPER);
        GFL_OvlUnload(OVERLAY_ID(29));
        GFL_OvlLoad(OVERLAY_ID(12));
        GFL_OvlLoad(OVERLAY_ID(27));
        break;
    case GFL_NET_TYPE_WIFI_LOBBY:
        GFL_OvlUnload(OVERLAY_DWC_WRAPPER);
        GFL_OvlUnload(OVERLAY_ID(29));
        GFL_OvlLoad(OVERLAY_ID(12));
        GFL_OvlLoad(OVERLAY_ID(27));
        break;
    case GFL_NET_TYPE_WIRELESS:
    case GFL_NET_TYPE_WIRELESS_LISTEN:
        GFL_OvlUnload(OVERLAY_NET_WIRELESS);
        break;
    case GFL_NET_TYPE_IRC:
    case GFL_NET_TYPE_IRC_WIRELESS:
        GFL_OvlUnload(OVERLAY_NET_IRC);
        break;
    }
}

void NetDefine_Update(void) {
    if (GFL_NetGetGameCommandBase() == 0x35) {
        if (!sSkipFrame) {
            sSkipFrame = GFL_NetMainWhileWaiting();
        } else {
            sSkipFrame = FALSE;
        }
    } else {
        GFL_NetMainWhileWaiting();
    }
}

BOOL GflNet_IsWifiGameKind(void) {
    // The battle kinds whose command bases are named. The rest, 0xd to 0x10, 0x1c, 0x26 and 0x30, are also bases of
    // games that fight over the network, which no list in the tree names; 0x1c is IrcBattleMatch's trade mode and
    // 0x26 its multi mode
    switch (GFL_NetGetGameCommandBase()) {
    case GFL_NET_GAME_COMMAND_IR_BATTLE:
    case 0xd:
    case 0xe:
    case 0xf:
    case 0x10:
    case 0x1c:
    case GFL_NET_GAME_COMMAND_LIVE_BATTLE_IR:
    case GFL_NET_GAME_COMMAND_IR_MULTI_BATTLE:
    case 0x26:
    case 0x30:
        return TRUE;
    }
    return FALSE;
}
