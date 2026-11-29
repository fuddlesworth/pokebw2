#ifndef POKEBW2_APP_HALL_OF_FAME_PC_HALL_OF_FAME_PC_OBJ_H
#define POKEBW2_APP_HALL_OF_FAME_PC_HALL_OF_FAME_PC_OBJ_H

#include "types.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_main.h"

// The Hall of Fame PC's actors, in hall_of_fame_pc_obj.c (a guessed name). Our names

void HallOfFamePCObj_Init(HallOfFamePCWork *work);
void HallOfFamePCObj_Exit(HallOfFamePCWork *work);
void HallOfFamePCObj_Animate(HallOfFamePCWork *work);
void HallOfFamePCObj_SetVisible(HallOfFamePCWork *work, u32 id, BOOL visible);
void HallOfFamePCObj_SetAnim(HallOfFamePCWork *work, u32 id, u32 sequence);
BOOL HallOfFamePCObj_IsAnimating(HallOfFamePCWork *work, u32 id);
void HallOfFamePCObj_SetPosition(HallOfFamePCWork *work, u32 id, s16 x, s16 y);
void HallOfFamePCObj_GetPosition(HallOfFamePCWork *work, u32 id, s16 *x, s16 *y);
// Loads the page's Pokémon into the free set of actors and frees the other set
void HallOfFamePCObj_LoadPokemon(HallOfFamePCWork *work);
// The first actor of the set that is shown
u32 HallOfFamePCObj_GetPokemonBase(HallOfFamePCWork *work);
// Puts a Pokémon's actor on the ring at an angle in degrees
void HallOfFamePCObj_SetPokemonPosition(HallOfFamePCWork *work, u32 id, s32 angle);
// Draws the Pokémon at the front of the ring over those behind
void HallOfFamePCObj_SortPriority(HallOfFamePCWork *work);
// Sets how dark each Pokémon is by its place behind the front one, or lights them all
void HallOfFamePCObj_SetPokemonFade(HallOfFamePCWork *work, BOOL on);

#endif // POKEBW2_APP_HALL_OF_FAME_PC_HALL_OF_FAME_PC_OBJ_H
