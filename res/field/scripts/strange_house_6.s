#include "asm/field_script.inc"
#include "text/script/strange_house_6.h"

    ScriptEntry StrangeHouse6_Trigger_DarkDream
    ScriptEntry StrangeHouse6_Bg_Markings
    ScriptEntry StrangeHouse6_Bg_Painting
    ScriptEntriesEnd

StrangeHouse6_Trigger_DarkDream:
    ActorsPauseAll
    VMSleep 16
    FlagReset EVENT_FLAG_STRANGE_HOUSE_HIDE_DARK_DREAM_LASS
    ActorAdd 0
    ActorCommandExec 0, StrangeHouse6_Movement_DarkDream_Lass_1
    ActorCommandWait
    VMSleep 8
    // "In the dark dream...\nI heard my dad's voice...[f000]븁\u0000\nForget about the Lunar Wing...\nPlease stay here with me...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StrangeHouse6_Text_DarkDreamHeardDads, 0, 2, 0
    MessageWindowCloseAll
    VMSleep 16
    ActorCommandExec 0, StrangeHouse6_Movement_DarkDream_Lass_2
    ActorCommandWait
    ActorDelete 0
    FlagSet EVENT_FLAG_STRANGE_HOUSE_HIDE_DARK_DREAM_LASS
    WorkSetConst EVENT_WORK_STRANGE_HOUSE_DARK_DREAM_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse6_Bg_Markings:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "There are markings on the wall\nwhere the portrait was hung..."
    InfoMessage StrangeHouse6_Text_ThereMarkingsWallWhere, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse6_Bg_Painting:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Could there be another painting\nbehind the scratches?"
    InfoMessage StrangeHouse6_Text_CouldThereAnotherPainting, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StrangeHouse6_Movement_DarkDream_Lass_1:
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

StrangeHouse6_Movement_DarkDream_Lass_2:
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
