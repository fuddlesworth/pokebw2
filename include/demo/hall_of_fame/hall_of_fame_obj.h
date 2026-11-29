#ifndef POKEBW2_DEMO_HALL_OF_FAME_HALL_OF_FAME_OBJ_H
#define POKEBW2_DEMO_HALL_OF_FAME_HALL_OF_FAME_OBJ_H

#include "types.h"
#include "demo/hall_of_fame/hall_of_fame_main.h"

// The Hall of Fame entry demo's actors and the texts drawn on sprites, in hall_of_fame_demo_obj.c (a guessed name). Our
// names

void HallOfFameDemoObj_Init(HallOfFameDemoWork *work, u32 scene);
void HallOfFameDemoObj_Exit(HallOfFameDemoWork *work);
void HallOfFameDemoObj_SetPosition(HallOfFameDemoWork *work, u32 id, s16 x, s16 y);
void HallOfFameDemoObj_GetPosition(HallOfFameDemoWork *work, u32 id, s16 *x, s16 *y);
void HallOfFameDemoObj_Move(HallOfFameDemoWork *work, u32 id, s16 x, s16 y);
void HallOfFameDemoObj_SetVisible(HallOfFameDemoWork *work, u32 id, BOOL visible);
void HallOfFameDemoObj_SetAnim(HallOfFameDemoWork *work, u32 id, u32 sequence);
BOOL HallOfFameDemoObj_IsAnimating(HallOfFameDemoWork *work, u32 id);
// Loads the Pokémon being shown, in place of the last one
void HallOfFameDemoObj_AddPokemon(HallOfFameDemoWork *work);
// Gives the actors' palette the colors of the Pokémon's type
void HallOfFameDemoObj_LoadTypePalette(HallOfFameDemoWork *work);
void HallOfFameDemoObj_PrintPokemonInfo(HallOfFameDemoWork *work);
// Keeps the first scene's texts on their plates
void HallOfFameDemoObj_MoveFontOam(HallOfFameDemoWork *work);
void HallOfFameDemoObj_SetFontOamVisible(HallOfFameDemoWork *work, u32 id, BOOL visible);
void HallOfFameDemoObj_Init1st(HallOfFameDemoWork *work);
void HallOfFameDemoObj_Exit1st(HallOfFameDemoWork *work);
void HallOfFameDemoObj_Main1st(HallOfFameDemoWork *work);
void HallOfFameDemoObj_Init2nd(HallOfFameDemoWork *work);
void HallOfFameDemoObj_Exit2nd(HallOfFameDemoWork *work);
void HallOfFameDemoObj_Main2nd(HallOfFameDemoWork *work);
// Removes the confetti that have fallen, and drops a new one every other frame or so
void HallOfFameDemoObj_MainConfetti(HallOfFameDemoWork *work);

#endif // POKEBW2_DEMO_HALL_OF_FAME_HALL_OF_FAME_OBJ_H
