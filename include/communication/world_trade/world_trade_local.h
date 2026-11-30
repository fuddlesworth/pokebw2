#ifndef POKEBW2_COMMUNICATION_WORLD_TRADE_WORLD_TRADE_LOCAL_H
#define POKEBW2_COMMUNICATION_WORLD_TRADE_WORLD_TRADE_LOCAL_H

#include "types.h"
#include "communication/world_trade/world_trade.h"
#include "dpw/dpw_tr.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "struct_decls.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "wifi/device/device_nhttp_wrapper.h"

// WorldTrade_TouchSwMain results, after its selection animation ends.
enum {
    WT_YESNO_WAIT = 0,
    WT_YESNO_YES = 1,
    WT_YESNO_COUNT = 2,
};

// Gender choices returned by the input window, before conversion to the search wire value.
enum {
    WT_INPUT_SEX_MALE = 0,
    WT_INPUT_SEX_FEMALE = 1,
    WT_INPUT_SEX_ANY = 2,
};

// Search wire genders; SEARCH_GENDER_ANY is the third choice, including genderless species.
enum {
    WT_SEARCH_GENDER_MALE = 1,
    WT_SEARCH_GENDER_FEMALE = 2,
};

// Posted Pokemon genders: PKM_PARAM_SEX plus one; 3 here is genderless, unlike a search.
enum {
    WT_POKEMON_SEX_MALE = 1,
    WT_POKEMON_SEX_FEMALE = 2,
    WT_POKEMON_SEX_GENDERLESS = 3,
};

// How WorldTrade_ClearWindow transfers its cleared screen.
enum {
    WT_WINDOW_TRANSFER_NOW = 0,
    WT_WINDOW_TRANSFER_QUEUED = 1,
};

// Alignment accepted by WorldTrade_SystemPrint and WorldTrade_TouchPrint.
enum {
    WT_TEXT_ALIGN_LEFT = 0,
    WT_TEXT_ALIGN_CENTER = 1,
    WT_TEXT_ALIGN_RIGHT = 2,
};

// The box page of the party.
#define BOX_TRAY_PARTY 0xff

// No previous menu cursor position.
#define WT_LISTPOS_NONE 0xffff

// The Global Trade Station's work and the functions its files share. The header's name is a guess, as are the
// names of the sequences, screens, fields and functions, except task_resource and task_work, which the overlay's
// asserts print. The ROM names eight of the files; worldtrade_title.c, worldtrade_mypoke.c, worldtrade_partner.c and
// worldtrade_upload.c are guessed names for the screens of the same names

// What the proc's main function does
enum {
    WT_SEQUENCE_INIT,
    WT_SEQUENCE_FADEIN,
    WT_SEQUENCE_MAIN,
    WT_SEQUENCE_FADEOUT,
    WT_SEQUENCE_OUT,
    WT_SEQUENCE_END,
};

// The screens, each with an init, main and end function
enum {
    WORLD_TRADE_ENTER,
    WORLD_TRADE_TITLE,
    WORLD_TRADE_MY_POKEMON,
    WORLD_TRADE_PARTNER,
    WORLD_TRADE_SEARCH,
    WORLD_TRADE_MY_BOX,
    WORLD_TRADE_DEPOSIT,
    WORLD_TRADE_UPLOAD,
    WORLD_TRADE_STATUS,
    WORLD_TRADE_DEMO,
};

// The modes a screen is started with (WorldTrade_SubProcessChange's mode), one numbering that all the screens share:
// what the screen is to do, or which screen it was reached from
// 14 and 18 are unused
enum {
    // The box, to pick the Pokémon to deposit or to offer for one found
    WT_MODE_DEPOSIT_SELECT = 5,
    WT_MODE_EXCHANGE_SELECT,
    // The upload screen's, which the trade demo is also started with
    WT_MODE_UPLOAD,
    WT_MODE_DOWNLOAD,
    WT_MODE_EXCHANGE,
    WT_MODE_DOWNLOAD_EX,
    WT_MODE_SERVER_CHECK,
    // Saves the Pokémon that evolved by the trade
    WT_MODE_POKEMON_EVO_SAVE,
    WT_MODE_SEARCH_FROM_TITLE,
    WT_MODE_SEARCH_PARTNER_RETURN = 15,
    WT_MODE_PARTNER_FROM_SEARCH,
    WT_MODE_PARTNER_FROM_PARTNER,
    // The connection screen's
    WT_MODE_LOGIN = 0x13,
    WT_MODE_LOGOUT,
    // Logging in again after an error
    WT_MODE_RELOGIN,
};

