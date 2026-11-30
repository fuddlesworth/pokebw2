#include "asm/field_script.inc"
#include "text/script/chargestone_cave.h"

    ScriptEntry ChargestoneCave_Sign_ChargestoneCave
    ScriptEntriesEnd

ChargestoneCave_Sign_ChargestoneCave:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Chargestone Cave\nA shocking experience!"
    MessagePlaceSign ChargestoneCave_Text_ChargestoneCaveShockingExperience, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
