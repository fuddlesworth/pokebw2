#include "asm/field_script.inc"
#include "text/script/union_room_colosseum.h"

    ScriptEntry UnionRoomColosseum_Npc_Attendant
    ScriptEntriesEnd

UnionRoomColosseum_Npc_Attendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Please take your designated position\nand start the battle."
    ParentActorMessage MSGFILE_SCRIPT, UnionRoomColosseum_Text_PleaseTakeDesignatedPosition, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