// The cell actor resources: the main screen's, the lower screen's, the player's and the main screen's second set
enum {
    WT_CELL_ACTOR_RESOURCE_MAIN,
    WT_CELL_ACTOR_RESOURCE_SUB,
    WT_CELL_ACTOR_RESOURCE_HERO,
    WT_CELL_ACTOR_RESOURCE_MAIN2,
    WT_CELL_ACTOR_RESOURCE_SETS,
};

enum {
    WT_CELL_ACTOR_RESOURCE_CHAR,
    WT_CELL_ACTOR_RESOURCE_PLTT,
    WT_CELL_ACTOR_RESOURCE_CELL,
    WT_CELL_ACTOR_RESOURCE_KINDS,
};

// A window whose text worldtrade_adapter.c prints through the print queue
typedef struct {
    PrintWindow printWindow;
    BOOL active;
} WorldTradePrintEntry;

// worldtrade_adapter.c's text printing: the font, the print queue and the message stream
typedef struct {
    Font *font;
    TCBExManager *tcbManager;
    TrainerDataSave *config;
    PrintQueue *printQueue;
    PrintStream *stream;
    BmpWindow *streamWindow;
    WorldTradePrintEntry entries[24];
    KeyCursor *keyCursor;
} WorldTradePrint;

// A Pokémon icon of the box screen, whose characters and palette worldtrade_box.c uploads at the next VBlank
typedef struct {
    u32 charOffset;
    u32 palette;
    CellActor *icon;
    u8 chars[0x200];
} WorldTradePokemonBuf;

// The boxes and the party have 30 slots a page
#define BOX_POKEMON_NUMBER 30
// How many Pokémon a search returns
#define SEARCH_POKEMON_MAX 7

// A search's gender that takes either
#define SEARCH_GENDER_ANY 3

// How many levels a search can ask for
#define SEARCH_LEVEL_SELECT_NUMBER 11

// Which table of levels a wanted level is from
#define LEVEL_PRINT_TABLE_DEPOSIT 0
#define LEVEL_PRINT_TABLE_SEARCH 1

typedef struct {
    int boxNumber;
    int pos;
} WorldTradeEvoPokemonInfo;

// The check of the trainer's name for bad words, which replaces a bad name
typedef struct {
    u16 name[12];
    const u16 *words;
    char result[4];
    int badWordCount;
    u16 heapId;
} WorldTradeNameCheck;

// The deposit and search screens' work
typedef struct {
    ListMenuOption *pokename;
    u16 headwordPosition;
    u16 headwordListPosition;
    u16 namePosition;
    u16 nameListPosition;
    int sexPosition;
    int levelPosition;
    // Whether each species is of the regional Pokédex
    u8 *sinnohTable;
    // The species in the order of their names
    u16 *nameSortTable;
    int nameSortNumber;
    // The gender ratio of the Pokémon chosen
    int sexSelection;
    int cursorSide;
    int leftCursorPosition;
    int rightCursorPosition;
} WorldTradeDepositWork;

// The cursor of each list of the name input, kept between the deposit and search screens
typedef struct {
    u16 headList;
    u16 headPosition;
    u16 nameList[10];
    u16 namePosition[10];
} WorldTradeSelectListPosition;

typedef struct WorldTradeInputWork WorldTradeInputWork;

