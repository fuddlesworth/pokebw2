// The actors of the Union Room's players heard: for every member of a beacon's entry an actor on the field, made when
// the member is new, run by its step (a row of begin, run and end functions) and freed when the entry times out.
// The file's name is a guess: the ROM only shows that this is a file of its own, before union_oneself.c, by the
// assert file names ("" and "0") that its `.data` holds a second time. Names are not swan's
#include "communication/union/union_actor.h"
#include "types.h"
#include "communication/union/union_comm.h"
#include "communication/union/union_effect.h"
#include "communication/union/union_message.h"
#include "communication/union/union_oneself.h"
#include "constants/directions.h"
#include "constants/zones.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/field_internal.h"
#include "field/map/map.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/net/net_gfl_net.h"
#include "nitro/os.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/net/net_union_view.h"
#include "system/save_data/save_data_save_control.h"

#define UNION_ACTOR_ID_MEMBER_BASE 0x20

// The sequences of the actor steps, UnionActorSlot.seq: what each step waits for

// Show the actor at its spot with its action command, then wait for the command
enum {
    UNION_ACTOR_APPEAR_SEQUENCE_SHOW,
    UNION_ACTOR_APPEAR_SEQUENCE_WAIT_SHOW,
};

// Start the action command that takes the actor away, then wait for it
enum {
    UNION_ACTOR_LEAVE_SEQUENCE_START,
    UNION_ACTOR_LEAVE_SEQUENCE_WAIT_START,
};

// Turn to the player who talks, lock the face, then wait until they stop
enum {
    UNION_ACTOR_TALK_SEQUENCE_TURN,
    UNION_ACTOR_TALK_SEQUENCE_WAIT_TURN,
    UNION_ACTOR_TALK_SEQUENCE_WAIT_END,
};

// A step of an actor
typedef struct {
    UnionActorFunction begin;
    UnionActorFunction run;
    UnionActorFunction end;
} UnionActorStep;

typedef struct {
    s16 x;
    s16 z;
} UnionActorOffset;

static BOOL UnionOneself_SetActorNextStep(UnionActorSlot *slot, u8 step);
static FieldActor *UnionOneself_CreateActor(UnionSystem *unisys, GameData *gameData, u16 look, u16 id);
static u16 UnionOneself_GetActorId(UnionBeaconEntry *entry, UnionActorSlot *slot);
static FieldActor *UnionOneself_FindActor(UnionSystem *unisys, UnionBeaconEntry *entry, UnionActorSlot *slot);
static UnionActorSlot *UnionOneself_CreateActorSlot(UnionSystem *unisys, UnionBeaconEntry *entry, UnionMember *member,
                                                    int memberIndex, BOOL visible, FieldActor **outActor);
static void UnionOneself_FreeActorSlot(UnionSystem *unisys, UnionBeaconEntry *entry, UnionActorSlot *slot);
static void UnionOneself_UpdateEntryActors(UnionSystem *unisys, RivalDataSave *rival, WifiList *wifiList,
                                           UnionEffect *effectWork, UnionBeaconEntry *entry);
static BOOL UnionOneself_IsMemberNew(UnionSystem *unisys, UnionBeaconEntry *entry, const u8 *mac);
static BOOL UnionOneself_ShowFocus(UnionSystem *unisys, UnionBeaconEntry *entry);
static BOOL UnionOneself_RunActor(UnionSystem *unisys, UnionActorSlot *slot, Field *field);
static BOOL UnionOneself_UpdateTimeout(UnionSystem *unisys, UnionBeaconEntry *entry);
static BOOL UnionOneself_ActorIdle(UnionSystem *unisys, UnionActorSlot *slot, Field *field, u8 *seq);
static BOOL UnionOneself_ActorLeave(UnionSystem *unisys, UnionActorSlot *slot, Field *field, u8 *seq);
static BOOL UnionOneself_ActorTalk(UnionSystem *unisys, UnionActorSlot *slot, Field *field, u8 *seq);

static const UnionActorOffset sUnionMemberOffsets[UNION_MEMBER_MAX] = {
    { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, -1 }, { 0, 1 },
};

