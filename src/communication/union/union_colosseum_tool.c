// The colosseum's checks of who is here and ready, and the spots that its players stand on. The file's name is a
// guess: the ROM only shows that this is a file of its own, after union_eff.c, by the order of its tables in
// `.rodata`, which one file with union_eff.c's cannot give. Names are not swan's
#include "communication/union/union_colosseum_tool.h"
#include "types.h"
#include "communication/communication_comm_player.h"
#include "communication/union/union_colosseum.h"
#include "constants/zones.h"
#include "field/actor/actor.h"
#include "field/map/map.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "nitro/fx.h"
#include "system/player/player_my_status.h"

static u16 UnionEffect_GetMemberLook(PlayerInfo *info);

BOOL UnionEffect_AllColosseumMembersHere(UnionColosseum *colosseum) {
    int count = 0;
    int i;

    for (i = 0; i < COLOSSEUM_MEMBER_MAX; i++) {
        if (colosseum->members[i].present == 1) {
            count++;
        }
    }
    if (count >= GFL_NetGetNegotiatedCount()) {
        return TRUE;
    }
    return FALSE;
}

BOOL UnionEffect_AllColosseumCardsIn(UnionColosseum *colosseum) {
    int count = 0;
    int i;

    for (i = 0; i < COLOSSEUM_MEMBER_MAX; i++) {
        if (colosseum->cardReady[i] == 1) {
            count++;
        }
    }
    if (count >= GFL_NetGetNegotiatedCount()) {
        return TRUE;
    }
    return FALSE;
}

BOOL UnionEffect_AreColosseumPositionsReceived(UnionColosseum *colosseum) {
    if (colosseum->positionsReceived == 1) {
        return TRUE;
    }
    return FALSE;
}

void UnionEffect_ClearColosseumPositionsReceived(UnionColosseum *colosseum) {
    colosseum->positionsReceived = 0;
}

BOOL UnionEffect_GetEntrySpot(Field *field, u32 playerCount, u32 *index) {
    static const s16 spotsTwo[2][2] = { { 3, 5 }, { 9, 5 } };
    static const s16 spotsFour[4][2] = { { 3, 4 }, { 9, 6 }, { 3, 6 }, { 9, 4 } };
    FieldPlayer *player = Field_GetPlayer(field);
    FieldActor *actor;
    s16 x;
    s16 z;
    u32 i;

    *index = 0;
    actor = FieldPlayer_GetActor(player);
    x = GetGPositionX(actor);
    z = GetGPositionZ(actor);
    if (playerCount == 2) {
        for (i = 0; i < 2; i++) {
            if (x == spotsTwo[i][0] && z == spotsTwo[i][1]) {
                *index = i;
                return TRUE;
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (x == spotsFour[i][0] && z == spotsFour[i][1]) {
                *index = i;
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL UnionEffect_AreAllColosseumMembersLeaving(UnionColosseum *colosseum) {
    int count = 0;
    int i;
    u8 mask = colosseum->entryMask;

    for (i = 0; i < 4; i++) {
        if (colosseum->leaving[i] == 1) {
            count++;
        }
    }
    if (count >= GFL_NetGetNegotiatedCount() || count >= MATH_CountPopulation(mask)) {
        return TRUE;
    }
    return FALSE;
}

BOOL UnionEffect_IsAnyColosseumMemberLeaving(UnionColosseum *colosseum) {
    int i;

    for (i = 0; i < 4; i++) {
        if (colosseum->leaving[i] == 1) {
            return TRUE;
        }
    }
    return FALSE;
}

static inline BOOL UnionEffect_IsOnSpot(const s16 (*spots)[2], int count, int x, int z) {
    int i;

    for (i = 0; i < count; i++) {
        if (x == spots[i][0] && z == spots[i][1]) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL UnionEffect_IsOnSeatSpot(Field *field) {
    static const s16 spotsA[5][2] = { { 0x48, 0xa8 }, { 0x58, 0xa8 }, { 0x68, 0xa8 }, { 0x78, 0xa8 }, { 0x88, 0xa8 } };
    static const s16 spotsB[5][2] = { { 0x48, 0xa8 }, { 0x58, 0xa8 }, { 0x68, 0xa8 }, { 0x78, 0xa8 }, { 0x88, 0xa8 } };
    const s16(*spots)[2];
    VecFx32 pos;
    int i;
    int count;

    FieldPlayer_GetWPosition(Field_GetPlayer(field), &pos);
    pos.x >>= 12;
    pos.z >>= 12;
    if (Field_GetPlayerStateZoneID(field) == ZONE_UNION_ROOM_COLOSSEUM) {
        spots = spotsA;
        count = 5;
    } else {
        spots = spotsB;
        count = 5;
    }
    for (i = 0; i < count; i++) {
        if (pos.x == spots[i][0] && pos.z == spots[i][1]) {
            return TRUE;
        }
    }
    return FALSE;
}

void UnionEffect_UpdateColosseumCommPlayers(UnionColosseum *colosseum) {
    ColosseumChoice choice;
    u8 self = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    int i;

    for (i = 0; i < COLOSSEUM_MEMBER_MAX; i++) {
        if (self == i) {
            continue;
        }
        if (Colosseum_TakeChoice(colosseum, i, &choice) != 1) {
            continue;
        }
        if (CommPlayer_IsActive(colosseum->commPlayer, i) == FALSE) {
            CommPlayer_Add(colosseum->commPlayer, i, UnionEffect_GetMemberLook(&colosseum->members[i].info),
                           (CommPlayerStatus *)&choice);
        } else {
            CommPlayer_SetStatus(colosseum->commPlayer, i, (CommPlayerStatus *)&choice);
        }
    }
}

static u16 UnionEffect_GetMemberLook(PlayerInfo *info) {
    u32 look = PlayerInfo_GetVersion(info);
    u32 gender = getTrainerGender(info);

    if ((u8)(look + 0xea) <= 1) {
        if (gender == GENDER_MALE) {
            return 0xe7;
        }
        return 0xf0;
    }
    if (gender == GENDER_MALE) {
        return 1;
    }
    return 4;
}
