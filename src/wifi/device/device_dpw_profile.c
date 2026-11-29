#include "types.h"
#include "app/unity_tower/unity_tower.h"
#include "constants/language.h"
#include "constants/version.h"
#include "gfl/gfl_dpw_profile.h"
#include "gfl/gfl_std.h"
#include "save/save_player_info.h"
#include "system/ui/ui_string_tool.h"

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