// What worldtrade_input.c's input asks for; the modes from INPUT_MODE_HEADWORD_1 on are its own steps
enum {
    INPUT_MODE_POKEMON_NAME,
    INPUT_MODE_SEX,
    INPUT_MODE_LEVEL,
    INPUT_MODE_NATION,
    INPUT_MODE_HEADWORD_1,
    INPUT_MODE_HEADWORD_2,
    INPUT_MODE_NATION_HEAD1,
    INPUT_MODE_NATION_HEAD2,
};

// The screen that uses the input
enum {
    INPUT_SITUATION_DEPOSIT,
    INPUT_SITUATION_SEARCH,
};

// worldtrade_adapter.c's numbers, printed with a font of digits
typedef struct WorldTradeNumberFont WorldTradeNumberFont;

// What worldtrade_input.c's input draws with
typedef struct {
    BmpWindow **menuWindow;
    BmpWindow **backWindow;
    CellActor *cursorActor;
    CellActor *arrowActor[2];
    // Only for the search screen
    CellActor *searchCursorActor;
    MessageData *messageManager;
    MessageData *monsNameManager;
    MessageData *countryNameManager;
    PokemonDexSave *dex;
    u8 *sinnohTable;
    TrainerDataSave *config;
} WorldTradeInputHeader;

typedef struct WorldTradeWork WorldTradeWork;

typedef void (*WorldTradeVBlankFunction)(WorldTradeWork *work);

