#include "asm/field_script.inc"
#include "text/script/global_furniture.h"

    ScriptEntry Furniture_Global_BookcaseA
    ScriptEntry Furniture_Global_BookcaseB
    ScriptEntry Furniture_Global_BookcaseC
    ScriptEntry Furniture_Global_BookcaseD
    ScriptEntry Furniture_Global_TrashCan
    ScriptEntry Furniture_Global_AssortmentA
    ScriptEntry Furniture_Global_AssortmentB
    ScriptEntry Furniture_Global_AssortmentC
    ScriptEntriesEnd

Furniture_Global_BookcaseA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's lined with Pokémon picture books."
    InfoMessage GlobalFurniture_Text_ItsLinedPokemonPicture, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Furniture_Global_BookcaseB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Are these books for Pokémon\nto read?"
    InfoMessage GlobalFurniture_Text_TheseBooksPokemonRead, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Furniture_Global_BookcaseC:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's chock full of Pokémon books and\nphoto collections."
    InfoMessage GlobalFurniture_Text_ItsChockFullPokemon, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Furniture_Global_BookcaseD:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "There are lots of Pokémon magazines![f000]븁\u0000\n“Pokémon Pal\"\n“Pokémon Handbook\"[f000]븀\u0000\n“Adorable Pokémon\""
    InfoMessage GlobalFurniture_Text_ThereLotsPokemonMagazines, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Furniture_Global_TrashCan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The trash can is empty."
    InfoMessage GlobalFurniture_Text_TrashCanEmpty, 2
    LastKeyWait
    InfoMessageClose
    RecordAdd 43, 1
    JoinAvenueRecordActivity 11
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Furniture_Global_AssortmentA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The shelves are jammed with vibrant\nPokémon goods."
    InfoMessage GlobalFurniture_Text_ShelvesJammedVibrantPokemon, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Furniture_Global_AssortmentB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It looks like a cabinet full of\nPokémon goods."
    InfoMessage GlobalFurniture_Text_LooksLikeCabinetFull, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Furniture_Global_AssortmentC:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Goods are arranged on the shelves in a\nvery orderly fashion."
    InfoMessage GlobalFurniture_Text_GoodsArrangedShelvesVery, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
