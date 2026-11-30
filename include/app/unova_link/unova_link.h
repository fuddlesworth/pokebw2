#ifndef POKEBW2_APP_UNOVA_LINK_UNOVA_LINK_H
#define POKEBW2_APP_UNOVA_LINK_UNOVA_LINK_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_memory_link.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// Phases of the shared start-scene callback.
enum {
    UNOVA_SCENE_START_STEP_START = 0,
    UNOVA_SCENE_START_STEP_WAIT = 1,
    UNOVA_SCENE_START_STEP_END = 2,
};

// The distribution wrapper result; becoming idle does not prove transfer success.
enum {
    KEY_NET_DISTRIBUTION_RESULT_UNSET = 0,
    KEY_NET_DISTRIBUTION_RESULT_COMPLETED = 1,
    KEY_NET_DISTRIBUTION_RESULT_CANCELED = 2,
};

// Wi-Fi wrapper outcomes. UNSET can remain after a timeout; it does not imply an active request.
enum {
    KEY_NET_WIFI_RESULT_UNSET = 0,
    KEY_NET_WIFI_RESULT_REQUEST_ERROR = 1,
    KEY_NET_WIFI_RESULT_HTTP_ERROR = 2,
    KEY_NET_WIFI_RESULT_SERVER_ERROR = 3,
    KEY_NET_WIFI_RESULT_OK = 4,
    KEY_NET_WIFI_RESULT_WRONG_GAME = 5,
    KEY_NET_WIFI_RESULT_INVALID_ID = 6,
    KEY_NET_WIFI_RESULT_NEEDS_GAME_SYNC = 7,
};

// Values returned by the shared Yes/No menus.
enum {
    KEY_SYSTEM_YES_NO_YES = 0,
    KEY_SYSTEM_YES_NO_NUMBER = 1,
    KEY_SYSTEM_YES_NO_COUNT = 2,
};

// Actor slots in KeySystemCellActor. Slots 11 and 21 have no producer case.
// 11 and 21 are never created
enum {
    KEY_SYSTEM_ACTOR_IR_SIGNAL_LOWER = 0,
    KEY_SYSTEM_ACTOR_IR_SIGNAL_UPPER = 1,
    KEY_SYSTEM_ACTOR_CONSOLE_LOWER = 2,
    KEY_SYSTEM_ACTOR_CONSOLE_UPPER = 3,
    KEY_SYSTEM_ACTOR_LOCK_FIRST = 4,
    KEY_SYSTEM_ACTOR_LOCK_SECOND = 5,
    KEY_SYSTEM_ACTOR_LOCK_THIRD = 6,
    KEY_SYSTEM_ACTOR_CURRENT_SETTING = 7,
    KEY_SYSTEM_ACTOR_KEY = 8,
    KEY_SYSTEM_ACTOR_NAMEPLATE = 9,
    KEY_SYSTEM_ACTOR_UNLOCK_EFFECT = 10,
    KEY_SYSTEM_ACTOR_ANIMATED_LOCK = 12,
    KEY_SYSTEM_ACTOR_MEMORY_TRIPLE_TEAM = 13,
    KEY_SYSTEM_ACTOR_MEMORY_DIFFERENT_BONES_AND_DREAMS = 14,
    KEY_SYSTEM_ACTOR_MEMORY_HEARTS_DESIRE = 15,
    KEY_SYSTEM_ACTOR_MEMORY_NEW_LIGHT = 16,
    KEY_SYSTEM_ACTOR_MEMORY_TAKING_NEXT_LEVEL = 17,
    KEY_SYSTEM_ACTOR_MEMORY_WHITE_AND_BLACK = 18,
    KEY_SYSTEM_ACTOR_MEMORY_FAREWELL_BELOVED_SISTER = 19,
    KEY_SYSTEM_ACTOR_MEMORY_MEETING_FRIENDS = 20,
    KEY_SYSTEM_ACTOR_SCROLL_UP = 22,
    KEY_SYSTEM_ACTOR_SCROLL_DOWN = 23,
    KEY_SYSTEM_ACTOR_LOADING = 24,
};

