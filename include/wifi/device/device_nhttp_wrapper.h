#ifndef POKEBW2_WIFI_DEVICE_DEVICE_NHTTP_WRAPPER_H
#define POKEBW2_WIFI_DEVICE_DEVICE_NHTTP_WRAPPER_H

#include "types.h"
#include "dwc/nhttp.h"
#include "gfl/heap/heap.h"

// nhttp_rap.c in overlay 189, which the ROM names: Game Freak's wrapper of HTTP requests to the game's servers, such as
// the check of a Pokémon before the Global Trade Station takes it. None of its functions has a name yet; what they do
// is read off the Global Trade Station's calls. A request takes the player's login buffer, which holds the token that
// the servers want, and sends one of the table of requests, or the check of Pokémon data written with the calls below

typedef struct NHttpRap NHttpRap;

// The requests of overlay 189's table, after the page each one's URL asks for
enum {
    NHTTP_RAP_REQUEST_ACCOUNT_PLAYSTATUS,
    NHTTP_RAP_REQUEST_SLEEPILY_BITLIST,
    NHTTP_RAP_REQUEST_SAVEDATA_DOWNLOAD,
    NHTTP_RAP_REQUEST_SAVEDATA_UPLOAD,
    NHTTP_RAP_REQUEST_ACCOUNT_CREATE_DATA,
    NHTTP_RAP_REQUEST_WORLDBATTLE_DOWNLOAD,
    NHTTP_RAP_REQUEST_WORLDBATTLE_UPLOAD,
    NHTTP_RAP_REQUEST_VALIDATE,
    NHTTP_RAP_REQUEST_SAVEDATA_DOWNLOAD_FINISH,
    NHTTP_RAP_REQUEST_ACCOUNT_CREATE_UPLOAD,
    NHTTP_RAP_REQUEST_SAVEDATA_GET_BW,
    NHTTP_RAP_REQUEST_COUNT,
};

// Sets up the request at an index of overlay 189's table of URLs, such as Unova Link's requests to the Pokémon Dream
// Radar's server and Game Sync's, and sends it; and one with an ID
BOOL NHttpRap_SendRequest(u32 index, NHttpRap *wrapper);
BOOL NHttpRap_SendRequestWithId(u32 index, u32 id, NHttpRap *wrapper);

// The NHTTP request of the last one sent
int NHttpRap_GetConnection(NHttpRap *wrapper);
// The request's error, 0 when it started
int NHttpRap_StartRequest(NHttpRap *wrapper);
// Ends the request
void NHttpRap_EndRequest(NHttpRap *wrapper);
// 0 once the request ended, NHTTP_STATUS_RUNNING while it runs, or an error
int NHttpRap_Poll(NHttpRap *wrapper);
// The buffer that receives the answer
void *NHttpRap_GetAnswer(NHttpRap *wrapper);
// Allocates a request in the heap, for a player's profile ID and the login buffer
NHttpRap *NHttpRap_Create(HeapID heapId, s32 profileId, void *loginBuffer);
void NHttpRap_Destroy(NHttpRap *wrapper);
// Allocates the data of a request of the given type with room for size bytes, and starts it with the token
void NHttpRap_BeginPost(NHttpRap *wrapper, HeapID heapId, u32 size, int type);
// Adds data to the request
void NHttpRap_AddPostData(NHttpRap *wrapper, const void *data, u32 size);
// Sends the check of the data that was added
BOOL NHttpRap_SendValidate(NHttpRap *wrapper);
// Frees the request's data
void NHttpRap_FreePostData(NHttpRap *wrapper);
// The HTTP status of the answer
int NHttpRap_GetStatus(NHttpRap *wrapper);
// Sets the buffer that receives the answer, which a new request has of its own
void NHttpRap_SetAnswerBuffer(NHttpRap *wrapper, void *buffer, u32 size);
// Gives the request the buffer of its own again
void NHttpRap_ResetAnswerBuffer(NHttpRap *wrapper);

// The answer to a Pokémon's check: its status, each Pokémon's result and its signature
u8 NHttpRap_GetCheckStatus(const void *body);
u32 NHttpRap_GetCheckResult(const void *body, int index);
void *NHttpRap_GetCheckSignature(void *body, int index);

// The HTTP status codes the game's servers answer with
#define HTTP_STATUS_BAD_REQUEST 400
#define HTTP_STATUS_OK 200
#define HTTP_STATUS_REQUEST_TIMEOUT 408
#define HTTP_STATUS_BAD_GATEWAY 502
#define HTTP_STATUS_SERVICE_UNAVAILABLE 503
#define HTTP_STATUS_UNAUTHORIZED 401

#endif // POKEBW2_WIFI_DEVICE_DEVICE_NHTTP_WRAPPER_H
