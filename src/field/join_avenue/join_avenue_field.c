// The ROM names this file resort_field.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/script_text_banks.h"
#include "field/actor/actor.h"
#include "field/camera/camera.h"
#include "field/join_avenue/join_avenue.h"
#include "field/map/map.h"
#include "field/map/map_expansion_obj.h"
#include "field/menu/menu_message_bg.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_binary.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/join_avenue/join_avenue_layout.h"
#include "system/join_avenue/join_avenue_work.h"
#include "system/net/net_game_beacon.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_save_control.h"

// The sources of text displayed in a balloon
enum {
    JOIN_AVENUE_BUBBLE_GREETING = 0,
    JOIN_AVENUE_BUBBLE_MESSAGE1 = 1,
    JOIN_AVENUE_BUBBLE_MESSAGE2 = 2,
    JOIN_AVENUE_BUBBLE_MESSAGE1_ALT = 3,
    JOIN_AVENUE_BUBBLE_PLAYER_MESSAGE1 = 4,
    JOIN_AVENUE_BUBBLE_PLAYER_MESSAGE2 = 5,
    JOIN_AVENUE_BUBBLE_TITLE = 6,
    JOIN_AVENUE_BUBBLE_FIXED_MESSAGE = 7,
};

// The function-table indices of sWalkerStates
enum {
    JOIN_AVENUE_WALKER_CHECK_STEPS = 0,
    JOIN_AVENUE_WALKER_STEP = 1,
    JOIN_AVENUE_WALKER_WAIT_STEP = 2,
    JOIN_AVENUE_WALKER_LOOK_AROUND = 3,
    JOIN_AVENUE_WALKER_STOP_AT_SHOP = 4,
};

// The balloon display cycle
enum {
    JOIN_AVENUE_BUBBLES_DELAY = 0,
    JOIN_AVENUE_BUBBLES_SHOW = 1,
    JOIN_AVENUE_BUBBLES_WAIT = 2,
};

// The steps of JoinAvenueWalker_StateStopAtShop
enum {
    JOIN_AVENUE_WALKER_STOP_FACE_SHOP,
    JOIN_AVENUE_WALKER_STOP_WAIT_TURN,
    JOIN_AVENUE_WALKER_STOP_START_ACTION,
    JOIN_AVENUE_WALKER_STOP_WAIT_ACTION,
};

// The steps of JoinAvenueWalker_StateLookAround
enum {
    JOIN_AVENUE_WALKER_LOOK_TURN,
    JOIN_AVENUE_WALKER_LOOK_WAIT_TURN,
    JOIN_AVENUE_WALKER_LOOK_PAUSE,
    JOIN_AVENUE_WALKER_LOOK_TURN_BACK,
    JOIN_AVENUE_WALKER_LOOK_WAIT_TURN_BACK,
    JOIN_AVENUE_WALKER_LOOK_PAUSE_BACK,
};

// The steps of JoinAvenueWalker_Update
enum {
    JOIN_AVENUE_WALKER_SHOP_ACTION_START,
    JOIN_AVENUE_WALKER_SHOP_ACTION_WAIT,
};

// The gimmick of the avenue's main zone, made of the objects below, and of its other zone, which has only its people
// and NPCs

#define JOIN_AVENUE_WALKER_GROUPS 6
#define JOIN_AVENUE_WALKER_GROUP_SIZE 5
#define JOIN_AVENUE_WALKERS 30
#define JOIN_AVENUE_WALKER_STOPS 8
#define JOIN_AVENUE_BUBBLES 16

typedef struct JoinAvenueWalker JoinAvenueWalker;

// Calls the callback of a watch on the people of the lists and the entries
typedef BOOL (*JoinAvenueWatchCallback)(void *context, void *person, u32 storageType, u32 event);

typedef struct {
    JoinAvenuePersonList *list;
    JoinAvenuePersonList *list2;
    JoinAvenueEntryList *entries;
    void *context;
    JoinAvenueWatchCallback callback;
    u32 interval;
} JoinAvenueWatchSetup;

// Every interval frames, calls the callback with event 2 for each person of the lists whose param 28 is set, and puts
// the param back if the callback returns FALSE; when changed, calls it with event 1 for each entry
typedef struct {
    JoinAvenueWatchSetup setup;
    JoinAvenuePersonList *list;
    JoinAvenuePersonList *list2;
    JoinAvenueEntryList *entries;
    u32 timer;
    BOOL changed;
} JoinAvenueWatch;

// A person who walks up or down the avenue, stopping at the shops of its kind
struct JoinAvenueWalker {
    u32 magic;
    BOOL active;
    JoinAvenueFieldPerson *person;
    u16 actionCommand;
    u16 dir;
    u16 state;
    s16 steps;
    u8 shopActionActive;
    u8 shopActionDone;
    u16 objCodeChanged;
    void (*start)(JoinAvenueWalker *walker);
    void (*update)(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player);
    s16 waitTimer;
    s16 waitTime;
    s16 lookCount;
    s16 nextLookSteps;
    s16 lookInterval;
    u8 lookState;
    u8 lookDirection;
    u16 stopZ[JOIN_AVENUE_WALKER_STOPS];
    u16 stopActionCommand[JOIN_AVENUE_WALKER_STOPS];
    u16 stopState;
    u16 stopCount;
    u16 stop;
    u32 shopActionState;
};

// The walkers that leave from a place at x, one at a time
typedef struct {
    JoinAvenueWalker *walkers[JOIN_AVENUE_WALKER_GROUP_SIZE];
    u16 unk14;
    u16 next;
    s16 timer;
    u16 count;
    u16 dir;
    u16 x;
} JoinAvenueWalkerGroup;

typedef struct {
    JoinAvenueWalkerGroup groups[JOIN_AVENUE_WALKER_GROUPS];
    JoinAvenueWalker walkers[JOIN_AVENUE_WALKERS];
    FieldPlayer *player;
    MMSystem *mmSystem;
    JoinAvenueShopData *shops;
    JoinAvenueBinary *positionOffsets;
    JoinAvenueOccupants *occupants;
} JoinAvenueWalkers;

typedef struct {
    JoinAvenuePeople *people;
    JoinAvenueWalkers *walkers;
    JoinAvenueWatch *watch;
    JoinAvenueSystem *sys;
} JoinAvenueFieldPeople;

// A balloon of the field's message BG, shown for 60 frames
typedef struct {
    StringBuf *stringBuffer;
    u16 active;
    u16 unk6;
    u16 index;
    s16 timer;
} JoinAvenueBubble;

// Shows the people's names and greetings in balloons now and then
typedef struct {
    BOOL active;
    BOOL enabled;
    s16 timer;
    s16 interval;
    s16 delay;
    s16 delayTime;
    u32 messageKind;
    u16 shown;
    u16 count;
    u16 bubbleIndexes[3];
    u16 state;
    FieldMessageBG *messageBGSystem;
    JoinAvenuePersonData **datas;
    JoinAvenueInfo *info;
    JoinAvenueOccupants *occupants;
    u32 unk30;
    JoinAvenueBubble bubbles[JOIN_AVENUE_BUBBLES];
    BOOL mode;
    MessageData *messageData;
} JoinAvenueBubbles;

// An animation of the scene: started, updated until it returns TRUE, and ended
typedef struct JoinAvenueFieldScene JoinAvenueFieldScene;

typedef struct {
    void (*start)(JoinAvenueFieldScene *scene);
    BOOL (*update)(JoinAvenueFieldScene *scene);
    void (*end)(JoinAvenueFieldScene *scene);
} JoinAvenueSceneAnim;

struct JoinAvenueFieldScene {
    FieldExpObjSystem *expObj;
    FieldCamera *camera;
    const JoinAvenueSceneAnim *anims[2];
};

// The gimmick's work in the main zone
typedef struct {
    JoinAvenueFieldPeople *people;
    JoinAvenueNPC *npc;
    JoinAvenueSystem *sys;
    JoinAvenueBubbles *bubbles;
    JoinAvenueFieldScene *scene;
} JoinAvenueFieldWork;

// And in the other zone
typedef struct {
    JoinAvenuePeople *people;
    JoinAvenueSystem *sys;
    JoinAvenueNPC *npc;
} JoinAvenueFieldWork0;

// The walkers' places, by the kind and index of the data
typedef struct {
    u32 kind;
    u16 index;
    u16 group;
    u32 slot;
} JoinAvenueWalkerPlace;

static JoinAvenueWatch *JoinAvenueWatch_Create(HeapID heapId, const JoinAvenueWatchSetup *setup);
static void JoinAvenueWatch_Free(JoinAvenueWatch *watch);
static void JoinAvenueWatch_Update(JoinAvenueWatch *watch);
static void JoinAvenueWatch_SetCallback(JoinAvenueWatch *watch, JoinAvenueWatchCallback callback);
static void JoinAvenueWatch_MarkChanged(JoinAvenueWatch *watch);
static void JoinAvenueWatch_CheckLists(JoinAvenueWatch *watch);
static void JoinAvenueWatch_CheckEntries(JoinAvenueWatch *watch);
static JoinAvenueWalkers *JoinAvenueWalkers_Create(HeapID heapId, MMSystem *mmSystem, FieldPlayer *player,
                                                   JoinAvenueShopData *shops, JoinAvenueBinary *positionOffsets,
                                                   JoinAvenueOccupants *occupants);
static void JoinAvenueWalkers_Free(JoinAvenueWalkers *walkers);
static void JoinAvenueWalkers_Update(JoinAvenueWalkers *walkers, Field *field);
static void JoinAvenueWalkers_Place(JoinAvenueWalkers *walkers, u32 mode);
static void JoinAvenueWalkers_Add(JoinAvenueWalkers *walkers, JoinAvenueFieldPerson *person);
static void JoinAvenueWalkers_Remove(JoinAvenueWalkers *walkers, JoinAvenueFieldPerson *person);
static void JoinAvenueWalkers_MarkObjCodeChanged(JoinAvenueWalkers *walkers, JoinAvenueFieldPerson *person);
static void JoinAvenueField_SetActorPosition(FieldActor *actor, u16 x, u16 z);
static JoinAvenueWalker *JoinAvenueWalkers_Find(JoinAvenueWalkers *walkers, JoinAvenueFieldPerson *person);
static void JoinAvenueWalker_Init(JoinAvenueWalker *walker, HeapID heapId);
static void JoinAvenueWalker_Release(JoinAvenueWalker *walker);
static void JoinAvenueWalker_Update(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player);
static void JoinAvenueWalker_Assign(JoinAvenueWalker *walker, JoinAvenueFieldPerson *person, JoinAvenueShopData *shops,
                                    JoinAvenueBinary *positionOffsets, JoinAvenueOccupants *occupants);
static void JoinAvenueWalker_Clear(JoinAvenueWalker *walker);
static BOOL JoinAvenueWalker_IsPerson(const JoinAvenueWalker *walker, JoinAvenueFieldPerson *person);
static BOOL JoinAvenueWalker_IsAssigned(const JoinAvenueWalker *walker);
static void JoinAvenueWalker_Start(JoinAvenueWalker *walker, u16 actionCommand, u16 dir, u16 x);
static void JoinAvenueWalker_StartAt(JoinAvenueWalker *walker, u16 actionCommand, u16 dir, u16 x, u16 z);
static BOOL JoinAvenueWalker_IsIdle(JoinAvenueWalker *walker);
static BOOL JoinAvenueWalker_IsAtOrigin(JoinAvenueWalker *walker);
static void JoinAvenueWalker_MarkObjCodeChanged(JoinAvenueWalker *walker);
static BOOL JoinAvenueWalker_IsFast(JoinAvenueWalker *walker);
static BOOL JoinAvenueWalker_IsBlocked(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player, u32 a3,
                                       u32 a4);
static void JoinAvenueWalker_SetupWalk(JoinAvenueWalker *walker);
static BOOL JoinAvenueWalker_StateCheckSteps(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player);
static BOOL JoinAvenueWalker_StateStep(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player);
static BOOL JoinAvenueWalker_StateWaitStep(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player);
static BOOL JoinAvenueWalker_StateLookAround(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player);
static BOOL JoinAvenueWalker_StateStopAtShop(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player);
static void JoinAvenueWalker_RunStates(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player);
static void JoinAvenueWalker_FindStops(JoinAvenueWalker *walker, JoinAvenueShopData *shops,
                                       JoinAvenueBinary *positionOffsets, JoinAvenueOccupants *occupants);
