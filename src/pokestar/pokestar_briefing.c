// The ROM names this file pkwd_briefing.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "pokestar/pokestar_briefing.h"
#include "system/battle/battle_setup.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_info_window.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokewood_briefing_common.h"
#include "text/system/pokewood_cast_names.h"

// Pokéstar Studios' theater: the movie's set in 3D on the upper screen and the audience in its seats on the lower
// one. Before the battle it shows the briefing of the scene a line at a time; after it, the movie's credits scroll
// by while the audience reacts to how the movie went. Named after the ROM's "pkwd_briefing.c"

// The movies from here on credit an actor rather than the player
#define MOVIE_NO_PLAYER 40

#define SEAT_COUNT POKESTAR_BRIEFING_SEAT_COUNT

// The lines of a briefing, which each bank has for a boy and then for a girl, and the message that ends them
#define LINE_COUNT 10
#define LINE_END (LINE_COUNT * 2)

#define WINDOW_COUNT 36

// The files of ARCID_PKWD_COUNT
enum {
    FILE_PALETTE = 0,
    FILE_CREDITS_PALETTE = 3,
    FILE_TEXT_CHARS = 8,
    FILE_CREDITS_CHARS = 12,
    FILE_TEXT_SCREEN = 19,
    FILE_CREDITS_END_SCREEN = 22,
    FILE_CAMERA = 35,
};

// The files of the audience in ARCID_BTLV
// The archive's other files aren't loaded
enum {
    FILE_AUDIENCE_BG_PALETTE = 560,
    FILE_AUDIENCE_BG_CHARS = 561,
    FILE_AUDIENCE_BG_SCREEN = 565,
    FILE_AUDIENCE_CHARS = 567,
    FILE_AUDIENCE_CELLS = 568,
    FILE_AUDIENCE_ANIMS = 569,
    FILE_AUDIENCE_PALETTE = 570,
};

// Audience animations, named by the ending that selects each reaction
enum {
    AUDIENCE_SIT = 0,
    AUDIENCE_REACT_FLOP = 5,
    AUDIENCE_REACT_STRANGE = 7,
    AUDIENCE_REACT_HIT = 8,
};

// The frames of the audience's palette animation, and its patterns
#define AUDIENCE_PALETTE_FRAMES 3
#define AUDIENCE_PATTERN_COUNT 3
#define AUDIENCE_OBJ_PALETTE_SIZE 0x80
#define AUDIENCE_BG_PALETTE_SIZE 0xa0

// The strings of the credits
// 1 to 14 are CREDIT_MOVIE + 1 to 14
enum {
    // The 15 messages of the movie
    CREDIT_MOVIE,
    CREDIT_SCREENPLAY = 15,
    CREDIT_VFX,
    CREDIT_ART,
    CREDIT_DIRECTOR,
    CREDIT_DIRECTOR_NAME,
    CREDIT_PLAYER_ROLE,
    CREDIT_PLAYER_NAME,
    CREDIT_ACTOR_NAME,
    CREDIT_ACTOR_NAME_2,
    CREDIT_PLAYER_POKEMON,
    CREDIT_ENEMY_POKEMON = CREDIT_PLAYER_POKEMON + PARTY_SIZE,
    CREDIT_COUNT = CREDIT_ENEMY_POKEMON + PARTY_SIZE,
};

// What a line of the credits reads: a string below CREDIT_PLAYER_ROLE, which is left out when it is empty, or one of
// these
enum {
    SOURCE_PLAYER_ROLE = 30,
    SOURCE_PLAYER_NAME,
    SOURCE_ACTOR_NAME,
    SOURCE_ACTOR_NAME_2,
    // The player's name, or the actor's when they swapped places
    SOURCE_STAR_NAME,
    SOURCE_PLAYER_POKEMON,
    SOURCE_ENEMY_POKEMON = SOURCE_PLAYER_POKEMON + PARTY_SIZE,
};

// The lines of the credits that are not text
enum {
    CREDITS_SPACE = 35,
    CREDITS_END,
};

// How the credits are laid out
enum {
    CREDITS_BOTH,
    CREDITS_RIGHT,
    CREDITS_LEFT,
    CREDITS_LAYOUT_COUNT,
};

// The half-screen window containing one-column credits
enum {
    CREDITS_WINDOW_RIGHT = 0,
    CREDITS_WINDOW_LEFT = 1,
};

// The BG tile-map areas cleared when the credits scroll wraps
enum {
    CREDITS_CLEAR_NONE = 0,
    CREDITS_CLEAR_BOTH = 1,
    CREDITS_CLEAR_BG1_BOTTOM_AND_BG2 = 2,
    CREDITS_CLEAR_BG2 = 3,
    CREDITS_CLEAR_BG1_TOP_AND_BG2_BOTTOM = 4,
    CREDITS_CLEAR_BG1 = 5,
    CREDITS_CLEAR_BG1_AND_BG2_TOP = 6,
};

enum {
    STATE_INIT,
    STATE_LOAD,
    STATE_WAIT_PRINT,
    STATE_WAIT_FADE_IN,
    STATE_RUN,
    STATE_WAIT_VOICE,
    STATE_FADE_OUT,
    STATE_WAIT_FADE_OUT,
    STATE_FREE,
    STATE_DONE,
};

// The steps of the briefing
enum {
    BRIEFING_START,
    BRIEFING_WAIT,
    BRIEFING_FADE_OUT_BLANK,
    BRIEFING_WAIT_BLANK,
    BRIEFING_START_LINE,
    BRIEFING_FADE_IN_LINE,
    BRIEFING_SHOW_LINE,
    BRIEFING_FADE_OUT_LINE,
    BRIEFING_NEXT_LINE,
    BRIEFING_UNUSED_9,
    BRIEFING_UNUSED_10,
    BRIEFING_WAIT_PRINT,
};

// The steps of the credits
enum {
    CREDITS_START,
    CREDITS_START_2,
    CREDITS_FADE_OUT_BLANK,
    CREDITS_WAIT_BLANK,
    CREDITS_SHOW,
    CREDITS_FADE_IN,
    CREDITS_SCROLL,
    CREDITS_UNUSED_7,
    CREDITS_FINISH,
    CREDITS_STOP_MUSIC,
    CREDITS_REACT,
    CREDITS_WAIT_REACTION,
};

typedef struct {
    TCBExManager *tcbManager;
    TCB *vblankTask;
} PokestarBriefingSystem;

typedef struct {
    BmpWindow *windows[WINDOW_COUNT];
    u32 unk90;
    PrintWindow printWindows[WINDOW_COUNT];
    u32 unk1B4;
    Font *font;
    PrintQueue *printQueue;
    MessageData *messageData;
    WordSet *wordSet;
    // The briefing's line and the next one, by turns
    StringBuf *lines[2];
    // What a message with nothing to show reads
    StringBuf *empty;
    StringBuf *unusedCreditsText;
    StringBuf *credits[CREDIT_COUNT];
    u32 unk268[2];
    s32 alpha;
    // The briefing's line
    s32 line;
    s32 timer;
    // How far the credits have scrolled, in pixels
    s32 scroll;
    // How far the picture at the end of the credits has scrolled in
    s32 endScroll;
    s32 windowCount;
    u32 unk288;
    // The height of the credits, in tiles
    s32 height;
    PokemonParty *playerParty;
    PokemonParty *enemyParty;
    // How many lines of text each line of the briefing has
    u8 lineHeights[LINE_COUNT];
    // Whether the player's role and the actor's swapped places in the credits
    BOOL swapped;
} PokestarBriefingText;

typedef struct {
    G3DManager *manager;
    u16 scene;
    G3DLight *light;
    G3DCurve *curve;
    G3DCamera *camera;
} PokestarBriefingSet;

typedef struct {
    CellActorUnit *unit;
    u32 unk4[13];
} PokestarBriefingCellActor;

typedef struct {
    u32 chars;
    u32 palette;
    u32 cellAnims;
    CellActorUnit *unit;
    CellActor *actors[SEAT_COUNT];
    // The frames until each member of the audience starts to move
    u16 delays[SEAT_COUNT];
    ArcTool *arc;
    // The frames of the palettes' animation
    u8 *objPalettes;
    u8 *bgPalettes;
    s32 frame;
    s32 timer;
    s32 pattern;
    // How many more times the pattern plays
    s32 repeat;
} PokestarBriefingAudience;

typedef struct {
    PokestarBriefingParam *param;
    u16 state;
    u16 heapId;
    PokestarBriefingSystem system;
    PokestarBriefingText text;
    PokestarBriefingSet set;
    PokestarBriefingCellActor cellActor;
    PokestarBriefingAudience audience;
    u32 unk3B4;
    u32 voice;
    u32 unk3BC;
    u32 lastVBlank;
    u32 step;
    u32 sex;
    // The layout of the credits
    u32 layout;
    // How long a line of the briefing stays, in frames
    s32 lineWait;
} PokestarBriefingWork;

// A seat of the audience: where it is, and its palette
typedef struct {
    u8 x;
    u8 y;
    u8 palette;
    u8 padding;
} PokestarBriefingSeat;

// A line of the credits: its entry in the table of sources or CREDITS_SPACE, the column of its window, how many tiles
// the credits go down after it, and whether it ends at the middle of the screen
typedef struct {
    u8 line;
    u8 x;
    u8 height;
    u8 rightAligned;
} PokestarBriefingCreditsLine;

// A pattern of the audience's palette animation: how many frames it has, and how many times it may repeat
typedef struct {
    s16 length;
    s16 repeatMax;
} PokestarBriefingPattern;

// The fields of a movie's data that the credits read
typedef struct {
    u8 unk0[8];
    s16 director;
    u8 unkA[0x24];
    // The level of the studio above which the star is the player
    s16 starLevel;
} PokestarBriefingMovieFile;

static BOOL PokestarBriefing_Init(GameProc *proc, u32 *state, void *param, void *work);
static void PokestarBriefing_CheckSkip(PokestarBriefingWork *work);
static BOOL PokestarBriefing_Main(GameProc *proc, u32 *state, void *param, void *work);
static void PokestarBriefing_GetParties(PokestarBriefingWork *work);
static void PokestarBriefing_FreeParties(PokestarBriefingWork *work);
static BOOL PokestarBriefing_CreditsMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokestarBriefing_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void PokestarBriefing_ResetDisplay(void);
static void PokestarBriefing_SetVRAM(void);
static void PokestarBriefing_Update(PokestarBriefingWork *work);
static void PokestarBriefing_VBlank(TCB *tcb, void *data);
static void PokestarBriefing_CreditsVBlank(TCB *tcb, void *data);
static void PokestarBriefingSystem_Init(PokestarBriefingSystem *system, PokestarBriefingWork *work, HeapID heapId);
static void PokestarBriefingSystem_InitCredits(PokestarBriefingSystem *system, PokestarBriefingWork *work,
                                               HeapID heapId);
static void PokestarBriefingSystem_Update(PokestarBriefingSystem *system, HeapID heapId);
static void PokestarBriefingSystem_Free(PokestarBriefingSystem *system);
static void PokestarBriefingText_InitBG(PokestarBriefingText *text, s32 movie, HeapID heapId);
static void PokestarBriefingText_LoadCreditsBG(PokestarBriefingText *text, HeapID heapId, u32 layout);
static void PokestarBriefingText_LoadCreditsScreen(PokestarBriefingText *text, HeapID heapId, u32 layout);
static void PokestarBriefingText_LoadCreditsEndScreen(PokestarBriefingText *text, HeapID heapId);
static void PokestarBriefingText_FreeBG(PokestarBriefingText *text);
static void PokestarBriefingText_LoadBriefing(PokestarBriefingText *text, s32 movie, PlayerInfo *playerInfo,
                                              HeapID heapId);
static void PokestarBriefingText_FreeBriefing(PokestarBriefingText *text);
static void PokestarBriefingText_SwapCredits(PokestarBriefingText *text, s32 a, s32 b);
static void PokestarBriefingText_SetStar(PokestarBriefingText *text, s32 level, s32 starLevel);
static StringBuf *PokestarBriefing_CreatePlayerName(PokestarBriefingParam *param, HeapID heapId);
static void PokestarBriefing_LoadCredits(PokestarBriefingParam *param, PokestarBriefingText *text, s32 movie,
                                         HeapID heapId);
static void PokestarBriefingText_FreeCredits(PokestarBriefingText *text);
static void PokestarBriefingText_CreateBriefingWindows(PokestarBriefingText *text, HeapID heapId);
static void PokestarBriefingText_FreeBriefingWindows(PokestarBriefingText *text);
static void PokestarBriefingText_Print(PokestarBriefingText *text, s32 window, StringBuf *stringBuffer,
                                       u32 rightAligned);
static StringBuf *PokestarBriefingText_GetCredit(PokestarBriefingText *text, u32 line);
static void PokestarBriefingText_PrintCredit(PokestarBriefingText *text, s32 window, u32 line, u32 rightAligned,
                                             HeapID heapId);
