#include "asm/field_script.inc"
#include "text/script/castelia_city_14.h"

    ScriptEntry CasteliaCity14_Bg_PaintingWhiteBlackDragons
    ScriptEntry CasteliaCity14_Bg_PaintingSinMoneyStack
    ScriptEntry CasteliaCity14_Bg_PaintingUglyTruth
    ScriptEntry CasteliaCity14_Bg_PaintingVanishedHero
    ScriptEntry CasteliaCity14_Bg_PaintingEternalIdeals
    ScriptEntry CasteliaCity14_Bg_PaintingTwoBeingsMeeting
    ScriptEntry CasteliaCity14_Npc_ClerkArtist
    ScriptEntry CasteliaCity14_Npc_PersonExhibit
    ScriptEntry CasteliaCity14_Npc_SocialiteGym
    ScriptEntry CasteliaCity14_Bg_PaintingRecipient
    ScriptEntry CasteliaCity14_Bg_PaintingMovingPokemon
    ScriptEntry CasteliaCity14_Bg_PaintingGift
    ScriptEntriesEnd

CasteliaCity14_Bg_PaintingWhiteBlackDragons:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Title “White and Black Dragons\""
    InfoMessage CasteliaCity14_Text_TitleWhiteBlackDragons, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Bg_PaintingSinMoneyStack:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Title “Sin and Money Stack Up\""
    InfoMessage CasteliaCity14_Text_TitleSinMoneyStack, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Bg_PaintingUglyTruth:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Title “Ugly Truth\""
    InfoMessage CasteliaCity14_Text_TitleUglyTruth, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Bg_PaintingVanishedHero:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Title “Vanished Hero\""
    InfoMessage CasteliaCity14_Text_TitleVanishedHero, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Bg_PaintingEternalIdeals:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Title “Eternal Ideals\""
    InfoMessage CasteliaCity14_Text_TitleEternalIdeals, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Bg_PaintingTwoBeingsMeeting:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Title “Two Beings--A Meeting\nThat Must Occur\""
    InfoMessage CasteliaCity14_Text_TitleTwoBeingsMeeting, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Npc_ClerkArtist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_14_CLERK_ARTIST_A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D5
    Random EVENT_WORK_CASTELIA_CITY_14_CLERK_ARTIST_STATE, 16
    FlagSet EVENT_FLAG_DAILY_CASTELIA_CITY_14_CLERK_ARTIST_A

L_00D5:
    WordSetPokemonTypeName 0, EVENT_WORK_CASTELIA_CITY_14_CLERK_ARTIST_STATE
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_14_CLERK_ARTIST_B
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03CA
    // "I am not as good an artist as Burgh,\nbut I have a liking for paintings.[f000]븁\u0000\nLet me see. Today, I'd like to paint\n[f000]ă\u0001\u0000-type Pokémon![f000]븁\u0000\nWill you show me what kinds of Pokémon\nyou have?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_AmNotGoodArtist, 1, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03B4
    // "Please show me a Pokémon that's\n[f000]ă\u0001\u0000 type![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_PleaseShowPokemonThats, 1, 2, 0
    ActorMessageClose
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    CallPokemonSelect 0, 0x8021, 0x8020, 0
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_039E
    WorkSetConst 0x8022, 0
    PokemonPartyIsEgg 0x8022, 0x8020
    VMStackPush 0x8022
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_017C
    // "Oh!\nThe shape of this Egg...[f000]븁\u0000\nSuperb! It gives me chills!\nIt's electrifying! It makes me tremble![f000]븁\u0000\nAlas, even I cannot tell what type\nan Egg is!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_OhShapeEggSuperb, 1, 2, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0398