static BOOL JoinAvenueWalker_CheckStop(JoinAvenueWalker *walker, FieldPlayer *player);
static void JoinAvenueWalkerMove_Init(FieldActor *actor);
static void JoinAvenueWalkerMove_Update(FieldActor *actor);
static void JoinAvenueWalkerMove_Delete(FieldActor *actor);
static void JoinAvenueWalkerMove_Return(FieldActor *actor);
static void JoinAvenueWalkerGroup_Init(JoinAvenueWalkerGroup *group, u16 x, u16 dir, HeapID heapId);
static void JoinAvenueWalkerGroup_Clear(JoinAvenueWalkerGroup *group);
static void JoinAvenueWalkerGroup_Update(JoinAvenueWalkerGroup *group, FieldPlayer *player);
static void JoinAvenueWalkerGroup_Place(JoinAvenueWalkerGroup *group, u32 mode);
static void JoinAvenueWalkerGroup_Add(JoinAvenueWalkerGroup *group, u16 slot, JoinAvenueWalker *walker);
static void JoinAvenueWalkerGroup_Remove(JoinAvenueWalkerGroup *group, u16 slot);
static BOOL JoinAvenueField_GetWalkerPlace(JoinAvenueFieldPerson *person, u16 *group, u16 *slot);
static JoinAvenueBubbles *JoinAvenueBubbles_Create(HeapID heapId, FieldMessageBG *messageBGSystem,
                                                   JoinAvenuePersonData **datas, JoinAvenueInfo *info,
                                                   JoinAvenueOccupants *occupants, BOOL enabled);
static void JoinAvenueBubbles_Free(JoinAvenueBubbles *bubbles);
static void JoinAvenueBubbles_Update(JoinAvenueBubbles *bubbles, Field *field);
static void JoinAvenueBubbles_HideAll(JoinAvenueBubbles *bubbles);
static void JoinAvenueBubbles_Enable(JoinAvenueBubbles *bubbles);
static void JoinAvenueBubbles_SetEventMode(JoinAvenueBubbles *bubbles);
static void JoinAvenueBubbles_SetActive(JoinAvenueBubbles *bubbles, BOOL start);
static void JoinAvenueBubbles_UpdateInterval(JoinAvenueBubbles *bubbles);
static JoinAvenuePersonData *JoinAvenueBubbles_PickData(JoinAvenueBubbles *bubbles);
static void JoinAvenueBubble_Init(JoinAvenueBubble *bubble, u16 index, HeapID heapId);
static void JoinAvenueBubble_Free(JoinAvenueBubble *bubble);
static void JoinAvenueBubble_Update(JoinAvenueBubble *bubble, FieldMessageBG *messageBGSystem);
static BOOL JoinAvenueBubble_Overlaps(u16 a, u16 b, BOOL mode);
static void JoinAvenueBubble_Show(JoinAvenueBubble *bubble, FieldMessageBG *messageBGSystem, JoinAvenuePersonData *data,
                                  JoinAvenueInfo *info, JoinAvenueOccupants *occupants, MessageData *messageData,
                                  u32 kind, BOOL mode);
static void JoinAvenueBubble_Hide(JoinAvenueBubble *bubble, FieldMessageBG *messageBGSystem);
static void JoinAvenueBubble_Reset(JoinAvenueBubble *bubble);
static BOOL JoinAvenueBubble_IsDone(JoinAvenueBubble *bubble);
static JoinAvenueFieldPeople *JoinAvenueFieldPeople_Create(HeapID heapId, JoinAvenueSystem *sys, MMSystem *mmSystem,
                                                           FieldPlayer *player, BOOL flag, u32 mapChangeFlag);
static void JoinAvenueFieldPeople_CreatePeople(JoinAvenueFieldPeople *people, BOOL flag, u32 mapChangeFlag);
static void JoinAvenueFieldPeople_Free(JoinAvenueFieldPeople *people);
static void JoinAvenueFieldPeople_Update(JoinAvenueFieldPeople *people, Field *field);
static void JoinAvenueFieldPeople_UseNormalWatch(JoinAvenueFieldPeople *people);
static JoinAvenuePeople *JoinAvenueFieldPeople_GetPeople(JoinAvenueFieldPeople *people);
static void JoinAvenueFieldPeople_RemoveWalker(JoinAvenueFieldPeople *people, JoinAvenueFieldPerson *person);
static JoinAvenueWalkers *JoinAvenueFieldPeople_GetWalkers(JoinAvenueFieldPeople *people);
static void JoinAvenueFieldPeople_PlaceAtShops(JoinAvenueFieldPeople *people, JoinAvenueSystem *sys,
                                               JoinAvenueNPC *npc);
static void JoinAvenueFieldPeople_MarkChanged(JoinAvenueFieldPeople *people);
static BOOL JoinAvenueFieldPeople_WatchCallback(void *context, void *person, u32 storageType, u32 event);
static BOOL JoinAvenueFieldPeople_WatchCallbackFiltered(void *context, void *person, u32 storageType, u32 event);
static JoinAvenueFieldScene *JoinAvenueFieldScene_Create(HeapID heapId, FieldExpObjSystem *expObj, FieldCamera *camera);
static void JoinAvenueFieldScene_Free(JoinAvenueFieldScene *scene);
static void JoinAvenueFieldScene_Update(JoinAvenueFieldScene *scene);
static void JoinAvenueFieldScene_StartAnim(JoinAvenueFieldScene *scene, u32 index);
static BOOL JoinAvenueFieldScene_IsAnimDone(JoinAvenueFieldScene *scene, u32 index);
static void JoinAvenueFieldScene_EndAnim(JoinAvenueFieldScene *scene, u32 index);
static void JoinAvenueSceneAnim0_Start(JoinAvenueFieldScene *scene);
static BOOL JoinAvenueSceneAnim0_Update(JoinAvenueFieldScene *scene);
static void JoinAvenueSceneAnim0_End(JoinAvenueFieldScene *scene);
static void JoinAvenueSceneAnim1_Start(JoinAvenueFieldScene *scene);
static BOOL JoinAvenueSceneAnim1_Update(JoinAvenueFieldScene *scene);
static void JoinAvenueSceneAnim1_End(JoinAvenueFieldScene *scene);
static void JoinAvenueField_AddInitialEntries(JoinAvenueSystem *sys, GameData *gameData, HeapID heapId);
static void JoinAvenueField_AddSpecialEntry(JoinAvenueSystem *sys, GameData *gameData, HeapID heapId);

// Not referenced, as reading it is folded: the angle of the scene's second animation
const u32 JOIN_AVENUE_FIELD_SCENE_ANGLE = 0xdd00;
static const u32 sWalkerOccupantKinds[] = { JOIN_AVENUE_DATA_OCCUPANT };
static const u8 sCountByRank[] = { 1, 2, 3, 4, 5 };
static const u8 sInitialEntriesByStars[] = { 0, 1, 2, 3, 4, 5 };
static const G3DSceneAnimationSetup sSceneAnimations1[] = { { 4, 0 }, { 5, 0 } };
static const G3DSceneAnimationSetup sSceneAnimations0[] = { { 1, 0 }, { 2, 0 } };
static const u8 sCountByBadges[] = { 0, 1, 1, 1, 1, 2, 2, 2, 2 };
static const u16 sGroupXs[JOIN_AVENUE_WALKER_GROUPS] = { 12, 13, 14, 16, 17, 18 };
static const u16 sGroupDirs[JOIN_AVENUE_WALKER_GROUPS] = { 0, 1, 0, 1, 0, 1 };
// clang-format off
static const JoinAvenueWalkerPlace sWalkerPlaces[] = {
    {JOIN_AVENUE_DATA_LIST, 0, 0, 0}, {JOIN_AVENUE_DATA_LIST, 1, 1, 0}, {JOIN_AVENUE_DATA_LIST, 2, 2, 0}, {JOIN_AVENUE_DATA_LIST, 3, 3, 0}, {JOIN_AVENUE_DATA_LIST, 4, 4, 0}, {JOIN_AVENUE_DATA_LIST, 5, 5, 0}, {JOIN_AVENUE_DATA_LIST, 6, 0, 1},
    {JOIN_AVENUE_DATA_LIST, 7, 1, 1}, {JOIN_AVENUE_DATA_LIST2, 0, 2, 1}, {JOIN_AVENUE_DATA_LIST2, 1, 3, 1}, {JOIN_AVENUE_DATA_LIST2, 2, 4, 1}, {JOIN_AVENUE_DATA_LIST2, 3, 5, 1}, {JOIN_AVENUE_DATA_LIST2, 4, 0, 2}, {JOIN_AVENUE_DATA_LIST2, 5, 1, 2},
    {JOIN_AVENUE_DATA_LIST2, 6, 2, 2}, {JOIN_AVENUE_DATA_LIST2, 7, 3, 2}, {JOIN_AVENUE_DATA_ENTRY, 0, 4, 2}, {JOIN_AVENUE_DATA_ENTRY, 1, 5, 2}, {JOIN_AVENUE_DATA_ENTRY, 2, 0, 3}, {JOIN_AVENUE_DATA_ENTRY, 3, 1, 3}, {JOIN_AVENUE_DATA_ENTRY, 4, 2, 3},
    {JOIN_AVENUE_DATA_ENTRY, 5, 3, 3}, {JOIN_AVENUE_DATA_ENTRY, 6, 4, 3}, {JOIN_AVENUE_DATA_ENTRY, 7, 5, 3}, {JOIN_AVENUE_DATA_ENTRY, 8, 0, 4}, {JOIN_AVENUE_DATA_ENTRY, 9, 1, 4}, {JOIN_AVENUE_DATA_ENTRY, 10, 2, 4}, {JOIN_AVENUE_DATA_ENTRY, 11, 3, 4},
};

// clang-format on
static const u8 sBubbleYs[JOIN_AVENUE_BUBBLES] = { 6, 2, 19, 14, 17, 10, 14, 2, 10, 17, 10, 6, 2, 6, 14, 19 };
static const u8 sBubbleXs1[JOIN_AVENUE_BUBBLES] = { 1, 16, 2, 15, 4, 16, 3, 13, 1, 13, 2, 16, 3, 15, 4, 14 };
static const u8 sBubbleXs0[JOIN_AVENUE_BUBBLES] = { 1, 18, 2, 16, 4, 18, 3, 15, 1, 15, 2, 18, 3, 17, 4, 16 };
static const u32 sBubbleIntervalKinds[] = { JOIN_AVENUE_DATA_OCCUPANT, JOIN_AVENUE_DATA_LIST, JOIN_AVENUE_DATA_LIST2,
                                            JOIN_AVENUE_DATA_ENTRY };
static const u32 sBubbleKinds[] = { JOIN_AVENUE_DATA_OCCUPANT, JOIN_AVENUE_DATA_LIST, JOIN_AVENUE_DATA_LIST2,
                                    JOIN_AVENUE_DATA_ENTRY };
static BOOL (*const sWalkerStates[])(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player) = {
    JoinAvenueWalker_StateCheckSteps, JoinAvenueWalker_StateStep,       JoinAvenueWalker_StateWaitStep,
    JoinAvenueWalker_StateLookAround, JoinAvenueWalker_StateStopAtShop,
};
static const FieldActorMoveCode sWalkerMoveCode = {
    MOVE_CODE_NONE,
    JoinAvenueWalkerMove_Init,
    JoinAvenueWalkerMove_Update,
    JoinAvenueWalkerMove_Delete,
    JoinAvenueWalkerMove_Return,
};
static const JoinAvenueSceneAnim sSceneAnims[] = {
    { JoinAvenueSceneAnim0_Start, JoinAvenueSceneAnim0_Update, JoinAvenueSceneAnim0_End },
    { JoinAvenueSceneAnim1_Start, JoinAvenueSceneAnim1_Update, JoinAvenueSceneAnim1_End },
};
static const G3DSceneActorSetup sSceneActors[] = {
    { 0, 0, 0, 0, sSceneAnimations0, 2 },
    { 3, 0, 3, 0, sSceneAnimations1, 2 },
};
static const G3DSceneResourceSetup sSceneResources[] = {
    { ARCID_RESORT_FIELD, 1, 0 }, { ARCID_RESORT_FIELD, 0, 0 }, { ARCID_RESORT_FIELD, 2, 0 },
    { ARCID_RESORT_FIELD, 4, 0 }, { ARCID_RESORT_FIELD, 3, 0 }, { ARCID_RESORT_FIELD, 5, 0 },
};
static const G3DSceneSetup sScene = { sSceneResources, 6, sSceneActors, 2 };

