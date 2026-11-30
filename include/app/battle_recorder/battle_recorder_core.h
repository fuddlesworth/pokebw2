#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CORE_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CORE_H

#include "types.h"
#include "app/battle_recorder/battle_recorder.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_graphic.h"
#include "app/battle_recorder/battle_recorder_musical_look_proc.h"
#include "app/battle_recorder/battle_recorder_musical_send_proc.h"
#include "app/battle_recorder/battle_recorder_net.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_sidebar.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"
#include "system/battle/battle_record.h"
#include "system/net/net_gds_profile.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/save_data/save_data_musical.h"

// The Battle Recorder's core proc (br_core.c), which overlay 272's br_main.c runs. It holds the systems its screens
// share and runs the screens, the procs of overlays 268, 269 and 270, with br_proc_sys.c. The screens' parameters and
// procs are declared here until their own files are decompiled

// The screens, which index br_core.c's table. The previous screen's ID tells a screen's before function where it
// came from
enum {
    BATTLE_RECORDER_PROCID_START,
    BATTLE_RECORDER_PROCID_MENU,
    BATTLE_RECORDER_PROCID_RECORD,
    BATTLE_RECORDER_PROCID_BATTLE_SUBWAY,
    BATTLE_RECORDER_PROCID_RANDOM_MATCH,
    BATTLE_RECORDER_PROCID_BATTLE_VIDEO_RANK,
    BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEARCH,
    BATTLE_RECORDER_PROCID_CODE_INPUT,
    BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEND,
    BATTLE_RECORDER_PROCID_BATTLE_VIDEO_DELETE,
    BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SAVE,
    BATTLE_RECORDER_PROCID_MUSICAL_LOOK,
    BATTLE_RECORDER_PROCID_MUSICAL_SEND,
    BATTLE_RECORDER_PROCID_COUNT,
};

// The slots of saved battle videos: the player's own, then the downloaded ones
#define BATTLE_RECORDER_RECORD_NUMBER 4

// What the record screen plays, in its mode: a saved video's slot, or one of these
enum {
    BATTLE_RECORDER_RECORD_MODE_MINE,
    BATTLE_RECORDER_RECORD_MODE_OTHER1,
    BATTLE_RECORDER_RECORD_MODE_OTHER2,
    BATTLE_RECORDER_RECORD_MODE_OTHER3,
    // A video found in the rankings
    BATTLE_RECORDER_RECORD_MODE_BROWSE,
    // A video found by its number
    BATTLE_RECORDER_RECORD_MODE_CODE_INPUT,
};

// The saved battle videos, as the menus list them
struct BattleRecorderRecordInfo {
    BOOL isValid[BATTLE_RECORDER_RECORD_NUMBER];
    StringBuf *name[BATTLE_RECORDER_RECORD_NUMBER];
    u32 sex[BATTLE_RECORDER_RECORD_NUMBER];
    u64 videoNumber[BATTLE_RECORDER_RECORD_NUMBER];
    // Whether a musical photo is saved
    BOOL hasMusicalShot;
    BOOL isInit;
};

// The battle videos that a list from the Global Link can hold
#define BATTLE_RECORDER_OUTLINE_RECV_MAX 30

// A battle video of a downloaded list: the profile of its player and its header
typedef struct {
    GdsProfile profile;
    BattleRecHeader header;
} BattleRecorderOutline;

// The list of battle videos downloaded last, which the ranking screen fills and the record screen plays from
typedef struct {
    BattleRecorderOutline data[BATTLE_RECORDER_OUTLINE_RECV_MAX];
    // Set once the player has watched the video to its end
    u8 isSecure[BATTLE_RECORDER_OUTLINE_RECV_MAX];
    int data_num;
    // The video chosen from the list
    u32 select;
} BattleRecorderOutlineData;

// The data that outlives the core proc, while a battle video plays. br_main.c holds it
typedef struct {
    BattleRecorderOutlineData outline;
    // The server video number's low 32 bits, stored after an s32 cast; currently unread.
    u64 downloadedVideoNumberLowWord;
    BattleRecorderProcSystemRecovery procRecovery;
    u32 recordMode;
    BattleRecorderRecordInfo recordInfo;
    BattleRecorderButtonRecovery buttonRecovery;
    // Set from the battle setup's recordReadComplete when the video has played
    u32 recordReadComplete;
    BattleRecorderListPosition battleVideoRankListPosition;
    u32 battleVideoRankMode;
} BattleRecorderData;

// What the core proc was started for
enum {
    BATTLE_RECORDER_CORE_MODE_INIT,
    // After a battle video has played
    BATTLE_RECORDER_CORE_MODE_RETURN,
};

// What the core proc ended for
enum {
    BATTLE_RECORDER_CORE_RESULT_EXIT,
    BATTLE_RECORDER_CORE_RESULT_PLAY_VIDEO,
};