struct WorldTradeWork {
    WorldTradeParam *param;
    u8 unk4[0xc];
    int subProcess;
    int subNextProcess;
    // The screen that a screen started from the title returns to
    int subReturnProcess;
    int oldSubProcess;
    int subProcessMode;
    // The message that the save after a server check ends with
    int errorMesNumber;
    int subprocessSequence;
    int subprocessNextSequence;
    // Set once the player has seen the title's opening walk
    u16 openingFlag;
    // Set while the player has a Pokémon deposited on the server
    u16 depositFlag;
    u16 padding34;
    // Counts down the frames before the server may be checked again
    u16 serverWaitTime;
    // The server's or the library's error, which the error screens show
    int connectErrorNumber;
    u8 padding3C[0x7c];
    // Set while the status screen or the trade demo runs, which takes the cell actors
    int subprocFlag;
    // The cursor of the list being shown, to play a sound when it moves
    u16 listpos;
    u16 paddingBE;
    u16 titleCursorPosition;
    u16 paddingC2;
    u16 boxTrayNumber;
    u16 boxCursorPosition;
    // How many boxes the player has
    u32 boxCount;
    // The Pokémon chosen to deposit or offer
    BoxPkm *depositPkm;
    // How many Pokémon a search found
    int searchResult;
    // Which of them was chosen
    int touchTrainerPosition;
    // The trade partner, made up for the trade demo
    PlayerInfo *partnerStatus;
    // Where the traded Pokémon goes, for its evolution: a box and slot, or 0xff and a party slot
    WorldTradeEvoPokemonInfo evoPokemonInfo;
    Dpw_Tr_Data uploadPokemonData;
    Dpw_Tr_Data downloadPokemonData[SEARCH_POKEMON_MAX];
    Dpw_Tr_Data exchangePokemonData;
    Dpw_Tr_PokemonDataSimple post;
    Dpw_Tr_PokemonSearchData want;
    Dpw_Tr_PokemonSearchData search;
    // The last search, which can't be made again
    Dpw_Tr_PokemonSearchData searchBackup;
    u8 paddingB62[0x2];
    int searchBackupCountryCode;
    WordSet *wordSet;
    MessageData *messageManager;
    MessageData *monsNameManager;
    MessageData *lobbyMessageManager;
    MessageData *systemMessageManager;
    MessageData *countryNameManager;
    StringBuf *boxTrayNameString;
    // "Quit"
    StringBuf *endString;
    StringBuf *talkString;
    StringBuf *titleString;
    StringBuf *infoString[10];
    u8 paddingBB8[0x8];
    CellActorUnit *cellActorUnit;
    u32 cellActorResource[WT_CELL_ACTOR_RESOURCE_SETS][WT_CELL_ACTOR_RESOURCE_KINDS];
    CellActor *cursorActor;
    CellActor *subCursorActor;
    // The finger that points at the Quit button
    CellActor *fingerActor;
    CellActor *pokemonIconActor[BOX_POKEMON_NUMBER];
    CellActor *itemIconActor[BOX_POKEMON_NUMBER];
    CellActor *cballActor[6];
    // The Pokémon's picture on the main screen
    CellActor *pokemonActor;
    CellActor *subActor[8];
    // The arrows by the box name
    CellActor *boxArrowActor[2];
    // The cursor on the trade partner of the lower screen
    CellActor *partnerCursorActor;
    // The icon that says to look at the lower screen
    CellActor *promptDsActor;
    // How far the screens slide, between the search and partner screens
    int drawOffset;
    BmpWindow *messageWindow;
    u8 paddingD44[0x4];
    // The title of the screen, on the main screen's top
    BmpWindow *titleWindow;
    BmpWindow *subWindow;
    BmpWindow *menuWindow[16];
    BmpWindow *infoWindow[16];
    BmpWindow *talkWindow;
    // "Back"
    BmpWindow *backWindow;
    // The search's country, its label and its value
    BmpWindow *countryWindow[2];
    // Explains the screen on the lower screen
    BmpWindow *explainWindow;
    // worldtrade_input.c's input of a search or of the wanted Pokémon
    WorldTradeInputWork *inputWork;
    ListMenuOption *menuList;
    u8 paddingDEC[0x8];
    BmpMenuList *bmpListWork;
    WaitIcon *timeWaitWork;
    int wait;
    // The deposit and search screens' work
    WorldTradeDepositWork *dw;
    void *taskResource;
    void *task_work;
    // worldtrade_upload.c's steps after the two halves of a save, and after the name check
    u16 saveNextSequence1st;
    u16 saveNextSequence2nd;
    int nameCheckNextSequence;
    // The task that walks the player in or out of the lower screen's trade room
    TCB *demoTask;
    // Set once the player's walk ends
    u16 demoEnd;
    u16 subLcdTouchOK;
    // The characters and palettes of the people a search found, one per trainer type
    void *fieldObjCharacterBuf[16];
    NNSG2dCharacterData *fieldObjCharacterData[16];
    void *fieldObjPaletteBuf;
    NNSG2dPaletteData *fieldObjPaletteData;
    // A copy of the Pokémon the player trades away, which an evolution by trade checks
    PartyPkm *sentPokemon;
    // The Pokémon of the trade demo
    PartyPkm *demoPokemon;
    // The box page's Pokémon, as the server describes them
    Dpw_Tr_PokemonDataSimple *boxWork;
    u16 boxPokemonNumber;
    u16 boxSearchFlag;
    u32 subOutFlag;
    WorldTradePokemonBuf *boxIcon;
    // Called once at the next VBlank
    WorldTradeVBlankFunction vfunc;
    // Called at every VBlank
    WorldTradeVBlankFunction vfunc2;
    // The first y of each person on the lower screen
    s16 subActorY[10][2];
    WorldTradeSelectListPosition selectListPosition;
    // The player's profile on the server, and the server's answer
    Dpw_Common_Profile dcProfile;
    Dpw_Common_ProfileResult dcProfileResult;
    int countryCode;
    // The steps and frames of a server error's message
    s16 localSequence;
    s16 localWait;
    // Frames spent waiting for the server
    s32 timeoutCount;
    TCB *vblankTask;
    TCBManager *tcbManager;
    // The player's walk's work
    void *heroDemoWork;
    void *tcbBuffer;
    WorldTradePrint print;
    // The parameter of the proc that a screen runs, the trade demo or the evolution demo
    void *subProcParam;
    // The server's check of the Pokémon to send, through nhttp_rap.c: the request, its result and the signature
    // that the upload or the trade sends with the Pokémon
    NHttpRap *evilCheck;
    u8 evilCheckStatus;
    u32 evilCheckResult;
    u8 evilCheckSign[0x80];
    // The Wi-Fi login proc's work
    u8 wifiLoginBuffer[0x174];
    // Set once the lower screen's BGs are set up, and while a screen keeps them for the next one
    int subLcdBgInit;
    int subLcdBgKeep;
    int searchResultDelay;
    // The step of the login, which the Wi-Fi login proc calls back for
    int loginSequence;
    GameProcManager *procManager;
    BOOL procResult;
    // Set when the traded Pokémon may evolve
    int checkEvolution;
    // Set when the partner screen comes back for another partner, which keeps the lower screen's windows
    int partnerChange;
    WorldTradeNameCheck nameCheck;
    // How many times the server's check was made again, after the name was replaced
    int evilCheckRetry;
};

