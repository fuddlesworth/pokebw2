// The ROM names this file fmission_log_accessor_fv.c.
#include "types.h"
#include "entralink/funfest_mission/funfest_mission_log_accessor_view.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "system/net/net_funfest_mission_beacon.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_high_link.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"

// How the Funfest mission's view reads the festival's lists, named after the ROM's "fmission_log_accessor_fv.c". The
// names are ours

// What FunfestMission_GetLogCategory says a log entry's value is
enum {
    LOG_VALUE_NONE,
    LOG_VALUE_ITEM,
    LOG_VALUE_ZONE,
    LOG_VALUE_MOVE,
    LOG_VALUE_TEXT,
    LOG_VALUE_PASS_POWER,
    LOG_VALUE_SPECIES,
};

u8 FunfestMissionLogFV_GetCount(FunfestMissionLog *log) {
    return log->count;
}

u8 FunfestMissionLogFV_GetTop(FunfestMissionLog *log) {
    return log->top;
}

void FunfestMissionLogFV_SetTop(FunfestMissionLog *log, u8 top) {
    log->top = top;
}

FunfestMissionLogEntry *FunfestMissionLogFV_AllocEntry(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(FunfestMissionLogEntry), TRUE, "fmission_log_accessor_fv.c", 91);
}

BOOL FunfestMissionLogFV_PopEntry(FunfestMissionLog *log, FunfestMissionLogEntry *dest) {
    if (log->entries[0].kind == LOG_KIND_NONE) {
        return FALSE;
    }
    *dest = log->entries[0];
    MI_CpuCopy8(&log->entries[1], &log->entries[0], sizeof(FunfestMissionLogEntry) * (FUNFEST_MISSION_LOG_MAX - 1));
    FunfestMissionLogEntry_Clear(&log->entries[FUNFEST_MISSION_LOG_MAX - 1]);
    log->count--;
    return TRUE;
}

int FunfestMissionLogFV_GetIndex(FunfestMissionLog *log, int offset) {
    int index = log->newestIndex;

    if (offset < 0) {
        index = index + offset + FUNFEST_MISSION_LOG_MAX;
    } else {
        index = index + offset;
    }
    return index % FUNFEST_MISSION_LOG_MAX;
}

int FunfestMissionLogFV_PushEntry(FunfestMissionLog *log, FunfestMissionLogEntry *entry) {
    int index = FunfestMissionLogFV_GetIndex(log, -1);

    log->entries[index] = *entry;
    log->newestIndex = index;
    if (log->count < FUNFEST_MISSION_LOG_MAX) {
        log->count++;
    }
    return 0;
}

BOOL FunfestMissionLogFV_GetEntry(FunfestMissionLog *log, FunfestMissionLogEntry *dest, int offset) {
    FunfestMissionLogEntry *entry = &log->entries[FunfestMissionLogFV_GetIndex(log, offset)];

    if (entry->kind == LOG_KIND_NONE) {
        return FALSE;
    }
    *dest = *entry;
    return TRUE;
}

u16 FunfestMissionLogFV_GetPassPower(FunfestMissionPassPowers *passPowers, StringBuf *name, int *received) {
    if (passPowers->own.passPower != PASS_POWER_NONE) {
        GFL_StringBufLoadFixedString(name, passPowers->own.name, NELEMS(passPowers->own.name));
        *received = passPowers->own.received;
        return passPowers->own.passPower;
    }
    if (passPowers->count == 0) {
        return PASS_POWER_NONE;
    }
    GFL_StringBufLoadFixedString(name, passPowers->others[0].name, NELEMS(passPowers->others[0].name));
    *received = passPowers->others[0].received;
    return passPowers->others[0].passPower;
}

void FunfestMissionLogFV_RemovePassPower(FunfestMissionPassPowers *passPowers, BOOL received) {
    if (received) {
        if (passPowers->count != 0) {
            MI_CpuCopy8(&passPowers->others[1], &passPowers->others[0], sizeof(FunfestMissionPassPower));
            FunfestMissionPassPower_Clear(&passPowers->others[1]);
            passPowers->count--;
        }
    } else {
        FunfestMissionPassPower_Clear(&passPowers->own);
    }
}

void FunfestMissionLogEntryFV_GetText(FunfestMissionLogEntry *entry, StringBuf *dest) {
    GFL_StringBufLoadFixedString(dest, entry->text, NELEMS(entry->text));
}

u8 FunfestMissionLogEntryFV_GetLook(FunfestMissionLogEntry *entry) {
    if (entry->gender == GENDER_MALE) {
        return entry->look;
    }
    return entry->look + 8;
}

u8 FunfestMissionLogEntryFV_GetGender(FunfestMissionLogEntry *entry) {
    return entry->gender;
}

BOOL FunfestMissionLogEntryFV_IsOwn(FunfestMissionLogEntry *entry) {
    return entry->own;
}

u8 FunfestMissionLogEntryFV_GetKind(FunfestMissionLogEntry *entry) {
    return entry->kind;
}

u16 FunfestMissionLogEntryFV_GetValue(FunfestMissionLogEntry *entry) {
    return entry->value;
}

u16 FunfestMissionLogEntryFV_GetScore(FunfestMissionLogEntry *entry) {
    return entry->score;
}

void FunfestMissionLogEntryFV_SetWords(FunfestMissionLogEntry *entry, WordSet *wordSet, HeapID heapId) {
    StringBuf *name;

    GFL_WordSetClearAll(wordSet);
    name = GFL_StringBufCreate(11, HEAPID_TAIL(heapId));
    if (name == NULL) {
        return;
    }
    switch (FunfestMission_GetLogCategory(entry->kind)) {
    case LOG_VALUE_ITEM:
        loadItemTextNameToStringBuffer(wordSet, 0, entry->value);
        break;
    case LOG_VALUE_ZONE:
        loadLocationNameToStringBuffer(wordSet, 0, ZoneData_GetPlaceNameID(entry->value));
        break;
    case LOG_VALUE_MOVE:
        loadMoveNameToStringBuffer(wordSet, 0, entry->value);
        break;
    case LOG_VALUE_TEXT:
        FunfestMissionLogEntryFV_GetText(entry, name);
        GFL_WordSetSetStringBuffer(wordSet, 0, name, entry->gender, 1, 2);
        break;
    case LOG_VALUE_PASS_POWER:
        FunfestMissionLogEntry_GetName(entry, name);
        GFL_WordSetSetStringBuffer(wordSet, 0, name, entry->gender, 1, 2);
        loadPassPowerToStringBuffer(wordSet, 1, entry->value);
        break;
    case LOG_VALUE_SPECIES:
        WordSet_LoadSpeciesName(wordSet, 0, entry->value);
        break;
    }
    GFL_StringBufFree(name);
}
