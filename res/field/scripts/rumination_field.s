#include "asm/field_script.inc"
#include "text/script/rumination_field.h"

    ScriptEntry RuminationField_Init_Setup
    ScriptEntry RuminationField_Npc_RangerStory
    ScriptEntriesEnd

RuminationField_Init_Setup:
    VMHalt

RuminationField_Npc_RangerStory:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_RUMINATION_FIELD_HEARD_RANGER_STORY
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_003B
    // "I've heard it's called Virizion, and it\ntook up against humans to protect[f000]븀\u0000\nPokémon from a war between people.[f000]븁\u0000\nIt's apparently a legendary Pokémon.[f000]븁\u0000\nMaybe it was afraid that Team Plasma's\nrising to power would ruin the world and[f000]븀\u0000\nits friends' homes would be destroyed."
    ParentActorMessage MSGFILE_SCRIPT, RuminationField_Text_IveHeardItsCalled, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0061

L_003B:
    // "This happened around when the hero\nappeared in Opelucid City with the[f000]븀\u0000\nlegendary dragon Pokémon.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, RuminationField_Text_HappenedAroundWhenHero, 0, 0
    // "Right around here, you would\nhear a very sad cry.[f000]븁\u0000\nThen a bright-green Pokémon would\nrun around like the wind.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, RuminationField_Text_RightAroundHereWould, 0, 0
    // "I've heard it's called Virizion, and it\ntook up against humans to protect[f000]븀\u0000\nPokémon from a war between people.[f000]븁\u0000\nIt's apparently a legendary Pokémon.[f000]븁\u0000\nMaybe it was afraid that Team Plasma's\nrising to power would ruin the world and[f000]븀\u0000\nits friends' homes would be destroyed."
    ParentActorMessage MSGFILE_SCRIPT, RuminationField_Text_IveHeardItsCalled, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_RUMINATION_FIELD_HEARD_RANGER_STORY

L_0061:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
