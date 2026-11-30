// The ROM names this file resort_npc.c.
#include "types.h"
#include "field/actor/actor.h"
#include "field/join_avenue/join_avenue.h"
#include "field/map/map.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "system/join_avenue/join_avenue_binary.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/join_avenue/join_avenue_layout.h"

// The avenue's NPCs, one per row of a table, whose actors have the UIDs from JOIN_AVENUE_NPC_UID_FIRST
#define JOIN_AVENUE_NPC_UID_FIRST 0x94
#define JOIN_AVENUE_NPC_UID_END 0xa6

// The columns of the NPCs' table
enum {
    JOIN_AVENUE_NPC_COL_MODEL,
    JOIN_AVENUE_NPC_COL_ZONE,
    JOIN_AVENUE_NPC_COL_X,
    JOIN_AVENUE_NPC_COL_Z,
    JOIN_AVENUE_NPC_COL_RANK,
    JOIN_AVENUE_NPC_COL_MOVE_CODE,
    JOIN_AVENUE_NPC_COL_AREA_W,
    JOIN_AVENUE_NPC_COL_AREA_H,
    JOIN_AVENUE_NPC_COL_SCRIPT,
    JOIN_AVENUE_NPC_COL_TEXT_ROW,
};

struct JoinAvenueNPC {
    JoinAvenueBinary *table;
    u32 unk4;
    JoinAvenueBinary *texts;
    JoinAvenueNPCSetup setup;
    BOOL eventRunning;
    u32 count;
    BOOL changed;
};

static void JoinAvenueNPC_CreateActors(JoinAvenueNPC *npc);
static u32 JoinAvenueNPC_SetMovementStopped(JoinAvenueNPC *npc, BOOL stop);
static BOOL JoinAvenueNPC_IsNPCUID(int uid);

JoinAvenueNPC *JoinAvenueNPC_Create(const JoinAvenueNPCSetup *setup, HeapID heapId) {
    JoinAvenueNPC *npc = GFL_HeapAllocate(heapId, sizeof(JoinAvenueNPC), TRUE, "resort_npc.c", 66);
    npc->setup = *setup;
    npc->table = setup->table;
    npc->unk4 = 0;
    npc->texts = JoinAvenueBinary_Load(6, 20, heapId);
    JoinAvenueNPC_CreateActors(npc);
    return npc;
}

void JoinAvenueNPC_Free(JoinAvenueNPC *npc) {
    JoinAvenueBinary_Free(npc->texts);
    GFL_HeapFree(npc);
}

void JoinAvenueNPC_Update(JoinAvenueNPC *npc, Field *field) {
    if (Field_IsEventRunning(field)) {
        if (npc->eventRunning == FALSE) {
            npc->changed = TRUE;
            npc->eventRunning = TRUE;
        }
    } else {
        if (npc->eventRunning == TRUE) {
            npc->changed = TRUE;
            npc->eventRunning = FALSE;
        }
    }
    if (npc->changed) {
        if (JoinAvenueNPC_SetMovementStopped(npc, npc->eventRunning) == 0) {
            npc->changed = FALSE;
        }
    }
}

FieldActor *JoinAvenueNPC_GetActor(JoinAvenueNPC *npc, u32 index) {
    u32 i;
    for (i = 0; i < JoinAvenueBinary_GetRowCount(npc->table); i++) {
        FieldActor *actor = FindFieldActor(npc->setup.mmSystem, i + JOIN_AVENUE_NPC_UID_FIRST);
        if (actor != NULL && i == index) {
            return actor;
        }
    }
    return NULL;
}

u32 JoinAvenueNPC_GetCount(JoinAvenueNPC *npc) {
    return npc->count;
}

void JoinAvenueNPC_SetVisible(JoinAvenueNPC *npc, BOOL visible) {
    u32 index = 0;
    FieldActor *actor;
    while (NextActor(npc->setup.mmSystem, &actor, &index) == TRUE) {
        if (JoinAvenueNPC_IsNPCUID(GetActorUID(actor)) &&
            GetActorZoneID(actor) == JoinAvenueLayout_GetZoneId(npc->setup.zone)) {
            SetActorHidden(actor, !visible);
        }
    }
}

