// The ROM names this file resort_people.c.
#include "types.h"
#include "field/actor/actor.h"
#include "field/join_avenue/join_avenue.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/join_avenue/join_avenue_binary.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/join_avenue/join_avenue_layout.h"

// The people's actors have the UIDs from JOIN_AVENUE_PERSON_UID_FIRST, by their index
#define JOIN_AVENUE_PERSON_UID_FIRST 0x50
#define JOIN_AVENUE_PERSON_UID_END 0x94

// What a person is created with
typedef struct {
    JoinAvenuePersonData *data;
    u16 index;
    u32 zone;
    MMSystem *mmSystem;
    JoinAvenueBinary *table;
    JoinAvenueShopData *shops;
    JoinAvenueBinary *positionOffsets;
    u32 unk1c;
    BOOL fromSlots;
} JoinAvenuePersonSetup;

// The functions of a type of person: the actor it is created as, and where the actor stands
typedef struct {
    void (*setupNpc)(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup, ZoneNPC *npc);
    void (*getPosition)(JoinAvenueFieldPerson *person, u16 *x, u16 *z, u16 *dir);
} JoinAvenuePersonType;

struct JoinAvenueFieldPerson {
    u32 type;
    u32 index;
    u32 talking;
    BOOL visible;
    BOOL fromSlots;
    MMSystem *mmSystem;
    FieldActor *actor;
    JoinAvenuePersonData *data;
    const u16 *row;
    const JoinAvenuePersonType *funcs;
    JoinAvenueShopData *shops;
    JoinAvenueBinary *positionOffsets;
};

struct JoinAvenuePeople {
    JoinAvenuePeopleSetup setup;
    HeapID heapId;
    JoinAvenueBinary *table;
    JoinAvenueFieldPerson *persons[];
};

static void JoinAvenueFieldPerson_Free(JoinAvenueFieldPerson *person);
static BOOL JoinAvenuePerson_HasActor(JoinAvenueFieldPerson *person, FieldActor *actor);
static void JoinAvenuePerson_Recreate(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup);
static BOOL JoinAvenuePerson_IsJoinAvenuePerson(JoinAvenueFieldPerson *person, JoinAvenuePerson *joinPerson);
static BOOL JoinAvenuePerson_HasData(JoinAvenueFieldPerson *person, JoinAvenuePersonData *data);
static void JoinAvenuePerson_SetupOccupantNpc(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup,
                                              ZoneNPC *npc);
static void JoinAvenuePerson_GetOccupantPosition(JoinAvenueFieldPerson *person, u16 *x, u16 *z, u16 *dir);
static void JoinAvenuePerson_SetupEntryNpc(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup,
                                           ZoneNPC *npc);
static void JoinAvenuePerson_SetupListNpc(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup,
                                          ZoneNPC *npc);
static void JoinAvenuePerson_SetupRecordNpc(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup,
                                            ZoneNPC *npc);
static void JoinAvenuePerson_GetRecordPosition(JoinAvenueFieldPerson *person, u16 *x, u16 *z, u16 *dir);
static void JoinAvenuePerson_CreateActor(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup);
static JoinAvenueFieldPerson *JoinAvenuePeople_AddPerson(JoinAvenuePeople *people, const JoinAvenuePersonSource *source,
                                                         BOOL fromSlots, u16 index);
static void JoinAvenuePeople_RemovePerson(JoinAvenuePeople *people, JoinAvenueFieldPerson *person);
static void JoinAvenuePeople_FreeAll(JoinAvenuePeople *people);
static void JoinAvenuePeople_DeleteOrphanActors(JoinAvenuePeople *people);
static void JoinAvenuePeople_MakeSetup(JoinAvenuePeople *people, const JoinAvenuePersonSource *source, u32 index,
                                       JoinAvenuePersonSetup *setup);
static BOOL JoinAvenuePeople_IsPersonUID(int uid);