// Animation sequence IDs in Key System resource14, distinct from actor slots.
enum {
    KEY_SYSTEM_ANIM_IR_SIGNAL_LOWER = 0,
    KEY_SYSTEM_ANIM_IR_SIGNAL_UPPER = 1,
    KEY_SYSTEM_ANIM_CONSOLE_LOWER_IR = 2,
    KEY_SYSTEM_ANIM_CONSOLE_UPPER_IR = 3,
    KEY_SYSTEM_ANIM_CONSOLE_LOWER_WIRELESS = 4,
    KEY_SYSTEM_ANIM_CONSOLE_UPPER_WIRELESS = 5,
    KEY_SYSTEM_ANIM_CHECKMARK = 6,
    KEY_SYSTEM_ANIM_LOCK_CLOSED = 7,
    KEY_SYSTEM_ANIM_KEY_DROP = 8,
    KEY_SYSTEM_ANIM_KEY_TURN = 9,
    KEY_SYSTEM_ANIM_NAMEPLATE = 10,
    KEY_SYSTEM_ANIM_UNLOCK_EFFECT = 11,
    KEY_SYSTEM_ANIM_LOCK_OPEN = 12,
    KEY_SYSTEM_ANIM_SCROLL_UP = 13,
    KEY_SYSTEM_ANIM_SCROLL_DOWN = 14,
    KEY_SYSTEM_ANIM_LOADING = 15,
};

// Slots in KeySystemCellActor.resources, loaded and freed by matching resource APIs.
enum {
    KEY_SYSTEM_RESOURCE_PALETTE = 0,
    KEY_SYSTEM_RESOURCE_CHARACTERS = 1,
    KEY_SYSTEM_RESOURCE_ANIMATIONS = 2,
};

// Logical screen selectors mapped to files7,9,8,10,11 in KeySystemBG_LoadScreen.
enum {
    KEY_SYSTEM_SCREEN_COMMON = 0,
    KEY_SYSTEM_SCREEN_KEYS_SENT = 1,
    KEY_SYSTEM_SCREEN_KEYS_HELD = 2,
    KEY_SYSTEM_SCREEN_DREAM_RADAR_RECEIVED = 3,
    KEY_SYSTEM_SCREEN_DREAM_RADAR_MENU = 4,
};

// Unova Link, overlay 332: the Key System, which exchanges keys with another Black 2 or White 2, Memory Link, which
// reads a Black or White save, and the Nintendo 3DS Link with Pokémon Dream Radar. None of these names is swan's.
// The ROM names every file but key_system_flow.c, whose name is a guess from the functions around it, and
// data_convert_flow.c's first two functions, which only follow from the file order

typedef struct {
    // UNOVA_LINK_MODE_*
    u32 mode;
    GameData *gameData;
    // The key to unlock: from the game clear event, the Challenge Key in Black 2 and the Easy Key in White 2, and from
    // the Key System's script command, the one the script names
    u32 key;
} UnovaLinkParam;

// Started by the game clear event or the Key System's script command, or from the start menu without a parameter
enum {
    UNOVA_LINK_MODE_GAME_CLEAR,
    UNOVA_LINK_MODE_START_MENU,
};

extern const GameProcFunctions UNOVA_LINK_PROC_FUNCTIONS;

typedef struct KeySystemWork KeySystemWork;
typedef struct KeySystemSequence KeySystemSequence;
typedef struct KeySystemScene KeySystemScene;
typedef struct KeySystemGraphic KeySystemGraphic;
typedef struct KeySystemMessageWindow KeySystemMessageWindow;
typedef struct KeySystemMenu KeySystemMenu;
typedef struct KeySystemList KeySystemList;
typedef struct KeySystemNet KeySystemNet;
typedef struct KeySystemMessageWindowGroup KeySystemMessageWindowGroup;
typedef struct KeySystemOamText KeySystemOamText;
typedef struct KeySystemScrollList KeySystemScrollList;
typedef struct KeySystemParticle KeySystemParticle;
typedef struct CygnusData CygnusData;
typedef struct CygnusAppear CygnusAppear;
typedef struct CygnusIcons CygnusIcons;

// A step of the sequence, called each frame with its own state
typedef void (*KeySystemSequenceFunction)(KeySystemSequence *seq, int *state, void *work);

// A scene: a screen that is set up, runs until main returns TRUE, and is torn down
typedef struct {
    void (*init)(void *work, HeapID heapId);
    BOOL (*main)(void *work);
    void (*exit)(void *work);
    void (*free)(void *work);
} KeySystemSceneFuncs;

// The palettes the BG fades between
#define KEY_SYSTEM_BG_PALETTE_COUNT 5

