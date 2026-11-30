#include "asm/field_script.inc"
#include "text/script/aspertia_gate.h"

    ScriptEntry AspertiaGate_Bg_GateBoard
    ScriptEntry AspertiaGate_Trigger_PokemonHealthCheck
    ScriptEntry AspertiaGate_Npc_GateAttendantHealthCheck
    ScriptEntry AspertiaGate_Npc_PersonGateNews
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

AspertiaGate_Bg_GateBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaGate_Trigger_PokemonHealthCheck:
    ActorsPauseAll
    ActorCommandExec 0, AspertiaGate_Movement_PokemonHealthCheck_Npc0
    ActorCommandWait
    WordSetPlayerName 0
    // "Hey! [f000]Ā\u0001\u0000!\nYou can't go without...[f000]븁\u0000\n...Oh?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_HeyCantGoWithout, 0, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007A
    ActorCommandExec 255, AspertiaGate_Movement_PokemonHealthCheck_Player
    VMJump L_0088

L_007A:
    ActorWalkRoute 255, 7, 0x8022, 1, 8, 0

L_0088:
    ActorCommandWait
    WordSetPlayerName 0
    PokemonPartyGetMemberByType 0x8023, 2
    WordSetPartyPokemonSpecies 1, 0x8023
    // "You're with [f000]ā\u0001\u0001![f000]븁\u0000\nOK. This is a going-away gift!\nDon't be shy. Take it.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_YoureOkGoingAway, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 17
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WordSetPlayerName 0
    // "When Pokémon get hurt, take it easy\nand go to a Pokémon Center."
    ActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_WhenPokemonGetHurt, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_ASPERTIA_GATE_POKEMON_HEALTH_CHECK_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaGate_Npc_GateAttendantHealthCheck:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_ASPERTIA_GATE_POKEMON_HEALTH_CHECK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0162
    WordSetPlayerName 0
    // "Hey! [f000]Ā\u0001\u0000!\nYou can't go without...[f000]븁\u0000\n...Oh?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_HeyCantGoWithout, 0, 0
    WordSetPlayerName 0
    PokemonPartyGetMemberByType 0x8023, 2
    WordSetPartyPokemonSpecies 1, 0x8023
    // "You're with [f000]ā\u0001\u0001![f000]븁\u0000\nOK. This is a going-away gift!\nDon't be shy. Take it.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_YoureOkGoingAway, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 17
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WordSetPlayerName 0
    // "When Pokémon get hurt, take it easy\nand go to a Pokémon Center."
    ActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_WhenPokemonGetHurt, 0, 0, 0
    WorkSetConst EVENT_WORK_ASPERTIA_GATE_POKEMON_HEALTH_CHECK_STATE, 1
    VMJump L_016F

L_0162:
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000,\nhow is your journey?"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_HowJourney, 0, 0

L_016F:
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaGate_Npc_PersonGateNews:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01A8
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Remember that?[f000]븁\u0000\nThe day you passed this gate\nwith your Pokémon for the first time."
    ParentActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_RememberDayPassedGate, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_01FD

L_01A8:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E9
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hmm...\nI see. I see![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_HmmSeeSee, 1, 0, 0
    // "I love to read news and information\nabout the city displayed[f000]븀\u0000\non the electric bulletin board[f000]븀\u0000\non the wall!"
    ActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_LoveReadNewsInformation, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    VMJump L_01FD

L_01E9:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I love to read news and information\nabout the city displayed[f000]븀\u0000\non the electric bulletin board[f000]븀\u0000\non the wall!"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaGate_Text_LoveReadNewsInformation, 0, 0
    LastKeyWait
    ActorMessageClose

L_01FD:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AspertiaGate_Movement_PokemonHealthCheck_Player:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

AspertiaGate_Movement_PokemonHealthCheck_Npc0:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
