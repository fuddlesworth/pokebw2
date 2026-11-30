#include "types.h"
#include "app/ui/ui_touch_bar.h"
#include "communication/union/union_message.h"
#include "constants/arc.h"
#include "constants/language.h"
#include "constants/pokemon.h"
#include "constants/regulations.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_state.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "struct_decls.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/net/net_define.h"
#include "system/net/net_union_view.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_trainer_data.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_menu_work.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/wifi_club.h"
#include "text/system/wifi_error.h"
#include "wifi/battle_match/battle_match_p2p_match.h"
#include "wifi/battle_match/battle_match_p2p_match_net.h"
#include "wifi/battle_match/battle_match_p2p_match_room.h"
#include "wifi/battle_match/battle_match_status.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/wifi_club.h"

// The Wi-Fi Club's match board: the room where the player meets the friends who are online, the friend list of the
// lower screen, and the states of calling a friend, of choosing what to play and of leaving for the game. The ROM has
// no name for this file: it is named after the older games' wifi_p2pmatch.c, and its names are ours

#define WIFI_P2P_MATCH_HEAP 0x21
// How many friends the friend list holds
#define WIFI_P2P_MATCH_MEMBER_MAX 32
// The characters of the room: the friends and the player
#define WIFI_P2P_MATCH_OBJ_MAX 33
#define WIFI_P2P_MATCH_MENU_CURSOR_NUMBER 6
// How many friends a page of the lower screen shows, in two columns
#define WIFI_P2P_MATCH_VIEW_FRIEND_NUMBER 8

// The status a player shows the friends (WIFI_STATUS_GetWifiStatus)
enum {
    // Not in the Wi-Fi Club
    WIFI_P2P_MATCH_STATUS_NONE,
    WIFI_P2P_MATCH_STATUS_WAIT,
    // Waits for a friend to join the game mode
    WIFI_P2P_MATCH_STATUS_RECRUIT,
    WIFI_P2P_MATCH_STATUS_CALL,
    WIFI_P2P_MATCH_STATUS_PLAYING,
};

// The timing number both sides wait for before the state they agreed on
#define WIFI_P2P_MATCH_TIMING_SEQUENCE 0x1b

// The list menus, which index of WifiP2PMatchWork.menuCursor keeps their cursor
enum {
    WIFI_P2P_MATCH_MENU_BATTLE_RULES,
    WIFI_P2P_MATCH_MENU_BATTLE_MODE,
    WIFI_P2P_MATCH_MENU_BATTLE_RULE,
    WIFI_P2P_MATCH_MENU_SHOOTER,
    WIFI_P2P_MATCH_MENU_STATUS,
    // Opens lower on the screen, under the party window
    WIFI_P2P_MATCH_MENU_PARTY,
};

// What WifiP2PMatch_DrawRulesWindow prints above the rules
enum {
    WIFI_P2P_MATCH_RULES_BATTLE_TYPE,
    // Nothing, in a window two rows shorter
    WIFI_P2P_MATCH_RULES_SHORT,
    WIFI_P2P_MATCH_RULES_PARTY,
    WIFI_P2P_MATCH_RULES_BATTLE_BOX,
};

// What a button of the lower screen shows (the column of its screen data)
enum {
    WIFI_P2P_MATCH_VIEW_BUTTON_MALE,
    WIFI_P2P_MATCH_VIEW_BUTTON_FEMALE,
    WIFI_P2P_MATCH_VIEW_BUTTON_NONE,
};

// The states, which are indices of sWifiP2PMatchSequenceFuncs
enum {
    WIFI_P2P_MATCH_SEQUENCE_INIT,
    WIFI_P2P_MATCH_SEQUENCE_RECONNECT_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_RECONNECT_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_RECONNECT_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_CONNECT_START,
    WIFI_P2P_MATCH_SEQUENCE_BG_PRIORITY,
    WIFI_P2P_MATCH_SEQUENCE_CONNECT_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_USER_INFO_NOTICE,
    WIFI_P2P_MATCH_SEQUENCE_USER_INFO_NOTICE_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_LOGIN_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_ROOM_START,
    WIFI_P2P_MATCH_SEQUENCE_ROOM,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_TOGGLE_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_CALL_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_INVITED,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_INVITED_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_START,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_END_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_END_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED,
    WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR,
    WIFI_P2P_MATCH_SEQUENCE_NONE16,
    WIFI_P2P_MATCH_SEQUENCE_NONE17,
    WIFI_P2P_MATCH_SEQUENCE_NONE18,
    WIFI_P2P_MATCH_SEQUENCE_RETURN_TO_ROOM,
    WIFI_P2P_MATCH_SEQUENCE_END,
    WIFI_P2P_MATCH_SEQUENCE_NO_FRIEND_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_RECRUIT_MENU_START,
    WIFI_P2P_MATCH_SEQUENCE_RECRUIT_MENU,
    WIFI_P2P_MATCH_SEQUENCE_RECRUIT_MENU_OLD,
    WIFI_P2P_MATCH_SEQUENCE_RECRUIT_STOP_ASK,
    WIFI_P2P_MATCH_SEQUENCE_RECRUIT_STOP_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_RECRUIT_STOP_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_FRIEND_SELECT,
    WIFI_P2P_MATCH_SEQUENCE_FRIEND_MENU_INIT,
    WIFI_P2P_MATCH_SEQUENCE_RECRUITING_FRIEND_MENU,
    WIFI_P2P_MATCH_SEQUENCE_JOIN_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_DUMMY26,
    WIFI_P2P_MATCH_SEQUENCE_DUMMY27,
    WIFI_P2P_MATCH_SEQUENCE_FRIEND_CONNECTED,
    WIFI_P2P_MATCH_SEQUENCE_NEGOTIATION_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_SEND_PLAYER_INFO,
    WIFI_P2P_MATCH_SEQUENCE_CONNECT_DATA_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_CONNECT_TIMING,
    WIFI_P2P_MATCH_SEQUENCE_CONNECT_END,
    WIFI_P2P_MATCH_SEQUENCE_FRIEND_DETAIL_INIT,
    WIFI_P2P_MATCH_SEQUENCE_FRIEND_DETAIL_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_FRIEND_DETAIL_END,
    WIFI_P2P_MATCH_SEQUENCE_EXIT_YES_NO_INIT,
    WIFI_P2P_MATCH_SEQUENCE_EXIT_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_DISCONNECT,
    WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_END,
    WIFI_P2P_MATCH_SEQUENCE_RETRY_YES_NO_INIT,
    WIFI_P2P_MATCH_SEQUENCE_RETRY_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_CHANGE_YES_NO_INIT,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_CHANGE_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_DUMMY3_A,
    WIFI_P2P_MATCH_SEQUENCE_DUMMY3_B,
    WIFI_P2P_MATCH_SEQUENCE_USER_DATA_SAVE_START,
    WIFI_P2P_MATCH_SEQUENCE_JOIN_TIMEOUT,
    WIFI_P2P_MATCH_SEQUENCE_USER_DATA_SAVE,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_CALL_START,
    WIFI_P2P_MATCH_SEQUENCE_WAITING_FRIEND_MENU,
    WIFI_P2P_MATCH_SEQUENCE_CONNECTED,
    WIFI_P2P_MATCH_SEQUENCE_PLAY_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_PLAY_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_MESSAGE,
    WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_MENU_OPEN,
    WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_MENU,
    WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_TIMING_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_CANCEL_RESET,
    WIFI_P2P_MATCH_SEQUENCE_ASK_VOICE_CHAT,
    WIFI_P2P_MATCH_SEQUENCE_ASK_XTRANSCEIVER,
    WIFI_P2P_MATCH_SEQUENCE_ASK_TRADE,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU_START,
    WIFI_P2P_MATCH_SEQUENCE_ANSWER_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_ANSWER_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_START_GAME,
    WIFI_P2P_MATCH_SEQUENCE_SEND_START_GAME,
    WIFI_P2P_MATCH_SEQUENCE_SEND_CANCEL_RESET,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_MODE_MENU_START,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_MODE_MENU,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_RULE_MENU_START,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_RULE_MENU,
    WIFI_P2P_MATCH_SEQUENCE_SHOOTER_MENU_START,
    WIFI_P2P_MATCH_SEQUENCE_SHOOTER_MENU,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_DECIDE,
    WIFI_P2P_MATCH_SEQUENCE_RULES_SHOW,
    WIFI_P2P_MATCH_SEQUENCE_RULES_SHOW_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_SHOW,
    WIFI_P2P_MATCH_SEQUENCE_UNUSED5_F,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_CHECK_PARTY,
    WIFI_P2P_MATCH_SEQUENCE_REGULATION_FAIL_PARTY,
    WIFI_P2P_MATCH_SEQUENCE_PARTY_SELECT_START,
    WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU_START,
    WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU,
    WIFI_P2P_MATCH_SEQUENCE_PARTY_SEND,
    WIFI_P2P_MATCH_SEQUENCE_PARTY_SEND_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_START_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_START,
    WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU_FAIL_PARTY,
    WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU_FAIL_BATTLE_BOX,
    WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU_FAIL_END,
    WIFI_P2P_MATCH_SEQUENCE_PLAY_AGAIN_ASK,
    WIFI_P2P_MATCH_SEQUENCE_PLAY_AGAIN_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_PLAY_AGAIN_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_MESSAGE_KEY_WAIT_TO_ROOM,
    WIFI_P2P_MATCH_SEQUENCE_BACK_TO_ROOM,
    WIFI_P2P_MATCH_SEQUENCE_GAME_START,
    WIFI_P2P_MATCH_SEQUENCE_GAME_START_FAIL_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_RECRUIT_START,
    WIFI_P2P_MATCH_SEQUENCE_JOIN_FRIEND,
    WIFI_P2P_MATCH_SEQUENCE_REGULATION_FAIL_BATTLE_BOX,
    WIFI_P2P_MATCH_SEQUENCE_REGULATION_FAIL_END,
    WIFI_P2P_MATCH_SEQUENCE_RETURN_FROM_GAME,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_MESSAGE_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_YES_NO_GO,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DIFF_MESSAGE,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DIFF_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DIFF_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_SEND,
    WIFI_P2P_MATCH_SEQUENCE_REGULATION_SEND,
    WIFI_P2P_MATCH_SEQUENCE_REGULATION_SEND_END,
    WIFI_P2P_MATCH_SEQUENCE_RECRUIT_MENU_MESSAGE,
    WIFI_P2P_MATCH_SEQUENCE_REFUSED_MESSAGE,
    WIFI_P2P_MATCH_SEQUENCE_SEND_REFUSED_MESSAGE,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DIFF_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_SEND_CONNECT_DATA,
    WIFI_P2P_MATCH_SEQUENCE_CALL_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_CALL_CANCEL_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING,
    WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE,
    WIFI_P2P_MATCH_SEQUENCE_PLAY_AGAIN_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_GO_DISCONNECT,
    WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_START,
    WIFI_P2P_MATCH_SEQUENCE_DECLINED_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_DECLINED,
    WIFI_P2P_MATCH_SEQUENCE_CUT_CONNECTION,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_END_SEND,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_END_TIMING,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_ENDED_MESSAGE,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT,
    WIFI_P2P_MATCH_SEQUENCE_TRADE_REFUSED_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_UNABLE_MESSAGE,
    WIFI_P2P_MATCH_SEQUENCE_PARTY_SEND_TIMING,
    WIFI_P2P_MATCH_SEQUENCE_CANCEL_MESSAGE,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_STOP_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_TALK_END_TIMING,
    WIFI_P2P_MATCH_SEQUENCE_TALK_END_TIMING_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_REGULATION_FAIL_KEY_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_ROOM_MESSAGE,
    WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DISCONNECT_TIMING,
    WIFI_P2P_MATCH_SEQUENCE_CAMERA_NOTICE_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_CAMERA_NOTICE_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_CONNECT_FRIEND_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_CONNECT_FRIEND_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_NO_CAMERA_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_NO_CAMERA_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_ANSWER_NO_CAMERA_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_ANSWER_NO_CAMERA_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_DECLINE_RESET,
    WIFI_P2P_MATCH_SEQUENCE_DECLINE_MESSAGE,
    WIFI_P2P_MATCH_SEQUENCE_RETURN_YES_NO_START,
    WIFI_P2P_MATCH_SEQUENCE_RETURN_YES_NUMBER,
    WIFI_P2P_MATCH_SEQUENCE_RETURN_TIMING_WAIT,
    WIFI_P2P_MATCH_SEQUENCE_RECRUIT_START,
    WIFI_P2P_MATCH_SEQUENCE_MAX = 0xb5,
};

// Which stored rule settings LoadRegulation reads.
enum {
    WIFI_P2P_MATCH_REGULATION_WORK,
    WIFI_P2P_MATCH_REGULATION_PARENT,
};

// The party menu's two choices.
enum {
    WIFI_P2P_MATCH_PARTY_SOURCE_PARTY,
    WIFI_P2P_MATCH_PARTY_SOURCE_BATTLE_BOX,
};

enum {
    WIFI_P2P_MATCH_FRIEND_MENU_CONNECT = 1,
    WIFI_P2P_MATCH_FRIEND_MENU_DETAIL,
};

// The lower screen's list and detail states.
enum {
    WIFI_P2P_MATCH_DETAIL_LIST,
    WIFI_P2P_MATCH_DETAIL_OPEN_REQUEST,
    WIFI_P2P_MATCH_DETAIL_OPEN,
    WIFI_P2P_MATCH_DETAIL_LOCKED,
};

enum {
    WIFI_P2P_MATCH_FRIEND_NONE,
    WIFI_P2P_MATCH_FRIEND_ONLINE,
    WIFI_P2P_MATCH_FRIEND_IN_ROOM,
};

// An index into the friend's activity message tables.
enum {
    WIFI_P2P_MATCH_ACTIVITY_BUSY,
    WIFI_P2P_MATCH_ACTIVITY_TRADE,
    WIFI_P2P_MATCH_ACTIVITY_XTRANSCEIVER,
    WIFI_P2P_MATCH_ACTIVITY_VOICE_CHAT,
    WIFI_P2P_MATCH_ACTIVITY_BATTLE,
};

// The cells of the activity icon sheet.
enum {
    WIFI_P2P_MATCH_ICON_CALL = 1,
    WIFI_P2P_MATCH_ICON_WAIT,
    WIFI_P2P_MATCH_ICON_VOICE_CHAT,
    WIFI_P2P_MATCH_ICON_RECRUIT_VOICE_CHAT,
    WIFI_P2P_MATCH_ICON_XTRANSCEIVER,
    WIFI_P2P_MATCH_ICON_RECRUIT_XTRANSCEIVER,
    WIFI_P2P_MATCH_ICON_BATTLE,
    WIFI_P2P_MATCH_ICON_RECRUIT_BATTLE,
    WIFI_P2P_MATCH_ICON_TRADE,
    WIFI_P2P_MATCH_ICON_RECRUIT_TRADE,
    WIFI_P2P_MATCH_ICON_VOICE_CHAT_OFF,
    WIFI_P2P_MATCH_ICON_UNKNOWN_MODE = 14,
    WIFI_P2P_MATCH_ICON_NONE,
};

#define WIFI_P2P_MATCH_CALL_CHECK_DISABLED 0xff
#define WIFI_P2P_MATCH_PAIR_SIZE 2

enum {
    WIFI_P2P_MATCH_PROC_END = 2,
};

enum {
    WIFI_P2P_MATCH_BGM_NORMAL = 1,
    WIFI_P2P_MATCH_BGM_QUIET = 4,
};

// An option of a list menu: its message in the match board's bank and its value
typedef struct {
    u32 msg;
    s32 value;
} WifiP2PMatchMenuOption;

// What the child sends the parent when the connection is made (command 0xa03)
typedef struct {
    u16 gameMode;
    // Whether the sender uses voice chat
    u16 voiceChat;
    u32 regulationCode;
} WifiP2PMatchConnectData;

// The graphics of the status icons
typedef struct {
    void *scrnBuf;
    NNSG2dScreenData *scrn;
    void *charBuf;
    NNSG2dCharacterData *character;
    // The icons' characters on BG 1 and, for the lower screen, on BG 6
    u32 bg1Chars;
    u32 bg6Chars;
} WifiP2PMatchIcon;

// The friend list of the lower screen: a page of eight buttons, and a friend's details when a button is touched
typedef struct {
    WordSet *wordSet;
    void *buttonScrnBuf;
    NNSG2dScreenData *buttonScrn;
    void *backScrnBuf;
    NNSG2dScreenData *backScrn;
    u32 padding14;
    // NULL while the view does not exist
    ButtonManager *buttonManager;
    // What is known of each friend, by friend number - 1: 0 nothing, 1 registered, 2 in the room
    u8 friendState[WIFI_P2P_MATCH_MEMBER_MAX];
    u8 page;
    // The friend number of the button that was touched, 0 if none
    u8 touchFriendNumber;
    u8 buttonFrame;
    // 0 for the list, 1 when a friend's details were asked for, 2 and 3 while they are shown
    u8 detailMode;
    u8 padding40;
    u8 redrawButtons;
    u8 buttonAnimCount;
    u8 lastTouchFriendNumber;
    BOOL redrawAll;
    BmpWindow *nameWindow[WIFI_P2P_MATCH_VIEW_FRIEND_NUMBER];
    BmpWindow *statusWindow[WIFI_P2P_MATCH_VIEW_FRIEND_NUMBER][2];
    BmpWindow *detailWindow[2];
    u8 paddingB0[0x44];
} WifiP2PMatchView;

typedef struct {
    TCB *vblankTcb;
    WifiList *wifiList;
    // The player's status, which event_wificlub.c keeps (WifiClubData.buffer)
    WifiStatus *myStatus;
    u8 paddingC[4];
    // The friend numbers (index + 1) of the friends who are in the room, packed from the start and ended by 0, and
    // what it was a frame ago
    u8 index2Number[WIFI_P2P_MATCH_MEMBER_MAX];
    u8 index2NoBackup[WIFI_P2P_MATCH_MEMBER_MAX];
    // What each friend's status last said
    u8 matchStatus[WIFI_P2P_MATCH_MEMBER_MAX];
    u8 matchGameMode[WIFI_P2P_MATCH_MEMBER_MAX];
    u8 matchVoiceChat[WIFI_P2P_MATCH_MEMBER_MAX];
    // Nothing in this file creates these two: they are only freed
    ListMenuOption *subMenuOptions;
    BmpMenuList *subList;
    ListMenuOption *menuOptions;
    BmpMenuList *list;
    SaveControl *save;
    GameData *gameData;
    PokemonParty *party;
    // The Battle Box as a party, NULL if it is empty
    PokemonParty *battleBoxParty;
    u8 paddingD0[8];
    TrainerDataSave *trainerData;
    WordSet *wordSet;
    MessageData *messageData;
    // The messages about Nintendo WFC
    MessageData *systemMessageData;
    Font *font;
    Font *smallFont;
    // Where a message is loaded, and where it is expanded for printing
    StringBuf *expStringBuf;
    StringBuf *talkString;
    StringBuf *titleString;
    StringBuf *extraText;
    WaitIcon *waitIcon;
    u32 padding104;
    BmpMenu *yesNoMenu;
    u32 padding10C;
    CellActorUnit *cellActorUnit;
    CellActorRenderer *cellActorRenderer;
    // The icons of the party's Pokémon, then of the Battle Box's
    u32 pokemonIconChars[12];
    u32 pokemonIconPalette;
    u32 pokemonIconCellAnims;
    CellActor *pokemonIcons[12];
    // The friend's trainer on the details page
    CellActor *trainerActor;
    u32 trainerChars;
    u32 trainerPalette;
    u32 trainerCellAnims;
    BmpWindow *messageWindow;
    // The player's name and status
    BmpWindow *myInfoWindow;
    BmpWindow *titleWindow;
    // The window of the messages about Nintendo WFC, and of a battle's rules
    BmpWindow *systemMessageWindow;
    BmpWindow *subWindow;
    BmpWindow *listWindow;
    BmpWindow *extraWindow;
    PrintWindow listPrintWindow;
    PrintQueue *listPrintQueue;
    PrintQueue *printQueue;
    PrintStream *printStream;
    TCBExManager *tcbManager;
    // The frames left for a called friend to answer
    s32 callTimer;
    // The frames the player has been in the room since the last connection
    s32 roomFrames;
    // The state: an index of sWifiP2PMatchSequenceFuncs
    int seq;
    // What the proc returns to event_wificlub.c (WifiClubData.mode)
    u32 endSequence;
    u32 padding1D4;
    u32 initMode;
    s32 padding1DC;
    s32 timer;
    u32 padding1E4;
    u32 userInfoNoticePending;
    u32 padding1EC;
    // The net ID of the friend who is connecting, -1 if none
    s32 preConnect;
    // The game mode each machine sent on connecting, by net ID
    u16 connectGameMode[0x20];
    // Each list menu's cursor
    u16 menuCursor[WIFI_P2P_MATCH_MENU_CURSOR_NUMBER];
    u16 menuCursorType;
    // The friend number (index + 1) of the partner
    u16 friendNumber;
    u16 retryingNegotiation;
    // What the player chose in the game mode menu
    u16 gameModeChoice;
    WifiClubData *parent;
    // A copy of the partner's status
    WifiStatus targetStatus;
    AppPrintSystemCommon printCommon;
    WifiMatchRoom room;
    MatchRoomMoveOBJ *moveObj[WIFI_P2P_MATCH_OBJ_MAX];
    WifiP2PMatchIcon icon;
    WifiP2PMatchView view;
    u32 padding9A4;
    u32 viewBgChars;
    TouchBar *touchBar;
    KeyCursor *keyCursor;
    // Whether the player's character is kept from moving
    BOOL roomPaused;
    // Nothing in this file reaches these bytes
    u8 padding9B8[0x970];
    u16 ready;
    // How many friends the friend list has
    u16 friendCount;
    // Which of the three states that ask for a game mode ran
    u16 modeSequence;
    u16 padding132E;
    u32 listFrameChars;
    u32 talkFrameChars;
    u32 subFrameChars;
    u32 padding133C;
    // The fade of the music's volume
    u8 bgmVolume;
    u8 bgmVolumeStart;
    u8 bgmVolumeTarget;
    u8 bgmFadeFrames;
    RegulationPrintMessage *regulationPrintMessage;
    Regulation *regulation;
    // The battle chosen: single, double, triple or rotation, and no restrictions or flat
    u16 battleMode;
    u16 battleRule;
    u8 lastPicked;
    u8 calledFriendNumber;
    u8 voiceChatChangeGameMode;
    // The state both sides go to next, which state 0x8b sends, and the one the partner sent
    u8 sendSequence;
    u8 partyMenuCursorRow;
    u8 cancelReceived;
    u8 voiceChatOverridePlusOne;
    u8 recvSequence;
    u8 closeFlag;
    u8 padding1359;
    // Set after the player selects a friend, and cleared when returning to the room
    u8 friendSelected;
    u8 padding135B[5];
    // How the connection was made: 3 and 4 for the two sides of a pair that chooses what to play
    u32 result;
} WifiP2PMatchWork;

typedef int (*WifiP2PMatchSequenceFunction)(WifiP2PMatchWork *work, int seq);

static void WifiP2PMatch_YesNoStart(WifiP2PMatchWork *work);
static u32 WifiP2PMatch_YesNoMain(WifiP2PMatchWork *work);
static void WifiP2PMatch_SetFriendNameWord(WifiP2PMatchWork *work, int friendIndex);
static BmpWindow *WifiP2PMatch_FreeWindow(BmpWindow *window);
static void WifiP2PMatch_FreeWaitIcon(WifiP2PMatchWork *work);
static void WifiP2PMatch_EndMessage(WifiP2PMatchWork *work);
static BOOL WifiP2PMatch_IsMessageEnd(WifiP2PMatchWork *work);
static void WifiP2PMatch_PrintMessageCore(WifiP2PMatchWork *work, u32 messageId, BOOL systemMessage, BOOL stream);
static void WifiP2PMatch_PrintMessage(WifiP2PMatchWork *work, u32 messageId, BOOL systemMessage);
static void WifiP2PMatch_PrintMessageNow(WifiP2PMatchWork *work, u32 messageId, BOOL systemMessage);
static void WifiP2PMatch_PrintSystemMessage(WifiP2PMatchWork *work, u32 messageId);
static void WifiP2PMatch_GameModeMenuPrintCallback(BmpMenuList *list, s32 value, u8 y);
static void WifiP2PMatch_OpenListMenu(WifiP2PMatchWork *work, BmpMenuListHeader *header,
                                      WifiP2PMatchMenuOption *options, int count, int type, int width);
