#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_PERSON_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_PERSON_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_person.c: the call with a person, who greets and then talks about the topic the player picks

#define LOCAL_XTRANSCEIVER_TOPIC_MAX 4

struct LocalTvtPersonSetup {
    LocalTvtMessage *message;
    LocalTvtChara *character;
    CellActorUnit *unit;
    LocalTvtCallData *callData;
};

// A step of a call, which returns TRUE once it is over. The work starts with the step's own counter
typedef BOOL (*LocalXtransceiverPersonFunction)(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work);

// What each local_tvt_person_*.c gives of its person
struct LocalTvtPersonFuncs {
    void *work;
    LocalXtransceiverPersonFunction greet;
    LocalXtransceiverPersonFunction topics[LOCAL_XTRANSCEIVER_TOPIC_MAX];
    void (*free)(LocalTvtPerson *person, const LocalTvtPersonSetup *setup, void *work);
    // The messages of the topics in the menu
    u32 topicNames[LOCAL_XTRANSCEIVER_TOPIC_MAX];
    u32 topicCount;
    // The person's question before the menu
    u32 menuMessage;
    MsgData *messageData;
};

LocalTvtPerson *LocalXtransceiverPerson_Create(const LocalTvtPersonFuncs *funcs, const LocalTvtPersonSetup *setup,
                                               HeapID heapId);
void LocalXtransceiverPerson_Free(LocalTvtPerson *person);
void LocalXtransceiverPerson_Main(LocalTvtPerson *person);
BOOL LocalXtransceiverPerson_IsEnd(LocalTvtPerson *person);
// Ends the call; the topic that says goodbye calls it
void LocalXtransceiverPerson_End(LocalTvtPerson *person);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_PERSON_H
