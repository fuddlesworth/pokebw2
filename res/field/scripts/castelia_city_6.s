#include "asm/field_script.inc"
#include "text/script/castelia_city_6.h"

    ScriptEntry CasteliaCity6_Sign_GameFreak
    ScriptEntry CasteliaCity6_Init_RushLoad
    ScriptEntry CasteliaCity6_Init_RushEnter
    ScriptEntriesEnd

CasteliaCity6_Init_RushLoad:
    CasteliaRushInit
    VMHalt

CasteliaCity6_Init_RushEnter:
    CasteliaRushInit
    VMHalt

CasteliaCity6_Sign_GameFreak:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "GAME FREAK"
    MessagePlaceSign CasteliaCity6_Text_GameFreak, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
