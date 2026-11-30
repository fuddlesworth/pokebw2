#include "asm/field_script.inc"
#include "text/script/lacunosa_town_3.h"

    ScriptEntry LacunosaTown3_Init_DayPart
    ScriptEntry LacunosaTown3_Init_PlaceNpcs
    ScriptEntry LacunosaTown3_Event_MeteoriteStory
    ScriptEntry LacunosaTown3_Npc_OldTale
    ScriptEntry LacunosaTown3_Npc_BlackBelt
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

LacunosaTown3_Init_DayPart:
    RTCGetDayPart 0x8023
    VMStackPush 0x8023
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0063
    FlagReset EVENT_FLAG_LACUNOSA_TOWN_2_HIDE_TOWNSPEOPLE
    FlagReset EVENT_FLAG_LACUNOSA_TOWN_3_HIDE_OLD_TALE_NPC
    VMJump L_006B

L_0063:
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_2_HIDE_TOWNSPEOPLE
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_3_HIDE_OLD_TALE_NPC

L_006B:
    VMStackPush EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE
    VMStackPushConst 4
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0086
    DebugPrint 2323
    FlagReset EVENT_FLAG_LACUNOSA_TOWN_3_HIDE_OLD_TALE_NPC

L_0086:
    VMHalt

LacunosaTown3_Init_PlaceNpcs:
    VMHalt

LacunosaTown3_Event_MeteoriteStory:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE, 2
    ActorWalkRoute 255, 6, 5, 1, 8, 1
    ActorCommandWait
    FlagReset EVENT_FLAG_LACUNOSA_TOWN_3_HIDE_BIANCA_PASSERBY
    ActorAdd 2
    SEPlay SEQ_SE_KAIDAN
    SEWait
    ActorWalkRoute 2, 6, 6, 1, 8, 1
    ActorCommandWait
    ActorWalkRoute 2, 7, 5, 1, 8, 0
    ActorCommandWait
    RTCGetDayPart 0x8023
    VMStackPush 0x8023
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0113
    // "You must be the ones who want to hear\nthat old tale about Lacunosa Town.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_MustOnesWhoWant, 0, 0, 0
    MessageWindowCloseAll
    // "Professor Juniper: That's right.\nPlease tell us.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_ProfessorJuniperThatsRight, 1, 0, 0
    MessageWindowCloseAll

