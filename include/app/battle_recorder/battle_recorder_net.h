#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_NET_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_NET_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/battle/battle_record.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"

// The Battle Recorder's connection to the Global Link (br_net.c), used by its online modes

BattleRecorderNet *BattleRecorderNet_Init(GameData *gameData, u32 loginBuffer, HeapID heapId);
void BattleRecorderNet_Exit(BattleRecorderNet *net);
void BattleRecorderNet_Main(BattleRecorderNet *net);

// What a search for battle videos asks for
typedef struct {
    // The species the videos have, or BATTLE_RECORDER_NET_VIDEO_SEARCH_MONSNO_NONE
    u16 monsno;
    // Where the videos' players live, or BATTLE_RECORDER_NET_VIDEO_SEARCH_AREA_NONE in both
    u8 country;
    u8 area;
    // The videos' battle mode, a line of the search screen's list, or BATTLE_RECORDER_NET_VIDEO_SEARCH_MODE_NONE
    u32 mode;
} BattleRecorderNetVideoSearchData;

#define BATTLE_RECORDER_NET_VIDEO_SEARCH_MONSNO_NONE 0xffff
#define BATTLE_RECORDER_NET_VIDEO_SEARCH_AREA_NONE 0xff
#define BATTLE_RECORDER_NET_VIDEO_SEARCH_MODE_NONE 19

// The data of a request to the Global Link
typedef union {
    struct {
        union {
            // The musical photo upload, request 0, sends the photo
            MusicalShot *data;
            // The species whose musical photos request 1 downloads
            u16 species;
            // The arguments of request 4
            struct {
                u16 searchSpecies;
                u8 country;
                u8 area;
            };
        };
        u32 searchMode;
    };
    // The arguments of request 4, as the search screen gives them
    BattleRecorderNetVideoSearchData search;
    // The number of the battle video that requests 3 and 8 download and mark
    u64 dataNumber;
} BattleRecorderNetRequestParam;

// A musical photo downloaded from the Global Link, after the profile of the player who sent it
typedef struct {
    // A GdsProfile, whose layout isn't recovered yet
    u8 profile[0x80];
    MusicalShot shot;
} BattleRecorderMusicalShotRecv;

// The requests BattleRecorderNet_StartRequest starts
enum {
    BATTLE_RECORDER_NET_REQUEST_UPLOAD_MUSICAL_SHOT,
    BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_MUSICAL_SHOT,
    BATTLE_RECORDER_NET_REQUEST_UPLOAD_VIDEO,
    BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO,
    BATTLE_RECORDER_NET_REQUEST_SEARCH_VIDEO,
    BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO_LIST1,
    BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO_LIST3,
    BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO_LIST2,
    BATTLE_RECORDER_NET_REQUEST_FAVORITE_VIDEO,
    BATTLE_RECORDER_NET_REQUEST_COUNT,
};

// Starts a request, BR_NET_REQUEST_*
void BattleRecorderNet_StartRequest(BattleRecorderNet *net, int type, const BattleRecorderNetRequestParam *param);
// TRUE once the request has finished
BOOL BattleRecorderNet_IsRequestEnd(BattleRecorderNet *net);
// Returns a status from 0 to 3 and consumes any valid GDS result, including those returning 0.
// messageID may be NULL and is written only for results that map to a message; otherwise it is unchanged.
// No reported error includes deliberately ignored favorite-request failures. The default
// error route need not write messageID; request errors have an optional mapped message.
// Fatal errors record an HTTP-check failure and set isFailed. Keep the BOOL API type.
BOOL BattleRecorderNet_GetResultMessage(BattleRecorderNet *net, u32 *messageID);
// What BattleRecorderNet_CheckError finds. BATTLE_RECORDER_NET_ERROR_FAILED ends the Battle Recorder's screens
enum {
    BATTLE_RECORDER_NET_ERROR_NONE,
    BATTLE_RECORDER_NET_ERROR_DISCONNECTED,
    BATTLE_RECORDER_NET_ERROR_FAILED,
};

// Returns a BR_NET_ERROR_*
u32 BattleRecorderNet_CheckError(BattleRecorderNet *net);
// TRUE once the connection has failed
BOOL BattleRecorderNet_IsFailed(BattleRecorderNet *net);
// TRUE once the photos are downloaded, then giving up to tableMax of them in tbl and their number in recvNumber
BOOL BattleRecorderNet_GetDownloadMusicalShot(BattleRecorderNet *net, BattleRecorderMusicalShotRecv **tbl, int tableMax,
                                              int *recvNumber);

// Once the video's upload is finished, TRUE and the video's number
BOOL BattleRecorderNet_GetUploadVideoNumber(BattleRecorderNet *net, u64 *number);
// Once a video is downloaded, TRUE, a pointer to it and the value that goes with it
BOOL BattleRecorderNet_GetDownloadVideo(BattleRecorderNet *net, BattleRecVideo **video, u32 *value);
// Once a list of videos is downloaded, TRUE with up to listMax of its entries in list and their number in num. The
// three are for the three lists the Battle Recorder can ask for
BOOL BattleRecorderNet_GetDownloadVideoListA(BattleRecorderNet *net, void *list, int listMax, int *num);
BOOL BattleRecorderNet_GetDownloadVideoListB(BattleRecorderNet *net, void *list, int listMax, int *num);
BOOL BattleRecorderNet_GetDownloadVideoListC(BattleRecorderNet *net, void *list, int listMax, int *num);

enum {
    BATTLE_RECORDER_NET_RESULT_NONE = 0,
    BATTLE_RECORDER_NET_RESULT_DEFAULT_ERROR = 1,
    BATTLE_RECORDER_NET_RESULT_REQUEST_ERROR = 2,
    BATTLE_RECORDER_NET_RESULT_FATAL_ERROR = 3,
};

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_NET_H
