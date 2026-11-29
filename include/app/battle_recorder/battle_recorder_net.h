#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_NET_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_NET_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/battle/battle_record.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"

// The Battle Recorder's connection to the Global Link (br_net.c), used by its online modes

BrNet *BrNet_Init(GameData *gameData, u32 loginBuffer, HeapID heapId);
void BrNet_Exit(BrNet *net);
void BrNet_Main(BrNet *net);

// What a search for battle videos asks for
typedef struct {
    // The species the videos have, or BR_NET_VIDEO_SEARCH_MONSNO_NONE
    u16 monsno;
    // Where the videos' players live, or BR_NET_VIDEO_SEARCH_AREA_NONE in both
    u8 country;
    u8 area;
    // The videos' battle mode, a line of the search screen's list, or BR_NET_VIDEO_SEARCH_MODE_NONE
    u32 mode;
} BrNetVideoSearchData;

#define BR_NET_VIDEO_SEARCH_MONSNO_NONE 0xffff
#define BR_NET_VIDEO_SEARCH_AREA_NONE 0xff
#define BR_NET_VIDEO_SEARCH_MODE_NONE 19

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
    BrNetVideoSearchData search;
    // The number of the battle video that requests 3 and 8 download and mark
    u64 dataNumber;
} BrNetRequestParam;

// A musical photo downloaded from the Global Link, after the profile of the player who sent it
typedef struct {
    // A GdsProfile, whose layout isn't recovered yet
    u8 profile[0x80];
    MusicalShot shot;
} BrMusicalShotRecv;

// The requests BrNet_StartRequest starts
enum {
    BR_NET_REQUEST_UPLOAD_MUSICAL_SHOT,
    BR_NET_REQUEST_DOWNLOAD_MUSICAL_SHOT,
    BR_NET_REQUEST_UPLOAD_VIDEO,
    BR_NET_REQUEST_DOWNLOAD_VIDEO,
    BR_NET_REQUEST_SEARCH_VIDEO,
    BR_NET_REQUEST_DOWNLOAD_VIDEO_LIST1,
    BR_NET_REQUEST_DOWNLOAD_VIDEO_LIST3,
    BR_NET_REQUEST_DOWNLOAD_VIDEO_LIST2,
    BR_NET_REQUEST_FAVORITE_VIDEO,
    BR_NET_REQUEST_MAX,
};

// Starts a request, BR_NET_REQUEST_*
void BrNet_StartRequest(BrNet *net, int type, const BrNetRequestParam *param);
// TRUE once the request has finished
BOOL BrNet_IsRequestEnd(BrNet *net);
// Returns a status from 0 to 3 and consumes any valid GDS result, including those returning 0.
// msgID may be NULL and is written only for results that map to a message; otherwise it is unchanged.
// No reported error includes deliberately ignored favorite-request failures. The default
// error route need not write msgID; request errors have an optional mapped message.
// Fatal errors record an HTTP-check failure and set isFailed. Keep the BOOL API type.
BOOL BrNet_GetResultMsg(BrNet *net, u32 *msgID);
// What BrNet_CheckError finds. BR_NET_ERROR_FAILED ends the Battle Recorder's screens
enum {
    BR_NET_ERROR_NONE,
    BR_NET_ERROR_DISCONNECTED,
    BR_NET_ERROR_FAILED,
};

// Returns a BR_NET_ERROR_*
u32 BrNet_CheckError(BrNet *net);
// TRUE once the connection has failed
BOOL BrNet_IsFailed(BrNet *net);
// TRUE once the photos are downloaded, then giving up to tblMax of them in tbl and their number in recvNum
BOOL BrNet_GetDownloadMusicalShot(BrNet *net, BrMusicalShotRecv **tbl, int tblMax, int *recvNum);

// Once the video's upload is finished, TRUE and the video's number
BOOL BrNet_GetUploadVideoNumber(BrNet *net, u64 *number);
// Once a video is downloaded, TRUE, a pointer to it and the value that goes with it
BOOL BrNet_GetDownloadVideo(BrNet *net, BattleRecVideo **video, u32 *value);
// Once a list of videos is downloaded, TRUE with up to listMax of its entries in list and their number in num. The
// three are for the three lists the Battle Recorder can ask for
BOOL BrNet_GetDownloadVideoListA(BrNet *net, void *list, int listMax, int *num);
BOOL BrNet_GetDownloadVideoListB(BrNet *net, void *list, int listMax, int *num);
BOOL BrNet_GetDownloadVideoListC(BrNet *net, void *list, int listMax, int *num);

enum {
    BR_NET_RESULT_NONE = 0,
    BR_NET_RESULT_DEFAULT_ERROR = 1,
    BR_NET_RESULT_REQUEST_ERROR = 2,
    BR_NET_RESULT_FATAL_ERROR = 3,
};

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_NET_H
