#ifndef POKEBW2_APP_POKEDEX_POKEDEX_LIST_BMP_H
#define POKEBW2_APP_POKEDEX_POKEDEX_LIST_BMP_H

#include "types.h"
#include "app/pokedex/pokedex_list_main.h"
#include "gfl/text/text_string_buffer.h"
#include "system/ui/ui_print_system.h"

// pokedex_list_bmp.c: the windows and text of the Pokédex's list. The ROM doesn't name this file; pokedex_list_bmp.c is
// a guess after the search screen's pokedex_search_bmp.c. The names are ours

void PokedexListBmp_Init(PokedexListWork *work);
void PokedexListBmp_Exit(PokedexListWork *work);
void PokedexListBmp_Update(PokedexListWork *work);
// How many species the Pokédex has seen and caught
void PokedexListBmp_PutCounts(PokedexListWork *work);
// How many species the search found
void PokedexListBmp_PutSearchCount(PokedexListWork *work);
// A row of the list: the species' number and its name
void PokedexListBmp_PrintItem(PokedexListWork *work, PrintWindow *window, StringBuf *name, u32 number);

#endif // POKEBW2_APP_POKEDEX_POKEDEX_LIST_BMP_H
