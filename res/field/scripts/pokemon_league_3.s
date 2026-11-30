#include "asm/field_script.inc"
#include "text/script/pokemon_league_3.h"

    ScriptEntry PokemonLeague3_Init_Empty
    ScriptEntry PokemonLeague3_Bg_NothingHappens
    ScriptEntriesEnd

PokemonLeague3_Init_Empty:
    VMHalt

PokemonLeague3_Bg_NothingHappens:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Nothing happens!\nIt seems you can't go back until you win."
    InfoMessage PokemonLeague3_Text_NothingHappensSeemsCant, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
