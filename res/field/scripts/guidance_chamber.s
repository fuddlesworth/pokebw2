#include "asm/field_script.inc"
#include "text/script/guidance_chamber.h"

    ScriptEntry GuidanceChamber_Npc_Cobalion
    ScriptEntriesEnd

GuidanceChamber_Npc_Cobalion:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I've been searching for the legendary\nPokémon Cobalion for decades..."
    ParentActorMessage MSGFILE_SCRIPT, GuidanceChamber_Text_IveBeenSearchingLegendary, 0, 0
    MessageWaitAdvance
    PokemonPartyGetCount 0x8020, 0

L_003E:
    VMStackPush 0x8020
    VMStackPush 0x8021
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_0092
    PokemonPartyGetSpecies 0x8022, 0x8021
    PokemonPartyIsEgg 0x8024, 0x8021
    VMStackPush 0x8022
    VMStackPushConst 638
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0086
    WorkSetConst 0x8023, 1

L_0086:
    WorkAdd 0x8021, 1
    VMJump L_003E

L_0092:
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C9
    MessageWindowCloseAll
    ActorCommandExec 2, GuidanceChamber_Movement_Cobalion_Artist
    ActorCommandWait
    VMSleep 8
    // "Oh! It's...\nIt's Cobalion![f000]븁\u0000\nNow I understand.[f000]븁\u0000\nYou were able to show it that\nthere are humans and Pokémon[f000]븀\u0000\nthat understand one another[f000]븀\u0000\nand help each other out![f000]븁\u0000\nBut it's not just humans and Pokémon...\nAll living things must accept[f000]븀\u0000\nand trust each other.[f000]븁\u0000\nThat's the best way to look at it."
    ParentActorMessage MSGFILE_SCRIPT, GuidanceChamber_Text_OhItsItsCobalion, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_00D7

L_00C9:
    // "I wonder if it still hates humans.[f000]븁\u0000\nOr...maybe it looks at this world\nwhere Pokémon and people coexist[f000]븀\u0000\nand has thoughts about it..."
    ParentActorMessage MSGFILE_SCRIPT, GuidanceChamber_Text_WonderIfStillHates, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_00D7:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

GuidanceChamber_Movement_Cobalion_Artist:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