static const ZoneNPC sUnionActorNpc = {
    0, 0, MOVE_CODE_TURN_RANDOM, ACTOR_EVENT_TYPE_NONE, 0, 0, 1, 0, 0, 0, 0, 0, 0, { { 0, 0, 0 } },
};

static const UnionActorOffset sUnionEntryPositions[UNION_BEACON_ENTRY_MAX] = {
    { 13, 10 }, { 4, 12 }, { 7, 10 }, { 13, 5 }, { 16, 12 }, { 4, 7 }, { 16, 7 }, { 10, 7 }, { 7, 5 }, { 10, 12 },
};

static const UnionActorStep sUnionActorSteps[] = {
    { NULL, UnionOneself_ActorIdle, NULL },
    { NULL, UnionActor_StepAppear, NULL },
    { NULL, UnionOneself_ActorLeave, NULL },
    { NULL, UnionOneself_ActorTalk, NULL },
};

void UnionOneself_ClearActors(UnionSystem *unisys) {
    MI_CpuFill8(unisys->actors, 0, sizeof(unisys->actors));
}

static BOOL UnionOneself_SetActorNextStep(UnionActorSlot *slot, u8 step) {
    slot->nextStep = step;
    return TRUE;
}

static FieldActor *UnionOneself_CreateActor(UnionSystem *unisys, GameData *gameData, u16 look, u16 id) {
    MMSystem *mmsys = GameData_GetMMSystem(gameData);
    u16 entryIndex = id >> 8;
    u16 member = (u8)id - UNION_ACTOR_ID_MEMBER_BASE;
    ZoneNPC npc = sUnionActorNpc;

    npc.uid = id;
    npc.modelId = UnionView_GetTrainerType(look);
    if (member != 0) {
        npc.moveCode = MOVE_CODE_FACE_DOWN;
    }
    ZoneNPC_SetGridPosition(&npc, sUnionEntryPositions[entryIndex].x + sUnionMemberOffsets[member].x,
                            sUnionEntryPositions[entryIndex].z + sUnionMemberOffsets[member].z, 0);
    return CreateNewActorByEntityNoWKOBJCODE(mmsys, &npc, ZONE_UNION_ROOM);
}

static u16 UnionOneself_GetActorId(UnionBeaconEntry *entry, UnionActorSlot *slot) {
    return (entry->index << 8) | (slot->member + UNION_ACTOR_ID_MEMBER_BASE);
}

UnionActorKind UnionOneself_IsMemberId(u16 id) {
    u16 member = (id & 0xff) - UNION_ACTOR_ID_MEMBER_BASE;

    if (member == 0) {
        return UNION_ACTOR_PARENT;
    }
    return UNION_ACTOR_MEMBER;
}

u16 UnionOneself_GetEntryIndex(u16 id) {
    return id >> 8;
}

u8 UnionOneself_GetActorGender(UnionSystem *unisys, u16 id) {
    int i;
    UnionActorSlot *slot = unisys->actors;

    for (i = 0; i < UNION_ACTOR_MAX; i++, slot++) {
        if (slot->used == 1 && slot->entry != NULL && id == UnionOneself_GetActorId(slot->entry, slot)) {
            return slot->gender;
        }
    }
    return 0;
}

BOOL UnionActor_IsId(u16 id) {
    u16 low = id & 0xff;

    if (low < UNION_ACTOR_ID_MEMBER_BASE) {
        return FALSE;
    }
    return TRUE;
}

BOOL UnionOneself_CanTalkTo(UnionSystem *unisys, u16 id) {
    UnionActorSlot *slot = unisys->actors;
    int i;

    for (i = 0; i < UNION_ACTOR_MAX; i++, slot++) {
        if (slot->used == 1 && slot->entry != NULL && slot->entry->timeout != 0 &&
            id == (slot->entry->index << 8 | (slot->member + UNION_ACTOR_ID_MEMBER_BASE))) {
            if (slot->step == UNION_ACTOR_STEP_LEAVE || slot->step == UNION_ACTOR_STEP_APPEAR ||
                slot->nextStep == UNION_ACTOR_STEP_APPEAR || slot->nextStep == UNION_ACTOR_STEP_LEAVE) {
                return FALSE;
            }
            return TRUE;
        }
    }
    return FALSE;
}

