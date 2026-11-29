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
    BR_PROCID_START,
    BR_PROCID_MENU,
    BR_PROCID_RECORD,
    BR_PROCID_BTLSUBWAY,
    BR_PROCID_RNDMATCH,
    BR_PROCID_BV_RANK,
    BR_PROCID_BV_SEARCH,
    BR_PROCID_CODEIN,
    BR_PROCID_BV_SEND,
    BR_PROCID_BV_DELETE,
    BR_PROCID_BV_SAVE,
    BR_PROCID_MUSICAL_LOOK,
    BR_PROCID_MUSICAL_SEND,
    BR_PROCID_MAX,
};

// The slots of saved battle videos: the player's own, then the downloaded ones
#define BR_RECORD_NUM 4

// What the record screen plays, in its mode: a saved video's slot, or one of these
enum {
    BR_RECORD_MODE_MINE,
    BR_RECORD_MODE_OTHER1,
    BR_RECORD_MODE_OTHER2,
    BR_RECORD_MODE_OTHER3,
    // A video found in the rankings
    BR_RECORD_MODE_BROWSE,
    // A video found by its number
    BR_RECORD_MODE_CODEIN,
};

// The saved battle videos, as the menus list them
struct BrRecordInfo {
    BOOL isValid[BR_RECORD_NUM];
    StrBuf *name[BR_RECORD_NUM];
    u32 sex[BR_RECORD_NUM];
    u64 videoNumber[BR_RECORD_NUM];
    // Whether a musical photo is saved
    BOOL hasMusicalShot;
    BOOL isInit;
};

// The battle videos that a list from the Global Link can hold
#define BR_OUTLINE_RECV_MAX 30

// A battle video of a downloaded list: the profile of its player and its header
typedef struct {
    GdsProfile profile;
    BattleRecHeader header;
} BrOutline;

// The list of battle videos downloaded last, which the ranking screen fills and the record screen plays from
typedef struct {
    BrOutline data[BR_OUTLINE_RECV_MAX];
    // Set once the player has watched the video to its end
    u8 isSecure[BR_OUTLINE_RECV_MAX];
    int data_num;
    // The video chosen from the list
    u32 select;
} BrOutlineData;

// The data that outlives the core proc, while a battle video plays. br_main.c holds it
typedef struct {
    BrOutlineData outline;
    // The server video number's low 32 bits, stored after an s32 cast; currently unread.
    u64 downloadedVideoNumberLowWord;
    BrProcSysRecovery procRecovery;
    u32 recordMode;
    BrRecordInfo recordInfo;
    BrBtnRecovery btnRecovery;
    // Set from the battle setup's recReadComplete when the video has played
    u32 recReadComplete;
    BrListPos bvRankListPos;
    u32 bvRankMode;
} BrData;

// What the core proc was started for
enum {
    BR_CORE_MODE_INIT,
    // After a battle video has played
    BR_CORE_MODE_RETURN,
};

// What the core proc ended for
enum {
    BR_CORE_RESULT_EXIT,
    BR_CORE_RESULT_PLAY_VIDEO,
};

// The core proc's parameter
typedef struct {
    // BR_CORE_RESULT_*
    u32 result;
    u32 mode;
    BrData *data;
    BattleRecorderParam *mainParam;
} BrCoreParam;

// The screens' parameters, which their before functions fill

typedef struct {
    u32 mode;
    CellActorUnit *unit;
    BrFade *fade;
    BrRes *res;
    BrProcSys *procSys;
    BrSidebar *sidebar;
} BrStartProcParam;

typedef struct {
    int menuID;
    u32 nextProcID;
    // What the screen that the menu starts does, such as the record screen's mode
    u32 nextMode;
    u32 fadeType;
    BrFade *fade;
    CellActorUnit *unit;
    BrRes *res;
    BrProcSys *procSys;
    BrRecordInfo *recordInfo;
    BrBtnRecovery *btnRecovery;
    u32 *result;
} BrMenuProcParam;