void JoinAvenueField_Setup(Field *field) {
    HollowRivalSave *block;
    GameData *gameData;
    JoinAvenueWork *joinAvenueWork;
    JoinAvenueFieldWork *work;
    HeapID heapId;
    JoinAvenueSave *joinAvenue;
    JoinAvenuePersonList **list2;
    JoinAvenueSystemSetup systemSetup;
    BOOL flag;
    u32 mapChangeFlag;
    MMSystem *mmSystem;
    JoinAvenueNPCSetup npcSetup;
    FieldMessageBG *messageBGSystem;
    JoinAvenuePersonData **datas;
    JoinAvenueInfo *info;
    JoinAvenueOccupants *occupants;
    FieldExpObjSystem *expObj;
    BOOL bubblesEnabled;
    u32 i;
    JoinAvenueEntryList *entries;

    heapId = Field_GetHeapID(field);
    gameData = GSYS_GetGameData(Field_GetGameSystem(field));
    joinAvenueWork = GameData_GetJoinAvenueWork(gameData);
    work = Field_AllocGimmickWorkBlock(field, 1, heapId, sizeof(JoinAvenueFieldWork));
    bubblesEnabled = TRUE;
    joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(gameData));
    list2 = GameData_GetJoinAvenuePersonListPtr(gameData);
    MI_CpuFill8(&systemSetup, 0, sizeof(JoinAvenueSystemSetup));
    systemSetup.occupants = getAddressOfBeginningOfOccupants(joinAvenue);
    systemSetup.list = JoinAvenue_GetPersonList(joinAvenue);
    systemSetup.list2 = *list2;
    systemSetup.entries = JoinAvenue_GetEntryList(joinAvenue);
    systemSetup.info = JoinAvenue_GetInfo(joinAvenue);
    work->sys = JoinAvenueSystem_Create(&systemSetup, joinAvenueWork, heapId);
    flag = JoinAvenue_GetParam(JoinAvenueSystem_GetInfo(work->sys), JOIN_AVENUE_INFO_UNOPENED, NULL);
    JoinAvenueField_AddSpecialEntry(work->sys, gameData, heapId);
    JoinAvenueField_AddInitialEntries(work->sys, gameData, heapId);
    mapChangeFlag = JoinAvenueWork_Get(joinAvenueWork, 8);
    mmSystem = GameData_GetMMSystem(gameData);
    work->people =
        JoinAvenueFieldPeople_Create(heapId, work->sys, mmSystem, Field_GetPlayer(field), flag, mapChangeFlag);
    JoinAvenueFieldPeople_CreatePeople(work->people, flag, mapChangeFlag);

    MI_CpuFill8(&npcSetup, 0, sizeof(JoinAvenueNPCSetup));
    npcSetup.mmSystem = GameData_GetMMSystem(gameData);
    npcSetup.unk4 = 16;
    npcSetup.info = JoinAvenueSystem_GetInfo(work->sys);
    npcSetup.zone = JoinAvenueLayout_GetZoneIndex(Field_GetPlayerStateZoneID(field));
    npcSetup.table = JoinAvenueSystem_GetShopOpenings(work->sys);
    work->npc = JoinAvenueNPC_Create(&npcSetup, heapId);

    messageBGSystem = Field_GetMessageBGSystem(field);
    datas = JoinAvenueSystem_GetDatas(work->sys);
    info = JoinAvenueSystem_GetInfo(work->sys);
    occupants = JoinAvenueSystem_GetOccupants(work->sys);
    if (flag) {
        bubblesEnabled = FALSE;
    }
    work->bubbles = JoinAvenueBubbles_Create(heapId, messageBGSystem, datas, info, occupants, bubblesEnabled);
    expObj = Field_GetExpObjSystem(field);
    work->scene = JoinAvenueFieldScene_Create(heapId, expObj, Field_GetCameraSystem(field));

    block = getHollow_RivalBlk(GameData_GetSaveControl(gameData));
    entries = JoinAvenueSystem_GetEntries(work->sys);
    for (i = 0; i < JoinAvenueEntryList_GetCount(entries); i++) {
        JoinAvenueEntry *entry = JoinAvenueEntryList_Get(entries, i);
        if (!JoinAvenueEntry_IsEmpty(entry) &&
            (u16)JoinAvenueEntry_GetParam(entry, JOIN_AVENUE_PARAM_TRAINER_TYPE, NULL) == 223) {
            HollowRivalSave_SetValue(block, 2, 15);
            return;
        }
    }
}

void JoinAvenueField_Delete(Field *field) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    JoinAvenueFieldScene_Free(work->scene);
    JoinAvenueBubbles_Free(work->bubbles);
    JoinAvenueNPC_Free(work->npc);
    JoinAvenueFieldPeople_Free(work->people);
    JoinAvenueSystem_Free(work->sys);
    Field_DeleteGimmickWorkBlock(field, 1);
}

void JoinAvenueField_Update(Field *field) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    JoinAvenueFieldPeople_Update(work->people, field);
    JoinAvenueNPC_Update(work->npc, field);
    JoinAvenueBubbles_Update(work->bubbles, field);
    JoinAvenueFieldScene_Update(work->scene);
}

JoinAvenuePeople *JoinAvenueField_GetPeople(Field *field) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    return JoinAvenueFieldPeople_GetPeople(work->people);
}

JoinAvenueNPC *JoinAvenueField_GetNPC(Field *field) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    return work->npc;
}

JoinAvenueSystem *JoinAvenueField_GetSystem(Field *field) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    return work->sys;
}

void JoinAvenueField_RemoveWalker(Field *field, JoinAvenueFieldPerson *person) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    JoinAvenueFieldPeople_RemoveWalker(work->people, person);
}

void JoinAvenueField_StartSceneAnim(Field *field, u32 index) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    JoinAvenueFieldScene_StartAnim(work->scene, index);
}

BOOL JoinAvenueField_IsSceneAnimDone(Field *field, u32 index) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    return JoinAvenueFieldScene_IsAnimDone(work->scene, index);
}

void JoinAvenueField_EndSceneAnim(Field *field, u32 index) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    JoinAvenueFieldScene_EndAnim(work->scene, index);
}

void JoinAvenueField_RefreshPeople(Field *field) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    JoinAvenueFieldPeople_UseNormalWatch(work->people);
    JoinAvenueBubbles_Enable(work->bubbles);
}

void JoinAvenueField_MarkPeopleChanged(Field *field) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    JoinAvenueFieldPeople_MarkChanged(work->people);
}

void JoinAvenueField_EnterEventMode(Field *field) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    JoinAvenueBubbles_SetEventMode(work->bubbles);
    JoinAvenueFieldPeople_PlaceAtShops(work->people, work->sys, work->npc);
}

void JoinAvenueField_SetBubblesActive(Field *field, BOOL start) {
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    JoinAvenueBubbles_SetActive(work->bubbles, start);
}

static JoinAvenueWatch *JoinAvenueWatch_Create(HeapID heapId, const JoinAvenueWatchSetup *setup) {
    JoinAvenueWatch *watch = GFL_HeapAllocate(heapId, sizeof(JoinAvenueWatch), TRUE, "resort_field.c", 659);
    watch->setup = *setup;
    watch->list = setup->list;
    watch->entries = setup->entries;
    watch->list2 = setup->list2;
    GameBeaconSystem_SetAvenuePeople(watch->list2);
    JoinAvenueWatch_MarkChanged(watch);
    return watch;
}

static void JoinAvenueWatch_Free(JoinAvenueWatch *watch) {
    GameBeaconSystem_SetAvenuePeople(NULL);
    GFL_HeapFree(watch);
}

static void JoinAvenueWatch_Update(JoinAvenueWatch *watch) {
    if (watch->timer++ > watch->setup.interval) {
        JoinAvenueWatch_CheckLists(watch);
        JoinAvenueWatch_CheckEntries(watch);
        watch->timer = 0;
    }
}

static void JoinAvenueWatch_SetCallback(JoinAvenueWatch *watch, JoinAvenueWatchCallback callback) {
    watch->setup.callback = callback;
}

static void JoinAvenueWatch_MarkChanged(JoinAvenueWatch *watch) {
    watch->changed = TRUE;
}

static void JoinAvenueWatch_CheckLists(JoinAvenueWatch *watch) {
    u32 i;
    u32 j;

    for (i = 0; i < JoinAvenuePersonList_GetCount(watch->list); i++) {
        JoinAvenuePerson *person = JoinAvenuePersonList_Get(watch->list, i);
        u32 value = joinAveTextHandler(person, JOIN_AVENUE_PARAM_STATUS, NULL);
        if (!JoinAvenuePerson_IsEmpty(person) && value != JOIN_AVENUE_STATUS_NONE) {
            JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_STATUS, JOIN_AVENUE_STATUS_NONE);
            if (!watch->setup.callback(watch->setup.context, person, JOIN_AVENUE_PERSON_VISITOR, value)) {
                JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_STATUS, value);
            }
        }
    }
    for (j = 0; j < JoinAvenuePersonList_GetCount(watch->list2); j++) {
        JoinAvenuePerson *person = JoinAvenuePersonList_Get(watch->list2, j);
        u32 value = joinAveTextHandler(person, JOIN_AVENUE_PARAM_STATUS, NULL);
        if (!JoinAvenuePerson_IsEmpty(person) && value != JOIN_AVENUE_STATUS_NONE) {
            JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_STATUS, JOIN_AVENUE_STATUS_NONE);
            if (!watch->setup.callback(watch->setup.context, person, JOIN_AVENUE_PERSON_VISITOR, value)) {
                JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_STATUS, value);
            }
        }
    }
}

static void JoinAvenueWatch_CheckEntries(JoinAvenueWatch *watch) {
    if (watch->changed) {
        u32 i;
        for (i = 0; i < JoinAvenueEntryList_GetCount(watch->entries); i++) {
            JoinAvenueEntry *entry = JoinAvenueEntryList_Get(watch->entries, i);
            if (!JoinAvenueEntry_IsEmpty(entry)) {
                watch->setup.callback(watch->setup.context, entry, JOIN_AVENUE_PERSON_ENTRY, JOIN_AVENUE_STATUS_ADDED);
            }
        }
        watch->changed = FALSE;
    }
}

static JoinAvenueWalkers *JoinAvenueWalkers_Create(HeapID heapId, MMSystem *mmSystem, FieldPlayer *player,
                                                   JoinAvenueShopData *shops, JoinAvenueBinary *positionOffsets,
                                                   JoinAvenueOccupants *occupants) {
    int i;
    JoinAvenueWalkers *walkers = GFL_HeapAllocate(heapId, sizeof(JoinAvenueWalkers), TRUE, "resort_field.c", 950);

    walkers->player = player;
    walkers->mmSystem = mmSystem;
    walkers->shops = shops;
    walkers->positionOffsets = positionOffsets;
    walkers->occupants = occupants;
    for (i = 0; i < JOIN_AVENUE_WALKERS; i++) {
        JoinAvenueWalker_Init(&walkers->walkers[i], heapId);
    }
    for (i = 0; i < JOIN_AVENUE_WALKER_GROUPS; i++) {
        JoinAvenueWalkerGroup_Init(&walkers->groups[i], sGroupXs[i], sGroupDirs[i], heapId);
    }
    return walkers;
}

static void JoinAvenueWalkers_Free(JoinAvenueWalkers *walkers) {
    int i;
    for (i = 0; i < JOIN_AVENUE_WALKER_GROUPS; i++) {
        JoinAvenueWalkerGroup_Clear(&walkers->groups[i]);
    }
    for (i = 0; i < JOIN_AVENUE_WALKERS; i++) {
        JoinAvenueWalker_Release(&walkers->walkers[i]);
    }
    GFL_HeapFree(walkers);
}

