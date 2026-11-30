// The ROM names this file mus_comm_func.c.
#include "musical/musical_comm_function.h"
#include "types.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "musical/musical_system.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"

// Overlay 211's mus_comm_func.c, named after its string: the musical's communication between the players of a show,
// the callbacks of GAME_COMM_NO_MUSICAL. The players trade their Pokémon and trainer data, the parent decides their
// places on the stage and sends the program's data to the children, and during the show they pass the props the
// Pokémon use.

// The game's commands, from the high byte 0x11
enum {
    MUSICAL_COMM_COMMAND_MESSAGE = 0x1100,
    MUSICAL_COMM_COMMAND_PLAYER_DATA,
    MUSICAL_COMM_COMMAND_ALL_PLAYER_DATA,
    MUSICAL_COMM_COMMAND_POKEMON,
    MUSICAL_COMM_COMMAND_ALL_POKES,
    MUSICAL_COMM_COMMAND_SOUND_DATA,
    MUSICAL_COMM_COMMAND_PROGRAM_DATA,
    MUSICAL_COMM_COMMAND_MESSAGE_ARC_DATA,
    MUSICAL_COMM_COMMAND_SCRIPT_DATA,
};

// The small messages of MUSICAL_COMM_COMMAND_MESSAGE
enum {
    // Never sent; receiving it sets a flag nothing reads
    MUSICAL_MESSAGE_UNK0,
    MUSICAL_MESSAGE_POSITIONS,
    MUSICAL_MESSAGE_PLAYER_VALUE,
    MUSICAL_MESSAGE_ALL_PLAYER_VALUES,
    MUSICAL_MESSAGE_PROGRAM_SIZE,
    MUSICAL_MESSAGE_MESSAGE_ARC_SIZE,
    MUSICAL_MESSAGE_SCRIPT_SIZE,
    MUSICAL_MESSAGE_SOUND_SIZE,
    MUSICAL_MESSAGE_PROGRAM_POINTS,
    MUSICAL_MESSAGE_PROGRAM_NPCS,
    MUSICAL_MESSAGE_EQUIP_REQUEST,
    MUSICAL_MESSAGE_EQUIPS,
    MUSICAL_MESSAGE_EQUIP_RESULT,
};

// The numbers the machines synchronize on
// 0x45 is the dress-up's (dress_up_fitting.c); 0x43 and 0x44 are unused
enum {
    MUSICAL_COMM_TIMING_DATA = 0x40,
    MUSICAL_COMM_TIMING_START,
    MUSICAL_COMM_TIMING_PROGRAM,
    MUSICAL_COMM_TIMING_BOOT = 0x46,
};

// The communication's states
enum {
    MUSICAL_COMM_STATE_IDLE,
    MUSICAL_COMM_STATE_BOOT,
    MUSICAL_COMM_STATE_BOOT_WAIT,
    MUSICAL_COMM_STATE_SEND_POSITIONS,
    MUSICAL_COMM_STATE_SEND_ALL_DATA,
    MUSICAL_COMM_STATE_WAIT_REQUEST,
    MUSICAL_COMM_STATE_DATA_TIMING,
    MUSICAL_COMM_STATE_SEND_PROGRAM_POINTS,
    MUSICAL_COMM_STATE_SEND_PROGRAM_NPCS,
    MUSICAL_COMM_STATE_SEND_PROGRAM_SIZE,
    MUSICAL_COMM_STATE_SEND_PROGRAM,
    MUSICAL_COMM_STATE_WAIT_PROGRAM,
    MUSICAL_COMM_STATE_PROGRAM_TIMING,
    MUSICAL_COMM_STATE_SEND_MESSAGE_ARC_SIZE,
    MUSICAL_COMM_STATE_SEND_MESSAGE_ARC,
    MUSICAL_COMM_STATE_SEND_SCRIPT,
    MUSICAL_COMM_STATE_WAIT_SCRIPT,
    MUSICAL_COMM_STATE_SHOW,
    MUSICAL_COMM_STATE_SEND_POKEMON,
    MUSICAL_COMM_STATE_SEND_ALL_POKES,
    MUSICAL_COMM_STATE_WAIT_POKES,
    MUSICAL_COMM_STATE_POKES_SENT,
};

// The sound data goes in chunks of this size
#define MUSICAL_COMM_SOUND_CHUNK_SIZE 0x3800

#define MUSICAL_COMM_PLAYER_MAX 4
#define MUSICAL_COMM_EQUIP_NONE 10
#define MUSICAL_COMM_EQUIP_QUEUE_MAX 8
#define MUSICAL_COMM_EQUIP_QUEUE_EMPTY 0xffff

// The roles of MusicalCommFunctionWork's role
#define MUSICAL_COMM_ROLE_PARENT 1
#define MUSICAL_COMM_ROLE_CHILD 2

// How a prop's use went, as its player's machine hears it: the audience's reaction is the one of a prop with few points
// or with many (see StageActing_ScoreItem)
enum {
    MUSICAL_COMM_EQUIP_RESULT_PLAIN = 1,
    MUSICAL_COMM_EQUIP_RESULT_GOOD,
};

// What MusicalCommFunctionWork's soundState is
enum {
    MUSICAL_COMM_SOUND_IDLE,
    MUSICAL_COMM_SOUND_SEND_SIZE,
    MUSICAL_COMM_SOUND_WAIT_SIZE,
    MUSICAL_COMM_SOUND_SEND_CHUNK,
    MUSICAL_COMM_SOUND_WAIT_CHUNK,
};

// A small message
typedef struct {
    u8 cmd;
    u32 value;
} MusicalCommMessage;

// What a machine shares with the others when they look for each other
typedef struct {
    PlayerInfo playerInfo;
    u8 mac[6];
    u16 gameId;
} MusicalCommBeacon;

// A player of the show
typedef struct {
    // Whether it has joined, and whether its trainer data and its Pokémon have arrived
    BOOL joined;
    BOOL hasPokemon;
    BOOL hasInfo;
    // Whether it asked to use a prop, and which
    BOOL equipRequested;
    u8 equipRequest;
    // The prop the Pokémon uses, or MUSICAL_COMM_EQUIP_NONE
    u8 equipUsed;
    // Its place on the stage
    u8 pos;
    // The results of its props
    u8 equips[2];
    u32 value;
    // The Pokémon and the data it comes with, which is the id of the musical, the trainer data and the Pokémon
    MusicalPokemon *pokemon;
    u16 *musicalId;
    PlayerInfo *info;
    BoxPkm *pkm;
    u8 *data;
} MusicalCommPlayer;