static void WifiP2PMatch_OpenGameModeMenu(WifiP2PMatchWork *work);
static void WifiP2PMatch_OpenFriendMenu(WifiP2PMatchWork *work);
static void WifiP2PMatch_DrawMyInfo(WifiP2PMatchWork *work);
static void WifiP2PMatch_DrawTitle(WifiP2PMatchWork *work);
static void WifiP2PMatch_FreeWindows(WifiP2PMatchWork *work);
static void WifiP2PMatch_InitMessages(WifiP2PMatchWork *work);
static void WifiP2PMatch_ExitMessages(WifiP2PMatchWork *work);
static void WifiP2PMatch_RedrawFriendDetail(WifiP2PMatchWork *work, HeapID heapId);
static void WifiP2PMatch_OpenFriendDetail(WifiP2PMatchWork *work, HeapID heapId);
static void WifiP2PMatch_CreateTrainerActor(WifiP2PMatchWork *work, int friendIndex, u32 heapId);
static void WifiP2PMatch_FreeTrainerActor(WifiP2PMatchWork *work);
static void WifiP2PMatch_CreateTouchBar(WifiP2PMatchWork *work, HeapID heapId);
static void WifiP2PMatch_FreeTouchBar(WifiP2PMatchWork *work);
static void WifiP2PMatch_ReloadViewScreen(WifiP2PMatchWork *work);
static void WifiP2PMatch_DrawFriendDetail(WifiP2PMatchWork *work, u32 heapId);
static int WifiP2PMatch_GetStatusMessage(u32 status, u32 gameMode, u32 *color);
static void WifiP2PMatch_OpenBattleRulesMenu(WifiP2PMatchWork *work, BOOL fromParent);
static void WifiP2PMatch_OpenBattleModeMenu(WifiP2PMatchWork *work);
static void WifiP2PMatch_OpenBattleRuleMenu(WifiP2PMatchWork *work);
static void WifiP2PMatch_OpenShooterMenu(WifiP2PMatchWork *work);
static void WifiP2PMatch_DrawPartyWindow(WifiP2PMatchWork *work, PokemonParty *party);
static void WifiP2PMatch_FreePartyWindow(WifiP2PMatchWork *work);
static void WifiP2PMatch_CreatePartyIcons(WifiP2PMatchWork *work, PokemonParty *party, int base, ArcTool *arc);
static void WifiP2PMatch_CreatePokemonIcons(WifiP2PMatchWork *work, PokemonParty *party, PokemonParty *battleBox);
static void WifiP2PMatch_FreePokemonIcons(WifiP2PMatchWork *work);
static void WifiP2PMatch_ShowPokemonIcons(WifiP2PMatchWork *work, BOOL first);
static void WifiP2PMatch_HidePokemonIcons(WifiP2PMatchWork *work);
static void WifiP2PMatch_OpenPartyMenu(WifiP2PMatchWork *work);
static void WifiP2PMatch_DrawRulesWindow(WifiP2PMatchWork *work, u32 failBits, BOOL shooter, int kind);
static void WifiP2PMatch_FreeRulesWindow(WifiP2PMatchWork *work);
static void WifiP2PMatch_StartWaitIcon(WifiP2PMatchWork *work);
static void WifiP2PMatch_ClosePartyMenu(WifiP2PMatchWork *work);
static void WifiP2PMatch_StartVoiceChat(WifiP2PMatchWork *work);
static int WifiP2PMatch_StateConnected(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePlayYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePlayYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateGameModeMessage(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateGameModeMenuOpen(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateGameModeMenu(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateNoCameraYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateNoCameraYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateAnswerNoCameraYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateAnswerNoCameraYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateGameModeKeyWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_AskGameMode(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateAskVoiceChat(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateAskXtransceiver(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateAskTrade(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateAnswerYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateAnswerYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateTradeRefusedKeyWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDeclined(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDeclinedWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateSendStartGame(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateSendCancelReset(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateSendRefusedMessage(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateStartGame(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleSetupMenuStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleSetupMenu(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleModeMenuStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleModeMenu(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleRuleMenuStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleRuleMenu(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateShooterMenuStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateShooterMenu(WifiP2PMatchWork *work, int seq);
static u32 WifiP2PMatch_CheckParty(Regulation *regulation, GameData *gameData, u32 *flags);
static PokemonParty *WifiP2PMatch_CreateBattleBoxParty(GameData *gameData);
static void WifiP2PMatch_FreeBattleBoxParty(PokemonParty *party);
static u32 WifiP2PMatch_CheckBattleBoxParty(Regulation *regulation, PokemonParty *party, u32 *flags);
static u32 WifiP2PMatch_LoadRegulation(WifiP2PMatchWork *work, int which);
static u32 WifiP2PMatch_LoadMyRegulation(WifiP2PMatchWork *work);
static void WifiP2PMatch_SetRegulationCode(WifiP2PMatchWork *work, u32 regulationCode);
static int WifiP2PMatch_StateBattleSetupDecide(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRegulationFailParty(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRegulationFailBattleBox(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRegulationFailEnd(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRulesShow(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRulesShowWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleOfferShow(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleOfferMessageWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleOfferKeyWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleOfferYesNoGo(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateUnused5F(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleOfferYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleOfferYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePlayAgainKeyWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleOfferCheckParty(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRegulationFailKeyWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePartySelectStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePartyMenuStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePartyMenu(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePartySend(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePartySendTiming(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePartySendWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleStartWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePartyMenuFailParty(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePartyMenuFailBattleBox(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePartyMenuFailEnd(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePlayAgainAsk(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePlayAgainYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StatePlayAgainYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateSyncSequenceWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateSyncSequenceTimingWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateTalkEndTiming(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateTalkEndTimingWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDeclineReset(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDeclineMessage(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateCancelReset(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateCancelMessage(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateGoDisconnect(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRefusedMessage(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDisconnectStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatDiffMessage(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatDiffYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatDiffYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatDiffNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatSend(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRegulationSend(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRegulationSendEnd(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateSendSequenceTiming(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateSendSequence(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateUnableMessage(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateReturnFromGame(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateReturnYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateReturnYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateReturnTimingWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateGameStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateGameStartFailKeyWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBattleRecruitStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_GetUserData(void *work);
static int WifiP2PMatch_GetFriendData(void *work);
static void WifiP2PMatch_OnFriendCode(int code, int param, void *work);
static void WifiP2PMatch_NetInit(WifiP2PMatchWork *work, BOOL init);
static u32 WifiP2PMatch_GetStatus(WifiP2PMatchWork *work, const WifiStatus *status);
static u32 WifiP2PMatch_GetGameMode(WifiP2PMatchWork *work, const WifiStatus *status);
static BOOL WifiP2PMatch_IsBattleGameMode(u32 gameMode);
static BOOL WifiP2PMatch_IsPlayGameMode(int gameMode);
static BOOL WifiP2PMatch_IsRecruitStatus(u32 status);
static BOOL WifiP2PMatch_IsBattlePlaying(u32 status, u32 gameMode);
static BOOL WifiP2PMatch_HasTwoPokemon(WifiP2PMatchWork *work);
static BOOL WifiP2PMatch_PassesRegulation(WifiP2PMatchWork *work);
static void WifiP2PMatch_ChangeNetStatus(WifiP2PMatchWork *work, u32 status, u32 gameMode);
static void WifiP2PMatch_GraphicInit(WifiP2PMatchWork *work);
static void WifiP2PMatch_GraphicExit(WifiP2PMatchWork *work);
static void WifiP2PMatch_VBlankTask(TCB *tcb, void *data);
static void WifiP2PMatch_SetVRAMBanks(void);
static void WifiP2PMatch_BGInit(HeapID heapId);
static void WifiP2PMatch_AddMoveObj(WifiP2PMatchWork *work, MatchRoomMoveOBJ *obj);
static void WifiP2PMatch_RemoveMoveObj(WifiP2PMatchWork *work, MatchRoomMoveOBJ *obj);
static void WifiP2PMatch_RoomExit(WifiP2PMatchWork *work);
static MatchRoomMoveOBJ *WifiP2PMatch_GetMoveObj(WifiP2PMatchWork *work, u32 friendNumber);
static void WifiP2PMatch_IconLoad(WifiP2PMatchIcon *icon, ArcTool *arc, u32 heapId);
static void WifiP2PMatch_IconFree(WifiP2PMatchIcon *icon);
static void WifiP2PMatch_IconWrite(WifiP2PMatchIcon *icon, u32 bg, u8 x, u8 y, u32 iconNumber, u32 unused);
static u32 WifiP2PMatch_GetIconNumber(u32 gameMode, u32 status);
static void WifiP2PMatch_IconWriteStatus(WifiP2PMatchIcon *icon, u32 bg, u8 x, u8 y, u32 status, u32 gameMode, u32 add);
static u32 WifiP2PMatch_GetIconPalette(u32 bg);
static int WifiP2PMatch_LeaveConnection(WifiP2PMatchWork *work, BOOL wipe);
static void WifiP2PMatch_BGExit(WifiP2PMatchWork *work);
static void WifiP2PMatch_BGGraphicLoad(WifiP2PMatchWork *work, ArcTool *arc);
static void WifiP2PMatch_CharInit(void);
static void WifiP2PMatch_CellActorInit(WifiP2PMatchWork *work, ArcTool *arc);
static int WifiP2PMatch_StateInit(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBGPriority(WifiP2PMatchWork *work, int seq);
static void WifiP2PMatch_SendMyStatus(WifiP2PMatchWork *work);
static void WifiP2PMatch_InitMyStatus(WifiP2PMatchWork *work, u32 status, u32 gameMode);
static int WifiP2PMatch_UpdateRoomFriendList(WifiP2PMatchWork *work);
static int WifiP2PMatch_CheckFriendStatusChange(WifiP2PMatchWork *work);
static void WifiP2PMatch_OnNetError(WifiP2PMatchWork *work);
static int WifiP2PMatch_StateReconnectKeyWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateReconnectYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateReconnectYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateConnectStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateConnectWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateUserDataSaveStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateUserDataSave(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDisconnectWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateUserInfoNotice(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateUserInfoNoticeKeyWait(WifiP2PMatchWork *work, int seq);
static void WifiP2PMatch_CreateRoomWindows(WifiP2PMatchWork *work);
static BOOL WifiP2PMatch_ConnectRequestFunction(int friendIndex, void *work);
static int WifiP2PMatch_StateLoginWait(WifiP2PMatchWork *work, int seq);
static void WifiP2PMatch_StartRoom(WifiP2PMatchWork *work);
static int WifiP2PMatch_StateRoomStart(WifiP2PMatchWork *work, int seq);
static BOOL WifiP2PMatch_IsConnected(WifiP2PMatchWork *work);
static BOOL WifiP2PMatch_HasNewConnection(WifiP2PMatchWork *work);
static BOOL WifiP2PMatch_IsConnectFailed(WifiP2PMatchWork *work);
static int WifiP2PMatch_UpdateFriendsInRoom(WifiP2PMatchWork *work);
static void WifiP2PMatch_AddWaitingFriends(WifiP2PMatchWork *work);
static void WifiP2PMatch_UpdateFriendView(WifiP2PMatchWork *work, HeapID heapId);
static void WifiP2PMatch_UpdateFriendList(WifiP2PMatchWork *work, HeapID heapId);
static void WifiP2PMatch_ShowAllShadows(WifiP2PMatchWork *work);
static int WifiP2PMatch_StateRoom(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRoomMessage(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatCallStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatToggleKeyWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatCallWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatInvited(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatInvitedWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatStart(WifiP2PMatchWork *work, int seq);
static void WifiP2PMatch_DrawVoiceChatTalkIcon(WifiP2PMatchWork *work);
static int WifiP2PMatch_StateVoiceChat(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatEndYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatEndYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatEndSend(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatStopWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatEndTiming(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatDisconnectTiming(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatEndedMessage(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateConnectFailed(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateConnectFailedKeyWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateCutConnection(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateConnectError(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateNone16(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateNone17(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateNone18(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateNoFriendKeyWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRecruitStopAsk(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRecruitStopYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRecruitStopYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRecruitMenuStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRecruitMenuMessage(WifiP2PMatchWork *work, int seq);
static void WifiP2PMatch_FreeRecruitMenu(WifiP2PMatchWork *work);
static int WifiP2PMatch_StateRecruitMenu(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRecruitStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateCameraNoticeYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateCameraNoticeYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateConnectFriendYesNoStart(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateConnectFriendYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateMessageKeyWaitToRoom(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateBackToRoom(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRecruitMenuOld(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateFriendSelect(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateFriendMenuInit(WifiP2PMatchWork *work, int seq);
static BOOL WifiP2PMatch_CallFriend(WifiP2PMatchWork *work);
static int WifiP2PMatch_StateCallWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateCallCancelYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateWaitingFriendMenu(WifiP2PMatchWork *work, int seq);
static void WifiP2PMatch_ResetVoiceChatVolume(void);
static int WifiP2PMatch_StateRecruitingFriendMenu(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateJoinFriend(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateJoinWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDummy3A(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDummy3B(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateJoinTimeout(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDummy26(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDummy27(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateFriendConnected(WifiP2PMatchWork *work, int seq);
static BOOL WifiP2PMatch_CheckDisconnect(WifiP2PMatchWork *work);
static int WifiP2PMatch_StateNegotiationWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateSendPlayerInfo(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateSendConnectData(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateConnectDataWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateConnectTiming(WifiP2PMatchWork *work, int seq);
static BOOL WifiP2PMatch_IsMessageEndOrNone(WifiP2PMatchWork *work);
static int WifiP2PMatch_StateConnectEnd(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateReturnToRoom(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateFriendDetailInit(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateFriendDetailWait(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateFriendDetailEnd(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateExitYesNoInit(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateExitYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDisconnect(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateDisconnectEnd(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRetryYesNoInit(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateRetryYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatChangeYesNoInit(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateVoiceChatChangeYesNumber(WifiP2PMatchWork *work, int seq);
static int WifiP2PMatch_StateEnd(WifiP2PMatchWork *work, int seq);
static void WifiP2PMatch_ChangeMyStatus(WifiP2PMatchWork *work, u32 status, int gameMode);
static void WifiP2PMatch_SetMyStatus(WifiP2PMatchWork *work, u32 status, u32 gameMode);
static BOOL WifiP2PMatch_ToggleVoiceChat(WifiP2PMatchWork *work);
static void WifiP2PMatch_ResetVoiceChat(WifiP2PMatchWork *work);
static void WifiP2PMatch_ViewCloseDetail(WifiP2PMatchWork *work, HeapID heapId);
static void WifiP2PMatch_ViewCloseDetailOf(WifiP2PMatchWork *work, u32 friendNumber, HeapID heapId);
static void WifiP2PMatch_ViewCloseDetailIfOpen(WifiP2PMatchWork *work, HeapID heapId);
static BOOL WifiP2PMatch_ViewExists(WifiP2PMatchWork *work);
static void WifiP2PMatch_ViewInit(WifiP2PMatchWork *work, ArcTool *arc, u32 heapId);
static void WifiP2PMatch_ViewExit(WifiP2PMatchWork *work);
static u32 WifiP2PMatch_ViewMain(WifiP2PMatchWork *work, HeapID heapId);
static void WifiP2PMatch_ViewRedrawButtons(WifiP2PMatchWork *work);
static BOOL WifiP2PMatch_ViewDetailCloseInput(WifiP2PMatchWork *work);
static u32 WifiP2PMatch_ViewGetTouchFriendNumber(WifiP2PMatchWork *work);
static void WifiP2PMatch_ViewResetTouch(WifiP2PMatchWork *work);
static void WifiP2PMatch_ViewButtonCallback(u32 button, u32 event, void *work);
static void WifiP2PMatch_ViewButtonAnim(WifiP2PMatchWork *work);
static void WifiP2PMatch_ViewGraphicInit(WifiP2PMatchWork *work, ArcTool *arc, u32 heapId);
static void WifiP2PMatch_ViewGraphicExit(WifiP2PMatchWork *work);
static void WifiP2PMatch_ViewScreenAddCharOffset(NNSG2dScreenData *scrn, u16 add);
static void WifiP2PMatch_ViewSetFriendState(WifiP2PMatchWork *work, u32 friendNumber, u32 state);
static void WifiP2PMatch_ViewClearFriendState(WifiP2PMatchWork *work, u32 friendNumber);
static u8 WifiP2PMatch_ViewGetFriendState(WifiP2PMatchWork *work, u32 friendNumber);
static void WifiP2PMatch_ViewRedraw(WifiP2PMatchWork *work, HeapID heapId);
static void WifiP2PMatch_ViewRequestRedrawAll(WifiP2PMatchWork *work);
static void WifiP2PMatch_ViewPageChanged(WifiP2PMatchWork *work);
static void WifiP2PMatch_ViewDrawButtons(WifiP2PMatchWork *work);
static void WifiP2PMatch_ViewDrawButton(WifiP2PMatchWork *work, u8 x, u8 y, u8 type, u8 frame);
static void WifiP2PMatch_ViewDrawFriendName(WifiP2PMatchWork *work, BmpWindow *window, u32 friendNumber, u32 frame,
                                            u32 index);
static void WifiP2PMatch_ViewDrawFriendIcons(WifiP2PMatchWork *work, BmpWindow **windows, u32 friendNumber, u32 frame,
                                             u32 x, u32 y);
static void WifiP2PMatch_ViewSetFriendNameWord(WifiP2PMatchWork *work, int friendIndex);
static WifiStatus *WifiP2PMatch_GetFriendStatusData(int friendIndex);
static u8 WifiP2PMatch_GetFriendStatus(int friendIndex);
static BOOL WifiP2PMatch_StartConnect(WifiP2PMatchWork *work, int friendIndex);
static void WifiP2PMatch_RoomPause(WifiP2PMatchWork *work, BOOL message);
static void WifiP2PMatch_RoomResume(WifiP2PMatchWork *work);
static BOOL WifiP2PMatch_BgmVolumeFadeMain(WifiP2PMatchWork *work);
static void WifiP2PMatch_BgmVolumeFadeStart(WifiP2PMatchWork *work, u8 volume);
static void WifiP2PMatch_BgmVolumeInit(WifiP2PMatchWork *work, u32 mode);
static BOOL WifiP2PMatch_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiP2PMatch_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiP2PMatch_ProcExit(GameProc *proc, u32 *state, void *param, void *work);

// MWCC lays out data objects of one size by where every object of the file is defined, so the order of these
// definitions, and the places of the ones further down (each before its first user), are what gives the ROM's layout

static const WifiP2PMatchMenuOption sWifiP2PMatchFriendMenuOptions[] = {
    { WifiClub_Text_Connect, WIFI_P2P_MATCH_FRIEND_MENU_CONNECT },
    { WifiClub_Text_Cancel, BMP_MENU_LIST_CANCEL },
};

static const BmpMenuListHeader sWifiP2PMatchFriendMenuHeader = {
    NULL,
    NULL,
    NULL,
    2,
    2,
    0,
    16,
    0,
    0,
    1,
    15,
    2,
    0,
    0,
    BMP_MENU_LIST_SKIP_NONE,
    0,
    BMP_MENU_LIST_CURSOR_SHOW,
    NULL,
    16,
    16,
    NULL,
    NULL,
    NULL,
    NULL,
    20,
};

// The values are the states the options lead to; WifiP2PMatch_OpenBattleRulesMenu sets the first three messages
// to the mode, the rule and the Wonder Launcher setting chosen so far
static WifiP2PMatchMenuOption sWifiP2PMatchBattleRulesOptions[] = {
    { WifiClub_Text_SingleBattle, WIFI_P2P_MATCH_SEQUENCE_BATTLE_MODE_MENU_START },
    { WifiClub_Text_NoRestrictions, WIFI_P2P_MATCH_SEQUENCE_BATTLE_RULE_MENU_START },
    { WifiClub_Text_WonderLauncher, WIFI_P2P_MATCH_SEQUENCE_SHOOTER_MENU_START },
    { WifiClub_Text_Confirm, WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_DECIDE },
    { WifiClub_Text_Rules, WIFI_P2P_MATCH_SEQUENCE_RULES_SHOW },
    { WifiClub_Text_Cancel, BMP_MENU_LIST_CANCEL },
};

static WifiP2PMatchMenuOption sWifiP2PMatchBattleRuleOptions[] = {
    { WifiClub_Text_NoRestrictions, 0 },
    { WifiClub_Text_FlatRule, 1 },
    { WifiClub_Text_Cancel, BMP_MENU_LIST_CANCEL },
};

// The values are game modes
static WifiP2PMatchMenuOption sWifiP2PMatchGameModeOptions[] = {
    { WifiClub_Text_VoiceChat, WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT },
    { WifiClub_Text_Xtransceiver, WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER },
    { WifiClub_Text_Battle, WIFI_P2P_MATCH_GAME_MODE_BATTLE },
    { WifiClub_Text_Trade, WIFI_P2P_MATCH_GAME_MODE_TRADE },
    { WifiClub_Text_Cancel, BMP_MENU_LIST_CANCEL },
};

static const ConfirmDialogSetup sWifiP2PMatchYesNoSetup = { 2, 24, 13, 15, 0x115 };

static WifiP2PMatchMenuOption sWifiP2PMatchPartyMenuOptions[] = {
    { WifiClub_Text_Party, WIFI_P2P_MATCH_PARTY_SOURCE_PARTY },
    { WifiClub_Text_BattleBox, WIFI_P2P_MATCH_PARTY_SOURCE_BATTLE_BOX },
};

static WifiP2PMatchMenuOption sWifiP2PMatchBattleModeOptions[] = {
    { WifiClub_Text_SingleBattle, 0 },
    { WifiClub_Text_DoubleBattle, 1 },
    { WifiClub_Text_TripleBattle, 2 },
    { WifiClub_Text_RotationBattle, 3 },
    { WifiClub_Text_Cancel, BMP_MENU_LIST_CANCEL },
};

static WifiP2PMatchMenuOption sWifiP2PMatchShooterOptions[] = {
    { WifiClub_Text_WonderLauncher, 0 },
    { WifiClub_Text_WonderLauncherOff, 1 },
    { WifiClub_Text_Cancel, BMP_MENU_LIST_CANCEL },
};

static BmpMenuListHeader sWifiP2PMatchGameModeMenuHeader = {
    NULL,
    NULL,
    WifiP2PMatch_GameModeMenuPrintCallback,
    5,
    5,
    0,
    16,
    0,
    0,
    1,
    15,
    2,
    0,
    0,
    BMP_MENU_LIST_SKIP_NONE,
    0,
    BMP_MENU_LIST_CURSOR_SHOW,
    NULL,
    16,
    16,
    NULL,
    NULL,
    NULL,
    NULL,
    20,
};

// The menus that use it set its count
static BmpMenuListHeader sWifiP2PMatchSubMenuHeader = {
    NULL,
    NULL,
    NULL,
    5,
    5,
    0,
    16,
    0,
    0,
    1,
    15,
    2,
    0,
    0,
    BMP_MENU_LIST_SKIP_NONE,
    0,
    BMP_MENU_LIST_CURSOR_SHOW,
    NULL,
    16,
    16,
    NULL,
    NULL,
    NULL,
    NULL,
    20,
};

// The regulation file of each battle, by battleMode + battleRule * 4
static u32 sWifiP2PMatchRegulationFiles[8] = {
    REGULATION_SINGLE,      REGULATION_DOUBLE,      REGULATION_TRIPLE,      REGULATION_ROTATION,
    REGULATION_SINGLE_FLAT, REGULATION_DOUBLE_FLAT, REGULATION_TRIPLE_FLAT, REGULATION_ROTATION_FLAT,
};

// Opens the yes/no menu; WifiP2PMatch_YesNoMain gives the answer
static void WifiP2PMatch_YesNoStart(WifiP2PMatchWork *work) {
    GFL_TextRndResetColorIndexLUT();
    work->yesNoMenu =
        ShopUI_CreateConfirmDialog(&sWifiP2PMatchYesNoSetup, work->talkFrameChars, 14, 0, WIFI_P2P_MATCH_HEAP);
}

// Returns 0 for yes, BMP_MENU_CANCEL for no and BMP_MENU_NULL while the menu is open
static u32 WifiP2PMatch_YesNoMain(WifiP2PMatchWork *work) {
    u32 ret = ConfirmDialog_Update(work->yesNoMenu);

    if (ret != BMP_MENU_NULL) {
        work->yesNoMenu = NULL;
    }
    return ret;
}

// Puts a friend's name in the first word of the messages
static void WifiP2PMatch_SetFriendNameWord(WifiP2PMatchWork *work, int friendIndex) {
    if (friendIndex != -1) {
        u32 gender = WifiList_GetFriendParam(work->wifiList, friendIndex, WIFI_LIST_FRIEND_GENDER);

        WifiList_LoadFriendName(work->wifiList, friendIndex, work->expStringBuf);
        GFL_WordSetSetStringBuffer(work->wordSet, 0, work->expStringBuf, gender, 1, 2);
    }
}

// Frees a window and its frame. Returns NULL, for the window's pointer
static BmpWindow *WifiP2PMatch_FreeWindow(BmpWindow *window) {
    if (window != NULL) {
        BmpWindow_ClearFrame(window, WINDOW_FRAME_TRANSFER_NOW);
        BmpWindow_Free(window);
    }
    return NULL;
}

static void WifiP2PMatch_FreeWaitIcon(WifiP2PMatchWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
}

// Ends the message and frees its window
static void WifiP2PMatch_EndMessage(WifiP2PMatchWork *work) {
    WifiP2PMatch_FreeWaitIcon(work);
    if (!PrintQueue_IsEmpty(work->printQueue)) {
        PrintQueue_Clear(work->printQueue);
    }
    if (work->printStream != NULL) {
        PrintStream_Delete(work->printStream);
        work->printStream = NULL;
    }
    work->messageWindow = WifiP2PMatch_FreeWindow(work->messageWindow);
}

// Runs the message. Returns whether it has been printed, which is TRUE when there is none
static BOOL WifiP2PMatch_IsMessageEnd(WifiP2PMatchWork *work) {
    BOOL ret = TRUE;

    if (work->printStream != NULL) {
        if (work->messageWindow != NULL) {
            KeyCursor_Update(work->keyCursor, work->printStream, work->messageWindow);
        }
        ret = AppPrintSystemCommon_Update(&work->printCommon, work->printStream);
        if (ret) {
            if (work->printStream != NULL) {
                PrintStream_Delete(work->printStream);
                work->printStream = NULL;
            }
        }
    }
    return ret;
}

// Prints a message of the match board's bank, or of the Wi-Fi error bank, in a new message window, a character at a
// time or at once
static void WifiP2PMatch_PrintMessageCore(WifiP2PMatchWork *work, u32 messageId, BOOL systemMessage, BOOL stream) {
    TextSpeed_GetCurrentWait();
    WifiP2PMatch_FreeWaitIcon(work);
    work->messageWindow = WifiP2PMatch_FreeWindow(work->messageWindow);
    if (!PrintQueue_IsEmpty(work->printQueue)) {
        PrintQueue_Clear(work->printQueue);
    }
    if (work->printStream != NULL) {
        PrintStream_Delete(work->printStream);
        work->printStream = NULL;
    }
    work->messageWindow = BmpWindow_CreateDynamic(2, 2, 19, 27, 4, 15, 1);
    if (systemMessage) {
        GFL_MessageDataLoadStringBuffer(work->systemMessageData, messageId, work->expStringBuf);
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->expStringBuf);
    }
    GFL_WordSetFormatStringBuffer(work->wordSet, work->talkString, work->expStringBuf);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 0xff);
    BmpWindow_DrawFrame(work->messageWindow, WINDOW_FRAME_TRANSFER_VBLANK, work->talkFrameChars, 14);
    if (!stream) {
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->messageWindow), 0, 0, work->talkString, work->font);
    } else {
        work->printStream =
            PrintStream_Create(work->messageWindow, 0, 0, work->talkString, work->font, TextSpeed_GetCurrentWait(),
                               work->tcbManager, 2, WIFI_P2P_MATCH_HEAP, 15);
        AppPrintSystemCommon_Init(&work->printCommon, 2);
    }
    BmpWindow_FlushChar(work->messageWindow);
    BmpWindow_FlushMap(work->messageWindow);
    GFL_BGSystemQueueScriptLoad(2);
}

// Prints a message a character at a time; WifiP2PMatch_IsMessageEnd runs it
static void WifiP2PMatch_PrintMessage(WifiP2PMatchWork *work, u32 messageId, BOOL systemMessage) {
    work->systemMessageWindow = WifiP2PMatch_FreeWindow(work->systemMessageWindow);
    WifiP2PMatch_PrintMessageCore(work, messageId, systemMessage, TRUE);
}

// Prints a message at once
static void WifiP2PMatch_PrintMessageNow(WifiP2PMatchWork *work, u32 messageId, BOOL systemMessage) {
    work->systemMessageWindow = WifiP2PMatch_FreeWindow(work->systemMessageWindow);
    GFL_TextRndResetColorIndexLUT();
    WifiP2PMatch_PrintMessageCore(work, messageId, systemMessage, FALSE);
}

// Prints a message of the Wi-Fi error bank in the large window
static void WifiP2PMatch_PrintSystemMessage(WifiP2PMatchWork *work, u32 messageId) {
    WifiP2PMatch_FreeWaitIcon(work);
    work->systemMessageWindow = WifiP2PMatch_FreeWindow(work->systemMessageWindow);
    work->messageWindow = WifiP2PMatch_FreeWindow(work->messageWindow);
    work->systemMessageWindow = BmpWindow_CreateDynamic(2, 4, 4, 23, 16, 15, 1);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 15 * 0x20, 0x20, WIFI_P2P_MATCH_HEAP);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->systemMessageWindow), 0xff);
    BmpWindow_ClearScreen(work->systemMessageWindow);
    BmpWindow_FlushMap(work->systemMessageWindow);
    BmpWindow_DrawFrame(work->systemMessageWindow, WINDOW_FRAME_TRANSFER_VBLANK, work->talkFrameChars, 14);
    GFL_MessageDataLoadStringBuffer(work->systemMessageData, messageId, work->expStringBuf);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->talkString, work->expStringBuf);
    GFL_TextRndResetColorIndexLUT();
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->systemMessageWindow), 4, 4, work->talkString, work->font);
    BmpWindow_FlushChar(work->systemMessageWindow);
}

// The status menu's print callback: voice chat and the Xtransceiver are in another color while the player's voice
// chat is off
static void WifiP2PMatch_GameModeMenuPrintCallback(BmpMenuList *list, s32 value, u8 y) {
    WifiP2PMatchWork *work = BmpMenuList_GetWork(list);

    if (!WifiStatus_GetVoiceChatStatus(work->myStatus)) {
        switch (value) {
        case WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT:
        case WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER:
            BmpMenuList_SetColors(list, 2, 15, 2);
            break;
        default:
            BmpMenuList_SetColors(list, 1, 15, 2);
            break;
        }
    } else {
        BmpMenuList_SetColors(list, 1, 15, 2);
    }
}

// Opens a list menu of count options at the right edge of the screen, width characters wide, with the cursor where
// the menu of this type last had it
static void WifiP2PMatch_OpenListMenu(WifiP2PMatchWork *work, BmpMenuListHeader *header,
                                      WifiP2PMatchMenuOption *options, int count, int type, int width) {
    int i;
    int y;

    PrintQueue_Clear(work->listPrintQueue);
    GFL_TextRndResetColorIndexLUT();
    work->menuOptions = ListMenuCore_CreateOptionList(count, WIFI_P2P_MATCH_HEAP);
    for (i = 0; i < count; i++) {
        ListMenuCore_AppendMessageOption(work->menuOptions, work->messageData, options[i].msg, options[i].value,
                                         WIFI_P2P_MATCH_HEAP);
    }
    work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
    y = 5;
    if (type == WIFI_P2P_MATCH_MENU_PARTY) {
        y = 13;
    }
    work->listWindow = BmpWindow_CreateDynamic(2, 31 - width, y, width, count * 2, 15, 1);
    BmpWindow_FlushMap(work->listWindow);
    BmpWindow_DrawFrame(work->listWindow, WINDOW_FRAME_TRANSFER_NONE, work->listFrameChars, 14);
    PrintWindow_Init(&work->listPrintWindow, work->listWindow);
    header->options = work->menuOptions;
    header->queue = work->listPrintQueue;
    header->printWindow = &work->listPrintWindow;
    header->font = work->font;
    header->work = work;
    work->list = BmpMenuList_Create(header, 0, work->menuCursor[type], WIFI_P2P_MATCH_HEAP);
    while (!PrintQueue_IsEmpty(work->listPrintQueue)) {
        PrintQueue_Main(work->listPrintQueue);
    }
    BmpMenuList_LoadCursor(work->list, WIFI_P2P_MATCH_HEAP);
    GFL_BGSystemQueueScriptLoad(2);
    PrintWindow_Flush(&work->listPrintWindow, work->printQueue);
}

// The menu of what to do with the friend the player is connected to
static void WifiP2PMatch_OpenGameModeMenu(WifiP2PMatchWork *work) {
    WifiP2PMatch_OpenListMenu(work, &sWifiP2PMatchGameModeMenuHeader, sWifiP2PMatchGameModeOptions, 5,
                              WIFI_P2P_MATCH_MENU_STATUS, 17);
}

// The menu of a friend in the room: connecting is left out unless the friend is waiting or recruiting
static void WifiP2PMatch_OpenFriendMenu(WifiP2PMatchWork *work) {
    int count = 2;
    BmpMenuListHeader header = sWifiP2PMatchFriendMenuHeader;
    WifiStatus *status;
    u16 wifiStatus;
    u32 i;

    status = WifiP2PMatch_GetFriendStatusData(WifiMatchRoom_PlayerSelect(&work->room) - 1);
    wifiStatus = WifiP2PMatch_GetStatus(work, status);
    WifiStatus_GetVoiceChatStatus(status);
    WifiStatus_GetVoiceChatStatus(work->myStatus);
    work->menuOptions = ListMenuCore_CreateOptionList(2, WIFI_P2P_MATCH_HEAP);
    for (i = 0; i < 2; i++) {
        if (i == 0 && wifiStatus != WIFI_P2P_MATCH_STATUS_RECRUIT && wifiStatus != 5 &&
            wifiStatus != WIFI_P2P_MATCH_STATUS_WAIT) {
            header.maxShown--;
            header.count--;
            count--;
        } else {
            ListMenuCore_AppendMessageOption(work->menuOptions, work->messageData,
                                             sWifiP2PMatchFriendMenuOptions[i].msg,
                                             sWifiP2PMatchFriendMenuOptions[i].value, WIFI_P2P_MATCH_HEAP);
        }
    }
    work->listWindow = BmpWindow_CreateDynamic(2, 16, (3 - count) * 2 + 11, 15, count * 2, 15, 1);
    BmpWindow_DrawFrame(work->listWindow, WINDOW_FRAME_TRANSFER_NONE, work->talkFrameChars, 14);
    PrintWindow_Init(&work->listPrintWindow, work->listWindow);
    header.options = work->menuOptions;
    header.queue = work->listPrintQueue;
    header.printWindow = &work->listPrintWindow;
    header.font = work->font;
    work->list = BmpMenuList_Create(&header, 0, 0, WIFI_P2P_MATCH_HEAP);
    while (!PrintQueue_IsEmpty(work->listPrintQueue)) {
        PrintQueue_Main(work->listPrintQueue);
    }
    BmpMenuList_LoadCursor(work->list, WIFI_P2P_MATCH_HEAP);
    BmpWindow_FlushMap(work->listWindow);
    GFL_BGSystemQueueScriptLoad(2);
    PrintWindow_Flush(&work->listPrintWindow, work->printQueue);
}

// Draws the player's name, in the color of their gender, and what they are doing: the status, or the name of the
// friend they are in a voice chat with
static void WifiP2PMatch_DrawMyInfo(WifiP2PMatchWork *work) {
    PlayerInfo *info = SaveControl_GetPlayerInfo(work->save);
    StringBuf *name;
    u32 status;
    u32 gameMode;
    int messageId;
    u32 color;
    u32 icon;

    if (work->myInfoWindow != NULL) {
        GFL_TextRndResetColorIndexLUT();
        name = copyTrainerNameToNewStringBuffer(info->name, WIFI_P2P_MATCH_HEAP);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->myInfoWindow), 0xff);
        if (getTrainerGender(info) == 0) {
            GFL_TextRndUpdateColorIndexLUT(5, 6, 0);
        } else {
            GFL_TextRndUpdateColorIndexLUT(3, 4, 0);
        }
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->myInfoWindow), 32, 0, name, work->font);
        GFL_StringBufFree(name);
        status = WifiP2PMatch_GetStatus(work, work->myStatus);
        gameMode = WifiP2PMatch_GetGameMode(work, work->myStatus);
        messageId = WifiP2PMatch_GetStatusMessage(status, gameMode, &color);
        if (gameMode == WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT && status == WIFI_P2P_MATCH_STATUS_PLAYING) {
            if (DWCWrapper_GetFriendIndex() == -1) {
                GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->expStringBuf);
            } else {
                u32 gender =
                    WifiList_GetFriendParam(work->wifiList, DWCWrapper_GetFriendIndex(), WIFI_LIST_FRIEND_GENDER);

                if (gender == 0) {
                    GFL_TextRndUpdateColorIndexLUT(5, 6, 0);
                } else if (gender == 1) {
                    GFL_TextRndUpdateColorIndexLUT(3, 4, 0);
                }
                WifiList_LoadFriendName(work->wifiList, DWCWrapper_GetFriendIndex(), work->expStringBuf);
            }
        } else {
            GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->expStringBuf);
        }
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->myInfoWindow), 102, 0, work->expStringBuf, work->font);
        WifiP2PMatch_IconWriteStatus(&work->icon, 1, 2, 1, status, gameMode, 0x30);
        if (WifiStatus_GetVoiceChatStatus(work->myStatus)) {
            icon = 15;
        } else {
            icon = 11;
        }
        WifiP2PMatch_IconWrite(&work->icon, 1, 26, 1, icon + 0x30, 0);
        BmpWindow_ClearScreen(work->myInfoWindow);
        BmpWindow_FlushMap(work->myInfoWindow);
        BmpWindow_FlushChar(work->myInfoWindow);
        GFL_BGSystemLoadScript(3);
    }
}

// The title of the upper screen
static void WifiP2PMatch_DrawTitle(WifiP2PMatchWork *work) {
    WifiP2PMatch_FreeWindow(work->titleWindow);
    work->titleWindow = BmpWindow_CreateDynamic(3, 5, 1, 22, 2, 15, 1);
    BmpWindow_FlushMap(work->titleWindow);
    GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_Empty_6, work->titleString);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->titleWindow), 0, 0, work->titleString, work->font);
    BmpWindow_FlushChar(work->titleWindow);
}

// Frees the message, every window, the menus and the yes/no menu
static void WifiP2PMatch_FreeWindows(WifiP2PMatchWork *work) {
    WifiP2PMatch_EndMessage(work);
    if (work->listWindow != NULL) {
        BmpWindow_Free(work->listWindow);
        BmpMenuList_Free(work->list, NULL, NULL);
        ListMenuCore_FreeOptionList(work->menuOptions);
        work->menuOptions = NULL;
    }
    if (work->titleWindow != NULL) {
        BmpWindow_Free(work->titleWindow);
        work->titleWindow = NULL;
    }
    if (work->messageWindow != NULL) {
        BmpWindow_Free(work->messageWindow);
        work->messageWindow = NULL;
    }
    if (work->extraWindow != NULL) {
        BmpWindow_Free(work->extraWindow);
        work->extraWindow = NULL;
    }
    if (work->myInfoWindow != NULL) {
        BmpWindow_Free(work->myInfoWindow);
        work->myInfoWindow = NULL;
    }
    if (work->subWindow != NULL) {
        BmpWindow_Free(work->subWindow);
        work->subWindow = NULL;
    }
    if (work->systemMessageWindow != NULL) {
        BmpWindow_ClearScreen(work->systemMessageWindow);
        GFL_BGSystemQueueScriptLoad(2);
        WifiP2PMatch_FreeWindow(work->systemMessageWindow);
        work->systemMessageWindow = NULL;
    }
    if (work->subList != NULL) {
        BmpMenuList_Free(work->subList, NULL, NULL);
        work->subList = NULL;
    }
    if (work->subMenuOptions != NULL) {
        ListMenuCore_FreeOptionList(work->subMenuOptions);
        work->subMenuOptions = NULL;
    }
    if (work->yesNoMenu != NULL) {
        ConfirmDialog_Free(work->yesNoMenu);
        work->yesNoMenu = NULL;
    }
}

// The strings, print queues and cursor of the messages
static void WifiP2PMatch_InitMessages(WifiP2PMatchWork *work) {
    work->talkString = GFL_StringBufCreate(380, WIFI_P2P_MATCH_HEAP);
    work->extraText = GFL_StringBufCreate(380, WIFI_P2P_MATCH_HEAP);
    work->expStringBuf = GFL_StringBufCreate(380, WIFI_P2P_MATCH_HEAP);
    work->titleString = GFL_StringBufCreate(180, WIFI_P2P_MATCH_HEAP);
    work->printQueue = PrintQueue_CreateDefault(WIFI_P2P_MATCH_HEAP);
    work->listPrintQueue = PrintQueue_CreateDefault(WIFI_P2P_MATCH_HEAP);
    work->tcbManager = GFL_TCBExManagerCreate(WIFI_P2P_MATCH_HEAP, WIFI_P2P_MATCH_HEAP, 2, 0);
    work->keyCursor = KeyCursor_Create(15, TRUE, FALSE, WIFI_P2P_MATCH_HEAP);
}

static void WifiP2PMatch_ExitMessages(WifiP2PMatchWork *work) {
    WifiP2PMatch_FreeTouchBar(work);
    WifiP2PMatch_FreeTrainerActor(work);
    KeyCursor_Free(work->keyCursor);
    GFL_StringBufFree(work->titleString);
    GFL_StringBufFree(work->talkString);
    GFL_StringBufFree(work->extraText);
    if (work->printStream != NULL) {
        PrintStream_Delete(work->printStream);
        work->printStream = NULL;
    }
    GFL_StringBufFree(work->expStringBuf);
    GFL_TCBExManagerFree(work->tcbManager);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Clear(work->listPrintQueue);
    PrintQueue_Free(work->printQueue);
    PrintQueue_Free(work->listPrintQueue);
    work->printQueue = NULL;
}

// Draws the detail page of the friend whose button was touched again
static void WifiP2PMatch_RedrawFriendDetail(WifiP2PMatchWork *work, HeapID heapId) {
    WifiList_GetFriendParam(work->wifiList, work->view.touchFriendNumber - 1, WIFI_LIST_FRIEND_GENDER);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->view.detailWindow[0]), 0);
    WifiP2PMatch_DrawFriendDetail(work, heapId);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG3, TRUE);
}

// Opens the detail page of the friend whose button was touched, in place of the buttons
static void WifiP2PMatch_OpenFriendDetail(WifiP2PMatchWork *work, HeapID heapId) {
    WifiList_GetFriendParam(work->wifiList, work->view.touchFriendNumber - 1, WIFI_LIST_FRIEND_GENDER);
    GFL_BGSystemBufferScript(6, work->view.backScrn->rawData, work->view.backScrn->szByte, 0);
    GFL_BGSystemClearBG(7);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->view.detailWindow[1]), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->view.detailWindow[0]), 0);
    WifiP2PMatch_DrawFriendDetail(work, heapId);
    GFL_BGSystemQueueScriptLoad(7);
    BmpWindow_FlushChar(work->view.detailWindow[1]);
    BmpWindow_FlushChar(work->view.detailWindow[0]);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG3, TRUE);
}

// The sprite of a friend's trainer on the detail page
static void WifiP2PMatch_CreateTrainerActor(WifiP2PMatchWork *work, int friendIndex, u32 heapId) {
    CellActorSetup setup = { 56, 80, 0, 0, 0 };
    u32 trainerClass;
    ArcTool *arc;

    if (work->trainerActor != NULL) {
        WifiP2PMatch_FreeTrainerActor(work);
    }
    trainerClass =
        UnionView_GetTrainerClass(WifiList_GetFriendParam(work->wifiList, friendIndex, WIFI_LIST_FRIEND_TRAINER_VIEW));
    arc = MakeTrainerGraphicArcHandle(heapId);
    work->trainerChars = TrainerGraphic_LoadCellActorChars(arc, trainerClass, 1, heapId);
    work->trainerPalette = TrainerGraphic_LoadCellActorPalette(arc, trainerClass, 1, 0, heapId);
    work->trainerCellAnims = TrainerGraphic_LoadCellActorCellAnims(trainerClass, 2, 1, heapId);
    GFL_ArcToolFree(arc);
    work->trainerActor = CellActor_Create(work->cellActorUnit, work->trainerChars, work->trainerPalette,
                                          work->trainerCellAnims, &setup, 1, heapId);
}

static void WifiP2PMatch_FreeTrainerActor(WifiP2PMatchWork *work) {
    if (work->trainerActor != NULL) {
        CellActor_Delete(work->trainerActor);
        CellActorSystem_FreeChars(work->trainerChars);
        CellActorSystem_FreePltt(work->trainerPalette);
        CellActorSystem_FreeCellAnims(work->trainerCellAnims);
        work->trainerActor = NULL;
    }
}

// Declared in app/wifi_p2pmatch.h, which says why. Nothing reads it
const u16 WIFI_P2P_MATCH_UNK_100 = 100;

// The detail page's touch bar, with the return button
static void WifiP2PMatch_CreateTouchBar(WifiP2PMatchWork *work, HeapID heapId) {
    TouchBarItem items[] = {
        { TOUCHBAR_ICON_RETURN, { 232, 168 } },
    };
    TouchBarSetup setup;

    if (work->touchBar == NULL) {
        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.items = items;
        setup.count = NELEMS(items);
        setup.unit = work->cellActorUnit;
        setup.noBg = FALSE;
        setup.bg = 4;
        setup.bgPalette = 12;
        setup.objPalette = 12;
        setup.vramType = 2;
        work->touchBar = TouchBar_Create(&setup, heapId);
        TouchBar_SetIconKey(work->touchBar, TOUCHBAR_ICON_RETURN, 0);
    }
}

static void WifiP2PMatch_FreeTouchBar(WifiP2PMatchWork *work) {
    if (work->touchBar != NULL) {
        TouchBar_Free(work->touchBar);
        work->touchBar = NULL;
    }
}

// Loads the friend buttons' screen again
static void WifiP2PMatch_ReloadViewScreen(WifiP2PMatchWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFIP2PMATCH, WIFI_P2P_MATCH_HEAP);

    GFL_G2DIOLoadNSCRSync(arc, 22, 4, 0, (u16)work->viewBgChars, 0, FALSE, WIFI_P2P_MATCH_HEAP);
    GFL_ArcToolFree(arc);
}

// Draws the detail page of the friend whose button was touched: the name, the status, the battle record, the number
// of trades, the date of the last game, the status icons, the trainer and the touch bar
static void WifiP2PMatch_DrawFriendDetail(WifiP2PMatchWork *work, u32 heapId) {
    int friendIndex;
    WifiStatus *friendStatus;
    u32 status;
    u32 gameMode;
    int messageId;
    u32 color;
    u32 day;
    u32 icon;

    GFL_TextRndResetColorIndexLUT();
    friendIndex = work->view.touchFriendNumber - 1;
    WifiList_GetFriendParam(work->wifiList, friendIndex, WIFI_LIST_FRIEND_GENDER);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    WifiP2PMatch_ViewSetFriendNameWord(work, friendIndex);
    GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_Empty_17, work->expStringBuf);
    GFL_WordSetFormatStringBuffer(work->view.wordSet, work->titleString, work->expStringBuf);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->view.detailWindow[0]), 25, 0, work->titleString, work->font);

    friendStatus = WifiP2PMatch_GetFriendStatusData(friendIndex);
    status = WifiP2PMatch_GetStatus(work, friendStatus);
    gameMode = WifiP2PMatch_GetGameMode(work, friendStatus);
    messageId = WifiP2PMatch_GetStatusMessage(status, gameMode, &color);
    // The battles' statuses have short names for this page
    if (messageId >= WifiClub_Text_Single && messageId <= WifiClub_Text_Rotation) {
        messageId -= WifiClub_Text_Single - WifiClub_Text_SingleBattle;
    }
    GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->expStringBuf);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->view.detailWindow[0]), 96, 0, work->expStringBuf,
                                   work->font, PRINT_COLOR(15, 2, 0));

    GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_BattleRecord, work->titleString);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->view.detailWindow[1]), 104, 0, work->titleString,
                                   work->font, PRINT_COLOR(15, 2, 0));
    WordSetNumber(work->view.wordSet, 0, WifiList_GetFriendParam(work->wifiList, friendIndex, WIFI_LIST_FRIEND_WINS), 4,
                  1, TRUE);
    GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_W, work->expStringBuf);
    GFL_WordSetFormatStringBuffer(work->view.wordSet, work->titleString, work->expStringBuf);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->view.detailWindow[1]), 176, 24, work->titleString,
                                   work->font, PRINT_COLOR(15, 2, 0));
    WordSetNumber(work->view.wordSet, 0, WifiList_GetFriendParam(work->wifiList, friendIndex, WIFI_LIST_FRIEND_LOSSES),
                  4, 1, TRUE);
    GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_L, work->expStringBuf);
    GFL_WordSetFormatStringBuffer(work->view.wordSet, work->titleString, work->expStringBuf);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->view.detailWindow[1]), 176, 40, work->titleString,
                                   work->font, PRINT_COLOR(15, 2, 0));

    GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_PokemonTrades, work->titleString);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->view.detailWindow[1]), 104, 64, work->titleString,
                                   work->font, PRINT_COLOR(15, 2, 0));
    WordSetNumber(work->view.wordSet, 0, WifiList_GetFriendParam(work->wifiList, friendIndex, WIFI_LIST_FRIEND_DRAWS),
                  4, 1, TRUE);
    GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_Empty_19, work->expStringBuf);
    GFL_WordSetFormatStringBuffer(work->view.wordSet, work->titleString, work->expStringBuf);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->view.detailWindow[1]), 188, 64, work->titleString,
                                   work->font, PRINT_COLOR(15, 2, 0));

    GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_DateLastPlayed, work->titleString);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->view.detailWindow[1]), 8, 96, work->titleString,
                                   work->font, PRINT_COLOR(15, 2, 0));
    day = WifiList_GetFriendParam(work->wifiList, friendIndex, WIFI_LIST_FRIEND_LAST_DAY);
    if (day != 0) {
        WordSetNumber(work->view.wordSet, 2, day, 2, 0, TRUE);
        WordSetNumber(work->view.wordSet, 0,
                      WifiList_GetFriendParam(work->wifiList, friendIndex, WIFI_LIST_FRIEND_LAST_YEAR), 4, 1, TRUE);
        WordSetNumber(work->view.wordSet, 1,
                      WifiList_GetFriendParam(work->wifiList, friendIndex, WIFI_LIST_FRIEND_LAST_MONTH), 2, 0, TRUE);
        GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_Empty_23, work->expStringBuf);
        GFL_WordSetFormatStringBuffer(work->view.wordSet, work->titleString, work->expStringBuf);
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->view.detailWindow[1]), 152, 96, work->titleString,
                                       work->font, PRINT_COLOR(15, 2, 0));
    }
    BmpWindow_FlushMap(work->view.detailWindow[1]);
    BmpWindow_FlushChar(work->view.detailWindow[1]);
    BmpWindow_FlushMap(work->view.detailWindow[0]);
    BmpWindow_FlushChar(work->view.detailWindow[0]);
    GFL_BGSystemQueueScriptLoad(7);

    WifiP2PMatch_IconWriteStatus(&work->icon, 6, 2, 1, status, gameMode, 0x20);
    if (WifiStatus_GetUseVoiceChat(friendStatus)) {
        icon = 0x2f;
    } else {
        icon = 0x2b;
    }
    WifiP2PMatch_IconWrite(&work->icon, 6, 28, 1, icon, 0);
    WifiP2PMatch_CreateTrainerActor(work, friendIndex, heapId);
    WifiP2PMatch_CreateTouchBar(work, heapId);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

// The message of a status, by its game mode. Sets the text colors
static int WifiP2PMatch_GetStatusMessage(u32 status, u32 gameMode, u32 *color) {
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    {
        int msgs[] = {
            WifiClub_Text_StandingBy, WifiClub_Text_StandingBy,   WifiClub_Text_StandingBy, WifiClub_Text_Talking,
            WifiClub_Text_VoiceChat,  WifiClub_Text_Xtransceiver, WifiClub_Text_Trade,      WifiClub_Text_Single,
            WifiClub_Text_Single,     WifiClub_Text_Double,       WifiClub_Text_Double,     WifiClub_Text_Triple,
            WifiClub_Text_Triple,     WifiClub_Text_Rotation,     WifiClub_Text_Rotation,   WifiClub_Text_Empty_30,
        };

        if (gameMode > WIFI_P2P_MATCH_GAME_MODE_MAX) {
            gameMode = WIFI_P2P_MATCH_GAME_MODE_MAX;
        }
        return msgs[gameMode];
    }
}

static BmpMenuListHeader sWifiP2PMatchBattleRulesMenuHeader = {
    NULL,
    NULL,
    NULL,
    6,
    6,
    0,
    16,
    0,
    0,
    1,
    15,
    2,
    0,
    0,
    BMP_MENU_LIST_SKIP_NONE,
    0,
    BMP_MENU_LIST_CURSOR_SHOW,
    NULL,
    16,
    16,
    NULL,
    NULL,
    NULL,
    NULL,
    20,
};

// The menu of a battle's rules, which shows the mode, the rule and the Wonder Launcher setting chosen: the player's,
// or those the friend sent
static void WifiP2PMatch_OpenBattleRulesMenu(WifiP2PMatchWork *work, BOOL fromParent) {
    if (fromParent) {
        sWifiP2PMatchBattleRulesOptions[0].msg = WifiClub_Text_BattleFormatSingleBattle + work->parent->battleMode;
        sWifiP2PMatchBattleRulesOptions[1].msg = WifiClub_Text_BattleRuleNoRestrictions + work->parent->battleRule;
        sWifiP2PMatchBattleRulesOptions[2].msg = WifiClub_Text_WonderLauncherOff_2 - work->parent->launcherChoice;
    } else {
        sWifiP2PMatchBattleRulesOptions[0].msg = WifiClub_Text_BattleFormatSingleBattle + work->battleMode;
        sWifiP2PMatchBattleRulesOptions[1].msg = WifiClub_Text_BattleRuleNoRestrictions + work->battleRule;
        sWifiP2PMatchBattleRulesOptions[2].msg = WifiClub_Text_WonderLauncherOff_2 - work->parent->launcher;
    }
    WifiP2PMatch_OpenListMenu(work, &sWifiP2PMatchBattleRulesMenuHeader, sWifiP2PMatchBattleRulesOptions, 6,
                              WIFI_P2P_MATCH_MENU_BATTLE_RULES, 30);
}

static void WifiP2PMatch_OpenBattleModeMenu(WifiP2PMatchWork *work) {
    sWifiP2PMatchSubMenuHeader.count = 5;
    sWifiP2PMatchSubMenuHeader.maxShown = 5;
    WifiP2PMatch_OpenListMenu(work, &sWifiP2PMatchSubMenuHeader, sWifiP2PMatchBattleModeOptions, 5,
                              WIFI_P2P_MATCH_MENU_BATTLE_MODE, 17);
}

static void WifiP2PMatch_OpenBattleRuleMenu(WifiP2PMatchWork *work) {
    sWifiP2PMatchSubMenuHeader.count = 3;
    sWifiP2PMatchSubMenuHeader.maxShown = 3;
    WifiP2PMatch_OpenListMenu(work, &sWifiP2PMatchSubMenuHeader, sWifiP2PMatchBattleRuleOptions, 3,
                              WIFI_P2P_MATCH_MENU_BATTLE_RULE, 17);
}

static void WifiP2PMatch_OpenShooterMenu(WifiP2PMatchWork *work) {
    sWifiP2PMatchSubMenuHeader.count = 3;
    sWifiP2PMatchSubMenuHeader.maxShown = 3;
    WifiP2PMatch_OpenListMenu(work, &sWifiP2PMatchSubMenuHeader, sWifiP2PMatchShooterOptions, 3,
                              WIFI_P2P_MATCH_MENU_SHOOTER, 20);
}

// The window over the party's icons: each Pokémon's level and gender
static void WifiP2PMatch_DrawPartyWindow(WifiP2PMatchWork *work, PokemonParty *party) {
    StringBuf *levelString;
    StringBuf *string;
    int count;
    int i;

    if (work->subWindow == NULL) {
        work->subWindow = BmpWindow_CreateDynamic(2, 1, 5, 30, 6, 15, 1);
    }
    BmpWindow_DrawFrame(work->subWindow, WINDOW_FRAME_TRANSFER_NONE, work->talkFrameChars, 14);
    levelString = GFL_StringBufCreate(64, WIFI_P2P_MATCH_HEAP);
    string = GFL_StringBufCreate(64, WIFI_P2P_MATCH_HEAP);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->subWindow), 0xff);
    BmpWindow_ClearScreen(work->subWindow);
    count = PokemonParty_GetPkmCount(party);
    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);
        u32 species;
        u32 sex;
        u32 level;
        u32 nidoranNickname;

        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
            continue;
        }
        // BUG: the species is meant, and the personality value is read, so the gender of a Nidoran whose name shows
        // it is printed as well
#ifdef BUGFIX
        species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
#else
        species = PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL);
#endif
        nidoranNickname = PokemonParty_GetParam(pkm, PKM_PARAM_NIDORAN_NICKNAME, NULL);
        level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
        sex = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
        GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_L_2, string);
        WordSetNumber(work->wordSet, 0, level, 3, 0, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, levelString, string);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->subWindow), i * 40 + 1, 32, levelString,
                                     work->smallFont);
        if (sex == GENDER_UNKNOWN) {
            continue;
        }
        if ((species == SPECIES_NIDORAN_F || species == SPECIES_NIDORAN_M) && !nidoranNickname) {
            continue;
        }
        if (sex == GENDER_MALE) {
            GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_Empty_44, string);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->subWindow), i * 40 + 30, 16, string, work->font);
        } else {
            GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_Empty_45, string);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->subWindow), i * 40 + 30, 16, string, work->font);
        }
    }
    GFL_StringBufFree(levelString);
    GFL_StringBufFree(string);
    BmpWindow_FlushMap(work->subWindow);
    BmpWindow_FlushChar(work->subWindow);
    GFL_BGSystemQueueScriptLoad(2);
}

static void WifiP2PMatch_FreePartyWindow(WifiP2PMatchWork *work) {
    if (work->subWindow != NULL) {
        BmpWindow_ClearScreen(work->subWindow);
        BmpWindow_ClearFrame(work->subWindow, WINDOW_FRAME_TRANSFER_VBLANK);
        BmpWindow_Free(work->subWindow);
        work->subWindow = NULL;
    }
}

// The icons of a party's Pokémon, from icon base on
static void WifiP2PMatch_CreatePartyIcons(WifiP2PMatchWork *work, PokemonParty *party, int base, ArcTool *arc) {
    int count = PokemonParty_GetPkmCount(party);
    int i;

    for (i = 0; i < count; i++) {
        BoxPkm *pkm = PokemonParty_ToBoxPkm(PokemonParty_GetPkm(party, i));
        CellActorSetup setup;

        setup.x = i * 40 + 22;
        setup.y = 54;
        setup.sequence = 0;
        setup.priority = 0;
        setup.bgPriority = 0;
        work->pokemonIconChars[base + i] =
            CellActorSystem_LoadChars(arc, PokemonIcon_GetFileOfPkm(pkm), FALSE, 0, WIFI_P2P_MATCH_HEAP);
        work->pokemonIcons[base + i] =
            CellActor_Create(work->cellActorUnit, work->pokemonIconChars[base + i], work->pokemonIconPalette,
                             work->pokemonIconCellAnims, &setup, 0, WIFI_P2P_MATCH_HEAP);
        CellActor_SetPalette(work->pokemonIcons[base + i], PokemonIcon_GetPaletteOfPkm(pkm), 1);
    }
}

// The icons of the party and of the Battle Box, hidden
static void WifiP2PMatch_CreatePokemonIcons(WifiP2PMatchWork *work, PokemonParty *party, PokemonParty *battleBox) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, WIFI_P2P_MATCH_HEAP);

    work->pokemonIconPalette =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), 0, 11 * 0x20, WIFI_P2P_MATCH_HEAP);
    work->pokemonIconCellAnims = CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(),
                                                               getOBJTileMapping_MainEng(), WIFI_P2P_MATCH_HEAP);
    WifiP2PMatch_CreatePartyIcons(work, party, 0, arc);
    WifiP2PMatch_CreatePartyIcons(work, battleBox, 6, arc);
    WifiP2PMatch_HidePokemonIcons(work);
    GFL_ArcToolFree(arc);
}

static void WifiP2PMatch_FreePokemonIcons(WifiP2PMatchWork *work) {
    int i;

    if (work->pokemonIcons[0] != NULL) {
        for (i = 0; i < 12; i++) {
            if (work->pokemonIcons[i] != NULL) {
                CellActor_Delete(work->pokemonIcons[i]);
                CellActorSystem_FreeChars(work->pokemonIconChars[i]);
            }
            work->pokemonIcons[i] = NULL;
        }
        CellActorSystem_FreePltt(work->pokemonIconPalette);
        CellActorSystem_FreeCellAnims(work->pokemonIconCellAnims);
    }
}

// Shows the first six icons and hides the other six, or the other way around
static void WifiP2PMatch_ShowPokemonIcons(WifiP2PMatchWork *work, BOOL first) {
    int i;

    for (i = 0; i < 6; i++) {
        if (work->pokemonIcons[i] != NULL) {
            if (first) {
                CellActor_SetAutoAnim(work->pokemonIcons[i], TRUE);
                CellActor_SetVisible(work->pokemonIcons[i], TRUE);
            } else {
                CellActor_SetAutoAnim(work->pokemonIcons[i], FALSE);
                CellActor_SetVisible(work->pokemonIcons[i], FALSE);
            }
        }
    }
    for (i = 6; i < 12; i++) {
        if (work->pokemonIcons[i] != NULL) {
            if (first) {
                CellActor_SetAutoAnim(work->pokemonIcons[i], FALSE);
                CellActor_SetVisible(work->pokemonIcons[i], FALSE);
            } else {
                CellActor_SetAutoAnim(work->pokemonIcons[i], TRUE);
                CellActor_SetVisible(work->pokemonIcons[i], TRUE);
            }
        }
    }
}

static void WifiP2PMatch_HidePokemonIcons(WifiP2PMatchWork *work) {
    int i;

    for (i = 0; i < 12; i++) {
        if (work->pokemonIcons[i] != NULL) {
            CellActor_SetAutoAnim(work->pokemonIcons[i], FALSE);
            CellActor_SetVisible(work->pokemonIcons[i], FALSE);
        }
    }
}

// The menu of the party and the Battle Box, which B doesn't close
static void WifiP2PMatch_OpenPartyMenu(WifiP2PMatchWork *work) {
    sWifiP2PMatchSubMenuHeader.count = 2;
    sWifiP2PMatchSubMenuHeader.maxShown = 2;
    WifiP2PMatch_OpenListMenu(work, &sWifiP2PMatchSubMenuHeader, sWifiP2PMatchPartyMenuOptions, 2,
                              WIFI_P2P_MATCH_MENU_PARTY, 18);
    BmpMenuList_SetCancelDisabled(work->list, TRUE);
}

// The window of the regulation's six rules, under a title (a WIFIP2PMATCH_RULES_*). The rules whose bit of failBits
// is set, those the party breaks, are in another color
static void WifiP2PMatch_DrawRulesWindow(WifiP2PMatchWork *work, u32 failBits, BOOL shooter, int kind) {
    int top = 4;
    int i;

    if (shooter == TRUE) {
        shooter = TRUE;
    } else {
        shooter = FALSE;
    }
    work->systemMessageWindow = WifiP2PMatch_FreeWindow(work->systemMessageWindow);
    if (kind == WIFI_P2P_MATCH_RULES_SHORT) {
        work->systemMessageWindow = BmpWindow_CreateDynamic(2, 2, 5, 26, 12, 15, 1);
    } else {
        work->systemMessageWindow = BmpWindow_CreateDynamic(2, 2, 5, 26, 16, 15, 1);
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(work->systemMessageWindow), 0xff);
    BmpWindow_ClearScreen(work->systemMessageWindow);
    BmpWindow_FlushMap(work->systemMessageWindow);
    BmpWindow_DrawFrame(work->systemMessageWindow, WINDOW_FRAME_TRANSFER_VBLANK, work->talkFrameChars, 14);
    GFL_TextRndResetColorIndexLUT();
    work->regulationPrintMessage =
        PokemonRegulation_CreatePrintMessage(work->regulation, work->wordSet, WIFI_P2P_MATCH_HEAP, shooter);
    if (kind == WIFI_P2P_MATCH_RULES_BATTLE_TYPE) {
        StringBuf *title = makeStringBufferLoadBattleTypeText(work->regulation, WIFI_P2P_MATCH_HEAP);

        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->systemMessageWindow), 0, 0, title, work->font);
        GFL_StringBufFree(title);
    } else if (kind != WIFI_P2P_MATCH_RULES_SHORT) {
        u32 messageId = WifiClub_Text_Party;

        if (kind != WIFI_P2P_MATCH_RULES_PARTY) {
            messageId = WifiClub_Text_BattleBox;
        }
        GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->expStringBuf);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->systemMessageWindow), 0, 0, work->expStringBuf,
                                     work->font);
    }
    if (kind == WIFI_P2P_MATCH_RULES_SHORT) {
        top = 0;
    }
    for (i = 0; i < 6; i++) {
        u16 color;

        if (failBits & (1 << i)) {
            color = PRINT_COLOR(4, 2, 0);
        } else {
            color = PRINT_COLOR(1, 2, 0);
        }
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->systemMessageWindow), 0, (top + i * 2) * 8,
                                       work->regulationPrintMessage->rule[i], work->font, color);
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->systemMessageWindow), 112, (top + i * 2) * 8,
                                       work->regulationPrintMessage->value[i], work->font, color);
    }
    BmpWindow_FlushChar(work->systemMessageWindow);
}

static void WifiP2PMatch_FreeRulesWindow(WifiP2PMatchWork *work) {
    PokemonRegulation_FreePrintMessage(work->regulationPrintMessage);
    work->regulationPrintMessage = NULL;
    work->systemMessageWindow = WifiP2PMatch_FreeWindow(work->systemMessageWindow);
}

// Shows the wait icon in the message window
static void WifiP2PMatch_StartWaitIcon(WifiP2PMatchWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    work->waitIcon = WaitIcon_CreateTCBEx(work->tcbManager, work->messageWindow, 15, 16, WIFI_P2P_MATCH_HEAP);
}

// Closes the party menu: the icons, the party window and the list
static void WifiP2PMatch_ClosePartyMenu(WifiP2PMatchWork *work) {
    if (work->listWindow != NULL) {
        WifiP2PMatch_FreePokemonIcons(work);
        WifiP2PMatch_FreePartyWindow(work);
        work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
        BmpMenuList_Free(work->list, NULL, NULL);
        ListMenuCore_FreeOptionList(work->menuOptions);
        work->menuOptions = NULL;
    }
}

// Starts the voice chat if both sides have it on, and tells the friends whether the player is using it
static void WifiP2PMatch_StartVoiceChat(WifiP2PMatchWork *work) {
    if (work->parent->voiceChat[0] && work->parent->voiceChat[1]) {
        DWCWrapper_SetVoiceChatEnabled(1);
        DWCWrapper_SetVoiceChatReady();
        DWCWrapper_StartVoiceChat();
        WifiP2PMatch_BgmVolumeFadeStart(work, 42);
        WifiStatus_SetUseVoiceChat(work->myStatus, TRUE);
    } else {
        WifiStatus_SetUseVoiceChat(work->myStatus, FALSE);
    }
}

// State 0x41: connected. The side that called asks what to do; the other waits
static int WifiP2PMatch_StateConnected(WifiP2PMatchWork *work, int seq) {
    GFL_NetSetAcceptConnect(NetHandle_GetOwn(), 0);
    if (!GFL_NetIsParent()) {
        work->result = WIFICLUB_CONNECTION_REQUEST;
        WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_WantPlay, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PLAY_YES_NO_START;
    } else {
        work->result = WIFICLUB_CONNECTION_RESPONSE;
        WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_AwaitingSResponse, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_P2P_MATCH_TIMING_SEQUENCE, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_TIMING_WAIT;
    }
    return seq;
}

// State 0x42
static int WifiP2PMatch_StatePlayYesNoStart(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    WifiP2PMatch_YesNoStart(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_PLAY_YES_NUMBER;
    return seq;
}

// State 0x43: play with the friend, or leave them
static int WifiP2PMatch_StatePlayYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    GFL_TextRndResetColorIndexLUT();
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_MESSAGE;
    } else {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_CANCEL_RESET;
    }
    WifiP2PMatch_EndMessage(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0x44: the parent asks what to play; the child waits
static int WifiP2PMatch_StateGameModeMessage(WifiP2PMatchWork *work, int seq) {
    GFL_NetSetAcceptConnect(NetHandle_GetOwn(), 0);
    if (GFL_NetIsParent()) {
        work->result = WIFICLUB_CONNECTION_REQUEST;
        WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_WhatWouldLike, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_MENU_OPEN;
    } else {
        work->result = WIFICLUB_CONNECTION_RESPONSE;
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_AwaitingFriendsDecisionPlease, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_P2P_MATCH_TIMING_SEQUENCE, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_TIMING_WAIT;
    }
    return seq;
}

// State 0x45
static int WifiP2PMatch_StateGameModeMenuOpen(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    WifiP2PMatch_OpenGameModeMenu(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_MENU;
    return seq;
}

// State 0x46: the menu of what to play. Voice chat and the Xtransceiver can't be chosen while the player's voice
// chat is off, and need the friend's to be on
static int WifiP2PMatch_StateGameModeMenu(WifiP2PMatchWork *work, int seq) {
    s32 ret;

    PrintWindow_Flush(&work->listPrintWindow, work->printQueue);
    ret = BmpMenuList_Update(work->list);
    switch (ret) {
    case WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT:
    case WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER:
        if (!work->parent->voiceChatEnabled) {
            return seq;
        }
        break;
    }
    if (ret != BMP_MENU_LIST_NULL) {
        WifiP2PMatch_EndMessage(work);
    }
    switch (ret) {
    case BMP_MENU_LIST_NULL:
        return seq;
    case BMP_MENU_LIST_CANCEL:
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_TALK_END_TIMING;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
        break;
    case WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT:
        if (!work->parent->voiceChat[1]) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_LooksLikeCantTalk, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_KEY_WAIT;
        } else {
            work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_ASK_VOICE_CHAT;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
        }
        break;
    case WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER:
        if (!work->parent->voiceChat[1]) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_LooksLikeCantTalk, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_KEY_WAIT;
        } else if (!canPlayerExchangePhotos() && isRunningOnDSi()) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_UsesCameraFunctionSend, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_NO_CAMERA_YES_NO_START;
        } else {
            work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_ASK_XTRANSCEIVER;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
        }
        break;
    case WIFI_P2P_MATCH_GAME_MODE_TRADE:
        if (!WifiP2PMatch_HasTwoPokemon(work)) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_NeedLeastTwoPokemon, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_KEY_WAIT;
        } else if (work->parent->voiceChat[0] != work->parent->voiceChat[1]) {
            work->voiceChatChangeGameMode = WIFI_P2P_MATCH_GAME_MODE_TRADE;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DIFF_MESSAGE;
        } else {
            work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_ASK_TRADE;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
        }
        break;
    case WIFI_P2P_MATCH_GAME_MODE_BATTLE:
        work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU_START;
        break;
    }
    work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
    BmpMenuList_Free(work->list, NULL, &work->menuCursor[WIFI_P2P_MATCH_MENU_STATUS]);
    ListMenuCore_FreeOptionList(work->menuOptions);
    return seq;
}

// State 0xa4
static int WifiP2PMatch_StateNoCameraYesNoStart(WifiP2PMatchWork *work, int seq) {
    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (WifiP2PMatch_IsMessageEnd(work)) {
        WifiP2PMatch_YesNoStart(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_NO_CAMERA_YES_NUMBER;
    }
    return seq;
}

// State 0xa5: use the Xtransceiver without the camera?
static int WifiP2PMatch_StateNoCameraYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret = WifiP2PMatch_YesNoMain(work);

    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_ASK_XTRANSCEIVER;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    } else {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_TALK_END_TIMING;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    }
    return seq;
}

// State 0xa6
static int WifiP2PMatch_StateAnswerNoCameraYesNoStart(WifiP2PMatchWork *work, int seq) {
    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (WifiP2PMatch_IsMessageEnd(work)) {
        WifiP2PMatch_YesNoStart(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ANSWER_NO_CAMERA_YES_NUMBER;
    }
    return seq;
}

// State 0xa7: the same question for the side that was asked
static int WifiP2PMatch_StateAnswerNoCameraYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret = WifiP2PMatch_YesNoMain(work);

    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_START_GAME;
        WifiP2PMatch_EndMessage(work);
    } else {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_DECLINED;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    }
    return seq;
}

// State 0x47: a key after a message, then the question of what to play again
static int WifiP2PMatch_StateGameModeKeyWait(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (GCTX_HIDGetPressedKeys()) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_MESSAGE;
    }
    return seq;
}

// States 0x4b to 0x4d: the child is asked whether to play what the parent chose; the parent waits
static int WifiP2PMatch_AskGameMode(WifiP2PMatchWork *work, int seq) {
    u32 msgs[] = { WifiClub_Text_WouldLikeTalkUsing, WifiClub_Text_WouldLikeTalkUsing_2, WifiClub_Text_Trade_2 };

    if (!GFL_NetIsParent()) {
        WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, msgs[work->modeSequence - WIFI_P2P_MATCH_SEQUENCE_ASK_VOICE_CHAT], FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ANSWER_YES_NO_START;
    } else {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_AwaitingFriendsDecisionPlease, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_P2P_MATCH_TIMING_SEQUENCE, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_TIMING_WAIT;
    }
    return seq;
}

// State 0x4b: voice chat
static int WifiP2PMatch_StateAskVoiceChat(WifiP2PMatchWork *work, int seq) {
    work->modeSequence = WIFI_P2P_MATCH_SEQUENCE_ASK_VOICE_CHAT;
    return WifiP2PMatch_AskGameMode(work, seq);
}

// State 0x4c: the Xtransceiver
static int WifiP2PMatch_StateAskXtransceiver(WifiP2PMatchWork *work, int seq) {
    work->modeSequence = WIFI_P2P_MATCH_SEQUENCE_ASK_XTRANSCEIVER;
    return WifiP2PMatch_AskGameMode(work, seq);
}

// State 0x4d: a trade
static int WifiP2PMatch_StateAskTrade(WifiP2PMatchWork *work, int seq) {
    work->modeSequence = WIFI_P2P_MATCH_SEQUENCE_ASK_TRADE;
    return WifiP2PMatch_AskGameMode(work, seq);
}

// State 0x4f
static int WifiP2PMatch_StateAnswerYesNoStart(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    WifiP2PMatch_YesNoStart(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_ANSWER_YES_NUMBER;
    return seq;
}

// State 0x50: the child's answer. A trade needs two Pokémon, and the Xtransceiver asks first on a DSi that can't
// send photos
static int WifiP2PMatch_StateAnswerYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    GFL_TextRndResetColorIndexLUT();
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        if (!WifiP2PMatch_HasTwoPokemon(work) && work->modeSequence == WIFI_P2P_MATCH_SEQUENCE_ASK_TRADE) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_NeedLeastTwoPokemon, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_TRADE_REFUSED_KEY_WAIT;
        } else if (!canPlayerExchangePhotos() && isRunningOnDSi() &&
                   work->modeSequence == WIFI_P2P_MATCH_SEQUENCE_ASK_XTRANSCEIVER) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_UsesCameraFunctionSend, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_ANSWER_NO_CAMERA_YES_NO_START;
        } else {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_START_GAME;
            WifiP2PMatch_EndMessage(work);
        }
    } else {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_DECLINED;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    }
    return seq;
}