static FieldActor *UnionOneself_FindActor(UnionSystem *unisys, UnionBeaconEntry *entry, UnionActorSlot *slot) {
    u16 id = UnionOneself_GetActorId(entry, slot);
    FieldActor *fieldActor = FindFieldActor(GameData_GetMMSystem(unisys->param->gameData), id);

    // GFL_ASSERT written out: the game prints Game Freak's name for fieldActor, mmdl
    if (!(fieldActor != NULL)) {
        GFL_DebugAssertFail("", 0, "mmdl != NULL");
    }
    return fieldActor;
}

static UnionActorSlot *UnionOneself_CreateActorSlot(UnionSystem *unisys, UnionBeaconEntry *entry, UnionMember *member,
                                                    int memberIndex, BOOL visible, FieldActor **outActor) {
    UnionActorSlot *slot = unisys->actors;
    FieldActor *actor;
    int i;

    for (i = 0; i < UNION_ACTOR_MAX; i++, slot++) {
        if (slot->used == 0) {
            slot->entry = entry;
            slot->look = member->look;
            slot->gender = member->gender;
            slot->member = memberIndex;
            slot->used = 1;
            actor = UnionOneself_CreateActor(unisys, unisys->param->gameData, member->look,
                                             UnionOneself_GetActorId(entry, slot));
            if (!visible) {
                SetActorHidden(actor, TRUE);
            }
            *outActor = actor;
            return slot;
        }
    }
    GFL_ASSERT(0);
    return NULL;
}

static void UnionOneself_FreeActorSlot(UnionSystem *unisys, UnionBeaconEntry *entry, UnionActorSlot *slot) {
    Field *field = GSYS_GetField(unisys->param->gsys);
    FieldActor *actor = UnionOneself_FindActor(unisys, entry, slot);

    if (field != NULL && actor != NULL) {
        UnionEffect_RemoveMark(Field_GetUnionEffect(field), actor);
    }
    DeleteActor(actor);
    MI_CpuFill8(slot, 0, sizeof(UnionActorSlot));
}

static void UnionOneself_UpdateEntryActors(UnionSystem *unisys, RivalDataSave *rival, WifiList *wifiList,
                                           UnionEffect *effectWork, UnionBeaconEntry *entry) {
    FieldActor *actor;
    u8 ownMac[6];
    int i;

    if (entry->timeout == 0) {
        return;
    }
    OS_GetMacAddress(ownMac);
    for (i = 0; i < UNION_MEMBER_MAX; i++) {
        if (entry->actor[i] == NULL && entry->beacon.members[i].used == 1 &&
            GFL_STD_MemCmp(ownMac, entry->beacon.members[i].mac, 6) != 0 &&
            UnionOneself_IsMemberNew(unisys, entry, entry->beacon.members[i].mac)) {
            entry->actor[i] = UnionOneself_CreateActorSlot(unisys, entry, &entry->beacon.members[i], i, FALSE, &actor);
            entry->actor[i]->step = UNION_ACTOR_STEP_APPEAR;
            UnionOneself_SetActorNextStep(entry->actor[i], UNION_ACTOR_STEP_IDLE);
            if (i == 0) {
                if (UnionEffect_IsFriendBeacon(wifiList, &entry->beacon) == TRUE) {
                    UnionEffect_AddMark(effectWork, actor, 0);
                } else if (Misc_IsMetTrainer(rival, entry->beacon.trainerId) == TRUE) {
                    UnionEffect_AddMark(effectWork, actor, 1);
                }
            }
        }
    }
}

