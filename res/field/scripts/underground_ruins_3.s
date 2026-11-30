#include "asm/field_script.inc"
#include "text/script/underground_ruins_3.h"

    ScriptEntry UndergroundRuins3_Trigger_ExitToRuins
    ScriptEntry UndergroundRuins3_Event_FadeIn
    ScriptEntry UndergroundRuins3_Bg_ChamberMoon
    ScriptEntry UndergroundRuins3_Bg_TwoAnswers
    ScriptEntry UndergroundRuins3_Bg_WorldSplit
    ScriptEntry UndergroundRuins3_Bg_Protectors
    ScriptEntriesEnd

UndergroundRuins3_Trigger_ExitToRuins:
    ActorsPauseAll
    ActorCommandExec 255, UndergroundRuins3_Movement_ExitToRuins_Player
    VMSleep 4
    FadeOutBlack
    ActorCommandWait
    FadeWait
    RTReserveScript SCRIPT_ID(UndergroundRuins_Event_ChamberCutscene)
    MapChangeCore ZONE_UNDERGROUND_RUINS, 15, 0, 0, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndergroundRuins3_Movement_ExitToRuins_Player:
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd

UndergroundRuins3_Event_FadeIn:
    ActorsPauseAll
    FadeInBlack
    ActorCommandExec 255, UndergroundRuins3_Movement_FadeIn_Player
    ActorCommandWait
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

UndergroundRuins3_Movement_FadeIn_Player:
    Move MOVEMENT_WALK_UP_16F, 2
    MoveEnd

UndergroundRuins3_Bg_ChamberMoon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Chamber of the one that joins\nthe moon in protecting this place."
    InfoMessage UndergroundRuins3_Text_ChamberOneJoinsMoon, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndergroundRuins3_Bg_TwoAnswers:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Two answers are needed to\nfind the true path.[f000]븁\u0000\nCourageous one,\nlet me tell you the answer I know.[f000]븁\u0000\nCheck the ground nine steps right and\n● steps down from the eyeball.[f000]븁\u0000\nThe other answer can only be found\nwhen the sun is in the sky."
    InfoMessage UndergroundRuins3_Text_TwoAnswersNeededFind, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndergroundRuins3_Bg_WorldSplit:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The world is split into two:\nday and night...black and white..."
    InfoMessage UndergroundRuins3_Text_WorldSplitIntoTwo, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndergroundRuins3_Bg_Protectors:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The protectors were born\nout of rock, ice, and magma..."
    InfoMessage UndergroundRuins3_Text_ProtectorsWereBornOut, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