static const u32 sKinds[] = { JOIN_AVENUE_DATA_OCCUPANT, JOIN_AVENUE_DATA_ENTRY };
// clang-format off
static const JoinAvenuePersonType sTypes[] = {
    {JoinAvenuePerson_SetupOccupantNpc, JoinAvenuePerson_GetOccupantPosition},
    {JoinAvenuePerson_SetupEntryNpc, NULL},
    {JoinAvenuePerson_SetupListNpc, NULL},
    {JoinAvenuePerson_SetupRecordNpc, JoinAvenuePerson_GetRecordPosition},
};

// clang-format on
static const ZoneNPC sNpcTemplate = { 0 };

static JoinAvenueFieldPerson *JoinAvenueFieldPerson_Create(HeapID heapId, const JoinAvenuePersonSetup *setup) {
    u32 a;
    u32 b;
    JoinAvenueFieldPerson *person =
        GFL_HeapAllocate(heapId, sizeof(JoinAvenueFieldPerson), TRUE, "resort_people.c", 166);

    person->index = setup->index;
    person->mmSystem = setup->mmSystem;
    person->data = setup->data;
    person->fromSlots = setup->fromSlots;
    person->shops = setup->shops;
    person->positionOffsets = setup->positionOffsets;
    person->type = JoinAvenueData_GetType(person->data);
    a = JoinAvenueData_GetParam(person->data, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);
    b = JoinAvenueData_GetParam(person->data, JOIN_AVENUE_PARAM_GENDER, NULL);
    person->row = JoinAvenueBinary_FindRow(setup->table, person->type, a, b);
    person->funcs = &sTypes[person->type];
    person->actor = FindFieldActor(person->mmSystem, person->index + JOIN_AVENUE_PERSON_UID_FIRST);
    if (person->actor == NULL) {
        JoinAvenuePerson_CreateActor(person, setup);
    }
    person->visible = !IsActorHidden(person->actor);
    return person;
}

static void JoinAvenueFieldPerson_Free(JoinAvenueFieldPerson *person) {
    GFL_HeapFree(person);
}

static BOOL JoinAvenuePerson_HasActor(JoinAvenueFieldPerson *person, FieldActor *actor) {
    if (actor == JoinAvenuePerson_GetActor(person)) {
        return TRUE;
    }
    return FALSE;
}

JoinAvenuePerson *JoinAvenuePerson_GetJoinAvenuePerson(JoinAvenueFieldPerson *person) {
    return JoinAvenueData_GetPerson(person->data);
}

void JoinAvenuePerson_UpdateObjCode(JoinAvenueFieldPerson *person) {
    FieldActor *actor = JoinAvenuePerson_GetActor(person);
    u16 objCode = JoinAvenueData_GetParam(person->data, JOIN_AVENUE_PARAM_TRAINER_TYPE, NULL);

    FieldActor_UpdateBlInfoForNewObjCode(actor, objCode);
}

void JoinAvenuePerson_SetTalking(JoinAvenueFieldPerson *person, u32 value) {
    person->talking = value;
}

static void JoinAvenuePerson_Recreate(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup) {
    if (person->actor != NULL) {
        DeleteActor(person->actor);
        person->actor = NULL;
    }
    JoinAvenuePerson_CreateActor(person, setup);
}

JoinAvenueShop *JoinAvenueFieldPerson_GetShop(JoinAvenueFieldPerson *person) {
    return JoinAvenuePerson_GetShop(JoinAvenueData_GetPerson(person->data));
}

void JoinAvenuePerson_MoveToHome(JoinAvenueFieldPerson *person) {
    if (person->funcs->getPosition != NULL) {
        u16 x;
        u16 z;
        u16 dir;
        VecFx32 pos;
        FieldActor *actor = JoinAvenuePerson_GetActor(person);

        person->funcs->getPosition(person, &x, &z, &dir);
        pos.x = (x << 16) + 0x8000;
        pos.y = 0;
        pos.z = (z << 16) + 0x8000;
        SetActorWPositionValue(actor, &pos);
        SetActorGPositionX(actor, x);
        SetActorGPositionZ(actor, z);
        CheckSetActorFaceDirection(actor, dir);
    }
}

