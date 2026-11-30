#include "asm/field_script.inc"
#include "text/script/driftveil_city_8.h"

    ScriptEntry DriftveilCity8_Npc_Sorry
    ScriptEntry DriftveilCity8_Trigger_Sorry
    ScriptEntry DriftveilCity8_Npc_AceTrainerF
    ScriptEntry DriftveilCity8_Npc_Receptionist
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

DriftveilCity8_Npc_Sorry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm very sorry.[f000]븁\u0000\nThe Pokémon World Tournament\nwill commence shortly,[f000]븀\u0000\nbut we're still preparing the area.[f000]븁\u0000\nOh, you don't have the Driftveil City\nGym Badge yet?[f000]븁\u0000\nIn that case, how about taking\non the Pokémon Gym first?"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity8_Text_ImVerySorryPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity8_Trigger_Sorry:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 6
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0077
    ActorCommandExec 0, DriftveilCity8_Movement_Sorry_Npc0_1
    VMSleep 16
    ActorCommandExec 255, DriftveilCity8_Movement_Sorry_Player_1
    ActorCommandWait
    VMJump L_008D

L_0077:
    ActorCommandExec 0, DriftveilCity8_Movement_Sorry_Npc0_2
    VMSleep 16
    ActorCommandExec 255, DriftveilCity8_Movement_Sorry_Player_2
    ActorCommandWait

L_008D:
    VMStackPush 0x8021
    VMStackPushConst 7
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00BC
    WorkSub 0x8021, 1
    ActorWalkRoute 0, 0x8021, 0x8022, 1, 8, 0
    ActorCommandWait
    VMJump L_00E5

L_00BC:
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_00E5
    WorkAdd 0x8021, 1
    ActorWalkRoute 0, 0x8021, 0x8022, 1, 8, 0
    ActorCommandWait

L_00E5:
    // "I'm very sorry.[f000]븁\u0000\nThe Pokémon World Tournament\nwill commence shortly,[f000]븀\u0000\nbut we're still preparing the area.[f000]븁\u0000\nOh, you don't have the Driftveil City\nGym Badge yet?[f000]븁\u0000\nIn that case, how about taking\non the Pokémon Gym first?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity8_Text_ImVerySorryPokemon, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 255, DriftveilCity8_Movement_Sorry_Player_3
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 7
    VMStackCmp CMP_GE
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_LE
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0134
    ActorWalkRoute 0, 5, 8, 1, 8, 0

L_0134:
    ActorCommandWait
    ActorCommandExec 0, DriftveilCity8_Movement_Sorry_Npc0_3
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

DriftveilCity8_Movement_Sorry_Npc0_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

DriftveilCity8_Movement_Sorry_Npc0_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

DriftveilCity8_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you keep winning, you get BP!\nWhich is to say, you win Battle Points![f000]븁\u0000\nSo save up lots of BP, and exchange\nthem for great items!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity8_Text_IfKeepWinningGet, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity8_Npc_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Pokémon World Tournament\nis ahead!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity8_Text_PokemonWorldTournamentAhead, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

DriftveilCity8_Movement_Sorry_Player_3:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

DriftveilCity8_Movement_Sorry_Npc0_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

DriftveilCity8_Movement_Sorry_Player_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

DriftveilCity8_Movement_Sorry_Player_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