static void PokestarBriefingText_CreateCreditsWindows(PokestarBriefingText *text, HeapID heapId, u32 layout);
static void PokestarBriefingText_FreeCreditsWindows(PokestarBriefingText *text);
static void PokestarBriefingSet_Init(PokestarBriefingSet *set, HeapID heapId, s32 movie);
static void PokestarBriefingSet_StepCamera(PokestarBriefingSet *set, HeapID heapId);
static void PokestarBriefingSet_Draw(PokestarBriefingSet *set, HeapID heapId, int movie);
static void PokestarBriefingSet_Free(PokestarBriefingSet *set);
static void PokestarBriefingCellActor_Init(PokestarBriefingCellActor *cellActor, HeapID heapId);
static void PokestarBriefingCellActor_Update(PokestarBriefingCellActor *cellActor, HeapID heapId);
static void PokestarBriefingCellActor_Free(PokestarBriefingCellActor *cellActor);
static void PokestarBriefing_RunBriefing(PokestarBriefingWork *work);
static void PokestarBriefing_InitWindow(void);
static void PokestarBriefing_SetCreditsWindow(u32 side);
static void PokestarBriefingText_PrintLine(PokestarBriefingText *text, s32 line, u32 sex);
static void PokestarBriefingText_CountLines(PokestarBriefingText *text, u32 sex);
static BOOL PokestarBriefing_IsLastLine(PokestarBriefingWork *work);
static void PokestarBriefingAudience_Init(PokestarBriefingAudience *audience, HeapID heapId);
static void PokestarBriefingAudience_Free(PokestarBriefingAudience *audience);
static u32 PokestarBriefingAudience_IsSeatTaken(u32 seats, u32 seat);
static void PokestarBriefingAudience_TakeSeat(u32 *seats, u32 seat);
static void PokestarBriefingAudience_HideEmptySeats(PokestarBriefingAudience *audience, u32 seats);
static u32 PokestarBriefingAudience_PickSeats(PokestarBriefingAudience *audience, s32 count);
static void PokestarBriefingAudience_SetDelays(PokestarBriefingAudience *audience, u32 seats);
static void PokestarBriefing_InitAudience(PokestarBriefingWork *work, BOOL pickSeats, HeapID heapId);
static void PokestarBriefingAudience_SetVisible(PokestarBriefingAudience *audience, s32 seat, BOOL visible);
static void PokestarBriefingAudience_SetSequence(PokestarBriefingAudience *audience, s32 seat, u32 sequence);
static void PokestarBriefingAudience_SetAllSequences(PokestarBriefingAudience *audience, u32 sequence, u32 seats);
static void PokestarBriefingAudience_PlaySE(u32 count, s32 sequence);
static void PokestarBriefingAudience_LoadPalettes(PokestarBriefingAudience *audience, HeapID heapId);
static void PokestarBriefingAudience_FreePalettes(PokestarBriefingAudience *audience);
static void PokestarBriefingAudience_SetPalettes(PokestarBriefingAudience *audience, s32 frame);
static void PokestarBriefingAudience_UpdatePalettes(PokestarBriefingAudience *audience);
static void PokestarBriefingAudience_SetPattern(PokestarBriefingAudience *audience, s32 pattern);
static s32 PokestarBriefingAudience_PickPattern(PokestarBriefingAudience *audience, s32 pattern);
static u32 PokestarBriefingAudience_Random(PokestarBriefingAudience *audience, u32 max);
static void PokestarBriefing_UpdateAudience(PokestarBriefingWork *work);
static void PokestarBriefing_RunCredits(PokestarBriefingWork *work);
static void PokestarBriefing_React(PokestarBriefingWork *work, BattleSetup *setup);
static void PokestarBriefing_CheckCreditsEnd(PokestarBriefingWork *work);
static void PokestarBriefingText_ShowCreditsWindows(PokestarBriefingText *text);
static void PokestarBriefing_ScrollCredits(PokestarBriefingWork *work, s32 scroll, u32 layout, HeapID heapId);
static s32 PokestarBriefing_GetLineWait(PokestarBriefingWork *work);

// MWCC sorts a file's data by size with a heapsort, which leaves objects of one size in an order that depends on
// where every object is declared. The declarations below are in an order that gives the ROM's layout, found by
// search: the sets' resources, animations and actors each together and in the movies' order, and the other tables
// around them where the sort needs them
const GameProcFunctions POKESTAR_BRIEFING_PROC_FUNCTIONS = {
    PokestarBriefing_Init,
    PokestarBriefing_Main,
    PokestarBriefing_Exit,
};

const GameProcFunctions POKESTAR_BRIEFING_CREDITS_PROC_FUNCTIONS = {
    PokestarBriefing_Init,
    PokestarBriefing_CreditsMain,
    PokestarBriefing_Exit,
};

// The lines of the credits for each layout. The windows are 15 tiles wide
// clang-format off
static const PokestarBriefingCreditsLine sPokestarBriefingCreditsBoth[] = {
    { 0, 1, 0, TRUE },
    { 12, 17, 3, FALSE },
    { 1, 1, 0, TRUE },
    { 13, 17, 2, FALSE },
    { 14, 17, 2, FALSE },
    { 15, 17, 2, FALSE },
    { 16, 17, 2, FALSE },
    { 17, 17, 2, FALSE },
    { 18, 17, 2, FALSE },
    { CREDITS_SPACE, 0, 2, FALSE },
    { 4, 1, 0, TRUE },
    { 26, 17, 4, FALSE },
    { 5, 1, 0, TRUE },
    { 27, 17, 4, FALSE },
    { 6, 1, 0, TRUE },
    { 28, 17, 4, FALSE },
    { 7, 1, 0, TRUE },
    { 29, 17, 4, FALSE },
    { 8, 1, 0, TRUE },
    { 30, 17, 4, FALSE },
    { 2, 1, 0, TRUE },
    { 19, 17, 3, FALSE },
    { 3, 1, 0, TRUE },
    { 20, 17, 2, FALSE },
    { 21, 17, 2, FALSE },
    { 22, 17, 2, FALSE },
    { 23, 17, 2, FALSE },
    { 24, 17, 2, FALSE },
    { 25, 17, 2, FALSE },
    { CREDITS_SPACE, 1, 2, FALSE },
    { 9, 1, 0, TRUE },
    { 31, 17, 4, FALSE },
    { 10, 1, 0, TRUE },
    { 32, 17, 2, FALSE },
    { 33, 17, 4, FALSE },
    { 11, 1, 0, TRUE },
    { 34, 17, 2, FALSE },
    { CREDITS_END, 0, 0, FALSE },
};

// clang-format on

// The frames of the palettes that the steps of each pattern show
static const s16 sPokestarBriefingPatternFrames0[] = { 1, 2, 1, 0 };

// clang-format off
static const PokestarBriefingCreditsLine sPokestarBriefingCreditsRight[] = {
    { 0, 1, 2, FALSE },
    { 12, 2, 3, FALSE },
    { 1, 1, 2, FALSE },
    { 13, 2, 2, FALSE },
    { 14, 2, 2, FALSE },
    { 15, 2, 2, FALSE },
    { 16, 2, 2, FALSE },
    { 17, 2, 2, FALSE },
    { 18, 2, 2, FALSE },
    { CREDITS_SPACE, 0, 2, FALSE },
    { 4, 1, 2, FALSE },
    { 26, 2, 3, FALSE },
    { 5, 1, 2, FALSE },
    { 27, 2, 3, FALSE },
    { 6, 1, 2, FALSE },
    { 28, 2, 3, FALSE },
    { 7, 1, 2, FALSE },
    { 29, 2, 3, FALSE },
    { 8, 1, 2, FALSE },
    { 30, 2, 4, FALSE },
    { 2, 1, 2, FALSE },
    { 19, 2, 3, FALSE },
    { 3, 1, 2, FALSE },
    { 20, 2, 2, FALSE },
    { 21, 2, 2, FALSE },
    { 22, 2, 2, FALSE },
    { 23, 2, 2, FALSE },
    { 24, 2, 2, FALSE },
    { 25, 2, 2, FALSE },
    { CREDITS_SPACE, 1, 2, FALSE },
    { 9, 1, 2, FALSE },
    { 31, 2, 3, FALSE },
    { 10, 1, 2, FALSE },
    { 32, 2, 2, FALSE },
    { 33, 2, 3, FALSE },
    { 11, 1, 2, FALSE },
    { 34, 2, 2, FALSE },
    { CREDITS_END, 0, 0, FALSE },
};

// clang-format on

// clang-format off
static const PokestarBriefingCreditsLine sPokestarBriefingCreditsLeft[] = {
    { 0, 16, 2, FALSE },
    { 12, 17, 3, FALSE },
    { 1, 16, 2, FALSE },
    { 13, 17, 2, FALSE },
    { 14, 17, 2, FALSE },
    { 15, 17, 2, FALSE },
    { 16, 17, 2, FALSE },
    { 17, 17, 2, FALSE },
    { 18, 17, 2, FALSE },
    { CREDITS_SPACE, 0, 2, FALSE },
    { 4, 16, 2, FALSE },
    { 26, 17, 3, FALSE },
    { 5, 16, 2, FALSE },
    { 27, 17, 3, FALSE },
    { 6, 16, 2, FALSE },
    { 28, 17, 3, FALSE },
    { 7, 16, 2, FALSE },
    { 29, 17, 3, FALSE },
    { 8, 16, 2, FALSE },
    { 30, 17, 4, FALSE },
    { 2, 16, 2, FALSE },
    { 19, 17, 3, FALSE },
    { 3, 16, 2, FALSE },
    { 20, 17, 2, FALSE },
    { 21, 17, 2, FALSE },
    { 22, 17, 2, FALSE },
    { 23, 17, 2, FALSE },
    { 24, 17, 2, FALSE },
    { 25, 17, 2, FALSE },
    { CREDITS_SPACE, 16, 2, FALSE },
    { 9, 16, 2, FALSE },
    { 31, 17, 3, FALSE },
    { 10, 16, 2, FALSE },
    { 32, 17, 2, FALSE },
    { 33, 17, 3, FALSE },
    { 11, 16, 2, FALSE },
    { 34, 17, 2, FALSE },
    { CREDITS_END, 0, 0, FALSE },
};

// clang-format on

static const BGSystemLCDConfig sPokestarBriefingLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                              GX_BG0_AS_3D };

// BGs 2 and 3: the second BG of the text, and the frame around the set
static const BGSetup sPokestarBriefingText2BGSetup = { 0,
                                                       0,
                                                       0x1000,
                                                       0,
                                                       BGRES_256x512,
                                                       GX_BG_COLORMODE_16,
                                                       GX_BG_SCRBASE(0x1000),
                                                       GX_BG_CHARBASE(0x18000),
                                                       0x8000,
                                                       GX_BG_EXTPLTT_01,
                                                       1,
                                                       GX_BG_AREAOVER_XLU,
                                                       0 };

static const BGSetup sPokestarBriefingFrameBGSetup = { 0,
                                                       0,
                                                       0x800,
                                                       0,
                                                       BGRES_256x256,
                                                       GX_BG_COLORMODE_16,
                                                       GX_BG_SCRBASE(0x2000),
                                                       GX_BG_CHARBASE(0x8000),
                                                       0x8000,
                                                       GX_BG_EXTPLTT_01,
                                                       2,
                                                       GX_BG_AREAOVER_XLU,
                                                       0 };

// The screen of the credits' frame for each layout
static const u32 sPokestarBriefingCreditsScreens[CREDITS_LAYOUT_COUNT] = { 25, 26, 27 };

// The screen that a layout with the credits on one side changes to at their end
static const u32 sPokestarBriefingCreditsSideScreens[CREDITS_LAYOUT_COUNT] = { 0, 23, 24 };

static const s16 sPokestarBriefingPatternFrames2[] = { 1, 0 };

// The patterns of the audience's palette animation
static const PokestarBriefingPattern sPokestarBriefingPatterns[AUDIENCE_PATTERN_COUNT] = { { 4, 4 },
                                                                                           { 4, 4 },
                                                                                           { 2, 2 } };

// The sounds of the audience's reactions, by animation, for a small audience and a large one
static const u32 sPokestarBriefingAudienceSE[][2] = {
    { 0, 0 },
    { SEQ_SE_SW_PKWOOD_AUD_03, SEQ_SE_SW_PKWOOD_AUD_03 },
    { SEQ_SE_SW_PKWOOD_AUD_07, SEQ_SE_SW_PKWOOD_AUD_08 },
    { SEQ_SE_SW_PKWOOD_AUD_09, SEQ_SE_SW_PKWOOD_AUD_10 },
    { SEQ_SE_SW_PKWOOD_AUD_11, SEQ_SE_SW_PKWOOD_AUD_12 },
    { SEQ_SE_SW_PKWOOD_AUD_01, SEQ_SE_SW_PKWOOD_AUD_02 },
    { SEQ_SE_SW_PKWOOD_AUD_05, SEQ_SE_SW_PKWOOD_AUD_06 },
    { SEQ_SE_SW_PKWOOD_AUD_13, SEQ_SE_SW_PKWOOD_AUD_14 },
    { SEQ_SE_SW_PKWOOD_AUD_15, SEQ_SE_SW_PKWOOD_AUD_16 },
};