// worldtrade.c
void WorldTrade_TouchWindowYesNoMake(WorldTradeWork *work, int y, int cgx, int palette, u8 passive);
void WorldTrade_TouchWindowYesNoMakeEx(WorldTradeWork *work, int y, int cgx, int palette, int frame, u8 passive);
void WorldTrade_TouchWindowYesNoDel(WorldTradeWork *work);
u32 WorldTrade_TouchSwMain(WorldTradeWork *work);
void WorldTrade_SelectBoxInit(WorldTradeWork *work, u8 frame, int count, int y);
int WorldTrade_SelectBoxMain(WorldTradeWork *work);
void WorldTrade_SelectBoxEnd(WorldTradeWork *work);
void WorldTrade_SetNextSequence(WorldTradeWork *work, int toSequence, int nextSequence);
void WorldTrade_ActorPosition(CellActor *actor, int x, int y);
void WorldTrade_SubProcessChange(WorldTradeWork *work, int subProcess, int mode);
void WorldTrade_SubProcessUpdate(WorldTradeWork *work);
int WorldTrade_GetTalkSpeed(WorldTradeWork *work);
void WorldTrade_BoxPokemonNumberGetStart(WorldTradeWork *work);
void WorldTrade_TimeIconAdd(WorldTradeWork *work);
void WorldTrade_TimeIconDel(WorldTradeWork *work);
void WorldTrade_CellActor_PositionChange(CellActor *actor, int x, int y);
void WorldTrade_SetPassiveKeepBG2(BOOL main);
void WorldTrade_ClearPassive(void);
void WorldTrade_InitGraphics(WorldTradeWork *work);
void WorldTrade_ExitGraphics(WorldTradeWork *work);
void WorldTrade_ShowFatalError(WorldTradeWork *work);

// worldtrade_box.c
int WorldTrade_Box_Init(WorldTradeWork *work, int seq);
int WorldTrade_Box_Main(WorldTradeWork *work, int seq);
int WorldTrade_Box_End(WorldTradeWork *work, int seq);
BOOL WorldTrade_GetPPorPPP(int tray);
BoxPkm *WorldTrade_GetPokemonPtr(PokemonParty *party, BoxSaveAccessor *box, int tray, int pos);
int WorldTrade_GetBoxPokemonNumber(PokemonParty *party, BoxSaveAccessor *box, int tray);
BOOL WorldTrade_PokemonMailCheck(PartyPkm *pkm);

// worldtrade_demo.c
int WorldTrade_Demo_Init(WorldTradeWork *work, int seq);
int WorldTrade_Demo_Main(WorldTradeWork *work, int seq);
int WorldTrade_Demo_End(WorldTradeWork *work, int seq);
PlayerInfo *WorldTrade_MakePartnerStatus(Dpw_Tr_Data *dtd);

// worldtrade_deposit.c
int WorldTrade_Deposit_Init(WorldTradeWork *work, int seq);
int WorldTrade_Deposit_Main(WorldTradeWork *work, int seq);
int WorldTrade_Deposit_End(WorldTradeWork *work, int seq);
BOOL WorldTrade_SexSelectionCheck(Dpw_Tr_PokemonSearchData *dtps, int sexSelection);
void WorldTrade_PokemonNamePrint(BmpWindow *win, MessageData *nameManager, int monsno, int flag, int y, u16 color,
                                 WorldTradePrint *print);
