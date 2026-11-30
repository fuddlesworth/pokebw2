#include "asm/field_script.inc"
#include "text/script/route_16.h"

    ScriptEntry Route16_Sign_Route16
    ScriptEntry Route16_Sign_MarvelousBridge
    ScriptEntriesEnd

Route16_Sign_Route16:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 16"
    MessagePlaceSign Route16_Text_Route16, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route16_Sign_MarvelousBridge:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Marvelous Bridge\nTruly marvelous! And also a bridge!"
    MessagePlaceSign Route16_Text_MarvelousBridgeTrulyMarvelous, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