// The BG's palette fades, from one of its palettes to another
enum {
    KEY_SYSTEM_BG_FADE_NONE,
    KEY_SYSTEM_BG_FADE_0_TO_1,
    KEY_SYSTEM_BG_FADE_0_TO_2,
    KEY_SYSTEM_BG_FADE_1_TO_0,
    KEY_SYSTEM_BG_FADE_2_TO_0,
    KEY_SYSTEM_BG_FADE_3_TO_0,
    KEY_SYSTEM_BG_FADE_0_TO_3,
    KEY_SYSTEM_BG_FADE_4_TO_3,
    KEY_SYSTEM_BG_FADE_3_TO_4,
    KEY_SYSTEM_BG_FADE_0,
};

// The scrolling BG and its palette fades
typedef struct KeySystemBG KeySystemBG;

#define KEY_SYSTEM_ACTOR_COUNT 25

// The cell actors and their resources
typedef struct {
    // The palette, characters and cell animations
    u32 resources[3];
    CellActor *actors[KEY_SYSTEM_ACTOR_COUNT];
    CellActorUnit *unit;
} KeySystemCellActor;

#define KEY_SYSTEM_TAG_COUNT 5

// A value kept under a three-letter tag, such as the cursor of a menu
typedef struct {
    u32 value;
    char tag[4];
} KeySystemTag;

// A list of windows to choose from, as KeySystemList_Create creates it
typedef struct {
    u32 messageId;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
} KeySystemListItem;

#define KEY_SYSTEM_LIST_MAX 4

typedef struct {
    u32 bg;
    u32 unk04;
    u32 frameChar;
    u32 palette;
    MessageData *messageData;
    Font *font;
    u32 count;
    u32 cursor;
    KeySystemListItem items[KEY_SYSTEM_LIST_MAX];
    // Called with the index of an item, when it is chosen
    int (*select)(int index, void *arg);
    void *arg;
} KeySystemListSetup;

// A menu of choices, as KeySystemMenu_Create creates it
typedef struct {
    MessageData *messageData;
    Font *font;
    PrintQueue *printQueue;
    u32 messageIds[4];
    u32 count;
    u16 bg;
    u16 palette;
    u16 framePalette;
    u16 frameChar;
    // Whether B cancels
    BOOL cancelable;
    // What B chooses, and where the cursor starts
    u16 cancelValue;
    u16 cursor;
} KeySystemMenuSetup;

// The keys: the difficulty keys, the key that swaps Black City and White Forest, and the keys of the chambers
enum {
    KEY_SYSTEM_KEY_EASY,
    KEY_SYSTEM_KEY_CHALLENGE,
    KEY_SYSTEM_KEY_CITY,
    KEY_SYSTEM_KEY_IRON,
    KEY_SYSTEM_KEY_ICEBERG,
    KEY_SYSTEM_KEY_COUNT,
};

// The keys of a game, which two games exchange
typedef struct {
    BOOL unlocked[KEY_SYSTEM_KEY_COUNT];
    BOOL enabled[KEY_SYSTEM_KEY_COUNT];
    u32 version;
} KeySystemKeyState;

// Whether a game has a save, and its player
typedef struct {
    BOOL hasSave;
    PlayerInfo player;
} KeySystemSaveInfo;

// The list of keys to choose from
typedef struct KeySystemKeySelect {
    GameData *gameData;
    KeySystemList **list;
    KeySystemCellActor *cellActor;
    KeyInfoSave *keyInfo;
    void (*setup)(struct KeySystemKeySelect *keySelect, KeySystemListSetup *setup);
    int (*select)(int index, struct KeySystemKeySelect *keySelect);
    int result;
    int index;
} KeySystemKeySelect;

// A position in pixels
typedef struct {
    s32 x;
    s32 y;
} KeySystemPosition;

// A straight move over a number of frames
typedef struct {
    KeySystemPosition pos;
    KeySystemPosition start;
    KeySystemPosition end;
    fx32 stepX;
    fx32 stepY;
    int frame;
    int frames;
} KeySystemTween;

// A move in 3D that speeds up
typedef struct {
    VecFx32 pos;
    VecFx32 start;
    VecFx32 end;
    VecFx32 dir;
    fx32 speed;
    fx32 accel;
    int frame;
    int frames;
} KeySystemAccelMove;