static void JoinAvenueWalkers_Update(JoinAvenueWalkers *walkers, Field *field) {
    int i;
    if (!Field_IsEventRunning(field)) {
        for (i = 0; i < JOIN_AVENUE_WALKER_GROUPS; i++) {
            JoinAvenueWalkerGroup_Update(&walkers->groups[i], walkers->player);
        }
    }
    for (i = 0; i < JOIN_AVENUE_WALKERS; i++) {
        JoinAvenueWalker_Update(&walkers->walkers[i], walkers->mmSystem, walkers->player);
    }
}

static void JoinAvenueWalkers_Place(JoinAvenueWalkers *walkers, u32 mode) {
    int i;
    for (i = 0; i < JOIN_AVENUE_WALKER_GROUPS; i++) {
        JoinAvenueWalkerGroup_Place(&walkers->groups[i], mode);
    }
}

static void JoinAvenueWalkers_Add(JoinAvenueWalkers *walkers, JoinAvenueFieldPerson *person) {
    u16 group;
    u16 slot;
    int i;

    if (JoinAvenueField_GetWalkerPlace(person, &group, &slot)) {
        for (i = 0; i < JOIN_AVENUE_WALKERS; i++) {
            if (!JoinAvenueWalker_IsAssigned(&walkers->walkers[i])) {
                JoinAvenueWalker_Assign(&walkers->walkers[i], person, walkers->shops, walkers->positionOffsets,
                                        walkers->occupants);
                JoinAvenueWalkerGroup_Add(&walkers->groups[group], slot, &walkers->walkers[i]);
                return;
            }
        }
    }
}

static void JoinAvenueWalkers_Remove(JoinAvenueWalkers *walkers, JoinAvenueFieldPerson *person) {
    u16 group;
    u16 slot;

    if (JoinAvenueField_GetWalkerPlace(person, &group, &slot)) {
        JoinAvenueWalker *walker = JoinAvenueWalkers_Find(walkers, person);
        if (walker != NULL) {
            JoinAvenueWalkerGroup_Remove(&walkers->groups[group], slot);
            JoinAvenueWalker_Release(walker);
        }
    }
}

static void JoinAvenueWalkers_MarkObjCodeChanged(JoinAvenueWalkers *walkers, JoinAvenueFieldPerson *person) {
    JoinAvenueWalker *walker = JoinAvenueWalkers_Find(walkers, person);
    if (walker != NULL) {
        JoinAvenueWalker_MarkObjCodeChanged(walker);
    }
}

static void JoinAvenueField_SetActorPosition(FieldActor *actor, u16 x, u16 z) {
    VecFx32 pos;
    pos.x = (x << 16) + 0x8000;
    pos.y = 0;
    pos.z = (z << 16) + 0x8000;
    SetActorWPositionValue(actor, &pos);
    SetActorGPositionX(actor, x);
    SetActorGPositionZ(actor, z);
}

static JoinAvenueWalker *JoinAvenueWalkers_Find(JoinAvenueWalkers *walkers, JoinAvenueFieldPerson *person) {
    u16 group;
    u16 slot;
    int i;

    if (JoinAvenueField_GetWalkerPlace(person, &group, &slot)) {
        for (i = 0; i < JOIN_AVENUE_WALKERS; i++) {
            if (JoinAvenueWalker_IsPerson(&walkers->walkers[i], person)) {
                return &walkers->walkers[i];
            }
        }
    }
    return NULL;
}

static void JoinAvenueWalker_Init(JoinAvenueWalker *walker, HeapID heapId) {
    JoinAvenueWalker_Clear(walker);
}

static void JoinAvenueWalker_Release(JoinAvenueWalker *walker) {
    if (JoinAvenueWalker_IsAssigned(walker)) {
        ChangeActorMoveCodeSequence(JoinAvenuePerson_GetActor(walker->person), MOVE_CODE_NONE);
    }
    JoinAvenueWalker_Clear(walker);
}

static void JoinAvenueWalker_Update(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player) {
    if (JoinAvenueWalker_IsAssigned(walker)) {
        FieldActor *actor = JoinAvenuePerson_GetActor(walker->person);
        if (walker->shopActionActive && !walker->shopActionDone) {
            switch (walker->shopActionState) {
            case JOIN_AVENUE_WALKER_SHOP_ACTION_START:
                FieldActor_SetLocalActionCommand(actor, JOIN_AVENUE_SHOP_ACTION_COMMAND);
                walker->shopActionState++;
            case JOIN_AVENUE_WALKER_SHOP_ACTION_WAIT:
                if (FieldActionCommandTCB_Update(actor)) {
                    walker->shopActionState = JOIN_AVENUE_WALKER_SHOP_ACTION_START;
                    walker->shopActionActive = FALSE;
                    walker->shopActionDone = TRUE;
                }
                break;
            }
        }
        if (walker->objCodeChanged && JoinAvenueWalker_IsIdle(walker)) {
            JoinAvenuePerson_UpdateObjCode(walker->person);
            walker->objCodeChanged = FALSE;
        }
    }
}

static void JoinAvenueWalker_Assign(JoinAvenueWalker *walker, JoinAvenueFieldPerson *person, JoinAvenueShopData *shops,
                                    JoinAvenueBinary *positionOffsets, JoinAvenueOccupants *occupants) {
    JoinAvenueWalker_Clear(walker);
    walker->person = person;
    FieldActor_SetMoveCodeFuncs(JoinAvenuePerson_GetActor(person), &sWalkerMoveCode);
    JoinAvenuePerson_SetVisible(walker->person, FALSE);
    JoinAvenueWalker_FindStops(walker, shops, positionOffsets, occupants);
    switch (JoinAvenuePerson_GetAttribute(walker->person, JOIN_AVENUE_PERSON_ATTRIBUTE_TYPE)) {
    case JOIN_AVENUE_PERSON_ENTRY:
    case JOIN_AVENUE_PERSON_VISITOR:
        walker->start = JoinAvenueWalker_SetupWalk;
        walker->update = JoinAvenueWalker_RunStates;
        break;
    }
}

static void JoinAvenueWalker_Clear(JoinAvenueWalker *walker) {
    MI_CpuFill8(walker, 0, sizeof(JoinAvenueWalker));
    walker->magic = 0x765f573;
}

static BOOL JoinAvenueWalker_IsPerson(const JoinAvenueWalker *walker, JoinAvenueFieldPerson *person) {
    if (person == walker->person) {
        return TRUE;
    }
    return FALSE;
}

static BOOL JoinAvenueWalker_IsAssigned(const JoinAvenueWalker *walker) {
    if (walker->person != NULL) {
        return TRUE;
    }
    return FALSE;
}

static void JoinAvenueWalker_Start(JoinAvenueWalker *walker, u16 actionCommand, u16 dir, u16 x) {
    JoinAvenueWalker_StartAt(walker, actionCommand, dir, x, 0);
}

static void JoinAvenueWalker_StartAt(JoinAvenueWalker *walker, u16 actionCommand, u16 dir, u16 x, u16 z) {
    FieldActor *actor;

    walker->state = JOIN_AVENUE_WALKER_CHECK_STEPS;
    walker->active = TRUE;
    walker->actionCommand = actionCommand;
    walker->dir = dir;
    actor = JoinAvenuePerson_GetActor(walker->person);
    if (JoinAvenueWalker_IsAtOrigin(walker)) {
        if (walker->dir == DIR_UP) {
            if (z == 0) {
                z = 77;
            }
            walker->steps = z - 8;
            if (walker->steps <= 0) {
                walker->steps = 1;
            }
        } else {
            if (z == 0) {
                z = 9;
            }
            walker->steps = 78 - z;
            if (walker->steps <= 0) {
                walker->steps = 1;
            }
        }
        JoinAvenueField_SetActorPosition(actor, x, z);
    } else {
        s16 actorZ = GetGPositionZ(actor);
        if (walker->dir == DIR_UP) {
            if (actorZ < 9) {
                JoinAvenueField_SetActorPosition(actor, x, 77);
                walker->steps = 69;
                if (walker->steps <= 0) {
                    walker->steps = 1;
                }
            } else {
                walker->steps = actorZ - 8;
                if (walker->steps <= 0) {
                    walker->steps = 1;
                }
                JoinAvenueField_SetActorPosition(actor, x, actorZ);
            }
        } else if (walker->dir == DIR_DOWN) {
            if (actorZ > 77) {
                JoinAvenueField_SetActorPosition(actor, x, 9);
                walker->steps = 69;
                if (walker->steps <= 0) {
                    walker->steps = 1;
                }
            } else {
                walker->steps = 78 - actorZ;
                if (walker->steps <= 0) {
                    walker->steps = 1;
                }
                JoinAvenueField_SetActorPosition(actor, x, actorZ);
            }
        }
    }
    JoinAvenuePerson_SetVisible(walker->person, TRUE);
    JoinAvenueFieldPerson_SetParam(walker->person, JOIN_AVENUE_PARAM_NO_EXPIRY, 1);
    if (walker->start != NULL) {
        walker->start(walker);
    }
}

