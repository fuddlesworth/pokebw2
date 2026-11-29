// Overlay 31, the second of its four files (see net_devirc.c): NetIrcSystem, which makes the packets of the infrared
// device and takes turns with the other machine, over the link of frames in irc_link.c. It also holds the timeout and
// peer filter that the games set through net_devirc.h.
#include "wifi/device/device_net_irc.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/net/net_handle.h"
#include "irc/irc_link.h"
#include "nitro/wm.h"
#include "wifi/device/device_net_device_irc.h"

// The most data one packet carries, and the size of a whole one
#define _IRC_SEND_SIZE 0xa6

// What a machine sends the other: a packet of the system, which the frames of the link carry
typedef struct {
    u16 crc;
    u8 cmd;
    // The turn this machine sends in the low four bits, the one it last got from the other in the high four
    u8 turn;
    // Both machines make a random ID. The packet has its own and the one it saw in the other's
    u32 senderId;
    u32 receiverId;
    u8 gameCode;
    u8 pad;
    u8 data[_IRC_SEND_SIZE];
} _NETIRC_DATA;

// How many frames the link stays down before it is set up again
#define NETIRC_RELINK_FRAMES 5

typedef struct {
    // Called with each packet that came in
    GFLNetRecvFunction recvCallback;
    // The packet that was last sent
    _NETIRC_DATA packet;
    // The ID of the machine this one is linking with, 0 until it is known
    u32 peerId;
    // How many frames the link may be down before it is lost (0 for no limit), and how many have passed since it went
    // down
    u32 timeout;
    u32 elapsed;
    // The last data sent, which is sent again when the other missed it
    const u8 *sendData;
    BOOL (*peerFilter)(int gameCode, int peerGameCode);
    u8 initialize;
    u8 unkCD;
    // Whether this machine may send now: the machines take turns
    u8 send_turn;
    // Whether sending is held back, which the network system checks before it writes a packet
    u8 sendBlocked : 1;
    u8 peerSeen : 1;
    u8 unkD0[0xc];
    u8 isParent;
    u8 running;
    u8 lastSize;
    u8 lastCommand;
    // The turn that was last sent, whether its answer is still to come, the turn to send next and the turn that was
    // last received
    u8 lastTurn;
    u8 sendPending;
    u8 sendTurn;
    u8 recvTurn;
    u8 resend;
    u8 timedOut;
    u8 tgid;
    u8 peerSession;
} NetIrcSystemData;

static void NetIrc_SendPacket(const u8 *data, u8 size, u8 cmd, u8 turn);
static void NetIrc_OnFrame(u8 *data, u8 size, u8 cmd, u8 id);
static BOOL NetIrc_GetSenderNetId(void);
static void NetIrc_RefreshRole(void);
static u8 NetIrc_GetIsParent(void);

static NetIrcSystemData NetIrcSystem;

static void NetIrc_SendPacket(const u8 *data, u8 size, u8 cmd, u8 turn) {
    GFL_ASSERT(size < _IRC_SEND_SIZE);
    NetIrcSystem.packet.cmd = cmd;
    NetIrcSystem.packet.turn = turn;
    if (data != NULL) {
        MI_CpuCopy8(data, NetIrcSystem.packet.data, _IRC_SEND_SIZE);
    }
    NetIrcSystem.packet.crc = getCRC16(&NetIrcSystem.packet.cmd, size + 0xc);
    IRC_Send((u8 *)&NetIrcSystem.packet, size + 0xe, cmd);
}

void NetIrc_Init(u32 timeout, u8 gameCode) {
    MI_CpuFill8(&NetIrcSystem, 0, sizeof(NetIrcSystem));
    NetIrcSystem.timeout = timeout;
    NetIrcSystem.tgid = WM_GetNextTgid();
    IRC_Init(3);
    IRC_SetRecvCallback(NetIrc_OnFrame);
    NetIrcSystem.packet.senderId = GFL_RandomLC(0);
    if (NetIrcSystem.packet.senderId == 0) {
        NetIrcSystem.packet.senderId = 1;
    }
    NetIrcSystem.packet.gameCode = gameCode;
}

void NetDevIrc_SetTimeout(u32 frames) {
    NetIrcSystem.timeout = frames;
}

void NetIrc_Exit(void) {
    if (NetIrcSystem.initialize == TRUE) {
        IRC_Shutdown();
    }
    NetIrcSystem.initialize = FALSE;
}

void NetIrc_SetRecvCallback(GFLNetRecvFunction callback) {
    NetIrcSystem.recvCallback = callback;
}

void NetDevIrc_SetPeerFilter(BOOL (*filter)(int gameCode, int peerGameCode)) {
    NetIrcSystem.peerFilter = filter;
}

