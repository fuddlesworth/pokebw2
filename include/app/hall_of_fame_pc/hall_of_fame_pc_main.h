#ifndef POKEBW2_APP_HALL_OF_FAME_PC_HALL_OF_FAME_PC_MAIN_H
#define POKEBW2_APP_HALL_OF_FAME_PC_HALL_OF_FAME_PC_MAIN_H

#include "types.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/rtc.h"
#include "struct_decls.h"
#include "system/save_data/save_data_hall_of_fame.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The Hall of Fame PC's work and its set-up, in hall_of_fame_pc_main.c (a guessed name). Our names

// The actors: two sets of a team's Pokémon, of which one is shown while the next page's is loaded, and the buttons
enum {
    HALL_OF_FAME_PC_OBJ_POKEMON_A,
    HALL_OF_FAME_PC_OBJ_POKEMON_B = HALL_OF_FAME_PC_OBJ_POKEMON_A + HALL_OF_FAME_TEAM_SIZE,
    HALL_OF_FAME_PC_OBJ_ARROW_LEFT = HALL_OF_FAME_PC_OBJ_POKEMON_B + HALL_OF_FAME_TEAM_SIZE,
    HALL_OF_FAME_PC_OBJ_ARROW_RIGHT,
    HALL_OF_FAME_PC_OBJ_CLOSE,
    HALL_OF_FAME_PC_OBJ_RETURN,
    HALL_OF_FAME_PC_OBJ_MAX,
};

// The actors' resources: one per Pokémon of both sets, and the buttons'
#define HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON (HALL_OF_FAME_TEAM_SIZE * 2)
#define HALL_OF_FAME_PC_OBJ_RESOURCE_MAX (HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON + 1)

// The windows: the page's title on the touch screen and the chosen Pokémon's data on the top screen
enum {
    HALL_OF_FAME_PC_BMP_WINDOW_TITLE,
    HALL_OF_FAME_PC_BMP_WINDOW_INFO,
    HALL_OF_FAME_PC_BMP_WIN_COUNT,
};

// A team as the screen shows it
typedef struct {
    HallOfFamePokemon pokemon[HALL_OF_FAME_TEAM_SIZE];
    RTCDate date;
    u16 count;
    // Which entry into the Hall of Fame the team was
    u16 number;
} HallOfFamePCTeam;

typedef struct {
    HallOfFamePCParam *param;
    u32 padding4[2];
    HallOfFamePCTeam teams[HALL_OF_FAME_TEAMS];
    // Where each Pokémon is on the ring, in degrees, and where the turn takes it
    s16 angle[HALL_OF_FAME_TEAM_SIZE];
    s16 angleNext[HALL_OF_FAME_TEAM_SIZE];
    TCB *vblankTask;
    u32 paddingB2C;
    PaletteFade *paletteFade;
    // How dark each Pokémon is by its place on the ring, now, and after the turn
    u8 fade[HALL_OF_FAME_TEAM_SIZE];
    u8 fadeNow[HALL_OF_FAME_TEAM_SIZE];
    u8 fadeNext[HALL_OF_FAME_TEAM_SIZE];
    PrintWindow win[HALL_OF_FAME_PC_BMP_WIN_COUNT];
    Font *font;
    Font *smallFont;
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *expandBuf;
    PrintQueue *printQueue;
    CellActorUnit *unit;
    CellActor *actors[HALL_OF_FAME_PC_OBJ_MAX];
    u32 chars[HALL_OF_FAME_PC_OBJ_RESOURCE_MAX];
    u32 palettes[HALL_OF_FAME_PC_OBJ_RESOURCE_MAX];
    u32 cellAnims[HALL_OF_FAME_PC_OBJ_RESOURCE_MAX];
    // The page number, a bitmap shown as OBJs
    BmpOamSystem *bmpOam;
    BmpOamActor *pageActor;
    GFLBitmap *pageBitmap;
    // The Pokémon at the front of the ring, and the one chosen to come there
    s8 pokemonPosition;
    s8 pokemonNext;
    s8 page;
    u8 pageMax;
    // Which set of actors the next page loads
    u8 objSwap;
    // The turn of the ring: degrees per frame and the frames left
    s8 speed;
    u8 stepCount;
    // The button whose animation HALL_OF_FAME_PC_SEQUENCE_BUTTON_ANIM waits for, and the sequence after it
    u32 animObj;
    u32 animNext;
    u32 seq;
    u32 subSequence;
    // The sequence after the wipe
    u32 wipeNext;
} HallOfFamePCWork;

void HallOfFamePCMain_InitVBlank(HallOfFamePCWork *work);
void HallOfFamePCMain_ExitVBlank(HallOfFamePCWork *work);
void HallOfFamePCMain_InitVram(void);
const BGSystemVRAMConfig *HallOfFamePCMain_GetVramBanks(void);
void HallOfFamePCMain_InitBg(void);
void HallOfFamePCMain_ExitBg(void);
void HallOfFamePCMain_LoadBgGraphic(void);
void HallOfFamePCMain_InitPaletteFade(HallOfFamePCWork *work);
void HallOfFamePCMain_ExitPaletteFade(HallOfFamePCWork *work);
// Darkens each Pokémon's palette by its fadeNow, and whether that is still being sent
void HallOfFamePCMain_BlendPokemonPalettes(HallOfFamePCWork *work);
BOOL HallOfFamePCMain_IsPaletteFading(HallOfFamePCWork *work);
void HallOfFamePCMain_SetBlend(void);
void HallOfFamePCMain_InitMessage(HallOfFamePCWork *work);
void HallOfFamePCMain_ExitMessage(HallOfFamePCWork *work);
// Loads the teams of the screen's mode from the save
void HallOfFamePCMain_LoadTeams(HallOfFamePCWork *work);
void HallOfFamePCMain_FreeTeams(HallOfFamePCWork *work);

#endif // POKEBW2_APP_HALL_OF_FAME_PC_HALL_OF_FAME_PC_MAIN_H