// State 0x96: a key after the message that a trade needs two Pokémon
static int WifiP2PMatch_StateTradeRefusedKeyWait(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (!GCTX_HIDGetPressedKeys()) {
        return seq;
    }
    if (work->result == WIFICLUB_CONNECTION_REQUEST || work->result == WIFICLUB_CONNECTION_RESPONSE) {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_DECLINED;
    } else {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_UNABLE_MESSAGE;
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0x90: the offer was declined
static int WifiP2PMatch_StateDeclined(WifiP2PMatchWork *work, int seq) {
    if (GFL_NetIsParent()) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FriendApparentlyUnableParticipate, FALSE);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_P2P_MATCH_TIMING_SEQUENCE, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_TIMING_WAIT;
    } else {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_DeclinedOffer, FALSE);
        work->timer = 120;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_DECLINED_WAIT;
    }
    return seq;
}

// State 0x8f
static int WifiP2PMatch_StateDeclinedWait(WifiP2PMatchWork *work, int seq) {
    work->timer--;
    WifiP2PMatch_IsMessageEnd(work);
    if (work->timer < 0) {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_RETURN_FROM_GAME;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    }
    return seq;
}

// State 0x52
static int WifiP2PMatch_StateSendStartGame(WifiP2PMatchWork *work, int seq) {
    work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_START_GAME;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0x53
static int WifiP2PMatch_StateSendCancelReset(WifiP2PMatchWork *work, int seq) {
    work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_CANCEL_RESET;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0x85
static int WifiP2PMatch_StateSendRefusedMessage(WifiP2PMatchWork *work, int seq) {
    work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_REFUSED_MESSAGE;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0x51: both agreed. The voice chat goes on in the room; the Xtransceiver and a trade end the proc with their
// game mode as the Wi-Fi Club's next mode
static int WifiP2PMatch_StateStartGame(WifiP2PMatchWork *work, int seq) {
    u32 gameMode;

    WifiStatus_ResetVoiceChatMac(work->myStatus);
    work->calledFriendNumber = 0;
    switch (work->modeSequence) {
    case WIFI_P2P_MATCH_SEQUENCE_ASK_VOICE_CHAT:
        gameMode = WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT;
        break;
    case WIFI_P2P_MATCH_SEQUENCE_ASK_XTRANSCEIVER:
        gameMode = WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER;
        break;
    case WIFI_P2P_MATCH_SEQUENCE_ASK_TRADE:
        gameMode = WIFI_P2P_MATCH_GAME_MODE_TRADE;
        break;
    }
    switch (work->modeSequence) {
    case WIFI_P2P_MATCH_SEQUENCE_ASK_VOICE_CHAT:
        WifiP2PMatch_StartVoiceChat(work);
        WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_PressBButtonEnd, FALSE);
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_PLAYING, WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT);
        WifiP2PMatch_BgmVolumeFadeStart(work, 0);
        work->cancelReceived = 0;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_START;
        break;
    case WIFI_P2P_MATCH_SEQUENCE_ASK_XTRANSCEIVER:
        WifiP2PMatch_EndMessage(work);
        work->endSequence = gameMode;
        seq = WIFI_P2P_MATCH_PROC_END;
        break;
    case WIFI_P2P_MATCH_SEQUENCE_ASK_TRADE:
        WifiP2PMatch_StartVoiceChat(work);
        WifiP2PMatch_EndMessage(work);
        work->endSequence = gameMode;
        seq = WIFI_P2P_MATCH_PROC_END;
        break;
    }
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_PLAYING, gameMode);
    return seq;
}

// State 0x4e: opens the battle rule menu
static int WifiP2PMatch_StateBattleSetupMenuStart(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_OpenBattleRulesMenu(work, TRUE);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU;
    return seq;
}

// State 0x54: the battle rule menu. Its options' values are the states to go to
static int WifiP2PMatch_StateBattleSetupMenu(WifiP2PMatchWork *work, int seq) {
    s32 ret;

    PrintWindow_Flush(&work->listPrintWindow, work->printQueue);
    ret = BmpMenuList_Update(work->list);
    if (ret == BMP_MENU_LIST_NULL) {
        return seq;
    }
    WifiP2PMatch_EndMessage(work);
    work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
    BmpMenuList_Free(work->list, NULL, &work->menuCursor[WIFI_P2P_MATCH_MENU_BATTLE_RULES]);
    ListMenuCore_FreeOptionList(work->menuOptions);
    if (ret == BMP_MENU_LIST_CANCEL) {
        if (work->result == WIFICLUB_CONNECTION_REQUEST || work->result == WIFICLUB_CONNECTION_RESPONSE) {
            WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_WhatWouldLike, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_MENU_OPEN;
        } else {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_MENU_START;
        }
    } else {
        if (work->result == WIFICLUB_CONNECTION_REQUEST || work->result == WIFICLUB_CONNECTION_RESPONSE) {
            work->seq = ret;
        } else if (ret == WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_DECIDE) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_RECRUIT_START;
        } else {
            work->seq = ret;
        }
    }
    return seq;
}

