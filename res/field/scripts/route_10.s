#include "asm/field_script.inc"
#include "text/script/route_10.h"

    ScriptEntry Route10_Event_SignEmpty
    ScriptEntry Route10_Event_SignEmptySecond
    ScriptEntriesEnd

Route10_Event_SignEmpty:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "       "
    MessagePlaceSign Route10_Text_Empty, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route10_Event_SignEmptySecond:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "                          "
    MessagePlaceSign Route10_Text_Empty_2, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