static BOOL UnionOneself_IsMemberNew(UnionSystem *unisys, UnionBeaconEntry *entry, const u8 *mac) {
    UnionBeaconEntry *other = unisys->found;
    int i;

    for (i = 0; i < UNION_BEACON_ENTRY_MAX; i++, other++) {
        if (other != entry && other->beacon.valid == 1) {
            int j;

            for (j = 0; j < UNION_MEMBER_MAX; j++) {
                if (other->beacon.members[j].used == 1 && GFL_STD_MemCmp(mac, other->beacon.members[j].mac, 6) == 0) {
                    if (other->timeout != 0) {
                        other->timeout = 1;
                    }
                    return FALSE;
                }
            }
        }
    }
    return TRUE;
}

static BOOL UnionOneself_ShowFocus(UnionSystem *unisys, UnionBeaconEntry *entry) {
    int i;

    for (i = 0; i < UNION_MEMBER_MAX; i++) {
        UnionActorSlot *slot = entry->actor[i];

        if (slot != NULL && entry->beacon.members[i].used == 1 &&
            GFL_STD_MemCmp(entry->beacon.members[i].mac, unisys->situ.mac78, 6) == 0) {
            if (GSYS_CheckField(unisys->param->gsys) == TRUE) {
                UnionEffect *effectWork = Field_GetUnionEffect(GSYS_GetField(unisys->param->gsys));

                if (effectWork != NULL) {
                    u16 id = UnionOneself_GetActorId(entry, slot);
                    FieldActor *actor = FindFieldActor(GameData_GetMMSystem(unisys->param->gameData), id);

                    if (actor != NULL) {
                        UnionEffect_AddFocus(effectWork, actor);
                    }
                }
            }
            MI_CpuFill8(unisys->situ.mac78, 0, 6);
            return TRUE;
        }
    }
    return FALSE;
}

void UnionOneself_UpdateActors(UnionSystem *unisys, GameData *gameData, Field *field) {
    u8 zero[6] = { 0, 0, 0, 0, 0, 0 };
    int i;
    BOOL focus = FALSE;
    RivalDataSave *rival;
    WifiList *wifiList;
    UnionEffect *effectWork;
    MMSystem *mmsys;
    UnionBeaconEntry *entry;

    rival = getHollow_RivalData(GameData_GetSaveControl(gameData));
    wifiList = GameData_GetWifiList(gameData);
    effectWork = Field_GetUnionEffect(field);
    mmsys = GameData_GetMMSystem(gameData);
    if (GFL_STD_MemCmp(zero, unisys->situ.mac78, 6) != 0) {
        focus = TRUE;
    }
    entry = unisys->found;
    for (i = 0; i < UNION_BEACON_ENTRY_MAX; i++, entry++) {
        if (entry->beacon.valid == 1) {
            int emptyCount;
            int j;

            UnionOneself_UpdateTimeout(unisys, entry);
            UnionOneself_UpdateEntryActors(unisys, rival, wifiList, effectWork, entry);
            if (focus == TRUE && UnionOneself_ShowFocus(unisys, entry) == TRUE) {
                focus = FALSE;
            }
            emptyCount = 0;
            for (j = 0; j < UNION_MEMBER_MAX; j++) {
                UnionActorSlot *slot = entry->actor[j];

                if (slot != NULL) {
                    if (UnionOneself_RunActor(unisys, slot, field) == FALSE) {
                        UnionOneself_FreeActorSlot(unisys, entry, slot);
                        entry->actor[j] = NULL;
                        emptyCount++;
                    }
                } else {
                    emptyCount++;
                }
            }
            if (emptyCount >= UNION_MEMBER_MAX && entry->timeout == 0) {
                MI_CpuFill8(entry, 0, sizeof(UnionBeaconEntry));
            }
        }
    }
    MI_CpuFill8(unisys->situ.mac78, 0, 6);
}

static BOOL UnionOneself_RunActor(UnionSystem *unisys, UnionActorSlot *slot, Field *field) {
    UnionActorFunction func;
    BOOL done = TRUE;

    switch (slot->phase) {
    case UNION_PHASE_BEGIN:
        func = sUnionActorSteps[slot->step].begin;
        break;
    case UNION_PHASE_RUN:
        func = sUnionActorSteps[slot->step].run;
        break;
    case UNION_PHASE_END:
        func = sUnionActorSteps[slot->step].end;
        break;
    }
    if (func != NULL) {
        done = func(unisys, slot, field, &slot->seq);
    }
    if (done == TRUE) {
        slot->seq = 0;
        slot->phase++;
        if (slot->phase > UNION_PHASE_END) {
            if (slot->step == UNION_ACTOR_STEP_LEAVE) {
                return FALSE;
            }
            slot->phase = UNION_PHASE_BEGIN;
            slot->step = slot->nextStep;
            slot->nextStep = UNION_ACTOR_STEP_IDLE;
        }
    }
    return TRUE;
}