void JoinAvenuePerson_GetFacingPosition(JoinAvenueFieldPerson *person, u16 *x, u16 *z, u16 *dir) {
    person->funcs->getPosition(person, x, z, dir);
    if (*dir == DIR_LEFT) {
        *x -= 1;
        *dir = DIR_RIGHT;
    } else {
        *x += 1;
        *dir = DIR_LEFT;
    }
}

static BOOL JoinAvenuePerson_IsJoinAvenuePerson(JoinAvenueFieldPerson *person, JoinAvenuePerson *joinPerson) {
    if (JoinAvenueData_GetPerson(person->data) == joinPerson) {
        return TRUE;
    }
    return FALSE;
}

static BOOL JoinAvenuePerson_HasData(JoinAvenueFieldPerson *person, JoinAvenuePersonData *data) {
    if (person->data == data) {
        return TRUE;
    }
    return FALSE;
}

void JoinAvenuePerson_SetVisible(JoinAvenueFieldPerson *person, BOOL visible) {
    FieldActor *actor = JoinAvenuePerson_GetActor(person);
    SetActorHidden(actor, visible == FALSE);
    SetActorCollisionEnabled(actor, visible);
    person->visible = visible;
}

void JoinAvenuePerson_ApplyVisibility(JoinAvenueFieldPerson *person, u32 mode) {
    FieldActor *actor = JoinAvenuePerson_GetActor(person);
    IsActorHidden(actor);
    switch (mode) {
    case JOIN_AVENUE_VISIBILITY_SHOW:
        SetActorHidden(actor, FALSE);
        break;
    case JOIN_AVENUE_VISIBILITY_HIDE:
        SetActorHidden(actor, TRUE);
        break;
    case JOIN_AVENUE_VISIBILITY_RESTORE:
        SetActorHidden(actor, person->visible == FALSE);
        break;
    }
}

void JoinAvenueFieldPerson_SetParam(JoinAvenueFieldPerson *person, JoinAvenuePersonParam param, u32 value) {
    JoinAvenueData_SetParam(person->data, param, value);
}

u32 JoinAvenuePerson_GetParam(JoinAvenueFieldPerson *person, JoinAvenuePersonParam param, void *buffer) {
    return JoinAvenueData_GetParam(person->data, param, buffer);
}

u32 JoinAvenuePerson_GetAttribute(JoinAvenueFieldPerson *person, u32 which) {
    switch (which) {
    case JOIN_AVENUE_PERSON_ATTRIBUTE_TYPE:
        return person->type;
    case JOIN_AVENUE_PERSON_ATTRIBUTE_FROM_SLOTS:
        return person->fromSlots;
    }
    return 0;
}

FieldActor *JoinAvenuePerson_GetActor(JoinAvenueFieldPerson *person) {
    return person->actor;
}

JoinAvenuePersonData *JoinAvenuePerson_GetData(JoinAvenueFieldPerson *person) {
    return person->data;
}

static void JoinAvenuePerson_SetupOccupantNpc(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup,
                                              ZoneNPC *npc) {
    u16 x;
    u16 z;
    u16 dir;

    JoinAvenuePerson_GetOccupantPosition(person, &x, &z, &dir);
    npc->direction = dir;
    ZoneNPC_SetGridPosition(npc, x, z, 0);
}

static void JoinAvenuePerson_GetOccupantPosition(JoinAvenueFieldPerson *person, u16 *x, u16 *z, u16 *dir) {
    u16 index = JoinAvenueData_GetIndex(person->data);
    u16 id = JoinAvenueShop_GetField(JoinAvenueFieldPerson_GetShop(person), 0);
    u32 column = 0;
    const u16 *row = JoinAvenueShopData_GetShop(person->shops, id);

    if (index % 2 == 0) {
        column = 1;
    }
    JoinAvenueLayout_GetOccupantPlace(JoinAvenueShopData_GetShopParam(row, column + 6), x, z, dir);
    *x += JoinAvenueBinary_Get(person->positionOffsets, index, 1);
    *z += JoinAvenueBinary_Get(person->positionOffsets, index, 2);
}

