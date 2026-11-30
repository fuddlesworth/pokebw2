#ifndef POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_DATA_H
#define POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_DATA_H

#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/save_data/save_data_funfest.h"

// The availability codes stored in FunfestMissionHeader.version; download codes name their receipt flag
// 3, the availability of missions 45 to 50, has no case, so they are never offered
enum {
    FUNFEST_MISSION_AVAILABILITY_BOTH = 0,
    FUNFEST_MISSION_AVAILABILITY_WHITE2 = 1,
    FUNFEST_MISSION_AVAILABILITY_BLACK2 = 2,
    FUNFEST_MISSION_AVAILABILITY_DOWNLOAD_FLAG_2 = 4,
    FUNFEST_MISSION_AVAILABILITY_DOWNLOAD_FLAG_3 = 5,
    FUNFEST_MISSION_AVAILABILITY_DOWNLOAD_FLAG_4 = 6,
    FUNFEST_MISSION_AVAILABILITY_DOWNLOAD_FLAG_5 = 7,
};

// The Funfest missions' data and text, overlay 27's fest_mission_data.c

struct FestivalText {
    ArcTool *archive;
    MessageData *message;
};

// A mission's entry in file 0 of the missions' archive
typedef struct {
    // The mission kind, used to index gFunfestMissionTargetWordKinds
    u8 kind;
    // Where the mission is available: 0 in both versions, 1 in White 2 alone and 2 in Black 2 alone, and 4 to 7
    // once a download that isOneShotDRObtained checks (as this minus 2) is received
    u8 version;
    // An event flag that is set when the mission is cleared for the first time, or 0
    u16 clearFlag;
} FunfestMissionHeader;

// The kinds of mission that run on the field (fes_gimmick.c), FunfestMissionHeader's kind
enum {
    MISSION_FLAGS = 2,
    MISSION_HOLLOW,
    MISSION_SPARKLE,
    MISSION_PEOPLE,
};

// A mission's entry in file 1
typedef struct {
    // FunfestMissionInfo's fields of the same names
    u8 endsAtTarget;
    u8 unk01;
    u8 extraSecondsIndex;
    u8 bonusMode;
    u8 rewardItem2Count;
    // What the mission's target counts, which picks the unit of its score (FunfestMissionInfo's targetKind)
    u8 targetKind;
    u8 messageId;
    u8 resultMessageId;
    u16 rewardItem2;
    u16 target;
    u16 targetVariant;
    u16 rewardItem;
    u16 unlockFlag;
    u16 requiredFlag;
    u32 stagePatterns;
    // By the mission's level
    struct {
        u16 seconds;
        u8 count;
        u8 rewardItemCount;
    } levels[4];
} FunfestMissionParams;

// A mission, from files 0 and 1 of the missions' archive
typedef struct {
    FunfestMissionHeader header;
    FunfestMissionParams params;
} FunfestMissionData;

// What the kinds of target are
enum {
    FUNFEST_TARGET_SPECIES = 1,
    FUNFEST_TARGET_ITEM,
};

// The target-word kind for each FunfestMissionHeader.kind; only species and item kinds are handled
extern const u8 gFunfestMissionTargetWordKinds[8];

FestivalText *getTextFileForFunfestMissions(HeapID heapId);
void FestivalText_Free(FestivalText *text);
FunfestMissionHeader *FunfestMissionData_LoadHeaders(ArcTool *arc, HeapID heapId);
void FunfestMissionData_Load(ArcTool *arc, u8 index, FunfestMissionData *dest);
// All the missions
FunfestMissionData *FunfestMissionData_LoadAll(ArcTool *arc, HeapID heapId);
FunfestMissionData *FestivalText_LoadAllMissions(FestivalText *text, HeapID heapId);
// A mission at a level, as the festival keeps it (FunfestMissionConfig, system/system_funfest_mission.h)
void FunfestMission_Load(ArcTool *arc, u8 index, u32 level, FunfestMissionConfig *mission);
void FestivalText_LoadMission(FestivalText *text, u8 index, u32 level, FunfestMissionConfig *mission);
// The mission's message and result message, with its target and count
void FunfestMission_GetMessage(FestivalText *text, StringBuf *dest, const FunfestMissionConfig *mission, HeapID heapId);
void FunfestMission_GetResultMessage(FestivalText *text, StringBuf *dest, const FunfestMissionConfig *mission,
                                     HeapID heapId);
void FunfestMission_SetTargetWord(WordSet *wordSet, StringBuf *unused, u32 index, u32 kind, u32 target);

#endif // POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_DATA_H