// The core proc's parameter
typedef struct {
    // BR_CORE_RESULT_*
    u32 result;
    u32 mode;
    BattleRecorderData *data;
    BattleRecorderParam *mainParam;
} BattleRecorderCoreParam;

// The screens' parameters, which their before functions fill

typedef struct {
    u32 mode;
    CellActorUnit *unit;
    BattleRecorderFade *fade;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    BattleRecorderSidebar *sidebar;
} BattleRecorderStartProcParam;

typedef struct {
    int menuID;
    u32 nextProcID;
    // What the screen that the menu starts does, such as the record screen's mode
    u32 nextMode;
    u32 fadeType;
    BattleRecorderFade *fade;
    CellActorUnit *unit;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    BattleRecorderRecordInfo *recordInfo;
    BattleRecorderButtonRecovery *buttonRecovery;
    u32 *result;
} BattleRecorderMenuProcParam;

typedef struct {
    // 1 to play the video
    u32 result;
    u32 isSecure;
    int mode;
    BattleRecorderFade *fade;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    CellActorUnit *unit;
    u64 videoNumber;
    BattleRecorderNet *net;
    GameData *gameData;
    u64 *downloadedVideoNumberLowWord;
    BattleRecorderOutlineData *outline;
    BOOL isRecovery;
    BattleRecorderRecordInfo *recordInfo;
    u32 *recordReadComplete;
} BattleRecorderRecordProcParam;

typedef struct {
    BattleRecorderFade *fade;
    CellActorUnit *unit;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    BSubwayScoreData *score;
    GameData *gameData;
} BattleRecorderBattleSubwayProcParam;

typedef struct {
    CellActorUnit *unit;
    BattleRecorderFade *fade;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    GameData *gameData;
    RndMatchData *record;
} BattleRecorderRndMatchProcParam;

typedef struct {
    u32 mode;
    BOOL isReturn;
    BattleRecorderFade *fade;
    CellActorUnit *unit;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    BattleRecorderNet *net;
    BattleRecorderOutlineData *outline;
    // What BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH searches for
    BattleRecorderNetVideoSearchData search;
    // Where the list was scrolled to, kept while a video of it is shown
    BattleRecorderListPosition *listPosition;
} BattleRecorderBattleVideoRankProcParam;

typedef struct {
    BattleRecorderFade *fade;
    CellActorUnit *unit;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    GameData *gameData;
    // What the player chose to search for
    BattleRecorderNetVideoSearchData search;
} BattleRecorderBattleVideoSearchProcParam;

typedef struct {
    BattleRecorderFade *fade;
    CellActorUnit *unit;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    u64 videoNumber;
} BattleRecorderCodeInputProcParam;

typedef struct {
    BattleRecorderFade *fade;
    CellActorUnit *unit;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    BattleRecorderNet *net;
    GameData *gameData;
} BattleRecorderBattleVideoSendProcParam;

typedef struct {
    // The slot of the video to delete
    int mode;
    BattleRecorderFade *fade;
    CellActorUnit *unit;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    GameData *gameData;
    BattleRecorderRecordInfo *recordInfo;
    // TRUE if a video was deleted
    BOOL isDelete;
} BattleRecorderBattleVideoDeleteProcParam;

typedef struct {
    BattleRecorderFade *fade;
    CellActorUnit *unit;
    BattleRecorderResource *res;
    BattleRecorderNet *net;
    BattleRecorderProcSystem *procSystem;
    GameData *gameData;
    BattleRecorderRecordInfo *recordInfo;
    u64 videoNumber;
    u32 isSecure;
    // TRUE if the video was saved, to the slot
    BOOL isSave;
    u32 saveSlot;
} BattleRecorderBattleVideoSaveProcParam;

// The screens' procs
extern const GameProcFunctions BATTLE_RECORDER_START_PROC_FUNCTIONS;
extern const GameProcFunctions BATTLE_RECORDER_MENU_PROC_FUNCTIONS;
extern const GameProcFunctions BATTLE_RECORDER_RECORD_PROC_FUNCTIONS;
extern const GameProcFunctions BATTLE_RECORDER_BATTLE_SUBWAY_PROC_FUNCTIONS;
extern const GameProcFunctions BATTLE_RECORDER_RANDOM_MATCH_PROC_FUNCTIONS;
extern const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_RANK_PROC_FUNCTIONS;
extern const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PROC_FUNCTIONS;
extern const GameProcFunctions BATTLE_RECORDER_CODE_INPUT_PROC_FUNCTIONS;
extern const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_SEND_PROC_FUNCTIONS;
extern const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_DELETE_PROC_FUNCTIONS;
extern const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_SAVE_PROC_FUNCTIONS;

extern const GameProcFunctions BATTLE_RECORDER_CORE_PROC_FUNCTIONS;

enum {
    BATTLE_RECORDER_RECORD_RESULT_NONE = 0,
    BATTLE_RECORDER_RECORD_RESULT_PLAY_VIDEO = 1,
};

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CORE_H
