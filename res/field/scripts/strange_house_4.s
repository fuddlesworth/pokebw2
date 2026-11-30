#include "asm/field_script.inc"
#include "text/script/strange_house_4.h"

    ScriptEntry StrangeHouse4_Bg_CresseliaBook
    ScriptEntry StrangeHouse4_Bg_DarkraiBook
    ScriptEntry StrangeHouse4_Bg_DrowzeeBook
    ScriptEntry StrangeHouse4_Bg_HypnoBook
    ScriptEntry StrangeHouse4_Bg_MoveBook
    ScriptEntry StrangeHouse4_Bg_ForewarnBook
    ScriptEntry StrangeHouse4_Bg_Bookshelf
    ScriptEntriesEnd

StrangeHouse4_Bg_CresseliaBook:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "There is a Pokémon called Cresselia\nin the far Sinnoh region.[f000]븁\u0000\nIts wings shine like the crescent moon\nand keep nightmares away."
    InfoMessage StrangeHouse4_Text_TherePokemonCalledCresselia, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse4_Bg_DarkraiBook:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "There is a Pokémon called Darkrai\nin the far Sinnoh region.[f000]븁\u0000\nTo protect itself, it drives people and\nPokémon away with terrible nightmares."
    InfoMessage StrangeHouse4_Text_TherePokemonCalledDarkrai, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse4_Bg_DrowzeeBook:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "There are Pokémon called Drowzee.[f000]븁\u0000\nThey put others to sleep and eat their\ndreams. Eating nightmares can upset[f000]븀\u0000\ntheir stomachs."
    InfoMessage StrangeHouse4_Text_TherePokemonCalledDrowzee, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse4_Bg_HypnoBook:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "There are Pokémon called Hypno.[f000]븁\u0000\nEach one carries a pendulum that\nit can swing to make people drowsy.[f000]븁\u0000\nIt has been said that a Hypno once\nhypnotized a child and took it away..."
    InfoMessage StrangeHouse4_Text_TherePokemonCalledHypno, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse4_Bg_MoveBook:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Some Pokémon know a move called\nDream Eater.[f000]븁\u0000\nWith this move, a Pokémon attacks while\nthe target is asleep and eats its dream.[f000]븁\u0000\nIt restores HP equal to half of\nthe damage inflicted on the target."
    InfoMessage StrangeHouse4_Text_SomePokemonKnowMove, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse4_Bg_ForewarnBook:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Some Pokémon have the Forewarn Ability.[f000]븁\u0000\nA Pokémon with this Ability is alerted to\none of the opposing Pokémon's moves.[f000]븁\u0000\nHigh-power moves will be recognized first."
    InfoMessage StrangeHouse4_Text_SomePokemonHaveForewarn, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse4_Bg_Bookshelf:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "A lot of books from other regions\nare stored on the tall shelf."
    InfoMessage StrangeHouse4_Text_LotBooksFromOther, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
