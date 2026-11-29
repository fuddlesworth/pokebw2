#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/net/net_gfl_net.h"
#include "nitro/os.h"
#include "wifi/battle_match/battle_match_status.h"

// The status a player of the Wi-Fi Club shows the friends. The ROM has no name for this file: it is named after
// Black and White's wifi_status.c, and the functions' names are ours

u32 WIFI_STATUS_GetWifiStatus(const WIFI_STATUS *status) {
    return status->wifiStatus;
}

void WIFI_STATUS_SetWifiStatus(WIFI_STATUS *status, u8 wifiStatus) {
    status->wifiStatus = wifiStatus;
}

u32 WIFI_STATUS_GetGameMode(const WIFI_STATUS *status) {
    return status->gameMode;
}

void WIFI_STATUS_SetGameMode(WIFI_STATUS *status, u8 gameMode) {
    status->gameMode = gameMode;
}

u8 WIFI_STATUS_GetVChatStatus(const WIFI_STATUS *status) {
    return status->voiceChatStatus;
}

void WIFI_STATUS_SetVChatStatus(WIFI_STATUS *status, u8 voiceChatStatus) {
    status->voiceChatStatus = voiceChatStatus;
}

BOOL WIFI_STATUS_IsVChatMac(const WIFI_STATUS *my, const WIFI_STATUS *friendStatus) {
    if (GFL_STD_MemCmp(my->myMac, friendStatus->voiceChatMac, WIFI_STATUS_MAC_SIZE) == 0) {
        return TRUE;
    }
    return FALSE;
}

void WIFI_STATUS_SetVChatMac(WIFI_STATUS *my, const WIFI_STATUS *friendStatus) {
    my->callCounter++;
    MI_CpuCopy8(friendStatus->myMac, my->voiceChatMac, WIFI_STATUS_MAC_SIZE);
}

void WIFI_STATUS_ResetVChatMac(WIFI_STATUS *my) {
    u8 mac[WIFI_STATUS_MAC_SIZE] = { 0, 0, 0, 0, 0, 0 };

    MI_CpuCopy8(mac, my->voiceChatMac, WIFI_STATUS_MAC_SIZE);
}

void WIFI_STATUS_SetMyMac(WIFI_STATUS *my) {
    OS_GetMacAddress(my->myMac);
}

BOOL WIFI_STATUS_GetUseVChat(const WIFI_STATUS *status) {
    return status->useVChat;
}

void WIFI_STATUS_SetUseVChat(WIFI_STATUS *status, u8 useVChat) {
    status->useVChat = useVChat;
}

u32 WIFI_STATUS_GetCallCounter(const WIFI_STATUS *status) {
    return status->callCounter;
}