// State 0x55: opens the battle mode menu
static int WifiP2PMatch_StateBattleModeMenuStart(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_OpenBattleModeMenu(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_MODE_MENU;
    return seq;
}

// State 0x56: the battle mode menu
static int WifiP2PMatch_StateBattleModeMenu(WifiP2PMatchWork *work, int seq) {
    s32 ret;

    PrintWindow_Flush(&work->listPrintWindow, work->printQueue);
    ret = BmpMenuList_Update(work->list);
    switch (ret) {
    case BMP_MENU_LIST_NULL:
        return seq;
    default:
        work->battleMode = ret;
        work->parent->battleMode = ret;
        break;
    case BMP_MENU_LIST_CANCEL:
        break;
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU_START;
    WifiP2PMatch_EndMessage(work);
    work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
    BmpMenuList_Free(work->list, NULL, &work->menuCursor[WIFI_P2P_MATCH_MENU_BATTLE_MODE]);
    ListMenuCore_FreeOptionList(work->menuOptions);
    return seq;
}

// State 0x57: opens the battle rule (no restrictions or flat) menu
static int WifiP2PMatch_StateBattleRuleMenuStart(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_OpenBattleRuleMenu(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_RULE_MENU;
    return seq;
}

// State 0x58: the no restrictions or flat menu
static int WifiP2PMatch_StateBattleRuleMenu(WifiP2PMatchWork *work, int seq) {
    s32 ret;

    PrintWindow_Flush(&work->listPrintWindow, work->printQueue);
    ret = BmpMenuList_Update(work->list);
    switch (ret) {
    case BMP_MENU_LIST_NULL:
        return seq;
    default:
        work->battleRule = ret;
        work->parent->battleRule = ret;
        break;
    case BMP_MENU_LIST_CANCEL:
        break;
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU_START;
    WifiP2PMatch_EndMessage(work);
    work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
    BmpMenuList_Free(work->list, NULL, &work->menuCursor[WIFI_P2P_MATCH_MENU_BATTLE_RULE]);
    ListMenuCore_FreeOptionList(work->menuOptions);
    return seq;
}

// State 0x59: opens the Wonder Launcher menu
static int WifiP2PMatch_StateShooterMenuStart(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_OpenShooterMenu(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SHOOTER_MENU;
    return seq;
}

// State 0x5a: the Wonder Launcher menu
static int WifiP2PMatch_StateShooterMenu(WifiP2PMatchWork *work, int seq) {
    s32 ret;

    PrintWindow_Flush(&work->listPrintWindow, work->printQueue);
    ret = BmpMenuList_Update(work->list);
    switch (ret) {
    case BMP_MENU_LIST_NULL:
        return seq;
    default:
        work->parent->launcherChoice = 1 - ret;
        break;
    case BMP_MENU_LIST_CANCEL:
        break;
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU_START;
    WifiP2PMatch_EndMessage(work);
    work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
    BmpMenuList_Free(work->list, NULL, &work->menuCursor[WIFI_P2P_MATCH_MENU_SHOOTER]);
    ListMenuCore_FreeOptionList(work->menuOptions);
    return seq;
}

// Checks the player's party against a regulation
static u32 WifiP2PMatch_CheckParty(Regulation *regulation, GameData *gameData, u32 *flags) {
    *flags = 0;
    return PokemonRegulation_CheckParty(regulation, GameData_GetParty(gameData), flags);
}

// The Battle Box as a new party, or NULL when it is empty
static PokemonParty *WifiP2PMatch_CreateBattleBoxParty(GameData *gameData) {
    BattleBoxSave *battleBox = getBattleBox(GameData_GetSaveControl(gameData));

    if (BattleBoxSave_HasPkm(battleBox) == FALSE) {
        return NULL;
    }
    return convertBoxedPokemonSetToParty(battleBox, WIFI_P2P_MATCH_HEAP);
}

static void WifiP2PMatch_FreeBattleBoxParty(PokemonParty *party) {
    if (party != NULL) {
        GFL_HeapFree(party);
    }
}

// Checks the Battle Box's party against a regulation; every flag is set when there is none
static u32 WifiP2PMatch_CheckBattleBoxParty(Regulation *regulation, PokemonParty *party, u32 *flags) {
    u32 ret = 4;

    *flags = 0;
    if (party != NULL) {
        ret = PokemonRegulation_CheckParty(regulation, party, flags);
    } else {
        *flags = 0xffffffff;
    }
    return ret;
}

// Loads the regulation of the battle chosen here (0) or of the one the partner chose (1), and returns its code: the
// file, with the top bit for the Wonder Launcher
static u32 WifiP2PMatch_LoadRegulation(WifiP2PMatchWork *work, int which) {
    u32 battleMode;
    u32 battleRule;
    u32 shooter;
    u32 code;

    switch (which) {
    case WIFI_P2P_MATCH_REGULATION_WORK:
    default:
        battleMode = work->battleMode;
        battleRule = work->battleRule;
        shooter = work->parent->launcher;
        break;
    case WIFI_P2P_MATCH_REGULATION_PARENT:
        battleMode = work->parent->battleMode;
        battleRule = work->parent->battleRule;
        shooter = work->parent->launcherChoice;
        break;
    }
    code = sWifiP2PMatchRegulationFiles[battleMode + battleRule * 4];
    if (work->regulation != NULL) {
        GFL_HeapFree(work->regulation);
    }
    work->regulation = PokemonRegulation_LoadNew(code, WIFI_P2P_MATCH_HEAP);
    if (shooter) {
        code |= 0x80000000;
    }
    return code;
}

static u32 WifiP2PMatch_LoadMyRegulation(WifiP2PMatchWork *work) {
    return WifiP2PMatch_LoadRegulation(work, WIFI_P2P_MATCH_REGULATION_WORK);
}

// Sets the battle mode, the rule and the Wonder Launcher flag from a regulation code
static void WifiP2PMatch_SetRegulationCode(WifiP2PMatchWork *work, u32 regulationCode) {
    int i;

    work->parent->launcher = (regulationCode & 0x80000000) ? TRUE : FALSE;
    regulationCode &= 0xfffffff;
    for (i = 0; i < NELEMS(sWifiP2PMatchRegulationFiles); i++) {
        if (regulationCode == sWifiP2PMatchRegulationFiles[i]) {
            work->battleMode = i % 4;
            work->battleRule = i / 4;
        }
    }
}

// State 0x5b: the rules are decided. Loads the regulation and checks the parties against it
static int WifiP2PMatch_StateBattleSetupDecide(WifiP2PMatchWork *work, int seq) {
    if (work->result == WIFICLUB_CONNECTION_REQUEST || work->result == WIFICLUB_CONNECTION_RECRUIT) {
        WifiP2PMatch_LoadRegulation(work, WIFI_P2P_MATCH_REGULATION_PARENT);
    } else {
        WifiP2PMatch_LoadRegulation(work, WIFI_P2P_MATCH_REGULATION_WORK);
    }
    if (!WifiP2PMatch_PassesRegulation(work)) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_NotMeetConditionsCannot, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_REGULATION_FAIL_PARTY;
        return seq;
    }
    work->voiceChatChangeGameMode = WIFI_P2P_MATCH_GAME_MODE_BATTLE;
    if (work->parent->voiceChat[0] != work->parent->voiceChat[1]) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DIFF_MESSAGE;
    } else {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_REGULATION_SEND;
    }
    WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
    if (work->result == WIFICLUB_CONNECTION_REQUEST || work->result == WIFICLUB_CONNECTION_RESPONSE) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_Communicating, FALSE);
    } else {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_AwaitingFriendsDecisionPlease, FALSE);
    }
    WifiP2PMatch_StartWaitIcon(work);
    return seq;
}

// State 0x63: shows what of the party breaks the rules
static int WifiP2PMatch_StateRegulationFailParty(WifiP2PMatchWork *work, int seq) {
    u32 flags;

    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (GCTX_HIDGetPressedKeys()) {
        WifiP2PMatch_EndMessage(work);
        WifiP2PMatch_CheckParty(work->regulation, work->gameData, &flags);
        if (work->result == WIFICLUB_CONNECTION_REQUEST || work->result == WIFICLUB_CONNECTION_RECRUIT) {
            WifiP2PMatch_DrawRulesWindow(work, flags, work->parent->launcherChoice, WIFI_P2P_MATCH_RULES_PARTY);
        } else {
            WifiP2PMatch_DrawRulesWindow(work, flags, work->parent->launcher, WIFI_P2P_MATCH_RULES_PARTY);
        }
        work->seq = WIFI_P2P_MATCH_SEQUENCE_REGULATION_FAIL_BATTLE_BOX;
    }
    return seq;
}

// State 0x77: shows what of the Battle Box breaks the rules, if there is one
static int WifiP2PMatch_StateRegulationFailBattleBox(WifiP2PMatchWork *work, int seq) {
    u32 flags;

    if (GCTX_HIDGetPressedKeys()) {
        WifiP2PMatch_FreeRulesWindow(work);
        if (work->battleBoxParty != NULL) {
            WifiP2PMatch_CheckBattleBoxParty(work->regulation, work->battleBoxParty, &flags);
            if (work->result == WIFICLUB_CONNECTION_REQUEST || work->result == WIFICLUB_CONNECTION_RECRUIT) {
                WifiP2PMatch_DrawRulesWindow(work, flags, work->parent->launcherChoice,
                                             WIFI_P2P_MATCH_RULES_BATTLE_BOX);
            } else {
                WifiP2PMatch_DrawRulesWindow(work, flags, work->parent->launcher, WIFI_P2P_MATCH_RULES_BATTLE_BOX);
            }
            work->seq = WIFI_P2P_MATCH_SEQUENCE_REGULATION_FAIL_END;
        } else {
            switch (work->result) {
            case WIFICLUB_CONNECTION_REQUEST:
                work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU_START;
                break;
            case WIFICLUB_CONNECTION_JOIN:
                work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_UNABLE_MESSAGE;
                work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
                break;
            case WIFICLUB_CONNECTION_RESPONSE:
                work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_DECLINED;
                work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
                break;
            default:
                work->seq = WIFI_P2P_MATCH_SEQUENCE_BACK_TO_ROOM;
                break;
            }
        }
    }
    return seq;
}

// State 0x78: closes the rules window and goes back by who asked
static int WifiP2PMatch_StateRegulationFailEnd(WifiP2PMatchWork *work, int seq) {
    if (GCTX_HIDGetPressedKeys()) {
        WifiP2PMatch_FreeRulesWindow(work);
        WifiP2PMatch_EndMessage(work);
        switch (work->result) {
        case WIFICLUB_CONNECTION_REQUEST:
            work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU_START;
            break;
        case WIFICLUB_CONNECTION_JOIN:
            work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_UNABLE_MESSAGE;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
            break;
        case WIFICLUB_CONNECTION_RESPONSE:
            work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_DECLINED;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
            break;
        default:
            work->seq = WIFI_P2P_MATCH_SEQUENCE_BACK_TO_ROOM;
            break;
        }
    }
    return seq;
}

// State 0x5c: shows the rules of the battle
static int WifiP2PMatch_StateRulesShow(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_LoadRegulation(work, WIFI_P2P_MATCH_REGULATION_PARENT);
    WifiP2PMatch_DrawRulesWindow(work, 0, work->parent->launcherChoice, WIFI_P2P_MATCH_RULES_BATTLE_TYPE);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_RULES_SHOW_WAIT;
    return seq;
}

// State 0x5d
static int WifiP2PMatch_StateRulesShowWait(WifiP2PMatchWork *work, int seq) {
    if (GCTX_HIDGetPressedKeys()) {
        WifiP2PMatch_FreeRulesWindow(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU_START;
    }
    return seq;
}

// State 0x5e: the child sees the battle the parent chose, the parent waits
static int WifiP2PMatch_StateBattleOfferShow(WifiP2PMatchWork *work, int seq) {
    if (!GFL_NetIsParent()) {
        WifiP2PMatch_LoadMyRegulation(work);
        WifiP2PMatch_DrawRulesWindow(work, 0, work->parent->launcher, WIFI_P2P_MATCH_RULES_SHORT);
        WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
        WifiP2PMatch_PrintMessageCore(
            work, WifiClub_Text_WillHaveSingleBattle + work->battleMode + work->battleRule * 4, FALSE, TRUE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_MESSAGE_WAIT;
    } else {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_AwaitingFriendsDecisionPlease, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_TIMING_WAIT;
    }
    return seq;
}

// State 0x7a
static int WifiP2PMatch_StateBattleOfferMessageWait(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_KEY_WAIT;
    return seq;
}

// State 0x7b
static int WifiP2PMatch_StateBattleOfferKeyWait(WifiP2PMatchWork *work, int seq) {
    if (GCTX_HIDGetPressedKeys()) {
        WifiP2PMatch_FreeRulesWindow(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_YES_NO_GO;
    }
    return seq;
}

// State 0x7c
static int WifiP2PMatch_StateBattleOfferYesNoGo(WifiP2PMatchWork *work, int seq) {
    work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_YES_NO_START;
    return seq;
}

// State 0x5f
static int WifiP2PMatch_StateUnused5F(WifiP2PMatchWork *work, int seq) {
    return seq;
}

// State 0x60
static int WifiP2PMatch_StateBattleOfferYesNoStart(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_YesNoStart(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_YES_NUMBER;
    return seq;
}

// State 0x61: whether the child accepts the battle
static int WifiP2PMatch_StateBattleOfferYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    GFL_TextRndResetColorIndexLUT();
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_CHECK_PARTY;
        WifiP2PMatch_EndMessage(work);
    } else {
        if (work->result == WIFICLUB_CONNECTION_RECRUIT || work->result == WIFICLUB_CONNECTION_JOIN) {
            work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_CANCEL_RESET;
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_RequestHasBeenSuspended, FALSE);
        } else {
            work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_DECLINED;
        }
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    }
    return seq;
}

// State 0x8c
static int WifiP2PMatch_StatePlayAgainKeyWait(WifiP2PMatchWork *work, int seq) {
    if (GCTX_HIDGetPressedKeys()) {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_PLAY_AGAIN_ASK;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    }
    return seq;
}

// State 0x62: the child's parties against the rules
static int WifiP2PMatch_StateBattleOfferCheckParty(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_LoadMyRegulation(work);
    if (!WifiP2PMatch_PassesRegulation(work)) {
        switch (work->result) {
        case WIFICLUB_CONNECTION_REQUEST:
            work->seq = WIFI_P2P_MATCH_SEQUENCE_REGULATION_FAIL_KEY_WAIT;
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_NotMeetConditionsCannot, FALSE);
            return seq;
        case WIFICLUB_CONNECTION_JOIN:
        case WIFICLUB_CONNECTION_RESPONSE:
            work->seq = WIFI_P2P_MATCH_SEQUENCE_REGULATION_FAIL_PARTY;
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_NotMeetConditionsCannot, FALSE);
            return seq;
        default:
            work->seq = WIFI_P2P_MATCH_SEQUENCE_TRADE_REFUSED_KEY_WAIT;
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_NotMeetConditionsCannot, FALSE);
            return seq;
        }
    }
    work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_PARTY_SELECT_START;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0x9d
static int WifiP2PMatch_StateRegulationFailKeyWait(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (!GCTX_HIDGetPressedKeys()) {
        return seq;
    }
    work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_PLAY_AGAIN_ASK;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0x64: the party is chosen at once when only it passes the rules and there is no Battle Box
static int WifiP2PMatch_StatePartySelectStart(WifiP2PMatchWork *work, int seq) {
    u32 flags;
    int id = 0;

    if (!GFL_NetIsParent()) {
        id = 1;
    }
    if (WifiP2PMatch_CheckBattleBoxParty(work->regulation, work->battleBoxParty, &flags) != 0 &&
        work->battleBoxParty == NULL) {
        PokemonParty_Copy(GameData_GetParty(work->gameData), work->parent->parties[id]);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_SEND;
    } else {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_PleaseSelectWhetherUse, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU_START;
    }
    return seq;
}

// State 0x65: opens the party or Battle Box menu
static int WifiP2PMatch_StatePartyMenuStart(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    work->partyMenuCursorRow = 2;
    WifiP2PMatch_OpenPartyMenu(work);
    WifiP2PMatch_CreatePokemonIcons(work, GameData_GetParty(work->gameData), work->battleBoxParty);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU;
    return seq;
}

// State 0x66: the party or Battle Box menu
static int WifiP2PMatch_StatePartyMenu(WifiP2PMatchWork *work, int seq) {
    s32 ret;
    u32 flags;
    u16 listTop;
    u16 cursorRow;
    int id = 0;

    PrintWindow_Flush(&work->listPrintWindow, work->printQueue);
    ret = BmpMenuList_Update(work->list);
    BmpMenuList_GetPosition(work->list, &listTop, &cursorRow);
    if (cursorRow != work->partyMenuCursorRow) {
        work->partyMenuCursorRow = cursorRow;
        if (cursorRow == WIFI_P2P_MATCH_PARTY_SOURCE_PARTY) {
            WifiP2PMatch_DrawPartyWindow(work, GameData_GetParty(work->gameData));
            WifiP2PMatch_ShowPokemonIcons(work, TRUE);
        } else {
            WifiP2PMatch_DrawPartyWindow(work, work->battleBoxParty);
            WifiP2PMatch_ShowPokemonIcons(work, FALSE);
        }
    }
    if (!GFL_NetIsParent()) {
        id = 1;
    }
    switch (ret) {
    case BMP_MENU_LIST_NULL:
        return seq;
    case BMP_MENU_LIST_CANCEL:
        return seq;
    case WIFI_P2P_MATCH_PARTY_SOURCE_PARTY:
        if (WifiP2PMatch_CheckParty(work->regulation, work->gameData, &flags) != 0) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_NotMeetConditionsCannot, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU_FAIL_PARTY;
            WifiP2PMatch_ClosePartyMenu(work);
            return seq;
        }
        PokemonParty_Copy(GameData_GetParty(work->gameData), work->parent->parties[id]);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_SEND;
        break;
    case WIFI_P2P_MATCH_PARTY_SOURCE_BATTLE_BOX:
        if (WifiP2PMatch_CheckBattleBoxParty(work->regulation, work->battleBoxParty, &flags) != 0) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_NotMeetConditionsCannot, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU_FAIL_BATTLE_BOX;
            WifiP2PMatch_ClosePartyMenu(work);
            return seq;
        }
        PokemonParty_Copy(work->battleBoxParty, work->parent->parties[id]);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_SEND;
        break;
    }
    WifiP2PMatch_ClosePartyMenu(work);
    WifiP2PMatch_EndMessage(work);
    return seq;
}

// State 0x67: sends the party
static int WifiP2PMatch_StatePartySend(WifiP2PMatchWork *work, int seq) {
    int id = 0;

    if (!GFL_NetIsParent()) {
        id = 1;
    }
    if (GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff,
                                    WIFI_P2P_MATCH_NET_COMMAND_BASE + WIFI_P2P_MATCH_NET_COMMAND_PARTY,
                                    PokemonParty_GetSaveDataSize(), work->parent->parties[id], 0, FALSE, TRUE)) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_AwaitingFriendsDecisionPlease, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_SEND_TIMING;
    }
    return seq;
}

// State 0x98
static int WifiP2PMatch_StatePartySendTiming(WifiP2PMatchWork *work, int seq) {
    if (WifiP2PMatch_IsMessageEnd(work)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x11, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_SEND_WAIT;
    }
    return seq;
}

// State 0x68: both parties are sent. Says how many Pokémon to choose
static int WifiP2PMatch_StatePartySendWait(WifiP2PMatchWork *work, int seq) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x11, 10)) {
        u32 min = Regulation_GetParam(work->regulation, REGULATION_PARAM_MIN_COUNT);
        u32 max = Regulation_GetParam(work->regulation, REGULATION_PARAM_MAX_COUNT);

        u32 messageId;

        if (min == 3 && max == 3) {
            messageId = WifiClub_Text_PleaseSelectThreePokemon;
        } else if (min == 4 && max == 4) {
            messageId = WifiClub_Text_PleaseSelectFourPokemon;
        } else if (min == 6 && max == 6) {
            messageId = WifiClub_Text_PleaseSelectSixPokemon;
        } else {
            messageId = WifiClub_Text_PleaseChoosePokemonWill;
        }
        WifiP2PMatch_PrintMessage(work, messageId, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        work->timer = 120;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_START_WAIT;
    }
    return seq;
}

// State 0x69
static int WifiP2PMatch_StateBattleStartWait(WifiP2PMatchWork *work, int seq) {
    if (WifiP2PMatch_IsMessageEnd(work)) {
        if (work->timer-- < 0) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_START;
        }
    }
    return seq;
}

// State 0x6a: leaves for the battle. Ends the proc
static int WifiP2PMatch_StateBattleStart(WifiP2PMatchWork *work, int seq) {
    u32 gameMode;

    WifiStatus_ResetVoiceChatMac(work->myStatus);
    work->calledFriendNumber = 0;
    {
        u32 gameModes[8] = { WIFICLUB_BATTLE_SINGLE,      WIFICLUB_BATTLE_SINGLE_FLAT,  WIFICLUB_BATTLE_DOUBLE,
                             WIFICLUB_BATTLE_DOUBLE_FLAT, WIFICLUB_BATTLE_TRIPLE,       WIFICLUB_BATTLE_TRIPLE_FLAT,
                             WIFICLUB_BATTLE_ROTATION,    WIFICLUB_BATTLE_ROTATION_FLAT };

        gameMode = gameModes[work->battleRule + work->battleMode * 2];
    }
    work->endSequence = gameMode;
    WifiP2PMatch_StartVoiceChat(work);
    WifiP2PMatch_EndMessage(work);
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_PLAYING, gameMode);
    return WIFI_P2P_MATCH_PROC_END;
}

// State 0x6b: shows what of the party breaks the rules, then the menu again
static int WifiP2PMatch_StatePartyMenuFailParty(WifiP2PMatchWork *work, int seq) {
    u32 flags;

    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (GCTX_HIDGetPressedKeys()) {
        WifiP2PMatch_EndMessage(work);
        WifiP2PMatch_CheckParty(work->regulation, work->gameData, &flags);
        WifiP2PMatch_DrawRulesWindow(work, flags, work->parent->launcher, WIFI_P2P_MATCH_RULES_PARTY);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU_FAIL_END;
    }
    return seq;
}

// State 0x6c: the same for the Battle Box
static int WifiP2PMatch_StatePartyMenuFailBattleBox(WifiP2PMatchWork *work, int seq) {
    u32 flags;

    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (GCTX_HIDGetPressedKeys()) {
        WifiP2PMatch_EndMessage(work);
        WifiP2PMatch_CheckBattleBoxParty(work->regulation, work->battleBoxParty, &flags);
        WifiP2PMatch_DrawRulesWindow(work, flags, work->parent->launcher, WIFI_P2P_MATCH_RULES_BATTLE_BOX);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU_FAIL_END;
    }
    return seq;
}

// State 0x6d
static int WifiP2PMatch_StatePartyMenuFailEnd(WifiP2PMatchWork *work, int seq) {
    if (GCTX_HIDGetPressedKeys()) {
        WifiP2PMatch_FreeRulesWindow(work);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_PleaseSelectWhetherUse, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PARTY_MENU_START;
    }
    return seq;
}

// State 0x6e: after a battle, the child is asked to play again and the parent waits
static int WifiP2PMatch_StatePlayAgainAsk(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (!GFL_NetIsParent()) {
        WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_WouldLikePlayAgain, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_PLAY_AGAIN_YES_NO_START;
    } else {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_TIMING_WAIT;
    }
    return seq;
}

// State 0x6f
static int WifiP2PMatch_StatePlayAgainYesNoStart(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    WifiP2PMatch_YesNoStart(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_PLAY_AGAIN_YES_NUMBER;
    return seq;
}

// State 0x70: whether to play again
static int WifiP2PMatch_StatePlayAgainYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    GFL_TextRndResetColorIndexLUT();
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_MESSAGE;
    } else {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_CANCEL_RESET;
    }
    WifiP2PMatch_EndMessage(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0x48: both sides go to the state that was sent
static int WifiP2PMatch_StateSyncSequenceWait(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_IsMessageEnd(work);
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1a, 10)) {
        if (work->recvSequence != 0) {
            work->seq = work->recvSequence;
        } else {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
        }
        work->recvSequence = 0;
    }
    return seq;
}

// State 0x49
static int WifiP2PMatch_StateSyncSequenceTimingWait(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_IsMessageEnd(work);
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1b, 10)) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_WAIT;
    }
    return seq;
}

// State 0x9b
static int WifiP2PMatch_StateTalkEndTiming(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x19, 10);
    work->result = WIFICLUB_CONNECTION_NONE;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_TALK_END_TIMING_WAIT;
    return seq;
}

// State 0x9c
static int WifiP2PMatch_StateTalkEndTimingWait(WifiP2PMatchWork *work, int seq) {
    if (!NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x19, 10)) {
        return seq;
    }
    GflNet_SetAutoExit(0);
    GFL_NetSetDisconnectError(FALSE);
    if (GFL_NetIsParent()) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_EndedConversation, FALSE);
    } else {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FriendBusyEndingCommunication, FALSE);
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_START;
    return seq;
}

// State 0xa8
static int WifiP2PMatch_StateDeclineReset(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    GflNet_SetAutoExit(0);
    GFL_NetSetDisconnectError(FALSE);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_DECLINE_MESSAGE;
    return seq;
}

// State 0xa9
static int WifiP2PMatch_StateDeclineMessage(WifiP2PMatchWork *work, int seq) {
    if (work->result == WIFICLUB_CONNECTION_JOIN || work->result == WIFICLUB_CONNECTION_REQUEST) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FriendBusyEndingCommunication, FALSE);
    } else {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_EndedConversation, FALSE);
    }
    work->result = WIFICLUB_CONNECTION_NONE;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_START;
    return seq;
}

// State 0x4a
static int WifiP2PMatch_StateCancelReset(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    GflNet_SetAutoExit(0);
    GFL_NetSetDisconnectError(FALSE);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_CANCEL_MESSAGE;
    return seq;
}

// State 0x99
static int WifiP2PMatch_StateCancelMessage(WifiP2PMatchWork *work, int seq) {
    if (work->result == WIFICLUB_CONNECTION_JOIN || work->result == WIFICLUB_CONNECTION_REQUEST) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_EndedConversation, FALSE);
    } else {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FriendBusyEndingCommunication, FALSE);
    }
    work->result = WIFICLUB_CONNECTION_NONE;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_START;
    return seq;
}

// State 0x8d
static int WifiP2PMatch_StateGoDisconnect(WifiP2PMatchWork *work, int seq) {
    work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
    return seq;
}

// State 0x84
static int WifiP2PMatch_StateRefusedMessage(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    if (GFL_NetIsParent()) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FriendApparentlyUnableParticipate, FALSE);
    } else {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_DeclinedOffer, FALSE);
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_START;
    return seq;
}

// State 0x8e
static int WifiP2PMatch_StateDisconnectStart(WifiP2PMatchWork *work, int seq) {
    GflNet_SetAutoExit(0);
    GFL_NetSetDisconnectError(FALSE);
    work->timer = 0;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_CUT_CONNECTION;
    return seq;
}

// State 0x7d: the two sides' voice chat settings differ
static int WifiP2PMatch_StateVoiceChatDiffMessage(WifiP2PMatchWork *work, int seq) {
    u32 messageId = WifiClub_Text_VoiceChatWillTurned;

    if (work->parent->voiceChat[1] == 0) {
        messageId = WifiClub_Text_VoiceChatWillTurned_2;
    }
    WifiP2PMatch_PrintMessage(work, messageId, FALSE);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DIFF_YES_NO_START;
    return seq;
}

// State 0x7e
static int WifiP2PMatch_StateVoiceChatDiffYesNoStart(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    WifiP2PMatch_YesNoStart(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DIFF_YES_NUMBER;
    return seq;
}

// State 0x7f
static int WifiP2PMatch_StateVoiceChatDiffYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    GFL_TextRndResetColorIndexLUT();
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_SEND;
    } else {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DIFF_NUMBER;
    }
    WifiP2PMatch_EndMessage(work);
    return seq;
}

// State 0x86
static int WifiP2PMatch_StateVoiceChatDiffNumber(WifiP2PMatchWork *work, int seq) {
    work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_CANCEL_RESET;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0x80: sends the game mode and the changed voice chat setting
static int WifiP2PMatch_StateVoiceChatSend(WifiP2PMatchWork *work, int seq) {
    u16 data[2];

    data[0] = WifiP2PMatch_GetGameMode(work, work->myStatus);
    data[1] = 1 - work->parent->voiceChatEnabled;
    if (GFL_NetSendCommand(NetHandle_GetOwn(),
                           WIFI_P2P_MATCH_NET_COMMAND_BASE + WIFI_P2P_MATCH_NET_COMMAND_CONNECT_DATA, sizeof(data),
                           data)) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_REGULATION_SEND;
        WifiStatus_SetUseVoiceChat(work->myStatus, data[1]);
    }
    return seq;
}

// State 0x81: sends the regulation code
static int WifiP2PMatch_StateRegulationSend(WifiP2PMatchWork *work, int seq) {
    u32 code;

    if (work->voiceChatChangeGameMode == WIFI_P2P_MATCH_GAME_MODE_TRADE) {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_ASK_TRADE;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    } else {
        if (work->result == WIFICLUB_CONNECTION_REQUEST || work->result == WIFICLUB_CONNECTION_RECRUIT) {
            code = WifiP2PMatch_LoadRegulation(work, WIFI_P2P_MATCH_REGULATION_PARENT);
        } else {
            code = WifiP2PMatch_LoadRegulation(work, WIFI_P2P_MATCH_REGULATION_WORK);
        }
        if (GFL_NetSendCommand(NetHandle_GetOwn(),
                               WIFI_P2P_MATCH_NET_COMMAND_BASE + WIFI_P2P_MATCH_NET_COMMAND_REGULATION, sizeof(code),
                               &code)) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_REGULATION_SEND_END;
        }
    }
    return seq;
}

// State 0x82
static int WifiP2PMatch_StateRegulationSendEnd(WifiP2PMatchWork *work, int seq) {
    work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_BATTLE_OFFER_SHOW;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0x8a: the state in sendSequence is sent to the partner, and both sides go to it
static int WifiP2PMatch_StateSendSequenceTiming(WifiP2PMatchWork *work, int seq) {
    NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 10);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE;
    return seq;
}

// State 0x8b
static int WifiP2PMatch_StateSendSequence(WifiP2PMatchWork *work, int seq) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1b, 10)) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(),
                               WIFI_P2P_MATCH_NET_COMMAND_BASE + WIFI_P2P_MATCH_NET_COMMAND_NEXT_SEQUENCE,
                               sizeof(work->sendSequence), &work->sendSequence)) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_WAIT;
        }
    }
    return seq;
}

// State 0x97
static int WifiP2PMatch_StateUnableMessage(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    work->result = WIFICLUB_CONNECTION_NONE;
    GflNet_SetAutoExit(0);
    GFL_NetSetDisconnectError(FALSE);
    if (GFL_NetIsParent()) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FriendApparentlyUnableParticipate, FALSE);
    } else {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_EndedConversation, FALSE);
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_START;
    return seq;
}

// State 0x79: back from a game. The child is asked to play again and the parent waits
static int WifiP2PMatch_StateReturnFromGame(WifiP2PMatchWork *work, int seq) {
    GFL_NetSetAcceptConnect(NetHandle_GetOwn(), 0);
    if (!GFL_NetIsParent()) {
        WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_WouldLikePlayAgain, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_RETURN_YES_NO_START;
    } else {
        WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_AwaitingFriendsDecisionPlease, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_TIMING_WAIT;
    }
    return seq;
}

// State 0xaa
static int WifiP2PMatch_StateReturnYesNoStart(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    WifiP2PMatch_YesNoStart(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_RETURN_YES_NUMBER;
    return seq;
}

// State 0xab
static int WifiP2PMatch_StateReturnYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    GFL_TextRndResetColorIndexLUT();
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_GAME_MODE_MESSAGE;
    } else {
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_DECLINE_RESET;
    }
    WifiP2PMatch_EndMessage(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    return seq;
}

// State 0xac
static int WifiP2PMatch_StateReturnTimingWait(WifiP2PMatchWork *work, int seq) {
    if (!NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x18, 10)) {
        return seq;
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_RETURN_FROM_GAME;
    return seq;
}

// State 0x73: both sides are ready. Starts what was chosen: the voice chat here, the trade and the Xtransceiver by
// ending the proc, a battle by the rules
static int WifiP2PMatch_StateGameStart(WifiP2PMatchWork *work, int seq) {
    u32 flags;
    u16 gameMode = WifiP2PMatch_GetGameMode(work, work->myStatus);

    switch (gameMode) {
    case WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT:
        GFL_NetGetInitData();
        WifiP2PMatch_StartVoiceChat(work);
        WifiP2PMatch_BgmVolumeFadeStart(work, 0);
        WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_PressBButtonEnd, FALSE);
        work->cancelReceived = 0;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_START;
        return seq;
    case WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER:
        work->endSequence = gameMode;
        return WIFI_P2P_MATCH_PROC_END;
    case WIFI_P2P_MATCH_GAME_MODE_TRADE:
        WifiP2PMatch_StartVoiceChat(work);
        work->endSequence = gameMode;
        return WIFI_P2P_MATCH_PROC_END;
    default:
        GFL_NetSetAcceptConnect(NetHandle_GetOwn(), 0);
        if (GFL_NetIsParent()) {
            if (WifiP2PMatch_CheckParty(work->regulation, work->gameData, &flags) != 0 &&
                WifiP2PMatch_CheckBattleBoxParty(work->regulation, work->battleBoxParty, &flags) != 0) {
                WifiP2PMatch_PrintMessage(work, WifiClub_Text_NotMeetConditionsCannot, FALSE);
                work->seq = WIFI_P2P_MATCH_SEQUENCE_GAME_START_FAIL_KEY_WAIT;
                return seq;
            }
            work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_DECIDE;
        } else {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 10);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_TIMING_WAIT;
        }
        return seq;
    }
}

// State 0x74
static int WifiP2PMatch_StateGameStartFailKeyWait(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (GCTX_HIDGetPressedKeys()) {
        WifiP2PMatch_EndMessage(work);
        work->sendSequence = WIFI_P2P_MATCH_SEQUENCE_CANCEL_RESET;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_SEQUENCE_TIMING;
    }
    return seq;
}

// State 0x75: "Confirm" in the battle rule menu. Starts recruiting for the battle
static int WifiP2PMatch_StateBattleRecruitStart(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_LoadRegulation(work, WIFI_P2P_MATCH_REGULATION_PARENT);
    if (!WifiP2PMatch_PassesRegulation(work)) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_NotMeetConditionsCannot, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_REGULATION_FAIL_PARTY;
        return seq;
    }
    {
        u32 gameModes[8] = { WIFICLUB_BATTLE_SINGLE,      WIFICLUB_BATTLE_SINGLE_FLAT,  WIFICLUB_BATTLE_DOUBLE,
                             WIFICLUB_BATTLE_DOUBLE_FLAT, WIFICLUB_BATTLE_TRIPLE,       WIFICLUB_BATTLE_TRIPLE_FLAT,
                             WIFICLUB_BATTLE_ROTATION,    WIFICLUB_BATTLE_ROTATION_FLAT };

        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_RECRUIT,
                                    (u16)gameModes[work->battleRule + work->battleMode * 2]);
    }
    WifiP2PMatch_StartConnect(work, -1);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM_MESSAGE;
    WifiP2PMatch_RoomPause(work, TRUE);
    return seq;
}

static BGSystemVRAMConfig sWifiP2PMatchVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// wifiHeapSize is set for the machine before each use
static GFLNetInitData sWifiP2PMatchNetInit = {
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    { .wifiError = { { 0 }, WifiP2PMatch_OnFriendCode } },
    WifiP2PMatch_GetFriendData,
    WifiP2PMatch_GetUserData,
    0x5e400,
    { 1, 0, 0, 0, 0x80, 0x13, 0, 0 },
    HEAPID_USER,
    0xd,
    0xf,
    0xd,
    0xf0,
    0,
    2,
    0x50,
    0x10,
    1,
    0,
    GFL_NET_TYPE_WIFI,
    1,
    0xa,
    { 0x2c, 1, 0, 0 },
    0,
    0,
};

static int WifiP2PMatch_GetUserData(void *data) {
    WifiP2PMatchWork *work = data;

    return (int)WifiList_GetMyUserData(GameData_GetWifiList(work->gameData));
}

static int WifiP2PMatch_GetFriendData(void *data) {
    WifiP2PMatchWork *work = data;

    return (int)WifiList_GetFriendData(GameData_GetWifiList(work->gameData), 0);
}

static void WifiP2PMatch_OnFriendCode(int code, int param, void *data) {
    WifiP2PMatchWork *work = data;

    WifiList_MergeFriendRecord(GameData_GetWifiList(work->gameData), code, param);
}

// Starts the network with the Wi-Fi heap of the machine, or only gives it the init data again
static void WifiP2PMatch_NetInit(WifiP2PMatchWork *work, BOOL init) {
    if (OS_IsRunOnTwl()) {
        sWifiP2PMatchNetInit.wifiHeapSize = 0x79000;
    } else {
        sWifiP2PMatchNetInit.wifiHeapSize = 0x5e400;
    }
    if (init) {
        GFL_NetInit(&sWifiP2PMatchNetInit, NULL, work);
    } else {
        GFL_NetSetInitData(&sWifiP2PMatchNetInit);
    }
}

static u32 WifiP2PMatch_GetStatus(WifiP2PMatchWork *work, const WifiStatus *status) {
    return WIFI_STATUS_GetWifiStatus(status);
}

static u32 WifiP2PMatch_GetGameMode(WifiP2PMatchWork *work, const WifiStatus *status) {
    return WIFI_STATUS_GetGameMode(status);
}

// Whether a game mode is one of the battles
static BOOL WifiP2PMatch_IsBattleGameMode(u32 gameMode) {
    switch (gameMode) {
    case WIFI_P2P_MATCH_GAME_MODE_BATTLE:
    case WIFI_P2P_MATCH_GAME_MODE_BATTLE + 1:
    case WIFI_P2P_MATCH_GAME_MODE_BATTLE + 2:
    case WIFI_P2P_MATCH_GAME_MODE_BATTLE + 3:
    case WIFI_P2P_MATCH_GAME_MODE_BATTLE + 4:
    case WIFI_P2P_MATCH_GAME_MODE_BATTLE + 5:
    case WIFI_P2P_MATCH_GAME_MODE_BATTLE + 6:
    case WIFI_P2P_MATCH_GAME_MODE_BATTLE + 7:
        return TRUE;
    }
    return FALSE;
}

static BOOL WifiP2PMatch_IsPlayGameMode(int gameMode) {
    if (gameMode < WIFI_P2P_MATCH_GAME_MODE_MAX && gameMode > WIFI_P2P_MATCH_GAME_MODE_CALL) {
        return TRUE;
    }
    return FALSE;
}

static BOOL WifiP2PMatch_IsRecruitStatus(u32 status) {
    if (status == WIFI_P2P_MATCH_STATUS_RECRUIT) {
        return TRUE;
    }
    return FALSE;
}

// Whether a status is that of a battle being played
static BOOL WifiP2PMatch_IsBattlePlaying(u32 status, u32 gameMode) {
    if (WifiP2PMatch_IsBattleGameMode(gameMode) && status == WIFI_P2P_MATCH_STATUS_PLAYING) {
        return TRUE;
    }
    return FALSE;
}

// Whether the party has two Pokémon that are not Eggs
static BOOL WifiP2PMatch_HasTwoPokemon(WifiP2PMatchWork *work) {
    GameData_GetBoxSaveAccessor(work->gameData);
    if (howManyPartyPokesAreNotEggs(GameData_GetParty(work->gameData)) >= 2) {
        return TRUE;
    }
    return FALSE;
}

// Whether the party or the Battle Box passes the regulation
static BOOL WifiP2PMatch_PassesRegulation(WifiP2PMatchWork *work) {
    u32 flags;

    if (WifiP2PMatch_CheckParty(work->regulation, work->gameData, &flags) != 0 &&
        WifiP2PMatch_CheckBattleBoxParty(work->regulation, work->battleBoxParty, &flags) != 0) {
        return FALSE;
    }
    return TRUE;
}

// The network's side of a status change
static void WifiP2PMatch_ChangeNetStatus(WifiP2PMatchWork *work, u32 status, u32 gameMode) {
    if (status == WIFI_P2P_MATCH_STATUS_WAIT) {
        GFL_NetSetMPSendEnabled(FALSE);
        WifiP2PMatch_NetInit(work, FALSE);
    } else if (WifiP2PMatch_IsBattlePlaying(status, gameMode)) {
        GFL_NetSetMPSendEnabled(TRUE);
    }
    switch (status) {
    case WIFI_P2P_MATCH_STATUS_RECRUIT:
    case 5:
        GFL_NetSetAcceptConnect(NetHandle_GetOwn(), 1);
        break;
    case WIFI_P2P_MATCH_STATUS_NONE:
    case WIFI_P2P_MATCH_STATUS_WAIT:
    case WIFI_P2P_MATCH_STATUS_CALL:
    case WIFI_P2P_MATCH_STATUS_PLAYING:
    case 6:
    default:
        GFL_NetSetAcceptConnect(NetHandle_GetOwn(), 1);
        break;
    }
}