typedef struct {
    // 1 to play the video
    u32 result;
    u32 isSecure;
    int mode;
    BrFade *fade;
    BrRes *res;
    BrProcSys *procSys;
    CellActorUnit *unit;
    u64 videoNumber;
    BrNet *net;
    GameData *gameData;
    u64 *downloadedVideoNumberLowWord;
    BrOutlineData *outline;
    BOOL isRecovery;
    BrRecordInfo *recordInfo;
    u32 *recReadComplete;
} BrRecordProcParam;

typedef struct {
    BrFade *fade;
    CellActorUnit *unit;
    BrRes *res;
    BrProcSys *procSys;
    BSubwayScoreData *score;
    GameData *gameData;
} BrBtlSubwayProcParam;

typedef struct {
    CellActorUnit *unit;
    BrFade *fade;
    BrRes *res;
    BrProcSys *procSys;
    GameData *gameData;
    RndMatchData *record;
} BrRndMatchProcParam;

typedef struct {
    u32 mode;
    BOOL isReturn;
    BrFade *fade;
    CellActorUnit *unit;
    BrRes *res;
    BrProcSys *procSys;
    BrNet *net;
    BrOutlineData *p_outline;
    // What BR_BVRANK_MODE_SEARCH searches for
    BrNetVideoSearchData search;
    // Where the list was scrolled to, kept while a video of it is shown
    BrListPos *listPos;
} BrBvRankProcParam;

typedef struct {
    BrFade *fade;
    CellActorUnit *unit;
    BrRes *res;
    BrProcSys *procSys;
    GameData *gameData;
    // What the player chose to search for
    BrNetVideoSearchData search;
} BrBvSearchProcParam;

typedef struct {
    BrFade *fade;
    CellActorUnit *unit;
    BrRes *res;
    BrProcSys *procSys;
    u64 videoNumber;
} BrCodeInProcParam;

typedef struct {
    BrFade *fade;
    CellActorUnit *unit;
    BrRes *res;
    BrProcSys *procSys;
    BrNet *net;
    GameData *gameData;
} BrBvSendProcParam;

typedef struct {
    // The slot of the video to delete
    int mode;
    BrFade *fade;
    CellActorUnit *unit;
    BrRes *res;
    BrProcSys *procSys;
    GameData *gameData;
    BrRecordInfo *recordInfo;
    // TRUE if a video was deleted
    BOOL isDelete;
} BrBvDeleteProcParam;

typedef struct {
    BrFade *fade;
    CellActorUnit *unit;
    BrRes *res;
    BrNet *net;
    BrProcSys *procSys;
    GameData *gameData;
    BrRecordInfo *recordInfo;
    u64 videoNumber;
    u32 isSecure;
    // TRUE if the video was saved, to the slot
    BOOL isSave;
    u32 saveSlot;
} BrBvSaveProcParam;

// The screens' procs
extern const GameProcFunctions BR_START_PROC_FUNCTIONS;
extern const GameProcFunctions BR_MENU_PROC_FUNCTIONS;
extern const GameProcFunctions BR_RECORD_PROC_FUNCTIONS;
extern const GameProcFunctions BR_BTLSUBWAY_PROC_FUNCTIONS;
extern const GameProcFunctions BR_RNDMATCH_PROC_FUNCTIONS;
extern const GameProcFunctions BR_BVRANK_PROC_FUNCTIONS;
extern const GameProcFunctions BR_BVSEARCH_PROC_FUNCTIONS;
extern const GameProcFunctions BR_CODEIN_PROC_FUNCTIONS;
extern const GameProcFunctions BR_BVSEND_PROC_FUNCTIONS;
extern const GameProcFunctions BR_BVDELETE_PROC_FUNCTIONS;
extern const GameProcFunctions BR_BVSAVE_PROC_FUNCTIONS;

extern const GameProcFunctions BR_CORE_PROC_FUNCTIONS;

enum {
    BR_RECORD_RESULT_NONE = 0,
    BR_RECORD_RESULT_PLAY_VIDEO = 1,
};

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CORE_H