static BOOL JoinAvenueWalker_IsIdle(JoinAvenueWalker *walker) {
    if (walker->active == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL JoinAvenueWalker_IsAtOrigin(JoinAvenueWalker *walker) {
    FieldActor *actor = JoinAvenuePerson_GetActor(walker->person);
    s16 x = GetGPositionX(actor);
    s16 z = GetGPositionZ(actor);
    if (x == 0 && z == 0) {
        return TRUE;
    }
    return FALSE;
}

static void JoinAvenueWalker_MarkObjCodeChanged(JoinAvenueWalker *walker) {
    walker->objCodeChanged = TRUE;
}

static BOOL JoinAvenueWalker_IsFast(JoinAvenueWalker *walker) {
    u32 type = JoinAvenuePerson_GetAttribute(walker->person, JOIN_AVENUE_PERSON_ATTRIBUTE_TYPE);
    u32 value = JoinAvenuePerson_GetParam(walker->person, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);
    if (type == JOIN_AVENUE_PERSON_ENTRY && (value == 2 || value == 3)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL JoinAvenueWalker_IsBlocked(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player, u32 a3,
                                       u32 a4) {
    if (ActorRouteCollCheckOneTileInDirection(JoinAvenuePerson_GetActor(walker->person), walker->dir) & 4) {
        return TRUE;
    }
    return FALSE;
}

static void JoinAvenueWalker_SetupWalk(JoinAvenueWalker *walker) {
    s16 lookCount;
    u16 speed = JoinAvenuePerson_GetParam(walker->person, JOIN_AVENUE_PARAM_DATA_COUNT, NULL);

    if (JoinAvenuePerson_GetAttribute(walker->person, JOIN_AVENUE_PERSON_ATTRIBUTE_TYPE) == JOIN_AVENUE_PERSON_ENTRY) {
        u32 value = JoinAvenuePerson_GetParam(walker->person, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);
        if (value == 2 || value == 3) {
            speed = 7;
        }
    }
    lookCount = walker->steps * speed / 69;
    walker->lookState = JOIN_AVENUE_WALKER_LOOK_TURN;
    walker->waitTimer = 0;
    walker->waitTime = 15;
    walker->lookCount = lookCount;
    walker->lookInterval = walker->steps / walker->lookCount + 2 - GFL_RandomMTRange(5);
    if (walker->lookInterval <= 0) {
        walker->lookInterval = 1;
    }
    walker->nextLookSteps = walker->steps - walker->lookInterval;
}

static BOOL JoinAvenueWalker_StateCheckSteps(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player) {
    if (walker->steps <= 0) {
        walker->active = FALSE;
        walker->state = JOIN_AVENUE_WALKER_CHECK_STEPS;
        JoinAvenuePerson_SetVisible(walker->person, FALSE);
        JoinAvenueField_SetActorPosition(JoinAvenuePerson_GetActor(walker->person), 0, 0);
        JoinAvenueFieldPerson_SetParam(walker->person, JOIN_AVENUE_PARAM_NO_EXPIRY, 0);
        return FALSE;
    }
    walker->state = JOIN_AVENUE_WALKER_STEP;
    return TRUE;
}

static BOOL JoinAvenueWalker_StateStep(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player) {
    FieldActor *actor = JoinAvenuePerson_GetActor(walker->person);

    if (JoinAvenueWalker_IsBlocked(walker, mmSystem, player, 1, 0)) {
        FieldActor_SetLocalActionCommand(actor, 0x3f);
        FieldActor_SetMoving(actor);
        walker->state = JOIN_AVENUE_WALKER_WAIT_STEP;
    } else if (JoinAvenueWalker_CheckStop(walker, player)) {
        walker->state = JOIN_AVENUE_WALKER_STOP_AT_SHOP;
    } else if (walker->nextLookSteps == walker->steps) {
        walker->lookState = JOIN_AVENUE_WALKER_LOOK_TURN;
        walker->state = JOIN_AVENUE_WALKER_LOOK_AROUND;
    } else {
        FieldActor_SetLocalActionCommand(actor, GetActionCommandForDirection(walker->dir, walker->actionCommand));
        SetActorMotionDirection(actor, walker->dir);
        FieldActor_SetMoving(actor);
        walker->steps--;
        walker->state = JOIN_AVENUE_WALKER_WAIT_STEP;
    }
    return TRUE;
}

static BOOL JoinAvenueWalker_StateWaitStep(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player) {
    FieldActor *actor = JoinAvenuePerson_GetActor(walker->person);
    if (FieldActionCommandTCB_Update(actor)) {
        FieldActor_ClearMoving(actor);
        walker->state = JOIN_AVENUE_WALKER_CHECK_STEPS;
    }
    return FALSE;
}

static BOOL JoinAvenueWalker_StateLookAround(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player) {
    FieldActor *actor = JoinAvenuePerson_GetActor(walker->person);

    switch (walker->lookState) {
    case JOIN_AVENUE_WALKER_LOOK_TURN:
        walker->lookDirection = GFL_RandomMTRange(2) ? DIR_LEFT : DIR_RIGHT;
        FieldActor_SetLocalActionCommand(actor, walker->lookDirection);
        walker->lookState++;
    case JOIN_AVENUE_WALKER_LOOK_WAIT_TURN:
        if (FieldActionCommandTCB_Update(actor)) {
            walker->lookState++;
        } else {
            return FALSE;
        }
    case JOIN_AVENUE_WALKER_LOOK_PAUSE:
        if (walker->waitTimer++ >= walker->waitTime) {
            walker->waitTimer = 0;
            walker->lookState++;
        } else {
            return FALSE;
        }
    case JOIN_AVENUE_WALKER_LOOK_TURN_BACK:
        walker->lookDirection = walker->lookDirection == DIR_RIGHT ? DIR_LEFT : DIR_RIGHT;
        FieldActor_SetLocalActionCommand(actor, walker->lookDirection);
        walker->lookState++;
    case JOIN_AVENUE_WALKER_LOOK_WAIT_TURN_BACK:
        if (FieldActionCommandTCB_Update(actor)) {
            walker->lookState++;
        } else {
            return FALSE;
        }
    case JOIN_AVENUE_WALKER_LOOK_PAUSE_BACK:
        if (walker->waitTimer++ >= walker->waitTime) {
            walker->lookState = JOIN_AVENUE_WALKER_LOOK_TURN;
            walker->waitTimer = 0;
            walker->nextLookSteps = walker->steps - walker->lookInterval;
            walker->state = JOIN_AVENUE_WALKER_CHECK_STEPS;
        } else {
            return FALSE;
        }
        break;
    }
    return TRUE;
}

static BOOL JoinAvenueWalker_StateStopAtShop(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player) {
    FieldActor *actor = JoinAvenuePerson_GetActor(walker->person);

    switch (walker->stopState) {
    case JOIN_AVENUE_WALKER_STOP_FACE_SHOP:
        FieldActor_ClearMoving(actor);
        FieldActor_ClearMoveEnd(actor);
        FieldActor_SetLocalActionCommand(actor, walker->stopActionCommand[walker->stop]);
        walker->stopState++;
    case JOIN_AVENUE_WALKER_STOP_WAIT_TURN:
        if (FieldActionCommandTCB_Update(actor)) {
            walker->stopState++;
        } else {
            return FALSE;
        }
    case JOIN_AVENUE_WALKER_STOP_START_ACTION:
        walker->shopActionState = JOIN_AVENUE_WALKER_SHOP_ACTION_START;
        walker->shopActionActive = TRUE;
        walker->shopActionDone = FALSE;
        walker->stopState++;
    case JOIN_AVENUE_WALKER_STOP_WAIT_ACTION:
        if (walker->shopActionDone) {
            walker->state = JOIN_AVENUE_WALKER_WAIT_STEP;
        } else {
            return FALSE;
        }
        break;
    }
    return TRUE;
}

static void JoinAvenueWalker_RunStates(JoinAvenueWalker *walker, MMSystem *mmSystem, FieldPlayer *player) {
    while (sWalkerStates[walker->state](walker, mmSystem, player) == TRUE) {
    }
}

static void JoinAvenueWalker_FindStops(JoinAvenueWalker *walker, JoinAvenueShopData *shops,
                                       JoinAvenueBinary *positionOffsets, JoinAvenueOccupants *occupants) {
    int i;
    u16 id = JoinAvenuePerson_GetParam(walker->person, JOIN_AVENUE_PARAM_SHOP_ID, NULL);
    u16 shop = JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetShop(shops, id), 0);

    GetGPositionZ(JoinAvenuePerson_GetActor(walker->person));
    for (i = 0; i < JOIN_AVENUE_WALKER_STOPS; i++) {
        JoinAvenuePerson *occupant = JoinAvenueOccupants_GetPerson(occupants, i);
        if (!JoinAvenuePerson_IsEmpty(occupant) &&
            shop == JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetPersonShop(shops, occupant), 0)) {
            u16 z = JoinAvenueBinary_Get(positionOffsets, i, 2);
            walker->stopZ[walker->stopCount] = z + GFL_RandomMTRange(7);
            walker->stopActionCommand[walker->stopCount] = i % 2 == 0 ? DIR_RIGHT : DIR_LEFT;
            walker->stopCount++;
        }
    }
    walker->stop = walker->stopCount;
}

static BOOL JoinAvenueWalker_CheckStop(JoinAvenueWalker *walker, FieldPlayer *player) {
    s16 x;
    s16 y;
    s16 z;
    int i;
    FieldActor *actor = JoinAvenuePerson_GetActor(walker->person);
    s16 actorZ;

    FieldPlayer_GetGPosition(player, &x, &y, &z);
    actorZ = GetGPositionZ(actor);
    if (z - 20 >= actorZ || actorZ >= z + 7) {
        return FALSE;
    }
    for (i = 0; i < walker->stopCount; i++) {
        if (walker->stopZ[i] == GetGPositionZ(actor) && walker->stop != i) {
            walker->stopState = JOIN_AVENUE_WALKER_STOP_FACE_SHOP;
            walker->stop = i;
            return TRUE;
        }
    }
    return FALSE;
}

static void JoinAvenueWalkerMove_Init(FieldActor *actor) {
}

static void JoinAvenueWalkerMove_Update(FieldActor *actor) {
    MMSystem *mmSystem = GetActorMModelSystem(actor);
    Field *field = GetMMSystemField(mmSystem);
    JoinAvenueFieldWork *work = Field_GetGimmickWorkBlock(field, 1);
    JoinAvenueWalkers *walkers = JoinAvenueFieldPeople_GetWalkers(work->people);
    JoinAvenueWalker *walker = JoinAvenueWalkers_Find(
        walkers, JoinAvenuePeople_FindByActor(JoinAvenueFieldPeople_GetPeople(work->people), actor));

    if (walker->update != NULL && walker->active) {
        walker->update(walker, mmSystem, Field_GetPlayer(field));
    }
}

static void JoinAvenueWalkerMove_Delete(FieldActor *actor) {
}

static void JoinAvenueWalkerMove_Return(FieldActor *actor) {
}

static void JoinAvenueWalkerGroup_Init(JoinAvenueWalkerGroup *group, u16 x, u16 dir, HeapID heapId) {
    MI_CpuFill8(group, 0, sizeof(JoinAvenueWalkerGroup));
    group->x = x;
    group->dir = dir;
    group->timer = GFL_RandomMTRange(239) + 1;
}

static void JoinAvenueWalkerGroup_Clear(JoinAvenueWalkerGroup *group) {
    MI_CpuFill8(group, 0, sizeof(JoinAvenueWalkerGroup));
}

static void JoinAvenueWalkerGroup_Update(JoinAvenueWalkerGroup *group, FieldPlayer *player) {
    int i;
    u32 active = 0;
    FieldActor *actor = FieldPlayer_GetActor(player);
    s16 z = GetGPositionZ(actor);
    s16 x = GetGPositionX(actor);

    if (x == group->x) {
        if (group->dir == DIR_UP) {
            if (z == 77 || z == 78) {
                return;
            }
        } else if (group->dir == DIR_DOWN) {
            if (z == 9 || z == 10) {
                return;
            }
        }
    }
    for (i = 0; i < JOIN_AVENUE_WALKER_GROUP_SIZE; i++) {
        if (group->walkers[i] != NULL && !JoinAvenueWalker_IsIdle(group->walkers[i])) {
            active++;
        }
    }
    if (group->count == 0 || active >= 1) {
        return;
    }
    while (group->walkers[group->next] == NULL) {
        group->next++;
        group->next %= JOIN_AVENUE_WALKER_GROUP_SIZE;
    }
    if (JoinAvenueWalker_IsFast(group->walkers[group->next])) {
        group->timer = 0;
    }
    if (group->timer-- <= 0) {
        if (JoinAvenueWalker_IsIdle(group->walkers[group->next])) {
            JoinAvenueWalker_Start(group->walkers[group->next], 12, group->dir, group->x);
            group->timer = GFL_RandomMTRange(239) + 1;
        }
        group->next++;
        group->next %= JOIN_AVENUE_WALKER_GROUP_SIZE;
    }
}

static void JoinAvenueWalkerGroup_Place(JoinAvenueWalkerGroup *group, u32 mode) {
    int i;
    for (i = 0; i < JOIN_AVENUE_WALKER_GROUP_SIZE; i++) {
        if (group->walkers[i] != NULL && JoinAvenueWalker_IsAssigned(group->walkers[i])) {
            if (mode == 0) {
                if (JoinAvenueWalker_IsAtOrigin(group->walkers[i])) {
                    u16 z;
                    if (group->dir == DIR_UP) {
                        z = (GFL_RandomMTRange(8) + 8) * i;
                    } else {
                        z = (GFL_RandomMTRange(8) + 8) * (4 - i);
                    }
                    JoinAvenueWalker_StartAt(group->walkers[i], 12, group->dir, group->x, z);
                    group->next = i + 1;
                    group->next %= JOIN_AVENUE_WALKER_GROUP_SIZE;
                }
            } else if (mode == 1) {
                if (!JoinAvenueWalker_IsAtOrigin(group->walkers[i])) {
                    JoinAvenueWalker_Start(group->walkers[i], 12, group->dir, group->x);
                    group->timer = GFL_RandomMTRange(239) + 1;
                    group->next = i + 1;
                    group->next %= JOIN_AVENUE_WALKER_GROUP_SIZE;
                }
            }
        }
    }
}

static void JoinAvenueWalkerGroup_Add(JoinAvenueWalkerGroup *group, u16 slot, JoinAvenueWalker *walker) {
    group->walkers[slot] = walker;
    group->count++;
}

static void JoinAvenueWalkerGroup_Remove(JoinAvenueWalkerGroup *group, u16 slot) {
    group->count--;
    group->walkers[slot] = NULL;
}

static BOOL JoinAvenueField_GetWalkerPlace(JoinAvenueFieldPerson *person, u16 *group, u16 *slot) {
    u32 i;
    JoinAvenuePersonData *data = JoinAvenuePerson_GetData(person);
    u32 kind = JoinAvenueData_GetKind(data);
    u16 index = JoinAvenueData_GetIndex(data);

    for (i = 0; i < NELEMS(sWalkerPlaces); i++) {
        if (kind == sWalkerPlaces[i].kind && index == sWalkerPlaces[i].index) {
            *group = sWalkerPlaces[i].group;
            *slot = sWalkerPlaces[i].slot;
            return TRUE;
        }
    }
    return FALSE;
}

static JoinAvenueBubbles *JoinAvenueBubbles_Create(HeapID heapId, FieldMessageBG *messageBGSystem,
                                                   JoinAvenuePersonData **datas, JoinAvenueInfo *info,
                                                   JoinAvenueOccupants *occupants, BOOL enabled) {
    int i;
    JoinAvenueBubbles *bubbles = GFL_HeapAllocate(heapId, sizeof(JoinAvenueBubbles), TRUE, "resort_field.c", 2612);

    bubbles->messageBGSystem = messageBGSystem;
    bubbles->datas = datas;
    bubbles->info = info;
    bubbles->occupants = occupants;
    bubbles->enabled = enabled;
    bubbles->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_JOIN_AVENUE, heapId);
    for (i = 0; i < JOIN_AVENUE_BUBBLES; i++) {
        JoinAvenueBubble_Init(&bubbles->bubbles[i], i, heapId);
    }
    JoinAvenueBubbles_UpdateInterval(bubbles);
    return bubbles;
}

static void JoinAvenueBubbles_Free(JoinAvenueBubbles *bubbles) {
    int i;
    for (i = 0; i < JOIN_AVENUE_BUBBLES; i++) {
        JoinAvenueBubble_Hide(&bubbles->bubbles[i], bubbles->messageBGSystem);
        JoinAvenueBubble_Free(&bubbles->bubbles[i]);
    }
    GFL_MessageDataFree(bubbles->messageData);
    GFL_HeapFree(bubbles);
}

static void JoinAvenueBubbles_Update(JoinAvenueBubbles *bubbles, Field *field) {
    BOOL run = FALSE;
    BOOL clear = FALSE;
    int i;

    if (!bubbles->enabled) {
        return;
    }
    if (bubbles->mode == FALSE) {
        if (!Field_IsEventRunning(field)) {
            run = TRUE;
        } else {
            clear = TRUE;
        }
    } else if (bubbles->active) {
        run = TRUE;
    }
    if (run) {
        switch (bubbles->state) {
        case JOIN_AVENUE_BUBBLES_DELAY:
            if (bubbles->timer++ < bubbles->interval) {
                break;
            }
            JoinAvenueBubbles_UpdateInterval(bubbles);
            bubbles->shown = 0;
            bubbles->count = GFL_RandomMTRange(2) + 1;
            bubbles->delay = 0;
            if (bubbles->mode == FALSE) {
                bubbles->delayTime = 30;
                bubbles->messageKind = GFL_RandomMTRange(3);
            } else {
                bubbles->delayTime = 10;
            }
            bubbles->timer = 0;
            bubbles->state++;
            break;
        case JOIN_AVENUE_BUBBLES_SHOW: {
            JoinAvenuePersonData *data;
            u16 bubble;
            u32 tries;

            if (bubbles->delay++ < bubbles->delayTime) {
                break;
            }
            data = JoinAvenueBubbles_PickData(bubbles);
            tries = 0;
            bubbles->delay = 0;
            if (data == NULL) {
                break;
            }
            switch (bubbles->shown) {
            case 0:
            default:
                bubble = GFL_RandomMTRange(JOIN_AVENUE_BUBBLES);
                break;
            case 1:
                do {
                    bubble = GFL_RandomMTRange(JOIN_AVENUE_BUBBLES);
                    if (tries++ >= 30) {
                        bubbles->count--;
                        bubbles->state = JOIN_AVENUE_BUBBLES_WAIT;
                        return;
                    }
                } while (JoinAvenueBubble_Overlaps(bubble, bubbles->bubbleIndexes[0], bubbles->mode));
                break;
            case 2:
                do {
                    bubble = GFL_RandomMTRange(JOIN_AVENUE_BUBBLES);
                    if (tries++ >= 30) {
                        bubbles->count--;
                        bubbles->state = JOIN_AVENUE_BUBBLES_WAIT;
                        return;
                    }
                } while (JoinAvenueBubble_Overlaps(bubble, bubbles->bubbleIndexes[0], bubbles->mode) ||
                         JoinAvenueBubble_Overlaps(bubble, bubbles->bubbleIndexes[1], bubbles->mode));
                break;
            }
            bubbles->bubbleIndexes[bubbles->shown] = bubble;
            if (bubbles->mode == TRUE) {
                bubbles->messageKind = GFL_RandomMTRange(4) + 4;
            }
            JoinAvenueBubble_Show(&bubbles->bubbles[bubble], bubbles->messageBGSystem, data, bubbles->info,
                                  bubbles->occupants, bubbles->messageData, bubbles->messageKind, bubbles->mode);
            if (bubbles->shown++ >= bubbles->count) {
                bubbles->state = JOIN_AVENUE_BUBBLES_WAIT;
            }
            break;
        }
        case JOIN_AVENUE_BUBBLES_WAIT: {
            BOOL done = TRUE;
            for (i = 0; i < bubbles->count; i++) {
                done &= JoinAvenueBubble_IsDone(&bubbles->bubbles[bubbles->bubbleIndexes[i]]);
            }
            if (done) {
                bubbles->state = JOIN_AVENUE_BUBBLES_DELAY;
                bubbles->active = FALSE;
            }
            break;
        }
        }
        for (i = 0; i < JOIN_AVENUE_BUBBLES; i++) {
            JoinAvenueBubble_Update(&bubbles->bubbles[i], bubbles->messageBGSystem);
        }
    } else if (clear) {
        JoinAvenueBubbles_HideAll(bubbles);
    }
}

static void JoinAvenueBubbles_HideAll(JoinAvenueBubbles *bubbles) {
    int i;
    for (i = 0; i < JOIN_AVENUE_BUBBLES; i++) {
        JoinAvenueBubble_Hide(&bubbles->bubbles[i], bubbles->messageBGSystem);
    }
}

static void JoinAvenueBubbles_Enable(JoinAvenueBubbles *bubbles) {
    bubbles->enabled = TRUE;
}

static void JoinAvenueBubbles_SetEventMode(JoinAvenueBubbles *bubbles) {
    bubbles->mode = TRUE;
}

static void JoinAvenueBubbles_SetActive(JoinAvenueBubbles *bubbles, BOOL start) {
    if (bubbles->mode == TRUE) {
        if (start) {
            bubbles->state = 0;
            bubbles->timer = bubbles->interval;
            bubbles->active = TRUE;
        } else {
            JoinAvenueBubbles_HideAll(bubbles);
            bubbles->active = FALSE;
        }
    }
}

// The more people there are, the more often the bubbles show
static void JoinAvenueBubbles_UpdateInterval(JoinAvenueBubbles *bubbles) {
    u32 count = 0;
    JoinAvenueDataIter iter = JoinAvenueDatas_StartIter(bubbles->datas, sBubbleIntervalKinds, 4);
    JoinAvenuePersonData *data;

    while (TRUE) {
        data = JoinAvenueDatas_NextIter(bubbles->datas, &iter, sBubbleIntervalKinds, 4);
        if (data == NULL) {
            break;
        }
        if (!JoinAvenueData_IsEmpty(data)) {
            count++;
        }
    }
    if (count >= 22) {
        bubbles->interval = 60;
    } else if (count >= 16) {
        bubbles->interval = 120;
    } else if (count >= 10) {
        bubbles->interval = 180;
    } else if (count >= 4) {
        bubbles->interval = 240;
    } else if (count >= 1) {
        bubbles->interval = 360;
    } else {
        bubbles->interval = 0;
    }
}

static u16 sDataIndexes[36];
static u32 sDataKinds[36];

// A random data of the people who are not empty
static JoinAvenuePersonData *JoinAvenueBubbles_PickData(JoinAvenueBubbles *bubbles) {
    int count = 0;
    JoinAvenueDataIter iter = JoinAvenueDatas_StartIter(bubbles->datas, sBubbleKinds, 4);
    JoinAvenuePersonData *data;

    while (TRUE) {
        data = JoinAvenueDatas_NextIter(bubbles->datas, &iter, sBubbleKinds, 4);
        if (data == NULL) {
            break;
        }
        if (JoinAvenueData_IsEmpty(data)) {
            continue;
        }
        sDataKinds[count] = JoinAvenueData_GetKind(data);
        sDataIndexes[count] = JoinAvenueData_GetIndex(data);
        count++;
    }
    if (count == 0) {
        return NULL;
    }
    if (count == 1) {
        return JoinAvenueDatas_Get(bubbles->datas, sDataKinds[0], sDataIndexes[0]);
    }
    {
        int n = 0;
        u32 chosen = GFL_RandomMTRange(count);
        int i;

        for (i = 0; i < count; i++) {
            if (n++ == chosen) {
                return JoinAvenueDatas_Get(bubbles->datas, sDataKinds[i], sDataIndexes[i]);
            }
        }
    }
    return NULL;
}

static void JoinAvenueBubble_Init(JoinAvenueBubble *bubble, u16 index, HeapID heapId) {
    MI_CpuFill8(bubble, 0, sizeof(JoinAvenueBubble));
    bubble->stringBuffer = GFL_StringBufCreate(33, heapId);
    bubble->index = index;
}

static void JoinAvenueBubble_Free(JoinAvenueBubble *bubble) {
    GFL_StringBufFree(bubble->stringBuffer);
    MI_CpuFill8(bubble, 0, sizeof(JoinAvenueBubble));
}

static void JoinAvenueBubble_Update(JoinAvenueBubble *bubble, FieldMessageBG *messageBGSystem) {
    if (bubble->active) {
        bubble->timer++;
        if (bubble->timer >= 60) {
            JoinAvenueBubble_Hide(bubble, messageBGSystem);
        }
    }
}

// Whether the bubbles at two places overlap
static BOOL JoinAvenueBubble_Overlaps(u16 a, u16 b, BOOL mode) {
    const u8 *xs = sBubbleXs0;
    int width = 14;
    s16 bx;
    s16 ax;
    s16 ay;
    s16 by;
    s16 aBottom;
    s16 bBottom;
    s16 bRight;
    s16 aRight;

    if (mode == TRUE) {
        xs = sBubbleXs1;
        width += 2;
    }
    bx = xs[b];
    ax = xs[a];
    ay = sBubbleYs[a];
    by = sBubbleYs[b];
    aBottom = ay + 4;
    bBottom = by + 4;
    bRight = width + bx;
    aRight = width + ax;
    return (aBottom >= by) & ((ay <= bBottom) & ((ax <= bRight) & (aRight >= bx)));
}

static void JoinAvenueBubble_Show(JoinAvenueBubble *bubble, FieldMessageBG *messageBGSystem, JoinAvenuePersonData *data,
                                  JoinAvenueInfo *info, JoinAvenueOccupants *occupants, MessageData *messageData,
                                  u32 kind, BOOL mode) {
    u32 style;
    u8 width;
    u8 height;
    const u8 *xs;

    bubble->active = TRUE;
    bubble->timer = 0;
    style = 0;
    switch (kind) {
    case JOIN_AVENUE_BUBBLE_GREETING: {
        u16 name[10];
        JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GREETING, name);
        GFL_StringBufLoadString(bubble->stringBuffer, name);
        break;
    }
    case JOIN_AVENUE_BUBBLE_MESSAGE1:
    case JOIN_AVENUE_BUBBLE_MESSAGE1_ALT:
    default: {
        u16 text[9];
        JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_MESSAGE1, text);
        GFL_StringBufLoadString(bubble->stringBuffer, text);
        style = 1;
        break;
    }
    case JOIN_AVENUE_BUBBLE_MESSAGE2: {
        u16 text[9];
        JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_MESSAGE2, text);
        GFL_StringBufLoadString(bubble->stringBuffer, text);
        style = 2;
        break;
    }
    case JOIN_AVENUE_BUBBLE_PLAYER_MESSAGE1: {
        u16 text[9];
        joinAveTextHandler(JoinAvenueOccupants_GetPlayerPerson(occupants), JOIN_AVENUE_PARAM_MESSAGE1, text);
        GFL_StringBufLoadString(bubble->stringBuffer, text);
        style = 1;
        break;
    }
    case JOIN_AVENUE_BUBBLE_PLAYER_MESSAGE2: {
        u16 text[9];
        joinAveTextHandler(JoinAvenueOccupants_GetPlayerPerson(occupants), JOIN_AVENUE_PARAM_MESSAGE2, text);
        GFL_StringBufLoadString(bubble->stringBuffer, text);
        style = 1;
        break;
    }
    case JOIN_AVENUE_BUBBLE_TITLE: {
        u16 name[11];
        JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_TITLE, name);
        GFL_StringBufLoadString(bubble->stringBuffer, name);
        style = 1;
        break;
    }
    case JOIN_AVENUE_BUBBLE_FIXED_MESSAGE:
        GFL_MessageDataLoadStringBuffer(messageData, 29, bubble->stringBuffer);
        style = 1;
        break;
    }
    xs = sBubbleXs0;
    CalculationMessageWindowDimensions(messageBGSystem, bubble->stringBuffer, &width, &height);
    if (mode == TRUE) {
        xs = sBubbleXs1;
    }
    MessageBGPrinter_AddSubMessageWindowStringFrame(messageBGSystem, bubble->stringBuffer, bubble->index,
                                                    xs[bubble->index], sBubbleYs[bubble->index], width, 2, style);
}