struct MusicalCommFunctionWork {
    HeapID heapId;
    // Whether the connection failed
    BOOL error;
    // Whether the show's data was given
    BOOL ready;
    // 1 if the connection already exists, as in the Union Room, 0 to make one
    s32 netMode;
    BOOL netEnded;
    u32 unk14;
    BOOL unk18;
    u8 unk1C;
    MusicalCommBeacon beacon;
    // MUS_COMM_ROLE_*
    s32 role;
    s32 state;
    GameCommSystem *comm;
    GameSystem *gsys;
    GameData *gameData;
    PlayerInfo *playerInfo;
    MusicalCommPlayer players[MUSICAL_COMM_PLAYER_MAX];
    // The Pokémon this machine sends, and a buffer holding it for sending
    MusicalPokemon *pokemon;
    u8 *pokemonData;
    // The Pokémon of every player, as the parent sends them
    u8 *allPokemonData;
    u16 musicalId;
    PlayerInfo *info;
    BoxPkm *pkm;
    // This machine's data, and every player's data
    u8 *playerData;
    u8 *allPlayerData;
    Ov210Work *ov210;
    // The program's points and performers, as the parent packs them (MusicalProgram_PackPoints and _PackNpcs)
    u32 programPoints;
    u32 programNpcs;
    // The chunk of the sound data being sent, or the next to be received
    u8 soundChunk;
    BOOL soundStarted;
    BOOL soundChunkSent;
    BOOL allInfoReceived;
    BOOL allPokesReceived;
    BOOL unk160;
    BOOL programSizeReceived;
    BOOL messageArcSizeReceived;
    BOOL scriptSizeReceived;
    // Whether the program, its messages and its script have arrived
    BOOL programReceived;
    BOOL messageArcReceived;
    BOOL scriptReceived;
    // MUS_COMM_SOUND_*: the size is sent, then the chunks one at a time
    s32 soundState;
    // The position of the Pokémon in the limelight, 4 or more for none
    u8 limelightPosition;
    BOOL sendPlayerValues;
    BOOL equipQueued;
    u32 equipQueue[MUSICAL_COMM_EQUIP_QUEUE_MAX];
};