u16 JoinAvenueNPC_GetTextEntry(JoinAvenueNPC *npc, u32 row, u32 column) {
    return JoinAvenueBinary_Get(npc->texts, JoinAvenueBinary_Get(npc->table, row, JOIN_AVENUE_NPC_COL_TEXT_ROW),
                                column);
}

static void JoinAvenueNPC_CreateActors(JoinAvenueNPC *npc) {
    u32 i;
    for (i = 0; i < JoinAvenueBinary_GetRowCount(npc->table); i++) {
        u16 rank = JoinAvenue_GetParam(npc->setup.info, JOIN_AVENUE_INFO_RANK, 0);
        u32 minRank = JoinAvenueBinary_Get(npc->table, i, JOIN_AVENUE_NPC_COL_RANK);
        u32 zone = JoinAvenueBinary_Get(npc->table, i, JOIN_AVENUE_NPC_COL_ZONE);
        FieldActor *actor = FindFieldActor(npc->setup.mmSystem, i + JOIN_AVENUE_NPC_UID_FIRST);
        if (minRank <= rank && actor == NULL && npc->setup.zone == zone) {
            ZoneNPC zoneNpc;
            MI_CpuFill8(&zoneNpc, 0, sizeof(ZoneNPC));
            zoneNpc.uid = i + JOIN_AVENUE_NPC_UID_FIRST;
            zoneNpc.modelId = JoinAvenueBinary_Get(npc->table, i, JOIN_AVENUE_NPC_COL_MODEL);
            zoneNpc.moveCode = JoinAvenueBinary_Get(npc->table, i, JOIN_AVENUE_NPC_COL_MOVE_CODE);
            zoneNpc.direction = DIR_DOWN;
            switch (JoinAvenueBinary_Get(npc->table, i, JOIN_AVENUE_NPC_COL_SCRIPT)) {
            case 1:
                zoneNpc.scriptId = 10695;
                break;
            case 0:
                zoneNpc.scriptId = 10694;
                break;
            }
            zoneNpc.areaW = JoinAvenueBinary_Get(npc->table, i, JOIN_AVENUE_NPC_COL_AREA_W);
            zoneNpc.areaH = JoinAvenueBinary_Get(npc->table, i, JOIN_AVENUE_NPC_COL_AREA_H);
            ZoneNPC_SetGridPosition(&zoneNpc, JoinAvenueBinary_Get(npc->table, i, JOIN_AVENUE_NPC_COL_X),
                                    JoinAvenueBinary_Get(npc->table, i, JOIN_AVENUE_NPC_COL_Z), 0);
            CreateNewActorByEntityNoWKOBJCODE(npc->setup.mmSystem, &zoneNpc,
                                              JoinAvenueLayout_GetZoneId(npc->setup.zone));
            npc->count++;
        }
    }
}

static u32 JoinAvenueNPC_SetMovementStopped(JoinAvenueNPC *npc, BOOL stop) {
    u32 index = 0;
    FieldActor *actor;
    u32 count = 0;
    while (NextActor(npc->setup.mmSystem, &actor, &index) == TRUE) {
        if (JoinAvenueNPC_IsNPCUID(GetActorUID(actor)) &&
            GetActorZoneID(actor) == JoinAvenueLayout_GetZoneId(npc->setup.zone)) {
            if (IsActorFlag16(actor)) {
                count++;
            } else if (stop) {
                DisableActorMovement(actor);
            } else {
                EnableActorMovement(actor);
            }
        }
    }
    return count;
}

u16 JoinAvenueNPC_GetTextRow(JoinAvenueNPC *npc, u32 row) {
    return JoinAvenueBinary_Get(npc->table, row, JOIN_AVENUE_NPC_COL_TEXT_ROW);
}

static BOOL JoinAvenueNPC_IsNPCUID(int uid) {
    return uid >= JOIN_AVENUE_NPC_UID_FIRST && uid < JOIN_AVENUE_NPC_UID_END;
}
