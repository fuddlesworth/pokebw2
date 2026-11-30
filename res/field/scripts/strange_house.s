#include "asm/field_script.inc"
#include "text/script/strange_house.h"

    ScriptEntry StrangeHouse_Bg_Mystery
    ScriptEntry StrangeHouse_Bg_Clue
    ScriptEntriesEnd

StrangeHouse_Bg_Mystery:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's impossible to tell\nwhen this portrait was painted..."
    InfoMessage StrangeHouse_Text_ItsImpossibleTellWhen, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse_Bg_Clue:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "If you look at it closely, you can see\nit's covered in scratches."
    InfoMessage StrangeHouse_Text_IfLookCloselyCan, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
