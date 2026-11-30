#include "asm/field_script.inc"
#include "text/script/union_room_colosseum_2.h"

    ScriptEntry UnionRoomColosseum2_Npc_Attendant
    ScriptEntriesEnd

UnionRoomColosseum2_Npc_Attendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Please take your designated position\nand start the battle."
    ParentActorMessage MSGFILE_SCRIPT, UnionRoomColosseum2_Text_PleaseTakeDesignatedPosition, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