void WorldTrade_PokemonNamePrintNoPut(BmpWindow *win, MessageData *nameManager, int monsno, int y, u16 color,
                                      WorldTradePrint *print);
void WorldTrade_CountryPrint(BmpWindow *win, MessageData *nameManager, MessageData *messageManager, int countryCode,
                             int flag, int y, u16 color, WorldTradePrint *print);
void WorldTrade_SexPrint(BmpWindow *win, MessageData *messageManager, int sex, int flag, int y, int printFlag,
                         u16 color, WorldTradePrint *print);
void WorldTrade_SexPrintNoPut(BmpWindow *win, MessageData *messageManager, int sex, int flag, int x, int y, u16 color,
                              WorldTradePrint *print);
void WorldTrade_WantLevelPrint(BmpWindow *win, MessageData *messageManager, int level, int flag, int y, u16 color,
                               int tableSelect, WorldTradePrint *print);
void WorldTrade_WantLevelPrint_XY(BmpWindow *win, MessageData *messageManager, int level, int flag, int x, int y,
                                  u16 color, int tableSelect, WorldTradePrint *print);
void WorldTrade_PokemonWantPrint(MessageData *messageManager, MessageData *monsNameManager, WordSet *wordSet,
                                 BmpWindow **win, int monsno, int sex, int level, WorldTradePrint *print);
void WorldTrade_MyPokemonWantPrint(MessageData *messageManager, MessageData *monsNameManager, WordSet *wordSet,
                                   BmpWindow **win, int monsno, int sex, int level, WorldTradePrint *print);
void WorldTrade_PokemonInfoPrint(MessageData *messageManager, WordSet *wordSet, BmpWindow **win, BoxPkm *pkm,
                                 Dpw_Tr_PokemonDataSimple *post, WorldTradePrint *print);
u16 *WorldTrade_PokedexSortDataGet(int heapId, int idx, int *num);
void WorldTrade_HeadwordRangeGet(int select, int *start, int *end);
u8 *WorldTrade_SinnohPokedexDataGet(int heapId);
void WorldTrade_PostPokemonBaseDataMake(Dpw_Tr_Data *dtd, WorldTradeWork *work);
BmpMenuList *WorldTrade_PokemonNameListMake(WorldTradeWork *work, ListMenuOption **menuList, BmpWindow *win,
                                            MessageData *messageManager, MessageData *monsNameManager,
                                            WorldTradeDepositWork *dw, PokemonDexSave *dex);
int WorldTrade_LevelListAdd(ListMenuOption **menuList, MessageData *messageManager, int tableSelect);
void WorldTrade_LevelMinMaxSet(Dpw_Tr_PokemonSearchData *dtps, int index, int tableSelect);
int WorldTrade_LevelTermGet(int min, int max, int tableSelect);
void WorldTrade_CountryCodeSet(WorldTradeWork *work, int countryCode);
int WorldTrade_NationSortListNumberGet(int start, int *number);
int WorldTrade_NationSortListMake(ListMenuOption **menuList, MessageData *countryNameManager, int start);
void WorldTrade_SelectListPositionInit(WorldTradeSelectListPosition *slp);
void WorldTrade_SelectNameListBackup(WorldTradeSelectListPosition *slp, int head, int list, int pos);
// The number of countries in the list
extern const u32 WorldTrade_CountryListNumber;
extern const u32 WorldTrade_SexStringTable[];

// worldtrade_enter.c
int WorldTrade_Enter_Init(WorldTradeWork *work, int seq);
int WorldTrade_Enter_Main(WorldTradeWork *work, int seq);
int WorldTrade_Enter_End(WorldTradeWork *work, int seq);
void Enter_MessagePrint(WorldTradeWork *work, MessageData *messageManager, int messageNumber, int wait, u16 data);
void Enter_MessagePrintNoStream(WorldTradeWork *work, MessageData *messageManager, int messageNumber, int wait,
                                u16 data);
