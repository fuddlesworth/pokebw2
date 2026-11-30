#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/net/net_gfl_net.h"
#include "nitro/os.h"
#include "wifi/battle_match/battle_match_status.h"

// The status a player of the Wi-Fi Club shows the friends. The ROM has no name for this file: it is named after
// Black and White's wifi_status.c, and the functions' names are ours

u32 WIFI_STATUS_GetWifiStatus(const WifiStatus *status) {
    return status->wifiStatus;
}

void WIFI_STATUS_SetWifiStatus(WifiStatus *status, u8 wifiStatus) {
    status->wifiStatus = wifiStatus;
}

u32 WIFI_STATUS_GetGameMode(const WifiStatus *status) {
    return status->gameMode;
}

void WIFI_STATUS_SetGameMode(WifiStatus *status, u8 gameMode) {
    status->gameMode = gameMode;
}

u8 WifiStatus_GetVoiceChatStatus(const WifiStatus *status) {
    return status->voiceChatStatus;
}

void WifiStatus_SetVoiceChatStatus(WifiStatus *status, u8 voiceChatStatus) {
    status->voiceChatStatus = voiceChatStatus;
}

BOOL WifiStatus_IsVoiceChatMac(const WifiStatus *my, const WifiStatus *friendStatus) {
    if (GFL_STD_MemCmp(my->myMac, friendStatus->voiceChatMac, WIFI_STATUS_MAC_SIZE) == 0) {
        return TRUE;
    }
    return FALSE;
}

void WifiStatus_SetVoiceChatMac(WifiStatus *my, const WifiStatus *friendStatus) {
    my->callCounter++;
    MI_CpuCopy8(friendStatus->myMac, my->voiceChatMac, WIFI_STATUS_MAC_SIZE);
}

void WifiStatus_ResetVoiceChatMac(WifiStatus *my) {
    u8 mac[WIFI_STATUS_MAC_SIZE] = { 0, 0, 0, 0, 0, 0 };

    MI_CpuCopy8(mac, my->voiceChatMac, WIFI_STATUS_MAC_SIZE);
}

void WIFI_STATUS_SetMyMac(WifiStatus *my) {
    OS_GetMacAddress(my->myMac);
}

BOOL WifiStatus_GetUseVoiceChat(const WifiStatus *status) {
    return status->useVoiceChat;
}

void WifiStatus_SetUseVoiceChat(WifiStatus *status, u8 useVoiceChat) {
    status->useVoiceChat = useVoiceChat;
}

u32 WIFI_STATUS_GetCallCounter(const WifiStatus *status) {
    return status->callCounter;
}
