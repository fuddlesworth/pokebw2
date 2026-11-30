#include "asm/field_script.inc"
#include "text/script/virbank_gate.h"

    ScriptEntry VirbankGate_Bg_BulletinBoard
    ScriptEntry VirbankGate_Npc_GateAttendant
    ScriptEntry VirbankGate_Npc_AceTrainer
    ScriptEntry VirbankGate_Npc_Lass
    ScriptEntry VirbankGate_Trigger_AudinoCheck
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

VirbankGate_Bg_BulletinBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankGate_Trigger_AudinoCheck:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorCommandExec 0, VirbankGate_Movement_AudinoCheck_Npc0
    VMSleep 4
    ActorCommandExec 255, VirbankGate_Movement_AudinoCheck_Player
    ActorCommandWait
    VMStackPush 0x8022
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0077
    // "Hello!\nOh, you...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankGate_Text_HelloOh, 0, 0, 0
    VMJump L_007C

L_0077:
    // "Hello!\nOh, you...[f000]븁\u0000"
    InfoMessage VirbankGate_Text_HelloOh, 1

L_007C:
    MessageWindowCloseAll
    VMStackPush 0x8022
    VMStackPushConst 4
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_009F
    ActorWalkRoute 255, 13, 4, 1, 8, 1

L_009F:
    ActorCommandWait
    WorkSetConst 0x8023, 0
    PokemonPartyGetCount 0x8023, 1
    WorkSetConst 0x8024, 0
    PokemonPartyGetMemberByType 0x8024, 2
    WordSetPartyPokemonSpecies 0, 0x8024
    WordSetNumber 1, 0x8023, 1
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00EA
    // "You are with one Pokémon!\nYou love [f000]ā\u0001\u0000 very much, right?[f000]븁\u0000\nBut are you OK?\nYou'll be in trouble when you encounter[f000]븀\u0000\nPokémon that [f000]ā\u0001\u0000 is weak against.[f000]븁\u0000\nHere! I'll give you these,\nso you can have more Pokémon.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankGate_Text_OnePokemonLoveVery, 0, 0, 0
    VMJump L_00F6

L_00EA:
    // "You are with [f000]Ȁ\u0001\u0001 Pokémon.[f000]븁\u0000\nBut if you have more Pokémon,\nyour journey should be even more fun![f000]븁\u0000\nHere! I'll give you these,\nso why don't you catch more Pokémon?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankGate_Text_PokemonButIfHave, 0, 0, 0

L_00F6:
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 3
    WorkSet 0x8001, 2
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "You know what they say.\nCheerful company shortens the miles!"
    ActorMessage MSGFILE_SCRIPT, VirbankGate_Text_KnowWhatTheySay, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_VIRBANK_GATE_AUDINO_CHECK_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankGate_Npc_GateAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You know what they say.\nCheerful company shortens the miles!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankGate_Text_KnowWhatTheySay, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankGate_Npc_AceTrainer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Do you know about Audino, the Pokémon\nwho hide in rustling grass?[f000]븁\u0000\nI wonder why Audino give other Pokémon\nso many Exp. Points."
    ParentActorMessage MSGFILE_SCRIPT, VirbankGate_Text_KnowAboutAudinoPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankGate_Npc_Lass:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When we walk, grass rustles!\nIt's Pokémon hide-and-seek!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankGate_Text_WhenWeWalkGrass, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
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

VirbankGate_Movement_AudinoCheck_Player:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

VirbankGate_Movement_AudinoCheck_Npc0:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
