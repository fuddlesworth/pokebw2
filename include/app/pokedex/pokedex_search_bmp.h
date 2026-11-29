#ifndef POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_BMP_H
#define POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_BMP_H

#include "types.h"
#include "app/pokedex/pokedex_search_main.h"
#include "gfl/text/text_string_buffer.h"
#include "system/ui/ui_print_system.h"

// pokedex_search_bmp.c: the windows and text of the Pokédex's search screen. The ROM doesn't name this file;
// pokedex_search_bmp.c is a guess after pokedex_search_main.c. The names are ours

void PokedexSearchBmp_Init(PokedexSearchWork *work);
void PokedexSearchBmp_Exit(PokedexSearchWork *work);
// Runs the print queue and sends the windows that are printed
void PokedexSearchBmp_Update(PokedexSearchWork *work);
// The main page: its labels and the criteria's values
void PokedexSearchBmp_PutMain(PokedexSearchWork *work);
// The line at the top of the touch screen: what to do, or nothing while the search runs
void PokedexSearchBmp_PutInfo(PokedexSearchWork *work);
void PokedexSearchBmp_ClearInfo(PokedexSearchWork *work);
// The pages of the lists: the line at the top, and the criterion's name and value on the top screen
void PokedexSearchBmp_PutOrder(PokedexSearchWork *work);
void PokedexSearchBmp_PutOrderValue(PokedexSearchWork *work);
void PokedexSearchBmp_PutInitial(PokedexSearchWork *work);
void PokedexSearchBmp_PutInitialValue(PokedexSearchWork *work);
void PokedexSearchBmp_PutType(PokedexSearchWork *work);
void PokedexSearchBmp_PutTypeValue(PokedexSearchWork *work);
void PokedexSearchBmp_PutColor(PokedexSearchWork *work);
void PokedexSearchBmp_PutColorValue(PokedexSearchWork *work);
void PokedexSearchBmp_PutShape(PokedexSearchWork *work);
// A list's item, into its row's window
void PokedexSearchBmp_PrintItem(PokedexSearchWork *work, PrintWindow *window, StringBuf *stringBuffer);
void PokedexSearchBmp_FlushItem(PokedexSearchWork *work, PrintWindow *window);
// The messages of the search
void PokedexSearchBmp_PutSearching(PokedexSearchWork *work);
void PokedexSearchBmp_PutFound(PokedexSearchWork *work);
void PokedexSearchBmp_PutNotFound(PokedexSearchWork *work);
void PokedexSearchBmp_PutStart(PokedexSearchWork *work);

#endif // POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_BMP_H