static void MusicalComm_Free(MusicalCommFunctionWork *work);
static void MusicalComm_OnNetEnd(void *work);
static void MusicalComm_Main(MusicalCommFunctionWork *work);
static void *MusicalComm_GetBeacon(void *work);
static int MusicalComm_GetBeaconSize(void *work);
static BOOL MusicalComm_IsSameGame(int a, int b);
static BOOL MusicalComm_SendMessageSelf(MusicalCommFunctionWork *work, u8 cmd, u32 value, u8 sendId);
static BOOL MusicalComm_SendMessage(MusicalCommFunctionWork *work, u8 cmd, u32 value, u8 sendId);
static void MusicalComm_RecvMessage(int netId, int size, const void *data, void *work, NetHandle *handle);
static BOOL MusicalComm_SendPlayerData(MusicalCommFunctionWork *work);
static void MusicalComm_RecvPlayerData(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *MusicalComm_GetPlayerDataBuffer(int netId, void *work, int size);
static BOOL MusicalComm_SendAllPlayerData(MusicalCommFunctionWork *work);
static void MusicalComm_RecvAllPlayerData(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *MusicalComm_GetAllPlayerDataBuffer(int netId, void *work, int size);
static BOOL MusicalComm_SendPokemon(MusicalCommFunctionWork *work, MusicalPokemon *pokemon);
static void MusicalComm_RecvPokemon(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *MusicalComm_GetPokemonBuffer(int netId, void *work, int size);
static BOOL MusicalComm_SendAllPokes(MusicalCommFunctionWork *work);
static void MusicalComm_RecvAllPokes(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *MusicalComm_GetAllPokesBuffer(int netId, void *work, int size);
static void MusicalComm_SendSoundData(MusicalCommFunctionWork *work);
static BOOL MusicalComm_SendSoundChunk(MusicalCommFunctionWork *work, u8 chunk);
static void MusicalComm_RecvSoundChunk(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *MusicalComm_GetSoundBuffer(int netId, void *work, int size);
static BOOL MusicalComm_SendProgramSize(MusicalCommFunctionWork *work);
static BOOL MusicalComm_SendMessageArcSize(MusicalCommFunctionWork *work);
static BOOL MusicalComm_SendScriptSize(MusicalCommFunctionWork *work);
static BOOL MusicalComm_SendProgram(MusicalCommFunctionWork *work);
static void MusicalComm_RecvProgram(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *MusicalComm_GetProgramBuffer(int netId, void *work, int size);
static BOOL MusicalComm_SendMessageArc(MusicalCommFunctionWork *work);
static void MusicalComm_RecvMessageArc(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *MusicalComm_GetMessageArcBuffer(int netId, void *work, int size);
static BOOL MusicalComm_SendScript(MusicalCommFunctionWork *work);
static void MusicalComm_RecvScript(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *MusicalComm_GetScriptBuffer(int netId, void *work, int size);
static BOOL MusicalComm_SendPositions(MusicalCommFunctionWork *work);
static void MusicalComm_CheckData(void *data, u32 size, u32 kind);

// clang-format off
static const NetCommand sMusicalCommCommands[] = {
    {MusicalComm_RecvMessage, NULL},
    {MusicalComm_RecvPlayerData, MusicalComm_GetPlayerDataBuffer},
    {MusicalComm_RecvAllPlayerData, MusicalComm_GetAllPlayerDataBuffer},
    {MusicalComm_RecvPokemon, MusicalComm_GetPokemonBuffer},
    {MusicalComm_RecvAllPokes, MusicalComm_GetAllPokesBuffer},
    {MusicalComm_RecvSoundChunk, MusicalComm_GetSoundBuffer},
    {MusicalComm_RecvProgram, MusicalComm_GetProgramBuffer},
    {MusicalComm_RecvMessageArc, MusicalComm_GetMessageArcBuffer},
    {MusicalComm_RecvScript, MusicalComm_GetScriptBuffer},
};

// clang-format on

// clang-format off
static GFLNetInitData sMusicalCommInitData = {
    sMusicalCommCommands,
    NELEMS(sMusicalCommCommands),
    NULL,
    NULL,
    NULL,
    NULL,
    MusicalComm_GetBeacon,
    MusicalComm_GetBeaconSize,
    MusicalComm_IsSameGame,
    NULL,
    NULL,
    NULL,
    NULL,
    {0},
    NULL,
    NULL,
    0,
    {1, 0, 0, 0, 0x80, 0x13, 0, 0},
    HEAPID_USER,
    0xd,
    0xf,
    0x10,
    0xf0,
    0,
    4,
    0x18,
    4,
    1,
    1,
    GFL_NET_TYPE_WIRELESS,
    1,
    0x11,
    {0x2c, 1, 0, 0},
    0x1a0,
    0,
};

// clang-format on

void MusicalComm_Boot(HeapID heapId, GameSystem *gsys, GameCommSystem *comm, u16 value) {
    MusicalCommFunctionWork *work =
        GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(MusicalCommFunctionWork), TRUE, "mus_comm_func.c", 332);

    work->netMode = value;
    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    work->comm = comm;
    work->error = FALSE;
    work->ready = FALSE;
    GameCommSystem_Boot(comm, GAME_COMM_NO_MUSICAL, work);
}

void MusicalComm_Quit(MusicalCommFunctionWork *comm) {
    MusicalComm_Free(comm);
    GameCommSystem_ExitRequest(comm->comm);
}

void *MusicalComm_Init(u32 *seq, void *param) {
    MusicalCommFunctionWork *work = param;

    work->playerInfo = GetGameDataPlayerInfo(work->gameData);
    if (work->netMode == 1) {
        sMusicalCommInitData.bNetType = GFL_NET_TYPE_IRC_WIRELESS;
    } else {
        sMusicalCommInitData.bNetType = GFL_NET_TYPE_WIRELESS;
        GFL_NetInit(&sMusicalCommInitData, MusicalComm_OnNetEnd, work);
    }
    PlayerInfo_Copy(work->playerInfo, &work->beacon.playerInfo);
    OS_GetMacAddress(work->beacon.mac);
    work->beacon.gameId = 0x3a0b;
    return work;
}

// The steps of leaving: tell the others, wait for them, and handle an error
// 3 to 9 are unused
enum {
    MUSICAL_COMM_EXIT_START,
    MUSICAL_COMM_EXIT_WAIT_TIMING,
    MUSICAL_COMM_EXIT_LEAVE,
    MUSICAL_COMM_EXIT_ERROR = 10,
};

BOOL MusicalComm_Exit(u32 *seq, void *param, void *work_) {
    MusicalCommFunctionWork *work = param;

    switch ((int)*seq) {
    case MUSICAL_COMM_EXIT_START:
        if (GFL_NetGetNegotiatedCount() <= 1) {
            GFL_NetExit(NULL);
            return TRUE;
        }
        if (work->netMode == 1) {
            NetCommand_RemoveTable(MUSICAL_COMM_COMMAND_MESSAGE);
        }
        if (work->ready == 1) {
            GFL_NetSetDisconnectError(FALSE);
            MusicalComm_SendTiming(work, MUSICAL_COMM_TIMING_START);
            *seq = MUSICAL_COMM_EXIT_WAIT_TIMING;
        } else {
            *seq = MUSICAL_COMM_EXIT_LEAVE;
        }
        break;
    case MUSICAL_COMM_EXIT_WAIT_TIMING:
        if (MusicalComm_IsTimingReached(work, MUSICAL_COMM_TIMING_START) == TRUE) {
            *seq = MUSICAL_COMM_EXIT_LEAVE;
        }
        if (GFL_NetGetNegotiatedCount() <= 1 || GFL_NetErrorCheck()) {
            *seq = MUSICAL_COMM_EXIT_ERROR;
        }
        break;
    case MUSICAL_COMM_EXIT_LEAVE:
        if (work->ready == 0) {
            GFL_NetExit(NULL);
            return TRUE;
        }
        if (GFL_NetIsParent() == 0) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), 1, 0, NULL) == 1) {
                return TRUE;
            }
        } else if (GFL_NetGetNegotiatedCount() <= 1) {
            GFL_NetExit(NULL);
            return TRUE;
        }
        if (GFL_NetErrorCheck()) {
            *seq = MUSICAL_COMM_EXIT_ERROR;
        }
        break;
    case MUSICAL_COMM_EXIT_ERROR:
        if (GFL_NetErrorCheck()) {
            GSYS_SetNetErrorPending(work->gsys, 1);
        }
        GFL_NetExit(NULL);
        return TRUE;
    }
    return FALSE;
}

BOOL MusicalComm_ExitWait(u32 *seq, void *param, void *work) {
    if (GFL_NetIsEnded() == 1) {
        GFL_HeapFree(work);
        return TRUE;
    }
    return FALSE;
}

void MusicalComm_Update(u32 *seq, void *param, void *work) {
    MusicalComm_Main(work);
}

void MusicalComm_UpdateRole(MusicalCommFunctionWork *comm) {
    if (GFL_NetIsParent() == 1) {
        comm->role = MUSICAL_COMM_ROLE_PARENT;
    } else {
        comm->role = MUSICAL_COMM_ROLE_CHILD;
    }
}

void MusicalComm_RegisterCommands(MusicalCommFunctionWork *comm) {
    NetCommand_AddTable(MUSICAL_COMM_COMMAND_MESSAGE, sMusicalCommCommands, NELEMS(sMusicalCommCommands), comm);
    if (GFL_NetIsParent() == 1) {
        comm->role = MUSICAL_COMM_ROLE_PARENT;
    } else {
        comm->role = MUSICAL_COMM_ROLE_CHILD;
    }
}

void MusicalComm_SetUp(MusicalCommFunctionWork *comm, PlayerInfo *info, BoxPkm *pkm, GameCommSystem *gameComm,
                       Ov210Work *ov210, HeapID heapId) {
    MusicalSave *musical = getMusicalInfoBlkAddress(comm->gameData);
    u8 i;
    u8 j;
    u32 pokemonSize;
    u32 dataSize;

    comm->heapId = heapId;
    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        comm->players[i].joined = FALSE;
        comm->players[i].pos = i;
        comm->players[i].value = 0;
        comm->players[i].hasPokemon = FALSE;
        comm->players[i].hasInfo = FALSE;
        comm->players[i].equipRequested = FALSE;
        comm->players[i].equipRequest = MUSICAL_COMM_EQUIP_NONE;
        comm->players[i].equipUsed = MUSICAL_COMM_EQUIP_NONE;
        comm->players[i].pokemon = GFL_HeapAllocate(comm->heapId, PokemonParty_GetPkmRawSize() + sizeof(MusicalPokemon),
                                                    FALSE, "mus_comm_func.c", 526);
        comm->players[i].data = GFL_HeapAllocate(comm->heapId, PlayerInfo_GetSize() + 4 + PML_GetPkmRawSize(), FALSE,
                                                 "mus_comm_func.c", 527);
        pokemonSize = PokemonParty_GetPkmRawSize() + sizeof(MusicalPokemon);
        MI_CpuFill8(comm->players[i].pokemon, 0, pokemonSize);
        dataSize = PlayerInfo_GetSize() + 4 + PML_GetPkmRawSize();
        MI_CpuFill8(comm->players[i].data, 0, dataSize);
        comm->players[i].musicalId = (u16 *)comm->players[i].data;
        comm->players[i].info = (PlayerInfo *)(comm->players[i].data + 4);
        comm->players[i].pkm = (BoxPkm *)(comm->players[i].data + 4 + PlayerInfo_GetSize());
        for (j = 0; j < 2; j++) {
            comm->players[i].equips[j] = MUSICAL_COMM_EQUIP_RESULT_NONE;
        }
    }
    comm->musicalId = MusicalSave_GetTotalPoints(musical);
    comm->info = info;
    comm->pkm = pkm;
    comm->playerData = NULL;
    comm->pokemonData = NULL;
    comm->allPokemonData = GFL_HeapAllocate(comm->heapId, (PokemonParty_GetPkmRawSize() + sizeof(MusicalPokemon)) * 4,
                                            FALSE, "mus_comm_func.c", 545);
    comm->allPlayerData = GFL_HeapAllocate(comm->heapId, (PlayerInfo_GetSize() + 4 + PML_GetPkmRawSize()) * 4, FALSE,
                                           "mus_comm_func.c", 546);
    comm->unk1C = 0;
    comm->unk14 = 0;
    comm->unk18 = FALSE;
    comm->soundChunk = 0;
    comm->soundStarted = FALSE;
    comm->allInfoReceived = FALSE;
    comm->allPokesReceived = FALSE;
    comm->unk160 = FALSE;
    comm->programSizeReceived = FALSE;
    comm->messageArcSizeReceived = FALSE;
    comm->programReceived = FALSE;
    comm->messageArcReceived = FALSE;
    comm->soundState = MUSICAL_COMM_SOUND_IDLE;
    comm->sendPlayerValues = FALSE;
    comm->equipQueued = FALSE;
    comm->limelightPosition = 4;
    comm->ready = TRUE;
    for (i = 0; i < MUSICAL_COMM_EQUIP_QUEUE_MAX; i++) {
        comm->equipQueue[i] = MUSICAL_COMM_EQUIP_QUEUE_EMPTY;
    }
    comm->ov210 = ov210;
    comm->state = MUSICAL_COMM_STATE_BOOT;
}

static void MusicalComm_Free(MusicalCommFunctionWork *work) {
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        if (work->players[i].pokemon != NULL) {
            GFL_HeapFree(work->players[i].data);
            GFL_HeapFree(work->players[i].pokemon);
        }
    }
    if (work->pokemonData != NULL) {
        GFL_HeapFree(work->pokemonData);
    }
    if (work->playerData != NULL) {
        GFL_HeapFree(work->playerData);
    }
    if (work->allPokemonData != NULL) {
        GFL_HeapFree(work->allPokemonData);
    }
    if (work->allPlayerData != NULL) {
        GFL_HeapFree(work->allPlayerData);
    }
}

static void MusicalComm_OnNetEnd(void *work) {
    MusicalCommFunctionWork *comm = work;

    comm->netEnded = TRUE;
}

// A random number below range, which is not 0
static inline u32 MusicalComm_Random(u32 range) {
    u64 value = GFL_RandomMT();

    value *= range;
    value >>= 32;
    return value;
}

static void MusicalComm_Main(MusicalCommFunctionWork *work) {
    u8 count;
    u8 i;

    if (GFL_NetErrorCheck()) {
        work->error = TRUE;
        if (!GFL_NetIsEnded()) {
            GFL_NetExit(NULL);
        }
    }
    if (work->error == 1) {
        return;
    }

    switch (work->state) {
    case MUSICAL_COMM_STATE_IDLE:
        return;
    case MUSICAL_COMM_STATE_BOOT:
        GFL_NetSetDisconnectError(TRUE);
        MusicalComm_SendTiming(work, MUSICAL_COMM_TIMING_BOOT);
        work->state = MUSICAL_COMM_STATE_BOOT_WAIT;
        break;
    case MUSICAL_COMM_STATE_BOOT_WAIT:
        if (MusicalComm_IsTimingReached(work, MUSICAL_COMM_TIMING_BOOT) == 1 && MusicalComm_SendPlayerData(work) == 1) {
            if (work->role == MUSICAL_COMM_ROLE_PARENT) {
                work->state = MUSICAL_COMM_STATE_SEND_POSITIONS;
            } else {
                work->state = MUSICAL_COMM_STATE_WAIT_REQUEST;
            }
        }
        break;
    case MUSICAL_COMM_STATE_SEND_POSITIONS:
        if (MusicalComm_SendPositions(work) == 1) {
            work->state = MUSICAL_COMM_STATE_SEND_ALL_DATA;
        }
        break;
    case MUSICAL_COMM_STATE_SEND_ALL_DATA:
        count = 0;
        for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
            if (work->players[i].hasInfo == 1) {
                count++;
            }
        }
        if (count == GFL_NetGetNegotiatedCount() && MusicalComm_SendAllPlayerData(work) == 1) {
            work->state = MUSICAL_COMM_STATE_WAIT_REQUEST;
        }
        break;
    case MUSICAL_COMM_STATE_WAIT_REQUEST:
        break;
    case MUSICAL_COMM_STATE_DATA_TIMING:
        if (MusicalComm_IsTimingReached(work, MUSICAL_COMM_TIMING_DATA) == 1) {
            if (work->role == MUSICAL_COMM_ROLE_PARENT) {
                work->state = MUSICAL_COMM_STATE_SEND_PROGRAM_POINTS;
            } else {
                work->state = MUSICAL_COMM_STATE_WAIT_PROGRAM;
            }
        }
        break;
    case MUSICAL_COMM_STATE_SEND_PROGRAM_POINTS:
        if (MusicalComm_SendMessage(work, MUSICAL_MESSAGE_PROGRAM_POINTS, work->programPoints, 0xff) == 1) {
            work->state = MUSICAL_COMM_STATE_SEND_PROGRAM_NPCS;
        }
        break;
    case MUSICAL_COMM_STATE_SEND_PROGRAM_NPCS:
        if (MusicalComm_SendMessage(work, MUSICAL_MESSAGE_PROGRAM_NPCS, work->programNpcs, 0xff) == 1) {
            work->state = MUSICAL_COMM_STATE_SEND_PROGRAM_SIZE;
        }
        break;
    case MUSICAL_COMM_STATE_SEND_PROGRAM_SIZE:
        if (MusicalComm_SendProgramSize(work) == 1) {
            work->state = MUSICAL_COMM_STATE_SEND_PROGRAM;
        }
        break;
    case MUSICAL_COMM_STATE_SEND_PROGRAM:
        if (work->programSizeReceived == 1 && MusicalComm_SendProgram(work) == 1) {
            work->state = MUSICAL_COMM_STATE_WAIT_PROGRAM;
        }
        break;
    case MUSICAL_COMM_STATE_WAIT_PROGRAM:
        break;
    case MUSICAL_COMM_STATE_PROGRAM_TIMING:
        if (MusicalComm_IsTimingReached(work, MUSICAL_COMM_TIMING_PROGRAM) == 1) {
            if (work->role == MUSICAL_COMM_ROLE_PARENT) {
                if (MusicalComm_SendMessageArcSize(work) == 1) {
                    work->state = MUSICAL_COMM_STATE_SEND_MESSAGE_ARC_SIZE;
                }
            } else {
                work->state = MUSICAL_COMM_STATE_SHOW;
            }
        }
        break;
    case MUSICAL_COMM_STATE_SEND_MESSAGE_ARC_SIZE:
        if (work->messageArcSizeReceived == 1 && MusicalComm_SendScriptSize(work) == 1) {
            work->state = MUSICAL_COMM_STATE_SEND_MESSAGE_ARC;
        }
        break;
    case MUSICAL_COMM_STATE_SEND_MESSAGE_ARC:
        if (work->scriptSizeReceived == 1 && MusicalComm_SendMessageArc(work) == 1) {
            work->state = MUSICAL_COMM_STATE_SEND_SCRIPT;
        }
        break;
    case MUSICAL_COMM_STATE_SEND_SCRIPT:
        if (work->messageArcReceived == 1 && MusicalComm_SendScript(work) == 1) {
            work->state = MUSICAL_COMM_STATE_WAIT_SCRIPT;
        }
        break;
    case MUSICAL_COMM_STATE_WAIT_SCRIPT:
        work->state = MUSICAL_COMM_STATE_SHOW;
        break;
    case MUSICAL_COMM_STATE_SHOW:
        if (work->scriptReceived == 1) {
            MusicalComm_IsSoundReceived(work);
        }
        break;
    case MUSICAL_COMM_STATE_SEND_POKEMON:
        if (MusicalComm_SendPokemon(work, work->pokemon) == 1) {
            if (work->role == MUSICAL_COMM_ROLE_PARENT) {
                work->state = MUSICAL_COMM_STATE_SEND_ALL_POKES;
            } else {
                work->state = MUSICAL_COMM_STATE_POKES_SENT;
            }
        }
        break;
    case MUSICAL_COMM_STATE_SEND_ALL_POKES:
        count = 0;
        for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
            if (work->players[i].hasPokemon == 1) {
                count++;
            }
        }
        if (count == GFL_NetGetNegotiatedCount() && MusicalComm_SendAllPokes(work) == 1) {
            work->state = MUSICAL_COMM_STATE_POKES_SENT;
        }
        break;
    case MUSICAL_COMM_STATE_WAIT_POKES:
        break;
    case MUSICAL_COMM_STATE_POKES_SENT:
        break;
    }

    if (work->sendPlayerValues == 1) {
        u32 values = 0;

        values += work->players[0].value;
        values += work->players[1].value << 4;
        values += work->players[2].value << 8;
        values += work->players[3].value << 12;
        if (MusicalComm_SendMessage(work, MUSICAL_MESSAGE_ALL_PLAYER_VALUES, values, 0xff) == 1) {
            work->sendPlayerValues = FALSE;
        }
    }

    {
        u8 requesters[MUSICAL_COMM_PLAYER_MAX];
        u32 requests = 0;

        count = 0;
        for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
            if (work->players[i].equipRequested == 1) {
                requesters[count] = i;
                count++;
            }
            requests += work->players[i].equipRequest << (i * 4);
        }
        if (count != 0) {
            u8 chosen = requesters[MusicalComm_Random(count)];

            requests += chosen << 16;
            if (MusicalComm_SendMessage(work, MUSICAL_MESSAGE_EQUIPS, requests, 0xff) == 1) {
                for (i = 0; i < count; i++) {
                    work->players[requesters[i]].equipRequested = FALSE;
                    work->players[requesters[i]].equipRequest = MUSICAL_COMM_EQUIP_NONE;
                }
            }
        }
    }

    if (work->equipQueued == 1) {
        BOOL allSent = TRUE;

        for (i = 0; i < MUSICAL_COMM_EQUIP_QUEUE_MAX; i++) {
            if (work->equipQueue[i] != MUSICAL_COMM_EQUIP_QUEUE_EMPTY) {
                if (MusicalComm_SendMessage(work, MUSICAL_MESSAGE_EQUIP_RESULT, work->equipQueue[i], 0xff) == 1) {
                    work->equipQueue[i] = MUSICAL_COMM_EQUIP_QUEUE_EMPTY;
                }
                allSent = FALSE;
            }
        }
        if (allSent == 1) {
            work->equipQueued = FALSE;
        }
    }
    MusicalComm_SendSoundData(work);
}