// The animation of a key being unlocked
typedef struct KeySystemKeyAnim {
    KeySystemMessageWindow *messageWindow;
    KeySystemCellActor *cellActor;
    CellActor *keyActor;
    CellActor *effectActor;
    CellActor *plateActor;
    CellActor *lockActor;
    KeySystemOamText *text;
    BmpOamSystem *oamSystem;
    int state;
    u32 timer;
    u16 messageId;
    StringBuf *str;
    u32 key;
    BOOL active;
    MessageData *messageData;
    Font *font;
    KeySystemTween tween;
    KeySystemAccelMove move;
    u32 frame;
    // The animation that runs, which returns TRUE once it is done
    BOOL (*func)(struct KeySystemKeyAnim *anim);
} KeySystemKeyAnim;

// What the Memory Link reads from a Black or White save: save/memory_link_savedata.h has the layouts, which
// wb_save_convert.c fills
typedef MemoryLinkPlayer WBSavePlayer;
typedef MemoryLinkMemories WBSaveMemories;
typedef MemoryLinkData WBSaveData;

struct KeySystemWork {
    KeySystemScene *scene;
    KeySystemSequence *seq;
    KeySystemGraphic *graphic;
    UnovaLinkParam *param;
    // The message window on the upper screen
    KeySystemMessageWindow *messageWindow;
    // The window on the lower screen
    KeySystemMessageWindow *infoWindow;
    // The title of the upper screen
    KeySystemMessageWindow *titleWindow;
    KeySystemList *list;
    KeySystemMenu *menu;
    KeySystemMessageWindowGroup *messageWindowGroup;
    KeySystemScrollList *scrollList;
    Font *font;
    PrintQueue *printQueue;
    MessageData *messageData;
    WordSet *wordSet;
    KeySystemBG *bg;
    KeySystemCellActor cellActor;
    KeySystemTag tags[KEY_SYSTEM_TAG_COUNT];
    // key_system_flow.c's
    KeySystemKeySelect keySelect;
    // ov331's work, with the other save
    SaveOutside *ov331Work;
    KeyInfoSave *keyInfo;
    // The Memory Link's data in the save
    MemoryLinkSave *memoryLink;
    // The Black or White save linked
    WBSaveData *wbData;
    KeySystemNet *net;
    // key_system_flow.c's: the keys and saves of this game and of the other
    KeySystemKeyState keys;
    KeySystemKeyState partnerKeys;
    KeySystemSaveInfo saveInfo;
    KeySystemSaveInfo partnerSaveInfo;
    KeySystemKeyAnim keyAnim;
    // cygnus_flow.c's
    CygnusAppear *cygnusAppear;
    KeySystemParticle *particle;
    CygnusData *cygnusData;
    CygnusIcons *cygnusIcons;
    // The handle of the sounds that Unova Link loads ahead
    u32 preloadedSeqs;
    // The last choice of a list or menu, or the result of an exchange
    u32 choice;
    u32 timer;
    StringBuf *stringBuf;
    // Whether B can't cancel the exchange
    BOOL noCancel;
    // Whether this game is the parent of the exchange, which receives first
    BOOL isParent;
    // data_convert_flow.c's
    BOOL loggedIn;
    BOOL transferResult;
    StringBuf *enteredCode;
    StringBuf *messageStrs[2];
    void *subProcParam;
    void *wbSave;
    u8 loginBuffer[0x174];
};