static BOOL UnionOneself_UpdateTimeout(UnionSystem *unisys, UnionBeaconEntry *entry) {
    UnionSelf *situ = &unisys->situ;

    if (situ->mycomm.target == entry || situ->mycomm.asked == entry || situ->mycomm.answer_pc == entry ||
        situ->mycomm.parent == entry) {
        if (entry->timeout == 0) {
            entry->timeout = 1;
        }
        return TRUE;
    }
    if (entry->timeout == 0) {
        return FALSE;
    }
    entry->timeout--;
    return TRUE;
}

void UnionOneself_UpdateMarks(UnionSystem *unisys, GameData *gameData, Field *field) {
    RivalDataSave *rival = getHollow_RivalData(GameData_GetSaveControl(gameData));
    WifiList *wifiList = GameData_GetWifiList(gameData);
    UnionEffect *effectWork = Field_GetUnionEffect(field);
    UnionBeaconEntry *entry = unisys->found;
    int i;

    for (i = 0; i < UNION_BEACON_ENTRY_MAX; i++, entry++) {
        if (entry->beacon.valid == 1 && entry->actor[0] != NULL) {
            FieldActor *actor = UnionOneself_FindActor(unisys, entry->actor[0]->entry, entry->actor[0]);

            if (actor != NULL) {
                if (UnionEffect_IsFriendBeacon(wifiList, &entry->beacon) == TRUE) {
                    UnionEffect_AddMark(effectWork, actor, 0);
                } else if (Misc_IsMetTrainer(rival, entry->beacon.trainerId) == TRUE) {
                    UnionEffect_AddMark(effectWork, actor, 1);
                }
            }
        }
    }
}

static BOOL UnionOneself_ActorIdle(UnionSystem *unisys, UnionActorSlot *slot, Field *field, u8 *seq) {
    UnionBeaconEntry *entry = slot->entry;
    UnionSelf *situ = &unisys->situ;
    u32 beaconActor;

    if (entry->timeout == 0) {
        UnionOneself_SetActorNextStep(slot, UNION_ACTOR_STEP_LEAVE);
        return TRUE;
    }
    if (entry->beacon.members[slot->member].used == 0 || slot->look != entry->beacon.members[slot->member].look) {
        UnionOneself_SetActorNextStep(slot, UNION_ACTOR_STEP_LEAVE);
        return TRUE;
    }
    beaconActor = UnionEffect_GetKindStep(entry->beacon.activity);
    if (situ->mycomm.targetActorId == UnionOneself_GetActorId(slot->entry, slot)) {
        UnionOneself_SetActorNextStep(slot, UNION_ACTOR_STEP_TALK);
        return TRUE;
    }
    if (situ->wantedKind != UNION_WANT_NONE &&
        (situ->wantedKind == beaconActor ||
         (beaconActor == UNION_WANT_NONE && situ->wantedKind == entry->beacon.wantedKind)) &&
        slot->member == 0 && UnionMessage_GetActivityPlayerCount(entry->beacon.activity) > entry->beacon.memberCount) {
        FieldActor *actor = UnionOneself_FindActor(unisys, slot->entry, slot);

        if (IsAllActorActionCommandFinished(actor) == TRUE) {
            FieldActor_SetActionCommand(actor, 0x31);
        }
    } else if (slot->member == 0 && entry->beacon.memberCount > 1) {
        FieldActor *actor = UnionOneself_FindActor(unisys, slot->entry, slot);

        if (GetActorMoveCode(actor) == MOVE_CODE_TURN_RANDOM) {
            ChangeActorMoveCodeSequence(actor, MOVE_CODE_FACE_DOWN);
        }
    } else if (slot->member == 0 && entry->beacon.memberCount <= 1) {
        FieldActor *actor = UnionOneself_FindActor(unisys, slot->entry, slot);

        if (GetActorMoveCode(actor) == MOVE_CODE_FACE_DOWN) {
            ChangeActorMoveCodeSequence(actor, MOVE_CODE_TURN_RANDOM);
        }
    }
    return FALSE;
}