static void JoinAvenuePerson_SetupEntryNpc(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup,
                                           ZoneNPC *npc) {
    npc->direction = 0;
    ZoneNPC_SetGridPosition(npc, 0, 0, 0);
}

static void JoinAvenuePerson_SetupListNpc(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup,
                                          ZoneNPC *npc) {
    npc->direction = 0;
    ZoneNPC_SetGridPosition(npc, 0, 0, 0);
}

static void JoinAvenuePerson_SetupRecordNpc(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup,
                                            ZoneNPC *npc) {
    u16 x;
    u16 z;
    u16 dir;

    JoinAvenuePerson_GetRecordPosition(person, &x, &z, &dir);
    npc->direction = dir;
    ZoneNPC_SetGridPosition(npc, x, z, 0);
}

static void JoinAvenuePerson_GetRecordPosition(JoinAvenueFieldPerson *person, u16 *x, u16 *z, u16 *dir) {
    JoinAvenueLayout_GetRecordPlace(JoinAvenueData_GetParam(person->data, JOIN_AVENUE_PARAM_SHOP_KIND, NULL), x, z,
                                    dir);
}

static void JoinAvenuePerson_CreateActor(JoinAvenueFieldPerson *person, const JoinAvenuePersonSetup *setup) {
    ZoneNPC npc = sNpcTemplate;

    npc.modelId = (u8)JoinAvenueData_GetParam(person->data, JOIN_AVENUE_PARAM_TRAINER_TYPE, NULL);
    npc.scriptId = JoinAvenueBinary_GetFoundValue(person->row);
    npc.uid = setup->index + JOIN_AVENUE_PERSON_UID_FIRST;
    person->funcs->setupNpc(person, setup, &npc);
    person->actor = CreateNewActorByEntityNoWKOBJCODE(setup->mmSystem, &npc, JoinAvenueLayout_GetZoneId(setup->zone));
    JoinAvenueFieldPerson_SetParam(person, JOIN_AVENUE_PARAM_SLOT, setup->index);
    JoinAvenueFieldPerson_SetParam(person, JOIN_AVENUE_PARAM_ROW, setup->zone);
    person->visible = !IsActorHidden(person->actor);
}

JoinAvenuePeople *JoinAvenuePeople_Create(const JoinAvenuePeopleSetup *setup, HeapID heapId) {
    JoinAvenuePeople *people =
        GFL_HeapAllocate(heapId, sizeof(JoinAvenuePeople) + sizeof(JoinAvenueFieldPerson *) * setup->count, TRUE,
                         "resort_people.c", 712);
    people->setup = *setup;
    people->heapId = heapId;
    people->table = JoinAvenueBinary_Load(0, 4, heapId);
    return people;
}

void JoinAvenuePeople_Free(JoinAvenuePeople *people) {
    u32 i;
    for (i = 0; i < people->setup.count; i++) {
        JoinAvenueFieldPerson *person = JoinAvenuePeople_GetByIndex(people, i);
        if (person != NULL) {
            FieldActor *actor = JoinAvenuePerson_GetActor(person);
            if (FieldActor_GetActionCommand(actor) == JOIN_AVENUE_SHOP_ACTION_COMMAND) {
                FieldActor_FreeActionCommand(actor);
            }
        }
    }
    JoinAvenuePeople_FreeAll(people);
    JoinAvenueBinary_Free(people->table);
    GFL_HeapFree(people);
}

void JoinAvenuePeople_Update(JoinAvenuePeople *people, FieldPlayer *player) {
}

u32 JoinAvenuePeople_GetCount(JoinAvenuePeople *people) {
    return people->setup.count;
}

