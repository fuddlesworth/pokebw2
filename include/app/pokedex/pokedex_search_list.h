#ifndef POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_LIST_H
#define POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_LIST_H

#include "types.h"
#include "app/pokedex/pokedex_search_main.h"

// pokedex_search_list.c: the lists of the criteria of the Pokédex's search screen. The ROM doesn't name this file;
// pokedex_search_list.c is a guess after pokedex_search_main.c. The names are ours

void PokedexSearchList_InitOrder(PokedexSearchWork *work);
void PokedexSearchList_InitInitial(PokedexSearchWork *work);
void PokedexSearchList_InitType(PokedexSearchWork *work);
void PokedexSearchList_InitColor(PokedexSearchWork *work);
void PokedexSearchList_InitShape(PokedexSearchWork *work);
void PokedexSearchList_Exit(PokedexSearchWork *work);

#endif // POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_LIST_H
