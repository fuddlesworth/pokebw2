#include "asm/field_script.inc"
#include "text/script/underground_ruins_3.h"

    ScriptEntry Script_1
    ScriptEntry Script_2
    ScriptEntry Script_3
    ScriptEntry Script_4
    ScriptEntry Script_5
    ScriptEntry Script_6
    ScriptEntriesEnd

Script_1:
    ActorsPauseAll
    ActorCommandExec 255, Movement_0044
    VMSleep 4
    FadeOutBlack
    ActorCommandWait
    FadeWait
    RTReserveScript 5
    MapChangeCore ZONE_UNDERGROUND_RUINS, 15, 0, 0, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Movement_0044:
    Move 9, 1
    MoveEnd

Script_2:
    ActorsPauseAll
    FadeInBlack
    ActorCommandExec 255, Movement_0064
    ActorCommandWait
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Movement_0064:
    Move 8, 2
    MoveEnd

Script_3:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Chamber of the one that joins\nthe moon in protecting this place."
    InfoMessage UndergroundRuins3_Text_ChamberOneJoinsMoon, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Script_4:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Two answers are needed to\nfind the true path.[f000]븁\u0000\nCourageous one,\nlet me tell you the answer I know.[f000]븁\u0000\nCheck the ground nine steps right and\n● steps down from the eyeball.[f000]븁\u0000\nThe other answer can only be found\nwhen the sun is in the sky."
    InfoMessage UndergroundRuins3_Text_TwoAnswersNeededFind, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Script_5:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The world is split into two:\nday and night...black and white..."
    InfoMessage UndergroundRuins3_Text_WorldSplitIntoTwo, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Script_6:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The protectors were born\nout of rock, ice, and magma..."
    InfoMessage UndergroundRuins3_Text_ProtectorsWereBornOut, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