void JoinAvenuePeople_CreateFromSlots(JoinAvenuePeople *people) {
    u32 row = people->setup.zone;
    int pos;

    for (pos = 0; pos < 64; pos++) {
        if (!JoinAvenueSlots_IsEmpty(people->setup.slots, row, pos)) {
            JoinAvenuePersonSource source;
            MI_CpuFill8(&source, 0, sizeof(JoinAvenuePersonSource));
            source.data = JoinAvenueSlots_GetData(people->setup.slots, row, pos);
            source.zone = people->setup.zone;
            JoinAvenuePeople_AddPerson(people, &source, TRUE, pos);
        }
    }
    JoinAvenuePeople_DeleteOrphanActors(people);
}

void JoinAvenuePeople_CreateFromDatas(JoinAvenuePeople *people) {
    u32 row = people->setup.zone;
    JoinAvenueDataIter iter = JoinAvenueDatas_StartIter(people->setup.datas, sKinds, 2);
    JoinAvenuePersonSource source;
    JoinAvenuePersonData *data;

    while (TRUE) {
        BOOL create;
        u32 pos;
        u16 shopKind;

        data = JoinAvenueDatas_NextIter(people->setup.datas, &iter, sKinds, 2);
        if (data == NULL) {
            break;
        }
        if (JoinAvenueData_IsEmpty(data)) {
            continue;
        }
        create = FALSE;
        pos = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SLOT, NULL);
        if (!JoinAvenueSlots_IsEmpty(people->setup.slots, row, pos)) {
            create = TRUE;
        }
        shopKind = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);
        if (JoinAvenueData_GetKind(data) == JOIN_AVENUE_DATA_ENTRY) {
            if (shopKind == 2 || shopKind == 3) {
                create |= TRUE;
            } else {
                create = FALSE;
            }
        }
        if (create) {
            MI_CpuFill8(&source, 0, sizeof(JoinAvenuePersonSource));
            source.data = data;
            source.zone = people->setup.zone;
            JoinAvenuePeople_AddPerson(people, &source, FALSE, pos);
        }
    }
    JoinAvenuePeople_DeleteOrphanActors(people);
}

static inline JoinAvenueFieldPerson *JoinAvenuePeople_GetPerson(JoinAvenuePeople *people, int index) {
    return people->persons[index];
}

static JoinAvenueFieldPerson *JoinAvenuePeople_AddPerson(JoinAvenuePeople *people, const JoinAvenuePersonSource *source,
                                                         BOOL fromSlots, u16 index) {
    if (JoinAvenuePeople_GetPerson(people, index) == NULL) {
        JoinAvenuePersonSetup setup;
        JoinAvenuePeople_MakeSetup(people, source, index, &setup);
        setup.fromSlots = fromSlots;
        people->persons[index] = JoinAvenueFieldPerson_Create(people->heapId, &setup);
        JoinAvenueSlots_Fill(people->setup.slots);
        return people->persons[index];
    }
    return NULL;
}

JoinAvenueFieldPerson *JoinAvenuePeople_AddAtEmptySlot(JoinAvenuePeople *people, const JoinAvenuePersonSource *source) {
    u32 pos = JoinAvenueSlots_FindEmpty(people->setup.slots, source->zone);
    if (pos != JOIN_AVENUE_SLOT_NONE) {
        return JoinAvenuePeople_AddPerson(people, source, FALSE, pos);
    }
    return NULL;
}

static void JoinAvenuePeople_RemovePerson(JoinAvenuePeople *people, JoinAvenueFieldPerson *person) {
    u32 i;
    for (i = 0; i < people->setup.count; i++) {
        if (person == people->persons[i]) {
            JoinAvenueFieldPerson_Free(person);
            people->persons[i] = NULL;
            return;
        }
    }
}

static void JoinAvenuePeople_FreeAll(JoinAvenuePeople *people) {
    u32 i;
    for (i = 0; i < people->setup.count; i++) {
        if (people->persons[i] != NULL) {
            JoinAvenueFieldPerson_Free(people->persons[i]);
            people->persons[i] = NULL;
        }
    }
}

void JoinAvenuePeople_ApplyVisibility(JoinAvenuePeople *people) {
    u32 i;
    for (i = 0; i < people->setup.count; i++) {
        if (people->persons[i] != NULL) {
            JoinAvenuePerson_ApplyVisibility(people->persons[i], 2);
        }
    }
}

