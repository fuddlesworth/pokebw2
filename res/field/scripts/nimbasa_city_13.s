#include "asm/field_script.inc"
#include "text/script/nimbasa_city_13.h"

    ScriptEntry NimbasaCity13_Npc_SocialiteHappiness
    ScriptEntry NimbasaCity13_Npc_RichBoy
    ScriptEntry NimbasaCity13_Npc_Lady
    ScriptEntriesEnd

NimbasaCity13_Npc_SocialiteHappiness:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_NIMBASA_CITY_13_CHECKED_HAPPINESS
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AA
    PokemonPartyGetMemberByType 0x8008, 2
    PokemonPartyGetHappiness 0x8009, 0x8008
    VMStackPush 0x8009
    VMStackPushConst 70
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0091
    WordSetPartyPokemonSpecies 0, 0x8008
    // "Oh...?[f000]븁\u0000\nOh, my![f000]븁\u0000\nYour [f000]ā\u0001\u0000 seems to like you![f000]븁\u0000\nThat's so nice to see. Makes me want\nto give you this![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity13_Text_OhOhSeemsLike, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 218
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_NIMBASA_CITY_13_CHECKED_HAPPINESS
    // "If a Pokémon holds a Soothe Bell, it will\nbecome more friendly to you."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity13_Text_IfPokemonHoldsSoothe, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_00A4

L_0091:
    WordSetPartyPokemonSpecies 0, 0x8008
    // "Oh...?[f000]븁\u0000\nOh, my![f000]븁\u0000\nYour [f000]ā\u0001\u0000's feelings\ntoward you seem to be neutral.[f000]븁\u0000\nIf you can win its friendship,\nI will give you something nice!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity13_Text_OhOhSFeelings, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_00A4:
    VMJump L_00B8

L_00AA:
    // "If a Pokémon holds a Soothe Bell, it will\nbecome more friendly to you."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity13_Text_IfPokemonHoldsSoothe, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_00B8:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity13_Npc_RichBoy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A sports game, like baseball or football,\nstarts at a certain time every day.[f000]븁\u0000\nThat's in Big Stadium!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity13_Text_SportsGameLikeBaseball, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity13_Npc_Lady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "In the Small Court, you can find games of\nbasketball and tennis."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity13_Text_SmallCourtCanFind, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