// What each line of the credits reads
// clang-format off
static const u32 sPokestarBriefingCreditSources[] = {
    SOURCE_PLAYER_ROLE,       CREDIT_MOVIE + 1,         SOURCE_ACTOR_NAME,        CREDIT_MOVIE + 0,
    CREDIT_MOVIE + 4,         CREDIT_MOVIE + 6,         CREDIT_MOVIE + 8,         CREDIT_MOVIE + 10,
    CREDIT_MOVIE + 12,        CREDIT_VFX,               CREDIT_SCREENPLAY,        CREDIT_DIRECTOR,
    SOURCE_PLAYER_NAME,       SOURCE_PLAYER_POKEMON,    SOURCE_PLAYER_POKEMON + 1, SOURCE_PLAYER_POKEMON + 2,
    SOURCE_PLAYER_POKEMON + 3, SOURCE_PLAYER_POKEMON + 4, SOURCE_PLAYER_POKEMON + 5, SOURCE_ACTOR_NAME_2,
    SOURCE_ENEMY_POKEMON,     SOURCE_ENEMY_POKEMON + 1, SOURCE_ENEMY_POKEMON + 2, SOURCE_ENEMY_POKEMON + 3,
    SOURCE_ENEMY_POKEMON + 4, SOURCE_ENEMY_POKEMON + 5, CREDIT_MOVIE + 5,         CREDIT_MOVIE + 7,
    CREDIT_MOVIE + 9,         CREDIT_MOVIE + 11,        CREDIT_MOVIE + 13,        CREDIT_ART,
    CREDIT_MOVIE + 14,        SOURCE_STAR_NAME,         CREDIT_DIRECTOR_NAME,
};

// clang-format on

// BG 5, the seats
static const BGSetup sPokestarBriefingSeatsBGSetup = { 0,
                                                       0,
                                                       0x800,
                                                       0,
                                                       BGRES_256x256,
                                                       GX_BG_COLORMODE_16,
                                                       GX_BG_SCRBASE(0x0000),
                                                       GX_BG_CHARBASE(0x4000),
                                                       0x4000,
                                                       GX_BG_EXTPLTT_01,
                                                       1,
                                                       GX_BG_AREAOVER_XLU,
                                                       0 };

// What every member of the audience starts from
static const CellActorSetup sPokestarBriefingAudienceSetup = { 0, 0, AUDIENCE_SIT, 2, 0 };