void JoinAvenuePeople_Recreate(JoinAvenuePeople *people, JoinAvenueFieldPerson *person) {
    u32 pos = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_SLOT, NULL);
    JoinAvenuePersonSource source;
    JoinAvenuePersonSetup setup;

    MI_CpuFill8(&source, 0, sizeof(JoinAvenuePersonSource));
    source.data = JoinAvenuePerson_GetData(person);
    source.zone = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_ROW, NULL);
    JoinAvenuePeople_MakeSetup(people, &source, pos, &setup);
    setup.fromSlots = JoinAvenuePerson_GetAttribute(person, JOIN_AVENUE_PERSON_ATTRIBUTE_FROM_SLOTS);
    JoinAvenuePerson_Recreate(person, &setup);
}

void JoinAvenuePeople_Delete(JoinAvenuePeople *people, JoinAvenueFieldPerson *person) {
    DeleteActor(JoinAvenuePerson_GetActor(person));
    JoinAvenuePeople_RemovePerson(people, person);
    JoinAvenueSlots_Fill(people->setup.slots);
}

JoinAvenueFieldPerson *JoinAvenuePeople_FindByActor(JoinAvenuePeople *people, FieldActor *actor) {
    u32 i;
    for (i = 0; i < people->setup.count; i++) {
        JoinAvenueFieldPerson *person = people->persons[i];
        if (person != NULL && JoinAvenuePerson_HasActor(person, actor)) {
            return person;
        }
    }
    return NULL;
}

JoinAvenueFieldPerson *JoinAvenuePeople_FindByJoinAvenuePerson(JoinAvenuePeople *people, JoinAvenuePerson *joinPerson) {
    u32 i;
    for (i = 0; i < people->setup.count; i++) {
        JoinAvenueFieldPerson *person = people->persons[i];
        if (person != NULL && JoinAvenuePerson_IsJoinAvenuePerson(person, joinPerson)) {
            return person;
        }
    }
    return NULL;
}

JoinAvenueFieldPerson *JoinAvenuePeople_GetByIndex(JoinAvenuePeople *people, u32 index) {
    return people->persons[index];
}

JoinAvenueFieldPerson *JoinAvenuePeople_FindByData(JoinAvenuePeople *people, JoinAvenuePersonData *data) {
    u32 i;
    for (i = 0; i < people->setup.count; i++) {
        JoinAvenueFieldPerson *person = people->persons[i];
        if (person != NULL && JoinAvenuePerson_HasData(person, data)) {
            return person;
        }
    }
    return NULL;
}

// Deletes the actors of the zone's people that no person has
static void JoinAvenuePeople_DeleteOrphanActors(JoinAvenuePeople *people) {
    FieldActor *actor;
    u32 index = 0;

    while (NextActor(people->setup.mmSystem, &actor, &index) == TRUE) {
        if (JoinAvenuePeople_IsPersonUID(GetActorUID(actor)) &&
            GetActorZoneID(actor) == JoinAvenueLayout_GetZoneId(people->setup.zone)) {
            if (JoinAvenuePeople_FindByActor(people, actor) == NULL) {
                DeleteActor(actor);
            }
        }
    }
}

static void JoinAvenuePeople_MakeSetup(JoinAvenuePeople *people, const JoinAvenuePersonSource *source, u32 index,
                                       JoinAvenuePersonSetup *setup) {
    MI_CpuFill8(setup, 0, sizeof(JoinAvenuePersonSetup));
    setup->data = source->data;
    setup->index = index;
    setup->zone = source->zone;
    setup->table = people->table;
    setup->mmSystem = people->setup.mmSystem;
    setup->shops = people->setup.shops;
    setup->positionOffsets = people->setup.positionOffsets;
}

static BOOL JoinAvenuePeople_IsPersonUID(int uid) {
    return uid >= JOIN_AVENUE_PERSON_UID_FIRST && uid < JOIN_AVENUE_PERSON_UID_END;
}