// key_system_main.c
void KeySystem_SequenceFadeIn(KeySystemSequence *seq, int *state, void *work);
void KeySystem_SequenceFadeOut(KeySystemSequence *seq, int *state, void *work);
// The same as KeySystem_SequenceFadeIn, and unused
void KeySystem_SequenceFadeInUnused(KeySystemSequence *seq, int *state, void *work);
// Fades both screens out to white
void KeySystem_SequenceFadeOutWhite(KeySystemSequence *seq, int *state, void *work);
void KeySystem_SequenceEndScene(KeySystemSequence *seq, int *state, void *work);
// Says that wireless communications are off
void KeySystem_SequenceWirelessOff(KeySystemSequence *seq, int *state, void *work);
void KeySystemBG_StartFade(KeySystemBG *bg, u32 fade, u16 duration);
void KeySystemBG_LoadScreen(KeySystemBG *bg, u8 bgId, u32 screen);
CellActor *KeySystemCellActor_Create(KeySystemCellActor *cellActor, u32 id, HeapID heapId);
void KeySystemCellActor_Delete(KeySystemCellActor *cellActor, u32 id);
CellActor *KeySystemCellActor_GetActor(KeySystemCellActor *cellActor, u32 id);
u32 KeySystemCellActor_GetResource(KeySystemCellActor *cellActor, u32 id);
CellActorUnit *KeySystemCellActor_GetUnit(KeySystemCellActor *cellActor);
void KeySystemTags_Set(KeySystemTag *tags, const char *tag, u32 value);
void KeySystemTags_Remove(KeySystemTag *tags, const char *tag);
BOOL KeySystemTags_Has(KeySystemTag *tags, const char *tag);
u32 KeySystemTags_Get(KeySystemTag *tags, const char *tag);
void KeySystem_Setup(KeySystemWork *work, HeapID heapId);
void KeySystem_Teardown(KeySystemWork *work, BOOL keepSounds);
void KeySystem_CreateMessageWindow(KeySystemWork *work, HeapID heapId);
void KeySystem_FreeMessageWindow(KeySystemWork *work);
void KeySystem_CreateMessageWindowOn(KeySystemWork *work, u8 bg, HeapID heapId);
void KeySystem_FreeMessageWindowOn(KeySystemWork *work, u32 bg);
void KeySystem_FreeTitleWindow(KeySystemWork *work);
void KeySystem_CreateTitleWindow(KeySystemWork *work, u8 width, HeapID heapId);
void KeySystem_CreateInfoWindow(KeySystemWork *work, HeapID heapId);
void KeySystem_FreeInfoWindow(KeySystemWork *work);
void KeySystem_CreateYesNoMenu(KeySystemWork *work, HeapID heapId);
void KeySystem_FreeMenu(KeySystemWork *work);
void KeySystem_SequenceTop(KeySystemSequence *seq, int *state, void *work);

// key_system_graphic.c
// What KeySystemGraphic_Set3D does
#define KEY_SYSTEM_GRAPHIC_3D_ON 0
#define KEY_SYSTEM_GRAPHIC_3D_OFF 1

KeySystemGraphic *KeySystemGraphic_Create(u32 layout, HeapID heapId);
void KeySystemGraphic_Free(KeySystemGraphic *graphic);
void KeySystemGraphic_Update(KeySystemGraphic *graphic);
void KeySystemGraphic_Begin3D(KeySystemGraphic *graphic);
void KeySystemGraphic_End3D(KeySystemGraphic *graphic);
CellActorUnit *KeySystemGraphic_GetCellActorUnit(KeySystemGraphic *graphic);
void KeySystemGraphic_Set3D(KeySystemGraphic *graphic, u32 mode);

// key_system_util.c
// How a KeySystemMessageWindow prints: all at once through the print queue, or a character at a time, with the cursor
// and at the text speed, at the fast speed or without the cursor
enum {
    KEY_SYSTEM_MESSAGE_PRINT,
    KEY_SYSTEM_MESSAGE_STREAM,
    KEY_SYSTEM_MESSAGE_PRINT_WAIT_ICON,
    KEY_SYSTEM_MESSAGE_STREAM_FAST,
    // Streams without a cursor, and only finishes once KeySystemMessageWindow_CreateCursor adds one
    KEY_SYSTEM_MESSAGE_STREAM_NO_CURSOR,
    KEY_SYSTEM_MESSAGE_IDLE,
};

// Where KeySystemMessageWindow_SetPosition puts the text in its window
enum {
    KEY_SYSTEM_ALIGN_TOP_LEFT,
    KEY_SYSTEM_ALIGN_CENTER,
    KEY_SYSTEM_ALIGN_CENTER_Y,
    KEY_SYSTEM_ALIGN_RIGHT,
};

// A window of KeySystemMessageWindowGroup_Create
typedef struct {
    u16 x;
    u16 y;
    u16 width;
    u16 height;
    u32 messageId;
} KeySystemMessageWindowTemplate;

#define KEY_SYSTEM_SCROLL_LIST_MAX 12

// A list that scrolls through ov139's list, with an actor for each item
typedef struct {
    MessageData *messageData;
    Font *font;
    CellActor *arrowDown;
    CellActor *arrowUp;
    u32 messageIds[KEY_SYSTEM_SCROLL_LIST_MAX];
    u32 values[KEY_SYSTEM_SCROLL_LIST_MAX];
    CellActor *icons[KEY_SYSTEM_SCROLL_LIST_MAX];
    int count;
    u16 bg;
    u16 palette;
    u16 frameChar;
    u16 cursor;
    u16 scroll;
} KeySystemScrollListSetup;

KeySystemMessageWindow *KeySystemMessageWindow_Create(u16 bg, u16 x, u16 y, u16 width, u16 height, u16 palette,
                                                      Font *font, HeapID heapId);