// The screen's graphics, messages and fonts
static void WifiP2PMatch_GraphicInit(WifiP2PMatchWork *work) {
    ArcTool *arc;

    if (work->vblankTcb != NULL) {
        GFL_TCBRemove(work->vblankTcb);
    }
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFIP2PMATCH, WIFI_P2P_MATCH_HEAP);
    work->wordSet = GFL_WordSetSystemCreateDefault(WIFI_P2P_MATCH_HEAP);
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WIFI_CLUB, WIFI_P2P_MATCH_HEAP);
    work->systemMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WIFI_ERROR, WIFI_P2P_MATCH_HEAP);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, WIFI_P2P_MATCH_HEAP);
    work->smallFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, WIFI_P2P_MATCH_HEAP);
    GFL_BGSystemSetDisplayLayout(1);
    WifiP2PMatch_SetVRAMBanks();
    WifiP2PMatch_BGInit(WIFI_P2P_MATCH_HEAP);
    BmpWindow_InitAllocator(WIFI_P2P_MATCH_HEAP);
    WifiP2PMatch_BGGraphicLoad(work, arc);
    work->vblankTcb = GFL_VBlankTCBAdd(WifiP2PMatch_VBlankTask, work, 1);
    WifiP2PMatch_CharInit();
    WifiP2PMatch_CellActorInit(work, arc);
    GFL_BGSystemSetBGEnabledA(0x10, TRUE);
    GFL_ArcToolFree(arc);
}

static void WifiP2PMatch_GraphicExit(WifiP2PMatchWork *work) {
    if (work->vblankTcb != NULL) {
        GFL_TCBRemove(work->vblankTcb);
    }
    WifiP2PMatch_FreeTrainerActor(work);
    WifiP2PMatch_FreeTouchBar(work);
    WifiP2PMatch_ReloadViewScreen(work);
    if (WifiMatchRoom_GetInitFlag(&work->room) == TRUE) {
        WifiP2PMatch_RoomExit(work);
    }
    if (WifiP2PMatch_ViewExists(work) == TRUE) {
        WifiP2PMatch_ViewExit(work);
    }
    WifiP2PMatch_IconFree(&work->icon);
    CellActorRenderer_Delete(work->cellActorRenderer);
    CellActorUnit_Delete(work->cellActorUnit);
    CellActorSystem_Delete();
    WifiP2PMatch_FreeWindows(work);
    WifiP2PMatch_BGExit(work);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    GFL_MessageDataFree(work->systemMessageData);
    GFL_MessageDataFree(work->messageData);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_FontFree(work->smallFont);
    GFL_FontFree(work->font);
}

static void WifiP2PMatch_VBlankTask(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
}

static void WifiP2PMatch_SetVRAMBanks(void) {
    GFL_BGSystemSetVRAMBanks(&sWifiP2PMatchVRAMConfig);
}

static void WifiP2PMatch_BGInit(HeapID heapId) {
    int i;

    GFL_BGSystemCreate(heapId);
    {
        BGSystemLCDConfig config = { 1, 0, 0, FALSE };

        GFL_BGSystemSetLCDConfig(&config);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x1000,
            0,
            BGRES_512x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x00000),
            0x10000,
            GX_BG_EXTPLTT_01,
            0,
            0,
            0,
        };

        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(0);
        GFL_BGSystemLoadScript(0);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xd000),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            0,
            0,
        };

        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(1);
        GFL_BGSystemLoadScript(1);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xd800),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_23,
            2,
            0,
            0,
        };

        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemFillChar(2, 0, 1, 0);
        GFL_BGSystemClearBG(2);
        GFL_BGSystemLoadScript(2);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_23,
            1,
            0,
            0,
        };

        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(3);
        GFL_BGSystemLoadScript(3);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            0,
            0,
        };

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(4);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            0,
            0,
        };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(5);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            0,
            0,
        };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(6);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            0,
            0,
        };

        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(7);
    }
    for (i = 0; i < 7; i++) {
        GFL_BGSystemClearChar(i);
    }
    GFL_BGSystemSetBGPriority(0, 3);
    GFL_BGSystemSetBGPriority(1, 1);
    GFL_BGSystemSetBGPriority(3, 1);
    GFL_BGSystemSetBGPriority(2, 0);
    G2_BlendNone();
    G2S_BlendNone();
}

// Stores a person of the room in the first free slot
static void WifiP2PMatch_AddMoveObj(WifiP2PMatchWork *work, MatchRoomMoveOBJ *obj) {
    int i;

    for (i = 0; i < WIFI_P2P_MATCH_OBJ_MAX; i++) {
        if (work->moveObj[i] == NULL) {
            work->moveObj[i] = obj;
            return;
        }
    }
}

static void WifiP2PMatch_RemoveMoveObj(WifiP2PMatchWork *work, MatchRoomMoveOBJ *obj) {
    int i;

    for (i = 0; i < WIFI_P2P_MATCH_OBJ_MAX; i++) {
        if (work->moveObj[i] == obj) {
            work->moveObj[i] = NULL;
            return;
        }
    }
}

// Frees the room and forgets who was in it
static void WifiP2PMatch_RoomExit(WifiP2PMatchWork *work) {
    int i;

    WifiMatchRoom_Dest(&work->room);
    for (i = 0; i < WIFI_P2P_MATCH_OBJ_MAX; i++) {
        work->moveObj[i] = NULL;
        WifiP2PMatch_ViewClearFriendState(work, i + 1);
    }
    MI_CpuFill8(work->matchStatus, 0, sizeof(work->matchStatus));
}

// The person of the room who is a friend, or NULL
static MatchRoomMoveOBJ *WifiP2PMatch_GetMoveObj(WifiP2PMatchWork *work, u32 friendNumber) {
    int i;

    for (i = 0; i < WIFI_P2P_MATCH_OBJ_MAX; i++) {
        if (work->moveObj[i] != NULL) {
            if (friendNumber == WifiMatchRoom_GetFriendNumber(work->moveObj[i])) {
                return work->moveObj[i];
            }
        }
    }
    return NULL;
}

// Loads the status icons: their palettes and characters for both screens, and the screen their tiles are read from
static void WifiP2PMatch_IconLoad(WifiP2PMatchIcon *icon, ArcTool *arc, u32 heapId) {
    GFL_G2DIOLoadArcNCLRDefault(arc, 4, 0, 0x100, 0x80, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 4, 4, 0x100, 0x80, heapId);
    icon->bg1Chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 13, 1, 0, FALSE, heapId);
    icon->bg6Chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 13, 6, 0, FALSE, heapId);
    if (icon->charBuf == NULL) {
        icon->charBuf = GFL_G2DIOReadOBJNCGRArc(arc, 13, FALSE, &icon->character, heapId);
    }
    if (icon->scrnBuf == NULL) {
        icon->scrnBuf = GFL_G2DIOReadNSCRArc(arc, 21, FALSE, &icon->scrn, heapId);
    }
}

static void WifiP2PMatch_IconFree(WifiP2PMatchIcon *icon) {
    if (icon->scrnBuf != NULL) {
        GFL_HeapFree(icon->scrnBuf);
        icon->scrnBuf = NULL;
    }
    if (icon->charBuf != NULL) {
        GFL_HeapFree(icon->charBuf);
        icon->charBuf = NULL;
    }
    GFL_BGSystemFreeCharMemory(1, CHAR_POSITION(icon->bg1Chars), CHAR_SIZE(icon->bg1Chars));
    GFL_BGSystemFreeCharMemory(6, CHAR_POSITION(icon->bg6Chars), CHAR_SIZE(icon->bg6Chars));
}

// Writes an icon's four tiles into a BG's screen. The icons are 16 to a row in their screen
static void WifiP2PMatch_IconWrite(WifiP2PMatchIcon *icon, u32 bg, u8 x, u8 y, u32 iconNumber, u32 unused) {
    int i;
    int j;
    u16 *tiles = (u16 *)icon->scrn->rawData;
    u32 palette = WifiP2PMatch_GetIconPalette(bg);
    u32 srcY = (iconNumber / 16) * 2;
    u32 srcX = (iconNumber % 16) * 2;
    u32 width = icon->scrn->screenWidth / 8;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            GFL_BGSystemSetScriptTile(bg, j + x, i + y, (palette << 12) + tiles[(srcY + i) * width + srcX + j]);
        }
    }
    GFL_BGSystemQueueScriptLoad(bg);
}

// The icon of a game mode, which differs while the friend is recruiting for it
static u32 WifiP2PMatch_GetIconNumber(u32 gameMode, u32 status) {
    u32 iconNumber = WIFI_P2P_MATCH_ICON_NONE;

    switch (gameMode) {
    case WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT:
        if (status == WIFI_P2P_MATCH_STATUS_RECRUIT) {
            iconNumber = WIFI_P2P_MATCH_ICON_RECRUIT_VOICE_CHAT;
        } else {
            iconNumber = WIFI_P2P_MATCH_ICON_VOICE_CHAT;
        }
        break;
    case WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER:
        if (status == WIFI_P2P_MATCH_STATUS_RECRUIT) {
            iconNumber = WIFI_P2P_MATCH_ICON_RECRUIT_XTRANSCEIVER;
        } else {
            iconNumber = WIFI_P2P_MATCH_ICON_XTRANSCEIVER;
        }
        break;
    case WIFI_P2P_MATCH_GAME_MODE_TRADE:
        if (status == WIFI_P2P_MATCH_STATUS_RECRUIT) {
            iconNumber = WIFI_P2P_MATCH_ICON_RECRUIT_TRADE;
        } else {
            iconNumber = WIFI_P2P_MATCH_ICON_TRADE;
        }
        break;
    case WIFI_P2P_MATCH_GAME_MODE_WAIT:
        iconNumber = WIFI_P2P_MATCH_ICON_WAIT;
        break;
    case WIFI_P2P_MATCH_GAME_MODE_NONE:
        iconNumber = WIFI_P2P_MATCH_ICON_NONE;
        break;
    case WIFI_P2P_MATCH_GAME_MODE_CALL:
        iconNumber = WIFI_P2P_MATCH_ICON_CALL;
        break;
    default:
        if (WifiP2PMatch_IsBattleGameMode(gameMode)) {
            if (status == WIFI_P2P_MATCH_STATUS_RECRUIT) {
                iconNumber = WIFI_P2P_MATCH_ICON_RECRUIT_BATTLE;
            } else {
                iconNumber = WIFI_P2P_MATCH_ICON_BATTLE;
            }
        } else if (gameMode >= WIFI_P2P_MATCH_GAME_MODE_MAX) {
            iconNumber = WIFI_P2P_MATCH_ICON_UNKNOWN_MODE;
        }
        break;
    }
    return iconNumber;
}

static void WifiP2PMatch_IconWriteStatus(WifiP2PMatchIcon *icon, u32 bg, u8 x, u8 y, u32 status, u32 gameMode,
                                         u32 add) {
    u32 iconNumber = WifiP2PMatch_GetIconNumber(gameMode, status);

    WifiP2PMatch_IconWrite(icon, bg, x, y, iconNumber + add, 0);
}

// The palette of the icons
static u32 WifiP2PMatch_GetIconPalette(u32 bg) {
    return 8;
}

// Leaves a connection: puts the voice chat settings back in the status. Returns the state to go on with
static int WifiP2PMatch_LeaveConnection(WifiP2PMatchWork *work, BOOL wipe) {
    if (wipe) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, WIFI_P2P_MATCH_HEAP);
    }
    WifiStatus_SetVoiceChatStatus(work->myStatus, work->parent->voiceChatEnabled);
    WifiStatus_SetUseVoiceChat(work->myStatus, work->parent->voiceChatEnabled);
    WifiP2PMatch_ResetVoiceChatVolume();
    return WIFI_P2P_MATCH_SEQUENCE_LOGIN_WAIT;
}

static void WifiP2PMatch_BGExit(WifiP2PMatchWork *work) {
}

static void WifiP2PMatch_BGGraphicLoad(WifiP2PMatchWork *work, ArcTool *arc) {
    GFL_BGSystemSetBGEnabledA(0xf, TRUE);
    GFL_BGSystemSetBGEnabledB(0xd, TRUE);
    WifiP2PMatch_IconLoad(&work->icon, arc, WIFI_P2P_MATCH_HEAP);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 15 * 0x20, 0x20, WIFI_P2P_MATCH_HEAP);
    work->listFrameChars = LoadCursorImageEndOfHeap(2, 14, 0, WIFI_P2P_MATCH_HEAP);
    work->talkFrameChars = LoadCursorImageEndOfHeap(2, 14, 0, WIFI_P2P_MATCH_HEAP);
    work->subFrameChars = LoadCursorImageEndOfHeap(1, 14, 0, WIFI_P2P_MATCH_HEAP);
}

static void WifiP2PMatch_CharInit(void) {
}

static const CellActorSurfaceSetup sWifiP2PMatchSurfaceSetups[2] = {
    { 0, 0, 256, 192, CELL_ACTOR_VRAM_MAIN, FALSE },
    { 0, 256, 256, 192, CELL_ACTOR_VRAM_SUB, FALSE },
};

static const CellActorSystemSetup sWifiP2PMatchCellActorSystemSetup = { 0, 0,   0,   512, 4,   124, 4, 124,
                                                                        0, 100, 100, 100, 100, 16,  16 };

static void WifiP2PMatch_CellActorInit(WifiP2PMatchWork *work, ArcTool *arc) {
    CellActorSystem_Create(&sWifiP2PMatchCellActorSystemSetup, &sWifiP2PMatchVRAMConfig, WIFI_P2P_MATCH_HEAP);
    work->cellActorUnit = CellActorUnit_Create(100, 0, WIFI_P2P_MATCH_HEAP);
    work->cellActorRenderer =
        CellActorRenderer_Create(sWifiP2PMatchSurfaceSetups, NELEMS(sWifiP2PMatchSurfaceSetups), WIFI_P2P_MATCH_HEAP);
    CellActorUnit_SetRenderer(work->cellActorUnit, work->cellActorRenderer);
}

// State 0: the proc's first. Starts the screen, or goes on with the connection after a game
static int WifiP2PMatch_StateInit(WifiP2PMatchWork *work, int seq) {
    if (work->parent->mode != WIFICLUB_MODE_LEAVE) {
        WifiP2PMatch_BgmVolumeInit(work, WIFI_P2P_MATCH_BGM_QUIET);
        WifiList_SetFriendLastDateToNow(work->wifiList, DWCWrapper_GetFriendIndex());
        if ((work->result == WIFICLUB_CONNECTION_REQUEST || work->result == WIFICLUB_CONNECTION_RESPONSE) &&
            !DWCWrapper_IsEnding()) {
            DWCWrapper_StopVoiceChat();
            WifiP2PMatch_StartRoom(work);
            work->friendNumber = work->parent->friendIndex;
            WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_PLAYING, WIFI_P2P_MATCH_GAME_MODE_CALL);
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x18, 10);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_RETURN_TIMING_WAIT;
        } else {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x12, 10);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_END_TIMING;
        }
    } else {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_LOGIN_WAIT;
        WifiP2PMatch_BgmVolumeInit(work, WIFI_P2P_MATCH_BGM_NORMAL);
    }
    if (GFL_SoundBGMGetRequestedID() != SEQ_BGM_POKECEN) {
        GFL_SoundBGMPlay(SEQ_BGM_POKECEN, 0xffff);
    }
    return seq;
}

// State 5
static int WifiP2PMatch_StateBGPriority(WifiP2PMatchWork *work, int seq) {
    GFL_BGSystemSetBGPriority(0, 3);
    GFL_BGSystemSetBGPriority(1, 1);
    GFL_BGSystemSetBGPriority(3, 1);
    GFL_BGSystemSetBGPriority(2, 0);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_WAIT;
    return seq;
}

// Gives the status to the network
static void WifiP2PMatch_SendMyStatus(WifiP2PMatchWork *work) {
    DWCWrapper_SetOwnStatusData((const char *)work->myStatus, sizeof(WifiStatus));
}

// Fills the player's status and gives it to the network
static void WifiP2PMatch_InitMyStatus(WifiP2PMatchWork *work, u32 status, u32 gameMode) {
    PlayerInfo *info = GetGameDataPlayerInfo(work->gameData);
    u8 gender;

    work->myStatus->version = GAME_VERSION;
    work->myStatus->language = GAME_LANGUAGE;
    gender = getTrainerGender(info);
    work->myStatus->gender = gender;
    work->myStatus->trainerView = PlayerInfo_GetUnionView(info);
    WifiP2PMatch_SetMyStatus(work, status, gameMode);
    work->myStatus->country = UnityTowerVisitor_GetCountry(info);
    work->myStatus->province = UnityTowerVisitor_GetProvince(info);
    WifiStatus_SetVoiceChatStatus(work->myStatus, work->parent->voiceChatEnabled);
    WifiStatus_SetUseVoiceChat(work->myStatus, work->parent->voiceChatEnabled);
    // WifiStatus.unk0 is the trainer ID after the GameSpy profile ID
    work->myStatus->trainerId = getIDAsUInt(info);
    work->myStatus->profileId = PlayerInfo_GetProfileId(info);
    WifiP2PMatch_SendMyStatus(work);
}

// Lists the friends who are in the room. Returns how many
static int WifiP2PMatch_UpdateRoomFriendList(WifiP2PMatchWork *work) {
    int i;
    int count = 0;

    for (i = 0; i < WIFI_P2P_MATCH_MEMBER_MAX; i++) {
        work->index2Number[i] = 0;
        if (work->friendCount > i) {
            if (WifiP2PMatch_GetFriendStatus(i)) {
                u32 status = WifiP2PMatch_GetStatus(work, WifiP2PMatch_GetFriendStatusData(i));

                if (status != WIFI_P2P_MATCH_STATUS_NONE && status < 6) {
                    work->index2Number[count] = i + 1;
                    count++;
                } else if (WifiP2PMatch_ViewGetFriendState(work, i + 1)) {
                    WifiP2PMatch_ViewClearFriendState(work, i + 1);
                }
            }
        }
    }
    return count;
}

// Looks for friends whose status, game mode or voice chat setting changed, makes their characters show it and
// records what the friend list keeps of them. Returns how many changed
static int WifiP2PMatch_CheckFriendStatusChange(WifiP2PMatchWork *work) {
    int i;
    int count = 0;
    MatchRoomMoveOBJ *obj;

    for (i = 0; i < WIFI_P2P_MATCH_MEMBER_MAX; i++) {
        WifiStatus *status = WifiP2PMatch_GetFriendStatusData(i);
        u8 wifiStatus = WifiP2PMatch_GetStatus(work, status);
        u8 gameMode = WifiP2PMatch_GetGameMode(work, status);

        if (WifiP2PMatch_GetFriendStatus(i) == 0) {
            wifiStatus = WIFI_P2P_MATCH_STATUS_NONE;
        }
        if (wifiStatus != work->matchStatus[i] || gameMode != work->matchGameMode[i] ||
            work->matchVoiceChat[i] != WifiStatus_GetVoiceChatStatus(status)) {
            obj = WifiP2PMatch_GetMoveObj(work, i + 1);
            if (obj != NULL) {
                BOOL wasRecruiting = WifiP2PMatch_IsRecruitStatus(work->matchStatus[i]);
                BOOL isRecruiting = WifiP2PMatch_IsRecruitStatus(wifiStatus);

                if (wasRecruiting == TRUE && isRecruiting == FALSE) {
                    WifiMatchRoom_NpcMoveSet(&work->room, obj, WIFI_MATCH_ROOM_NPC_MOVE_NORMAL);
                } else if (wasRecruiting == FALSE && isRecruiting == TRUE) {
                    WifiMatchRoom_NpcMoveSet(&work->room, obj, WIFI_MATCH_ROOM_NPC_MOVE_JUMP);
                }
                WifiList_SetFriendParam(work->wifiList, i, WIFI_LIST_FRIEND_TRAINER_VIEW, status->trainerView);
                WifiList_SetFriendParam(work->wifiList, i, WIFI_LIST_FRIEND_GENDER, status->gender);
                WifiList_SetFriendParam(work->wifiList, i, WIFI_LIST_FRIEND_PROFILE_ID, status->profileId);
                WifiList_SetFriendParam(work->wifiList, i, WIFI_LIST_FRIEND_ID, status->trainerId);
            }
            work->matchStatus[i] = wifiStatus;
            work->matchGameMode[i] = gameMode;
            work->matchVoiceChat[i] = WifiStatus_GetVoiceChatStatus(status);
            count++;
        }
    }
    return count;
}

static void WifiP2PMatch_OnNetError(WifiP2PMatchWork *work) {
}

static int WifiP2PMatch_StateReconnectKeyWait(WifiP2PMatchWork *work, int seq) {
    if (work->timer > 0) {
        work->timer--;
        return seq;
    }
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        work->systemMessageWindow = WifiP2PMatch_FreeWindow(work->systemMessageWindow);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_ReconnectNintendoWfc, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_RECONNECT_YES_NO_START;
    }
    return seq;
}

static int WifiP2PMatch_StateReconnectYesNoStart(WifiP2PMatchWork *work, int seq) {
    if (WifiP2PMatch_IsMessageEnd(work)) {
        WifiP2PMatch_YesNoStart(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_RECONNECT_YES_NUMBER;
    }
    return seq;
}

static int WifiP2PMatch_StateReconnectYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret = WifiP2PMatch_YesNoMain(work);

    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        GFL_NetExit(NULL);
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_START;
    } else {
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
        GFL_NetExit(NULL);
        work->endSequence = WIFICLUB_MODE_LEAVE;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_END;
    }
    WifiP2PMatch_EndMessage(work);
    return seq;
}

// Takes the room and the friend page down, if they are up, and connects again
static int WifiP2PMatch_StateConnectStart(WifiP2PMatchWork *work, int seq) {
    if (!GFL_NetIsNotInitialized()) {
        ArcTool *arc;

        if (WifiMatchRoom_GetInitFlag(&work->room) == TRUE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1,
                        WIFI_P2P_MATCH_HEAP);
            WifiP2PMatch_RoomExit(work);
            CellActorSystem_ResetOamBuffers();
        }
        if (WifiP2PMatch_ViewExists(work) == TRUE) {
            WifiP2PMatch_ViewExit(work);
        }
        work->titleWindow = WifiP2PMatch_FreeWindow(work->titleWindow);
        GFL_BGSystemClearBG(3);
        arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFIP2PMATCH, WIFI_P2P_MATCH_HEAP);
        WifiP2PMatch_BGGraphicLoad(work, arc);
        GFL_ArcToolFree(arc);
        work->ready = 1;
        if (work->subMenuOptions != NULL) {
            BmpWindow_Free(work->subWindow);
            BmpMenuList_Free(work->subList, NULL, NULL);
            work->subList = NULL;
            ListMenuCore_FreeOptionList(work->subMenuOptions);
            work->subMenuOptions = NULL;
        }
        MI_CpuFill8(work->index2Number, 0, sizeof(work->index2Number));
        MI_CpuFill8(work->index2NoBackup, 0, sizeof(work->index2NoBackup));
        MI_CpuFill8(work->matchStatus, 0, sizeof(work->matchStatus));
        MI_CpuFill8(work->matchGameMode, 0, sizeof(work->matchGameMode));
        MI_CpuFill8(work->matchVoiceChat, 0, sizeof(work->matchVoiceChat));
        WifiP2PMatch_DrawTitle(work);
        WifiP2PMatch_NetInit(work, FALSE);
        NetState_StartWifiLogin();
        WifiP2PMatch_PrintMessage(work, WifiError_Text_ConnectingNintendoWiFi, TRUE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_BG_PRIORITY;
    }
    return seq;
}

static int WifiP2PMatch_StateConnectWait(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (DWCWrapper_IsUserDataDirty()) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_USER_DATA_SAVE_START;
        WifiP2PMatch_PrintMessage(work, WifiError_Text_SavingDontTurnOff, TRUE);
    }
    if (NetState_IsWifiConnecting()) {
        if (work->userInfoNoticePending != 0) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_USER_INFO_NOTICE;
        } else {
            WifiP2PMatch_InitMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
            WifiP2PMatch_UpdateRoomFriendList(work);
            work->seq = WifiP2PMatch_LeaveConnection(work, FALSE);
        }
    } else if (NetState_IsWifiBattleError() || NetState_GetWifiStatus() == NETSTATE_WIFI_STATUS_UPDATE) {
        WifiP2PMatch_OnNetError(work);
    }
    return seq;
}

static int WifiP2PMatch_StateUserDataSaveStart(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (DWCWrapper_IsUserDataDirty()) {
        GameData_StartSave(work->gameData);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_USER_DATA_SAVE;
        return seq;
    }
    if (NetState_IsWifiConnecting()) {
        if (work->userInfoNoticePending != 0) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_USER_INFO_NOTICE;
        } else {
            WifiP2PMatch_InitMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
            WifiP2PMatch_UpdateRoomFriendList(work);
            work->seq = WifiP2PMatch_LeaveConnection(work, FALSE);
        }
    } else if (NetState_IsWifiBattleError() || NetState_GetWifiStatus() == NETSTATE_WIFI_STATUS_UPDATE) {
        WifiP2PMatch_OnNetError(work);
    }
    return seq;
}

static int WifiP2PMatch_StateUserDataSave(WifiP2PMatchWork *work, int seq) {
    if (DWCWrapper_IsUserDataDirty()) {
        int result = GameData_UpdateSave(work->gameData);

        if (result != 0 && result != 1) {
            DWCWrapper_ClearUserDataDirty();
        } else {
            return seq;
        }
    }
    if (NetState_IsWifiConnecting()) {
        if (work->userInfoNoticePending != 0) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_USER_INFO_NOTICE;
        } else {
            WifiP2PMatch_InitMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
            WifiP2PMatch_UpdateRoomFriendList(work);
            work->seq = WifiP2PMatch_LeaveConnection(work, FALSE);
        }
    } else if (NetState_IsWifiBattleError() || NetState_GetWifiStatus() == NETSTATE_WIFI_STATUS_UPDATE) {
        WifiP2PMatch_OnNetError(work);
    }
    return seq;
}

// Waits, then leaves the connection and goes back to the room
static int WifiP2PMatch_StateDisconnectWait(WifiP2PMatchWork *work, int seq) {
    if (work->timer > 0) {
        work->timer--;
        return seq;
    }
    if (work->regulationPrintMessage != NULL) {
        PokemonRegulation_FreePrintMessage(work->regulationPrintMessage);
        work->regulationPrintMessage = NULL;
    }
    if (NetState_IsWifiBattleError() || NetState_GetWifiStatus() == NETSTATE_WIFI_STATUS_UPDATE) {
        WifiP2PMatch_OnNetError(work);
    } else if (NetState_IsWifiReady()) {
        if (WifiMatchRoom_GetInitFlag(&work->room) == TRUE) {
            WifiP2PMatch_RoomExit(work);
        }
        work->seq = WifiP2PMatch_LeaveConnection(work, FALSE);
    } else if (NetState_GetWifiStatus() < NETSTATE_WIFI_STATUS_MATCH_ENDED && !NetState_IsDisconnectReceived() &&
               GFL_NetIsNegotiated(0xff)) {
        // Still disconnecting
    } else {
        NetState_WifiDisconnect(TRUE);
        if (WifiMatchRoom_GetInitFlag(&work->room) == TRUE) {
            WifiP2PMatch_RoomExit(work);
        }
        work->seq = WifiP2PMatch_LeaveConnection(work, FALSE);
    }
    return seq;
}

static int WifiP2PMatch_StateUserInfoNotice(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_EndMessage(work);
    if (isRunningOnDSi()) {
        WifiP2PMatch_PrintSystemMessage(work, WifiError_Text_WiFiUserInformation_4);
    } else {
        WifiP2PMatch_PrintSystemMessage(work, WifiError_Text_WiFiUserInformation_2);
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_USER_INFO_NOTICE_KEY_WAIT;
    work->userInfoNoticePending = 0;
    return seq;
}

static int WifiP2PMatch_StateUserInfoNoticeKeyWait(WifiP2PMatchWork *work, int seq) {
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        if (WifiList_CountFriends(work->wifiList) == 0) {
            WifiP2PMatch_PrintMessage(work, WifiError_Text_DisconnectingFromNintendoWi, TRUE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT;
            work->timer = 1;
        } else {
            WifiP2PMatch_InitMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
            WifiP2PMatch_UpdateRoomFriendList(work);
            work->seq = WifiP2PMatch_LeaveConnection(work, FALSE);
            work->systemMessageWindow = WifiP2PMatch_FreeWindow(work->systemMessageWindow);
        }
    }
    return seq;
}

// Makes the windows of the room's upper screen: the player's status and the message frame
static void WifiP2PMatch_CreateRoomWindows(WifiP2PMatchWork *work) {
    if (work->myInfoWindow != NULL) {
        BmpWindow_Free(work->myInfoWindow);
    }
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1e0, 0x20, WIFI_P2P_MATCH_HEAP);
    work->titleWindow = WifiP2PMatch_FreeWindow(work->titleWindow);
    work->myInfoWindow = BmpWindow_CreateDynamic(3, 1, 1, 28, 2, 15, 1);
    work->titleWindow = BmpWindow_CreateDynamic(2, 1, 1, 28, 2, 15, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->myInfoWindow), 0xff);
    BmpWindow_FlushChar(work->myInfoWindow);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->titleWindow), 0xff);
    BmpWindow_FlushChar(work->titleWindow);
    BmpWindow_DrawFrame(work->titleWindow, TRUE, work->talkFrameChars, 14);
}

// Whether a friend who asks to connect is in the game mode the player is in
static BOOL WifiP2PMatch_ConnectRequestFunction(int friendIndex, void *data) {
    WifiP2PMatchWork *work = data;
    WifiStatus *myStatus = work->myStatus;
    WifiStatus *friendStatus = WifiP2PMatch_GetFriendStatusData(friendIndex);

    WIFI_STATUS_GetWifiStatus(myStatus);
    WIFI_STATUS_GetWifiStatus(friendStatus);
    if (WIFI_STATUS_GetGameMode(myStatus) == WIFI_STATUS_GetGameMode(friendStatus)) {
        return TRUE;
    }
    return FALSE;
}

static int WifiP2PMatch_StateLoginWait(WifiP2PMatchWork *work, int seq) {
    if (!NetState_IsWifiBattleError() && !NetState_IsWifiReady()) {
        return seq;
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM_START;
    return seq;
}

// Starts the room, with the player in it, and the friend page
static void WifiP2PMatch_StartRoom(WifiP2PMatchWork *work) {
    ArcTool *arc;

    DWCWrapper_SetRequestFunc(WifiP2PMatch_ConnectRequestFunction);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFIP2PMATCH, WIFI_P2P_MATCH_HEAP);
    WifiP2PMatch_ResetVoiceChat(work);
    WifiP2PMatch_FreeRecruitMenu(work);
    MI_CpuFill8(work->index2NoBackup, 0, sizeof(work->index2NoBackup));
    if (work->subMenuOptions != NULL) {
        BmpWindow_Free(work->subWindow);
        BmpMenuList_Free(work->subList, NULL, NULL);
        work->subList = NULL;
        ListMenuCore_FreeOptionList(work->subMenuOptions);
        work->subMenuOptions = NULL;
    }
    if (!WifiMatchRoom_GetInitFlag(&work->room)) {
        u32 view;

        if (getTrainerGender(GetGameDataPlayerInfo(work->gameData)) == 0) {
            view = 0x10;
        } else {
            view = 0x11;
        }
        work->friendCount = WifiList_GetFriendSlotCount(work->wifiList);
        WifiMatchRoom_Init(&work->room, WIFI_P2P_MATCH_HEAP, arc, view, work->friendCount, ARCID_WIFIP2PMATCH,
                           work->cellActorUnit, work->cellActorRenderer);
        WifiP2PMatch_AddMoveObj(work, WifiMatchRoom_SetPlayer(&work->room, view));
    }
    if (!WifiP2PMatch_ViewExists(work)) {
        WifiP2PMatch_ViewInit(work, arc, WIFI_P2P_MATCH_HEAP);
    }
    WifiStatus_ResetVoiceChatMac(work->myStatus);
    work->calledFriendNumber = 0;
    WifiP2PMatch_ViewRedraw(work, WIFI_P2P_MATCH_HEAP);
    WifiP2PMatch_EndMessage(work);
    WifiP2PMatch_UpdateRoomFriendList(work);
    WifiP2PMatch_CreateRoomWindows(work);
    WifiP2PMatch_NetInit(work, FALSE);
    work->preConnect = -1;
    GFL_ArcToolFree(arc);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, WIFI_P2P_MATCH_HEAP);
}

static int WifiP2PMatch_StateRoomStart(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_StartRoom(work);
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    WifiP2PMatch_ChangeNetStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
    WifiP2PMatch_RoomResume(work);
    GflNet_SetAutoExit(0);
    GFL_NetSetDisconnectError(FALSE);
    return seq;
}

static BOOL WifiP2PMatch_IsConnected(WifiP2PMatchWork *work) {
    if (NetState_GetWifiStatus() == NETSTATE_WIFI_STATUS_CONNECTED) {
        return TRUE;
    }
    return FALSE;
}

static BOOL WifiP2PMatch_HasNewConnection(WifiP2PMatchWork *work) {
    if (DWCWrapper_GetLastNetId() != -1) {
        return TRUE;
    }
    return FALSE;
}

// Whether the connection failed
static BOOL WifiP2PMatch_IsConnectFailed(WifiP2PMatchWork *work) {
    switch (NetState_GetWifiStatus()) {
    case NETSTATE_WIFI_STATUS_UPDATE:
    case NETSTATE_WIFI_STATUS_MATCH_ENDED:
    case NETSTATE_WIFI_STATUS_FAILED:
        return TRUE;
    }
    return FALSE;
}

// Takes the friends who left out of the room and puts those who came into it. Returns how many friends are there
static int WifiP2PMatch_UpdateFriendsInRoom(WifiP2PMatchWork *work) {
    int i, j;
    MatchRoomMoveOBJ *obj;
    int num = WifiP2PMatch_UpdateRoomFriendList(work);
    BOOL in = FALSE;
    BOOL out = FALSE;

    if (GFL_STD_MemCmp(work->index2Number, work->index2NoBackup, sizeof(work->index2Number)) != 0) {
        for (i = 0; i < WIFI_P2P_MATCH_MEMBER_MAX; i++) {
            BOOL found = FALSE;

            for (j = 0; j < WIFI_P2P_MATCH_MEMBER_MAX; j++) {
                if (work->index2Number[j] == work->index2NoBackup[i]) {
                    found = TRUE;
                    break;
                }
            }
            if (!found && work->index2NoBackup[i] != 0) {
                obj = WifiP2PMatch_GetMoveObj(work, work->index2NoBackup[i]);
                if (obj != NULL) {
                    WifiMatchRoom_DeletePeopleRequest(&work->room, obj);
                    WifiP2PMatch_RemoveMoveObj(work, obj);
                    WifiP2PMatch_ViewClearFriendState(work, work->index2NoBackup[i]);
                    WifiP2PMatch_ViewCloseDetailOf(work, work->index2NoBackup[i], WIFI_P2P_MATCH_HEAP);
                    out = TRUE;
                } else {
                    WifiP2PMatch_ViewClearFriendState(work, work->index2NoBackup[i]);
                }
            }

            found = FALSE;
            for (j = 0; j < WIFI_P2P_MATCH_MEMBER_MAX; j++) {
                if (work->index2Number[i] == work->index2NoBackup[j]) {
                    found = TRUE;
                    break;
                }
            }
            if (!found && work->index2Number[i] != 0) {
                WifiStatus *status = WifiP2PMatch_GetFriendStatusData(work->index2Number[i] - 1);

                obj = WifiMatchRoom_SetNpc(&work->room, status->trainerView, work->index2Number[i]);
                if (obj != NULL) {
                    WifiP2PMatch_ViewSetFriendState(work, work->index2Number[i], WIFI_P2P_MATCH_FRIEND_IN_ROOM);
                    WifiP2PMatch_AddMoveObj(work, obj);
                    in = TRUE;
                } else {
                    WifiP2PMatch_ViewSetFriendState(work, work->index2Number[i], WIFI_P2P_MATCH_FRIEND_ONLINE);
                }
            }
        }
        MI_CpuCopy8(work->index2Number, work->index2NoBackup, sizeof(work->index2Number));
        if (in || out) {
            WifiP2PMatch_ViewRequestRedrawAll(work);
        }
        if (in == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_FLD_05);
        } else if (out == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_FLD_05);
        }
    }
    return num;
}

// Puts the friends into the room who could not come in before, because the player stood on their seat
static void WifiP2PMatch_AddWaitingFriends(WifiP2PMatchWork *work) {
    int i;
    BOOL in = FALSE;

    for (i = 0; i < WIFI_P2P_MATCH_MEMBER_MAX; i++) {
        if (work->index2Number[i] != 0 && WifiP2PMatch_GetMoveObj(work, work->index2Number[i]) == NULL) {
            WifiStatus *status = WifiP2PMatch_GetFriendStatusData(work->index2Number[i] - 1);
            MatchRoomMoveOBJ *obj = WifiMatchRoom_SetNpc(&work->room, status->trainerView, work->index2Number[i]);

            if (obj != NULL) {
                WifiP2PMatch_ViewSetFriendState(work, work->index2Number[i], WIFI_P2P_MATCH_FRIEND_IN_ROOM);
                WifiP2PMatch_AddMoveObj(work, obj);
                work->matchStatus[i] = 0;
                work->matchGameMode[i] = 0;
                work->matchVoiceChat[i] = 0;
                in = TRUE;
            }
        }
    }
    if (in == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_FLD_05);
    }
}

