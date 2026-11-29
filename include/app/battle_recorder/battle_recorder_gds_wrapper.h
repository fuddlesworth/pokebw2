#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_GDS_WRAPPER_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_GDS_WRAPPER_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "poke_net/poke_net_gds.h"
#include "struct_decls.h"
#include "system/battle/battle_record.h"
#include "system/net/net_gds_profile.h"
#include "system/save_data/save_data_musical.h"
#include "wifi/device/device_nhttp_wrapper.h"

// The game's side of the Global Data Server (GDS) client, in overlay 201: gds_rap.c, which the ROM's string names, and
// gds_rap_response.c after it (a guess, after the Generation 4 games' file of the same functions). The Battle
// Recorder's battle videos and musical photos go through it: a request is sent with one of the GdsRap_Send functions,
// GdsWrapper_Main runs it, and its end calls the callback of the request, after which the getters give what was
// received. Our names

typedef struct GdsWrapperWork GdsWrapperWork;

// The result of the last request, valid when it failed
typedef struct {
    BOOL isValid;
    // GDS_RAP_RESULT_TYPE_*
    u32 type;
    // For a server error, the request, POKE_NET_GDS_REQCODE_*
    s32 code;
    // The library's error (POKE_NET_GDS_LASTERROR_*), the server's result, or GDS_RAP_HTTP_ERROR_*
    u32 detail;
} GdsWrapperResult;

enum {
    // The library could not finish the request
    GDS_WRAPPER_RESULT_TYPE_LIB_ERROR,
    // The request was aborted
    GDS_WRAPPER_RESULT_TYPE_ABORTED,
    // The server answered with an error, or the check of a video's Pokémon failed
    GDS_WRAPPER_RESULT_TYPE_SERVER_ERROR,
};

// The details of a failed check of a video's Pokémon, by the HTTP status of its answer: 400, 401, 408 and any other
enum {
    GDS_WRAPPER_HTTP_ERROR_BAD_REQUEST = 150,
    GDS_WRAPPER_HTTP_ERROR_UNAUTHORIZED,
    GDS_WRAPPER_HTTP_ERROR_TIMEOUT,
    GDS_WRAPPER_HTTP_ERROR_OTHER,
};

// A function the client calls with the caller's work once a request has finished
typedef void (*GdsWrapperCallback)(void *work, const GdsWrapperResult *result);

// The callbacks of the requests, and the work they are called with
typedef struct {
    void *work;
    GdsWrapperCallback onUploadMusicalShotEnd;
    GdsWrapperCallback onDownloadMusicalShotEnd;
    GdsWrapperCallback onUploadVideoEnd;
    GdsWrapperCallback onDownloadVideoListEnd;
    GdsWrapperCallback onDownloadVideoEnd;
    GdsWrapperCallback onFavoriteVideoEnd;
} GdsWrapperCallbacks;

// What GdsWrapper_Init is started with
typedef struct {
    // The player's GameSpy profile ID
    s32 profileId;
    HeapID heapId;
    GameData *gameData;
    // The buffer of the player's login to the Nintendo Wi-Fi Connection, which the check of a video's Pokémon takes
    void *loginBuffer;
    GdsWrapperCallbacks callbacks;
} GdsWrapperInit;

// What runs after a request's answer, until it returns TRUE: then the request's callback is called
typedef struct GdsWrapperSubProc GdsWrapperSubProc;
typedef BOOL (*GdsWrapperSubProcFunction)(GdsWrapperWork *gdsrap, GdsWrapperSubProc *sub);

struct GdsWrapperSubProc {
    GdsWrapperCallback callback;
    u16 seq;
    // The step of the save of the video
    u16 saveSequence;
    u32 padding8;
    GdsWrapperSubProcFunction func;
};

#define GDS_WRAPPER_SIGNATURE_SIZE 0x80

struct GdsWrapperWork {
    GameData *gameData;
    POKE_NET_REQUESTCOMMON_AUTH auth;
    u32 heapId;
    // The library's status, POKE_NET_GDS_STATUS_*, now and when it was last looked at
    int status;
    int lastStatus;
    GdsWrapperCallbacks callbacks;
    GdsWrapperResult result;
    // What the request sends
    union {
        POKE_NET_GDS_MUSICALSHOT_SEND musicalShot;
        BattleRecVideo *video;
        POKE_NET_GDS_BATTLEDATA_SEARCHCONDITION condition;
    } send;
    union {
        // The species whose musical photos are downloaded
        u16 species;
        // The number of the video that is downloaded or marked
        u64 dataNumber;
    };
    // The buffer for the library's answer
    void *response;
    BOOL initialized;
    BOOL isActive;
    u8 padding3b8[0x20];
    // The request to send, and the one whose answer is waited for; POKE_NET_GDS_REQCODE_LAST for none. The second
    // name and p_nhttp are the original ones, which the assertions' strings give
    int sendRequest;
    int recv_wait_request;
    // The kind of the search, POKE_NET_GDS_BATTLEDATA_SEARCHTYPE_*
    u32 searchType;
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *stringBuf;
    GdsWrapperSubProc sub;
    u8 padding400;
    // Frames to wait before the request is sent
    u8 sendWait;
    // The step of a video's upload
    u8 uploadSequence;
    // How often the video's Pokémon were checked
    u8 checkCount;
    // The check of the video's Pokémon
    NHttpRap *p_nhttp;
    u8 padding408[2];
    u8 signature[GDS_WRAPPER_SIGNATURE_SIZE];
    u32 checkResult;
    // The Pokémon in the video
    u8 pkmCount;
    u8 padding491;
    // Set once the Pokémon failed the check a second time
    u8 checkFailed;
    // GDS_RAP_HTTP_ERROR_*
    u8 httpError;
    void *loginBuffer;
    // The nicknames of the video's Pokémon, kept while the video is uploaded with the species' names in their place
    u16 nicknames[BATTLE_RECORD_HEADER_PKM_MAX][11];
    BOOL nicknamesReplaced;
};