// Print a string at x, or centered for flag 1 or right-aligned for flag 2
void WorldTrade_SystemPrint(BmpWindow *win, StringBuf *str, int x, int y, int flag, u16 color, WorldTradePrint *print);
void WorldTrade_TouchPrint(BmpWindow *win, StringBuf *str, int x, int y, int flag, u16 color, WorldTradePrint *print);
void WorldTrade_ExplainPrint(BmpWindow *win, MessageData *messageManager, int no, WorldTradePrint *print);
void WorldTrade_WifiIconAdd(WorldTradeWork *work);

// worldtrade_input.c
WorldTradeInputWork *WorldTrade_Input_Init(WorldTradeInputHeader *header, int frame, int situation);
void WorldTrade_Input_Start(WorldTradeInputWork *work, int type);
void WorldTrade_Input_Exit(WorldTradeInputWork *work);
// The value chosen, or -1 while the input runs or -2 when it was cancelled
u32 WorldTrade_Input_Main(WorldTradeInputWork *work);

// worldtrade_mypoke.c
int WorldTrade_MyPokemon_Init(WorldTradeWork *work, int seq);
int WorldTrade_MyPokemon_Main(WorldTradeWork *work, int seq);
int WorldTrade_MyPokemon_End(WorldTradeWork *work, int seq);
// Prints a Pokémon's nickname, gender, species, level and item into seven windows
void WorldTrade_MyPokemonInfoPrint(MessageData *messageManager, MessageData *monsNameManager, WordSet *wordSet,
                                   BmpWindow **win, BoxPkm *pkm, Dpw_Tr_PokemonDataSimple *post,
                                   WorldTradePrint *print);
// Prints the Pokémon's owner and its original trainer
void WorldTrade_PokemonInfoPrint2(MessageData *messageManager, BmpWindow **win, u16 *name, PartyPkm *pkm,
                                  BmpWindow **oyaWindow, WorldTradePrint *print);
// Uploads the Pokémon's front sprite to the main screen's OBJ characters
void WorldTrade_TransPokemonGraphic(PartyPkm *pkm);

// worldtrade_partner.c
int WorldTrade_Partner_Init(WorldTradeWork *work, int seq);
int WorldTrade_Partner_Main(WorldTradeWork *work, int seq);
int WorldTrade_Partner_End(WorldTradeWork *work, int seq);

// worldtrade_search.c
int WorldTrade_Search_Init(WorldTradeWork *work, int seq);
int WorldTrade_Search_Main(WorldTradeWork *work, int seq);
int WorldTrade_Search_End(WorldTradeWork *work, int seq);

// worldtrade_status.c
int WorldTrade_Status_Init(WorldTradeWork *work, int seq);
int WorldTrade_Status_Main(WorldTradeWork *work, int seq);
int WorldTrade_Status_End(WorldTradeWork *work, int seq);

// worldtrade_sublcd.c
void WorldTrade_SubLcdActorAdd(WorldTradeWork *work);
// Walks the player into the trade room, or out of it
void WorldTrade_HeroDemo(WorldTradeWork *work);
void WorldTrade_ReturnHeroDemo(WorldTradeWork *work);
// The person of the lower screen that is touched, of the first count, or -1
int WorldTrade_SubLcdObjHitCheck(int count);
// Shows the first count people of the lower screen as the trainers a search found, appearing when appear is set
void WorldTrade_SubLcdMatchObjAppear(WorldTradeWork *work, int count, int appear);
// Hides the people of the lower screen that a search found
void WorldTrade_SubLcdMatchObjHide(WorldTradeWork *work);
void WorldTrade_FreeFieldObjData(WorldTradeWork *work);
// Puts the partner cursor on a person of the lower screen, offset by y
void WorldTrade_SetPartnerCursorPosition(WorldTradeWork *work, int index, int offsetY);
// Puts the people back where they stand, or 32 pixels lower
void WorldTrade_SetPartnerExchangePosition(WorldTradeWork *work);
void WorldTrade_SetPartnerExchangePositionIsReturns(WorldTradeWork *work);

