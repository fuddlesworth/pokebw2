// The ROM names this file fest_mission_data.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/system_funfest_mission.h"
#include "system/ui/ui_word_set.h"

// Set in Black 2 and clear in White 2
#ifdef BLACK2
#define MISSION_VERSION_BIT 1
#else
#define MISSION_VERSION_BIT 0
#endif

// The word kind for each mission-header kind; 0 and 3 have no target-word handler.
const u8 gFunfestMissionTargetWordKinds[8] = {
    0, FUNFEST_TARGET_SPECIES, FUNFEST_TARGET_SPECIES, 3, FUNFEST_TARGET_ITEM, FUNFEST_TARGET_ITEM, 0, 0
};

FestivalText *getTextFileForFunfestMissions(HeapID heapId) {
    FestivalText *text = GFL_HeapAllocate(heapId, sizeof(FestivalText), TRUE, "fest_mission_data.c", 0x46);
    text->archive = GFL_ArcSystemCreateFileHandle(ARCID_FMISSION_DATA, heapId);
    text->message = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_FUNFEST_MISSIONS, heapId);
    return text;
}

void FestivalText_Free(FestivalText *text) {
    GFL_MessageDataFree(text->message);
    GFL_ArcToolFree(text->archive);
    GFL_HeapFree(text);
}

FunfestMissionHeader *FunfestMissionData_LoadHeaders(ArcTool *arc, HeapID heapId) {
    return GFL_ArcToolReadHeapNew(arc, 0, heapId);
}

void FunfestMissionData_Load(ArcTool *arc, u8 index, FunfestMissionData *dest) {
    GFL_ArcToolReadRange(arc, 0, index * sizeof(dest->header), sizeof(dest->header), &dest->header);
    GFL_ArcToolReadRange(arc, 1, index * sizeof(dest->params), sizeof(dest->params), &dest->params);
}

FunfestMissionData *FunfestMissionData_LoadAll(ArcTool *arc, HeapID heapId) {
    s32 i;
    FunfestMissionData *missions;

    missions =
        GFL_HeapAllocate(heapId, sizeof(FunfestMissionData) * FUNFEST_MISSION_COUNT, TRUE, "fest_mission_data.c", 0x91);
    for (i = 0; i < FUNFEST_MISSION_COUNT; i++) {
        FunfestMissionData_Load(arc, i, &missions[i]);
    }
    return missions;
}

FunfestMissionData *FestivalText_LoadAllMissions(FestivalText *text, HeapID heapId) {
    return FunfestMissionData_LoadAll(text->archive, heapId);
}

void FunfestMission_Load(ArcTool *arc, u8 index, u32 level, FunfestMissionConfig *mission) {
    FunfestMissionData data;
    FunfestMissionParams *params;

    MI_CpuFill8(mission, 0, sizeof(FunfestMissionConfig));
    FunfestMissionData_Load(arc, index, &data);
    params = &data.params;
    mission->info.index = index;
    mission->info.level = level;
    mission->info.target = params->target;
    mission->info.targetVariant = params->targetVariant;
    mission->info.isSpecial = 0;
    mission->info.isBlack = MISSION_VERSION_BIT;
    mission->info.rewardItem = params->rewardItem;
    mission->info.rewardItemCount = params->levels[level].rewardItemCount;
    mission->info.count = params->levels[level].count;
    mission->info.endsAtTarget = params->endsAtTarget;
    mission->info.stagePatterns = params->stagePatterns;
    mission->info.requiredFlag = params->requiredFlag;
    mission->info.bonusMode = params->bonusMode;
    mission->info.logValue = 0;
    mission->info.seconds = params->levels[level].seconds;
    mission->info.rewardItem2 = params->rewardItem2;
    mission->info.rewardItem2Count = params->rewardItem2Count;
    mission->info.targetKind = params->targetKind;
    mission->info.extraSecondsIndex = params->extraSecondsIndex;
    mission->info.messageId = params->messageId;
    mission->info.resultMessageId = params->resultMessageId;
    mission->header = data.header;
}

void FestivalText_LoadMission(FestivalText *text, u8 index, u32 level, FunfestMissionConfig *mission) {
    FunfestMission_Load(text->archive, index, level, mission);
}

void FunfestMission_GetMessage(FestivalText *text, StringBuf *dest, const FunfestMissionConfig *mission,
                               HeapID heapId) {
    WordSet *wordSet = GFL_WordSetSystemCreate(2, 0x49, HEAPID_TAIL(heapId));
    StringBuf *message = GFL_StringBufCreate(0x25, HEAPID_TAIL(heapId));

    FunfestMission_SetTargetWord(wordSet, message, 0, gFunfestMissionTargetWordKinds[mission->header.kind],
                                 mission->info.target);
    WordSetNumber(wordSet, 1, mission->info.count, 3, 0, 1);
    GFL_MessageDataLoadStringBuffer(text->message, mission->info.messageId, message);
    GFL_WordSetFormatStringBuffer(wordSet, dest, message);
    GFL_StringBufFree(message);
    GFL_WordSetSystemFree(wordSet);
}

void FunfestMission_GetResultMessage(FestivalText *text, StringBuf *dest, const FunfestMissionConfig *mission,
                                     HeapID heapId) {
    WordSet *wordSet = GFL_WordSetSystemCreate(2, 0x49, HEAPID_TAIL(heapId));
    StringBuf *message = GFL_StringBufCreate(0xa1, HEAPID_TAIL(heapId));

    FunfestMission_SetTargetWord(wordSet, message, 0, gFunfestMissionTargetWordKinds[mission->header.kind],
                                 mission->info.target);
    WordSetNumber(wordSet, 1, mission->info.count, 5, 0, 1);
    GFL_MessageDataLoadStringBuffer(text->message, mission->info.resultMessageId, message);
    GFL_WordSetFormatStringBuffer(wordSet, dest, message);
    GFL_StringBufFree(message);
    GFL_WordSetSystemFree(wordSet);
}

void FunfestMission_SetTargetWord(WordSet *wordSet, StringBuf *unused, u32 index, u32 kind, u32 target) {
    switch (kind) {
    case FUNFEST_TARGET_SPECIES:
        WordSet_LoadSpeciesName(wordSet, index, (u16)target);
        break;
    case FUNFEST_TARGET_ITEM:
        loadItemNameToStringBuffer(wordSet, index, target);
        break;
    }
}