static void WifiP2PMatch_UpdateFriendView(WifiP2PMatchWork *work, HeapID heapId) {
    if (WifiP2PMatch_CheckFriendStatusChange(work) > 0) {
        if (work->view.detailMode != WIFI_P2P_MATCH_DETAIL_LIST) {
            WifiP2PMatch_RedrawFriendDetail(work, heapId);
        } else {
            work->view.redrawAll = TRUE;
            WifiP2PMatch_ViewDrawButtons(work);
        }
    }
}

// The friend list's bookkeeping of a frame
static void WifiP2PMatch_UpdateFriendList(WifiP2PMatchWork *work, HeapID heapId) {
    WifiP2PMatch_UpdateFriendsInRoom(work);
    WifiP2PMatch_UpdateFriendView(work, heapId);
    WifiP2PMatch_AddWaitingFriends(work);
}

static void WifiP2PMatch_ShowAllShadows(WifiP2PMatchWork *work) {
    int i;

    for (i = 0; i < WIFI_P2P_MATCH_OBJ_MAX; i++) {
        if (work->moveObj[i] != NULL) {
            WifiMatchRoom_ShadowOn(&work->room, work->moveObj[i]);
        }
    }
}

// The room: the player walks around while the friend list is kept up to date and friends may connect
static int WifiP2PMatch_StateRoom(WifiP2PMatchWork *work, int seq) {
    int i;
    u32 status;
    u32 ret = WIFI_MATCH_ROOM_RET_NONE;

    work->voiceChatOverridePlusOne = 0;
    if (!GFL_WipeIsFinished()) {
        return seq;
    }
    if (NetState_IsWifiBattleError()) {
        WifiP2PMatch_OnNetError(work);
        return seq;
    }
    if (work->preConnect != -1) {
        work->roomFrames++;
        if (work->roomFrames > 60 * 60) {
            NetState_RecordError(0, 0, 0, 0x3f1);
            return seq;
        }
    }
    if (NetState_GetWifiStatus() == NETSTATE_WIFI_STATUS_MATCH_ENDED) {
        WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
        NetState_WifiDisconnect(TRUE);
        return seq;
    }
    WifiP2PMatch_UpdateFriendList(work, WIFI_P2P_MATCH_HEAP);
    WifiP2PMatch_ViewRedrawButtons(work);
    WIFI_MatchRoom_PCAnimOff(&work->room);
    if (!WifiMatchRoom_PlayerMovePauseGet(&work->room)) {
        u32 friendNumber;
        MatchRoomMoveOBJ *obj;

        if (DWCWrapper_GetLastNetId() == -1 && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X)) {
            if (WifiP2PMatch_ToggleVoiceChat(work)) {
                WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_VoiceChatTurned, FALSE);
            } else {
                WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_VoiceChatTurnedOff, FALSE);
            }
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            WifiP2PMatch_DrawMyInfo(work);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_TOGGLE_KEY_WAIT;
            WifiP2PMatch_ViewCloseDetailIfOpen(work, WIFI_P2P_MATCH_HEAP);
            return seq;
        }
        friendNumber = WifiP2PMatch_ViewMain(work, WIFI_P2P_MATCH_HEAP);
        obj = WifiP2PMatch_GetMoveObj(work, friendNumber);
        if (friendNumber != 0) {
            if (obj != NULL) {
                WifiMatchRoom_CursorOn(&work->room, obj);
            } else {
                WifiP2PMatch_ShowAllShadows(work);
                WifiMatchRoom_CursorOff(&work->room);
            }
        } else {
            WifiP2PMatch_ShowAllShadows(work);
            WifiMatchRoom_CursorOff(&work->room);
        }
    }
    if (work->friendSelected != WIFI_P2P_MATCH_CALL_CHECK_DISABLED) {
        // A friend who set the player as the voice chat partner is calling
        for (i = 0; i < WIFI_P2P_MATCH_MEMBER_MAX; i++) {
            u32 friendIndex = GFL_RandomLCAlt(WIFI_P2P_MATCH_MEMBER_MAX);

            if (WifiStatus_IsVoiceChatMac(work->myStatus, WifiP2PMatch_GetFriendStatusData(friendIndex))) {
                u32 callCounter = WIFI_STATUS_GetCallCounter(WifiP2PMatch_GetFriendStatusData(friendIndex));

                if (callCounter != work->parent->callCounter[friendIndex]) {
                    WifiP2PMatch_GetStatus(work, WifiP2PMatch_GetFriendStatusData(friendIndex));
                    WifiP2PMatch_GetGameMode(work, WifiP2PMatch_GetFriendStatusData(friendIndex));
                    work->friendNumber = friendIndex + 1;
                    GFL_SEPlayKeepVol(SEQ_SE_SYS_101, 0);
                    work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_CALL_START;
                    return seq;
                }
            }
        }
    }
    if (WifiP2PMatch_IsConnected(work) && work->preConnect != -1) {
        GFL_SEPlayKeepVol(SEQ_SE_SYS_101, 0);
        GflNet_SetAutoExit(1);
        GFL_NetSetDisconnectError(TRUE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_FRIEND_CONNECTED;
        return seq;
    }
    if (work->preConnect == -1 && DWCWrapper_GetLastNetId() != -1) {
        work->preConnect = DWCWrapper_GetLastNetId();
        WifiP2PMatch_SetFriendNameWord(work, work->preConnect);
        if (work->calledFriendNumber == 0) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_WantsJoin, FALSE);
        }
        work->roomFrames = 0;
    } else if (work->preConnect != -1 && DWCWrapper_GetLastNetId() == -1) {
        DWCWrapper_SetVoiceChatEnabled(0);
        WifiStatus_SetUseVoiceChat(work->myStatus, WifiStatus_GetVoiceChatStatus(work->myStatus));
        WifiP2PMatch_SetFriendNameWord(work, work->preConnect);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        NetState_WifiDisconnect(TRUE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
        return seq;
    }
    if (WifiP2PMatch_IsConnectFailed(work) && work->preConnect != -1) {
        WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetLastIndex());
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
        return seq;
    }
    if (DWCWrapper_IsVoiceChatEnabled() == 1 && DWCWrapper_GetLastNetId() == -1) {
        DWCWrapper_SetVoiceChatEnabled(0);
        WifiStatus_SetUseVoiceChat(work->myStatus, WifiStatus_GetVoiceChatStatus(work->myStatus));
    }

    status = WifiP2PMatch_GetStatus(work, work->myStatus);
    if (work->preConnect == -1) {
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) && WifiP2PMatch_IsRecruitStatus(status)) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_STOP_ASK;
            WifiP2PMatch_ViewCloseDetail(work, WIFI_P2P_MATCH_HEAP);
            return seq;
        }
        ret = WifiMatchRoom_Main(&work->room);
        WIFI_MatchRoom_PCAnimMain(&work->room);
    }
    switch (ret) {
    case WIFI_MATCH_ROOM_RET_NONE:
        return seq;
    case WIFI_MATCH_ROOM_RET_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (WifiP2PMatch_IsRecruitStatus(status)) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_STOP_ASK;
        } else {
            work->endSequence = WIFICLUB_MODE_LEAVE;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_EXIT_YES_NO_INIT;
            WifiP2PMatch_PrintMessage(work, WifiError_Text_OkDisconnectFromNintendo, TRUE);
        }
        WifiP2PMatch_ViewCloseDetailIfOpen(work, WIFI_P2P_MATCH_HEAP);
        return seq;
    case WIFI_MATCH_ROOM_RET_MYSELECT:
        if (status == WIFI_P2P_MATCH_STATUS_WAIT) {
            work->result = WIFICLUB_CONNECTION_RECRUIT;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            WIFI_MatchRoom_PCAnimStart(&work->room);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_MENU_START;
            WifiP2PMatch_ViewCloseDetailIfOpen(work, WIFI_P2P_MATCH_HEAP);
            work->calledFriendNumber = 0;
            return seq;
        }
        break;
    case WIFI_MATCH_ROOM_RET_SELECT:
        if (status == WIFI_P2P_MATCH_STATUS_WAIT) {
            u32 friendNumber = WifiMatchRoom_PlayerSelect(&work->room);

            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            MI_CpuCopy8(WifiP2PMatch_GetFriendStatusData(friendNumber - 1), &work->targetStatus, sizeof(WifiStatus));
            work->seq = WIFI_P2P_MATCH_SEQUENCE_FRIEND_SELECT;
            WifiP2PMatch_ViewCloseDetailIfOpen(work, WIFI_P2P_MATCH_HEAP);
            work->friendSelected = 1;
            return seq;
        }
        break;
    }
    return seq;
}

// The room while a message is up: as WifiP2PMatch_StateRoom, without the friend page's touches and the voice chat calls
static int WifiP2PMatch_StateRoomMessage(WifiP2PMatchWork *work, int seq) {
    u32 status;
    u32 ret = WIFI_MATCH_ROOM_RET_NONE;

    if (work->preConnect != -1) {
        work->roomFrames++;
        if (work->roomFrames > 60 * 60) {
            NetState_RecordError(0, 0, 0, 0x3f1);
            return seq;
        }
    }
    WifiP2PMatch_IsMessageEnd(work);
    work->voiceChatOverridePlusOne = 0;
    WifiP2PMatch_UpdateFriendList(work, WIFI_P2P_MATCH_HEAP);
    WifiP2PMatch_ViewRedrawButtons(work);
    WIFI_MatchRoom_PCAnimOff(&work->room);
    if (WifiP2PMatch_IsConnected(work) && work->preConnect != -1) {
        GFL_SEPlayKeepVol(SEQ_SE_SYS_101, 0);
        GflNet_SetAutoExit(1);
        GFL_NetSetDisconnectError(TRUE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_FRIEND_CONNECTED;
        return seq;
    }
    if (WifiP2PMatch_IsConnectFailed(work) && work->preConnect != -1) {
        WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetLastIndex());
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
        return seq;
    }
    if (work->preConnect == -1 && DWCWrapper_GetLastNetId() != -1) {
        work->preConnect = DWCWrapper_GetLastNetId();
        WifiP2PMatch_SetFriendNameWord(work, work->preConnect);
        if (work->calledFriendNumber == 0) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_WantsJoin, FALSE);
        }
        work->roomFrames = 0;
    } else if (DWCWrapper_GetLastIndex() != -1) {
        WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetLastIndex());
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
        return seq;
    }

    status = WifiP2PMatch_GetStatus(work, work->myStatus);
    if (work->preConnect == -1) {
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) && WifiP2PMatch_IsRecruitStatus(status)) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_STOP_ASK;
            WifiP2PMatch_ViewCloseDetailIfOpen(work, WIFI_P2P_MATCH_HEAP);
            return seq;
        }
        ret = WifiMatchRoom_Main(&work->room);
        WIFI_MatchRoom_PCAnimMain(&work->room);
    }
    switch (ret) {
    case WIFI_MATCH_ROOM_RET_NONE:
        return seq;
    case WIFI_MATCH_ROOM_RET_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (WifiP2PMatch_IsRecruitStatus(status)) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_STOP_ASK;
        } else {
            work->endSequence = WIFICLUB_MODE_LEAVE;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_EXIT_YES_NO_INIT;
            WifiP2PMatch_PrintMessage(work, WifiError_Text_OkDisconnectFromNintendo, TRUE);
        }
        WifiP2PMatch_ViewCloseDetailIfOpen(work, WIFI_P2P_MATCH_HEAP);
        return seq;
    case WIFI_MATCH_ROOM_RET_MYSELECT:
        if (status == WIFI_P2P_MATCH_STATUS_WAIT) {
            work->result = WIFICLUB_CONNECTION_RECRUIT;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            WIFI_MatchRoom_PCAnimStart(&work->room);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_MENU_START;
            WifiP2PMatch_ViewCloseDetailIfOpen(work, WIFI_P2P_MATCH_HEAP);
            return seq;
        }
        break;
    case WIFI_MATCH_ROOM_RET_SELECT:
        if (status == WIFI_P2P_MATCH_STATUS_WAIT) {
            u32 friendNumber = WifiMatchRoom_PlayerSelect(&work->room);

            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            MI_CpuCopy8(WifiP2PMatch_GetFriendStatusData(friendNumber - 1), &work->targetStatus, sizeof(WifiStatus));
            work->seq = WIFI_P2P_MATCH_SEQUENCE_FRIEND_SELECT;
            WifiP2PMatch_ViewCloseDetailIfOpen(work, WIFI_P2P_MATCH_HEAP);
            work->friendSelected = 1;
            return seq;
        }
        break;
    }
    return seq;
}

// Calls the friend who set the player as the voice chat partner
static int WifiP2PMatch_StateVoiceChatCallStart(WifiP2PMatchWork *work, int seq) {
    int friendIndex = work->friendNumber - 1;

    if (GFL_SoundPlayerIsActive(0)) {
        return seq;
    }
    work->parent->callCounter[friendIndex] = WIFI_STATUS_GetCallCounter(WifiP2PMatch_GetFriendStatusData(friendIndex));
    if (friendIndex >= 0 && friendIndex < WIFI_P2P_MATCH_MEMBER_MAX && WifiP2PMatch_StartConnect(work, friendIndex)) {
        work->callTimer = 60 * 60;
        WifiP2PMatch_ChangeNetStatus(work, WIFI_P2P_MATCH_STATUS_PLAYING, WIFI_P2P_MATCH_GAME_MODE_CALL);
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_PLAYING, WIFI_P2P_MATCH_GAME_MODE_CALL);
        WifiP2PMatch_ViewCloseDetail(work, WIFI_P2P_MATCH_HEAP);
        WifiP2PMatch_SetFriendNameWord(work, friendIndex);
        work->callTimer = 60 * 60;
        WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_HasContacted, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_JOIN_WAIT;
        work->lastPicked = work->friendNumber;
        return seq;
    }
    work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
    return seq;
}

static int WifiP2PMatch_StateVoiceChatToggleKeyWait(WifiP2PMatchWork *work, int seq) {
    if (GCTX_HIDGetPressedKeys()) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
        WifiP2PMatch_RoomResume(work);
        WifiP2PMatch_EndMessage(work);
    }
    return seq;
}

static int WifiP2PMatch_StateVoiceChatCallWait(WifiP2PMatchWork *work, int seq) {
    WifiStatus *status = WifiP2PMatch_GetFriendStatusData(work->friendNumber - 1);
    u32 wifiStatus;

    WifiStatus_GetVoiceChatStatus(status);
    wifiStatus = WifiP2PMatch_GetStatus(work, status);
    work->callTimer--;
    if (work->callTimer < 0) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_JOIN_TIMEOUT;
    } else if (wifiStatus != WIFI_P2P_MATCH_STATUS_WAIT && wifiStatus != WIFI_P2P_MATCH_STATUS_RECRUIT) {
        WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_CantConnect, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
    } else if (NetState_GetWifiStatus() == NETSTATE_WIFI_STATUS_CONNECTED) {
        WifiP2PMatch_EndMessage(work);
        WifiStatus_ResetVoiceChatMac(work->myStatus);
        work->calledFriendNumber = 0;
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_PLAYING, WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT);
        work->cancelReceived = 0;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_START;
        WifiP2PMatch_BgmVolumeFadeStart(work, 0);
        WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_PressBButtonEnd, FALSE);
    }
    return seq;
}

static int WifiP2PMatch_StateVoiceChatInvited(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
    WifiP2PMatch_PrintMessage(work, WifiClub_Text_InvitesVoiceChat, FALSE);
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_PLAYING, WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_INVITED_WAIT;
    return seq;
}

static int WifiP2PMatch_StateVoiceChatInvitedWait(WifiP2PMatchWork *work, int seq) {
    if (NetState_IsWifiBattleError()) {
        WifiP2PMatch_OnNetError(work);
        return seq;
    }
    if (DWCWrapper_GetFriendIndex() < 0) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_EndedVoiceChat, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
        return seq;
    }
    if (WifiP2PMatch_IsMessageEnd(work)) {
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            WifiP2PMatch_EndMessage(work);
            WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_PressBButtonEnd, FALSE);
            WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_PLAYING, WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT);
            WifiP2PMatch_BgmVolumeFadeStart(work, 0);
            work->cancelReceived = 0;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_START;
        } else {
            WifiP2PMatch_StateVoiceChatStart(work, seq);
        }
    }
    return seq;
}

// The voice chat starts
static int WifiP2PMatch_StateVoiceChatStart(WifiP2PMatchWork *work, int seq) {
    NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x13, 10);
    WifiList_SetFriendLastDateToNow(work->wifiList, DWCWrapper_GetFriendIndex());
    work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT;
    return seq;
}

// Shows whether the friend is talking
static void WifiP2PMatch_DrawVoiceChatTalkIcon(WifiP2PMatchWork *work) {
    if (DWCWrapper_GetVoiceChatSpeaking()) {
        WifiP2PMatch_IconWrite(&work->icon, 1, 2, 1, 0x3c, 0);
    } else {
        WifiP2PMatch_IconWrite(&work->icon, 1, 2, 1, 0x33, 0);
    }
}

// The voice chat
static int WifiP2PMatch_StateVoiceChat(WifiP2PMatchWork *work, int seq) {
    WifiStatus *status = WifiP2PMatch_GetFriendStatusData(DWCWrapper_GetFriendIndex());

    WifiP2PMatch_GetStatus(work, status);
    WifiP2PMatch_GetGameMode(work, status);
    WifiP2PMatch_UpdateFriendList(work, WIFI_P2P_MATCH_HEAP);
    WifiP2PMatch_ViewRedrawButtons(work);
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_WouldLikeEndVoice, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_END_YES_NO_START;
    } else if (work->cancelReceived != 0) {
        WifiP2PMatch_EndMessage(work);
        WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_EndedVoiceChat, FALSE);
        work->timer = 60;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_ENDED_MESSAGE;
    } else {
        WifiP2PMatch_DrawVoiceChatTalkIcon(work);
    }
    return seq;
}

static int WifiP2PMatch_StateVoiceChatEndYesNoStart(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_DrawVoiceChatTalkIcon(work);
    if (WifiP2PMatch_IsMessageEnd(work)) {
        if (work->cancelReceived != 0) {
            WifiP2PMatch_EndMessage(work);
            WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_EndedVoiceChat, FALSE);
            work->timer = 60;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_ENDED_MESSAGE;
        } else {
            WifiP2PMatch_YesNoStart(work);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_END_YES_NUMBER;
        }
    }
    return seq;
}

static int WifiP2PMatch_StateVoiceChatEndYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    WifiP2PMatch_DrawVoiceChatTalkIcon(work);
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        if (work->cancelReceived != 0) {
            WifiP2PMatch_EndMessage(work);
            ConfirmDialog_Free(work->yesNoMenu);
            work->yesNoMenu = NULL;
            WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_EndedVoiceChat, FALSE);
            work->timer = 60;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_ENDED_MESSAGE;
        }
    } else if (ret == CONFIRM_DIALOG_RESULT_YES) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_END_SEND;
    } else {
        WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_PressBButtonEnd, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_START;
    }
    return seq;
}

// Tells the friend that the voice chat ends
static int WifiP2PMatch_StateVoiceChatEndSend(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_P2P_MATCH_NET_COMMAND_BASE + WIFI_P2P_MATCH_NET_COMMAND_CANCEL, 0,
                           NULL)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x12, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_END_TIMING;
    }
    return seq;
}

static int WifiP2PMatch_StateVoiceChatStopWait(WifiP2PMatchWork *work, int seq) {
    if (!DWCWrapper_IsVoiceChatActive()) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x18, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_RETURN_TIMING_WAIT;
    }
    return seq;
}

static int WifiP2PMatch_StateVoiceChatEndTiming(WifiP2PMatchWork *work, int seq) {
    work->cancelReceived = 0;
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x12, 10) ||
        NetHandle_CountNegotiated() != WIFI_P2P_MATCH_PAIR_SIZE) {
        if (work->result == WIFICLUB_CONNECTION_REQUEST || work->result == WIFICLUB_CONNECTION_RESPONSE) {
            DWCWrapper_StopVoiceChat();
            WifiP2PMatch_BgmVolumeFadeStart(work, 0x7f);
            WifiP2PMatch_EndMessage(work);
            WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_CALL, WIFI_P2P_MATCH_GAME_MODE_CALL);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_STOP_WAIT;
        } else {
            WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
            GflNet_SetAutoExit(0);
            GFL_NetSetDisconnectError(FALSE);
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x15, 10);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_DISCONNECT_TIMING;
        }
    }
    return seq;
}

static int WifiP2PMatch_StateVoiceChatDisconnectTiming(WifiP2PMatchWork *work, int seq) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x15, 10) ||
        NetHandle_CountNegotiated() != WIFI_P2P_MATCH_PAIR_SIZE) {
        NetState_WifiDisconnect(TRUE);
        work->preConnect = -1;
        work->timer = 20;
        WifiP2PMatch_EndMessage(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_WAIT;
    }
    return seq;
}

static int WifiP2PMatch_StateVoiceChatEndedMessage(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    work->timer--;
    if (work->timer < 0) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x12, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_END_TIMING;
    }
    return seq;
}

// The connection failed or was called off: shows the message, then goes back to the room
static int WifiP2PMatch_StateConnectFailed(WifiP2PMatchWork *work, int seq) {
    if (NetState_IsWifiBattleError()) {
        WifiP2PMatch_OnNetError(work);
        return seq;
    }
    if (WifiP2PMatch_GetStatus(work, work->myStatus) != WIFI_P2P_MATCH_STATUS_WAIT) {
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    }
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        work->timer = 30;
        return seq;
    }
    work->timer--;
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || work->timer == 0) {
        WifiP2PMatch_EndMessage(work);
        NetState_WifiDisconnect(TRUE);
        WifiP2PMatch_NetInit(work, FALSE);
        if (!WifiMatchRoom_GetInitFlag(&work->room)) {
            work->timer = 20;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_WAIT;
        } else {
            WifiP2PMatch_ResetVoiceChat(work);
            WifiP2PMatch_DrawMyInfo(work);
            work->preConnect = -1;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
            WifiMatchRoom_NpcPauseOff(&work->room,
                                      WifiP2PMatch_GetMoveObj(work, WifiMatchRoom_PlayerSelect(&work->room)));
            WifiP2PMatch_RoomResume(work);
        }
    }
    return seq;
}

static int WifiP2PMatch_StateConnectFailedKeyWait(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        WifiP2PMatch_EndMessage(work);
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
        NetState_WifiDisconnect(TRUE);
        work->timer = 20;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_WAIT;
    }
    return seq;
}

static int WifiP2PMatch_StateCutConnection(WifiP2PMatchWork *work, int seq) {
    work->timer++;
    if (work->timer <= 240) {
        return seq;
    }
    WifiMatchRoom_NpcPauseOff(&work->room, WifiP2PMatch_GetMoveObj(work, WifiMatchRoom_PlayerSelect(&work->room)));
    WifiP2PMatch_EndMessage(work);
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    NetState_WifiDisconnect(TRUE);
    WifiP2PMatch_NetInit(work, FALSE);
    work->friendSelected = 0;
    if (!WifiMatchRoom_GetInitFlag(&work->room)) {
        work->seq = WifiP2PMatch_LeaveConnection(work, FALSE);
    } else {
        WifiP2PMatch_ResetVoiceChat(work);
        WifiP2PMatch_DrawMyInfo(work);
        work->preConnect = -1;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
        WifiP2PMatch_RoomResume(work);
    }
    return seq;
}

static int WifiP2PMatch_StateConnectError(WifiP2PMatchWork *work, int seq) {
    if (NetState_IsWifiBattleError()) {
        WifiP2PMatch_OnNetError(work);
        return seq;
    }
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        work->timer = 30;
        return seq;
    }
    work->timer--;
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || work->timer == 0) {
        WifiMatchRoom_NpcPauseOff(&work->room, WifiP2PMatch_GetMoveObj(work, WifiMatchRoom_PlayerSelect(&work->room)));
        WifiP2PMatch_EndMessage(work);
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
        NetState_WifiDisconnect(TRUE);
        WifiP2PMatch_NetInit(work, FALSE);
        work->friendSelected = 0;
        if (!WifiMatchRoom_GetInitFlag(&work->room)) {
            work->seq = WifiP2PMatch_LeaveConnection(work, FALSE);
        } else {
            WifiP2PMatch_ResetVoiceChat(work);
            WifiP2PMatch_DrawMyInfo(work);
            work->preConnect = -1;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
            WifiP2PMatch_RoomResume(work);
        }
    }
    return seq;
}

static int WifiP2PMatch_StateNone16(WifiP2PMatchWork *work, int seq) {
    return seq;
}

static int WifiP2PMatch_StateNone17(WifiP2PMatchWork *work, int seq) {
    return seq;
}

static int WifiP2PMatch_StateNone18(WifiP2PMatchWork *work, int seq) {
    return seq;
}

static int WifiP2PMatch_StateNoFriendKeyWait(WifiP2PMatchWork *work, int seq) {
    if (work->timer > 0) {
        work->timer--;
        return seq;
    }
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        WifiP2PMatch_PrintMessage(work, WifiError_Text_DisconnectingFromNintendoWi, TRUE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT;
        work->timer = 1;
    }
    return seq;
}

// B in the room while seeking: asks whether to stop
static int WifiP2PMatch_StateRecruitStopAsk(WifiP2PMatchWork *work, int seq) {
    WIFI_MatchRoom_PCAnimMain(&work->room);
    WifiP2PMatch_PrintMessage(work, WifiClub_Text_SuspendInvitation, FALSE);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_STOP_YES_NO_START;
    return seq;
}

static int WifiP2PMatch_StateRecruitStopYesNoStart(WifiP2PMatchWork *work, int seq) {
    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (WifiP2PMatch_IsMessageEnd(work)) {
        WifiP2PMatch_YesNoStart(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_STOP_YES_NUMBER;
    }
    return seq;
}

static int WifiP2PMatch_StateRecruitStopYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret = WifiP2PMatch_YesNoMain(work);

    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (work->preConnect == -1 && DWCWrapper_GetLastNetId() != -1) {
        // A friend connected meanwhile: the answer is no
        if (ret == BMP_MENU_NULL) {
            ConfirmDialog_Free(work->yesNoMenu);
            work->yesNoMenu = NULL;
        }
        ret = 1;
    }
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
        NetState_WifiDisconnect(TRUE);
        WifiP2PMatch_NetInit(work, FALSE);
        WifiP2PMatch_RoomResume(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
    } else {
        WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_SeekingParticipants, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM_MESSAGE;
    }
    return seq;
}

// A in front of a PC: the menu of what to seek
static int WifiP2PMatch_StateRecruitMenuStart(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_OpenGameModeMenu(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_MENU_MESSAGE;
    WIFI_MatchRoom_PCAnimMain(&work->room);
    return seq;
}

static int WifiP2PMatch_StateRecruitMenuMessage(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_PrintMessage(work, WifiClub_Text_WhatWouldLikeSeek, FALSE);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_MENU;
    return seq;
}

// Frees the menu of what to seek
static void WifiP2PMatch_FreeRecruitMenu(WifiP2PMatchWork *work) {
    if (work->listWindow != NULL) {
        work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
        BmpMenuList_Free(work->list, NULL, &work->menuCursor[WIFI_P2P_MATCH_MENU_STATUS]);
        ListMenuCore_FreeOptionList(work->menuOptions);
        WifiP2PMatch_EndMessage(work);
    }
}

static int WifiP2PMatch_StateRecruitMenu(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    countActivePkms(work->party);
    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    ret = BmpMenuList_Update(work->list);
    switch (ret) {
    case BMP_MENU_LIST_NULL:
        return seq;
    case BMP_MENU_LIST_CANCEL:
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
        WifiP2PMatch_FreeRecruitMenu(work);
        WifiP2PMatch_RoomResume(work);
        return seq;
    case WIFI_P2P_MATCH_GAME_MODE_BATTLE:
        WifiP2PMatch_FreeRecruitMenu(work);
        work->battleMode = work->parent->battleMode;
        work->battleRule = work->parent->battleRule;
        work->parent->launcher = work->parent->launcherChoice;
        WifiP2PMatch_OpenBattleRulesMenu(work, TRUE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_BATTLE_SETUP_MENU;
        return seq;
    case WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT:
        if (!work->parent->voiceChatEnabled) {
            return seq;
        }
        WifiP2PMatch_FreeRecruitMenu(work);
        WifiP2PMatch_StartConnect(work, -1);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM_MESSAGE;
        break;
    case WIFI_P2P_MATCH_GAME_MODE_TRADE:
        if (!WifiP2PMatch_HasTwoPokemon(work)) {
            work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
            BmpMenuList_Free(work->list, NULL, &work->menuCursor[WIFI_P2P_MATCH_MENU_STATUS]);
            ListMenuCore_FreeOptionList(work->menuOptions);
            WifiP2PMatch_EndMessage(work);
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_NeedLeastTwoPokemon, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_MESSAGE_KEY_WAIT_TO_ROOM;
            return seq;
        }
        WifiP2PMatch_FreeRecruitMenu(work);
        WifiP2PMatch_StartConnect(work, -1);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM_MESSAGE;
        break;
    case WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER:
        if (!work->parent->voiceChatEnabled) {
            return seq;
        }
        if (!canPlayerExchangePhotos() && isRunningOnDSi()) {
            WifiP2PMatch_FreeRecruitMenu(work);
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_UsesCameraFunctionSend, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_CAMERA_NOTICE_YES_NO_START;
            return seq;
        }
        WifiP2PMatch_FreeRecruitMenu(work);
        WifiP2PMatch_StartConnect(work, -1);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM_MESSAGE;
        break;
    }
    WifiP2PMatch_RoomPause(work, TRUE);
    work->timer = 0;
    work->gameModeChoice = ret;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_START;
    return seq;
}

static int WifiP2PMatch_StateRecruitStart(WifiP2PMatchWork *work, int seq) {
    work->timer--;
    if (work->timer < 0) {
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_RECRUIT, work->gameModeChoice);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM_MESSAGE;
    }
    return seq;
}

static int WifiP2PMatch_StateCameraNoticeYesNoStart(WifiP2PMatchWork *work, int seq) {
    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (WifiP2PMatch_IsMessageEnd(work)) {
        WifiP2PMatch_YesNoStart(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CAMERA_NOTICE_YES_NUMBER;
    }
    return seq;
}

static int WifiP2PMatch_StateCameraNoticeYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret = WifiP2PMatch_YesNoMain(work);

    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        WifiP2PMatch_StartConnect(work, -1);
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_RECRUIT, WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER);
        WifiP2PMatch_RoomPause(work, TRUE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM_MESSAGE;
    } else {
        WifiP2PMatch_RoomResume(work);
        WifiP2PMatch_EndMessage(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
    }
    return seq;
}

static int WifiP2PMatch_StateConnectFriendYesNoStart(WifiP2PMatchWork *work, int seq) {
    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (WifiP2PMatch_IsMessageEnd(work)) {
        WifiP2PMatch_YesNoStart(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FRIEND_YES_NUMBER;
    }
    return seq;
}

static int WifiP2PMatch_StateConnectFriendYesNumber(WifiP2PMatchWork *work, int seq) {
    WifiStatus *targetStatus = &work->targetStatus;
    u32 friendNumber = WifiMatchRoom_PlayerSelect(&work->room);
    u32 ret = WifiP2PMatch_YesNoMain(work);
    MatchRoomMoveOBJ *obj = WifiP2PMatch_GetMoveObj(work, friendNumber);

    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        work->result = WIFICLUB_CONNECTION_JOIN;
        if (WifiStatus_GetVoiceChatStatus(targetStatus) == WifiStatus_GetVoiceChatStatus(work->myStatus)) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_JOIN_FRIEND;
        } else {
            if (WifiStatus_GetVoiceChatStatus(work->myStatus)) {
                WifiP2PMatch_PrintMessage(work, WifiClub_Text_VoiceChatWillTurned_2, FALSE);
            } else {
                WifiP2PMatch_PrintMessage(work, WifiClub_Text_VoiceChatWillTurned, FALSE);
            }
            work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_CHANGE_YES_NO_INIT;
        }
    } else {
        WifiP2PMatch_EndMessage(work);
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
        work->preConnect = -1;
        WifiP2PMatch_RoomResume(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
        if (obj != NULL) {
            WifiMatchRoom_NpcPauseOff(&work->room, obj);
        }
    }
    return seq;
}

static int WifiP2PMatch_StateMessageKeyWaitToRoom(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (GCTX_HIDGetPressedKeys()) {
        WifiP2PMatch_EndMessage(work);
        NetState_WifiDisconnect(TRUE);
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
        work->preConnect = -1;
        WifiP2PMatch_RoomResume(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
    }
    return seq;
}

static int WifiP2PMatch_StateBackToRoom(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_EndMessage(work);
    NetState_WifiDisconnect(TRUE);
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    work->preConnect = -1;
    WifiP2PMatch_RoomResume(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
    return seq;
}

static int WifiP2PMatch_StateRecruitMenuOld(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    WIFI_MatchRoom_PCAnimMain(&work->room);
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    ret = BmpMenuList_Update(work->list);
    switch (ret) {
    case BMP_MENU_LIST_NULL:
        return seq;
    case BMP_MENU_LIST_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUIT_MENU_START;
        break;
    default:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_RECRUIT, ret);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
        WifiP2PMatch_EndMessage(work);
        break;
    }
    if (work->seq == WIFI_P2P_MATCH_SEQUENCE_ROOM) {
        WifiP2PMatch_StartConnect(work, -1);
        WifiP2PMatch_RoomPause(work, TRUE);
    }
    work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
    BmpMenuList_Free(work->list, NULL, &work->menuCursor[work->menuCursorType]);
    ListMenuCore_FreeOptionList(work->menuOptions);
    return seq;
}

// A in front of a friend: makes the friend face the player and says what the friend is doing, or calls the friend
static int WifiP2PMatch_StateFriendSelect(WifiP2PMatchWork *work, int seq) {
    u32 friendNumber;
    MatchRoomMoveOBJ *obj;
    u16 status, gameMode;
    u32 messageId;
    int game = WIFI_P2P_MATCH_ACTIVITY_BUSY;
    WifiStatus *targetStatus = &work->targetStatus;

    GFL_NetSetAcceptConnect(NetHandle_GetOwn(), 0);
    friendNumber = WifiMatchRoom_PlayerSelect(&work->room);
    obj = WifiP2PMatch_GetMoveObj(work, friendNumber);
    WifiMatchRoom_NpcPauseOn(&work->room, obj, WifiMatchRoom_GetRetWay(WifiP2PMatch_GetMoveObj(work, 0)));
    status = WifiP2PMatch_GetStatus(work, targetStatus);
    gameMode = WifiP2PMatch_GetGameMode(work, targetStatus);
    WifiP2PMatch_SetFriendNameWord(work, friendNumber - 1);
    if (gameMode == WIFI_P2P_MATCH_GAME_MODE_TRADE) {
        game = WIFI_P2P_MATCH_ACTIVITY_TRADE;
    } else if (gameMode == WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER) {
        game = WIFI_P2P_MATCH_ACTIVITY_XTRANSCEIVER;
    } else if (gameMode == WIFI_P2P_MATCH_GAME_MODE_VOICE_CHAT) {
        game = WIFI_P2P_MATCH_ACTIVITY_VOICE_CHAT;
    } else if (WifiP2PMatch_IsBattleGameMode(gameMode)) {
        game = WIFI_P2P_MATCH_ACTIVITY_BATTLE;
    }
    switch (status) {
    case WIFI_P2P_MATCH_STATUS_NONE:
        messageId = WifiClub_Text_SeemsBusy;
        break;
    case WIFI_P2P_MATCH_STATUS_WAIT:
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
        WifiP2PMatch_CallFriend(work);
        return seq;
    case WIFI_P2P_MATCH_STATUS_RECRUIT: {
        u32 messageIds[] = {
            WifiClub_Text_SeemsBusy,
            WifiClub_Text_SeekingSomeoneTrade,
            WifiClub_Text_LookingSomeoneChatXtransceiver,
            WifiClub_Text_WantsHaveVoiceChat,
            WifiClub_Text_SeekingSomeoneBattle,
        };

        messageId = messageIds[game];
        break;
    }
    case WIFI_P2P_MATCH_STATUS_PLAYING: {
        u32 messageIds[] = {
            WifiClub_Text_SeemsBusy,   WifiClub_Text_Trading,  WifiClub_Text_UsingXtransceiver,
            WifiClub_Text_VoiceChat_2, WifiClub_Text_Battle_2,
        };

        messageId = messageIds[game];
        break;
    }
    case 5:
        messageId = WifiClub_Text_SeemsBusy;
        break;
    default:
        messageId = WifiClub_Text_SeemsBusy;
        break;
    }
    WifiP2PMatch_PrintMessage(work, messageId, FALSE);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_FRIEND_MENU_INIT;
    return seq;
}

// State 0x23: the message about the friend is done: opens the friend menu if the friend can still be joined
static int WifiP2PMatch_StateFriendMenuInit(WifiP2PMatchWork *work, int seq) {
    WifiStatus *targetStatus = &work->targetStatus;
    MatchRoomMoveOBJ *obj;
    u32 status;
    u32 gameMode;

    if (NetState_IsWifiBattleError()) {
        WifiP2PMatch_OnNetError(work);
        return seq;
    }
    obj = WifiP2PMatch_GetMoveObj(work, WifiMatchRoom_PlayerSelect(&work->room));
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    status = WifiP2PMatch_GetStatus(work, targetStatus);
    gameMode = WifiP2PMatch_GetGameMode(work, targetStatus);
    switch (status) {
    case WIFI_P2P_MATCH_STATUS_WAIT:
        WifiP2PMatch_OpenFriendMenu(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_WAITING_FRIEND_MENU;
        break;
    case WIFI_P2P_MATCH_STATUS_RECRUIT:
    case 5:
        if (WifiP2PMatch_IsPlayGameMode(gameMode)) {
            WifiP2PMatch_OpenFriendMenu(work);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_RECRUITING_FRIEND_MENU;
            break;
        }
        // fallthrough
    case WIFI_P2P_MATCH_STATUS_NONE:
    case WIFI_P2P_MATCH_STATUS_CALL:
    case WIFI_P2P_MATCH_STATUS_PLAYING:
    default:
        WifiMatchRoom_NpcPauseOff(&work->room, obj);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_MESSAGE_KEY_WAIT_TO_ROOM;
        break;
    }
    return seq;
}

// Calls the friend the player stands in front of. Returns FALSE when the friend cannot be called
static BOOL WifiP2PMatch_CallFriend(WifiP2PMatchWork *work) {
    int friendNumber = WifiMatchRoom_PlayerSelect(&work->room);
    int friendIndex;
    WifiStatus *status;
    u32 wifiStatus;

    work->friendNumber = friendNumber;
    if (friendNumber != 0) {
        countActivePkms(work->party);
        friendIndex = friendNumber - 1;
        status = WifiP2PMatch_GetFriendStatusData(friendIndex);
        wifiStatus = WifiP2PMatch_GetStatus(work, status);
        WifiStatus_GetVoiceChatStatus(status);
        if (wifiStatus == 6) {
            return FALSE;
        }
        if (WifiP2PMatch_StartConnect(work, -1)) {
            WifiStatus_SetVoiceChatMac(work->myStatus, WifiP2PMatch_GetFriendStatusData(friendIndex));
            work->callTimer = 3600;
            WifiP2PMatch_ChangeNetStatus(work, WIFI_P2P_MATCH_STATUS_CALL, WIFI_P2P_MATCH_GAME_MODE_CALL);
            WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_CALL, WIFI_P2P_MATCH_GAME_MODE_CALL);
            WifiP2PMatch_SetFriendNameWord(work, friendNumber - 1);
            work->calledFriendNumber = friendNumber;
            WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_Communicating, FALSE);
            WifiP2PMatch_StartWaitIcon(work);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_CALL_WAIT;
        } else {
            WifiP2PMatch_SetFriendNameWord(work, friendNumber - 1);
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_CantConnect, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
        }
    }
    return TRUE;
}

// State 0x88: waits for the friend called from the menu to connect, until B is pressed or a minute has passed
static int WifiP2PMatch_StateCallWait(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_IsMessageEnd(work);
    if (DWCWrapper_GetLastNetId() != -1) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
    }
    if (WifiP2PMatch_GetFriendStatus(work->friendNumber - 1) == 0) {
        WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
        return seq;
    }
    work->timer++;
    if (work->timer % 900 == 0) {
        WifiStatus_SetVoiceChatMac(work->myStatus, WifiP2PMatch_GetFriendStatusData(work->friendNumber - 1));
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_CALL, WIFI_P2P_MATCH_GAME_MODE_CALL);
    }
    if (work->timer > 3600) {
        WifiP2PMatch_SetFriendNameWord(work, work->friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
        return seq;
    }
    if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_B) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_SuspendRequest, FALSE);
        WifiP2PMatch_YesNoStart(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CALL_CANCEL_YES_NUMBER;
    }
    return seq;
}