L_0113:
    // "Behind Lacunosa Town,\nthere's a mighty big hole.[f000]븁\u0000\nHave you heard of the Giant Chasm?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_BehindLacunosaTownTheres, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, LacunosaTown3_Movement_MeteoriteStory_Npc2_1
    VMSleep 3
    ActorCommandExec 255, LacunosaTown3_Movement_MeteoriteStory_Player_1
    ActorCommandWait
    // "Bianca: Oh, I've heard that around the\nGiant Chasm, there have been brief[f000]븀\u0000\ntemperature readings of -58° F![f000]븁\u0000\nThat's what Cheren told me, anyway![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_BiancaOhIveHeard, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, LacunosaTown3_Movement_MeteoriteStory_Player_1
    ActorCommandWait
    // "Professor Juniper: The road is blocked,\nso we can't get there right now...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_ProfessorJuniperRoadBlocked, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, LacunosaTown3_Movement_MeteoriteStory_Npc1_1
    ActorCommandExec 2, LacunosaTown3_Movement_MeteoriteStory_Npc1_1
    VMSleep 3
    ActorCommandExec 255, LacunosaTown3_Movement_MeteoriteStory_Npc1_1
    ActorCommandWait
    // "A long, long time ago, the\nGiant Chasm was created when[f000]븀\u0000\na big meteorite fell from the sky.[f000]븁\u0000\nA really scary Pokémon was\nhidden inside that meteorite...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_LongLongTimeAgo, 0, 0, 0
    MessageWindowCloseAll
    // "Professor Juniper: A meteorite...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_ProfessorJuniperMeteorite, 1, 0, 0
    MessageWindowCloseAll
    // "When darkness falls over the land,\nthis Pokémon appears.[f000]븀\u0000\nA frigid wind follows it.[f000]븁\u0000\nIt freezes everything around\nand eats people and Pokémon...[f000]븁\u0000\nThat's why everyone was afraid.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_WhenDarknessFallsOver, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, LacunosaTown3_Movement_MeteoriteStory_Npc2_2
    ActorCommandWait
    // "Bianca: The Pokémon ate p-people?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_BiancaPokemonAteP, 2, 0, 0
    MessageWindowCloseAll
    // "So our ancestors surrounded the town\nwith walls, to prevent the Pokémon[f000]븀\u0000\nfrom getting inside the town.[f000]븁\u0000\nAlso, a rule was made forbidding\nanyone to go outside after dark.[f000]븁\u0000\n...And that's the end of the old tale![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_OurAncestorsSurroundedTown, 0, 0, 0
    MessageWindowCloseAll
    // "Professor Juniper: A fascinating story!\nI'll add it to my research records.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_ProfessorJuniperFascinatingStory, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, LacunosaTown3_Movement_MeteoriteStory_Player_1
    VMSleep 8
    ActorCommandExec 2, LacunosaTown3_Movement_MeteoriteStory_Npc2_3
    ActorCommandExec 255, LacunosaTown3_Movement_MeteoriteStory_Npc2_3
    ActorCommandWait
    // "Everyone, we should be going.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_EveryoneWeShouldGoing, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, LacunosaTown3_Movement_MeteoriteStory_Npc1_2
    ActorCommandExec 2, LacunosaTown3_Movement_MeteoriteStory_Npc2_4
    VMSleep 16
    ActorCommandExec 255, LacunosaTown3_Movement_MeteoriteStory_Player_2
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 1
    ActorDelete 2
    SEWait
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_3_HIDE_JUNIPER_PASSERBY
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_3_HIDE_BIANCA_PASSERBY
    FlagReset EVENT_FLAG_LACUNOSA_TOWN_HIDE_RIVAL
    WorkSetConst EVENT_WORK_LACUNOSA_TOWN_ZINZOLIN_CHALLENGE_STATE, 1
    HollowRivalSetValue 3, 6
    HollowRivalSetValue 0, 5
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown3_Npc_OldTale:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE
    VMStackPushConst 4
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0284
    // "That's sure a scary-sounding Pokémon,\neven in an old folktale."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_ThatsSureScarySounding, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_02C7

L_0284:
    // "Zzz... Zzz...[f000]븁\u0000\n...Wh-what?\nWhat do you want, now?[f000]븁\u0000\nDid you pick now to listen to my stories?"
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_ZzzZzzWhWhat, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02B9
    // "Mmm... OK, I'll tell you...[f000]븁\u0000\nBehind our Lacunosa Town,\nthere's a big hole in the ground.[f000]븁\u0000\nThat hole, way in the past...[f000]븁\u0000\nAaaahhh, I'm so tired...[f000]븁\u0000\nThat hole, there was a...a big...\ncrashed down...inside was...[f000]븁\u0000\nbig, scary...really scary...[f000]븁\u0000\nZzz... Zzz... Zzz..."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_MmmOkIllTell, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_02C7

L_02B9:
    // "Aaaahhh... Oh, I should...\nOK, I'll sleep, then...[f000]븁\u0000\nGoodni... Zzz...\nZzz... Zzz..."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_AaaahhhOhShouldOk, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02C7:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown3_Npc_BlackBelt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My grandma loves old stories![f000]븁\u0000\nI'm always having to listen\nto her really long stories.[f000]븁\u0000\nBut sometimes if it's night, she'll\nfall asleep right in the middle of a story.[f000]븁\u0000\nIt's OK, though. She's not only healthy,\nshe's a free-spirited grandma, too!"
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown3_Text_GrandmaLovesOldStories, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

LacunosaTown3_Movement_MeteoriteStory_Npc1_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 0
    MoveEnd

LacunosaTown3_Movement_MeteoriteStory_Npc2_4:
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 0
    MoveEnd

LacunosaTown3_Movement_MeteoriteStory_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

LacunosaTown3_Movement_MeteoriteStory_Npc2_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

LacunosaTown3_Movement_MeteoriteStory_Npc1_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

LacunosaTown3_Movement_MeteoriteStory_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

LacunosaTown3_Movement_MeteoriteStory_Npc2_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

LacunosaTown3_Movement_MeteoriteStory_Npc2_3:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