L_017C:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    PokemonPartyGetTypes 0x8023, 0x8024, 0x8020
    VMStackPush EVENT_WORK_CASTELIA_CITY_14_CLERK_ARTIST_STATE
    VMStackPush 0x8023
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_CASTELIA_CITY_14_CLERK_ARTIST_STATE
    VMStackPush 0x8024
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0388
    // "Oh! You have that type!\nI'm inspired![f000]븁\u0000\nThank you! As a token of my gratitude,\nwhich one would you like?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_OhHaveTypeIm, 1, 2, 0
    WorkSetConst 0x8025, 0
    ListMenuAnchorTopRight 31, 1, 0, 0, 32805
    ListMenuAdd 11, 65535, 0
    ListMenuAdd 12, 65535, 1
    ListMenuAdd 13, 65535, 2
    ListMenuAdd 14, 65535, 3
    ListMenuAdd 15, 65535, 4
    ListMenuShow
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0244
    WordSetItemName 0, 149
    // "One [f000]ĉ\u0001\u0000!\nIt's all yours now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_OneItsAllYours, 1, 2, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 149
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_036E

L_0244:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0290
    WordSetItemName 0, 150
    // "One [f000]ĉ\u0001\u0000!\nIt's all yours now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_OneItsAllYours, 1, 2, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 150
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_036E

L_0290:
    VMStackPush 0x8025
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02DC
    WordSetItemName 0, 151
    // "One [f000]ĉ\u0001\u0000!\nIt's all yours now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_OneItsAllYours, 1, 2, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 151
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_036E

L_02DC:
    VMStackPush 0x8025
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0328
    WordSetItemName 0, 152
    // "One [f000]ĉ\u0001\u0000!\nIt's all yours now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_OneItsAllYours, 1, 2, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 152
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_036E

L_0328:
    VMStackPush 0x8025
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_036E
    WordSetItemName 0, 153
    // "One [f000]ĉ\u0001\u0000!\nIt's all yours now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_OneItsAllYours, 1, 2, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 153
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000

L_036E:
    // "Aww. You are the best!\nPlease come back tomorrow, too!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_AwwBestPleaseCome, 1, 2, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_DAILY_CASTELIA_CITY_14_CLERK_ARTIST_B
    VMJump L_0398

L_0388:
    // "The Pokémon you chose is not the one\nI requested.[f000]븁\u0000\nWhat I want to paint is a Pokémon that's\n[f000]ă\u0001\u0000 type!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_PokemonChoseNotOne, 1, 2, 0
    LastKeyWait
    ActorMessageClose

L_0398:
    VMJump L_03AE

L_039E:
    // "If you catch a Pokémon that's\n[f000]ă\u0001\u0000 type, please show it to me![f000]븀\u0000\nI'll give you a little something."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_IfCatchPokemonThats, 1, 2, 0
    LastKeyWait
    ActorMessageClose

L_03AE:
    VMJump L_03C4

L_03B4:
    // "If you catch a Pokémon that's\n[f000]ă\u0001\u0000 type, please show it to me![f000]븀\u0000\nI'll give you a little something."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_IfCatchPokemonThats, 1, 2, 0
    LastKeyWait
    ActorMessageClose

L_03C4:
    VMJump L_03DA

L_03CA:
    // "As long as the artist enjoys creating\nan artwork, it doesn't matter if the[f000]븀\u0000\nresult is judged as bad or good."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_LongArtistEnjoysCreating, 1, 2, 0
    LastKeyWait
    ActorMessageClose

L_03DA:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Npc_PersonExhibit:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Currently, we're exhibiting works\nfrom up-and-coming young artists!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_CurrentlyWereExhibitingWorks, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Npc_SocialiteGym:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "In Castelia City, the Pokémon Gym\nitself is Burgh's artwork!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity14_Text_CasteliaCityPokemonGym, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Bg_PaintingRecipient:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Title “The Recipient\""
    InfoMessage CasteliaCity14_Text_TitleRecipient, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Bg_PaintingMovingPokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Title “The Moving Pokémon\""
    InfoMessage CasteliaCity14_Text_TitleMovingPokemon, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity14_Bg_PaintingGift:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Title “A Gift\""
    InfoMessage CasteliaCity14_Text_TitleGift, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