static const BGSystemVRAMConfig sPokestarBriefingVRAMConfig = {
    GX_VRAM_BG_128_D,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_NONE,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_AB, GX_VRAM_TEXPLTT_0123_E,  GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// The sets: the model and the animation of each, the animation of its actor, and the actor
static const G3DSceneResourceSetup sPokestarBriefingSet00Resources[] = {
    { ARCID_BTLV, 141, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 146, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet01Resources[] = {
    { ARCID_BTLV, 205, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 209, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet02Resources[] = {
    { ARCID_BTLV, 313, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 316, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet03Resources[] = {
    { ARCID_BTLV, 273, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 278, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet04Resources[] = {
    { ARCID_BTLV, 189, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 193, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet05Resources[] = {
    { ARCID_BTLV, 293, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 298, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet06Resources[] = {
    { ARCID_BTLV, 314, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 317, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet07Resources[] = {
    { ARCID_BTLV, 161, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 166, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet08Resources[] = {
    { ARCID_BTLV, 189, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 193, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet09Resources[] = {
    { ARCID_BTLV, 122, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 127, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet10Resources[] = {
    { ARCID_BTLV, 207, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 211, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet11Resources[] = {
    { ARCID_BTLV, 181, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 183, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet12Resources[] = {
    { ARCID_BTLV, 191, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 195, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet13Resources[] = {
    { ARCID_BTLV, 163, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 168, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet14Resources[] = {
    { ARCID_BTLV, 142, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 147, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet15Resources[] = {
    { ARCID_BTLV, 141, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 146, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet16Resources[] = {
    { ARCID_BTLV, 253, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 258, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet17Resources[] = {
    { ARCID_BTLV, 237, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 241, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet18Resources[] = {
    { ARCID_BTLV, 239, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 243, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet19Resources[] = {
    { ARCID_BTLV, 294, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 299, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet20Resources[] = {
    { ARCID_BTLV, 295, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 300, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet21Resources[] = {
    { ARCID_BTLV, 223, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 227, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet22Resources[] = {
    { ARCID_BTLV, 257, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 262, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet23Resources[] = {
    { ARCID_BTLV, 276, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 281, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet24Resources[] = {
    { ARCID_BTLV, 273, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 278, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet25Resources[] = {
    { ARCID_BTLV, 274, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 279, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet26Resources[] = {
    { ARCID_BTLV, 255, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 260, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet27Resources[] = {
    { ARCID_BTLV, 296, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 301, 0, G3D_SCENE_RESOURCE_ARCSYS },
};
static const G3DSceneResourceSetup sPokestarBriefingSet28Resources[] = {
    { ARCID_BTLV, 125, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_BTLV, 130, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const G3DSceneAnimationSetup sPokestarBriefingSet00Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet01Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet02Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet03Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet04Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet05Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet06Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet07Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet08Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet09Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet10Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet11Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet12Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet13Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet14Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet15Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet16Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet17Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet18Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet19Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet20Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet21Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet22Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet23Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet24Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet25Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet26Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet27Anims[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sPokestarBriefingSet28Anims[] = { { 1, 0 } };

static const G3DSceneActorSetup sPokestarBriefingSet00Actor = {
    0, 0, 0, 0, sPokestarBriefingSet00Anims, NELEMS(sPokestarBriefingSet00Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet01Actor = {
    0, 0, 0, 0, sPokestarBriefingSet01Anims, NELEMS(sPokestarBriefingSet01Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet02Actor = {
    0, 0, 0, 0, sPokestarBriefingSet02Anims, NELEMS(sPokestarBriefingSet02Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet03Actor = {
    0, 0, 0, 0, sPokestarBriefingSet03Anims, NELEMS(sPokestarBriefingSet03Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet04Actor = {
    0, 0, 0, 0, sPokestarBriefingSet04Anims, NELEMS(sPokestarBriefingSet04Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet05Actor = {
    0, 0, 0, 0, sPokestarBriefingSet05Anims, NELEMS(sPokestarBriefingSet05Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet06Actor = {
    0, 0, 0, 0, sPokestarBriefingSet06Anims, NELEMS(sPokestarBriefingSet06Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet07Actor = {
    0, 0, 0, 0, sPokestarBriefingSet07Anims, NELEMS(sPokestarBriefingSet07Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet08Actor = {
    0, 0, 0, 0, sPokestarBriefingSet08Anims, NELEMS(sPokestarBriefingSet08Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet09Actor = {
    0, 0, 0, 0, sPokestarBriefingSet09Anims, NELEMS(sPokestarBriefingSet09Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet10Actor = {
    0, 0, 0, 0, sPokestarBriefingSet10Anims, NELEMS(sPokestarBriefingSet10Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet11Actor = {
    0, 0, 0, 0, sPokestarBriefingSet11Anims, NELEMS(sPokestarBriefingSet11Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet12Actor = {
    0, 0, 0, 0, sPokestarBriefingSet12Anims, NELEMS(sPokestarBriefingSet12Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet13Actor = {
    0, 0, 0, 0, sPokestarBriefingSet13Anims, NELEMS(sPokestarBriefingSet13Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet14Actor = {
    0, 0, 0, 0, sPokestarBriefingSet14Anims, NELEMS(sPokestarBriefingSet14Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet15Actor = {
    0, 0, 0, 0, sPokestarBriefingSet15Anims, NELEMS(sPokestarBriefingSet15Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet16Actor = {
    0, 0, 0, 0, sPokestarBriefingSet16Anims, NELEMS(sPokestarBriefingSet16Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet17Actor = {
    0, 0, 0, 0, sPokestarBriefingSet17Anims, NELEMS(sPokestarBriefingSet17Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet18Actor = {
    0, 0, 0, 0, sPokestarBriefingSet18Anims, NELEMS(sPokestarBriefingSet18Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet19Actor = {
    0, 0, 0, 0, sPokestarBriefingSet19Anims, NELEMS(sPokestarBriefingSet19Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet20Actor = {
    0, 0, 0, 0, sPokestarBriefingSet20Anims, NELEMS(sPokestarBriefingSet20Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet21Actor = {
    0, 0, 0, 0, sPokestarBriefingSet21Anims, NELEMS(sPokestarBriefingSet21Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet22Actor = {
    0, 0, 0, 0, sPokestarBriefingSet22Anims, NELEMS(sPokestarBriefingSet22Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet23Actor = {
    0, 0, 0, 0, sPokestarBriefingSet23Anims, NELEMS(sPokestarBriefingSet23Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet24Actor = {
    0, 0, 0, 0, sPokestarBriefingSet24Anims, NELEMS(sPokestarBriefingSet24Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet25Actor = {
    0, 0, 0, 0, sPokestarBriefingSet25Anims, NELEMS(sPokestarBriefingSet25Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet26Actor = {
    0, 0, 0, 0, sPokestarBriefingSet26Anims, NELEMS(sPokestarBriefingSet26Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet27Actor = {
    0, 0, 0, 0, sPokestarBriefingSet27Anims, NELEMS(sPokestarBriefingSet27Anims)
};
static const G3DSceneActorSetup sPokestarBriefingSet28Actor = {
    0, 0, 0, 0, sPokestarBriefingSet28Anims, NELEMS(sPokestarBriefingSet28Anims)
};

// The set of each movie
static const G3DSceneSetup sPokestarBriefingScenes[POKESTAR_MOVIE_TABLE_COUNT] = {
    { sPokestarBriefingSet00Resources, NELEMS(sPokestarBriefingSet00Resources), &sPokestarBriefingSet00Actor, 1 },
    { sPokestarBriefingSet01Resources, NELEMS(sPokestarBriefingSet01Resources), &sPokestarBriefingSet01Actor, 1 },
    { sPokestarBriefingSet02Resources, NELEMS(sPokestarBriefingSet02Resources), &sPokestarBriefingSet02Actor, 1 },
    { sPokestarBriefingSet03Resources, NELEMS(sPokestarBriefingSet03Resources), &sPokestarBriefingSet03Actor, 1 },
    { sPokestarBriefingSet04Resources, NELEMS(sPokestarBriefingSet04Resources), &sPokestarBriefingSet04Actor, 1 },
    { sPokestarBriefingSet05Resources, NELEMS(sPokestarBriefingSet05Resources), &sPokestarBriefingSet05Actor, 1 },
    { sPokestarBriefingSet06Resources, NELEMS(sPokestarBriefingSet06Resources), &sPokestarBriefingSet06Actor, 1 },
    { sPokestarBriefingSet07Resources, NELEMS(sPokestarBriefingSet07Resources), &sPokestarBriefingSet07Actor, 1 },
    { sPokestarBriefingSet08Resources, NELEMS(sPokestarBriefingSet08Resources), &sPokestarBriefingSet08Actor, 1 },
    { sPokestarBriefingSet07Resources, NELEMS(sPokestarBriefingSet07Resources), &sPokestarBriefingSet07Actor, 1 },
    { sPokestarBriefingSet09Resources, NELEMS(sPokestarBriefingSet09Resources), &sPokestarBriefingSet09Actor, 1 },
    { sPokestarBriefingSet08Resources, NELEMS(sPokestarBriefingSet08Resources), &sPokestarBriefingSet08Actor, 1 },
    { sPokestarBriefingSet10Resources, NELEMS(sPokestarBriefingSet10Resources), &sPokestarBriefingSet10Actor, 1 },
    { sPokestarBriefingSet08Resources, NELEMS(sPokestarBriefingSet08Resources), &sPokestarBriefingSet08Actor, 1 },
    { sPokestarBriefingSet10Resources, NELEMS(sPokestarBriefingSet10Resources), &sPokestarBriefingSet10Actor, 1 },
    { sPokestarBriefingSet03Resources, NELEMS(sPokestarBriefingSet03Resources), &sPokestarBriefingSet03Actor, 1 },
    { sPokestarBriefingSet11Resources, NELEMS(sPokestarBriefingSet11Resources), &sPokestarBriefingSet11Actor, 1 },
    { sPokestarBriefingSet12Resources, NELEMS(sPokestarBriefingSet12Resources), &sPokestarBriefingSet12Actor, 1 },
    { sPokestarBriefingSet13Resources, NELEMS(sPokestarBriefingSet13Resources), &sPokestarBriefingSet13Actor, 1 },
    { sPokestarBriefingSet14Resources, NELEMS(sPokestarBriefingSet14Resources), &sPokestarBriefingSet14Actor, 1 },
    { sPokestarBriefingSet15Resources, NELEMS(sPokestarBriefingSet15Resources), &sPokestarBriefingSet15Actor, 1 },
    { sPokestarBriefingSet16Resources, NELEMS(sPokestarBriefingSet16Resources), &sPokestarBriefingSet16Actor, 1 },
    { sPokestarBriefingSet17Resources, NELEMS(sPokestarBriefingSet17Resources), &sPokestarBriefingSet17Actor, 1 },
    { sPokestarBriefingSet18Resources, NELEMS(sPokestarBriefingSet18Resources), &sPokestarBriefingSet18Actor, 1 },
    { sPokestarBriefingSet05Resources, NELEMS(sPokestarBriefingSet05Resources), &sPokestarBriefingSet05Actor, 1 },
    { sPokestarBriefingSet19Resources, NELEMS(sPokestarBriefingSet19Resources), &sPokestarBriefingSet19Actor, 1 },
    { sPokestarBriefingSet02Resources, NELEMS(sPokestarBriefingSet02Resources), &sPokestarBriefingSet02Actor, 1 },
    { sPokestarBriefingSet08Resources, NELEMS(sPokestarBriefingSet08Resources), &sPokestarBriefingSet08Actor, 1 },
    { sPokestarBriefingSet20Resources, NELEMS(sPokestarBriefingSet20Resources), &sPokestarBriefingSet20Actor, 1 },
    { sPokestarBriefingSet21Resources, NELEMS(sPokestarBriefingSet21Resources), &sPokestarBriefingSet21Actor, 1 },
    { sPokestarBriefingSet22Resources, NELEMS(sPokestarBriefingSet22Resources), &sPokestarBriefingSet22Actor, 1 },
    { sPokestarBriefingSet23Resources, NELEMS(sPokestarBriefingSet23Resources), &sPokestarBriefingSet23Actor, 1 },
    { sPokestarBriefingSet03Resources, NELEMS(sPokestarBriefingSet03Resources), &sPokestarBriefingSet03Actor, 1 },
    { sPokestarBriefingSet24Resources, NELEMS(sPokestarBriefingSet24Resources), &sPokestarBriefingSet24Actor, 1 },
    { sPokestarBriefingSet25Resources, NELEMS(sPokestarBriefingSet25Resources), &sPokestarBriefingSet25Actor, 1 },
    { sPokestarBriefingSet26Resources, NELEMS(sPokestarBriefingSet26Resources), &sPokestarBriefingSet26Actor, 1 },
    { sPokestarBriefingSet27Resources, NELEMS(sPokestarBriefingSet27Resources), &sPokestarBriefingSet27Actor, 1 },
    { sPokestarBriefingSet27Resources, NELEMS(sPokestarBriefingSet27Resources), &sPokestarBriefingSet27Actor, 1 },
    { sPokestarBriefingSet28Resources, NELEMS(sPokestarBriefingSet28Resources), &sPokestarBriefingSet28Actor, 1 },
    { sPokestarBriefingSet07Resources, NELEMS(sPokestarBriefingSet07Resources), &sPokestarBriefingSet07Actor, 1 },
    { sPokestarBriefingSet00Resources, NELEMS(sPokestarBriefingSet00Resources), &sPokestarBriefingSet00Actor, 1 },
};

// BG 6, the info window
static const BGSetup sPokestarBriefingInfoBGSetup = { 0,
                                                      0,
                                                      0x800,
                                                      0,
                                                      BGRES_256x256,
                                                      GX_BG_COLORMODE_16,
                                                      GX_BG_SCRBASE(0x1000),
                                                      GX_BG_CHARBASE(0x4000),
                                                      0x4000,
                                                      GX_BG_EXTPLTT_01,
                                                      0,
                                                      GX_BG_AREAOVER_XLU,
                                                      0 };

static const SRTMatrix sPokestarBriefingSetMatrix = {
    { 0, 0, 0 },
    { FX32_ONE, FX32_ONE, FX32_ONE },
    { FX32_ONE, 0, 0, 0, FX32_ONE, 0, 0, 0, FX32_ONE },
};

static const VecFx32 sPokestarBriefingCameraTarget = { 0, 0x299a, 0 };

static const s16 sPokestarBriefingPatternFrames1[] = { 0, 0, 0, 0 };

static const LightSetup sPokestarBriefingLights[] = {
    { 0, { { 4095, -2047, -4095 }, GX_RGB(31, 31, 31) } },
    { 1, { { -4095, -4095, -4095 }, GX_RGB(31, 31, 31) } },
    { 2, { { -4095, -4095, -4095 }, GX_RGB(31, 31, 31) } },
    { 3, { { -4095, -4095, -4095 }, GX_RGB(31, 31, 31) } },
};

static const LightSetupList sPokestarBriefingLightList = { sPokestarBriefingLights, NELEMS(sPokestarBriefingLights) };

static const VecFx32 sPokestarBriefingCameraPosition = { 0x6b33, 0x6b33, 0xc4cd };

static const VecFx32 sPokestarBriefingCameraUp = { 0, FX32_ONE, 0 };

// clang-format off
static const PokestarBriefingSeat sPokestarBriefingSeats[SEAT_COUNT] = {
    { 32, 104, 3 },
    { 80, 104, 3 },
    { 128, 104, 3 },
    { 176, 104, 3 },
    { 224, 104, 3 },
    { 8, 136, 2 },
    { 56, 136, 2 },
    { 104, 136, 2 },
    { 152, 136, 2 },
    { 200, 136, 2 },
    { 248, 136, 2 },
    { 32, 168, 1 },
    { 80, 168, 1 },
    { 128, 168, 1 },
    { 176, 168, 1 },
    { 224, 168, 1 },
    { 8, 200, 0 },
    { 56, 200, 0 },
    { 104, 200, 0 },
    { 152, 200, 0 },
    { 200, 200, 0 },
    { 248, 200, 0 },
};

// clang-format on

static const s16 *sPokestarBriefingPatternFrames[AUDIENCE_PATTERN_COUNT] = {
    sPokestarBriefingPatternFrames0,
    sPokestarBriefingPatternFrames1,
    sPokestarBriefingPatternFrames2,
};

// BG 1, the text
static const BGSetup sPokestarBriefingTextBGSetup = { 0,
                                                      0,
                                                      0x1000,
                                                      0,
                                                      BGRES_256x512,
                                                      GX_BG_COLORMODE_16,
                                                      GX_BG_SCRBASE(0x0000),
                                                      GX_BG_CHARBASE(0x10000),
                                                      0x8000,
                                                      GX_BG_EXTPLTT_01,
                                                      0,
                                                      GX_BG_AREAOVER_XLU,
                                                      0 };

static BOOL PokestarBriefing_Init(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarBriefingParam *briefingParam = param;
    PokestarBriefingWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKESTAR_BRIEFING, 0x120000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokestarBriefingWork), HEAPID_POKESTAR_BRIEFING);
    MI_CpuFill8(work, 0, sizeof(PokestarBriefingWork));
    work->heapId = HEAPID_POKESTAR_BRIEFING;
    work->param = briefingParam;
    briefingParam->skip = FALSE;
    work->sex = getTrainerGender(work->param->playerInfo);
    work->lineWait = PokestarBriefing_GetLineWait(work);
    GFL_OvlLoad(OVERLAY_ID(168));
    return TRUE;
}

// Ends the screen when the B Button is pressed
static void PokestarBriefing_CheckSkip(PokestarBriefingWork *work) {
    if (work->param->noSkip == FALSE && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
        work->state = STATE_WAIT_VOICE;
        work->param->skip = TRUE;
        GFL_BGSystemSetBGEnabled(6, TRUE);
    }
}

static BOOL PokestarBriefing_Main(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarBriefingWork *work = data;

    switch (work->state) {
    case STATE_INIT:
        PokestarBriefing_ResetDisplay();
        PokestarBriefing_SetVRAM();
        PokestarBriefing_InitWindow();
        work->state = STATE_LOAD;
        break;
    case STATE_LOAD:
        PokestarBriefing_GetParties(work);
        PokestarBriefingSystem_Init(&work->system, work, work->heapId);
        PokestarBriefingText_InitBG(&work->text, work->param->movie, work->heapId);
        PokestarBriefingSet_Init(&work->set, work->heapId, work->param->movie);
        PokestarBriefingCellActor_Init(&work->cellActor, work->heapId);
        PokestarBriefing_InitAudience(work, TRUE, work->heapId);
        PokestarBriefingText_LoadBriefing(&work->text, work->param->movie, work->param->playerInfo, work->heapId);
        PokestarBriefingText_CreateBriefingWindows(&work->text, work->heapId);
        PokestarBriefingText_CountLines(&work->text, work->sex);
        PokestarBriefingText_PrintLine(&work->text, 0, work->sex);
        InfoWindow_Init(6, 15, work->param->gameData, work->heapId);
        GFL_NetSetIconScreen(FALSE, work->heapId);
        GFL_FadeSet(3, 16, 0, 2);
        work->state = STATE_WAIT_FADE_IN;
        work->lastVBlank = OS_GetVBlankCount();
        break;
    case STATE_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            work->state = STATE_RUN;
        }
        PokestarBriefing_Update(work);
        break;
    case STATE_RUN:
        PokestarBriefing_Update(work);
        PokestarBriefing_CheckSkip(work);
        PokestarBriefing_RunBriefing(work);
        break;
    case STATE_WAIT_VOICE:
        if (!PokemonVoice_IsPlaying(work->voice)) {
            work->state = STATE_FADE_OUT;
        }
        PokestarBriefing_Update(work);
        break;
    case STATE_FADE_OUT:
        GFL_FadeSet(3, 0, 16, 2);
        work->state = STATE_WAIT_FADE_OUT;
        PokestarBriefing_Update(work);
        break;
    case STATE_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning() && !GFL_SoundBGMIsFading()) {
            work->state = STATE_FREE;
        }
        PokestarBriefing_Update(work);
        break;
    case STATE_FREE:
        PokestarBriefingText_FreeBriefingWindows(&work->text);
        PokestarBriefingText_FreeBriefing(&work->text);
        PokestarBriefing_FreeParties(work);
        InfoWindow_Exit();
        PokestarBriefingAudience_Free(&work->audience);
        PokestarBriefingCellActor_Free(&work->cellActor);
        PokestarBriefingSet_Free(&work->set);
        PokestarBriefingText_FreeBG(&work->text);
        PokestarBriefingSystem_Free(&work->system);
        return TRUE;
    case STATE_DONE:
        return TRUE;
    }
    return FALSE;
}

// Takes the parties of the movie's battle
static void PokestarBriefing_GetParties(PokestarBriefingWork *work) {
    if (work->param->setup != NULL) {
        work->text.playerParty = work->param->setup->party[0];
        work->text.enemyParty = work->param->setup->party[1];
    }
}

static void PokestarBriefing_FreeParties(PokestarBriefingWork *work) {
}

static BOOL PokestarBriefing_CreditsMain(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarBriefingWork *work = data;
    s32 i;

    switch (work->state) {
    case STATE_INIT:
        PokestarBriefing_ResetDisplay();
        PokestarBriefing_SetVRAM();
        PokestarBriefing_InitWindow();
        work->state = STATE_LOAD;
        work->layout = GFL_RandomLC(CREDITS_LAYOUT_COUNT);
        break;
    case STATE_LOAD:
        PokestarBriefing_GetParties(work);
        PokestarBriefingSystem_InitCredits(&work->system, work, work->heapId);
        PokestarBriefingText_InitBG(&work->text, work->param->movie, work->heapId);
        PokestarBriefingSet_Init(&work->set, work->heapId, work->param->movie);
        PokestarBriefingCellActor_Init(&work->cellActor, work->heapId);
        PokestarBriefingText_LoadCreditsBG(&work->text, work->heapId, work->layout);
        PokestarBriefing_InitAudience(work, FALSE, work->heapId);
        PokestarBriefing_LoadCredits(work->param, &work->text, work->param->movie, work->heapId);
        PokestarBriefingText_CreateCreditsWindows(&work->text, work->heapId, work->layout);
        InfoWindow_Init(6, 15, work->param->gameData, work->heapId);
        GFL_NetSetIconScreen(FALSE, work->heapId);
        work->state = STATE_WAIT_PRINT;
        work->lastVBlank = OS_GetVBlankCount();
        work->text.scroll = -192;
        PokestarBriefingText_ShowCreditsWindows(&work->text);
        if ((work->text.line & 1) == 0) {
            GFL_BGSystemSetBGEnabled(1, TRUE);
            GFL_BGSystemSetBGEnabled(2, FALSE);
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, 0, 16);
        } else {
            GFL_BGSystemSetBGEnabled(1, FALSE);
            GFL_BGSystemSetBGEnabled(2, TRUE);
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG0, 0, 16);
        }
        break;
    case STATE_WAIT_PRINT:
        if (PrintQueue_Main(work->text.printQueue) == TRUE) {
            GFL_FadeSet(3, 16, 0, 2);
            work->state = STATE_WAIT_FADE_IN;
        }
        for (i = 0; i < work->text.windowCount; i++) {
            PrintWindow_Flush(&work->text.printWindows[i], work->text.printQueue);
        }
        break;
    case STATE_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            work->state = STATE_RUN;
        }
        PokestarBriefing_Update(work);
        PrintQueue_Main(work->text.printQueue);
        for (i = 0; i < work->text.windowCount; i++) {
            PrintWindow_Flush(&work->text.printWindows[i], work->text.printQueue);
        }
        break;
    case STATE_RUN:
        PokestarBriefing_Update(work);
        PokestarBriefing_CheckSkip(work);
        PokestarBriefing_RunCredits(work);
        PrintQueue_Main(work->text.printQueue);
        for (i = 0; i < work->text.windowCount; i++) {
            PrintWindow_Flush(&work->text.printWindows[i], work->text.printQueue);
        }
        break;
    case STATE_WAIT_VOICE:
        if (!PokemonVoice_IsPlaying(work->voice)) {
            work->state = STATE_FADE_OUT;
        }
        PokestarBriefing_Update(work);
        break;
    case STATE_FADE_OUT:
        GFL_FadeSet(3, 0, 16, 2);
        work->state = STATE_WAIT_FADE_OUT;
        PokestarBriefing_Update(work);
        break;
    case STATE_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning() && !GFL_SoundBGMIsFading()) {
            work->state = STATE_FREE;
        }
        PokestarBriefing_Update(work);
        break;
    case STATE_FREE:
        PokestarBriefingText_FreeCreditsWindows(&work->text);
        PokestarBriefingText_FreeCredits(&work->text);
        PokestarBriefing_FreeParties(work);
        InfoWindow_Exit();
        PokestarBriefingAudience_Free(&work->audience);
        PokestarBriefingCellActor_Free(&work->cellActor);
        PokestarBriefingSet_Free(&work->set);
        PokestarBriefingText_FreeBG(&work->text);
        PokestarBriefingSystem_Free(&work->system);
        return TRUE;
    case STATE_DONE:
        return TRUE;
    }
    return FALSE;
}

static BOOL PokestarBriefing_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_POKESTAR_BRIEFING);
    GFL_OvlUnload(OVERLAY_ID(168));
    return TRUE;
}

static void PokestarBriefing_ResetDisplay(void) {
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
}

static void PokestarBriefing_SetVRAM(void) {
    GFL_BGSystemSetVRAMBanks(&sPokestarBriefingVRAMConfig);
    GFL_BGSystemSetLCDConfig(&sPokestarBriefingLCDConfig);
}

// Runs what does not depend on the state, with the camera catching up on the frames that were dropped
static void PokestarBriefing_Update(PokestarBriefingWork *work) {
    u32 vblank = OS_GetVBlankCount();
    s32 frames = vblank - work->lastVBlank;

    work->lastVBlank = vblank;
    PokestarBriefingSystem_Update(&work->system, work->heapId);
    do {
        PokestarBriefingSet_StepCamera(&work->set, work->heapId);
    } while (--frames != 0);
    PokestarBriefingSet_Draw(&work->set, work->heapId, work->param->movie);
    PokestarBriefingCellActor_Update(&work->cellActor, work->heapId);
    PokestarBriefing_UpdateAudience(work);
    InfoWindow_Update();
}

static void PokestarBriefing_VBlank(TCB *tcb, void *data) {
    PokestarBriefingWork *work = data;

    PrintQueue_Main(work->text.printQueue);
    PrintWindow_Flush(&work->text.printWindows[0], work->text.printQueue);
    PrintWindow_Flush(&work->text.printWindows[1], work->text.printQueue);
    CellActorSystem_VBlank();
    GFL_BGSystemUpdate();
}

static void PokestarBriefing_CreditsVBlank(TCB *tcb, void *data) {
    PokestarBriefingWork *work = data;

    if (work->text.endScroll != 0) {
        G2_SetBG3Offset(0, work->text.endScroll);
    }
    G2_SetBG1Offset(0, work->text.scroll);
    G2_SetBG2Offset(0, work->text.scroll + 16);
    CellActorSystem_VBlank();
    GFL_BGSystemUpdate();
}

static void PokestarBriefingSystem_Init(PokestarBriefingSystem *system, PokestarBriefingWork *work, HeapID heapId) {
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_G3DSystemCreate(FALSE, 2, FALSE, 2, 0x1000, heapId, NULL);
    GFL_TextRndInitColorIndexLUT();
    system->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 4, 32);
    system->vblankTask = GFL_VBlankTCBAdd(PokestarBriefing_VBlank, work, 5);
    GFL_BGSystemSetDisplayLayout(1);
    GFL_BGSystemEnableEngines();
}

static void PokestarBriefingSystem_InitCredits(PokestarBriefingSystem *system, PokestarBriefingWork *work,
                                               HeapID heapId) {
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_G3DSystemCreate(FALSE, 2, FALSE, 2, 0x1000, heapId, NULL);
    GFL_TextRndInitColorIndexLUT();
    system->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 4, 32);
    system->vblankTask = GFL_VBlankTCBAdd(PokestarBriefing_CreditsVBlank, work, 5);
    GFL_BGSystemSetDisplayLayout(1);
    GFL_BGSystemEnableEngines();
}

static void PokestarBriefingSystem_Update(PokestarBriefingSystem *system, HeapID heapId) {
    GFL_TCBExManagerUpdate(system->tcbManager);
}

static void PokestarBriefingSystem_Free(PokestarBriefingSystem *system) {
    GFL_BGSystemSetDisplayLayout(1);
    GFL_BGSystemEnableEngines();
    GFL_TCBRemove(system->vblankTask);
    GFL_TCBExManagerFree(system->tcbManager);
    GFL_G3DSystemFree();
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void PokestarBriefingText_InitBG(PokestarBriefingText *text, s32 movie, HeapID heapId) {
    GFL_BGSystemCreateBG(1, &sPokestarBriefingTextBGSetup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(2, &sPokestarBriefingText2BGSetup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(3, &sPokestarBriefingFrameBGSetup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(5, &sPokestarBriefingSeatsBGSetup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(6, &sPokestarBriefingInfoBGSetup, BGMODE_TEXT);
    GFL_BGSystemLoadNCGRStatic(ARCID_PKWD_COUNT, FILE_TEXT_CHARS, 1, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_PKWD_COUNT, FILE_TEXT_SCREEN, 1, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_PKWD_COUNT, FILE_TEXT_CHARS, 2, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_PKWD_COUNT, FILE_TEXT_SCREEN, 2, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_PKWD_COUNT, FILE_PALETTE, 0, 0, 0, heapId);
    GFL_BGSystemLoadScript(3);
    GFL_BGSystemSetBGEnabled(3, FALSE);
    GFL_BGSystemSetBGEnabled(1, FALSE);
    GFL_BGSystemSetBGEnabled(2, FALSE);
    text->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    text->printQueue = PrintQueue_CreateDefault(heapId);
    text->unk1B4 = 1;
}

static void PokestarBriefingText_LoadCreditsBG(PokestarBriefingText *text, HeapID heapId, u32 layout) {
    GFL_BGSystemClearCharCore(1, 0x20, 0, heapId);
    GFL_BGSystemClearCharCore(2, 0x20, 0, heapId);
    GFL_BGSystemClearScript(1);
    GFL_BGSystemClearScript(2);
    GFL_BGSystemLoadNCLRDefault(ARCID_PKWD_COUNT, FILE_CREDITS_PALETTE, 0, 0, 0, heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_PKWD_COUNT, FILE_CREDITS_CHARS, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_PKWD_COUNT, sPokestarBriefingCreditsScreens[layout], 3, 0, 0, FALSE,
                                              heapId);
    GFL_BGSystemLoadScript(3);
    GFL_BGSystemSetBGEnabled(3, TRUE);
}

static void PokestarBriefingText_LoadCreditsScreen(PokestarBriefingText *text, HeapID heapId, u32 layout) {
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_PKWD_COUNT, sPokestarBriefingCreditsSideScreens[layout], 3, 0, 0,
                                              FALSE, heapId);
    GFL_BGSystemLoadScript(3);
}

static void PokestarBriefingText_LoadCreditsEndScreen(PokestarBriefingText *text, HeapID heapId) {
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_PKWD_COUNT, FILE_CREDITS_END_SCREEN, 3, 0, 0, FALSE, heapId);
}

static void PokestarBriefingText_FreeBG(PokestarBriefingText *text) {
    PrintQueue_Free(text->printQueue);
    GFL_FontFree(text->font);
}

static void PokestarBriefingText_LoadBriefing(PokestarBriefingText *text, s32 movie, PlayerInfo *playerInfo,
                                              HeapID heapId) {
    text->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_BRIEFING_MOVIE_00 + movie, heapId);
    text->lines[0] = GFL_StringBufCreate(304, heapId);
    text->lines[1] = GFL_StringBufCreate(304, heapId);
    text->empty = GFL_StringBufCreate(304, heapId);
    GFL_MessageDataLoadStringBuffer(text->messageData, LINE_END, text->empty);
    text->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    setPartyPokemonSpeciesNameToStringBuffer(text->wordSet, 0, PokemonParty_GetPkm(text->playerParty, 0));
    copyVarForText(text->wordSet, 1, playerInfo);
}

static void PokestarBriefingText_FreeBriefing(PokestarBriefingText *text) {
    GFL_StringBufFree(text->empty);
    GFL_StringBufFree(text->lines[1]);
    GFL_StringBufFree(text->lines[0]);
    GFL_WordSetSystemFree(text->wordSet);
    GFL_MessageDataFree(text->messageData);
}

static void PokestarBriefingText_SwapCredits(PokestarBriefingText *text, s32 a, s32 b) {
    StringBuf *stringBuffer = text->credits[a];

    text->credits[a] = text->credits[b];
    text->credits[b] = stringBuffer;
}

// Makes the actor the star, with the player's role and Pokémon in the actor's place, unless the studio's level is
// above the one that the movie asks for
static void PokestarBriefingText_SetStar(PokestarBriefingText *text, s32 level, s32 starLevel) {
    if (level <= starLevel) {
        PokestarBriefingText_SwapCredits(text, CREDIT_PLAYER_ROLE, CREDIT_ACTOR_NAME);
        PokestarBriefingText_SwapCredits(text, CREDIT_PLAYER_NAME, CREDIT_ACTOR_NAME_2);
        PokestarBriefingText_SwapCredits(text, CREDIT_MOVIE + 1, CREDIT_MOVIE + 0);
        PokestarBriefingText_SwapCredits(text, CREDIT_PLAYER_POKEMON + 0, CREDIT_ENEMY_POKEMON + 0);
        PokestarBriefingText_SwapCredits(text, CREDIT_PLAYER_POKEMON + 1, CREDIT_ENEMY_POKEMON + 1);
        PokestarBriefingText_SwapCredits(text, CREDIT_PLAYER_POKEMON + 2, CREDIT_ENEMY_POKEMON + 2);
        PokestarBriefingText_SwapCredits(text, CREDIT_PLAYER_POKEMON + 3, CREDIT_ENEMY_POKEMON + 3);
        PokestarBriefingText_SwapCredits(text, CREDIT_PLAYER_POKEMON + 4, CREDIT_ENEMY_POKEMON + 4);
        PokestarBriefingText_SwapCredits(text, CREDIT_PLAYER_POKEMON + 5, CREDIT_ENEMY_POKEMON + 5);
        text->swapped = TRUE;
    } else {
        text->swapped = FALSE;
    }
}

// The name that the credits give the player: the player's own, or an actor's in the last movie
static StringBuf *PokestarBriefing_CreatePlayerName(PokestarBriefingParam *param, HeapID heapId) {
    StringBuf *name;

    if (param->movie < MOVIE_NO_PLAYER) {
        name = copyTrainerNameToNewStringBuffer(param->playerInfo->name, heapId);
    } else {
        MessageData *messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_CAST_NAMES, HEAPID_TAIL(heapId));
        StringBuf *compressed;

        name = GFL_StringBufCreate(16, heapId);
        compressed = GFL_MessageDataLoadStringBufferNew(messageData, PokewoodCastNames_Text_PopRoxie);
        GFL_StringBufUncompress(name, compressed);
        GFL_StringBufFree(compressed);
        GFL_MessageDataFree(messageData);
    }
    return name;
}

static void PokestarBriefing_LoadCredits(PokestarBriefingParam *param, PokestarBriefingText *text, s32 movie,
                                         HeapID heapId) {
    u32 sex = getTrainerGender(param->playerInfo);
    PokestarSave *save = PokestarSave_Get(param->gameData);
    s32 i;
    s32 starLevel;
    MessageData *messageData;
    s32 actorName2;
    s32 actorName;
    StringBuf *stringBuffer;
    PokestarBriefingMovieFile *file;

    text->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_BRIEFING_COMMON, heapId);
    text->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    text->empty = GFL_MessageDataLoadStringBufferNew(text->messageData, PokewoodBriefingCommon_Text_Empty_327);
    text->unusedCreditsText =
        GFL_MessageDataLoadStringBufferNew(text->messageData, PokewoodBriefingCommon_Text_Empty_328);
    for (i = 0; i < 15; i++) {
        text->credits[CREDIT_MOVIE + i] = GFL_MessageDataLoadStringBufferNew(text->messageData, movie * 15 + i);
    }
    text->credits[CREDIT_SCREENPLAY] =
        GFL_MessageDataLoadStringBufferNew(text->messageData, PokewoodBriefingCommon_Text_Screenplay);
    text->credits[CREDIT_VFX] = GFL_MessageDataLoadStringBufferNew(text->messageData, PokewoodBriefingCommon_Text_Vfx);
    text->credits[CREDIT_ART] =
        GFL_MessageDataLoadStringBufferNew(text->messageData, PokewoodBriefingCommon_Text_PokestarStudiosArt);
    text->credits[CREDIT_DIRECTOR] =
        GFL_MessageDataLoadStringBufferNew(text->messageData, PokewoodBriefingCommon_Text_Director);
    text->credits[CREDIT_PLAYER_ROLE] =
        GFL_MessageDataLoadStringBufferNew(text->messageData, movie * 15 + PokewoodBriefingCommon_Text_Kid + sex);
    text->credits[CREDIT_PLAYER_NAME] = PokestarBriefing_CreatePlayerName(param, heapId);

    messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_CAST_NAMES, HEAPID_TAIL(heapId));
    actorName2 = 0;
    if (sex == GENDER_MALE) {
        actorName = PokewoodCastNames_Text_BrycenMan;
    } else {
        actorName2 = PokewoodCastNames_Text_Brycen_8;
        actorName = PokewoodCastNames_Text_BrycenMan_5;
    }
    text->credits[CREDIT_ACTOR_NAME] = GFL_StringBufCreate(16, heapId);
    text->credits[CREDIT_ACTOR_NAME_2] = GFL_StringBufCreate(16, heapId);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, actorName + movie);
    GFL_StringBufUncompress(text->credits[CREDIT_ACTOR_NAME], stringBuffer);
    GFL_StringBufFree(stringBuffer);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, actorName2 + movie);
    GFL_StringBufUncompress(text->credits[CREDIT_ACTOR_NAME_2], stringBuffer);
    GFL_StringBufFree(stringBuffer);
    GFL_MessageDataFree(messageData);

    file = GFL_ArcSystemReadHeapNew(ARCID_POKEWOOD_MOVIE, movie, HEAPID_TAIL(heapId));
    text->credits[CREDIT_DIRECTOR_NAME] = GFL_MessageDataLoadStringBufferNew(
        text->messageData, PokewoodBriefingCommon_Text_DavidPokench + file->director);
    starLevel = file->starLevel;
    GFL_HeapFree(file);

    for (i = 0; i < PokemonParty_GetPkmCount(text->playerParty); i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(text->playerParty, i);

        text->credits[CREDIT_PLAYER_POKEMON + i] = GFL_StringBufCreate(12, heapId);
        PokemonParty_GetParam(pkm, PKM_PARAM_NICKNAME, text->credits[CREDIT_PLAYER_POKEMON + i]);
    }
    setPartyPokemonSpeciesNameToStringBuffer(text->wordSet, 0, PokemonParty_GetPkm(text->playerParty, 0));
    for (i = 0; i < PokemonParty_GetPkmCount(text->enemyParty); i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(text->enemyParty, i);

        text->credits[CREDIT_ENEMY_POKEMON + i] = GFL_StringBufCreate(12, heapId);
        PokemonParty_GetParam(pkm, PKM_PARAM_NICKNAME, text->credits[CREDIT_ENEMY_POKEMON + i]);
    }

    stringBuffer = GFL_StringBufCreate(25, heapId);
    GFL_WordSetFormatStringBuffer(text->wordSet, stringBuffer, text->credits[CREDIT_PLAYER_ROLE]);
    GFL_StringBufFree(text->credits[CREDIT_PLAYER_ROLE]);
    text->credits[CREDIT_PLAYER_ROLE] = stringBuffer;
    PokestarBriefingText_SetStar(text, PokestarSave_GetLevelOfPoints(PokestarSave_GetLevelPoints(save)), starLevel);
}

static void PokestarBriefingText_FreeCredits(PokestarBriefingText *text) {
    s32 i;

    for (i = 0; i < CREDIT_COUNT; i++) {
        if (text->credits[i] != NULL) {
            GFL_StringBufFree(text->credits[i]);
        }
    }
    GFL_StringBufFree(text->unusedCreditsText);
    GFL_StringBufFree(text->empty);
    GFL_WordSetSystemFree(text->wordSet);
    GFL_MessageDataFree(text->messageData);
}

static void PokestarBriefingText_CreateBriefingWindows(PokestarBriefingText *text, HeapID heapId) {
    s32 i;

    text->windows[0] = BmpWindow_CreateDynamic(1, 2, 4, 28, 16, 0, TRUE);
    text->windows[1] = BmpWindow_CreateDynamic(2, 2, 4, 28, 16, 0, TRUE);
    for (i = 0; i < 2; i++) {
        PrintWindow_Init(&text->printWindows[i], text->windows[i]);
        GFL_BitmapFill(BmpWindow_GetBitmap(text->windows[i]), 0xee);
        BmpWindow_FlushMap(text->windows[i]);
        BmpWindow_FlushChar(text->windows[i]);
    }
    GFL_BGSystemLoadScript(1);
    GFL_BGSystemLoadScript(2);
}

static void PokestarBriefingText_FreeBriefingWindows(PokestarBriefingText *text) {
    BmpWindow_Free(text->windows[1]);
    BmpWindow_Free(text->windows[0]);
}

// Prints a string in a window, from its left or ending at the middle of the screen
static void PokestarBriefingText_Print(PokestarBriefingText *text, s32 window, StringBuf *stringBuffer,
                                       u32 rightAligned) {
    s32 x = 0;

    if (rightAligned == TRUE) {
        x = 120 - GFL_FontGetBlockWidth(stringBuffer, text->font, 0);
    }
    PrintWindow_Print(&text->printWindows[window], text->printQueue, x, 0, stringBuffer, text->font,
                      PRINT_COLOR(1, 2, 0));
}

// The string of a line of the credits, or NULL if it has none
static StringBuf *PokestarBriefingText_GetCredit(PokestarBriefingText *text, u32 line) {
    u32 source = sPokestarBriefingCreditSources[line];
    StringBuf *stringBuffer;
    int slot;

    switch (source) {
    case SOURCE_PLAYER_ROLE:
        stringBuffer = text->credits[CREDIT_PLAYER_ROLE];
        break;
    case SOURCE_PLAYER_NAME:
        stringBuffer = text->credits[CREDIT_PLAYER_NAME];
        break;
    case SOURCE_ACTOR_NAME:
        stringBuffer = text->credits[CREDIT_ACTOR_NAME];
        break;
    case SOURCE_ACTOR_NAME_2:
        stringBuffer = text->credits[CREDIT_ACTOR_NAME_2];
        break;
    case SOURCE_PLAYER_POKEMON + 0:
    case SOURCE_PLAYER_POKEMON + 1:
    case SOURCE_PLAYER_POKEMON + 2:
    case SOURCE_PLAYER_POKEMON + 3:
    case SOURCE_PLAYER_POKEMON + 4:
    case SOURCE_PLAYER_POKEMON + 5:
        slot = source - SOURCE_PLAYER_POKEMON;
        stringBuffer = text->credits[CREDIT_PLAYER_POKEMON + slot];
        break;
    case SOURCE_ENEMY_POKEMON + 0:
    case SOURCE_ENEMY_POKEMON + 1:
    case SOURCE_ENEMY_POKEMON + 2:
    case SOURCE_ENEMY_POKEMON + 3:
    case SOURCE_ENEMY_POKEMON + 4:
    case SOURCE_ENEMY_POKEMON + 5:
        slot = source - SOURCE_ENEMY_POKEMON;
        stringBuffer = text->credits[CREDIT_ENEMY_POKEMON + slot];
        break;
    case SOURCE_STAR_NAME:
        if (text->swapped) {
            stringBuffer = text->credits[CREDIT_ACTOR_NAME_2];
        } else {
            stringBuffer = text->credits[CREDIT_PLAYER_NAME];
        }
        break;
    default:
        stringBuffer = text->credits[source];
        if (GFL_StringBufCmp(stringBuffer, text->empty) == TRUE) {
            stringBuffer = NULL;
        }
        break;
    }
    return stringBuffer;
}

static void PokestarBriefingText_PrintCredit(PokestarBriefingText *text, s32 window, u32 line, u32 rightAligned,
                                             HeapID heapId) {
    StringBuf *stringBuffer = PokestarBriefingText_GetCredit(text, line);

    if (stringBuffer != NULL) {
        PokestarBriefingText_Print(text, window, stringBuffer, rightAligned);
    }
}

// Makes a window for each line of the credits that has text and prints it: the first 62 tiles on BG 1, the rest on
// BG 2
static void PokestarBriefingText_CreateCreditsWindows(PokestarBriefingText *text, HeapID heapId, u32 layout) {
    int count = 0;
    s32 y = 5;
    s32 i;
    const PokestarBriefingCreditsLine *lines = sPokestarBriefingCreditsBoth;

    if (layout == CREDITS_RIGHT) {
        lines = sPokestarBriefingCreditsRight;
        PokestarBriefing_SetCreditsWindow(CREDITS_WINDOW_RIGHT);
    } else if (layout == CREDITS_LEFT) {
        lines = sPokestarBriefingCreditsLeft;
        PokestarBriefing_SetCreditsWindow(CREDITS_WINDOW_LEFT);
    }
    for (i = 0; lines[i].line != CREDITS_END; i++) {
        if (lines[i].line < CREDITS_SPACE) {
            if (PokestarBriefingText_GetCredit(text, lines[i].line) != NULL) {
                if (y <= 62) {
                    text->windows[count] = BmpWindow_CreateDynamic(1, lines[i].x, y, 15, 2, 0, TRUE);
                } else {
                    text->windows[count] = BmpWindow_CreateDynamic(2, lines[i].x, y - 62, 15, 2, 0, TRUE);
                }
                PrintWindow_Init(&text->printWindows[count], text->windows[count]);
                GFL_BitmapFill(BmpWindow_GetBitmap(text->windows[count]), 0);
                PokestarBriefingText_PrintCredit(text, count, lines[i].line, lines[i].rightAligned, heapId);
                count++;
                y += lines[i].height;
            }
        } else if (lines[i].line == CREDITS_SPACE) {
            y += lines[i].height;
        }
    }
    text->windowCount = count;
    text->height = y;
    GFL_BGSystemLoadScript(1);
    GFL_BGSystemLoadScript(2);
}

static void PokestarBriefingText_FreeCreditsWindows(PokestarBriefingText *text) {
    s32 i;

    for (i = 0; i < text->windowCount; i++) {
        BmpWindow_Free(text->windows[i]);
    }
}

static void PokestarBriefingSet_Init(PokestarBriefingSet *set, HeapID heapId, s32 movie) {
    s32 first;

    set->manager = GFL_G3DManagerCreate(sPokestarBriefingScenes[movie].resourceCount,
                                        sPokestarBriefingScenes[movie].actorCount, heapId);
    set->scene = GFL_G3DManagerNewScene(set->manager, &sPokestarBriefingScenes[movie]);
    first = GFL_G3DManagerGetSceneFirstActorIdx(set->manager, set->scene);
    GFL_G3DActorBindAnim(GFL_G3DManagerGetActor(set->manager, first), 0);
    set->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, 0x399, 0xf97, 0x159a, 0, FX32_ONE, 512 * FX32_ONE,
                                      0, &sPokestarBriefingCameraPosition, &sPokestarBriefingCameraUp,
                                      &sPokestarBriefingCameraTarget, heapId);
    set->curve = GFL_G3DCurveLoadFileAll(heapId, ARCID_PKWD_COUNT, FILE_CAMERA);
    set->light = GFL_G3DLightCreate(&sPokestarBriefingLightList, heapId);
    GFL_G3DLightFlush(set->light);
    GFL_BGSystemSet3DBGPriority(3);
    G3X_AntiAlias(TRUE);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(TRUE);
}

static void PokestarBriefingSet_StepCamera(PokestarBriefingSet *set, HeapID heapId) {
    GFL_G3DCurveFrameStep(set->curve, FX32_ONE);
}

static void PokestarBriefingSet_Draw(PokestarBriefingSet *set, HeapID heapId, int movie) {
    s32 first = GFL_G3DManagerGetSceneFirstActorIdx(set->manager, set->scene);
    s32 i;

    GFL_G3DCurveApplyCamera(set->camera, set->curve);
    GFL_G3DCameraFlush(set->camera);
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    for (i = 0; i < sPokestarBriefingScenes[movie].actorCount; i++) {
        GFL_G3DSystemDrawObj(GFL_G3DManagerGetActor(set->manager, first + i), &sPokestarBriefingSetMatrix);
    }
    GFL_G3DSystemRequestSwapBuffers();
    for (i = 0; i < sPokestarBriefingScenes[movie].actorCount; i++) {
        GFL_G3DActorStepAnimFrameLoop(GFL_G3DManagerGetActor(set->manager, first + i), 0, FX32_ONE);
    }
}

static void PokestarBriefingSet_Free(PokestarBriefingSet *set) {
    GFL_G3DCurveFree(set->curve);
    GFL_G3DCameraFree(set->camera);
    GFL_G3DLightFree(set->light);
    GFL_G3DManagerDeleteScene(set->manager, set->scene);
    GFL_G3DManagerFree(set->manager);
}

static void PokestarBriefingCellActor_Init(PokestarBriefingCellActor *cellActor, HeapID heapId) {
    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sPokestarBriefingVRAMConfig, heapId);
    cellActor->unit = CellActorUnit_Create(64, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
}

static void PokestarBriefingCellActor_Update(PokestarBriefingCellActor *cellActor, HeapID heapId) {
    CellActorSystem_Draw();
}

static void PokestarBriefingCellActor_Free(PokestarBriefingCellActor *cellActor) {
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
}

// Shows the lines of the briefing one after the other. A line slides in as it fades in and waits for the A Button
// or for the text speed's time
static void PokestarBriefing_RunBriefing(PokestarBriefingWork *work) {
    switch (work->step) {
    case BRIEFING_START:
        GFL_BGSystemSetBGEnabled(1, TRUE);
        GFL_BGSystemSetBGEnabled(2, FALSE);
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, 0, 16);
        work->step = BRIEFING_WAIT;
        break;
    case BRIEFING_WAIT:
        work->text.timer++;
        if (work->text.timer == 60) {
            work->step = BRIEFING_FADE_OUT_BLANK;
        }
        break;
    case BRIEFING_FADE_OUT_BLANK:
        work->text.alpha++;
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, 0, 16 - work->text.alpha);
        if (work->text.alpha == 8) {
            work->step = BRIEFING_WAIT_BLANK;
            work->text.alpha = 0;
            work->text.timer = 0;
        }
        break;
    case BRIEFING_WAIT_BLANK:
        if (work->text.timer++ > 30) {
            work->step = BRIEFING_START_LINE;
        }
        break;
    case BRIEFING_START_LINE:
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, 0, 8);
        work->step = BRIEFING_FADE_IN_LINE;
        break;
    case BRIEFING_FADE_IN_LINE:
        work->text.alpha++;
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, work->text.alpha, 8);
        G2_SetBG1Offset((16 - work->text.alpha) / 2, 0);
        if (work->text.alpha == 16) {
            work->step = BRIEFING_SHOW_LINE;
        }
        break;
    case BRIEFING_SHOW_LINE:
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) || ++work->text.timer > work->lineWait) {
            work->step = BRIEFING_FADE_OUT_LINE;
            work->text.timer = 0;
        }
        break;
    case BRIEFING_FADE_OUT_LINE:
        work->text.alpha--;
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, work->text.alpha, 8);
        G2_SetBG1Offset(-(16 - work->text.alpha) / 2, 0);
        if (work->text.alpha == 0) {
            work->step = BRIEFING_NEXT_LINE;
        }
        break;
    case BRIEFING_NEXT_LINE:
        work->text.line++;
        if (PokestarBriefing_IsLastLine(work)) {
            work->state = STATE_WAIT_VOICE;
        } else {
            work->step = BRIEFING_WAIT_PRINT;
            PokestarBriefingText_PrintLine(&work->text, work->text.line, work->sex);
        }
        break;
    case BRIEFING_WAIT_PRINT:
        if (PrintQueue_IsEmpty(work->text.printQueue) == TRUE) {
            work->step = BRIEFING_START_LINE;
        }
        break;
    }
}

// Has window 1 cover the screen between the letterbox bars, with every plane and the blending in it
static void PokestarBriefing_InitWindow(void) {
    G2_SetWnd1InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                              GX_WND_PLANEMASK_OBJ,
                          TRUE);
    G2_SetWndOutsidePlane(0, FALSE);
    GX_SetVisibleWnd(GX_WNDMASK_W1);
    G2_SetWnd1Position(0, 16, 255, 176);
    G2_SetWnd0Position(0, 16, 255, 176);
}

// Has window 0 cover the half of the screen where the credits are, without BG 3 in it
static void PokestarBriefing_SetCreditsWindow(u32 side) {
    G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ,
                          TRUE);
    GX_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
    if (side == CREDITS_WINDOW_RIGHT) {
        G2_SetWnd0Position(136, 16, 255, 176);
    } else {
        G2_SetWnd0Position(0, 16, 120, 176);
    }
}

// Prints a line of the briefing in the middle of its window
static void PokestarBriefingText_PrintLine(PokestarBriefingText *text, s32 line, u32 sex) {
    StringBuf *stringBuffer;
    u8 height;

    if (sex == GENDER_MALE) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(text->messageData, line);
    } else {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(text->messageData, line + LINE_COUNT);
    }
    GFL_WordSetFormatStringBuffer(text->wordSet, text->lines[0], stringBuffer);
    GFL_StringBufFree(stringBuffer);
    height = text->lineHeights[line];
    GFL_BitmapFill(BmpWindow_GetBitmap(text->windows[0]), 0xee);
    PrintWindow_Print(&text->printWindows[0], text->printQueue, 0, (128 - height * 16) / 2, text->lines[0], text->font,
                      PRINT_COLOR(1, 2, 14));
}

static void PokestarBriefingText_CountLines(PokestarBriefingText *text, u32 sex) {
    s32 i;

    for (i = 0; i < LINE_COUNT; i++) {
        StringBuf *stringBuffer;

        if (sex == GENDER_MALE) {
            stringBuffer = GFL_MessageDataLoadStringBufferNew(text->messageData, i);
        } else {
            stringBuffer = GFL_MessageDataLoadStringBufferNew(text->messageData, i + LINE_COUNT);
        }
        text->lineHeights[i] = GFL_FontGetLineCount(stringBuffer);
        GFL_StringBufFree(stringBuffer);
    }
}

// Whether the briefing has no line left, which the message that ends it shows
static BOOL PokestarBriefing_IsLastLine(PokestarBriefingWork *work) {
    s32 line = work->text.line;
    s32 buffer = line % 2;

    if (work->sex == GENDER_MALE) {
        GFL_MessageDataLoadStringBuffer(work->text.messageData, line, work->text.lines[buffer]);
    } else {
        GFL_MessageDataLoadStringBuffer(work->text.messageData, line + LINE_COUNT, work->text.lines[buffer]);
    }
    return GFL_StringBufCmp(work->text.lines[buffer], work->text.empty);
}

static void PokestarBriefingAudience_Init(PokestarBriefingAudience *audience, HeapID heapId) {
    s32 i;

    audience->arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, heapId);
    audience->unit = CellActorUnit_Create(SEAT_COUNT, 1, heapId);
    audience->chars = CellActorSystem_LoadChars(audience->arc, FILE_AUDIENCE_CHARS, FALSE, 1, heapId);
    audience->cellAnims =
        CellActorSystem_LoadCellAnims(audience->arc, FILE_AUDIENCE_CELLS, FILE_AUDIENCE_ANIMS, heapId);
    audience->palette = CellActorSystem_LoadPlttRange(audience->arc, FILE_AUDIENCE_PALETTE, 1, 0, 0, 4, heapId);
    for (i = 0; i < SEAT_COUNT; i++) {
        CellActorSetup base = sPokestarBriefingAudienceSetup;
        CellActorSetup setup = base;

        setup.x = sPokestarBriefingSeats[i].x;
        setup.y = sPokestarBriefingSeats[i].y;
        setup.priority = 128 - i;
        audience->actors[i] = CellActor_Create(audience->unit, audience->chars, audience->palette, audience->cellAnims,
                                               &setup, CELL_ACTOR_SURFACE_SUB, heapId);
        CellActor_SetAutoAnim(audience->actors[i], FALSE);
        CellActor_SetVisible(audience->actors[i], TRUE);
        CellActor_SetPalette(audience->actors[i], sPokestarBriefingSeats[i].palette, 1);
    }
    PokestarBriefingAudience_LoadPalettes(audience, heapId);
}

static void PokestarBriefingAudience_Free(PokestarBriefingAudience *audience) {
    s32 i;

    // The characters are left to CellActorSystem's own teardown
    PokestarBriefingAudience_FreePalettes(audience);
    for (i = 0; i < SEAT_COUNT; i++) {
        if (audience->actors[i] != NULL) {
            CellActor_Delete(audience->actors[i]);
            audience->actors[i] = NULL;
        }
    }
    CellActorSystem_FreeCellAnims(audience->cellAnims);
    CellActorSystem_FreePltt(audience->palette);
    if (audience->unit != NULL) {
        CellActorUnit_Delete(audience->unit);
    }
    GFL_ArcToolFree(audience->arc);
}

static u32 PokestarBriefingAudience_IsSeatTaken(u32 seats, u32 seat) {
    return (seats >> seat) & 1;
}

static void PokestarBriefingAudience_TakeSeat(u32 *seats, u32 seat) {
    *seats |= 1 << seat;
}

static void PokestarBriefingAudience_HideEmptySeats(PokestarBriefingAudience *audience, u32 seats) {
    s32 i;

    for (i = 0; i < SEAT_COUNT; i++) {
        if (!PokestarBriefingAudience_IsSeatTaken(seats, i)) {
            PokestarBriefingAudience_SetVisible(audience, i, FALSE);
            PokestarBriefingAudience_SetSequence(audience, i, AUDIENCE_SIT);
        }
    }
}

// Seats an audience of count at random, and returns its seats
static u32 PokestarBriefingAudience_PickSeats(PokestarBriefingAudience *audience, s32 count) {
    u32 seats = 0;
    s32 taken = 0;

    while (taken != count) {
        u32 seat = GFL_RandomLC(SEAT_COUNT);

        if (!PokestarBriefingAudience_IsSeatTaken(seats, seat)) {
            PokestarBriefingAudience_SetVisible(audience, seat, TRUE);
            PokestarBriefingAudience_SetSequence(audience, seat, AUDIENCE_SIT);
            PokestarBriefingAudience_TakeSeat(&seats, seat);
            taken++;
        }
    }
    PokestarBriefingAudience_HideEmptySeats(audience, seats);
    return seats;
}

static void PokestarBriefingAudience_SetDelays(PokestarBriefingAudience *audience, u32 seats) {
    s32 i;

    for (i = 0; i < SEAT_COUNT; i++) {
        if ((seats >> i) & 1) {
            audience->delays[i] = GFL_RandomLC(90);
        }
    }
}

static void PokestarBriefing_InitAudience(PokestarBriefingWork *work, BOOL pickSeats, HeapID heapId) {
    PokestarBriefingAudience_Init(&work->audience, heapId);
    if (pickSeats == TRUE) {
        work->param->audience = PokestarBriefingAudience_PickSeats(&work->audience, work->param->audienceCount);
    } else {
        PokestarBriefingAudience_HideEmptySeats(&work->audience, work->param->audience);
    }
    PokestarBriefingAudience_SetDelays(&work->audience, work->param->audience);
    GFL_BGSystemSetBGEnabled(4, FALSE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemSetBGEnabled(7, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemLoadArcNCGRStatic(work->audience.arc, FILE_AUDIENCE_BG_CHARS, 5, 0, 0x400, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(work->audience.arc, FILE_AUDIENCE_BG_SCREEN, 5, 0, 0, FALSE, heapId);
    GFL_G2DIOLoadArcNCLRDefault(work->audience.arc, FILE_AUDIENCE_BG_PALETTE, 4, 0, 0xe0, heapId);
}

static void PokestarBriefingAudience_SetVisible(PokestarBriefingAudience *audience, s32 seat, BOOL visible) {
    CellActor_SetVisible(audience->actors[seat], visible);
}

static void PokestarBriefingAudience_SetSequence(PokestarBriefingAudience *audience, s32 seat, u32 sequence) {
    CellActor_SetSequence(audience->actors[seat], sequence);
    CellActor_SetPalette(audience->actors[seat], sPokestarBriefingSeats[seat].palette, 1);
}

static void PokestarBriefingAudience_SetAllSequences(PokestarBriefingAudience *audience, u32 sequence, u32 seats) {
    s32 i;

    for (i = 0; i < SEAT_COUNT; i++) {
        if (PokestarBriefingAudience_IsSeatTaken(seats, i)) {
            PokestarBriefingAudience_SetSequence(audience, i, sequence);
        }
    }
}

// Plays the sound of a reaction, which depends on whether more than half of the seats are taken
static void PokestarBriefingAudience_PlaySE(u32 count, s32 sequence) {
    if (count < 12) {
        if (sPokestarBriefingAudienceSE[sequence][0] != 0) {
            GFL_SoundSEPlay(sPokestarBriefingAudienceSE[sequence][0]);
        }
    } else {
        if (sPokestarBriefingAudienceSE[sequence][1] != 0) {
            GFL_SoundSEPlay(sPokestarBriefingAudienceSE[sequence][1]);
        }
    }
}

static void PokestarBriefingAudience_LoadPalettes(PokestarBriefingAudience *audience, HeapID heapId) {
    NNSG2dPaletteData *objPalette;
    NNSG2dPaletteData *bgPalette;
    void *file;

    audience->objPalettes =
        GFL_HeapAllocate(heapId, AUDIENCE_OBJ_PALETTE_SIZE * AUDIENCE_PALETTE_FRAMES, FALSE, "pkwd_briefing.c", 2881);
    MI_CpuFill8(audience->objPalettes, 0, AUDIENCE_OBJ_PALETTE_SIZE * AUDIENCE_PALETTE_FRAMES);
    audience->bgPalettes =
        GFL_HeapAllocate(heapId, AUDIENCE_BG_PALETTE_SIZE * AUDIENCE_PALETTE_FRAMES, FALSE, "pkwd_briefing.c", 2884);
    MI_CpuFill8(audience->bgPalettes, 0, AUDIENCE_BG_PALETTE_SIZE * AUDIENCE_PALETTE_FRAMES);

    file = GFL_G2DIOReadNCLRArc(audience->arc, FILE_AUDIENCE_PALETTE, &objPalette, heapId);
    MI_CpuCopy8(objPalette->pRawData, audience->objPalettes, AUDIENCE_OBJ_PALETTE_SIZE * AUDIENCE_PALETTE_FRAMES);
    GFL_HeapFree(file);
    file = GFL_G2DIOReadNCLRArc(audience->arc, FILE_AUDIENCE_BG_PALETTE, &bgPalette, heapId);
    MI_CpuCopy8(bgPalette->pRawData, audience->bgPalettes, AUDIENCE_BG_PALETTE_SIZE * AUDIENCE_PALETTE_FRAMES);
    GFL_HeapFree(file);
}

static void PokestarBriefingAudience_FreePalettes(PokestarBriefingAudience *audience) {
    if (audience->objPalettes != NULL) {
        GFL_HeapFree(audience->objPalettes);
        audience->objPalettes = NULL;
    }
    if (audience->bgPalettes != NULL) {
        GFL_HeapFree(audience->bgPalettes);
        audience->bgPalettes = NULL;
    }
}

static void PokestarBriefingAudience_SetPalettes(PokestarBriefingAudience *audience, s32 frame) {
    GXS_LoadOBJPltt(&audience->objPalettes[frame * AUDIENCE_OBJ_PALETTE_SIZE], 0, AUDIENCE_OBJ_PALETTE_SIZE);
    GXS_LoadBGPltt(&audience->bgPalettes[frame * AUDIENCE_BG_PALETTE_SIZE], 0, AUDIENCE_BG_PALETTE_SIZE);
}

// Steps the palettes' animation every 5 frames. A pattern plays a random number of times, then another is picked
static void PokestarBriefingAudience_UpdatePalettes(PokestarBriefingAudience *audience) {
    audience->timer++;
    if (audience->timer > 4) {
        audience->timer = 0;
        audience->frame++;
        if (audience->frame >= sPokestarBriefingPatterns[audience->pattern].length) {
            audience->frame = 0;
            audience->repeat--;
            if (audience->repeat <= 0) {
                PokestarBriefingAudience_SetPattern(audience,
                                                    PokestarBriefingAudience_PickPattern(audience, audience->pattern));
                audience->repeat =
                    PokestarBriefingAudience_Random(audience, sPokestarBriefingPatterns[audience->pattern].repeatMax) +
                    1;
            }
        }
        PokestarBriefingAudience_SetPalettes(audience,
                                             sPokestarBriefingPatternFrames[audience->pattern][audience->frame]);
    }
}

static void PokestarBriefingAudience_SetPattern(PokestarBriefingAudience *audience, s32 pattern) {
    audience->pattern = pattern;
    audience->timer = 0;
    audience->frame = 0;
}

// A pattern other than the given one: a random one, or after ten tries the next one
static s32 PokestarBriefingAudience_PickPattern(PokestarBriefingAudience *audience, s32 pattern) {
    BOOL found = FALSE;
    s32 i;
    s32 next;

    for (i = 0; i < 10; i++) {
        next = PokestarBriefingAudience_Random(audience, AUDIENCE_PATTERN_COUNT);
        if (next != pattern) {
            found = TRUE;
            break;
        }
    }
    if (!found) {
        next = pattern + 1;
        if (next > AUDIENCE_PATTERN_COUNT - 1) {
            next = 0;
        }
    }
    return next;
}

static u32 PokestarBriefingAudience_Random(PokestarBriefingAudience *audience, u32 max) {
    return GFL_RandomLC(max);
}

// Starts each member of the audience moving once its delay is over
static void PokestarBriefing_UpdateAudience(PokestarBriefingWork *work) {
    s32 i;

    for (i = 0; i < SEAT_COUNT; i++) {
        if (PokestarBriefingAudience_IsSeatTaken(work->param->audience, i)) {
            if (work->audience.delays[i] != 0) {
                work->audience.delays[i]--;
            } else {
                CellActor_SetAutoAnim(work->audience.actors[i], TRUE);
            }
        }
    }
    PokestarBriefingAudience_UpdatePalettes(&work->audience);
}

// Scrolls the credits by, then has the audience react to the movie
static void PokestarBriefing_RunCredits(PokestarBriefingWork *work) {
    switch (work->step) {
    case CREDITS_START:
        work->step = CREDITS_START_2;
        break;
    case CREDITS_START_2:
        work->step = CREDITS_FADE_OUT_BLANK;
        break;
    case CREDITS_FADE_OUT_BLANK:
        work->text.alpha++;
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, 0, 16 - work->text.alpha);
        if (work->text.alpha == 8) {
            work->step = CREDITS_WAIT_BLANK;
            work->text.alpha = 0;
            work->text.timer = 0;
        }
        break;
    case CREDITS_WAIT_BLANK:
        if (work->text.timer++ > 30) {
            work->step = CREDITS_SHOW;
        }
        break;
    case CREDITS_SHOW:
        if ((work->text.line & 1) == 0) {
            GFL_BGSystemSetBGEnabled(1, TRUE);
            GFL_BGSystemSetBGEnabled(2, FALSE);
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, 0, 8);
        } else {
            GFL_BGSystemSetBGEnabled(1, FALSE);
            GFL_BGSystemSetBGEnabled(2, TRUE);
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG0, 0, 8);
        }
        work->step = CREDITS_FADE_IN;
        break;
    case CREDITS_FADE_IN:
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, GX_PLANEMASK_BG0 | GX_PLANEMASK_BG2,
                           work->text.alpha, 8);
        work->text.alpha++;
        if (work->text.alpha == 16) {
            work->step = CREDITS_SCROLL;
        }
        break;
    case CREDITS_SCROLL:
        PokestarBriefingText_ShowCreditsWindows(&work->text);
        work->text.scroll++;
        PokestarBriefing_ScrollCredits(work, work->text.scroll, work->layout, work->heapId);
        GFL_BGSystemSetBGEnabled(2, TRUE);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        PokestarBriefing_CheckCreditsEnd(work);
        break;
    case CREDITS_STOP_MUSIC:
        if (work->text.timer == 0) {
            GFL_SoundBGMRequestChange(SEQ_BGM_SILENCE_FIELD, 0xffff, 100, 95);
            work->text.timer++;
        } else if (work->text.timer == 90) {
            work->step = CREDITS_REACT;
            work->text.timer = 0;
        } else {
            work->text.timer++;
        }
        break;
    case CREDITS_REACT:
        PokestarBriefing_React(work, work->param->setup);
        PokestarBriefingText_LoadCreditsEndScreen(&work->text, work->heapId);
        GX_SetVisibleWnd(GX_WNDMASK_W1);
        G2_SetBG3Offset(0, 0);
        work->step = CREDITS_WAIT_REACTION;
        break;
    case CREDITS_WAIT_REACTION:
        work->text.timer++;
        if (work->text.timer > 90) {
            work->step = CREDITS_FINISH;
        }
        break;
    case CREDITS_FINISH:
        work->state = STATE_WAIT_VOICE;
        break;
    }
}

// Has the audience react to how the movie's battle went
static void PokestarBriefing_React(PokestarBriefingWork *work, BattleSetup *setup) {
    u32 result = STUDIO_ENDING_FLOP;

    if (setup != NULL) {
        result = setup->studioEnding;
    }
    switch (result) {
    case STUDIO_ENDING_FLOP:
        PokestarBriefingAudience_SetAllSequences(&work->audience, AUDIENCE_REACT_FLOP, work->param->audience);
        PokestarBriefingAudience_PlaySE(work->param->audienceCount, AUDIENCE_REACT_FLOP);
        break;
    case STUDIO_ENDING_HIT:
        PokestarBriefingAudience_SetAllSequences(&work->audience, AUDIENCE_REACT_HIT, work->param->audience);
        PokestarBriefingAudience_PlaySE(work->param->audienceCount, AUDIENCE_REACT_HIT);
        break;
    case STUDIO_ENDING_STRANGE:
        PokestarBriefingAudience_SetAllSequences(&work->audience, AUDIENCE_REACT_STRANGE, work->param->audience);
        PokestarBriefingAudience_PlaySE(work->param->audienceCount, AUDIENCE_REACT_STRANGE);
        break;
    }
}

// Ends the scroll once the credits are past: at once when they are on one side, where the audience has reacted by
// then
static void PokestarBriefing_CheckCreditsEnd(PokestarBriefingWork *work) {
    if (work->layout == CREDITS_BOTH) {
        if (work->text.scroll >= work->text.height * 8 + 128) {
            work->step = CREDITS_STOP_MUSIC;
            work->text.timer = 0;
        }
    } else {
        if (work->text.scroll >= work->text.height * 8 + 320) {
            work->step = CREDITS_FINISH;
            work->text.timer = 0;
        }
    }
}

// Puts the windows of the credits that the scroll is coming to on their BGs' screens, which are two screens high
// and are filled anew at the points where the scroll wraps around
static void PokestarBriefingText_ShowCreditsWindows(PokestarBriefingText *text) {
    s32 clearMode = CREDITS_CLEAR_NONE;
    s32 i;

    switch (text->scroll) {
    case -192:
        clearMode = CREDITS_CLEAR_BG1_BOTTOM_AND_BG2;
        break;
    case 0:
        clearMode = CREDITS_CLEAR_BG2;
        break;
    case 256:
        clearMode = CREDITS_CLEAR_BG1_TOP_AND_BG2_BOTTOM;
        break;
    case 512:
        clearMode = CREDITS_CLEAR_BG1;
        break;
    case 768:
        clearMode = CREDITS_CLEAR_BG1_AND_BG2_TOP;
        break;
    }
    if (clearMode != CREDITS_CLEAR_NONE) {
        for (i = 0; i < text->windowCount; i++) {
            BmpWindow_FlushMap(text->windows[i]);
        }
        switch (clearMode) {
        case CREDITS_CLEAR_BOTH:
            GFL_BGSystemFillScriptArea(1, 0, 0, 0, 32, 64, 0);
            GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 64, 0);
            break;
        case CREDITS_CLEAR_BG1_BOTTOM_AND_BG2:
            GFL_BGSystemFillScriptArea(1, 0, 0, 32, 32, 32, 0);
            GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 64, 0);
            break;
        case CREDITS_CLEAR_BG2:
            GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 64, 0);
            break;
        case CREDITS_CLEAR_BG1_TOP_AND_BG2_BOTTOM:
            GFL_BGSystemFillScriptArea(1, 0, 0, 0, 32, 32, 0);
            GFL_BGSystemFillScriptArea(2, 0, 0, 32, 32, 32, 0);
            break;
        case CREDITS_CLEAR_BG1:
            GFL_BGSystemFillScriptArea(1, 0, 0, 0, 32, 64, 0);
            break;
        case CREDITS_CLEAR_BG1_AND_BG2_TOP:
            GFL_BGSystemFillScriptArea(1, 0, 0, 0, 32, 64, 0);
            GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 32, 0);
            break;
        }
        GFL_BGSystemLoadScript(1);
        GFL_BGSystemLoadScript(2);
    }
}

// What the scroll of the credits sets off near their end: the picture of BG 3 scrolls along with them, and when
// the credits are on one side, the frame changes and the music stops, and then the audience reacts
static void PokestarBriefing_ScrollCredits(PokestarBriefingWork *work, s32 scroll, u32 layout, HeapID heapId) {
    s32 end = work->text.height * 8 - 128;

    if (scroll > end) {
        work->text.endScroll = work->text.scroll - end;
    }
    if (scroll == end + 234 && layout != CREDITS_BOTH) {
        PokestarBriefingText_LoadCreditsScreen(&work->text, heapId, layout);
        GFL_SoundBGMRequestChange(SEQ_BGM_SILENCE_FIELD, 0xffff, 100, 95);
    }
    if (scroll == end + 298 && layout != CREDITS_BOTH) {
        PokestarBriefing_React(work, work->param->setup);
    }
}

// How long a line of the briefing stays for the text speed: 12 seconds when it is slow, 8 for normal, 4 for fast
static s32 PokestarBriefing_GetLineWait(PokestarBriefingWork *work) {
    s32 wait = TextSpeed_GetCurrentWait();

    if (wait >= TextSpeed_GetWait(0)) {
        return 720;
    }
    if (wait >= TextSpeed_GetWait(1)) {
        return 480;
    }
    return 240;
}
