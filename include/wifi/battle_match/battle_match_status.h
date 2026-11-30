#ifndef POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_STATUS_H
#define POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_STATUS_H

// What a player of the Wi-Fi Club tells the friends through the friend list's status data (overlay 173).
// event_wificlub.c allocates the player's own and keeps it over the Wi-Fi Club's applications. The ROM has no name for
// the file: the names follow Black and White's wifi_status.c as far as known, and which of the two bytes is the status
// and which the game mode is a guess

#include "types.h"

#define WIFI_STATUS_MAC_SIZE 6

// The game modes of a status (WIFI_STATUS_GetGameMode) that have a name. The eight battles follow
// WIFI_P2P_MATCH_GAME_MODE_BATTLE, by battle mode and rule
// 1 is never set
enum {
    WIFI_P2P_MATCH_GAME_MODE_NONE = 0,
    WIFI_P2P_MATCH_GAME_MODE_WAIT = 2,
    WIFI_P2P_MATCH_GAME_MODE_CALL,
    WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT = 4,
    WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER,
    WIFI_P2P_MATCH_GAME_MODE_TRADE,
    WIFI_P2P_MATCH_GAME_MODE_BATTLE,
};
#define WIFI_P2P_MATCH_GAME_MODE_MAX 15

typedef struct {
    // The GameSpy profile ID
    s32 profileId;
    u32 trainerId;
    // The MAC address of the friend the player is in a voice chat with
    u8 voiceChatMac[WIFI_STATUS_MAC_SIZE];
    u8 myMac[WIFI_STATUS_MAC_SIZE];
    u8 trainerView;
    u8 version;
    u8 language;
    u8 gameMode;
    u8 wifiStatus;
    u8 country;
    u8 province;
    u8 unk1B_0 : 1;
    u8 voiceChatStatus : 1;
    u8 gender : 2;
    u8 useVoiceChat : 1;
    u8 unk1B_5 : 3;
    // How many times the player has set a voice chat partner
    u8 callCounter;
    u8 padding1D[3];
} WifiStatus;

u32 WIFI_STATUS_GetWifiStatus(const WifiStatus *status);
void WIFI_STATUS_SetWifiStatus(WifiStatus *status, u8 wifiStatus);
u32 WIFI_STATUS_GetGameMode(const WifiStatus *status);
void WIFI_STATUS_SetGameMode(WifiStatus *status, u8 gameMode);
u8 WifiStatus_GetVoiceChatStatus(const WifiStatus *status);
void WifiStatus_SetVoiceChatStatus(WifiStatus *status, u8 voiceChatStatus);
// Whether the friend is in a voice chat with the player
BOOL WifiStatus_IsVoiceChatMac(const WifiStatus *my, const WifiStatus *friendStatus);
void WifiStatus_SetVoiceChatMac(WifiStatus *my, const WifiStatus *friendStatus);
void WifiStatus_ResetVoiceChatMac(WifiStatus *my);
void WIFI_STATUS_SetMyMac(WifiStatus *my);
BOOL WifiStatus_GetUseVoiceChat(const WifiStatus *status);
void WifiStatus_SetUseVoiceChat(WifiStatus *status, u8 useVoiceChat);
u32 WIFI_STATUS_GetCallCounter(const WifiStatus *status);

#endif // POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_STATUS_H