// State 0x89: whether to stop calling the friend
static int WifiP2PMatch_StateCallCancelYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_RequestHasBeenSuspended, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
    } else {
        WifiP2PMatch_EndMessage(work);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_Communicating, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CALL_WAIT;
    }
    return seq;
}

// State 0x40: the menu of a friend who is waiting
static int WifiP2PMatch_StateWaitingFriendMenu(WifiP2PMatchWork *work, int seq) {
    BOOL keepMessage = FALSE;
    s32 ret = BmpMenuList_Update(work->list);
    int friendNumber = WifiMatchRoom_PlayerSelect(&work->room);
    MatchRoomMoveOBJ *obj = WifiP2PMatch_GetMoveObj(work, friendNumber);
    WifiStatus *status;
    BOOL voiceChat;
    u32 gameMode;

    if (NetState_IsWifiBattleError()) {
        work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
        BmpMenuList_Free(work->list, NULL, NULL);
        ListMenuCore_FreeOptionList(work->menuOptions);
        if (obj != NULL) {
            WifiMatchRoom_NpcPauseOff(&work->room, obj);
        }
        WifiP2PMatch_OnNetError(work);
        return seq;
    }
    switch (ret) {
    case BMP_MENU_LIST_NULL:
        // The friend has left the room or is doing something else by now
        if (obj == NULL) {
            BmpMenuList_Free(work->list, NULL, NULL);
            WifiP2PMatch_SetFriendNameWord(work, friendNumber - 1);
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_CantConnect, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
            keepMessage = TRUE;
        } else {
            status = WifiP2PMatch_GetFriendStatusData(friendNumber - 1);
            WifiP2PMatch_GetStatus(work, status);
            voiceChat = WifiStatus_GetVoiceChatStatus(status);
            gameMode = WifiP2PMatch_GetGameMode(work, status);
            if (gameMode != WifiP2PMatch_GetGameMode(work, &work->targetStatus) ||
                voiceChat != WifiStatus_GetVoiceChatStatus(&work->targetStatus)) {
                WifiP2PMatch_SetFriendNameWord(work, friendNumber - 1);
                WifiP2PMatch_PrintMessage(work, WifiClub_Text_CantConnect, FALSE);
                work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
                keepMessage = TRUE;
            } else {
                return seq;
            }
        }
        break;
    case BMP_MENU_LIST_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
        break;
    default:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (ret == WIFI_P2P_MATCH_FRIEND_MENU_CONNECT) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
            WifiP2PMatch_CallFriend(work);
        } else if (ret == WIFI_P2P_MATCH_FRIEND_MENU_DETAIL) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_FRIEND_DETAIL_INIT;
        }
        break;
    }
    if (!keepMessage) {
        WifiP2PMatch_EndMessage(work);
    }
    work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
    BmpMenuList_Free(work->list, NULL, NULL);
    ListMenuCore_FreeOptionList(work->menuOptions);
    if (obj != NULL) {
        WifiMatchRoom_NpcPauseOff(&work->room, obj);
    }
    return seq;
}

static void WifiP2PMatch_ResetVoiceChatVolume(void) {
    DWCWrapper_SetVoiceChatEnabled(0);
}

// State 0x24: the menu of a friend who is looking for someone to play with
static int WifiP2PMatch_StateRecruitingFriendMenu(WifiP2PMatchWork *work, int seq) {
    WifiStatus *targetStatus = &work->targetStatus;
    s32 ret = BmpMenuList_Update(work->list);
    u32 friendNumber;
    MatchRoomMoveOBJ *obj;
    int gameMode;

    if (WifiP2PMatch_HasNewConnection(work)) {
        ret = BMP_MENU_LIST_CANCEL;
    }
    friendNumber = WifiMatchRoom_PlayerSelect(&work->room);
    work->friendNumber = friendNumber;
    obj = WifiP2PMatch_GetMoveObj(work, friendNumber);
    if (NetState_IsWifiBattleError()) {
        work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
        BmpMenuList_Free(work->list, NULL, NULL);
        ListMenuCore_FreeOptionList(work->menuOptions);
        if (obj != NULL) {
            WifiMatchRoom_NpcPauseOff(&work->room, obj);
        }
        WifiP2PMatch_OnNetError(work);
        return seq;
    }
    if (ret != BMP_MENU_LIST_NULL) {
        WifiP2PMatch_EndMessage(work);
        work->listWindow = WifiP2PMatch_FreeWindow(work->listWindow);
        BmpMenuList_Free(work->list, NULL, NULL);
        ListMenuCore_FreeOptionList(work->menuOptions);
    }
    switch (ret) {
    case BMP_MENU_LIST_NULL:
        return seq;
    case BMP_MENU_LIST_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
        break;
    default:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        gameMode = WifiP2PMatch_GetGameMode(work, targetStatus);
        if (gameMode == WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER && !canPlayerExchangePhotos() && isRunningOnDSi()) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_UsesCameraFunctionSend, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FRIEND_YES_NO_START;
            return seq;
        }
        if (gameMode == WIFI_P2P_MATCH_GAME_MODE_TRADE && !WifiP2PMatch_HasTwoPokemon(work)) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_NeedLeastTwoPokemon, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_MESSAGE_KEY_WAIT_TO_ROOM;
            break;
        }
        if (WifiP2PMatch_IsBattleGameMode(gameMode)) {
            work->battleMode = (gameMode - 7) / 2;
            work->battleRule = (gameMode - 7) % 2;
            WifiP2PMatch_LoadMyRegulation(work);
            if (!WifiP2PMatch_PassesRegulation(work)) {
                WifiP2PMatch_PrintMessage(work, WifiClub_Text_NotMeetConditionsCannot, FALSE);
                work->seq = WIFI_P2P_MATCH_SEQUENCE_MESSAGE_KEY_WAIT_TO_ROOM;
            }
        }
        work->result = WIFICLUB_CONNECTION_JOIN;
        if (WifiStatus_GetVoiceChatStatus(targetStatus) == WifiStatus_GetVoiceChatStatus(work->myStatus)) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_JOIN_FRIEND;
            break;
        }
        if (WifiStatus_GetVoiceChatStatus(work->myStatus)) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_VoiceChatWillTurned_2, FALSE);
        } else {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_VoiceChatWillTurned, FALSE);
        }
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_CHANGE_YES_NO_INIT;
        break;
    }
    if (obj != NULL) {
        WifiMatchRoom_NpcPauseOff(&work->room, obj);
    }
    return seq;
}

// State 0x76: connects to the friend who is looking for someone, if nothing has changed since
static int WifiP2PMatch_StateJoinFriend(WifiP2PMatchWork *work, int seq) {
    int friendNumber = work->friendNumber;
    WifiStatus *status;
    u32 wifiStatus;
    u32 gameMode;
    BOOL voiceChat;

    countActivePkms(work->party);
    if (work->friendNumber == 0) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_RequestHasBeenSuspended, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
    }
    status = WifiP2PMatch_GetFriendStatusData(friendNumber - 1);
    wifiStatus = WifiP2PMatch_GetStatus(work, status);
    gameMode = WifiP2PMatch_GetGameMode(work, status);
    voiceChat = WifiStatus_GetVoiceChatStatus(status);
    if (wifiStatus != WifiP2PMatch_GetStatus(work, &work->targetStatus) ||
        gameMode != WifiP2PMatch_GetGameMode(work, &work->targetStatus) ||
        voiceChat != WifiStatus_GetVoiceChatStatus(&work->targetStatus) || wifiStatus == 6) {
        WifiP2PMatch_SetFriendNameWord(work, friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_CantConnect, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
        return seq;
    }
    WifiP2PMatch_GetFriendStatus(friendNumber - 1);
    if (WifiP2PMatch_StartConnect(work, friendNumber - 1)) {
        work->callTimer = 3600;
        WifiP2PMatch_ChangeNetStatus(work, WIFI_P2P_MATCH_STATUS_CALL, gameMode);
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_CALL, gameMode);
        WifiP2PMatch_SetFriendNameWord(work, friendNumber - 1);
        WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_Communicating, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        work->friendNumber = friendNumber;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_JOIN_WAIT;
    } else {
        WifiP2PMatch_SetFriendNameWord(work, friendNumber - 1);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_CantConnect, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
    }
    return seq;
}

// State 0x25: waits for the connection to the friend
static int WifiP2PMatch_StateJoinWait(WifiP2PMatchWork *work, int seq) {
    MatchRoomMoveOBJ *obj;

    WifiP2PMatch_IsMessageEnd(work);
    work->callTimer--;
    if (work->callTimer < 0) {
        obj = WifiP2PMatch_GetMoveObj(work, WifiMatchRoom_PlayerSelect(&work->room));
        if (obj != NULL) {
            WifiMatchRoom_NpcPauseOff(&work->room, obj);
        }
        work->seq = WIFI_P2P_MATCH_SEQUENCE_JOIN_TIMEOUT;
    } else if (NetState_GetWifiStatus() == NETSTATE_WIFI_STATUS_FAILED) {
        WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
    } else if (DWCWrapper_GetStatus() == 5) {
        WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_AppearsBusy, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
    } else if (DWCWrapper_GetStatus() == 4 || NetState_IsDisconnectReceived()) {
        WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
    } else if (NetState_GetWifiStatus() == NETSTATE_WIFI_STATUS_CONNECTED) {
        WifiStatus_ResetVoiceChatMac(work->myStatus);
        WifiP2PMatch_SendMyStatus(work);
        WifiP2PMatch_GetStatus(work, work->myStatus);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_NEGOTIATION_WAIT;
        WifiP2PMatch_EndMessage(work);
        WifiP2PMatchNet_CommandInit(work);
        work->timer = 30;
        GflNet_SetAutoExit(1);
        GFL_NetSetDisconnectError(TRUE);
    }
    return seq;
}

// State 0x3a
static int WifiP2PMatch_StateDummy3A(WifiP2PMatchWork *work, int seq) {
    return seq;
}

// State 0x3b
static int WifiP2PMatch_StateDummy3B(WifiP2PMatchWork *work, int seq) {
    return seq;
}

// State 0x3d: the friend did not answer: back to the room
static int WifiP2PMatch_StateJoinTimeout(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_ResetVoiceChat(work);
    WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    work->friendSelected = 0;
    NetState_WifiDisconnect(TRUE);
    work->preConnect = -1;
    work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
    WifiP2PMatch_RoomResume(work);
    WifiP2PMatch_EndMessage(work);
    return seq;
}

// State 0x26
static int WifiP2PMatch_StateDummy26(WifiP2PMatchWork *work, int seq) {
    return seq;
}

// State 0x27
static int WifiP2PMatch_StateDummy27(WifiP2PMatchWork *work, int seq) {
    return seq;
}

// State 0x28: a friend has connected to the player
static int WifiP2PMatch_StateFriendConnected(WifiP2PMatchWork *work, int seq) {
    WifiStatus *status;

    if (GFL_SoundPlayerIsActive(0)) {
        return seq;
    }
    if (WifiP2PMatch_GetFriendStatus(DWCWrapper_GetFriendIndex()) == 0) {
        WifiP2PMatch_SetFriendNameWord(work, work->preConnect);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
        return seq;
    }
    status = WifiP2PMatch_GetFriendStatusData(DWCWrapper_GetFriendIndex());
    WifiP2PMatch_GetStatus(work, work->myStatus);
    WifiP2PMatch_GetStatus(work, status);
    WifiStatus_GetVoiceChatStatus(work->myStatus);
    work->friendNumber = DWCWrapper_GetFriendIndex() + 1;
    if (!work->calledFriendNumber) {
        WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_CommunicatingPleaseStandBy, FALSE);
    }
    WifiP2PMatchNet_CommandInit(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_NEGOTIATION_WAIT;
    work->timer = 30;
    return seq;
}

// Whether the connection to the friend was lost, which ends the state
static BOOL WifiP2PMatch_CheckDisconnect(WifiP2PMatchWork *work) {
    if (NetState_GetWifiStatus() >= NETSTATE_WIFI_STATUS_UPDATE) {
        WifiP2PMatch_SetFriendNameWord(work, work->preConnect);
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
    } else if (NetState_IsWifiBattleError()) {
        WifiP2PMatch_OnNetError(work);
    } else {
        return FALSE;
    }
    work->retryingNegotiation = 0;
    return TRUE;
}

// State 0x29: waits for the negotiation with the friend, then starts the exchange of the players' data
static int WifiP2PMatch_StateNegotiationWait(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_IsMessageEnd(work);
    if (NetState_GetWifiStatus() >= NETSTATE_WIFI_STATUS_MATCH_ENDED || NetState_IsDisconnectReceived()) {
        if (work->retryingNegotiation) {
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_FriendEndedCommunicationBattle, FALSE);
        } else {
            WifiP2PMatch_SetFriendNameWord(work, work->preConnect);
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_FailedRespond, FALSE);
        }
        work->retryingNegotiation = 0;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
    } else if (!WifiP2PMatch_CheckDisconnect(work)) {
        if (work->timer > 1) {
            work->timer--;
        }
        if (work->timer == 0) {
            if (NetHandle_IsNegotiated(NetHandle_GetOwn())) {
                MI_CpuFill8(work->connectGameMode, 0, sizeof(work->connectGameMode));
                NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xe, 10);
                work->retryingNegotiation = 0;
                WifiP2PMatch_PrintMessage(work, WifiClub_Text_CommunicatingPleaseStandBy_2, FALSE);
                WifiP2PMatch_StartWaitIcon(work);
                work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_PLAYER_INFO;
            }
        } else if (work->timer == 1) {
            if (GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
                if (NetHandle_SendNegotiation() == TRUE) {
                    work->timer = 0;
                }
            } else if (NetHandle_CountNegotiated()) {
                if (NetHandle_SendNegotiation() == TRUE) {
                    work->timer = 0;
                }
            }
        }
    }
    return seq;
}

// The partner's player data: adds the partner to the trainers the player has met
void WifiP2PMatch_RecvPlayerInfo(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiP2PMatchWork *work = arg;
    PlayerInfo *info;

    if (handle == NetHandle_GetOwn()) {
        info = GameData_GetPlayerInfoByNetID(work->gameData, netId);
        PlayerInfo_Copy(data, info);
        Misc_AddMetTrainer(getHollow_RivalData(work->save), getIDAsUInt(info));
    }
}

// The partner's party, which is received in the parent work's buffer
void WifiP2PMatch_RecvParty(int netId, int size, const void *data, void *arg, NetHandle *handle) {
}

void WifiP2PMatch_RecvCancel(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiP2PMatchWork *work = arg;

    if (handle == NetHandle_GetOwn()) {
        work->cancelReceived = 1;
    }
}

void *WifiP2PMatch_GetPartyRecvBuffer(int netId, void *data, int size) {
    WifiP2PMatchWork *work = data;

    return work->parent->parties[netId];
}

// The state both sides go to next, which state 0x48 is waiting for
void WifiP2PMatch_RecvNextSequence(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiP2PMatchWork *work = arg;
    const u8 *recvSequence = data;

    if (handle == NetHandle_GetOwn()) {
        if (work->seq == WIFI_P2P_MATCH_SEQUENCE_SYNC_SEQUENCE_WAIT) {
            work->recvSequence = *recvSequence;
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1a, 10);
        } else {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_ERROR;
        }
    }
}

// The regulation the partner chose
void WifiP2PMatch_RecvRegulation(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiP2PMatchWork *work = arg;
    const u32 *regulationCode = data;

    if (handle == NetHandle_GetOwn()) {
        WifiP2PMatch_SetRegulationCode(work, *regulationCode);
    }
}

// What the partner is connecting for
void WifiP2PMatch_RecvConnectData(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiP2PMatchWork *work = arg;
    const WifiP2PMatchConnectData *connect = data;

    work->connectGameMode[netId] = connect->gameMode;
    work->parent->voiceChat[netId] = connect->voiceChat;
    WifiP2PMatch_SetRegulationCode(work, connect->regulationCode);
}

// State 0x2a: sends the player's data
static int WifiP2PMatch_StateSendPlayerInfo(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_CheckDisconnect(work) && NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xe, 10)) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(),
                               WIFI_P2P_MATCH_NET_COMMAND_BASE + WIFI_P2P_MATCH_NET_COMMAND_PLAYER_INFO,
                               PlayerInfo_GetSize(), GetGameDataPlayerInfo(work->gameData))) {
            WifiP2PMatch_EndMessage(work);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_SEND_CONNECT_DATA;
        }
    }
    return seq;
}

// State 0x87: sends what the player is connecting for
static int WifiP2PMatch_StateSendConnectData(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatchConnectData connect;

    WifiP2PMatch_GetStatus(work, work->myStatus);
    connect.gameMode = WifiP2PMatch_GetGameMode(work, work->myStatus);
    if (work->voiceChatOverridePlusOne) {
        connect.voiceChat = work->voiceChatOverridePlusOne - 1;
        work->voiceChatOverridePlusOne = 0;
    } else {
        connect.voiceChat = work->parent->voiceChatEnabled;
    }
    connect.regulationCode = WifiP2PMatch_LoadRegulation(work, WIFI_P2P_MATCH_REGULATION_PARENT);
    if (GFL_NetSendCommand(NetHandle_GetOwn(),
                           WIFI_P2P_MATCH_NET_COMMAND_BASE + WIFI_P2P_MATCH_NET_COMMAND_CONNECT_DATA, sizeof(connect),
                           &connect)) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_DATA_WAIT;
    }
    return seq;
}

// State 0x2b: waits for what the partner is connecting for, which has to be what the player is
static int WifiP2PMatch_StateConnectDataWait(WifiP2PMatchWork *work, int seq) {
    int netId = 0;
    u16 gameMode;

    if (GFL_NetIsParent()) {
        netId = 1;
    }
    if (!WifiP2PMatch_CheckDisconnect(work) && work->connectGameMode[netId] != 0) {
        gameMode = WifiP2PMatch_GetGameMode(work, work->myStatus);
        if (gameMode == work->connectGameMode[netId]) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xf, 10);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_TIMING;
        } else {
            WifiP2PMatch_SetFriendNameWord(work, DWCWrapper_GetFriendIndex());
            WifiP2PMatch_PrintMessage(work, WifiClub_Text_CantConnect, FALSE);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_FAILED;
        }
    }
    return seq;
}

// State 0x2c
static int WifiP2PMatch_StateConnectTiming(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_CheckDisconnect(work) && NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xf, 10)) {
        GflNet_SetAutoExit(1);
        GFL_NetSetDisconnectError(TRUE);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x12, 10);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECT_END;
    }
    return seq;
}

// Whether the message is done or there is none
static BOOL WifiP2PMatch_IsMessageEndOrNone(WifiP2PMatchWork *work) {
    if (WifiP2PMatch_IsMessageEnd(work)) {
        return TRUE;
    }
    if (work->messageWindow == NULL) {
        return TRUE;
    }
    return FALSE;
}

// State 0x2d: both sides are ready: goes on to what the partner is doing
static int WifiP2PMatch_StateConnectEnd(WifiP2PMatchWork *work, int seq) {
    WifiStatus *status;
    u32 gameMode;

    if (!WifiP2PMatch_CheckDisconnect(work) && NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x12, 10) &&
        WifiP2PMatch_IsMessageEndOrNone(work) == TRUE) {
        DWCFriend_UpdateFriendData(WifiList_GetFriendData(GameData_GetWifiList(work->gameData), 0));
        WifiP2PMatch_EndMessage(work);
        status = WifiP2PMatch_GetFriendStatusData(DWCWrapper_GetFriendIndex());
        WifiP2PMatch_GetStatus(work, status);
        gameMode = WifiP2PMatch_GetGameMode(work, status);
        if (gameMode == WIFI_P2P_MATCH_GAME_MODE_CALL) {
            work->seq = WIFI_P2P_MATCH_SEQUENCE_CONNECTED;
        } else {
            WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_PLAYING, gameMode);
            work->seq = WIFI_P2P_MATCH_SEQUENCE_GAME_START;
        }
    }
    return seq;
}

// State 0x19
static int WifiP2PMatch_StateReturnToRoom(WifiP2PMatchWork *work, int seq) {
    GFL_BGSystemClearBG(3);
    work->closeFlag = 0;
    work->seq = WifiP2PMatch_LeaveConnection(work, FALSE);
    return seq;
}

// State 0x2e
static int WifiP2PMatch_StateFriendDetailInit(WifiP2PMatchWork *work, int seq) {
    work->seq = WIFI_P2P_MATCH_SEQUENCE_FRIEND_DETAIL_WAIT;
    return seq;
}

// State 0x2f: the friend's details, until a key is pressed
static int WifiP2PMatch_StateFriendDetailWait(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (WifiP2PMatch_IsConnected(work)) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_FRIEND_DETAIL_END;
    }
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        work->seq = WIFI_P2P_MATCH_SEQUENCE_FRIEND_DETAIL_END;
    }
    return seq;
}

// State 0x30
static int WifiP2PMatch_StateFriendDetailEnd(WifiP2PMatchWork *work, int seq) {
    WifiP2PMatch_EndMessage(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
    return seq;
}

// State 0x31: asks whether to leave the Wi-Fi Club
static int WifiP2PMatch_StateExitYesNoInit(WifiP2PMatchWork *work, int seq) {
    if (WifiP2PMatch_IsMessageEnd(work)) {
        WifiP2PMatch_YesNoStart(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_EXIT_YES_NUMBER;
    }
    return seq;
}

// State 0x32
static int WifiP2PMatch_StateExitYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        work->yesNoMenu = NULL;
        WifiP2PMatch_PrintMessage(work, WifiError_Text_DisconnectingFromNintendoWi, TRUE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT;
        work->timer = 1;
    } else {
        work->yesNoMenu = NULL;
        WifiP2PMatch_EndMessage(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
        WifiP2PMatch_RoomResume(work);
    }
    return seq;
}

// State 0x33: disconnects from Nintendo WFC
static int WifiP2PMatch_StateDisconnect(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    if (work->timer == 1) {
        work->timer = 0;
        GFL_NetExit(NULL);
    }
    if (!GFL_NetIsInitialized()) {
        WifiList_CompactFriends(work->wifiList);
        WifiP2PMatch_PrintMessage(work, WifiError_Text_HaveBeenDisconnectedFrom, TRUE);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_END;
        work->timer = 30;
    }
    return seq;
}

// State 0x34
static int WifiP2PMatch_StateDisconnectEnd(WifiP2PMatchWork *work, int seq) {
    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    work->timer--;
    if (work->timer == 0) {
        work->endSequence = WIFICLUB_MODE_LEAVE;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_END;
        WifiP2PMatch_EndMessage(work);
    }
    return seq;
}

// State 0x35
static int WifiP2PMatch_StateRetryYesNoInit(WifiP2PMatchWork *work, int seq) {
    if (!NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x10, 10)) {
        return seq;
    }
    GflNet_SetAutoExit(0);
    GFL_NetSetDisconnectError(TRUE);
    if (WifiP2PMatch_IsMessageEnd(work)) {
        WifiP2PMatch_YesNoStart(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_RETRY_YES_NUMBER;
    }
    return seq;
}

// State 0x36
static int WifiP2PMatch_StateRetryYesNumber(WifiP2PMatchWork *work, int seq) {
    u32 ret;

    if (!WifiP2PMatch_IsMessageEnd(work)) {
        return seq;
    }
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        WifiP2PMatch_PrintMessage(work, WifiClub_Text_AwaitingFriendsDecisionPlease, FALSE);
        WifiP2PMatch_StartWaitIcon(work);
        work->retryingNegotiation = 1;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_NEGOTIATION_WAIT;
        work->timer = 30;
    } else {
        WifiP2PMatch_EndMessage(work);
        NetState_WifiDisconnect(TRUE);
        work->timer = 20;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_WAIT;
    }
    return seq;
}

// State 0x37: asks whether to switch voice chat to the friend's setting
static int WifiP2PMatch_StateVoiceChatChangeYesNoInit(WifiP2PMatchWork *work, int seq) {
    if (WifiP2PMatch_IsMessageEnd(work)) {
        WifiP2PMatch_YesNoStart(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_VOICE_CHAT_CHANGE_YES_NUMBER;
    }
    return seq;
}

// State 0x38
static int WifiP2PMatch_StateVoiceChatChangeYesNumber(WifiP2PMatchWork *work, int seq) {
    MatchRoomMoveOBJ *obj = WifiP2PMatch_GetMoveObj(work, WifiMatchRoom_PlayerSelect(&work->room));
    u32 ret;

    GFL_TextRndResetColorIndexLUT();
    ret = WifiP2PMatch_YesNoMain(work);
    if (ret == BMP_MENU_NULL) {
        return seq;
    }
    if (ret == CONFIRM_DIALOG_RESULT_YES) {
        WifiStatus_SetVoiceChatStatus(work->myStatus, 1 - WifiStatus_GetVoiceChatStatus(work->myStatus));
        WifiStatus_SetUseVoiceChat(work->myStatus, WifiStatus_GetVoiceChatStatus(work->myStatus));
        work->voiceChatOverridePlusOne = 2 - work->parent->voiceChatEnabled;
        work->seq = WIFI_P2P_MATCH_SEQUENCE_JOIN_FRIEND;
    } else {
        work->result = WIFICLUB_CONNECTION_NONE;
        WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
        work->friendSelected = 0;
        work->preConnect = -1;
        if (obj != NULL) {
            WifiMatchRoom_NpcPauseOff(&work->room, obj);
        }
        WifiP2PMatch_ResetVoiceChat(work);
        WifiP2PMatch_DrawMyInfo(work);
        work->seq = WIFI_P2P_MATCH_SEQUENCE_ROOM;
    }
    WifiP2PMatch_EndMessage(work);
    return seq;
}

// State 0x1a: ends the proc once the connection is closed
static int WifiP2PMatch_StateEnd(WifiP2PMatchWork *work, int seq) {
    if (!GFL_NetIsInitialized()) {
        seq = WIFI_P2P_MATCH_PROC_END;
    }
    return seq;
}

// Changes the player's status and tells the friends
static void WifiP2PMatch_ChangeMyStatus(WifiP2PMatchWork *work, u32 status, int gameMode) {
    if (work->myStatus != NULL) {
        if (status == WIFI_P2P_MATCH_STATUS_WAIT && gameMode == WIFI_P2P_MATCH_GAME_MODE_WAIT) {
            WifiStatus_ResetVoiceChatMac(work->myStatus);
        }
        if (status == WIFI_P2P_MATCH_STATUS_PLAYING && gameMode < WIFI_P2P_MATCH_GAME_MODE_CALL) {
            WifiList_SetFriendLastDateToNow(work->wifiList, DWCWrapper_GetFriendIndex());
        }
        WifiP2PMatch_SetMyStatus(work, status, gameMode);
        WifiP2PMatch_SendMyStatus(work);
    }
}

static void WifiP2PMatch_SetMyStatus(WifiP2PMatchWork *work, u32 status, u32 gameMode) {
    u32 oldStatus;
    u32 oldGameMode;

    if (work->myStatus != NULL) {
        oldStatus = WifiP2PMatch_GetStatus(work, work->myStatus);
        oldGameMode = WifiP2PMatch_GetGameMode(work, work->myStatus);
        if (oldStatus != status || oldGameMode != gameMode) {
            WifiP2PMatch_ChangeNetStatus(work, status, gameMode);
            WIFI_STATUS_SetWifiStatus(work->myStatus, status);
            WIFI_STATUS_SetGameMode(work->myStatus, gameMode);
            // The volume stays low while playing
            if ((gameMode != WIFI_P2P_MATCH_GAME_MODE_XTRANSCEIVER || status != WIFI_P2P_MATCH_STATUS_PLAYING) &&
                status != WIFI_P2P_MATCH_STATUS_PLAYING) {
                WifiP2PMatch_BgmVolumeFadeStart(work, 127);
            }
        }
        WifiP2PMatch_DrawMyInfo(work);
    }
}

// Switches voice chat on or off. Returns the new setting
static BOOL WifiP2PMatch_ToggleVoiceChat(WifiP2PMatchWork *work) {
    work->parent->voiceChatEnabled = 1 - work->parent->voiceChatEnabled;
    WifiStatus_SetVoiceChatStatus(work->myStatus, work->parent->voiceChatEnabled);
    WifiStatus_SetUseVoiceChat(work->myStatus, work->parent->voiceChatEnabled);
    WifiP2PMatch_SendMyStatus(work);
    return WifiStatus_GetVoiceChatStatus(work->myStatus);
}

// Sets the player's status back to the voice chat setting chosen
static void WifiP2PMatch_ResetVoiceChat(WifiP2PMatchWork *work) {
    WifiP2PMatch_BgmVolumeFadeStart(work, 127);
    WifiStatus_SetVoiceChatStatus(work->myStatus, work->parent->voiceChatEnabled);
    WifiStatus_SetUseVoiceChat(work->myStatus, work->parent->voiceChatEnabled);
    WifiP2PMatch_SendMyStatus(work);
    WifiStatus_GetVoiceChatStatus(work->myStatus);
}

// Closes the friend's details on the lower screen
static void WifiP2PMatch_ViewCloseDetail(WifiP2PMatchWork *work, HeapID heapId) {
    WifiP2PMatch_FreeTrainerActor(work);
    WifiP2PMatch_FreeTouchBar(work);
    WifiP2PMatch_ReloadViewScreen(work);
    WifiP2PMatch_ViewResetTouch(work);
    WifiP2PMatch_ShowAllShadows(work);
    WifiMatchRoom_CursorOff(&work->room);
    WifiP2PMatch_ViewRedraw(work, heapId);
}

static void WifiP2PMatch_ViewCloseDetailOf(WifiP2PMatchWork *work, u32 friendNumber, HeapID heapId) {
    if (friendNumber == WifiP2PMatch_ViewGetTouchFriendNumber(work)) {
        WifiP2PMatch_ViewCloseDetail(work, heapId);
    }
}

static void WifiP2PMatch_ViewCloseDetailIfOpen(WifiP2PMatchWork *work, HeapID heapId) {
    if (work->view.detailMode != WIFI_P2P_MATCH_DETAIL_LIST) {
        WifiP2PMatch_ViewCloseDetail(work, heapId);
    }
}

static BOOL WifiP2PMatch_ViewExists(WifiP2PMatchWork *work) {
    if (work->view.buttonManager != NULL) {
        return TRUE;
    }
    return FALSE;
}

// The frames of a pressed button's animation
static const u8 sWifiP2PMatchViewButtonAnimFrames[16] = { 1, 1, 1, 1, 2, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 2 };

// The buttons of the lower screen: two columns of four friends
static const TouchRect sWifiP2PMatchViewButtonRects[WIFI_P2P_MATCH_VIEW_FRIEND_NUMBER + 1] = {
    { 0, 47, 0, 119 },     { 48, 95, 0, 119 },     { 96, 143, 0, 119 },
    { 144, 191, 0, 119 },  { 0, 47, 128, 255 },    { 48, 95, 128, 255 },
    { 96, 143, 128, 255 }, { 144, 191, 128, 255 }, { TOUCH_RECT_END, 0, 0, 0 },
};

// Creates the friends' page of the lower screen
static void WifiP2PMatch_ViewInit(WifiP2PMatchWork *work, ArcTool *arc, u32 heapId) {
    MI_CpuFill8(&work->view, 0, sizeof(WifiP2PMatchView));
    GFL_BGSystemSetBGEnabledB(7, TRUE);
    GFL_BGSystemSetBGEnabledB(8, FALSE);
    work->view.buttonManager =
        GFL_BMN_Create(sWifiP2PMatchViewButtonRects, WifiP2PMatch_ViewButtonCallback, work, heapId);
    work->view.wordSet = GFL_WordSetSystemCreateDefault(heapId);
    WifiP2PMatch_ViewGraphicInit(work, arc, heapId);
    work->view.redrawAll = TRUE;
    WifiP2PMatch_ViewPageChanged(work);
    WifiP2PMatch_ViewDrawButtons(work);
}

static void WifiP2PMatch_ViewExit(WifiP2PMatchWork *work) {
    if (WifiP2PMatch_ViewExists(work)) {
        WifiP2PMatch_ViewGraphicExit(work);
        GFL_BMN_Delete(work->view.buttonManager);
        work->view.buttonManager = NULL;
        GFL_WordSetSystemFree(work->view.wordSet);
        work->view.wordSet = NULL;
        GFL_BGSystemSetBGEnabledB(1, TRUE);
        GFL_BGSystemSetBGEnabledB(14, FALSE);
    }
}

// Runs the friends' page. Returns the number of the friend whose button was touched, or 0
static u32 WifiP2PMatch_ViewMain(WifiP2PMatchWork *work, HeapID heapId) {
    u32 param = WifiMatchRoom_GetPlayerOnMapParam(&work->room);
    u32 underParam = WifiMatchRoom_GetPlayerOnUnderMapParam(&work->room);

    if (underParam >= WIFI_MATCH_ROOM_MAPPM_BLOCK0 && underParam <= WIFI_MATCH_ROOM_MAPPM_BLOCK3) {
        param = underParam;
    }
    // The page follows the block of the room the player is in
    if (param >= WIFI_MATCH_ROOM_MAPPM_BLOCK0 && param <= WIFI_MATCH_ROOM_MAPPM_BLOCK3) {
        if (work->view.page != param - WIFI_MATCH_ROOM_MAPPM_BLOCK0) {
            work->view.page = param - WIFI_MATCH_ROOM_MAPPM_BLOCK0;
            WifiP2PMatch_ViewPageChanged(work);
            work->view.redrawButtons = TRUE;
            work->view.redrawAll = TRUE;
        }
    }
    if (work->view.detailMode == WIFI_P2P_MATCH_DETAIL_OPEN_REQUEST) {
        work->view.detailMode = WIFI_P2P_MATCH_DETAIL_OPEN;
        WifiP2PMatch_OpenFriendDetail(work, heapId);
    }
    if (work->view.detailMode == WIFI_P2P_MATCH_DETAIL_LIST) {
        WifiP2PMatch_FreeTrainerActor(work);
        WifiP2PMatch_FreeTouchBar(work);
        WifiP2PMatch_ReloadViewScreen(work);
        GFL_BMN_Main(work->view.buttonManager);
        WifiP2PMatch_ViewButtonAnim(work);
        if (work->view.redrawButtons == TRUE) {
            WifiP2PMatch_ViewDrawButtons(work);
            work->view.redrawButtons = FALSE;
        }
    }
    if (work->view.detailMode == WIFI_P2P_MATCH_DETAIL_OPEN || work->view.detailMode == WIFI_P2P_MATCH_DETAIL_LOCKED) {
        if (WifiP2PMatch_ViewDetailCloseInput(work) == TRUE) {
            work->view.touchFriendNumber = 0;
            work->view.buttonFrame = 0;
            work->view.redrawButtons = TRUE;
            work->view.redrawAll = TRUE;
            WifiP2PMatch_ViewCloseDetail(work, heapId);
            work->view.detailMode = WIFI_P2P_MATCH_DETAIL_LIST;
            work->view.redrawAll = TRUE;
        }
    }
    return work->view.touchFriendNumber;
}

static void WifiP2PMatch_ViewRedrawButtons(WifiP2PMatchWork *work) {
    if (work->view.detailMode == WIFI_P2P_MATCH_DETAIL_LIST && work->view.redrawButtons == TRUE) {
        WifiP2PMatch_ViewDrawButtons(work);
        work->view.redrawButtons = FALSE;
    }
}

// Whether the player closes the friend's details
static BOOL WifiP2PMatch_ViewDetailCloseInput(WifiP2PMatchWork *work) {
    if (work->view.detailMode == WIFI_P2P_MATCH_DETAIL_LOCKED) {
        return FALSE;
    }
    if (work->touchBar != NULL) {
        TouchBar_Main(work->touchBar);
        if (TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_RETURN) {
            return TRUE;
        }
    }
    if ((GCTX_HIDGetHeldKeys() & (PAD_KEY_RIGHT | PAD_KEY_LEFT | PAD_KEY_UP | PAD_KEY_DOWN)) ||
        (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X))) {
        return TRUE;
    }
    return FALSE;
}

static u32 WifiP2PMatch_ViewGetTouchFriendNumber(WifiP2PMatchWork *work) {
    return work->view.touchFriendNumber;
}

static void WifiP2PMatch_ViewResetTouch(WifiP2PMatchWork *work) {
    if (WifiP2PMatch_ViewExists(work) == TRUE) {
        work->view.touchFriendNumber = 0;
        work->view.buttonFrame = 0;
        work->view.detailMode = WIFI_P2P_MATCH_DETAIL_LIST;
        work->view.redrawButtons = TRUE;
        work->view.redrawAll = TRUE;
    }
}

// A button of the friends' page was touched
static void WifiP2PMatch_ViewButtonCallback(u32 button, u32 event, void *data) {
    WifiP2PMatchWork *work = data;
    u32 friendIndex = button + work->view.page * WIFI_P2P_MATCH_VIEW_FRIEND_NUMBER;

    if (work->view.friendState[friendIndex] == WIFI_P2P_MATCH_FRIEND_IN_ROOM && work->view.touchFriendNumber == 0 &&
        event == BMN_EVENT_TOUCH) {
        work->view.touchFriendNumber = friendIndex + 1;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    }
}

// Animates the touched button, after which the friend's details open
static void WifiP2PMatch_ViewButtonAnim(WifiP2PMatchWork *work) {
    if (work->view.touchFriendNumber != 0) {
        work->view.buttonFrame = sWifiP2PMatchViewButtonAnimFrames[work->view.buttonAnimCount];
        work->view.buttonAnimCount++;
        work->view.redrawButtons = TRUE;
        if (work->view.buttonAnimCount >= 16) {
            work->view.buttonAnimCount = 0;
            work->view.buttonFrame = 0;
            work->view.detailMode = WIFI_P2P_MATCH_DETAIL_OPEN_REQUEST;
        }
    }
}

// Loads the graphics of the friends' page and creates its windows
static void WifiP2PMatch_ViewGraphicInit(WifiP2PMatchWork *work, ArcTool *arc, u32 heapId) {
    int i;
    int j;
    int x;
    int y;

    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 4, 0, 0x100, heapId);
    work->viewBgChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 14, 4, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 15, 6, 0x80, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 22, 4, 0, (u16)work->viewBgChars, 0, FALSE, heapId);
    work->view.buttonScrnBuf = GFL_G2DIOReadNSCRArc(arc, 23, FALSE, &work->view.buttonScrn, heapId);
    WifiP2PMatch_ViewScreenAddCharOffset(work->view.buttonScrn, 0x80);
    work->view.backScrnBuf = GFL_G2DIOReadNSCRArc(arc, 25, FALSE, &work->view.backScrn, heapId);
    WifiP2PMatch_ViewScreenAddCharOffset(work->view.backScrn, 0x80);
    GFL_BGSystemLoadNCLRDefault(23, 5, 4, 0x1e0, 0x20, heapId);
    for (i = 0; i < WIFI_P2P_MATCH_VIEW_FRIEND_NUMBER; i++) {
        y = i % 4;
        x = i / 4;
        work->view.nameWindow[i] = BmpWindow_CreateDynamic(7, x * 16 + 4, y * 6 + 1, 9, 3, 15, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->view.nameWindow[i]), 0);
        BmpWindow_FlushChar(work->view.nameWindow[i]);
        for (j = 0; j < 2; j++) {
            work->view.statusWindow[i][j] = BmpWindow_CreateDynamic(5, x * 16 + 1 + j * 12, y * 6 + 1, 2, 3, 15, TRUE);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->view.statusWindow[i][j]), 0);
            BmpWindow_FlushChar(work->view.statusWindow[i][j]);
        }
    }
    work->view.detailWindow[0] = BmpWindow_CreateDynamic(7, 1, 1, 30, 2, 15, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->view.detailWindow[0]), 0);
    BmpWindow_FlushMap(work->view.detailWindow[0]);
    BmpWindow_FlushChar(work->view.detailWindow[0]);
    work->view.detailWindow[1] = BmpWindow_CreateDynamic(7, 1, 5, 30, 17, 15, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->view.detailWindow[1]), 0);
    BmpWindow_FlushMap(work->view.detailWindow[1]);
    BmpWindow_FlushChar(work->view.detailWindow[1]);
    GFL_BGSystemLoadScript(4);
    GFL_BGSystemLoadScript(7);
}