void NetIrc_SetInitialized(void) {
    // GFL_ASSERT written out: the game prints the names this code had before, for NetIrcSystem (NetIrcSys)
    if (!(NetIrcSystem.initialize == FALSE)) {
        GFL_DebugAssertFail("", 0, "NetIrcSys.initialize == FALSE");
    }
    NetIrcSystem.initialize = TRUE;
}

BOOL NetIrc_IsInitialized(void) {
    return NetIrcSystem.initialize;
}

u8 NetIrc_GetSendTurn(void) {
    return NetIrcSystem.send_turn;
}

u8 NetIrc_IsSendBlocked(void) {
    return NetIrcSystem.sendBlocked;
}

BOOL NetIrc_CanSend(void) {
    if (NetIrcSystem.send_turn == TRUE && !NetIrcSystem.sendBlocked && NetIrcSystem.elapsed == 0 &&
        !NetIrcSystem.sendPending) {
        return TRUE;
    }
    return FALSE;
}

void NetIrc_Send(const u8 *data, u8 size, u8 cmd) {
    // GFL_ASSERT written out: the game prints the names this code had before, for NetIrcSystem (NetIrcSys)
    if (!(NetIrcSystem.send_turn == TRUE)) {
        GFL_DebugAssertFail("", 0, "NetIrcSys.send_turn == TRUE");
    }
    NetIrc_SendPacket(data, size, cmd, NetIrcSystem.sendTurn | (NetIrcSystem.recvTurn << 4));
    NetIrcSystem.sendData = data;
    NetIrcSystem.lastSize = size;
    NetIrcSystem.lastCommand = cmd;
    NetIrcSystem.lastTurn = NetIrcSystem.sendTurn;
    NetIrcSystem.sendPending = TRUE;
    NetIrcSystem.send_turn = FALSE;
}

void NetIrc_SendPending(void) {
    NetIrcSystemData *sys = &NetIrcSystem;

    if (NetIrcSystem.send_turn == TRUE) {
        if (sys->resend == TRUE) {
            NetIrc_SendPacket(sys->sendData, sys->lastSize, sys->lastCommand,
                              sys->lastTurn | (NetIrcSystem.recvTurn << 4));
            sys->resend = FALSE;
        } else {
            NetIrc_SendPacket(NULL, 0, IRC_CMD_EMPTY, sys->lastTurn | (NetIrcSystem.recvTurn << 4));
        }
        sys->send_turn = FALSE;
    }
}

BOOL NetIrc_GetNetId(void) {
    if (NetIrcSystem.isParent == TRUE) {
        return FALSE;
    }
    return TRUE;
}

static void NetIrc_OnFrame(u8 *data, u8 size, u8 cmd, u8 id) {
    _NETIRC_DATA *packet = (_NETIRC_DATA *)data;
    u8 zero[6] = { 0, 0, 0, 0, 0, 0 };
    int peerTurn = packet->turn & 0xf;
    int peerAck = packet->turn >> 4;
    BOOL senderNetId;

    NetIrcSystem.send_turn = TRUE;
    GFL_ASSERT(size <= sizeof(_NETIRC_DATA));
    if (size == 0 || size > sizeof(_NETIRC_DATA)) {
        return;
    }
    if (packet->crc != getCRC16(&packet->cmd, size - 2)) {
        return;
    }
    if (NetIrcSystem.peerFilter != NULL) {
        if (!NetIrcSystem.peerFilter(NetIrcSystem.packet.gameCode, packet->gameCode)) {
            return;
        }
    } else if (NetIrcSystem.packet.gameCode != packet->gameCode) {
        return;
    }
    if (packet->receiverId == NetIrcSystem.packet.senderId && packet->senderId == NetIrcSystem.peerId) {
        if (!NetIrcSystem.peerSeen) {
            NetIrc_RefreshRole();
            NetIrcSystem.peerSeen = TRUE;
        }
    } else if (packet->receiverId == 0 && NetIrcSystem.peerId == 0) {
        NetIrcSystem.packet.receiverId = packet->senderId;
        NetIrcSystem.peerId = packet->senderId;
        return;
    } else if (packet->receiverId == NetIrcSystem.packet.senderId && NetIrcSystem.peerId == 0) {
        NetIrcSystem.packet.receiverId = packet->senderId;
        NetIrcSystem.peerId = packet->senderId;
    } else {
        if (NetIrcSystem.peerSeen) {
            return;
        }
        if (NetIrcSystem.peerId == packet->senderId) {
            return;
        }
        NetIrcSystem.peerId = 0;
        return;
    }
    if (cmd >= IRC_CMD_MIN) {
        return;
    }
    if (NetIrcSystem.sendPending == TRUE && !NetIrcSystem.resend) {
        if (peerAck == NetIrcSystem.sendTurn) {
            if (NetIrcSystem.sendTurn < 0xf) {
                NetIrcSystem.sendTurn = NetIrcSystem.sendTurn + 1;
            } else {
                NetIrcSystem.sendTurn = 0;
            }
            NetIrcSystem.sendPending = FALSE;
        } else {
            NetIrcSystem.resend = TRUE;
        }
    }
    if (cmd == IRC_CMD_EMPTY) {
        return;
    }
    if (NetIrcSystem.recvTurn == peerTurn) {
        return;
    }
    senderNetId = NetIrc_GetSenderNetId();
    if (NetIrcSystem.recvCallback != NULL) {
        if (!NetIrcSystem.recvCallback(senderNetId, packet->data, size - 0xe)) {
            return;
        }
    }
    NetIrcSystem.recvTurn = peerTurn;
}