void MusicalComm_SendTiming(MusicalCommFunctionWork *comm, u8 timing) {
    NetHandle_SendTimingPair(NetHandle_GetOwn(), timing, 0x11);
}

BOOL MusicalComm_IsTimingReached(MusicalCommFunctionWork *comm, u8 timing) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), timing, 0x11) == 1) {
        return TRUE;
    }
    if (comm->error == 1) {
        return TRUE;
    }
    return FALSE;
}

PlayerInfo *MusicalComm_GetPlayerInfo(MusicalCommFunctionWork *comm, u8 index) {
    if (comm->state != 0 && comm->players[index].hasInfo == 1) {
        return comm->players[index].info;
    }
    return NULL;
}

BoxPkm *MusicalComm_GetPlayerPkm(MusicalCommFunctionWork *comm, u8 index) {
    if (comm->state != 0 && comm->players[index].hasInfo == 1) {
        return comm->players[index].pkm;
    }
    return NULL;
}

static void *MusicalComm_GetBeacon(void *work) {
    MusicalCommFunctionWork *comm = work;

    return &comm->beacon;
}

static int MusicalComm_GetBeaconSize(void *work) {
    return sizeof(MusicalCommBeacon);
}

static BOOL MusicalComm_IsSameGame(int a, int b) {
    if (a == b) {
        return TRUE;
    }
    return FALSE;
}