// gds_rap.c
// Starts the client, always returning TRUE
BOOL GdsWrapper_Init(GdsWrapperWork *gdsrap, const GdsWrapperInit *init);
void GdsWrapper_Exit(GdsWrapperWork *gdsrap);
// Start a request, returning FALSE if another one is running. Upload a musical photo with the player's profile
BOOL GdsWrapper_SendMusicalShotUpload(GdsWrapperWork *gdsrap, GdsProfile *profile, MusicalShot *shot);
// Download the newest musical photos of a species
BOOL GdsWrapper_SendMusicalShotDownload(GdsWrapperWork *gdsrap, u16 species);
// Upload the loaded battle video, with the player's profile
BOOL GdsWrapper_SendBattleVideoUpload(GdsWrapperWork *gdsrap, GdsProfile *profile);
// Download a list of the battle videos with a species, of a battle mode (an index of the client's table of modes)
BOOL GdsWrapper_SendBattleVideoSearch(GdsWrapperWork *gdsrap, u16 species, u32 searchModeNumber, u8 country, u8 area);
// Download one of the server's three lists of battle videos
BOOL GdsWrapper_SendBattleVideoList1(GdsWrapperWork *gdsrap);
BOOL GdsWrapper_SendBattleVideoList2(GdsWrapperWork *gdsrap);
BOOL GdsWrapper_SendBattleVideoList3(GdsWrapperWork *gdsrap);
// Download the battle video of a number, and mark it as a favorite
BOOL GdsWrapper_SendBattleVideoDownload(GdsWrapperWork *gdsrap, u64 dataNumber);
BOOL GdsWrapper_SendBattleVideoFavorite(GdsWrapperWork *gdsrap, u64 dataNumber);
// Runs the requests, every frame
BOOL GdsWrapper_Main(GdsWrapperWork *gdsrap);
// Takes an event of the Wi-Fi connection: an error ends the check of a video's Pokémon
void GdsWrapper_OnNetEvent(GdsWrapperWork *gdsrap, int code, int errorType, int error);
// Gives the result of the last request in result, and whether there is one
BOOL GdsWrapper_GetResult(GdsWrapperWork *gdsrap, GdsWrapperResult **result);
// Clears the result
void GdsWrapper_ClearResult(GdsWrapperWork *gdsrap);
// Whether no request is running
BOOL GdsWrapper_IsIdle(GdsWrapperWork *gdsrap);

// gds_rap_response.c: whether the server's answer to each request is a success
BOOL GdsWrapperResponse_MusicalShotUpload(GdsWrapperWork *gdsrap, POKE_NET_RESPONSE *res);
BOOL GdsWrapperResponse_MusicalShotDownload(GdsWrapperWork *gdsrap, POKE_NET_RESPONSE *res);
BOOL GdsWrapperResponse_BattleVideoUpload(GdsWrapperWork *gdsrap, POKE_NET_RESPONSE *res);
BOOL GdsWrapperResponse_BattleVideoSearch(GdsWrapperWork *gdsrap, POKE_NET_RESPONSE *res);
BOOL GdsWrapperResponse_BattleVideoDownload(GdsWrapperWork *gdsrap, POKE_NET_RESPONSE *res);
BOOL GdsWrapperResponse_BattleVideoFavorite(GdsWrapperWork *gdsrap, POKE_NET_RESPONSE *res);
// What the last request received. Point to the downloaded musical photos, up to max of them, and give their number
int GdsWrapperResponse_GetMusicalShots(GdsWrapperWork *gdsrap, POKE_NET_GDS_MUSICALSHOT_SEND **list, int max);
// The number that the server gave the uploaded video
u64 GdsWrapperResponse_GetBattleVideoNumber(GdsWrapperWork *gdsrap);
// Copy the videos of the downloaded list to list, up to max of them, and give their number
int GdsWrapperResponse_GetBattleVideoList(GdsWrapperWork *gdsrap, POKE_NET_GDS_BATTLEDATA_OUTLINE *list, int max);
// Points to the downloaded video, and gives the low word of its number
u32 GdsWrapperResponse_GetBattleVideo(GdsWrapperWork *gdsrap, BattleRecVideo **video);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_GDS_WRAPPER_H