// worldtrade_title.c
int WorldTrade_Title_Init(WorldTradeWork *work, int seq);
int WorldTrade_Title_Main(WorldTradeWork *work, int seq);
int WorldTrade_Title_End(WorldTradeWork *work, int seq);
// Sets up the lower screen's BGs, the trade room, with the room's BG moved down by bg1YOffset
void WorldTrade_SubLcdBgInit(WorldTradeWork *work, int bg1YOffset, BOOL bg2NoClear);
void WorldTrade_SubLcdBgExit(WorldTradeWork *work);
void WorldTrade_SubLcdBgGraphicSet(WorldTradeWork *work);
void WorldTrade_SubLcdWindowGraphicSet(WorldTradeWork *work);
// Shows a text that explains the screen on the lower screen
void WorldTrade_SubLcdExplainPut(WorldTradeWork *work, int explain);

// worldtrade_upload.c
int WorldTrade_Upload_Init(WorldTradeWork *work, int seq);
int WorldTrade_Upload_Main(WorldTradeWork *work, int seq);
int WorldTrade_Upload_End(WorldTradeWork *work, int seq);

// worldtrade_adapter.c
void WorldTrade_SetBoxPkmNickname(WordSet *wordSet, u32 index, BoxPkm *pkm);
PartyPkm *WorldTrade_AllocPartyPkm(HeapID heapId);
void WorldTrade_CopyPartyPkm(PartyPkm *src, PartyPkm *dest);
// Clears a window from the screen, now or at the next VBlank
void WorldTrade_ClearWindow(BmpWindow *win, int mode);
// A message with the word set's words put in
StringBuf *WorldTrade_ExpandMessage(WordSet *wordSet, MessageData *messageData, u32 messageNumber, HeapID heapId);
void WorldTrade_BoxPkmToPartyPkm(BoxPkm *pkm, PartyPkm *dest);
BoxPkm *WorldTrade_GetBoxPkm(PartyPkm *pkm);
// The width of a string in the print's font
int WorldTrade_GetStringWidth(WorldTradePrint *print, u8 font, StringBuf *str, int spacing);
void WorldTrade_PrintInit(WorldTradePrint *print, TrainerDataSave *config);
void WorldTrade_PrintExit(WorldTradePrint *print);
void WorldTrade_PrintMain(WorldTradePrint *print);
// Whether the message stream still prints
BOOL WorldTrade_PrintIsBusy(WorldTradePrint *print);
void WorldTrade_Print(BmpWindow *win, u8 font, StringBuf *str, int x, int y, WorldTradePrint *print);
// The same through the message stream, at the player's text speed
void WorldTrade_StreamPrint(BmpWindow *win, u8 font, StringBuf *str, int x, int y, WorldTradePrint *print);
void WorldTrade_PrintColor(BmpWindow *win, u8 font, StringBuf *str, int x, int y, int unused, u16 color,
                           WorldTradePrint *print);
// Forgets the windows that still print, and ends the stream
void WorldTrade_PrintClear(WorldTradePrint *print);
WorldTradeNumberFont *WorldTrade_NumberFontCreate(u32 unused0, u32 unused1, u32 unused2, HeapID heapId);
void WorldTrade_NumberFontDelete(WorldTradeNumberFont *numberFont);
void WorldTrade_NumberFontMain(WorldTradeNumberFont *numberFont);
// Prints a number of digits at x and y of a window
void WorldTrade_NumberFontPrintNumber(WorldTradeNumberFont *numberFont, int num, int digits, int displayType,
                                      BmpWindow *win, int x, int y);
// Prints the slash between two numbers
void WorldTrade_NumberFontPrintSlash(WorldTradeNumberFont *numberFont, int unused, BmpWindow *win, int x, int y);

#endif // POKEBW2_COMMUNICATION_WORLD_TRADE_WORLD_TRADE_LOCAL_H
