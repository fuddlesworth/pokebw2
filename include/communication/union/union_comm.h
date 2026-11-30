#ifndef POKEBW2_COMMUNICATION_UNION_UNION_COMM_H
#define POKEBW2_COMMUNICATION_UNION_UNION_COMM_H

#include "types.h"
#include "app/trainer_card/trainer_card_system.h"
#include "dwc/dwc.h"
#include "field/map/map.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_regulation.h"
#include "struct_decls.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/player/player_my_status.h"

// union_comm.c, overlay 28, which the ROM names: the Union Room's system work, its GameCommSystem callbacks for
// GAME_COMM_NO_UNION (see game_comm.c), its beacon and the players it has met. The field side is union_main.c, and
// the Union Room's menus are in overlay 34. Field names marked unk are used by overlays not decompiled yet

// What UnionMain_Boot boots the communication with
struct UnionBootParam {
    PlayerInfo *playerInfo;
    GameCommSystem *comm;
    GameData *gameData;
    GameSystem *gsys;
};

// A player met, in a group's list and in the beacon
typedef struct {
    u8 mac[6];
    u8 look; // PlayerInfo_GetUnionView's appearance
    u8 gender : 1;
    u8 used : 1;
} UnionMember;

#define UNION_MEMBER_MAX 5

// All the players of a list at once, to copy it
typedef struct {
    UnionMember list[UNION_MEMBER_MAX];
} UnionMemberList;

// The beacon this machine sends
typedef struct {
    u8 mac[6]; // its own, or the parent's when a child
    u8 memberCount : 3;
    u8 entryClosed : 1;
    u8 look : 4;
    u8 state : 3;
    u8 gender : 1;
    u8 valid : 1;
    u8 wantedKind : 3; // UNION_WANT_*
    u8 version;
    u8 language;
    u8 step; // the machine's UNION_STEP_*
    u8 activity;
    u16 name[8];
    u16 look2[4];
    u16 counter;
    u8 country;
    u8 province;
    union {
        UnionMember members[UNION_MEMBER_MAX];
        UnionMemberList memberList;
    };
    // The friend data token of the player, for the Union Room
    DWCFriendData friendToken;
    u32 trainerId;
    u8 unk60[4];
} UnionBeacon;

// The field actor of one member of a heard beacon, which overlay 34 runs. Its actor ID is the entry's index << 8 | the
// member + 0x20
typedef struct {
    struct UnionBeaconEntry *entry;
    u8 look;
    u8 gender;
    u8 member; // in entry->beacon.members
    u8 used;
    u8 step; // UNION_ACTOR_STEP_*
    u8 nextStep;
    u8 phase; // UNION_PHASE_*
    u8 seq;
} UnionActorSlot;

#define UNION_ACTOR_MAX 50

// A beacon heard from another machine
typedef struct UnionBeaconEntry {
    UnionBeacon beacon;
    u8 mac[6];
    u8 status; // 1 when new, 2 when heard again
    u8 index;
    u16 timeout; // frames until it is forgotten, reset on each beacon
    UnionActorSlot *actor[UNION_MEMBER_MAX];
    u8 unk84[8];
} UnionBeaconEntry;

// The players this machine is grouped with
enum {
    UNION_GROUP_STEP_SEND_DONE = 0,
    UNION_GROUP_STEP_WAIT_DONE = 1,
    UNION_GROUP_STEP_STOP_LINK = 2,
};

struct UnionGroup {
    // The player spoken to, the one asked to connect, the one who answered, and the parent joined (the name of the
    // third is the ROM's)
    UnionBeaconEntry *target;
    UnionBeaconEntry *asked;
    UnionBeaconEntry *answer_pc;
    UnionBeaconEntry *parent;
    // The MAC of the machine that connected to the asking one, with 1 after it once it arrived
    u8 connectedMac[8];
    u8 unk18;
    // The UNION_ACTIVITY_* the parent chose (0 to leave, 0xff until it arrives), and the child's answer to it
    u8 chosenActivity;
    u8 activityReply;
    u8 unk1B;
    union {
        UnionMember members[UNION_MEMBER_MAX];
        UnionMemberList memberList;
    };
    u16 targetActorId; // the actor of the player spoken to
    // Set while joining a recruit, whose machines only match the beacons of the same activity, and once joined
    u8 sameActivityOnly : 1;
    u8 joinedRecruit : 1;
    u8 connectReply : 2; // the asking machine's answer to the one that connected: 1 accepted, 2 refused
    u8 unk464 : 4;
    u8 infoReceivedMask; // the machines whose PlayerInfo arrived, a bit per net ID
    u8 talkCount;        // the parent greets the child the first time only
    u8 recvFlag;
    u8 doneMask; // a bit per net ID
    u8 step : 7;
    u8 active : 1;
    u8 joinAvenueReceived; // the other's Join Avenue person arrived
};

