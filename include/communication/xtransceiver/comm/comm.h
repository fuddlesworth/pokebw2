#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_H

#include "types.h"
#include "communication/xtransceiver/xtransceiver_draw_system.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/player/player_my_status.h"

// The Xtransceiver's communication: the wireless connection, the members of the call and what they send each other

// No member: the talker when nobody talks
#define XTRANSCEIVER_COMM_COMM_NONE 0xff

// How to connect, which XtransceiverCommComm_SetNextConnectType asks for
enum {
    XTRANSCEIVER_COMM_CONNECT_NONE,
    XTRANSCEIVER_COMM_CONNECT_DISCONNECT,
    XTRANSCEIVER_COMM_CONNECT_PARENT,
    XTRANSCEIVER_COMM_CONNECT_SCAN,
    XTRANSCEIVER_COMM_CONNECT_MAC,
    XTRANSCEIVER_COMM_CONNECT_EXISTING,
};

// What the commands of type 0x2000 tell the other members
enum {
    XTRANSCEIVER_COMM_PACKET_READY,
    XTRANSCEIVER_COMM_PACKET_TALKER,
    XTRANSCEIVER_COMM_PACKET_ZOOM,
    XTRANSCEIVER_COMM_PACKET_DRAW_INDEX,
    XTRANSCEIVER_COMM_PACKET_ALLOW_DRAW,
    XTRANSCEIVER_COMM_PACKET_ALLOW_VOICE,
    XTRANSCEIVER_COMM_PACKET_REQUEST_TALK,
    XTRANSCEIVER_COMM_PACKET_PLAY_VOICE,
    XTRANSCEIVER_COMM_PACKET_CANCEL_TALK,
    XTRANSCEIVER_COMM_PACKET_TALK_DONE,
    XTRANSCEIVER_COMM_PACKET_EXIT,
    XTRANSCEIVER_COMM_PACKET_GAME_INVITE,
    XTRANSCEIVER_COMM_PACKET_GAME_JOIN,
    XTRANSCEIVER_COMM_PACKET_GAME_CANCEL_REQUEST,
    XTRANSCEIVER_COMM_PACKET_GAME_STARTING,
    XTRANSCEIVER_COMM_PACKET_GAME_CANCEL,
    XTRANSCEIVER_COMM_PACKET_GAME_READY,
    XTRANSCEIVER_COMM_PACKET_GAME_START,
};

// The beacon of this machine, which the machines that scan see
struct XtransceiverCommCommBeacon {
    PlayerInfo player;
    u8 memberCount;
    u8 cameraEnabled : 1;
    // Only the machines listed in inviteMacs may join
    u8 inviteOnly : 1;
    u8 inviteMacs[3][6];
};

// What each member tells the others about itself. The player's info is a copy of its bytes, so this is sent
// without padding
struct XtransceiverCommCommMemberInfo {
    u8 playerInfo[sizeof(PlayerInfo)];
    u8 cameraEnabled;
    u8 canExchangePhotos;
};

// A chunk of the talker's voice, packed with IMA ADPCM
typedef struct {
    u16 size;
    u16 playSize;
    u8 isLast;
    u8 chunk;
    // An index into the playback speeds
    u8 speed;
    u8 padding;
    s8 data[0x200];
} XtransceiverCommVoicePacket;

// What the minigames send each other, merged with what is still waiting to be sent
typedef struct {
    union {
        u32 value;
        u8 values[4];
    };
    u8 type;
    // Where a member touched, for XTRANSCEIVER_COMM_GAME_PACKET_TOUCH
    u8 touchX;
    u8 touchY;
    // The target slot to launch, for XTRANSCEIVER_COMM_GAME_PACKET_SPAWN_TARGET
    u8 target;
    u8 mask;
    u16 frame;
} XtransceiverCommGamePacket;

// The types of XtransceiverCommGamePacket
// 2 is never sent or handled
enum {
    // The host launches a target
    XTRANSCEIVER_COMM_GAME_PACKET_SPAWN_TARGET,
    // The host's seed for the game's random numbers
    XTRANSCEIVER_COMM_GAME_PACKET_SEED,
    // A member's touch, for the host to check against the targets
    XTRANSCEIVER_COMM_GAME_PACKET_TOUCH = 3,
    // The targets the members in mask hit, from the host
    XTRANSCEIVER_COMM_GAME_PACKET_HITS,
    // A member pumps, a small or a big pump
    XTRANSCEIVER_COMM_GAME_PACKET_PUMP,
    XTRANSCEIVER_COMM_GAME_PACKET_PUMP_BIG,
    // The host grows the balloons of the members in mask
    XTRANSCEIVER_COMM_GAME_PACKET_GROW_BALLOONS,
};