void KeySystemMessageWindow_Free(KeySystemMessageWindow *win);
void KeySystemMessageWindow_Update(KeySystemMessageWindow *win);
// Prints a message or a string, KEY_SYSTEM_MSG_*
void KeySystemMessageWindow_PrintMessage(KeySystemMessageWindow *win, MessageData *messageData, u32 messageId,
                                         u32 mode);
void KeySystemMessageWindow_PrintString(KeySystemMessageWindow *win, const StringBuf *str, u32 mode);
void KeySystemMessageWindow_SetColor(KeySystemMessageWindow *win, u16 color);
void KeySystemMessageWindow_SetPosition(KeySystemMessageWindow *win, s32 x, s32 y, u32 align);
BOOL KeySystemMessageWindow_IsDone(KeySystemMessageWindow *win);
void KeySystemMessageWindow_StopWaitIcon(KeySystemMessageWindow *win);
void KeySystemMessageWindow_DrawFrame(KeySystemMessageWindow *win, u16 frameChar, u8 framePalette);
void KeySystemMessageWindow_Clear(KeySystemMessageWindow *win);
void KeySystemMessageWindow_ClearFrame(KeySystemMessageWindow *win);
void KeySystemMessageWindow_CreateCursor(KeySystemMessageWindow *win);
KeySystemMessageWindowGroup *KeySystemMessageWindowGroup_Create(const KeySystemMessageWindowTemplate *templates,
                                                                u16 count, u16 bg, u16 palette, Font *font,
                                                                MessageData *messageData, HeapID heapId);
void KeySystemMessageWindowGroup_Free(KeySystemMessageWindowGroup *group);
void KeySystemMessageWindowGroup_Update(KeySystemMessageWindowGroup *group);
BOOL KeySystemMessageWindowGroup_IsDone(KeySystemMessageWindowGroup *group);
KeySystemMenu *KeySystemMenu_Create(const KeySystemMenuSetup *setup, HeapID heapId);
KeySystemMenu *KeySystemMenu_CreateAt(const KeySystemMenuSetup *setup, u8 x, u8 y, u8 width, u8 height, HeapID heapId);
void KeySystemMenu_Free(KeySystemMenu *menu);
// Returns the chosen item, the cancel value or BMP_MENU_LIST_NULL
s32 KeySystemMenu_Update(KeySystemMenu *menu);
BOOL KeySystemMenu_UpdatePrint(KeySystemMenu *menu);
KeySystemList *KeySystemList_Create(const KeySystemListSetup *setup, HeapID heapId);
void KeySystemList_Free(KeySystemList *list);
void KeySystemList_Update(KeySystemList *list);
void KeySystemList_Draw(KeySystemList *list);
BOOL KeySystemList_IsPrinted(KeySystemList *list);
void KeySystemList_Reset(KeySystemList *list);
BOOL KeySystemList_IsDecided(KeySystemList *list);
u32 KeySystemList_GetCursor(KeySystemList *list);
BOOL KeySystemList_IsChanged(KeySystemList *list);
const KeySystemListSetup *KeySystemList_GetSetup(KeySystemList *list);
KeySystemSequence *KeySystemSequence_Create(u32 depth, void *work, KeySystemSequenceFunction func, HeapID heapId);
void KeySystemSequence_Free(KeySystemSequence *seq);
void KeySystemSequence_Run(KeySystemSequence *seq);
BOOL KeySystemSequence_IsEmpty(KeySystemSequence *seq);
void KeySystemSequence_Set(KeySystemSequence *seq, KeySystemSequenceFunction func);
void KeySystemSequence_Push(KeySystemSequence *seq, KeySystemSequenceFunction func);
// Ends the sequence
void KeySystemSequence_Reset(KeySystemSequence *seq);
void KeySystemSequence_Pop(KeySystemSequence *seq);
BOOL KeySystemSequence_IsCurrent(KeySystemSequence *seq, KeySystemSequenceFunction func);
void KeySystemSequence_AddState(KeySystemSequence *seq, int add);
void KeySystemSequence_PopTo(KeySystemSequence *seq, KeySystemSequenceFunction func);
KeySystemScene *KeySystemScene_Create(void *work, HeapID heapId);
void KeySystemScene_Free(KeySystemScene *scene);
void KeySystemScene_Update(KeySystemScene *scene);
void KeySystemScene_Start(KeySystemScene *scene, const KeySystemSceneFuncs *funcs, HeapID heapId);
void KeySystemScene_RequestEnd(KeySystemScene *scene);
BOOL KeySystemScene_IsIdle(KeySystemScene *scene);
void KeySystemScene_Abort(KeySystemScene *scene);
KeySystemOamText *KeySystemOamText_Create(const CellActorSetup *setup, u16 width, u16 height, u32 palette,
                                          u8 paletteOffset, u32 surface, BmpOamSystem *oamSystem, HeapID heapId);
