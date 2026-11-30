#include "asm/field_script.inc"
#include "text/script/route_4_3.h"

    ScriptEntry Route4_3_Npc_HealParty
    ScriptEntry Route4_3_Npc_PokemonCry
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0

Route4_3_Npc_HealParty:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PokemonPartyGetCount 0x8020, 0

L_003C:
    VMStackPush 0x8020
    VMStackPush 0x8021
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_00A9
    PokemonPartyIsEgg 0x8025, 0x8021
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009D
    PokemonPartyIsFullHP 0x8022, 0x8021
    PokemonPartyIsFullPP 0x8023, 0x8021
    VMStackPush 0x8022
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_009D
    WorkAdd 0x8024, 1

L_009D:
    WorkAdd 0x8021, 1
    VMJump L_003C

L_00A9:
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00FE
    // "What? Are you worn out?\nOK! Then rest here for a minute!"
    ParentActorMessage MSGFILE_SCRIPT, Route43_Text_WhatWornOutOk, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 2
    FadeExWait
    PokemonPartyRecoverAll
    MEPlay SEQ_ME_ASA
    MEWait
    FadeEx 3, 16, 0, 2
    FadeExWait
    // "If you are that full of energy, you can\ngo anywhere, even in a sandstorm!"
    ParentActorMessage MSGFILE_SCRIPT, Route43_Text_IfFullEnergyCan, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_010C

L_00FE:
    // "If you are that full of energy, you can\ngo anywhere, even in a sandstorm!"
    ParentActorMessage MSGFILE_SCRIPT, Route43_Text_IfFullEnergyCan, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_010C:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_3_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 552, 0
    // "Glugluglug!"
    ParentActorMessage MSGFILE_SCRIPT, Route43_Text_Glugluglug, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
