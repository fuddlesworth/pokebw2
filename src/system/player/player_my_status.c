// The ROM names this file mystatus.c.
#include "types.h"
#include "constants/version.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/ui/ui_string_tool.h"

// The player's name, IDs, gender, country and region (the ROM's string for the file, "mystatus.c"). The names of the
// fields are guessed; the accessors' names are swan's where it gives one.

u32 PlayerInfo_GetSize(void) {
    return sizeof(PlayerInfo);
}

PlayerInfo *PlayerInfo_Create(u32 heapId) {
    PlayerInfo *info = GFL_HeapAllocate(heapId, sizeof(PlayerInfo), FALSE, "mystatus.c", 52);
    PlayerInfo_Init(info);
    return info;
}

void PlayerInfo_Copy(const PlayerInfo *src, PlayerInfo *dest) {
    MI_CpuCopy8(src, dest, sizeof(PlayerInfo));
}

void PlayerInfo_Init(PlayerInfo *info) {
    MI_CpuFill8(info, 0, sizeof(PlayerInfo));
    info->region = 2;
    PlayerInfo_SetVersion(info, GAME_VERSION);
}

BOOL PlayerInfo_IsNameEmpty(const PlayerInfo *info) {
    int i;

    for (i = 0; i < 8; i++) {
        if (info->name[i] != 0) {
            return FALSE;
        }
    }
    return TRUE;
}

void copyTrainerName(PlayerInfo *info, const u16 *name) {
    wcharsncpy(name, info->name, 8);
}

void copyTrainerNameFromStringBuffer(PlayerInfo *info, const StringBuf *name) {
    GFL_StringBufStoreString(name, info->name, 8);
}

u16 *GetPlayerName(PlayerInfo *info) {
    return info->name;
}

void copyName(const u16 *src, u16 *dest, u32 n) {
    wcharsncpy(src, dest, n);
}

void textCopy(const u16 *src, StringBuf *dest) {
    GFL_StringBufLoadString(dest, src);
}

StringBuf *copyTrainerNameToNewStringBuffer(const u16 *name, u32 heapId) {
    StringBuf *buf = GFL_StringBufCreate(8, heapId);
    textCopy(name, buf);
    return buf;
}

void setIDAsUInt(PlayerInfo *info, u32 id) {
    info->id = id;
}

u32 getIDAsUInt(PlayerInfo *info) {
    return info->id;
}

u16 getTrainerID(PlayerInfo *info) {
    return info->id;
}

s32 PlayerInfo_GetProfileId(PlayerInfo *info) {
    return info->profileId;
}

void PlayerInfo_InitProfileId(PlayerInfo *info, s32 profileId) {
    if (info->profileId == 0) {
        info->profileId = profileId;
    }
}

void setTrainerGender(PlayerInfo *info, u32 gender) {
    info->gender = gender;
}

u32 getTrainerGender(const PlayerInfo *info) {
    return info->gender;
}

u8 PlayerInfo_GetUnionView(const PlayerInfo *info) {
    return info->unionView;
}

void PlayerInfo_SetUnionView(PlayerInfo *info, u8 value) {
    info->unionView = value;
}

u8 PlayerInfo_GetVersion(PlayerInfo *info) {
    return info->version;
}

void PlayerInfo_SetVersion(PlayerInfo *info, u8 value) {
    info->version = value;
}

u8 TrainerInfo_GetRegion(PlayerInfo *info) {
    return info->region;
}

void PlayerInfo_SetRegion(PlayerInfo *info, u8 value) {
    info->region = value;
}

u8 UnityTowerVisitor_GetCountry(PlayerInfo *info) {
    return info->country;
}

u8 UnityTowerVisitor_GetProvince(PlayerInfo *info) {
    return info->province;
}

void PlayerInfo_SetCountryAndProvince(PlayerInfo *info, int country, int province) {
    info->country = country;
    info->province = province;
}