static BOOL NetIrc_GetSenderNetId(void) {
    if (NetIrc_GetIsParent() == TRUE) {
        return TRUE;
    }
    return FALSE;
}

BOOL NetIrc_IsError(void) {
    if (!NetIrcSystem.initialize) {
        return FALSE;
    }
    if (NetIrcSystem.timedOut) {
        return TRUE;
    }
    if (NetIrcSystem.running == TRUE && !NetDevIrc_IsConnected()) {
        return TRUE;
    }
    return FALSE;
}

void NetIrc_StartLink(void) {
    NetIrcSystem.isParent = IRC_IsSender();
    NetIrcSystem.peerSession = IRC_GetUnitNumber();
    NetIrcSystem.running = TRUE;
    NetIrcSystem.sendTurn = 0;
    NetIrcSystem.recvTurn = 0xe;
    if (NetIrcSystem.isParent != TRUE) {
        NetIrcSystem.send_turn = TRUE;
    }
}

static void NetIrc_RefreshRole(void) {
    NetIrcSystem.isParent = IRC_IsSender();
    NetIrcSystem.peerSession = IRC_GetUnitNumber();
}

static u8 NetIrc_GetIsParent(void) {
    return NetIrcSystem.isParent;
}

BOOL NetDevIrc_IsConnected(void) {
    if (IRC_IsConnect() == TRUE) {
        return TRUE;
    }
    if (NetIrcSystem.elapsed < NetIrcSystem.timeout || (NetIrcSystem.elapsed == 0 && NetIrcSystem.timeout == 0)) {
        return TRUE;
    }
    return FALSE;
}

BOOL NetIrc_GetPeerSeen(void) {
    return NetIrcSystem.peerSeen;
}

BOOL NetIrc_IsLinked(void) {
    return IRC_IsConnect();
}

void NetIrc_Update(void) {
    NetIrcSystemData *sys = &NetIrcSystem;

    if (!sys->running && sys->elapsed >= sys->timeout && sys->elapsed != 0) {
        return;
    }
    if (sys->elapsed == 0) {
        IRC_Move();
    }
    if (sys->running == TRUE) {
        if (sys->elapsed != 0) {
            if (IRC_IsConnect() == TRUE) {
                sys->elapsed = 0;
                if (IRC_IsSender() == TRUE) {
                    sys->send_turn = FALSE;
                } else {
                    sys->send_turn = TRUE;
                }
                if (sys->sendPending == TRUE) {
                    sys->resend = TRUE;
                }
            } else if (sys->elapsed < NETIRC_RELINK_FRAMES) {
                sys->elapsed++;
            } else if (sys->elapsed == NETIRC_RELINK_FRAMES) {
                IRC_Init(3);
                IRC_SetRecvCallback(NetIrc_OnFrame);
                sys->elapsed++;
            } else {
                IRC_Move();
                if (sys->elapsed < sys->timeout) {
                    if (sys->isParent == TRUE && sys->elapsed % 5 == 0) {
                        IRC_Connect();
                    }
                    sys->elapsed++;
                } else {
                    sys->running = FALSE;
                    sys->timedOut = TRUE;
                    NetHandle_Forget(1 - NetIrc_GetNetId());
                    IRC_Shutdown();
                }
            }
        } else if (!IRC_IsConnect()) {
            if (sys->timeout != 0) {
                IRC_Shutdown();
                sys->elapsed = 1;
            } else {
                sys->running = FALSE;
                sys->timedOut = TRUE;
                sys->elapsed = 0xffff;
                NetHandle_Forget(1 - NetIrc_GetNetId());
                IRC_Shutdown();
            }
        }
    }
}