static BOOL MusicalComm_SendMessageSelf(MusicalCommFunctionWork *work, u8 cmd, u32 value, u8 sendId) {
    MusicalCommMessage msg;
    NetHandle *handle = NetHandle_GetOwn();

    msg.cmd = cmd;
    msg.value = value;
    return GFL_NetSendCommandToMachine(handle, sendId, MUSICAL_COMM_COMMAND_MESSAGE, sizeof(MusicalCommMessage), &msg,
                                       1, FALSE, FALSE);
}

static BOOL MusicalComm_SendMessage(MusicalCommFunctionWork *work, u8 cmd, u32 value, u8 sendId) {
    MusicalCommMessage msg;
    NetHandle *handle = NetHandle_Get(0xff);

    msg.cmd = cmd;
    msg.value = value;
    return GFL_NetSendCommandToMachine(handle, sendId, MUSICAL_COMM_COMMAND_MESSAGE, sizeof(MusicalCommMessage), &msg,
                                       1, FALSE, FALSE);
}

static void MusicalComm_RecvMessage(int netId, int size, const void *data, void *work_, NetHandle *handle) {
    const MusicalCommMessage *msg = data;
    MusicalCommFunctionWork *work = work_;
    u8 i;
    u8 j;
    u32 mask;

    switch (msg->cmd) {
    case MUSICAL_MESSAGE_UNK0:
        work->unk18 = TRUE;
        break;
    case MUSICAL_MESSAGE_POSITIONS:
        mask = 0xf;
        for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
            work->players[i].pos = (msg->value & mask) >> (i * 4);
            mask <<= 4;
        }
        break;
    case MUSICAL_MESSAGE_PLAYER_VALUE:
        work->players[netId].value = msg->value;
        if (work->role == MUSICAL_COMM_ROLE_PARENT) {
            work->sendPlayerValues = TRUE;
        }
        break;
    case MUSICAL_MESSAGE_ALL_PLAYER_VALUES:
        if (work->role != MUSICAL_COMM_ROLE_PARENT) {
            work->players[0].value = msg->value & 0xf;
            work->players[1].value = (msg->value & 0xf0) >> 4;
            work->players[2].value = (msg->value & 0xf00) >> 8;
            work->players[3].value = (msg->value & 0xf000) >> 12;
        }
        break;
    case MUSICAL_MESSAGE_PROGRAM_SIZE:
        if (work->role == MUSICAL_COMM_ROLE_CHILD) {
            work->ov210->programData = GFL_HeapAllocate(HEAPID_GAME_EVENT, msg->value, FALSE, "mus_comm_func.c", 1220);
            work->ov210->size[0] = msg->value;
        }
        work->programSizeReceived = TRUE;
        break;
    case MUSICAL_MESSAGE_MESSAGE_ARC_SIZE:
        if (work->role == MUSICAL_COMM_ROLE_CHILD) {
            work->ov210->messageArc =
                GFL_HeapAllocate(HEAPID_MUSICAL_EVENT, msg->value, FALSE, "mus_comm_func.c", 1229);
            work->ov210->size[1] = msg->value;
        }
        work->messageArcSizeReceived = TRUE;
        break;
    case MUSICAL_MESSAGE_SCRIPT_SIZE:
        if (work->role == MUSICAL_COMM_ROLE_CHILD) {
            work->ov210->script = GFL_HeapAllocate(HEAPID_MUSICAL_EVENT, msg->value, FALSE, "mus_comm_func.c", 1238);
            work->ov210->size[2] = msg->value;
        }
        work->scriptSizeReceived = TRUE;
        break;
    case MUSICAL_MESSAGE_SOUND_SIZE:
        if (work->role == MUSICAL_COMM_ROLE_PARENT) {
            work->soundState = MUSICAL_COMM_SOUND_SEND_CHUNK;
        } else {
            work->ov210->soundData = GFL_HeapAllocate(HEAPID_MUSICAL_EVENT, msg->value, FALSE, "mus_comm_func.c", 1251);
            work->ov210->soundDataSize = msg->value;
        }
        break;
    case MUSICAL_MESSAGE_PROGRAM_POINTS:
        work->programPoints = msg->value;
        break;
    case MUSICAL_MESSAGE_PROGRAM_NPCS:
        work->programNpcs = msg->value;
        break;
    case MUSICAL_MESSAGE_EQUIP_REQUEST:
        if (work->role == MUSICAL_COMM_ROLE_PARENT) {
            work->players[netId].equipRequested = TRUE;
            work->players[netId].equipRequest = msg->value;
        }
        break;
    case MUSICAL_MESSAGE_EQUIPS: {
        u8 k;
        u32 m;

        m = 0xf;
        for (k = 0; k < MUSICAL_COMM_PLAYER_MAX; k++) {
            u8 equip = (msg->value & m) >> (k * 4);

            if (equip != MUSICAL_COMM_EQUIP_NONE) {
                work->players[k].equipUsed = equip;
            }
            m <<= 4;
        }
        work->limelightPosition = (msg->value & 0xf0000) >> 16;
        break;
    }
    case MUSICAL_MESSAGE_EQUIP_RESULT: {
        u8 result = (msg->value & 0xff0000) >> 16;
        u8 pos = (msg->value & 0xff00) >> 8;
        u8 equip = msg->value;

        for (j = 0; j < 2; j++) {
            if (work->players[pos].equips[j] == MUSICAL_COMM_EQUIP_RESULT_NONE) {
                work->players[pos].equips[j] = equip;
                break;
            }
        }
        if (result == MUSICAL_COMM_EQUIP_RESULT_PLAIN) {
            GFL_SoundSEPlay(SEQ_SE_MSCL_11);
        } else if (result == MUSICAL_COMM_EQUIP_RESULT_GOOD) {
            GFL_SoundSEPlay(SEQ_SE_MSCL_10);
        }
        break;
    }
    }
}

