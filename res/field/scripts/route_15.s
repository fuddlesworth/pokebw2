#include "asm/field_script.inc"
#include "text/script/route_15.h"

    ScriptEntry Route15_Sign_Route15
    ScriptEntry Route15_Sign_Route15Second
    ScriptEntry Route15_Sign_PokeTransferLab
    ScriptEntry Route15_Sign_MarvelousBridge
    ScriptEntriesEnd

Route15_Sign_Route15:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 15"
    MessagePlaceSign Route15_Text_Route15, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route15_Sign_Route15Second:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 15"
    MessagePlaceSign Route15_Text_Route15_2, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route15_Sign_PokeTransferLab:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Poké Transfer Lab\nWhat's Poké Transfer? Come find out!"
    MessagePlaceSign Route15_Text_PokeTransferLabWhats, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route15_Sign_MarvelousBridge:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Marvelous Bridge\nTruly marvelous! And also a bridge!"
    MessagePlaceSign Route15_Text_MarvelousBridgeTrulyMarvelous, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
