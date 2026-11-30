#ifndef POKEBW2_WIFI_DEVICE_DEVICE_DWC_WRAPPER_H
#define POKEBW2_WIFI_DEVICE_DEVICE_DWC_WRAPPER_H

#include "types.h"
#include "dwc/dwc.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"

// dwc_rap.c, in overlay 11: the GFL net's Wi-Fi connection, over Nintendo's DWC library

// Called with a Wi-Fi library error the connection has queued: its code, its type and its kind, and the work
typedef void (*DWCWrapperErrorFunc)(void *work, int code, int type, int error);
// Asked about a connection event, with its work and the code, the event and the error of the error that the connection
// has queued
typedef u32 (*DWCWrapperEventFunc)(void *work, int code, int event, int error);

// Asked whether to take a machine in: its friend index, or -1 for one that is nobody's friend, and the game's work
typedef BOOL (*DWCWrapperRequestFunc)(int index, void *work);
// Called when a connection is made, with the machine's ID and its work
typedef void (*DWCWrapperConnectFunc)(u16 netId, void *work);
// Called when a machine has gone, with its ID and its work
typedef void (*DWCWrapperDisconnectFunc)(u8 netId, void *work);

// Whether the Wi-Fi connection has been started
BOOL DWCWrapper_IsInitialized(void);
// What DWCWrapper_Init returns: the connection started, or the user data has no profile or is not this console's
enum {
    DWC_WRAPPER_INIT_OK,
    DWC_WRAPPER_INIT_NO_PROFILE,
    DWC_WRAPPER_INIT_INVALID_CONSOLE,
};

// Starts the connection with the player's user data and friend list, returning DWC_WRAPPER_INIT_*
int DWCWrapper_Init(DWCUserData *userData, DWCFriendData *friendList);
// Sets the functions that machines' data goes to: the one called on the parent, and the one on the children
void DWCWrapper_SetRecvFuncs(GFLNetRecvFunction parentFunction, GFLNetRecvFunction childFunction);
// Sets the function asked whether to take a machine in
void DWCWrapper_SetRequestFunc(DWCWrapperRequestFunc func);
// Starts matching with whoever has the same key, as numEntry machines; useQuery also adds the "key = 'value'"
// query string as a second match key, and unused is not used
BOOL DWCWrapper_StartMatch(const char *key, int numEntry, BOOL useQuery, int unused);
// Starts a match of numEntry machines on a query, with a function that rates the candidates
BOOL DWCWrapper_StartMatchQuery(const char *query, int numEntry, DWCEvalPlayerCallback evalFunction, void *evalWork);
// Runs the connection for a frame; cancelMatch nonzero cancels a match that is being made
int DWCWrapper_Process(int cancelMatch);
// The types of the packets in the first byte of their header: the game's data, which the other side answers with
// an ack before more is sent, and the ping sent when nothing was sent for a while
enum {
    DWC_WRAPPER_PACKET_DATA = 1,
    DWC_WRAPPER_PACKET_PING,
    DWC_WRAPPER_PACKET_ACK,
};

// Sends data to the other machines, as a packet of a DWC_WRAPPER_PACKET_* type
BOOL DWCWrapper_SendPacket(const void *data, int size, int type);
BOOL DWCWrapper_Send(const void *data, int size);
// The machine's ID, or -1 when it is not in a match
int DWCWrapper_GetNetId(void);
void DWCWrapper_SetVoiceChatReady(void);
// Starts and ends the voice chat
void DWCWrapper_StartVoiceChat(void);
void DWCWrapper_StopVoiceChat(void);
// Whether the voice chat is on
int DWCWrapper_IsVoiceChatActive(void);
void DWCWrapper_ResetVoiceChat(void);
void DWCWrapper_SetMic(BOOL on);
// The message in TEXT_BANK_WIFI_ERROR for a Wi-Fi library error, from its code and type
int DWCWrapper_GetErrorKind(int code, int type);
// Closes the connection, or with checkOnly only checks on it; TRUE when it is already ready or ended
BOOL DWCWrapper_RequestClose(BOOL checkOnly);
BOOL DWCWrapper_ResetToReady(void);
void DWCWrapper_Shutdown(void);
// Sets the data that tells friends where this player is, from 0 to 0x20 bytes
void DWCWrapper_SetOwnStatusData(const char *data, int size);
// A friend's location data, and their state
char *DWCWrapper_GetFriendStatusData(int index);
// The state of a friend that DWCWrapper_Connect can join: the one that waits as the match server
#define DWC_WRAPPER_FRIEND_STATUS_JOINABLE 6
u8 DWCWrapper_GetFriendStatus(int index);
// Connects to a friend, or to anybody if the index is negative; returns 0, or a negative number when it can't yet
int DWCWrapper_Connect(int friendIndex, int numEntry, BOOL twoEntries);
// The friend index of the connection
int DWCWrapper_GetFriendIndex(void);
BOOL DWCWrapper_GetVoiceChatSpeaking(void);
s16 DWCWrapper_IsVoiceChatEnabled(void);
int DWCWrapper_GetLastNetId(void);
s16 DWCWrapper_GetLastIndex(void);
void DWCWrapper_SetVoiceChatEnabled(s16 enabled);
BOOL DWCWrapper_IsUserDataDirty(void);
void DWCWrapper_ClearUserDataDirty(void);
BOOL DWCWrapper_IsReady(void);
BOOL DWCWrapper_IsConnected(void);
int DWCWrapper_GetStatus(void);
void DWCWrapper_SetAcceptConnect(int accept);
BOOL DWCWrapper_IsEnding(void);
// Whether a machine leaving is recorded as an error
void DWCWrapper_SetReportError(int report);
// Sets the function called when the connection is lost
void DWCWrapper_SetErrorFunc(DWCWrapperErrorFunc func, void *work);
// Sets a function asked about connection events, with its work
void DWCWrapper_SetEventFunc(DWCWrapperEventFunc func, void *work);

#endif // POKEBW2_WIFI_DEVICE_DEVICE_DWC_WRAPPER_H