// The minigames' commands, which XtransceiverCommComm_QueueGameCommand sends
enum {
    // A member joins the host's next round
    XTRANSCEIVER_COMM_GAME_COMMAND_JOIN,
    XTRANSCEIVER_COMM_GAME_COMMAND_CHILD_QUIT,
    // The host tells the members that all have joined
    XTRANSCEIVER_COMM_GAME_COMMAND_ALL_JOINED,
    XTRANSCEIVER_COMM_GAME_COMMAND_HOST_QUIT,
    XTRANSCEIVER_COMM_GAME_COMMAND_READY,
    // The host starts the next round
    XTRANSCEIVER_COMM_GAME_COMMAND_REPLAY,
};

typedef struct {
    u32 data[4];
} XtransceiverCommGameData;

XtransceiverCommComm *XtransceiverCommComm_Create(CommXtransceiverWork *sys, HeapID heapId);
void XtransceiverCommComm_Delete(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
void XtransceiverCommComm_Update(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
void XtransceiverCommComm_Disconnect(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
BOOL XtransceiverCommComm_IsDone(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
void XtransceiverCommComm_SetNextConnectType(CommXtransceiverWork *sys, XtransceiverCommComm *comm, int type);
int XtransceiverCommComm_GetConnectType(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
void XtransceiverCommComm_SetParentMac(CommXtransceiverWork *sys, XtransceiverCommComm *comm, const u8 *mac);
BOOL XtransceiverCommComm_IsConnected(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
// Whether mac is one of the machines the beacon invites
BOOL XtransceiverCommComm_IsInvited(const XtransceiverCommCommBeacon *beacon, const u8 *mac);
void XtransceiverCommComm_SendZoom(CommXtransceiverWork *sys, XtransceiverCommComm *comm, BOOL zoomed);
BOOL XtransceiverCommComm_SendPacket(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 type, u32 value);
BOOL XtransceiverCommComm_SendPacketAll(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 type, u32 value);
BOOL XtransceiverCommComm_SendPacketData(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 type,
                                         const void *value);
BOOL XtransceiverCommComm_SendVoice(CommXtransceiverWork *sys, XtransceiverCommComm *comm,
                                    XtransceiverCommVoicePacket *packet);
void XtransceiverCommComm_QueueGameCommand(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u16 command);
void XtransceiverCommComm_QueueGamePacket(XtransceiverCommComm *comm, XtransceiverCommGamePacket packet, u8 type);
void XtransceiverCommComm_QueueGameData(XtransceiverCommComm *comm, XtransceiverCommGameData data);
void XtransceiverCommComm_ScanInvited(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
void XtransceiverCommComm_ScanAll(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
void XtransceiverCommComm_ScanNone(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
void XtransceiverCommComm_ResetSession(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
void XtransceiverCommComm_StartSync(CommXtransceiverWork *sys, XtransceiverCommComm *comm, int no);
BOOL XtransceiverCommComm_IsSynced(CommXtransceiverWork *sys, XtransceiverCommComm *comm, int no);
u8 XtransceiverCommComm_GetSelfNetId(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
// The member talking, or XTRANSCEIVER_COMM_COMM_NONE
u8 XtransceiverCommComm_GetTalker(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
u8 XtransceiverCommComm_GetGameCharacter(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 index);
BOOL XtransceiverCommComm_IsVoiceBusy(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
XtransceiverCommCommBeacon *XtransceiverCommComm_GetBeacon(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
XtransceiverCommVoicePacket *XtransceiverCommComm_GetVoicePacket(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
BOOL XtransceiverCommComm_IsMemberInfoReceived(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 member);
XtransceiverCommCommMemberInfo *XtransceiverCommComm_GetMemberInfo(CommXtransceiverWork *sys,
                                                                   XtransceiverCommComm *comm, u8 member);
XtransceiverCommCommMemberInfo *XtransceiverCommComm_GetSelfInfo(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
BOOL XtransceiverCommComm_IsMemberActive(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 member);
BOOL XtransceiverCommComm_HasMemberCamera(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 member);
BOOL XtransceiverCommComm_CanMemberExchangePhotos(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 member);
DrawCommand *XtransceiverCommComm_GetDrawSlot(CommXtransceiverWork *sys, XtransceiverCommComm *comm, BOOL *full);
void XtransceiverCommComm_CommitDrawSlot(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
void XtransceiverCommComm_StartInviteTimer(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
BOOL XtransceiverCommComm_IsInviteTimerDone(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
BOOL XtransceiverCommComm_CanSendVoice(CommXtransceiverWork *sys, XtransceiverCommComm *comm);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_H
