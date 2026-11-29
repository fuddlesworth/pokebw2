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

StaActPokeSys *StageActing_GetPokemonSystem(StaActing *stage);
StaActPoke *StageActing_GetPokemon(StaActing *stage, u8 pos);
// How far the stage has scrolled, in pixels
u16 StageActing_GetScrollOffset(StaActing *stage);
// The position of the Pokémon the spotlight follows, or 4 for none
u8 StageActing_GetLightUpPokemon(StaActing *stage);
StaActEffectSys *StageActing_GetEffectSystem(StaActing *stage);
// How many times the props' effects run this frame
u32 StageActing_GetUpdateCount(StaActing *stage);
StaActLightSys *StageActing_GetLightSystem(StaActing *stage);
StaActLight *StageActing_GetLight(StaActing *stage, u8 index);
// How far the curtain has opened, from 0 (closed) to 0xe0
u16 StageActing_GetCurtainOffset(StaActing *stage);
void StageActing_SetCurtainOffset(StaActing *stage, u16 offset);
// Where the stage scrolls to
void StageActing_SetScrollTarget(StaActing *stage, u16 target);
// Whether a script scrolls the stage, which then doesn't follow the player's Pokémon
void StageActing_SetScriptScroll(StaActing *stage, BOOL scroll);
// Whether the stage stays where the Pokémon lined up at the end
void StageActing_SetScrollFixed(StaActing *stage, BOOL fixed);
// The buttons of the player's props
void StageActing_EnableButtons(StaActing *stage);
void StageActing_DisableButtons(StaActing *stage);
// When the other Pokémon use their props, selected by STA_ACTING_NPC_TIMING_*; ON_APPEAL only affects the
// Pokémon at pos
void StageActing_SetNpcItemTiming(StaActing *stage, u32 timing, u8 pos);
StaActObjSys *StageActing_GetObjSystem(StaActing *stage);
StageObj *StageActing_GetObj(StaActing *stage, u8 index);
void StageActing_SetObj(StaActing *stage, StageObj *obj, u8 index);
StaActEffect *StageActing_GetEffect(StaActing *stage, u8 index);
void StageActing_SetEffect(StaActing *stage, StaActEffect *effect, u8 index);
void StageActing_SetLight(StaActing *stage, StaActLight *light, u8 index);
StaActAudience *StageActing_GetAudience(StaActing *stage);
// The points of the Pokémon at pos before the show, and those it won during it
u8 StageActing_GetPoints(StaActing *stage, u8 pos);
u8 StageActing_GetBonusPoints(StaActing *stage, u8 pos);
// The sparkles and the sound of the Pokémon at pos appealing
void StageActing_StartAppealEffect(StaActing *stage, u8 pos);
// Makes the audience look at the Pokémon at pos, or with focus FALSE at none
void StageActing_SetAudienceFocus(StaActing *stage, u8 pos, BOOL focus);
// Makes the audience look again at the lights
void StageActing_RefreshAudience(StaActing *stage);
// The applause, by the points of the Pokémon that did worst
void StageActing_PlayApplause(StaActing *stage);
// Runs the appeal script of a file for the Pokémon at pos, which is one of three by its points
void StageActing_StartAppealScript(StaActing *stage, u8 file, u8 pos);
// Runs the script of a file for the Pokémon of a mask
void StageActing_StartPokemonScript(StaActing *stage, u8 file, u8 pokemonMask);
// Prints a message of the stage's text, at once when wait is 0xff
void StageActing_PrintMessage(StaActing *stage, u16 messageId, u32 wait);
void StageActing_ClearMessage(StaActing *stage);
// The program's sound: names guessed from the flags the stage keeps for them
void StageActing_PlayStream(StaActing *stage, u16 seq);
void StageActing_PlaySequence(StaActing *stage, u16 seq);
void StageActing_StopSequence(StaActing *stage);
void StageActing_PlayWave(StaActing *stage, u16 waveArc, u16 index, u16 srcIndex);
void StageActing_PlayBgm(StaActing *stage, u32 bgm);
void StageActing_StopBgm(StaActing *stage);
// Overlay 210's table of the props, which the item draw system holds
MusicalItemTable *StageActing_GetItemData(StaActing *stage);
// Asks to use the prop at an equip position of the player's Pokémon
void StageActing_UseItem(StaActing *stage, u32 equipPosition);
// Whether a prop of the player's Pokémon is being used
BOOL StageActing_IsUsingItem(StaActing *stage);

// A constant of sta_acting.c that only an accessor nothing calls reads, which puts it among the file's other data
extern const u32 STAGE_ACTING_UNUSED;

static inline u32 StageActing_GetUnused(void) {
    return STAGE_ACTING_UNUSED;
}

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_ACTING_H