void KeySystemOamText_Free(KeySystemOamText *text);
void KeySystemOamText_Print(KeySystemOamText *text, MessageData *messageData, u32 messageId, Font *font);
void KeySystemOamText_SetColor(KeySystemOamText *text, u16 color);
void KeySystemOamText_Update(KeySystemOamText *text);
BOOL KeySystemOamText_IsDone(KeySystemOamText *text);
BmpOamActor *KeySystemOamText_GetActor(KeySystemOamText *text);
void KeySystemTween_Init(KeySystemTween *tween, const KeySystemPosition *start, const KeySystemPosition *end,
                         int frames);
// Returns TRUE once the move is done
BOOL KeySystemTween_Update(KeySystemTween *tween);
void KeySystemTween_GetPosition(const KeySystemTween *tween, CellActorPosition *pos);
void KeySystemAccelMove_Init(KeySystemAccelMove *move, const KeySystemPosition *start, const KeySystemPosition *end,
                             fx32 speed, int frames);
BOOL KeySystemAccelMove_Update(KeySystemAccelMove *move);
void KeySystemAccelMove_GetPosition(const KeySystemAccelMove *move, CellActorPosition *pos);
KeySystemScrollList *KeySystemScrollList_Create(const KeySystemScrollListSetup *setup, HeapID heapId);
void KeySystemScrollList_Free(KeySystemScrollList *list);
// Returns the value of the chosen item, or FRAMELIST_NONE
u32 KeySystemScrollList_Update(KeySystemScrollList *list);
BOOL KeySystemScrollList_Start(KeySystemScrollList *list);
void KeySystemScrollList_GetPosition(KeySystemScrollList *list, u32 *cursor, u32 *top);
KeySystemParticle *KeySystemParticle_Create(HeapID heapId);
void KeySystemParticle_Free(KeySystemParticle *particle);
void KeySystemParticle_Load(KeySystemParticle *particle, u32 arcId, u32 fileId, HeapID heapId);
void KeySystemParticle_Emit(KeySystemParticle *particle, int resourceId);
// Blends two palettes by the cosine of angle and uploads the result
void KeySystem_BlendPalette(u32 type, u16 *dest, u16 angle, u32 palette, const u16 *from, const u16 *to);
// Loads a message, formatted with the word set
StringBuf *KeySystem_LoadFormattedString(WordSet *wordSet, MessageData *messageData, u32 messageId, HeapID heapId);

// key_system_net.c
// The connection a KeySystemNet runs
enum {
    KEY_SYSTEM_NET_MODE_NONE,
    KEY_SYSTEM_NET_MODE_WIRELESS,
    KEY_SYSTEM_NET_MODE_OV181,
    KEY_SYSTEM_NET_MODE_WIFI,
    KEY_SYSTEM_NET_MODE_COUNT,
};

// What KeySystemNet_Request starts
enum {
    KEY_SYSTEM_NET_REQUEST_CONNECT,
    KEY_SYSTEM_NET_REQUEST_DISCONNECT,
    KEY_SYSTEM_NET_REQUEST_CANCEL,
    KEY_SYSTEM_NET_REQUEST_SEND,
    KEY_SYSTEM_NET_REQUEST_SYNC,
    KEY_SYSTEM_NET_REQUEST_OV181_START,
    KEY_SYSTEM_NET_REQUEST_OV181_END,
    KEY_SYSTEM_NET_REQUEST_WIFI_POST,
    KEY_SYSTEM_NET_REQUEST_WIFI_GET,
    KEY_SYSTEM_NET_REQUEST_COUNT,
};

// What KeySystemNet_GetState returns: the step that runs
enum {
    KEY_SYSTEM_NET_STATE_IDLE,
    KEY_SYSTEM_NET_STATE_CONNECTING,
    KEY_SYSTEM_NET_STATE_DISCONNECTING,
    KEY_SYSTEM_NET_STATE_CONNECTED,
    KEY_SYSTEM_NET_STATE_SENDING,
    KEY_SYSTEM_NET_STATE_SYNCING,
    KEY_SYSTEM_NET_STATE_CANCELING,
    KEY_SYSTEM_NET_STATE_OV181,
    KEY_SYSTEM_NET_STATE_OV181_END,
    KEY_SYSTEM_NET_STATE_WIFI_POST,
    KEY_SYSTEM_NET_STATE_WIFI_GET,
    KEY_SYSTEM_NET_STATE_COUNT,
};

