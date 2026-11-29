// The ROM names this file local_tvt_person.c.
#include "communication/xtransceiver/local/local_person.h"
#include "types.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"

// The steps of LocalXtransceiverPerson_SequenceTopic
enum {
    LOCAL_XTRANSCEIVER_PERSON_TOPIC_TOPIC,
    LOCAL_XTRANSCEIVER_PERSON_TOPIC_MENU,
};

// The steps of LocalXtransceiverPerson_SequenceMenu
enum {
    LOCAL_XTRANSCEIVER_PERSON_MENU_PROMPT,
    LOCAL_XTRANSCEIVER_PERSON_MENU_WAIT_PROMPT,
    LOCAL_XTRANSCEIVER_PERSON_MENU_DELAY,
    LOCAL_XTRANSCEIVER_PERSON_MENU_CREATE_MENU,
    LOCAL_XTRANSCEIVER_PERSON_MENU_SELECT_TOPIC,
    LOCAL_XTRANSCEIVER_PERSON_MENU_START_TOPIC,
};

// The steps of LocalXtransceiverPerson_SequenceGreet
enum {
    LOCAL_XTRANSCEIVER_PERSON_GREET_GREET,
    LOCAL_XTRANSCEIVER_PERSON_GREET_MENU,
};

// The call with a person on the Xtransceiver, named after the ROM's "local_tvt_person.c": the person greets, then
// asks what to talk about and talks about the topic the player picks, until a topic ends the call. What a person
// says is in its own file

struct LocalXtransceiverPerson {
    u16 heapId;
    LocalXtransceiverPersonFuncs funcs;
    LocalXtransceiverPersonSetup setup;
    LocalXtransceiverSequence *seq;
    LocalXtransceiverMenu *menu;
    u32 selected;
    u32 timer;
};

static void LocalXtransceiverPerson_SequenceGreet(LocalXtransceiverSequence *seq, int *step, void *work);
static void LocalXtransceiverPerson_SequenceMenu(LocalXtransceiverSequence *seq, int *step, void *work);
static void LocalXtransceiverPerson_SequenceTopic(LocalXtransceiverSequence *seq, int *step, void *work);

LocalXtransceiverPerson *LocalXtransceiverPerson_Create(const LocalXtransceiverPersonFuncs *funcs,
                                                        const LocalXtransceiverPersonSetup *setup, HeapID heapId) {
    LocalXtransceiverPerson *person =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverPerson), TRUE, "local_tvt_person.c", 79);

    person->heapId = heapId;
    person->funcs = *funcs;
    person->setup = *setup;
    person->seq = LocalXtransceiverSequence_Create(person, LocalXtransceiverPerson_SequenceGreet, heapId);
    return person;
}

void LocalXtransceiverPerson_Free(LocalXtransceiverPerson *person) {
    LocalXtransceiverSequence_Free(person->seq);
    if (person->funcs.free != NULL) {
        person->funcs.free(person, &person->setup, person->funcs.work);
    }
    GFL_HeapFree(person);
}

void LocalXtransceiverPerson_Main(LocalXtransceiverPerson *person) {
    LocalXtransceiverSequence_Main(person->seq);
}

BOOL LocalXtransceiverPerson_IsEnd(LocalXtransceiverPerson *person) {
    return LocalXtransceiverSequence_IsEnd(person->seq);
}

void LocalXtransceiverPerson_End(LocalXtransceiverPerson *person) {
    LocalXtransceiverSequence_End(person->seq);
}

static void LocalXtransceiverPerson_SequenceGreet(LocalXtransceiverSequence *seq, int *step, void *work) {
    LocalXtransceiverPerson *person = work;

    switch (*step) {
    case LOCAL_XTRANSCEIVER_PERSON_GREET_GREET:
        if (person->funcs.greet(person, &person->setup, person->funcs.work)) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_PERSON_GREET_MENU:
        LocalXtransceiverSequence_SetNext(seq, LocalXtransceiverPerson_SequenceMenu);
        break;
    }
}

static void LocalXtransceiverPerson_SequenceMenu(LocalXtransceiverSequence *seq, int *step, void *work) {
    LocalXtransceiverPerson *person = work;
    u32 i = 0;
    LocalXtransceiverFace *face = LocalXtransceiverCharacter_GetFace(person->setup.character, 0);

    switch (*step) {
    case LOCAL_XTRANSCEIVER_PERSON_MENU_PROMPT:
        LocalXtransceiverFace_Talk(face, person->funcs.messageData, person->funcs.menuMessage);
        (*step)++;
        break;
    case LOCAL_XTRANSCEIVER_PERSON_MENU_WAIT_PROMPT:
        if (LocalXtransceiverFace_UpdateTalk(face, person->setup.character)) {
            person->timer = 0;
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_PERSON_MENU_DELAY:
        if (person->timer++ > 15) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_PERSON_MENU_CREATE_MENU: {
        LocalXtransceiverMenuSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.message = person->setup.message;
        setup.unit = person->setup.unit;
        setup.messageData = person->funcs.messageData;
        setup.count = person->funcs.topicCount;
        setup.cursor = person->selected;
        for (; i < person->funcs.topicCount; i++) {
            setup.items[i] = person->funcs.topicNames[i];
        }
        person->menu = LocalXtransceiverMenu_Create(&setup, person->heapId);
        (*step)++;
        break;
    }
    case LOCAL_XTRANSCEIVER_PERSON_MENU_SELECT_TOPIC:
        LocalXtransceiverMenu_Main(person->menu);
        if (LocalXtransceiverMenu_IsEnd(person->menu)) {
            person->selected = LocalXtransceiverMenu_GetSelected(person->menu);
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_PERSON_MENU_START_TOPIC:
        LocalXtransceiverMenu_Free(person->menu);
        LocalXtransceiverSequence_SetNext(seq, LocalXtransceiverPerson_SequenceTopic);
        break;
    }
}

static void LocalXtransceiverPerson_SequenceTopic(LocalXtransceiverSequence *seq, int *step, void *work) {
    LocalXtransceiverPerson *person = work;

    switch (*step) {
    case LOCAL_XTRANSCEIVER_PERSON_TOPIC_TOPIC:
        if (person->funcs.topics[person->selected](person, &person->setup, person->funcs.work)) {
            (*step)++;
        }
        break;
    case LOCAL_XTRANSCEIVER_PERSON_TOPIC_MENU:
        LocalXtransceiverSequence_SetNext(seq, LocalXtransceiverPerson_SequenceMenu);
        break;
    }
}
