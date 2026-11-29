#include "asm/field_script.inc"
#include "text/script/nuvema_town_5.h"

    ScriptEntry Script_1
    ScriptEntriesEnd

Script_1:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    // "                                                                                                         "
    SystemMessage NuvemaTown5_Text_Empty, 2
    LastKeyWait
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