static void JoinAvenueBubble_Hide(JoinAvenueBubble *bubble, FieldMessageBG *messageBGSystem) {
    if (bubble->active) {
        MessageBGPrinter_DeleteSubMessageWindow(messageBGSystem, bubble->index);
        JoinAvenueBubble_Reset(bubble);
    }
}

static void JoinAvenueBubble_Reset(JoinAvenueBubble *bubble) {
    bubble->timer = 0;
    bubble->active = FALSE;
}

static BOOL JoinAvenueBubble_IsDone(JoinAvenueBubble *bubble) {
    if (bubble->active == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static JoinAvenueFieldPeople *JoinAvenueFieldPeople_Create(HeapID heapId, JoinAvenueSystem *sys, MMSystem *mmSystem,
                                                           FieldPlayer *player, BOOL flag, u32 mapChangeFlag) {
    JoinAvenueWatchSetup watchSetup;
    JoinAvenuePeopleSetup peopleSetup;
    JoinAvenueFieldPeople *people =
        GFL_HeapAllocate(heapId, sizeof(JoinAvenueFieldPeople), TRUE, "resort_field.c", 3601);

    people->sys = sys;
    MI_CpuFill8(&watchSetup, 0, sizeof(JoinAvenueWatchSetup));
    watchSetup.list = JoinAvenueSystem_GetList(sys);
    watchSetup.list2 = JoinAvenueSystem_GetList2(sys);
    watchSetup.entries = JoinAvenueSystem_GetEntries(sys);
    watchSetup.context = people;
    watchSetup.callback = flag ? JoinAvenueFieldPeople_WatchCallbackFiltered : JoinAvenueFieldPeople_WatchCallback;
    watchSetup.interval = 0;
    people->watch = JoinAvenueWatch_Create(heapId, &watchSetup);

    MI_CpuFill8(&peopleSetup, 0, sizeof(JoinAvenuePeopleSetup));
    peopleSetup.mmSystem = mmSystem;
    peopleSetup.slots = JoinAvenueSystem_GetSlots(sys);
    peopleSetup.datas = JoinAvenueSystem_GetDatas(sys);
    peopleSetup.count = 64;
    peopleSetup.zone = 1;
    peopleSetup.shops = JoinAvenueSystem_GetShopData(sys);
    peopleSetup.positionOffsets = JoinAvenueSystem_GetPositionOffsets(sys);
    people->people = JoinAvenuePeople_Create(&peopleSetup, heapId);
    people->walkers =
        JoinAvenueWalkers_Create(heapId, mmSystem, player, JoinAvenueSystem_GetShopData(sys),
                                 JoinAvenueSystem_GetPositionOffsets(sys), JoinAvenueSystem_GetOccupants(sys));
    return people;
}

static void JoinAvenueFieldPeople_CreatePeople(JoinAvenueFieldPeople *people, BOOL flag, u32 mapChangeFlag) {
    int i;

    if (flag) {
        JoinAvenuePeople_CreateFromDatas(people->people);
    } else {
        JoinAvenuePeople_CreateFromSlots(people->people);
    }
    for (i = 0; i < 64; i++) {
        JoinAvenueFieldPerson *person = JoinAvenuePeople_GetByIndex(people->people, i);
        if (person != NULL) {
            JoinAvenueWalkers_Add(people->walkers, person);
        }
    }
    JoinAvenueWalkers_Place(people->walkers, 1);
}

static void JoinAvenueFieldPeople_Free(JoinAvenueFieldPeople *people) {
    JoinAvenueWalkers_Free(people->walkers);
    JoinAvenuePeople_Free(people->people);
    JoinAvenueWatch_Free(people->watch);
    GFL_HeapFree(people);
}

static void JoinAvenueFieldPeople_Update(JoinAvenueFieldPeople *people, Field *field) {
    JoinAvenueWatch_Update(people->watch);
    JoinAvenuePeople_Update(people->people, Field_GetPlayer(field));
    JoinAvenueWalkers_Update(people->walkers, field);
}

static void JoinAvenueFieldPeople_UseNormalWatch(JoinAvenueFieldPeople *people) {
    JoinAvenueWatch_MarkChanged(people->watch);
    JoinAvenueWatch_SetCallback(people->watch, JoinAvenueFieldPeople_WatchCallback);
}

static JoinAvenuePeople *JoinAvenueFieldPeople_GetPeople(JoinAvenueFieldPeople *people) {
    return people->people;
}

static void JoinAvenueFieldPeople_RemoveWalker(JoinAvenueFieldPeople *people, JoinAvenueFieldPerson *person) {
    JoinAvenueWalkers_Remove(people->walkers, person);
}

static JoinAvenueWalkers *JoinAvenueFieldPeople_GetWalkers(JoinAvenueFieldPeople *people) {
    return people->walkers;
}

// Moves the occupants' actors to the shops' doors at x 11 or 19, and turns the NPCs to them
static void JoinAvenueFieldPeople_PlaceAtShops(JoinAvenueFieldPeople *people, JoinAvenueSystem *sys,
                                               JoinAvenueNPC *npc) {
    u32 i;
    JoinAvenuePersonData **datas = JoinAvenueSystem_GetDatas(people->sys);
    JoinAvenueDataIter iter = JoinAvenueDatas_StartIter(datas, sWalkerOccupantKinds, 1);
    JoinAvenuePersonData *data;

    while (TRUE) {
        FieldActor *actor;
        s16 x;
        u16 dir;

        data = JoinAvenueDatas_NextIter(datas, &iter, sWalkerOccupantKinds, 1);
        if (data == NULL) {
            break;
        }
        if (JoinAvenueData_IsEmpty(data)) {
            continue;
        }
        actor = JoinAvenuePerson_GetActor(JoinAvenuePeople_FindByData(people->people, data));
        if (GetGPositionX(actor) < 15) {
            x = 11;
            dir = DIR_RIGHT;
        } else {
            x = 19;
            dir = DIR_LEFT;
        }
        SetActorGPosition(actor, x, 0, GetGPositionZ(actor), dir);
    }
    for (i = 0; i < JoinAvenueNPC_GetCount(npc); i++) {
        FieldActor *actor = JoinAvenueNPC_GetActor(npc, i);
        if (actor != NULL) {
            ChangeActorMoveCodeSequence(actor, (GetGPositionX(actor) < 15 ? DIR_RIGHT : DIR_LEFT) + MOVE_CODE_FACE_UP);
        }
    }
}

static void JoinAvenueFieldPeople_MarkChanged(JoinAvenueFieldPeople *people) {
    JoinAvenueWatch_MarkChanged(people->watch);
}

static BOOL JoinAvenueFieldPeople_WatchCallback(void *context, void *person, u32 storageType, u32 event) {
    JoinAvenueFieldPeople *people = context;

    switch (event) {
    default:
        return TRUE;
    case JOIN_AVENUE_STATUS_NONE:
        return TRUE;
    case JOIN_AVENUE_STATUS_CHANGED:
        JoinAvenueWalkers_MarkObjCodeChanged(people->walkers,
                                             JoinAvenuePeople_FindByJoinAvenuePerson(people->people, person));
        return TRUE;
    case JOIN_AVENUE_STATUS_UPDATED:
        return TRUE;
    case JOIN_AVENUE_STATUS_NEW: {
        JoinAvenueFieldPerson *joinAvenuePerson = JoinAvenuePeople_FindByJoinAvenuePerson(people->people, person);
        if (joinAvenuePerson != NULL) {
            JoinAvenueFieldPeople_RemoveWalker(people, joinAvenuePerson);
            JoinAvenuePeople_Delete(people->people, joinAvenuePerson);
        }
    }
    case JOIN_AVENUE_STATUS_ADDED:
        if (JoinAvenuePeople_FindByJoinAvenuePerson(people->people, person) == NULL) {
            JoinAvenuePersonSource source;
            MI_CpuFill8(&source, 0, sizeof(JoinAvenuePersonSource));
            source.data = JoinAvenueDatas_FindByPerson(JoinAvenueSystem_GetDatas(people->sys), person);
            source.zone = 1;
            JoinAvenueWalkers_Add(people->walkers, JoinAvenuePeople_AddAtEmptySlot(people->people, &source));
        }
        return TRUE;
    }
    return TRUE;
}

static BOOL JoinAvenueFieldPeople_WatchCallbackFiltered(void *context, void *person, u32 storageType, u32 event) {
    BOOL handle = FALSE;

    if (storageType == JOIN_AVENUE_PERSON_ENTRY) {
        u32 value = JoinAvenueEntry_GetParam(person, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);
        if (value == 2 || value == 3) {
            handle = TRUE;
        }
    }
    if (handle) {
        return JoinAvenueFieldPeople_WatchCallback(context, person, storageType, event);
    }
    return FALSE;
}

static JoinAvenueFieldScene *JoinAvenueFieldScene_Create(HeapID heapId, FieldExpObjSystem *expObj,
                                                         FieldCamera *camera) {
    JoinAvenueFieldScene *scene = GFL_HeapAllocate(heapId, sizeof(JoinAvenueFieldScene), TRUE, "resort_field.c", 4098);
    scene->expObj = expObj;
    scene->camera = camera;
    FieldExpObj_AddScene(expObj, &sScene, 0);
    return scene;
}

static void JoinAvenueFieldScene_Free(JoinAvenueFieldScene *scene) {
    FieldExpObj_FreeScene(scene->expObj, 0);
    GFL_HeapFree(scene);
}

static void JoinAvenueFieldScene_Update(JoinAvenueFieldScene *scene) {
    int i;

    FieldExpObj_StepAllAnimations(scene->expObj);
    for (i = 0; i < 2; i++) {
        if (scene->anims[i] != NULL && scene->anims[i]->update(scene)) {
            scene->anims[i] = NULL;
        }
    }
}

static void JoinAvenueFieldScene_StartAnim(JoinAvenueFieldScene *scene, u32 index) {
    scene->anims[index] = &sSceneAnims[index];
    scene->anims[index]->start(scene);
}

static BOOL JoinAvenueFieldScene_IsAnimDone(JoinAvenueFieldScene *scene, u32 index) {
    if (scene->anims[index] == NULL) {
        return TRUE;
    }
    return FALSE;
}

static void JoinAvenueFieldScene_EndAnim(JoinAvenueFieldScene *scene, u32 index) {
    if (scene->anims[index] != NULL) {
        scene->anims[index]->end(scene);
        scene->anims[index] = NULL;
    }
}

static void JoinAvenueSceneAnim0_Start(JoinAvenueFieldScene *scene) {
    u32 i = 0;
    SRTMatrix *matrix0 = FieldExpObj_GetActorMatrixPtr(scene->expObj, 0, 0);
    SRTMatrix *matrix1 = FieldExpObj_GetActorMatrixPtr(scene->expObj, 0, 1);
    fx32 cos = FX_CosIdx(0);
    fx32 sin = FX_SinIdx(0);

    MTX_RotX33_(&matrix0->rotation, sin, cos);
    MTX_RotX33_(&matrix1->rotation, sin, cos);
    matrix0->translation.x = FX32_CONST(127);
    matrix0->translation.z = FX32_CONST(500);
    matrix1->translation = matrix0->translation;
    FieldExpObj_SetActorHidden(scene->expObj, 0, 0, FALSE);
    FieldExpObj_SetActorHidden(scene->expObj, 0, 1, TRUE);
    for (i = 0; i < 2; i++) {
        FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(scene->expObj, 0, 0, i);
        FieldExpObj_SetAnimFrame(scene->expObj, 0, 0, i, 0);
        FieldExpObj_SetAnim(scene->expObj, 0, 0, i, TRUE);
        FieldExpObjAnim_SetLooped(anm, FALSE);
        FieldExpObjAnim_SetPaused(anm, FALSE);
    }
}

static BOOL JoinAvenueSceneAnim0_Update(JoinAvenueFieldScene *scene) {
    u32 i = 0;
    VecFx32 target;
    FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(scene->expObj, 0, 0, 0);
    SRTMatrix *matrix0;
    SRTMatrix *matrix1;

    if (!FieldExpObj_IsActorHidden(scene->expObj, 0, 0) && FieldExpObjAnim_IsPlaybackFinished(anm) == TRUE) {
        FieldExpObj_SetActorHidden(scene->expObj, 0, 0, TRUE);
        FieldExpObj_SetActorHidden(scene->expObj, 0, 1, FALSE);
        for (i = 0; i < 2; i++) {
            anm = FieldExpObj_GetAnimInfo(scene->expObj, 0, 1, i);
            FieldExpObj_SetAnimFrame(scene->expObj, 0, 1, i, 0);
            FieldExpObj_SetAnim(scene->expObj, 0, 1, i, TRUE);
            FieldExpObjAnim_SetLooped(anm, TRUE);
            FieldExpObjAnim_SetPaused(anm, FALSE);
        }
    }
    matrix0 = FieldExpObj_GetActorMatrixPtr(scene->expObj, 0, 0);
    matrix1 = FieldExpObj_GetActorMatrixPtr(scene->expObj, 0, 1);
    GFL_G3DCameraGetLookatPosition(FieldCamera_GetG3DCamera(scene->camera), &target);
    matrix0->translation.x = target.x - FX32_CONST(121);
    matrix0->translation.z = target.z - FX32_CONST(257);
    matrix1->translation = matrix0->translation;
    return FALSE;
}

static void JoinAvenueSceneAnim0_End(JoinAvenueFieldScene *scene) {
    u32 i;

    FieldExpObj_SetActorHidden(scene->expObj, 0, 0, TRUE);
    FieldExpObj_SetActorHidden(scene->expObj, 0, 1, TRUE);
    for (i = 0; i < 2; i++) {
        FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(scene->expObj, 0, 0, i);
        FieldExpObj_SetAnim(scene->expObj, 0, 0, i, FALSE);
        FieldExpObjAnim_SetPaused(anm, TRUE);
    }
    for (i = 0; i < 2; i++) {
        FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(scene->expObj, 0, 1, i);
        FieldExpObj_SetAnim(scene->expObj, 0, 1, i, FALSE);
        FieldExpObjAnim_SetPaused(anm, TRUE);
    }
}

static void JoinAvenueSceneAnim1_Start(JoinAvenueFieldScene *scene) {
    SRTMatrix *matrix0;
    SRTMatrix *matrix1;
    fx32 cos;
    fx32 sin;

    JoinAvenueSceneAnim0_Start(scene);
    matrix0 = FieldExpObj_GetActorMatrixPtr(scene->expObj, 0, 0);
    matrix1 = FieldExpObj_GetActorMatrixPtr(scene->expObj, 0, 1);
    cos = FX_CosIdx(JOIN_AVENUE_FIELD_SCENE_ANGLE);
    sin = FX_SinIdx(JOIN_AVENUE_FIELD_SCENE_ANGLE);
    MTX_RotX33_(&matrix0->rotation, sin, cos);
    MTX_RotX33_(&matrix1->rotation, sin, cos);
}

static BOOL JoinAvenueSceneAnim1_Update(JoinAvenueFieldScene *scene) {
    VecFx32 target;
    BOOL done = JoinAvenueSceneAnim0_Update(scene);
    SRTMatrix *matrix0 = FieldExpObj_GetActorMatrixPtr(scene->expObj, 0, 0);
    SRTMatrix *matrix1 = FieldExpObj_GetActorMatrixPtr(scene->expObj, 0, 1);

    GFL_G3DCameraGetLookatPosition(FieldCamera_GetG3DCamera(scene->camera), &target);
    matrix0->translation.x = target.x - FX32_CONST(121);
    matrix0->translation.z = target.z - FX32_CONST(200);
    matrix0->translation.y = target.y - FX32_CONST(200);
    matrix1->translation = matrix0->translation;
    return done;
}

static void JoinAvenueSceneAnim1_End(JoinAvenueFieldScene *scene) {
    JoinAvenueSceneAnim0_End(scene);
}

// Adds people to the avenue from entries, by the player's progress, the first time
static void JoinAvenueField_AddInitialEntries(JoinAvenueSystem *sys, GameData *gameData, HeapID heapId) {
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);

    if (JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_UNOPENED, NULL) == 0 &&
        JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_ENTRIES_ADDED, NULL) == 0) {
        SaveControl *save = GameData_GetSaveControl(gameData);
        JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(save);
        JoinAvenueEntry *entry;
        u32 stars;
        u8 badges;
        u8 rank;
        u32 count;
        u32 added;
        int tries;

        JoinAvenueSystem_GetEntries(sys);
        entry = JoinAvenueEntry_Create(HEAPID_TAIL(heapId));
        stars = TrainerCard_CountStars(gameData);
        badges = getBadgeCount(getTrainerGameInfoAddress(save));
        rank = MedalBox_GetRank(SaveControl_GetMedalBox(save));
        count = 0;
        if (stars < NELEMS(sInitialEntriesByStars)) {
            count += sInitialEntriesByStars[stars];
        } else {
            count += 5;
        }
        if (badges < NELEMS(sCountByBadges)) {
            count += sCountByBadges[badges];
        } else {
            count += 2;
        }
        if (rank < NELEMS(sCountByRank)) {
            count += sCountByRank[rank];
        } else {
            count += 5;
        }
        added = 0;
        tries = 0;
        while (added < count) {
            u32 result;
            JoinAvenueSystem_MakeShopEntry(sys, gameData, entry, 4, tries, heapId);
            result = JoinAvenue_Add(joinAvenue, gameData, entry, 2);
            if (result == JOIN_AVENUE_ADD_ADDED) {
                added++;
            }
            if (result == JOIN_AVENUE_ADD_FAILED || tries++ > 100) {
                break;
            }
        }
        JoinAvenueEntry_Free(entry);
        JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_ENTRIES_ADDED, 1);
    }
}