static BOOL MusicalComm_SendPlayerData(MusicalCommFunctionWork *work) {
    u8 *data;
    PlayerInfo *info;
    BoxPkm *pkm;

    if (work->playerData != NULL) {
        GFL_HeapFree(work->playerData);
    }
    data =
        GFL_HeapAllocate(work->heapId, PlayerInfo_GetSize() + 4 + PML_GetPkmRawSize(), FALSE, "mus_comm_func.c", 1331);
    work->playerData = data;
    info = (PlayerInfo *)(data + 4);
    pkm = (BoxPkm *)(data + 4 + PlayerInfo_GetSize());
    MI_CpuCopy8(&work->musicalId, data, 4);
    MI_CpuCopy8(work->info, info, PlayerInfo_GetSize());
    MI_CpuCopy8(work->pkm, pkm, PML_GetPkmRawSize());
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, MUSICAL_COMM_COMMAND_PLAYER_DATA,
                                       PlayerInfo_GetSize() + 4 + PML_GetPkmRawSize(), work->playerData, 1, FALSE,
                                       TRUE);
}

static void MusicalComm_RecvPlayerData(int netId, int size, const void *data, void *work, NetHandle *handle) {
    MusicalCommFunctionWork *comm = work;

    comm->players[netId].hasInfo = TRUE;
    comm->players[netId].joined = TRUE;
}

static void *MusicalComm_GetPlayerDataBuffer(int netId, void *work, int size) {
    MusicalCommFunctionWork *comm = work;

    comm->players[netId].hasInfo = FALSE;
    return comm->players[netId].data;
}

static BOOL MusicalComm_SendAllPlayerData(MusicalCommFunctionWork *work) {
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        u8 *dest = work->allPlayerData + i * (PlayerInfo_GetSize() + 4 + PML_GetPkmRawSize());

        MI_CpuCopy8(work->players[i].data, dest, PlayerInfo_GetSize() + 4 + PML_GetPkmRawSize());
    }
    return GFL_NetSendCommandToMachine(NetHandle_Get(0xff), 0xff, MUSICAL_COMM_COMMAND_ALL_PLAYER_DATA,
                                       (PlayerInfo_GetSize() + 4 + PML_GetPkmRawSize()) * 4, work->allPlayerData, 1,
                                       FALSE, TRUE);
}

static void MusicalComm_RecvAllPlayerData(int netId, int size, const void *data, void *work, NetHandle *handle) {
    MusicalCommFunctionWork *comm = work;
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        u8 *src = comm->allPlayerData + i * (PlayerInfo_GetSize() + 4 + PML_GetPkmRawSize());
        u32 dataSize = PlayerInfo_GetSize() + 4 + PML_GetPkmRawSize();
        BOOL valid;

        MI_CpuCopy8(src, comm->players[i].data, dataSize);
        valid = PlayerInfo_IsNameEmpty(comm->players[i].info) == 0;
        comm->players[i].joined = valid;
        comm->players[i].hasInfo = valid;
    }
    comm->allInfoReceived = TRUE;
}

static void *MusicalComm_GetAllPlayerDataBuffer(int netId, void *work, int size) {
    MusicalCommFunctionWork *comm = work;
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        comm->players[i].hasInfo = FALSE;
    }
    comm->allInfoReceived = FALSE;
    return comm->allPlayerData;
}

static BOOL MusicalComm_SendPokemon(MusicalCommFunctionWork *work, MusicalPokemon *pokemon) {
    u8 *data;

    if (work->pokemonData != NULL) {
        GFL_HeapFree(work->pokemonData);
    }
    data = GFL_HeapAllocate(work->heapId, PokemonParty_GetPkmRawSize() + sizeof(MusicalPokemon), FALSE,
                            "mus_comm_func.c", 1470);
    work->pokemonData = data;
    MI_CpuCopy8(pokemon, data, sizeof(MusicalPokemon));
    MI_CpuCopy8(pokemon->pkm, data + sizeof(MusicalPokemon), PokemonParty_GetPkmRawSize());
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, MUSICAL_COMM_COMMAND_POKEMON,
                                       PokemonParty_GetPkmRawSize() + sizeof(MusicalPokemon), work->pokemonData, 1,
                                       FALSE, TRUE);
}

static void MusicalComm_RecvPokemon(int netId, int size, const void *data, void *work, NetHandle *handle) {
    MusicalCommFunctionWork *comm = work;

    comm->players[netId].hasPokemon = TRUE;
    comm->players[netId].pokemon->pkm = (PartyPkm *)(comm->players[netId].pokemon + 1);
}

static void *MusicalComm_GetPokemonBuffer(int netId, void *work, int size) {
    MusicalCommFunctionWork *comm = work;

    comm->players[netId].hasPokemon = FALSE;
    return comm->players[netId].pokemon;
}

static BOOL MusicalComm_SendAllPokes(MusicalCommFunctionWork *work) {
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        u8 *dest = work->allPokemonData + i * (PokemonParty_GetPkmRawSize() + sizeof(MusicalPokemon));
        u32 size = PokemonParty_GetPkmRawSize() + sizeof(MusicalPokemon);

        MI_CpuCopy8(work->players[i].pokemon, dest, size);
    }
    return GFL_NetSendCommandToMachine(NetHandle_Get(0xff), 0xff, MUSICAL_COMM_COMMAND_ALL_POKES,
                                       (PokemonParty_GetPkmRawSize() + sizeof(MusicalPokemon)) * 4,
                                       work->allPokemonData, 1, FALSE, TRUE);
}