static void WifiP2PMatch_ViewGraphicExit(WifiP2PMatchWork *work) {
    int i;
    int j;

    for (i = 0; i < WIFI_P2P_MATCH_VIEW_FRIEND_NUMBER; i++) {
        BmpWindow_Free(work->view.nameWindow[i]);
        for (j = 0; j < 2; j++) {
            BmpWindow_Free(work->view.statusWindow[i][j]);
        }
    }
    BmpWindow_Free(work->view.detailWindow[0]);
    BmpWindow_Free(work->view.detailWindow[1]);
    GFL_HeapFree(work->view.buttonScrnBuf);
    GFL_HeapFree(work->view.backScrnBuf);
}

// Adds to every tile of a screen, to use the characters loaded at an offset
static void WifiP2PMatch_ViewScreenAddCharOffset(NNSG2dScreenData *scrn, u16 add) {
    int y;
    int x;
    u16 *tiles = (u16 *)scrn->rawData;
    int width = scrn->screenWidth / 8;
    int height = scrn->screenHeight / 8;

    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            tiles[y * width + x] += add;
        }
    }
}

// state: 0 for a friend who is not online, 1 for one who is and 2 for one who is in the room
static void WifiP2PMatch_ViewSetFriendState(WifiP2PMatchWork *work, u32 friendNumber, u32 state) {
    work->view.friendState[friendNumber - 1] = state;
    work->view.redrawButtons = TRUE;
}

static void WifiP2PMatch_ViewClearFriendState(WifiP2PMatchWork *work, u32 friendNumber) {
    work->view.friendState[friendNumber - 1] = WIFI_P2P_MATCH_FRIEND_NONE;
    work->view.redrawButtons = TRUE;
}

static u8 WifiP2PMatch_ViewGetFriendState(WifiP2PMatchWork *work, u32 friendNumber) {
    return work->view.friendState[friendNumber - 1];
}

static void WifiP2PMatch_ViewRedraw(WifiP2PMatchWork *work, HeapID heapId) {
    if (work->view.detailMode != WIFI_P2P_MATCH_DETAIL_LIST) {
        WifiP2PMatch_OpenFriendDetail(work, heapId);
    } else {
        work->view.redrawAll = TRUE;
        WifiP2PMatch_ViewDrawButtons(work);
    }
}

static void WifiP2PMatch_ViewRequestRedrawAll(WifiP2PMatchWork *work) {
    work->view.redrawAll = TRUE;
    work->view.redrawButtons = TRUE;
}

static void WifiP2PMatch_ViewPageChanged(WifiP2PMatchWork *work) {
}

// Draws the buttons of the page: all of them, or only the one that is animating
static void WifiP2PMatch_ViewDrawButtons(WifiP2PMatchWork *work) {
    int i;
    int j;
    BOOL all;
    int friendNumber;
    u32 type;
    int x;
    int y;
    u32 frame;
    BOOL redraw;

    if (work->view.redrawAll == TRUE) {
        work->view.redrawAll = FALSE;
        all = TRUE;
        GFL_BGSystemClearBG(7);
    } else {
        all = FALSE;
    }
    for (i = 0; i < WIFI_P2P_MATCH_VIEW_FRIEND_NUMBER; i++) {
        friendNumber = work->view.page * WIFI_P2P_MATCH_VIEW_FRIEND_NUMBER + i + 1;
        if (work->view.friendState[friendNumber - 1] != 0) {
            if (WifiList_GetFriendParam(work->wifiList, friendNumber - 1, WIFI_LIST_FRIEND_GENDER) == 0) {
                type = WIFI_P2P_MATCH_VIEW_BUTTON_MALE;
            } else {
                type = WIFI_P2P_MATCH_VIEW_BUTTON_FEMALE;
            }
        } else {
            type = WIFI_P2P_MATCH_VIEW_BUTTON_NONE;
        }
        x = i / 4;
        y = i % 4;
        if (friendNumber == work->view.touchFriendNumber) {
            frame = work->view.buttonFrame;
        } else {
            frame = 0;
        }
        if (friendNumber == work->view.touchFriendNumber || friendNumber == work->view.lastTouchFriendNumber) {
            redraw = TRUE;
        } else {
            redraw = FALSE;
        }
        if (all == TRUE || redraw == TRUE) {
            WifiP2PMatch_ViewDrawButton(work, x * 16, y * 6, type, frame);
            if (type != WIFI_P2P_MATCH_VIEW_BUTTON_NONE) {
                WifiP2PMatch_ViewDrawFriendName(work, work->view.nameWindow[i], friendNumber, frame, i);
                BmpWindow_FlushMap(work->view.nameWindow[i]);
                WifiP2PMatch_ViewDrawFriendIcons(work, work->view.statusWindow[i], friendNumber, frame, x * 16, y * 6);
            } else {
                GFL_BitmapFill(BmpWindow_GetBitmap(work->view.nameWindow[i]), 0);
                BmpWindow_FlushChar(work->view.nameWindow[i]);
                for (j = 0; j < 2; j++) {
                    GFL_BitmapFill(BmpWindow_GetBitmap(work->view.statusWindow[i][j]), 0);
                    BmpWindow_FlushChar(work->view.statusWindow[i][j]);
                }
            }
        }
    }
    GFL_BGSystemQueueScriptLoad(7);
    GFL_BGSystemQueueScriptLoad(6);
    GFL_BGSystemSetBGEnabledB(2, TRUE);
    GFL_BGSystemSetBGEnabledB(8, TRUE);
}

// Copies a button from the buttons' screen data: a column per type and a row per frame, and the empty one below
static void WifiP2PMatch_ViewDrawButton(WifiP2PMatchWork *work, u8 x, u8 y, u8 type, u8 frame) {
    u16 srcX;
    u16 srcY;

    if (type == WIFI_P2P_MATCH_VIEW_BUTTON_NONE) {
        srcX = 0;
        srcY = 18;
    } else {
        srcX = type * 16;
        srcY = frame * 6;
    }
    GFL_BGSystemLoadScriptArea(6, x, y, 16, 6, work->view.buttonScrn->rawData, srcX, srcY, 32, 24);
}

// Draws a friend's name
static void WifiP2PMatch_ViewDrawFriendName(WifiP2PMatchWork *work, BmpWindow *window, u32 friendNumber, u32 frame,
                                            u32 index) {
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    WifiP2PMatch_ViewSetFriendNameWord(work, friendNumber - 1);
    GFL_MessageDataLoadStringBuffer(work->messageData, WifiClub_Text_Empty_17, work->expStringBuf);
    GFL_WordSetFormatStringBuffer(work->view.wordSet, work->titleString, work->expStringBuf);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 2, 8, work->titleString, work->font);
    BmpWindow_FlushChar(window);
}

// Draws the icons of what a friend is doing and of the friend's voice chat setting
static void WifiP2PMatch_ViewDrawFriendIcons(WifiP2PMatchWork *work, BmpWindow **windows, u32 friendNumber, u32 frame,
                                             u32 x, u32 y) {
    int add = 0;
    WifiStatus *status;
    u32 wifiStatus;
    u32 gameMode;
    int voiceChatIcon;

    if (frame != 0) {
        add = 16;
    }
    status = WifiP2PMatch_GetFriendStatusData(friendNumber - 1);
    wifiStatus = WifiP2PMatch_GetStatus(work, status);
    gameMode = WifiP2PMatch_GetGameMode(work, status);
    WifiP2PMatch_IconWriteStatus(&work->icon, 6, x + 2, y + 2, wifiStatus, gameMode, add);
    if (WifiStatus_GetUseVoiceChat(status)) {
        voiceChatIcon = WIFI_P2P_MATCH_ICON_NONE;
    } else {
        voiceChatIcon = WIFI_P2P_MATCH_ICON_VOICE_CHAT_OFF;
    }
    WifiP2PMatch_IconWrite(&work->icon, 6, x + 12, y + 2, voiceChatIcon + add, 0);
    GFL_BGSystemQueueScriptLoad(7);
}

// Puts a friend's name in the page's word set
static void WifiP2PMatch_ViewSetFriendNameWord(WifiP2PMatchWork *work, int friendIndex) {
    u32 sex;

    if (friendIndex != -1) {
        sex = WifiList_GetFriendParam(work->wifiList, friendIndex, WIFI_LIST_FRIEND_GENDER);
        WifiList_LoadFriendName(work->wifiList, friendIndex, work->expStringBuf);
        GFL_WordSetSetStringBuffer(work->view.wordSet, 0, work->expStringBuf, sex, 1, 2);
    }
}

static WifiStatus *WifiP2PMatch_GetFriendStatusData(int friendIndex) {
    return (WifiStatus *)DWCWrapper_GetFriendStatusData(friendIndex);
}

static u8 WifiP2PMatch_GetFriendStatus(int friendIndex) {
    return DWCWrapper_GetFriendStatus(friendIndex);
}

static BOOL WifiP2PMatch_StartConnect(WifiP2PMatchWork *work, int friendIndex) {
    WifiP2PMatchNet_CommandInit(work);
    return NetState_ConnectWifiFriend(friendIndex);
}

// Stops the player in the room
static void WifiP2PMatch_RoomPause(WifiP2PMatchWork *work, BOOL message) {
    if (!work->roomPaused) {
        work->roomPaused = TRUE;
        WifiMatchRoom_PlayerMovePause(&work->room, TRUE);
        if (message == TRUE) {
            WifiP2PMatch_PrintMessageNow(work, WifiClub_Text_SeekingParticipants, FALSE);
        }
    }
}

static void WifiP2PMatch_RoomResume(WifiP2PMatchWork *work) {
    if (work->roomPaused == TRUE) {
        work->roomPaused = FALSE;
        WifiP2PMatch_EndMessage(work);
        WifiMatchRoom_PlayerMovePause(&work->room, FALSE);
        work->result = WIFICLUB_CONNECTION_NONE;
    }
}

// Fades the music's volume. Returns TRUE when the fade is over
static BOOL WifiP2PMatch_BgmVolumeFadeMain(WifiP2PMatchWork *work) {
    int diff;

    if (work->bgmFadeFrames != 0) {
        work->bgmFadeFrames--;
        if (work->bgmFadeFrames != 0) {
            diff = work->bgmVolumeTarget - work->bgmVolumeStart;
            if (diff < 0) {
                work->bgmVolume = work->bgmVolumeTarget + (-diff / 6) * work->bgmFadeFrames;
            } else {
                work->bgmVolume = work->bgmVolumeTarget - (diff / 6) * work->bgmFadeFrames;
            }
            GFL_SoundBGMSetVolume(0xffff, work->bgmVolume);
            return FALSE;
        }
        work->bgmVolume = work->bgmVolumeTarget;
        GFL_SoundBGMSetVolume(0xffff, work->bgmVolumeTarget);
    }
    return TRUE;
}

static void WifiP2PMatch_BgmVolumeFadeStart(WifiP2PMatchWork *work, u8 volume) {
    if (work->bgmVolumeTarget != volume) {
        work->bgmVolumeStart = work->bgmVolume;
        work->bgmFadeFrames = 6;
        work->bgmVolumeTarget = volume;
        GFL_SoundPlayerSetVolumeEx(volume, 0x3f);
        PokemonVoice_SetMasterVolume(volume);
    }
}

static void WifiP2PMatch_BgmVolumeInit(WifiP2PMatchWork *work, u32 mode) {
    if (mode == WIFI_P2P_MATCH_BGM_QUIET) {
        work->bgmVolumeTarget = 42;
    } else {
        work->bgmVolumeTarget = 127;
    }
    work->bgmVolumeStart = work->bgmVolumeTarget;
}

static BOOL WifiP2PMatch_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiClubData *parent = param;
    WifiP2PMatchWork *work;

    GFL_HeapCreateChild(HEAPID_USER, WIFI_P2P_MATCH_HEAP | 0x8000, 0xa4000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WifiP2PMatchWork), WIFI_P2P_MATCH_HEAP);
    MI_CpuFill8(work, 0, sizeof(WifiP2PMatchWork));
    GFL_NetSetWork(work);
    work->myStatus = parent->buffer;
    work->save = parent->save;
    work->gameData = parent->gameData;
    work->battleBoxParty = WifiP2PMatch_CreateBattleBoxParty(work->gameData);
    work->party = GameData_GetParty(work->gameData);
    work->wifiList = GameData_GetWifiList(work->gameData);
    work->trainerData = getTrainerDataBlkAddress(parent->save);
    work->initMode = parent->mode;
    work->result = parent->connectionResult;
    work->friendSelected = 0;
    if (parent->mode == WIFICLUB_MODE_LOGIN) {
        parent->mode = WIFICLUB_MODE_LEAVE;
        WifiP2PMatch_BgmVolumeInit(work, WIFI_P2P_MATCH_BGM_QUIET);
    } else if (parent->mode != WIFICLUB_MODE_LEAVE) {
        WifiP2PMatch_BgmVolumeInit(work, WIFI_P2P_MATCH_BGM_QUIET);
    } else {
        WifiP2PMatch_BgmVolumeInit(work, WIFI_P2P_MATCH_BGM_NORMAL);
    }
    work->endSequence = WIFICLUB_MODE_LEAVE;
    work->preConnect = -1;
    work->parent = parent;
    GFL_BGSystemSetBGEnabledA(15, FALSE);
    GFL_BGSystemSetBGEnabledB(15, FALSE);
    WifiP2PMatch_InitMessages(work);
    work->seq = WIFI_P2P_MATCH_SEQUENCE_INIT;
    WifiP2PMatch_GraphicInit(work);
    if (parent->mode == WIFICLUB_MODE_LEAVE) {
        WifiP2PMatch_InitMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
    }
    if (GFL_NetIsInitialized()) {
        WifiP2PMatchNet_CommandInit(work);
        GFL_NetSetIconScreen(TRUE, WIFI_P2P_MATCH_HEAP);
    }
    return TRUE;
}

// The states by number. The last seven have no function
static WifiP2PMatchSequenceFunction sWifiP2PMatchSequenceFuncs[WIFI_P2P_MATCH_SEQUENCE_MAX] = {
    WifiP2PMatch_StateInit,                      // 0x00
    WifiP2PMatch_StateReconnectKeyWait,          // 0x01
    WifiP2PMatch_StateReconnectYesNoStart,       // 0x02
    WifiP2PMatch_StateReconnectYesNumber,        // 0x03
    WifiP2PMatch_StateConnectStart,              // 0x04
    WifiP2PMatch_StateBGPriority,                // 0x05
    WifiP2PMatch_StateConnectWait,               // 0x06
    WifiP2PMatch_StateUserInfoNotice,            // 0x07
    WifiP2PMatch_StateUserInfoNoticeKeyWait,     // 0x08
    WifiP2PMatch_StateLoginWait,                 // 0x09
    WifiP2PMatch_StateRoomStart,                 // 0x0a
    WifiP2PMatch_StateRoom,                      // 0x0b
    WifiP2PMatch_StateVoiceChatToggleKeyWait,    // 0x0c
    WifiP2PMatch_StateVoiceChatCallWait,         // 0x0d
    WifiP2PMatch_StateVoiceChatInvited,          // 0x0e
    WifiP2PMatch_StateVoiceChatInvitedWait,      // 0x0f
    WifiP2PMatch_StateVoiceChatStart,            // 0x10
    WifiP2PMatch_StateVoiceChatEndYesNoStart,    // 0x11
    WifiP2PMatch_StateVoiceChatEndYesNumber,     // 0x12
    WifiP2PMatch_StateConnectFailed,             // 0x13
    WifiP2PMatch_StateConnectFailedKeyWait,      // 0x14
    WifiP2PMatch_StateConnectError,              // 0x15
    WifiP2PMatch_StateNone16,                    // 0x16
    WifiP2PMatch_StateNone17,                    // 0x17
    WifiP2PMatch_StateNone18,                    // 0x18
    WifiP2PMatch_StateReturnToRoom,              // 0x19
    WifiP2PMatch_StateEnd,                       // 0x1a
    WifiP2PMatch_StateNoFriendKeyWait,           // 0x1b
    WifiP2PMatch_StateRecruitMenuStart,          // 0x1c
    WifiP2PMatch_StateRecruitMenu,               // 0x1d
    WifiP2PMatch_StateRecruitMenuOld,            // 0x1e
    WifiP2PMatch_StateRecruitStopAsk,            // 0x1f
    WifiP2PMatch_StateRecruitStopYesNoStart,     // 0x20
    WifiP2PMatch_StateRecruitStopYesNumber,      // 0x21
    WifiP2PMatch_StateFriendSelect,              // 0x22
    WifiP2PMatch_StateFriendMenuInit,            // 0x23
    WifiP2PMatch_StateRecruitingFriendMenu,      // 0x24
    WifiP2PMatch_StateJoinWait,                  // 0x25
    WifiP2PMatch_StateDummy26,                   // 0x26
    WifiP2PMatch_StateDummy27,                   // 0x27
    WifiP2PMatch_StateFriendConnected,           // 0x28
    WifiP2PMatch_StateNegotiationWait,           // 0x29
    WifiP2PMatch_StateSendPlayerInfo,            // 0x2a
    WifiP2PMatch_StateConnectDataWait,           // 0x2b
    WifiP2PMatch_StateConnectTiming,             // 0x2c
    WifiP2PMatch_StateConnectEnd,                // 0x2d
    WifiP2PMatch_StateFriendDetailInit,          // 0x2e
    WifiP2PMatch_StateFriendDetailWait,          // 0x2f
    WifiP2PMatch_StateFriendDetailEnd,           // 0x30
    WifiP2PMatch_StateExitYesNoInit,             // 0x31
    WifiP2PMatch_StateExitYesNumber,             // 0x32
    WifiP2PMatch_StateDisconnect,                // 0x33
    WifiP2PMatch_StateDisconnectEnd,             // 0x34
    WifiP2PMatch_StateRetryYesNoInit,            // 0x35
    WifiP2PMatch_StateRetryYesNumber,            // 0x36
    WifiP2PMatch_StateVoiceChatChangeYesNoInit,  // 0x37
    WifiP2PMatch_StateVoiceChatChangeYesNumber,  // 0x38
    WifiP2PMatch_StateDisconnectWait,            // 0x39
    WifiP2PMatch_StateDummy3A,                   // 0x3a
    WifiP2PMatch_StateDummy3B,                   // 0x3b
    WifiP2PMatch_StateUserDataSaveStart,         // 0x3c
    WifiP2PMatch_StateJoinTimeout,               // 0x3d
    WifiP2PMatch_StateUserDataSave,              // 0x3e
    WifiP2PMatch_StateVoiceChatCallStart,        // 0x3f
    WifiP2PMatch_StateWaitingFriendMenu,         // 0x40
    WifiP2PMatch_StateConnected,                 // 0x41
    WifiP2PMatch_StatePlayYesNoStart,            // 0x42
    WifiP2PMatch_StatePlayYesNumber,             // 0x43
    WifiP2PMatch_StateGameModeMessage,           // 0x44
    WifiP2PMatch_StateGameModeMenuOpen,          // 0x45
    WifiP2PMatch_StateGameModeMenu,              // 0x46
    WifiP2PMatch_StateGameModeKeyWait,           // 0x47
    WifiP2PMatch_StateSyncSequenceWait,          // 0x48
    WifiP2PMatch_StateSyncSequenceTimingWait,    // 0x49
    WifiP2PMatch_StateCancelReset,               // 0x4a
    WifiP2PMatch_StateAskVoiceChat,              // 0x4b
    WifiP2PMatch_StateAskXtransceiver,           // 0x4c
    WifiP2PMatch_StateAskTrade,                  // 0x4d
    WifiP2PMatch_StateBattleSetupMenuStart,      // 0x4e
    WifiP2PMatch_StateAnswerYesNoStart,          // 0x4f
    WifiP2PMatch_StateAnswerYesNumber,           // 0x50
    WifiP2PMatch_StateStartGame,                 // 0x51
    WifiP2PMatch_StateSendStartGame,             // 0x52
    WifiP2PMatch_StateSendCancelReset,           // 0x53
    WifiP2PMatch_StateBattleSetupMenu,           // 0x54
    WifiP2PMatch_StateBattleModeMenuStart,       // 0x55
    WifiP2PMatch_StateBattleModeMenu,            // 0x56
    WifiP2PMatch_StateBattleRuleMenuStart,       // 0x57
    WifiP2PMatch_StateBattleRuleMenu,            // 0x58
    WifiP2PMatch_StateShooterMenuStart,          // 0x59
    WifiP2PMatch_StateShooterMenu,               // 0x5a
    WifiP2PMatch_StateBattleSetupDecide,         // 0x5b
    WifiP2PMatch_StateRulesShow,                 // 0x5c
    WifiP2PMatch_StateRulesShowWait,             // 0x5d
    WifiP2PMatch_StateBattleOfferShow,           // 0x5e
    WifiP2PMatch_StateUnused5F,                  // 0x5f
    WifiP2PMatch_StateBattleOfferYesNoStart,     // 0x60
    WifiP2PMatch_StateBattleOfferYesNumber,      // 0x61
    WifiP2PMatch_StateBattleOfferCheckParty,     // 0x62
    WifiP2PMatch_StateRegulationFailParty,       // 0x63
    WifiP2PMatch_StatePartySelectStart,          // 0x64
    WifiP2PMatch_StatePartyMenuStart,            // 0x65
    WifiP2PMatch_StatePartyMenu,                 // 0x66
    WifiP2PMatch_StatePartySend,                 // 0x67
    WifiP2PMatch_StatePartySendWait,             // 0x68
    WifiP2PMatch_StateBattleStartWait,           // 0x69
    WifiP2PMatch_StateBattleStart,               // 0x6a
    WifiP2PMatch_StatePartyMenuFailParty,        // 0x6b
    WifiP2PMatch_StatePartyMenuFailBattleBox,    // 0x6c
    WifiP2PMatch_StatePartyMenuFailEnd,          // 0x6d
    WifiP2PMatch_StatePlayAgainAsk,              // 0x6e
    WifiP2PMatch_StatePlayAgainYesNoStart,       // 0x6f
    WifiP2PMatch_StatePlayAgainYesNumber,        // 0x70
    WifiP2PMatch_StateMessageKeyWaitToRoom,      // 0x71
    WifiP2PMatch_StateBackToRoom,                // 0x72
    WifiP2PMatch_StateGameStart,                 // 0x73
    WifiP2PMatch_StateGameStartFailKeyWait,      // 0x74
    WifiP2PMatch_StateBattleRecruitStart,        // 0x75
    WifiP2PMatch_StateJoinFriend,                // 0x76
    WifiP2PMatch_StateRegulationFailBattleBox,   // 0x77
    WifiP2PMatch_StateRegulationFailEnd,         // 0x78
    WifiP2PMatch_StateReturnFromGame,            // 0x79
    WifiP2PMatch_StateBattleOfferMessageWait,    // 0x7a
    WifiP2PMatch_StateBattleOfferKeyWait,        // 0x7b
    WifiP2PMatch_StateBattleOfferYesNoGo,        // 0x7c
    WifiP2PMatch_StateVoiceChatDiffMessage,      // 0x7d
    WifiP2PMatch_StateVoiceChatDiffYesNoStart,   // 0x7e
    WifiP2PMatch_StateVoiceChatDiffYesNumber,    // 0x7f
    WifiP2PMatch_StateVoiceChatSend,             // 0x80
    WifiP2PMatch_StateRegulationSend,            // 0x81
    WifiP2PMatch_StateRegulationSendEnd,         // 0x82
    WifiP2PMatch_StateRecruitMenuMessage,        // 0x83
    WifiP2PMatch_StateRefusedMessage,            // 0x84
    WifiP2PMatch_StateSendRefusedMessage,        // 0x85
    WifiP2PMatch_StateVoiceChatDiffNumber,       // 0x86
    WifiP2PMatch_StateSendConnectData,           // 0x87
    WifiP2PMatch_StateCallWait,                  // 0x88
    WifiP2PMatch_StateCallCancelYesNumber,       // 0x89
    WifiP2PMatch_StateSendSequenceTiming,        // 0x8a
    WifiP2PMatch_StateSendSequence,              // 0x8b
    WifiP2PMatch_StatePlayAgainKeyWait,          // 0x8c
    WifiP2PMatch_StateGoDisconnect,              // 0x8d
    WifiP2PMatch_StateDisconnectStart,           // 0x8e
    WifiP2PMatch_StateDeclinedWait,              // 0x8f
    WifiP2PMatch_StateDeclined,                  // 0x90
    WifiP2PMatch_StateCutConnection,             // 0x91
    WifiP2PMatch_StateVoiceChatEndSend,          // 0x92
    WifiP2PMatch_StateVoiceChatEndTiming,        // 0x93
    WifiP2PMatch_StateVoiceChatEndedMessage,     // 0x94
    WifiP2PMatch_StateVoiceChat,                 // 0x95
    WifiP2PMatch_StateTradeRefusedKeyWait,       // 0x96
    WifiP2PMatch_StateUnableMessage,             // 0x97
    WifiP2PMatch_StatePartySendTiming,           // 0x98
    WifiP2PMatch_StateCancelMessage,             // 0x99
    WifiP2PMatch_StateVoiceChatStopWait,         // 0x9a
    WifiP2PMatch_StateTalkEndTiming,             // 0x9b
    WifiP2PMatch_StateTalkEndTimingWait,         // 0x9c
    WifiP2PMatch_StateRegulationFailKeyWait,     // 0x9d
    WifiP2PMatch_StateRoomMessage,               // 0x9e
    WifiP2PMatch_StateVoiceChatDisconnectTiming, // 0x9f
    WifiP2PMatch_StateCameraNoticeYesNoStart,    // 0xa0
    WifiP2PMatch_StateCameraNoticeYesNumber,     // 0xa1
    WifiP2PMatch_StateConnectFriendYesNoStart,   // 0xa2
    WifiP2PMatch_StateConnectFriendYesNumber,    // 0xa3
    WifiP2PMatch_StateNoCameraYesNoStart,        // 0xa4
    WifiP2PMatch_StateNoCameraYesNumber,         // 0xa5
    WifiP2PMatch_StateAnswerNoCameraYesNoStart,  // 0xa6
    WifiP2PMatch_StateAnswerNoCameraYesNumber,   // 0xa7
    WifiP2PMatch_StateDeclineReset,              // 0xa8
    WifiP2PMatch_StateDeclineMessage,            // 0xa9
    WifiP2PMatch_StateReturnYesNoStart,          // 0xaa
    WifiP2PMatch_StateReturnYesNumber,           // 0xab
    WifiP2PMatch_StateReturnTimingWait,          // 0xac
    WifiP2PMatch_StateRecruitStart,              // 0xad
};

static BOOL WifiP2PMatch_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    WifiP2PMatchWork *work = data;
    WifiP2PMatchSequenceFunction func;
    u8 letter;
    u8 shadow;
    u8 background;

    if (GFL_NetIsInitialized()) {
        switch (DWCWrapperCommon_CheckError(1, 1)) {
        case DWC_WRAPPER_RESULT_TIMEOUT:
            // The partner was lost: back to the room
            WifiP2PMatch_ClosePartyMenu(work);
            WifiP2PMatch_FreeWindows(work);
            GflNet_SetAutoExit(0);
            GFL_NetSetDisconnectError(FALSE);
            WifiP2PMatch_ChangeMyStatus(work, WIFI_P2P_MATCH_STATUS_WAIT, WIFI_P2P_MATCH_GAME_MODE_WAIT);
            work->friendSelected = 0;
            work->timer = 20;
            work->seq = WIFI_P2P_MATCH_SEQUENCE_DISCONNECT_WAIT;
            return FALSE;
        case DWC_WRAPPER_RESULT_FAILED:
            Wipe_SetScreenCovered(0, 0);
            Wipe_SetScreenCovered(1, 0);
            work->endSequence = WIFICLUB_MODE_LOGIN;
            return TRUE;
        }
    }
    if (!GFL_NetErrorCheck()) {
        func = sWifiP2PMatchSequenceFuncs[work->seq];
        if (func != NULL) {
            *state = func(work, *state);
            if (*state == WIFI_P2P_MATCH_PROC_END) {
                GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, WIFI_P2P_MATCH_HEAP);
                return TRUE;
            }
        }
    }
    if (work->cellActorUnit != NULL) {
        CellActorSystem_Draw();
    }
    if (work->printQueue != NULL) {
        GFL_TextRndGetGlobalColors(&letter, &shadow, &background);
        GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
        GFL_TCBExManagerUpdate(work->tcbManager);
        GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);
        PrintQueue_Main(work->printQueue);
    }
    if (work->listPrintQueue != NULL) {
        PrintQueue_Main(work->listPrintQueue);
    }
    WifiP2PMatch_BgmVolumeFadeMain(work);
    return FALSE;
}

static BOOL WifiP2PMatch_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiP2PMatchWork *work = data;
    WifiClubData *parent = param;

    if (!WifiP2PMatch_BgmVolumeFadeMain(work)) {
        return FALSE;
    }
    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    if (GFL_NetIsInitialized()) {
        WifiP2PMatchNet_CommandExit(work);
    }
    parent->connectionResult = work->result;
    if (work->regulation != NULL) {
        Regulation_Copy(work->regulation, parent->regulation);
        GFL_HeapFree(work->regulation);
        work->regulation = NULL;
    }
    WifiP2PMatch_ClosePartyMenu(work);
    WifiP2PMatch_GraphicExit(work);
    parent->friendIndex = work->friendNumber;
    parent->mode = work->endSequence;
    if (GFL_NetIsInitialized()) {
        parent->friendListIndex = DWCWrapper_GetFriendIndex();
    }
    WifiP2PMatch_FreeBattleBoxParty(work->battleBoxParty);
    WifiP2PMatch_ExitMessages(work);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(WIFI_P2P_MATCH_HEAP);
    return TRUE;
}

const GameProcFunctions WIFICLUB_PROC_FUNCTIONS = {
    WifiP2PMatch_ProcInit,
    WifiP2PMatch_ProcMain,
    WifiP2PMatch_ProcExit,
};
