#include "types.h"
#include "constants/language.h"
#include "constants/version.h"
#include "gfl/gfl_gf_standard.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/ui/ui_string_tool.h"
#include "wifi/device/device_dpw_profile.h"

void DpwProfile_Fill(Dpw_Common_Profile *profile, PlayerInfo *playerInfo) {
    MI_CpuFill8(profile, 0, sizeof(Dpw_Common_Profile));
    profile->version = GAME_VERSION;
    profile->language = GAME_LANGUAGE;
    profile->country = UnityTowerVisitor_GetCountry(playerInfo);
    profile->region = UnityTowerVisitor_GetProvince(playerInfo);
    profile->playerId = getIDAsUInt(playerInfo);
    wcharsncpy(GetPlayerName(playerInfo), profile->playerName, 8);
    profile->unk18 = 0;
    profile->mailAddr[0] = '\0';
    profile->unk5C = 0;
}