static void MusicalComm_RecvAllPokes(int netId, int size, const void *data, void *work, NetHandle *handle) {
    MusicalCommFunctionWork *comm = work;
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {

        if (PlayerInfo_IsNameEmpty(comm->players[i].info) == 0) {
            u8 *src = comm->allPokemonData + i * (PokemonParty_GetPkmRawSize() + sizeof(MusicalPokemon));
            u32 pokemonSize = PokemonParty_GetPkmRawSize() + sizeof(MusicalPokemon);

            MI_CpuCopy8(src, comm->players[i].pokemon, pokemonSize);
            comm->players[i].pokemon->pkm = (PartyPkm *)(comm->players[i].pokemon + 1);
            comm->players[i].hasPokemon = TRUE;
        } else {
            comm->players[i].hasPokemon = FALSE;
        }
    }
    comm->allPokesReceived = TRUE;
}

static void *MusicalComm_GetAllPokesBuffer(int netId, void *work, int size) {
    MusicalCommFunctionWork *comm = work;
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        comm->players[i].hasPokemon = FALSE;
    }
    comm->allPokesReceived = FALSE;
    return comm->allPokemonData;
}

MusicalPokemon *MusicalComm_GetPokemonByPosition(MusicalCommFunctionWork *comm, u8 index) {
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        if (index == comm->players[i].pos && comm->players[i].hasPokemon == 1) {
            return comm->players[i].pokemon;
        }
    }
    return NULL;
}

void MusicalComm_StartSendingSound(MusicalCommFunctionWork *comm) {
    if (comm->soundStarted == 0) {
        comm->soundStarted = TRUE;
        comm->soundChunk = 0;
        comm->soundState = MUSICAL_COMM_SOUND_SEND_SIZE;
        comm->soundChunkSent = FALSE;
    }
}

static void MusicalComm_SendSoundData(MusicalCommFunctionWork *work) {
    if (work->soundStarted != 1) {
        return;
    }
    switch (work->soundState) {
    case MUSICAL_COMM_SOUND_IDLE:
        break;
    case MUSICAL_COMM_SOUND_SEND_SIZE:
        if (MusicalComm_SendMessage(work, MUSICAL_MESSAGE_SOUND_SIZE, work->ov210->soundDataSize, 0xff) == 1) {
            work->soundState = MUSICAL_COMM_SOUND_WAIT_SIZE;
        }
        break;
    case MUSICAL_COMM_SOUND_WAIT_SIZE:
        break;
    case MUSICAL_COMM_SOUND_SEND_CHUNK:
        if (MusicalComm_SendSoundChunk(work, work->soundChunk) == 1) {
            work->soundChunkSent = TRUE;
            work->soundState = MUSICAL_COMM_SOUND_WAIT_CHUNK;
        }
        break;
    case MUSICAL_COMM_SOUND_WAIT_CHUNK:
        if (work->soundChunkSent == 0) {
            if (work->soundChunk * MUSICAL_COMM_SOUND_CHUNK_SIZE >= work->ov210->soundDataSize) {
                work->soundStarted = FALSE;
            } else {
                work->soundState = MUSICAL_COMM_SOUND_SEND_CHUNK;
            }
        }
        break;
    }
}

static BOOL MusicalComm_SendSoundChunk(MusicalCommFunctionWork *work, u8 chunk) {
    u8 *data = (u8 *)work->ov210->soundData + chunk * MUSICAL_COMM_SOUND_CHUNK_SIZE;
    u16 size = MUSICAL_COMM_SOUND_CHUNK_SIZE;

    if ((chunk + 1) * MUSICAL_COMM_SOUND_CHUNK_SIZE > work->ov210->soundDataSize) {
        size = work->ov210->soundDataSize % MUSICAL_COMM_SOUND_CHUNK_SIZE;
    }
    return GFL_NetSendCommandToMachine(NetHandle_Get(0xff), 0xff, MUSICAL_COMM_COMMAND_SOUND_DATA, size, data, 0, TRUE,
                                       TRUE);
}

static void MusicalComm_RecvSoundChunk(int netId, int size, const void *data, void *work, NetHandle *handle) {
    MusicalCommFunctionWork *comm = work;

    comm->soundChunk++;
    comm->soundChunkSent = FALSE;
    if (comm->soundChunk * MUSICAL_COMM_SOUND_CHUNK_SIZE >= comm->ov210->soundDataSize) {
        u32 *sizes = comm->ov210->soundData;

        // The three sizes, then the three parts
        comm->ov210->sound[0] = sizes + 3;
        comm->ov210->sound[1] = (void *)((u32)(comm->ov210->soundData + 3) + sizes[0]);
        comm->ov210->sound[2] = (void *)((u32)(comm->ov210->soundData + 3) + sizes[0] + sizes[1]);
    }
}

static void *MusicalComm_GetSoundBuffer(int netId, void *work, int size) {
    MusicalCommFunctionWork *comm = work;

    return (u8 *)comm->ov210->soundData + comm->soundChunk * MUSICAL_COMM_SOUND_CHUNK_SIZE;
}

BOOL MusicalComm_IsSoundReceived(MusicalCommFunctionWork *comm) {
    if (comm->ov210->soundDataSize / MUSICAL_COMM_SOUND_CHUNK_SIZE < comm->soundChunk) {
        return TRUE;
    }
    return FALSE;
}

static BOOL MusicalComm_SendProgramSize(MusicalCommFunctionWork *work) {
    return MusicalComm_SendMessage(work, MUSICAL_MESSAGE_PROGRAM_SIZE, work->ov210->size[0], 0xff);
}

static BOOL MusicalComm_SendMessageArcSize(MusicalCommFunctionWork *work) {
    return MusicalComm_SendMessage(work, MUSICAL_MESSAGE_MESSAGE_ARC_SIZE, work->ov210->size[1], 0xff);
}

static BOOL MusicalComm_SendScriptSize(MusicalCommFunctionWork *work) {
    return MusicalComm_SendMessage(work, MUSICAL_MESSAGE_SCRIPT_SIZE, work->ov210->size[2], 0xff);
}

static BOOL MusicalComm_SendProgram(MusicalCommFunctionWork *work) {
    NetHandle *handle;

    MusicalComm_CheckData(work->ov210->programData, work->ov210->size[0], 2);
    handle = NetHandle_Get(0xff);
    return GFL_NetSendCommandToMachine(handle, 0xff, MUSICAL_COMM_COMMAND_PROGRAM_DATA, work->ov210->size[0],
                                       work->ov210->programData, 1, FALSE, TRUE);
}

static void MusicalComm_RecvProgram(int netId, int size, const void *data, void *work, NetHandle *handle) {
    MusicalCommFunctionWork *comm = work;

    comm->programReceived = TRUE;
    MusicalComm_CheckData(comm->ov210->programData, comm->ov210->size[0], 0xc);
}

static void *MusicalComm_GetProgramBuffer(int netId, void *work, int size) {
    MusicalCommFunctionWork *comm = work;

    return comm->ov210->programData;
}