// This machine's state, which its beacon is built from
typedef struct {
    u8 activity;
    u8 step;       // UNION_STEP_*, which the beacon sends
    u8 wantedKind; // UNION_WANT_*: picked on the touch screen, which marks the players who want the same
    u16 look[4];
    u16 counter;
    u8 changed;
    u8 state;
    u8 unk10[4];
    UnionGroup mycomm; // the ROM's name
    u8 ruleSelect[4];  // the battle format, two options and the menu kind
    s32 partyCheck;    // the regulation's checks of the party and of the Battle Box
    s32 boxCheck;
    s16 wait; // frames
    s16 result;
    u8 previousStep;
    u8 nextStep;
    u8 phase; // of the step, UNION_PHASE_*
    u8 seq;
    u8 mac78[6]; // the player to show the focus effect on
} UnionSelf;

// The phases of a step, each run by its function of the step's row
enum {
    UNION_PHASE_BEGIN,
    UNION_PHASE_RUN,
    UNION_PHASE_END,
};

// What the player wants to do, picked with an icon of the touch screen. UnionEffect_GetKindStep gives a beacon's
// activity in the same values
enum {
    UNION_WANT_NONE,
    UNION_WANT_BATTLE,
    UNION_WANT_TRADE,
    UNION_WANT_3,
    UNION_WANT_DRAW,
    UNION_WANT_SPIN_TRADE,
};

// A step of the system, run by overlay 34
typedef BOOL (*UnionSituFunction)(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);

// A line of the Union Room's chat: what a player said, as the touch screen shows it, in a ring of lines
typedef struct {
    u16 name[8];
    // What the player said, when kind is UNION_CHAT_KIND_SENTENCE
    EasyChatData sentence;
    u16 counter; // of the beacon the line was heard in: a line is new when it changes
    u8 mac[6];   // of the player, who is looked up by it
    u8 gender;
    u8 kind;    // UNION_CHAT_KIND_*
    u8 subKind; // UNION_CHAT_RELATION_*
    u8 unk23;
} UnionVisitor;

// Who the player of a line is to this one: a registered friend, a trainer met before, or neither
enum {
    UNION_CHAT_RELATION_NONE,
    UNION_CHAT_RELATION_FRIEND,
    UNION_CHAT_RELATION_MET,
};

// What a line of the chat says: the player's sentence, or that it entered the Union Room, or what the player wants to
// do
enum {
    UNION_CHAT_KIND_SENTENCE,
    UNION_CHAT_KIND_ENTERED,
    UNION_CHAT_KIND_BATTLE,
    UNION_CHAT_KIND_TRADE,
    UNION_CHAT_KIND_DRAW,
    UNION_CHAT_KIND_SPIN_TRADE,
};

#define UNION_VISITOR_MAX 30

typedef struct {
    UnionVisitor visitors[UNION_VISITOR_MAX];
    // The ring's oldest line and the next one to fill
    u8 oldest;
    u8 next;
    u8 unk43A[2];
    // How many lines were added, the newest line the touch screen shows at its bottom, and the one it showed before
    s32 count;
    int viewEnd;
    s32 drawnEnd;
} UnionVisitorList;

// The line of the ring that the index calls for, or NULL if it is empty
UnionVisitor *UnionChat_GetLine(UnionVisitorList *list, u32 index);

// The command the system is running: a row of union_main.c's sUnionCommands, or UNION_SUBPROC_ID_NULL
typedef struct {
    BOOL active;
    u32 id;
    void *arg;
    u8 step;
} UnionSubproc;

#define UNION_SUBPROC_ID_NULL 0

#define UNION_BEACON_ENTRY_MAX 10

// The game-command bases of Union Room activities
// 21 is never sent
enum {
    UNION_GAME_COMMAND_ROOM = 20,
    UNION_GAME_COMMAND_DRAW = 22,
    UNION_GAME_COMMAND_MULTI = 23,
    UNION_GAME_COMMAND_MULTI_NO_LAUNCHER = 24,
    UNION_GAME_COMMAND_MULTI_FLAT = 25,
    UNION_GAME_COMMAND_MULTI_FLAT_NO_LAUNCHER = 26,
    UNION_GAME_COMMAND_SPIN_TRADE = 27,
};

enum {
    UNION_COMM_STATE_INIT = 1,
    UNION_COMM_STATE_READY = 2,
    UNION_COMM_STATE_SEARCHING = 3,
    UNION_COMM_STATE_EXIT = 4,
    UNION_COMM_STATE_ENDED = 5,
};

enum {
    UNION_LINK_STEP_IDLE = 0,
    UNION_LINK_STEP_SELECT_MODE = 1,
    UNION_LINK_STEP_EXIT = 2,
    UNION_LINK_STEP_WAIT_EXIT = 3,
    UNION_LINK_STEP_INIT = 4,
    UNION_LINK_STEP_WAIT_INIT = 5,
};

enum {
    UNION_LINK_MODE_RESTART = 0,
    UNION_LINK_MODE_STOP = 1,
    UNION_LINK_MODE_START = 2,
};