// What KeySystemNet_CheckError returns
#define KEY_SYSTEM_NET_ERROR_NONE 0
#define KEY_SYSTEM_NET_ERROR 2

// The parameters of KEY_SYSTEM_NET_REQUEST_SEND
typedef struct {
    const void *data;
    u32 size;
} KeySystemNetSend;

// Called when infrared ends before the wireless handover, for KEY_SYSTEM_NET_REQUEST_CONNECT
typedef struct {
    void *arg;
    void (*func)(void *arg);
} KeySystemNetCallback;

// The parameters of KEY_SYSTEM_NET_REQUEST_OV181_START, the texts that the other system shows, and its result
typedef struct {
    StringBuf *text;
    StringBuf *title;
    u32 result;
} KeySystemNetOv181Start;

// The results of KEY_SYSTEM_NET_REQUEST_OV181_END: the save data the other system sent
typedef struct {
    BOOL done;
    u32 result;
    void *data;
} KeySystemNetOv181End;

// The parameters of KEY_SYSTEM_NET_REQUEST_WIFI_POST, the save's ID and where its data goes, and its result
typedef struct {
    u32 id;
    u32 result;
    void *buffer;
    u32 size;
} KeySystemNetWifiPost;

// The results of KEY_SYSTEM_NET_REQUEST_WIFI_GET
typedef struct {
    // The ACCOUNT_PLAYSTATUS response contains a u16, promoted into this u32.
    u32 playStatus;
    u32 result;
} KeySystemNetWifiGet;

// The parameters and results of a request
typedef union {
    KeySystemNetSend send;
    KeySystemNetCallback callback;
    KeySystemNetOv181Start ov181;
    KeySystemNetOv181End ov181End;
    KeySystemNetWifiPost wifi;
    KeySystemNetWifiGet wifiGet;
    u8 raw[0x100];
} KeySystemNetRequest;

KeySystemNet *KeySystemNet_Create(GameData **gameData, HeapID heapId);
void KeySystemNet_Free(KeySystemNet *net);
void KeySystemNet_Update(KeySystemNet *net);
void KeySystemNet_SetMode(KeySystemNet *net, u32 mode);
// Starts a request, with its parameters, the first fields of a KeySystemNetRequest
void KeySystemNet_Request(KeySystemNet *net, u32 request, const void *params);
u32 KeySystemNet_GetState(KeySystemNet *net);
BOOL KeySystemNet_GetReceived(KeySystemNet *net, void *dest, u32 size);
u32 KeySystemNet_CheckError(KeySystemNet *net);
// Ends the connection after an error
void KeySystemNet_Reset(KeySystemNet *net);
void KeySystemNet_SetBuffer(KeySystemNet *net, void *buffer);
void KeySystemNet_SetNoErrorCheck(KeySystemNet *net, BOOL noErrorCheck);
void KeySystemNet_SetErrorCallback(KeySystemNet *net, void (*callback)(void *work), void *work);
// The request's parameters and results
KeySystemNetRequest *KeySystemNet_GetRequest(KeySystemNet *net);

// key_system_flow.c (a guessed name)
void KeySystemFlow_Init(KeySystemWork *work, HeapID heapId);
void KeySystemFlow_Exit(KeySystemWork *work);
void KeySystemFlow_SequenceGameClear(KeySystemSequence *seq, int *state, void *work);
void KeySystemFlow_SequenceMenu(KeySystemSequence *seq, int *state, void *work);

// data_convert_flow.c
void DataConvert_Init(KeySystemWork *work, HeapID heapId);
void DataConvert_SequenceMenu(KeySystemSequence *seq, int *state, void *work);

// wb_save_block.c (a guessed name)
void *WBSaveBlock_Get(void *save, int block);

// wb_save_convert.c
WBSaveData *WBSaveConvert_Create(void *save, HeapID heapId);

// cygnus_flow.c
void CygnusFlow_Init(KeySystemWork *work, HeapID heapId);
void CygnusFlow_Exit(KeySystemWork *work);
void CygnusFlow_SequenceMenu(KeySystemSequence *seq, int *state, void *work);

#endif // POKEBW2_APP_UNOVA_LINK_H