static void JoinAvenueField_AddSpecialEntry(JoinAvenueSystem *sys, GameData *gameData, HeapID heapId) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    JoinAvenueBinary *table = JoinAvenueSystem_GetRanks(sys);
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    EventWork *eventWork = GameData_GetEventWork(gameData);
    JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(save);
    BOOL add = FALSE;

    if (EventWork_FlagGet(eventWork, 2400) &&
        JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_SPECIAL_ENTRY_CHECKED, NULL) == 0) {
        JoinAvenueEntryList *entries = JoinAvenueSystem_GetEntries(sys);
        u32 i;

        add = TRUE;
        for (i = 0; i < JoinAvenueEntryList_GetCount(entries); i++) {
            JoinAvenueEntry *entry = JoinAvenueEntryList_Get(entries, i);
            if (!JoinAvenueEntry_IsEmpty(entry) &&
                JoinAvenueEntry_GetParam(entry, JOIN_AVENUE_PARAM_SHOP_KIND, NULL) == 5) {
                add = FALSE;
                break;
            }
        }
        JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_SPECIAL_ENTRY_CHECKED, 1);
    }
    if (add) {
        u16 chance = JoinAvenueBinary_Get(
            table, JoinAvenueBinary_FindRange(table, JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, NULL)), 10);
        if (JoinAvenueInfo_Random(info, 21, 100) < chance) {
            JoinAvenueEntry *entry = JoinAvenueEntry_Create(HEAPID_TAIL(heapId));
            JoinAvenueSystem_MakeShopEntry(sys, gameData, entry, 5, 0, heapId);
            if (JoinAvenue_Add(joinAvenue, gameData, entry, 2) == JOIN_AVENUE_ADD_ADDED) {
                JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_UNK_DC_13, 0);
            }
            JoinAvenueEntry_Free(entry);
        }
    }
}

