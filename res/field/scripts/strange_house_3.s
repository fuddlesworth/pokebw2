#include "asm/field_script.inc"
#include "text/script/strange_house_3.h"

    ScriptEntry StrangeHouse3_Trigger_DarkDream
    ScriptEntry StrangeHouse3_Bg_Portrait
    ScriptEntry StrangeHouse3_Bg_Wall
    ScriptEntriesEnd

StrangeHouse3_Trigger_DarkDream:
    ActorsPauseAll
    VMSleep 16
    FlagReset EVENT_FLAG_STRANGE_HOUSE_HIDE_DARK_DREAM_LASS
    ActorAdd 0
    ActorCommandExec 0, StrangeHouse3_Movement_DarkDream_Lass_1
    ActorCommandWait
    VMSleep 8
    // "An everlasting dark dream...\nAn endless dream of darkness...[f000]븁\u0000\nDad, Mom, Abra...\nWhere are you...?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StrangeHouse3_Text_EverlastingDarkDreamEndless, 0, 0, 0
    MessageWindowCloseAll
    VMSleep 16
    ActorCommandExec 0, StrangeHouse3_Movement_DarkDream_Lass_2
    ActorCommandWait
    ActorDelete 0
    FlagSet EVENT_FLAG_STRANGE_HOUSE_HIDE_DARK_DREAM_LASS
    WorkSetConst EVENT_WORK_STRANGE_HOUSE_DARK_DREAM_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse3_Bg_Portrait:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The portrait has fallen..."
    InfoMessage StrangeHouse3_Text_PortraitHasFallen, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse3_Bg_Wall:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "No one saw it change, but now\nthe picture is hanging upside down..."
    InfoMessage StrangeHouse3_Text_NoOneSawChange, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse3_Movement_DarkDream_Lass_1:
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 3
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 3
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 4
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

StrangeHouse3_Movement_DarkDream_Lass_2:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 4
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 3
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 3
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd
