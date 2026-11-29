#ifndef POKEBW2_MUSICAL_MUSICAL_STAGE_ACTING_H
#define POKEBW2_MUSICAL_MUSICAL_STAGE_ACTING_H

// Overlay 209's sta_acting.c: the musical's stage, which plays the program's script with the Pokémon, the
// background, the objects, the lights, the effects and the audience. Its init, main and term functions are declared
// in field/musical_stage_sys.h for overlay 12's proc

#include "types.h"
#include "musical/musical_item_data.h"
#include "musical/musical_stage_obj.h"
#include "struct_decls.h"

// The trigger for scheduling the stage-owned Pokemon's next hand prop
enum {
    STAGE_ACTING_NPC_TIMING_PROGRAMMED_DELAY = 0,
    STAGE_ACTING_NPC_TIMING_ON_APPEAL = 1,
    STAGE_ACTING_NPC_TIMING_ON_ITEM_USE = 2,
};

StagePokemonSystem *StageActing_GetPokemonSystem(StageActing *stage);
StagePokemon *StageActing_GetPokemon(StageActing *stage, u8 pos);
// How far the stage has scrolled, in pixels
u16 StageActing_GetScrollOffset(StageActing *stage);
// The position of the Pokémon the spotlight follows, or 4 for none
u8 StageActing_GetLightUpPokemon(StageActing *stage);
StageEffectSystem *StageActing_GetEffectSystem(StageActing *stage);
// How many times the props' effects run this frame
u32 StageActing_GetUpdateCount(StageActing *stage);
StageLightSystem *StageActing_GetLightSystem(StageActing *stage);
StageLight *StageActing_GetLight(StageActing *stage, u8 index);
// How far the curtain has opened, from 0 (closed) to 0xe0
u16 StageActing_GetCurtainOffset(StageActing *stage);
void StageActing_SetCurtainOffset(StageActing *stage, u16 offset);
// Where the stage scrolls to
void StageActing_SetScrollTarget(StageActing *stage, u16 target);
// Whether a script scrolls the stage, which then doesn't follow the player's Pokémon
void StageActing_SetScriptScroll(StageActing *stage, BOOL scroll);
// Whether the stage stays where the Pokémon lined up at the end
void StageActing_SetScrollFixed(StageActing *stage, BOOL fixed);
// The buttons of the player's props
void StageActing_EnableButtons(StageActing *stage);
void StageActing_DisableButtons(StageActing *stage);
// When the other Pokémon use their props, selected by STA_ACTING_NPC_TIMING_*; ON_APPEAL only affects the
// Pokémon at pos
void StageActing_SetNpcItemTiming(StageActing *stage, u32 timing, u8 pos);
StageObjSystem *StageActing_GetObjSystem(StageActing *stage);
StageObj *StageActing_GetObj(StageActing *stage, u8 index);
void StageActing_SetObj(StageActing *stage, StageObj *obj, u8 index);
StageEffect *StageActing_GetEffect(StageActing *stage, u8 index);
void StageActing_SetEffect(StageActing *stage, StageEffect *effect, u8 index);
void StageActing_SetLight(StageActing *stage, StageLight *light, u8 index);
StageAudience *StageActing_GetAudience(StageActing *stage);
// The points of the Pokémon at pos before the show, and those it won during it
u8 StageActing_GetPoints(StageActing *stage, u8 pos);
u8 StageActing_GetBonusPoints(StageActing *stage, u8 pos);
// The sparkles and the sound of the Pokémon at pos appealing
void StageActing_StartAppealEffect(StageActing *stage, u8 pos);
// Makes the audience look at the Pokémon at pos, or with focus FALSE at none
void StageActing_SetAudienceFocus(StageActing *stage, u8 pos, BOOL focus);
// Makes the audience look again at the lights
void StageActing_RefreshAudience(StageActing *stage);
// The applause, by the points of the Pokémon that did worst
void StageActing_PlayApplause(StageActing *stage);
// Runs the appeal script of a file for the Pokémon at pos, which is one of three by its points
void StageActing_StartAppealScript(StageActing *stage, u8 file, u8 pos);
// Runs the script of a file for the Pokémon of a mask
void StageActing_StartPokemonScript(StageActing *stage, u8 file, u8 pokemonMask);
// Prints a message of the stage's text, at once when wait is 0xff
void StageActing_PrintMessage(StageActing *stage, u16 messageId, u32 wait);
void StageActing_ClearMessage(StageActing *stage);
// The program's sound: names guessed from the flags the stage keeps for them
void StageActing_PlayStream(StageActing *stage, u16 seq);
void StageActing_PlaySequence(StageActing *stage, u16 seq);
void StageActing_StopSequence(StageActing *stage);
void StageActing_PlayWave(StageActing *stage, u16 waveArc, u16 index, u16 srcIndex);
void StageActing_PlayBgm(StageActing *stage, u32 bgm);
void StageActing_StopBgm(StageActing *stage);
// Overlay 210's table of the props, which the item draw system holds
MusicalItemTable *StageActing_GetItemData(StageActing *stage);
// Asks to use the prop at an equip position of the player's Pokémon
void StageActing_UseItem(StageActing *stage, u32 equipPosition);
// Whether a prop of the player's Pokémon is being used
BOOL StageActing_IsUsingItem(StageActing *stage);

// A constant of sta_acting.c that only an accessor nothing calls reads, which puts it among the file's other data
extern const u32 STAGE_ACTING_UNUSED;

static inline u32 StageActing_GetUnused(void) {
    return STAGE_ACTING_UNUSED;
}

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_ACTING_H