static BOOL MusicalComm_SendMessageArc(MusicalCommFunctionWork *work) {
    NetHandle *handle;

    MusicalComm_CheckData(work->ov210->messageArc, work->ov210->size[1], 1);
    handle = NetHandle_Get(0xff);
    return GFL_NetSendCommandToMachine(handle, 0xff, MUSICAL_COMM_COMMAND_MESSAGE_ARC_DATA, work->ov210->size[1],
                                       work->ov210->messageArc, 1, FALSE, TRUE);
}

static void MusicalComm_RecvMessageArc(int netId, int size, const void *data, void *work, NetHandle *handle) {
    MusicalCommFunctionWork *comm = work;

    comm->messageArcReceived = TRUE;
    MusicalComm_CheckData(comm->ov210->messageArc, comm->ov210->size[1], 0xb);
}

static void *MusicalComm_GetMessageArcBuffer(int netId, void *work, int size) {
    MusicalCommFunctionWork *comm = work;

    return comm->ov210->messageArc;
}

static BOOL MusicalComm_SendScript(MusicalCommFunctionWork *work) {
    NetHandle *handle;

    MusicalComm_CheckData(work->ov210->script, work->ov210->size[2], 0);
    handle = NetHandle_Get(0xff);
    return GFL_NetSendCommandToMachine(handle, 0xff, MUSICAL_COMM_COMMAND_SCRIPT_DATA, work->ov210->size[2],
                                       work->ov210->script, 1, FALSE, TRUE);
}

static void MusicalComm_RecvScript(int netId, int size, const void *data, void *work, NetHandle *handle) {
    MusicalCommFunctionWork *comm = work;

    comm->scriptReceived = TRUE;
    MusicalComm_CheckData(comm->ov210->script, comm->ov210->size[2], 0xa);
}

static void *MusicalComm_GetScriptBuffer(int netId, void *work, int size) {
    MusicalCommFunctionWork *comm = work;

    return comm->ov210->script;
}

BOOL MusicalComm_IsProgramReceived(MusicalCommFunctionWork *comm) {
    return comm->programReceived;
}

BOOL MusicalComm_IsScriptReceived(MusicalCommFunctionWork *comm) {
    return comm->scriptReceived;
}

static BOOL MusicalComm_SendPositions(MusicalCommFunctionWork *work) {
    u8 order[MUSICAL_COMM_PLAYER_MAX];
    u32 positions = 0;
    u8 i;
    u8 j;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        order[i] = i;
    }
    for (i = 0; i < 10; i++) {
        for (j = 0; j < MUSICAL_COMM_PLAYER_MAX; j++) {
            u8 other = GFL_RandomMTRange(MUSICAL_COMM_PLAYER_MAX);
            u8 tmp = order[j];

            order[j] = order[other];
            order[other] = tmp;
        }
    }
    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        positions += order[i] << (i * 4);
    }
    return MusicalComm_SendMessage(work, MUSICAL_MESSAGE_POSITIONS, positions, 0xff);
}

BOOL MusicalComm_RequestEquip(MusicalCommFunctionWork *comm, u8 equip) {
    return MusicalComm_SendMessageSelf(comm, MUSICAL_MESSAGE_EQUIP_REQUEST, equip, 0xff);
}

u8 MusicalComm_GetSelfPosition(MusicalCommFunctionWork *comm) {
    return comm->players[GFL_NetGetHandleNetId(NetHandle_GetOwn())].pos;
}

u8 MusicalComm_GetPlayerPosition(MusicalCommFunctionWork *comm, u8 index) {
    return comm->players[index].pos;
}

u16 *MusicalComm_GetPlayerMusicalId(MusicalCommFunctionWork *comm, u8 index) {
    return comm->players[index].musicalId;
}

BOOL MusicalComm_IsParent(MusicalCommFunctionWork *comm) {
    return comm->role;
}

BOOL MusicalComm_AreAllInfoReceived(MusicalCommFunctionWork *comm) {
    return comm->allInfoReceived;
}

BOOL MusicalComm_AreAllPokesReceived(MusicalCommFunctionWork *comm) {
    return comm->allPokesReceived;
}

void MusicalComm_BeginDataTiming(MusicalCommFunctionWork *comm, u32 programPoints, u32 programNpcs) {
    MusicalComm_SendTiming(comm, MUSICAL_COMM_TIMING_DATA);
    comm->state = MUSICAL_COMM_STATE_DATA_TIMING;
    comm->programPoints = programPoints;
    comm->programNpcs = programNpcs;
}

void MusicalComm_BeginProgramTiming(MusicalCommFunctionWork *comm) {
    MusicalComm_SendTiming(comm, MUSICAL_COMM_TIMING_PROGRAM);
    comm->state = MUSICAL_COMM_STATE_PROGRAM_TIMING;
}

void MusicalComm_BeginSendPokemon(MusicalCommFunctionWork *comm, MusicalPokemon *pokemon) {
    comm->state = MUSICAL_COMM_STATE_SEND_POKEMON;
    comm->pokemon = pokemon;
}

u32 MusicalComm_GetProgramPoints(MusicalCommFunctionWork *comm) {
    return comm->programPoints;
}

u32 MusicalComm_GetProgramNpcs(MusicalCommFunctionWork *comm) {
    return comm->programNpcs;
}

u8 MusicalComm_GetPlayerEquip(MusicalCommFunctionWork *comm, u8 index, u8 equip) {
    return comm->players[index].equips[equip];
}

void MusicalComm_SetEquipRequest(MusicalCommFunctionWork *comm, u8 pos, u8 equip) {
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        if (pos == comm->players[i].pos) {
            comm->players[i].equipRequested = TRUE;
            comm->players[i].equipRequest = equip;
        }
    }
}

u8 MusicalComm_GetEquipUsed(MusicalCommFunctionWork *comm, u8 pos) {
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        if (pos == comm->players[i].pos) {
            return comm->players[i].equipUsed;
        }
    }
    return MUSICAL_COMM_EQUIP_NONE;
}

void MusicalComm_ClearEquipUsed(MusicalCommFunctionWork *comm, u8 pos) {
    u8 i;

    for (i = 0; i < MUSICAL_COMM_PLAYER_MAX; i++) {
        if (pos == comm->players[i].pos) {
            comm->players[i].equipUsed = MUSICAL_COMM_EQUIP_NONE;
        }
    }
}

u8 MusicalComm_GetLimelightPosition(MusicalCommFunctionWork *comm) {
    if (comm->limelightPosition < MUSICAL_COMM_PLAYER_MAX) {
        return comm->players[comm->limelightPosition].pos;
    }
    return MUSICAL_COMM_PLAYER_MAX;
}

void MusicalComm_ClearLimelightPosition(MusicalCommFunctionWork *comm) {
    comm->limelightPosition = MUSICAL_COMM_PLAYER_MAX;
}

void MusicalComm_QueueEquipResult(MusicalCommFunctionWork *comm, u8 pos, u8 equip, u32 result) {
    u8 i;

    for (i = 0; i < MUSICAL_COMM_EQUIP_QUEUE_MAX; i++) {
        if (comm->equipQueue[i] == MUSICAL_COMM_EQUIP_QUEUE_EMPTY) {
            comm->equipQueue[i] = (result << 16) + (pos << 8) + equip;
            comm->equipQueued = TRUE;
            return;
        }
    }
}

const GFLNetInitData *MusicalComm_GetNetInitData(GameData *gameData) {
    return &sMusicalCommInitData;
}

static void MusicalComm_CheckData(void *data, u32 size, u32 kind) {
}