BOOL UnionActor_StepAppear(UnionSystem *unisys, UnionActorSlot *slot, Field *field, u8 *seq) {
    GridPosition actorPosition;
    GridPosition playerPosition;
    FieldActor *actor = UnionOneself_FindActor(unisys, slot->entry, slot);

    switch (*seq) {
    case UNION_ACTOR_APPEAR_SEQUENCE_SHOW:
        if (IsAllActorActionCommandFinished(actor) == TRUE) {
            FieldActor_GetGPosition(FieldPlayer_GetActor(Field_GetPlayer(field)), &playerPosition);
            FieldActor_GetGPosition(actor, &actorPosition);
            if (actorPosition.x != playerPosition.x || actorPosition.z != playerPosition.z) {
                FieldActor_SetActionCommand(actor, 0x44);
                SetActorHidden(actor, FALSE);
                (*seq)++;
            }
        }
        break;
    case UNION_ACTOR_APPEAR_SEQUENCE_WAIT_SHOW:
        if (FieldActor_CheckActionCommandEnd(actor) == TRUE) {
            FieldActor_EndActionCommand(actor);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL UnionOneself_ActorLeave(UnionSystem *unisys, UnionActorSlot *slot, Field *field, u8 *seq) {
    FieldActor *actor = UnionOneself_FindActor(unisys, slot->entry, slot);

    switch (*seq) {
    case UNION_ACTOR_LEAVE_SEQUENCE_START:
        if (IsAllActorActionCommandFinished(actor) == TRUE) {
            FieldActor_SetActionCommand(actor, 0x43);
            (*seq)++;
        }
        break;
    case UNION_ACTOR_LEAVE_SEQUENCE_WAIT_START:
        if (FieldActor_CheckActionCommandEnd(actor) == TRUE) {
            FieldActor_EndActionCommand(actor);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL UnionOneself_ActorTalk(UnionSystem *unisys, UnionActorSlot *slot, Field *field, u8 *seq) {
    UnionSelf *situ = &unisys->situ;
    FieldActor *actor = UnionOneself_FindActor(unisys, slot->entry, slot);

    switch (*seq) {
    case UNION_ACTOR_TALK_SEQUENCE_TURN:
        if (IsAllActorActionCommandFinished(actor) == TRUE) {
            u16 actionCommand;

            switch (GetActorFaceDirection(FieldPlayer_GetActor(Field_GetPlayer(field)))) {
            case DIR_UP:
                actionCommand = ACTION_COMMAND_FACE + DIR_DOWN;
                break;
            case DIR_DOWN:
                actionCommand = ACTION_COMMAND_FACE + DIR_UP;
                break;
            case DIR_LEFT:
                actionCommand = ACTION_COMMAND_FACE + DIR_RIGHT;
                break;
            case DIR_RIGHT:
            default:
                actionCommand = ACTION_COMMAND_FACE + DIR_LEFT;
                break;
            }
            FieldActor_SetActionCommand(actor, actionCommand);
            (*seq)++;
        }
        break;
    case UNION_ACTOR_TALK_SEQUENCE_WAIT_TURN:
        if (FieldActor_EndActionCommand(actor) == TRUE) {
            SetActorFlag(actor, ACTOR_FLAG_FACE_DIRECTION_LOCK);
            (*seq)++;
        }
        break;
    case UNION_ACTOR_TALK_SEQUENCE_WAIT_END:
        if (situ->mycomm.targetActorId != UnionOneself_GetActorId(slot->entry, slot)) {
            ClearActorFlag(actor, ACTOR_FLAG_FACE_DIRECTION_LOCK);
            return TRUE;
        }
        break;
    }
    return FALSE;
}
