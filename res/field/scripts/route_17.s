#include "asm/field_script.inc"
#include "text/script/route_17.h"

    ScriptEntry Route17_Sign_Route17
    ScriptEntriesEnd

Route17_Sign_Route17:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 17\nBeware of rapidly flowing water!"
    MessagePlaceSign Route17_Text_Route17BewareRapidly, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