void JoinAvenueField0_Setup(Field *field) {
    GameData *gameData;
    HeapID heapId;
    JoinAvenueFieldWork0 *work;
    JoinAvenueWork *joinAvenueWork;
    BOOL fill;
    JoinAvenueSave *joinAvenue;
    JoinAvenueSystemSetup systemSetup;
    JoinAvenuePeopleSetup peopleSetup;
    JoinAvenueNPCSetup npcSetup;

    heapId = Field_GetHeapID(field);
    gameData = GSYS_GetGameData(Field_GetGameSystem(field));
    SaveControl_GetJoinAvenue(GameData_GetSaveControl(gameData));
    joinAvenueWork = GameData_GetJoinAvenueWork(gameData);
    fill = FALSE;
    work = Field_AllocGimmickWorkBlock(field, 0, heapId, sizeof(JoinAvenueFieldWork0));
    joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(gameData));
    MI_CpuFill8(&systemSetup, 0, sizeof(JoinAvenueSystemSetup));
    systemSetup.occupants = getAddressOfBeginningOfOccupants(joinAvenue);
    systemSetup.list = JoinAvenue_GetPersonList(joinAvenue);
    systemSetup.list2 = NULL;
    systemSetup.entries = JoinAvenue_GetEntryList(joinAvenue);
    systemSetup.info = JoinAvenue_GetInfo(joinAvenue);
    work->sys = JoinAvenueSystem_Create(&systemSetup, joinAvenueWork, heapId);
    if (JoinAvenue_GetParam(JoinAvenueSystem_GetInfo(work->sys), JOIN_AVENUE_INFO_UNOPENED, NULL) == 0) {
        fill = TRUE;
    }

    MI_CpuFill8(&peopleSetup, 0, sizeof(JoinAvenuePeopleSetup));
    peopleSetup.mmSystem = GameData_GetMMSystem(gameData);
    peopleSetup.slots = JoinAvenueSystem_GetSlots(work->sys);
    peopleSetup.datas = JoinAvenueSystem_GetDatas(work->sys);
    peopleSetup.count = 16;
    peopleSetup.zone = 2;
    peopleSetup.shops = JoinAvenueSystem_GetShopData(work->sys);
    peopleSetup.positionOffsets = JoinAvenueSystem_GetPositionOffsets(work->sys);
    work->people = JoinAvenuePeople_Create(&peopleSetup, heapId);
    if (fill) {
        JoinAvenuePeople_CreateFromSlots(work->people);
    }

    MI_CpuFill8(&npcSetup, 0, sizeof(JoinAvenueNPCSetup));
    npcSetup.mmSystem = GameData_GetMMSystem(gameData);
    npcSetup.unk4 = 16;
    npcSetup.info = JoinAvenueSystem_GetInfo(work->sys);
    npcSetup.zone = 2;
    npcSetup.table = JoinAvenueSystem_GetShopOpenings(work->sys);
    work->npc = JoinAvenueNPC_Create(&npcSetup, heapId);
}

void JoinAvenueField0_Delete(Field *field) {
    JoinAvenueFieldWork0 *work = Field_GetGimmickWorkBlock(field, 0);
    JoinAvenueNPC_Free(work->npc);
    JoinAvenuePeople_Free(work->people);
    JoinAvenueSystem_Free(work->sys);
    Field_DeleteGimmickWorkBlock(field, 0);
}

void JoinAvenueField0_Update(Field *field) {
    JoinAvenueFieldWork0 *work = Field_GetGimmickWorkBlock(field, 0);
    JoinAvenueNPC_Update(work->npc, field);
    JoinAvenuePeople_Update(work->people, Field_GetPlayer(field));
}

JoinAvenuePeople *JoinAvenueField0_GetPeople(Field *field) {
    JoinAvenueFieldWork0 *work = Field_GetGimmickWorkBlock(field, 0);
    return work->people;
}

JoinAvenueSystem *JoinAvenueField0_GetSystem(Field *field) {
    JoinAvenueFieldWork0 *work = Field_GetGimmickWorkBlock(field, 0);
    return work->sys;
}

JoinAvenueNPC *JoinAvenueField0_GetNPC(Field *field) {
    JoinAvenueFieldWork0 *work = Field_GetGimmickWorkBlock(field, 0);
    return work->npc;
}
