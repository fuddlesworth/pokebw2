#include "types.h"
#include "entralink/entralink_rival_select.h"
#include "entralink/funfest_mission/funfest_mission_gimmick.h"
#include "entralink/funfest_mission/funfest_mission_hollow.h"
#include "field/actor/actor.h"
#include "field/map/map.h"
#include "gfl/gfl_random.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_save_control.h"
#include "system/system_link_festival.h"
#include "system/zone/zone_area_data.h"
#include "system/zone/zone_data.h"

RivalEntry *RivalSelect_GetEntry(FunfestGimmick *gimmick, u32 id) {
    RivalEntry *entries = LinkFestival_GetMissionWork(gimmick->festival)->hollows;
    return &entries[RivalSelect_FindEntryIndex(gimmick, id)];
}

void RivalSelect_SelectOtherRandom(FunfestGimmick *gimmick, u32 id) {
    u8 choices[FUNFEST_MISSION_HOLLOW_ENTRY_COUNT];
    int i;
    u8 current = RivalSelect_FindEntryIndex(gimmick, id);
    u8 count = 0;
    RivalEntry *entries = LinkFestival_GetMissionWork(gimmick->festival)->hollows;
    u8 choice;

    if (current == FUNFEST_MISSION_HOLLOW_ENTRY_COUNT) {
        return;
    }
    for (i = 0; i < FUNFEST_MISSION_HOLLOW_ENTRY_COUNT; i++) {
        if (current != i) {
            choices[count] = i;
            count++;
        }
    }
    entries[current].selected = 0;
    choice = choices[GFL_RandomLC(FUNFEST_MISSION_HOLLOW_ENTRY_COUNT - 1)];
    entries[choice].selected = 1;
}

BOOL RivalSelect_RemoveHollowActorIfMission(FunfestGimmick *gimmick) {
    if (FunfestMissionHollow_IsActive(gimmick)) {
        RivalSelect_RemoveHollowActor(gimmick);
    }
    return FALSE;
}

BOOL RivalSelect_RemoveHollowActor(FunfestGimmick *gimmick) {
    u8 rival;
    FieldActor *actor;

    if (AreaData_IsHiddenGrotto(ZoneData_GetAreaID(Field_GetPlayerStateZoneID(gimmick->field))) == TRUE) {
        rival = getHollowNumber(getHollow_RivalData(GameData_GetSaveControl(gimmick->gameData)));
        if (RivalSelect_IsSelectedAndActive(gimmick, rival) == TRUE) {
            actor = FindFieldActor(gimmick->actors, 0xe0);
            if (actor != NULL) {
                DeleteActor(actor);
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL RivalSelect_IsSelectedAndActive(FunfestGimmick *gimmick, u32 id) {
    RivalEntry *entries = LinkFestival_GetMissionWork(gimmick->festival)->hollows;
    int i;
    for (i = 0; i < FUNFEST_MISSION_HOLLOW_ENTRY_COUNT; i++) {
        if (entries[i].id == id && entries[i].selected == 1 && entries[i].active != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

void RivalSelect_SetActive(FunfestGimmick *gimmick, u32 id) {
    RivalEntry *entries = LinkFestival_GetMissionWork(gimmick->festival)->hollows;
    int i;
    for (i = 0; i < FUNFEST_MISSION_HOLLOW_ENTRY_COUNT; i++) {
        if (entries[i].id == id) {
            entries[i].active = 1;
        }
    }
}

u8 RivalSelect_FindEntryIndex(FunfestGimmick *gimmick, u32 id) {
    RivalEntry *entries = LinkFestival_GetMissionWork(gimmick->festival)->hollows;
    int i;
    for (i = 0; i < FUNFEST_MISSION_HOLLOW_ENTRY_COUNT; i++) {
        if (entries[i].id == id) {
            return i;
        }
    }
    return FUNFEST_MISSION_HOLLOW_ENTRY_COUNT;
}