struct UnionSystem {
    UnionBootParam *param;
    u8 recvBuf[5][0x800]; // a buffer per net ID
    // The names of these six are the ROM's, from overlay 34's asserts
    WordSet *wordset;
    MessageData *msgdata;
    InfoMessageWindow *fieldMessageWindowStream;
    ListMenuUI *fieldMenuFunction;
    ListMenuUI *fieldMenuYesnoFunction;
    InfoMessageWindow *fldmsgwin;
    u32 unk281C;
    StringBuf *messageBuffer; // the message, and with its words set
    StringBuf *formatBuffer;
    u8 messagePrinting;
    u8 beaconReady;
    u8 fieldActive;
    u8 entryReply;      // 1 when this machine's entry request was accepted, 2 when refused
    u8 entryAcceptedTo; // a bit per net ID
    u8 entryRepliedTo;
    u8 greetingRequested; // the touch screen's first icon was touched: starts UNION_STEP_GREETING
    u8 unk282F;
    UnionSelf situ; // the ROM's name for it
    UnionBeacon beacon;
    UnionBeaconEntry found[UNION_BEACON_ENTRY_MAX];
    UnionActorSlot actors[UNION_ACTOR_MAX];
    UnionVisitorList visitorList;
    // What the system allocates as players meet (the names are the ROM's, from its asserts). The trainer cards are sent
    // whole
    struct {
        UnionApp *uniapp;
        Regulation *regulation;
        RegulationPrintMessage
            *rpm; // the regulation's rules printed, from PokemonRegulation_CreatePrintMessage (the name is the ROM's)
        PartySelectList *partySelect;
        PokemonParty *boxParty; // the Battle Box as a party
        TrainerCardParam *cardParam;
        TrainerCardData *my_card;
        TrainerCardData *target_card;
    } alloc;
    JoinAvenuePerson joinPerson;
    UnionSubproc subproc;
    void *commandArg; // what overlay 34 allocates for the command it starts
    UnionColosseum *colosseumSystem;
    u8 commState;
    u8 linkState; // 0 when idle, then the steps of UnionComm_UpdateLink's restart of the communication
    u8 linkMode;
    u8 updateDisabled;
    // Set once the player is off the counter's spot, so that stepping on it again starts UNION_STEP_COUNTER
    u32 counterArmed;
    u32 atCounter; // set by UNION_STEP_COUNTER: the field then asks the communication to end
    // Set once UnionComm_Exit starts
    u32 exiting;
};

// Allocates the system for the boot parameters
UnionSystem *UnionComm_Create(UnionBootParam *param);

// The GameCommSystem callbacks for GAME_COMM_NO_UNION
void *UnionComm_Init(u32 *seq, void *param);
BOOL UnionComm_InitWait(u32 *seq, void *param, void *work);
// Called once the communication is up, and once it has ended
void UnionComm_OnNetReady(void *work);
BOOL UnionComm_Exit(u32 *seq, void *param, void *work);
BOOL UnionComm_ExitWait(u32 *seq, void *param, void *work);
void UnionComm_Main(u32 *seq, void *param, void *work);

// Asks for the communication to restart in a mode, and whether it was asked to
void UnionComm_RequestLink0(UnionSystem *sys);
void UnionComm_RequestLink1(UnionSystem *sys);
void UnionComm_RequestLink2(UnionSystem *sys);
BOOL UnionComm_IsLinkRequested(UnionSystem *sys);
void UnionComm_ActivateGroup(UnionSystem *sys);
// Clears the beacons found, and frees what the system holds
void UnionComm_ClearBeacons(UnionSystem *sys);
void UnionComm_FreeResources(UnionSystem *sys);
// The parts of this machine's state that UnionComm_SetSelf sets: the group's targets, and the activity
enum {
    UNION_SELF_TARGET,
    UNION_SELF_ASKED,
    UNION_SELF_ANSWER,
    UNION_SELF_PARENT,
    UNION_SELF_ACTIVITY,
};

// Sets a part of this machine's state, UNION_SELF_*
void UnionComm_SetSelf(UnionSystem *sys, u32 which, u32 value);
// Resets a group, with this machine as its first member
void UnionGroup_ResetTargets(UnionGroup *group);
void UnionGroup_Init(UnionSystem *sys, UnionGroup *group);
// Adds a player to the group's list, and removes one; the entry forms take the player from a beacon heard
int UnionGroup_AddMember(UnionGroup *group, const u8 *mac, u8 look, u8 gender);
void UnionGroup_AddBeaconMember(UnionGroup *group, const UnionBeaconEntry *entry);
void UnionGroup_RemoveMember(UnionGroup *group, const u8 *mac);
void UnionGroup_RemoveBeaconMember(UnionGroup *group, const UnionBeaconEntry *entry);
// Sets this machine's look, and its state; both make the beacon change
void UnionComm_SetLook(UnionSystem *sys, const u16 *look);
void UnionComm_SetState(UnionSystem *sys, u8 state);
// Sets the net game command base for an activity
void UnionComm_SetCommandBase(u32 activity);

#endif // POKEBW2_COMMUNICATION_UNION_UNION_COMM_H
