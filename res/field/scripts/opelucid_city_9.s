#include "asm/field_script.inc"
#include "text/script/opelucid_city_9.h"

    ScriptEntry OpelucidCity9_Npc_TympoleChoir
    ScriptEntry OpelucidCity9_Npc_PokemonCryA
    ScriptEntry OpelucidCity9_Npc_PokemonCryB
    ScriptEntry OpelucidCity9_Npc_PokemonCryC
    ScriptEntry OpelucidCity9_Npc_PokemonCryD
    ScriptEntry OpelucidCity9_Npc_PokemonCryE
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0

OpelucidCity9_Npc_TympoleChoir:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_OPELUCID_CITY_9_HEARD_TYMPOLE_CHOIR
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0142
    // "I love Tympole more than anyone!\nI'm a Tympole fanatic![f000]븁\u0000\nIf I just had one more Tympole,\nthey would sing together![f000]븁\u0000\nIf you have a Tympole with you,\nwould you show it to me?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_LoveTympoleMoreThan, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012E
    // "Thanks!\nCould you show me a Tympole, then?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_ThanksCouldShowTympole, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    CallPokemonSelect 0, 0x8021, 0x8020, 0
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_011A
    PokemonPartyGetSpecies 0x8022, 0x8020
    PokemonPartyIsEgg 0x8023, 0x8020
    VMStackPush 0x8022
    VMStackPushConst 535
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0106
    // "I'm Tympole-xcited!!![f000]븁\u0000\nFinally!\nI have six Tympole in one place![f000]븁\u0000\nOK, Tympole!\nShow us those cute,[f000]븀\u0000\nlovely voices of yours!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_ImTympoleXcitedFinally, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    VMCall L_0225
    // "Aaaah! That was a wonderful choir![f000]븁\u0000\nMy love for Tympole\njust gets deeper and deeper![f000]븁\u0000\nIf it wasn't for you,\nI never would've heard that song![f000]븀\u0000\nReally, seriously, thanks![f000]븁\u0000\nIf you want to hear the Tympole's\nTympole song again sometime,[f000]븀\u0000\nbring a Tympole back to me, OK?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_AaaahWonderfulChoirLove, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_OPELUCID_CITY_9_HEARD_TYMPOLE_CHOIR
    VMJump L_0114

L_0106:
    // "That's not a Tympole, is it?\nToo bad!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_ThatsNotTympoleToo, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0114:
    VMJump L_0128

L_011A:
    // "OK... Can't do anything about that![f000]븁\u0000\nIf you catch a Tympole,\nshow it to me![f000]븀\u0000\nI'll let you hear a great song!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_OkCantAnythingAbout, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0128:
    VMJump L_013C

L_012E:
    // "OK... Can't do anything about that![f000]븁\u0000\nIf you catch a Tympole,\nshow it to me![f000]븀\u0000\nI'll let you hear a great song!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_OkCantAnythingAbout, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_013C:
    VMJump L_021F

L_0142:
    // "Hmm? Would you like to hear\nthe cute, lovely voices of Tympole?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_HmmWouldLikeHear, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0211
    // "Thanks!\nCould you show me a Tympole, then?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_ThanksCouldShowTympole, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    CallPokemonSelect 0, 0x8021, 0x8020, 0
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FD
    PokemonPartyGetSpecies 0x8022, 0x8020
    PokemonPartyIsEgg 0x8023, 0x8020
    VMStackPush 0x8022
    VMStackPushConst 535
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01E9
    // "Come on, Tympole!\nLet's hear that harmony!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_ComeTympoleLetsHear, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    VMCall L_0225
    // "Oh my! Aren't Tympole just the cutest?[f000]븁\u0000\nNo matter how many times I hear\nthat song, it gets me right here![f000]븁\u0000\nMy love for Tympole gets\ndeeper and deeper!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_OhArentTympoleJust, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_OPELUCID_CITY_9_HEARD_TYMPOLE_CHOIR
    VMJump L_01F7

L_01E9:
    // "That's not a Tympole, is it?\nToo bad!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_ThatsNotTympoleToo, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_01F7:
    VMJump L_020B

L_01FD:
    // "OK... Can't do anything about that![f000]븁\u0000\nIf you catch a Tympole,\nshow it to me![f000]븀\u0000\nI'll let you hear a great song!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_OkCantAnythingAbout, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_020B:
    VMJump L_021F

L_0211:
    // "OK... Can't do anything about that![f000]븁\u0000\nIf you catch a Tympole,\nshow it to me![f000]븀\u0000\nI'll let you hear a great song!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_OkCantAnythingAbout, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_021F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0225:
    PlayerGetGPosition 0x8025, 0x8026
    ActorCommandExec 0, OpelucidCity9_Movement_TympoleChoir_BackersM_1
    VMSleep 3
    VMStackPush 0x8025
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 13
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0270
    ActorWalkRoute 255, 10, 12, 1, 8, 0
    ActorCommandWait
    VMJump L_027A

L_0270:
    ActorCommandExec 255, OpelucidCity9_Movement_TympoleChoir_BackersM_1
    ActorCommandWait

L_027A:
    VMSleep 8
    FadeEx 3, 0, 16, 4
    FadeExWait
    ActorSetGPosition 1, 7, 0, 9, 1
    ActorSetGPosition 2, 8, 0, 9, 1
    ActorSetGPosition 3, 9, 0, 9, 1
    ActorSetGPosition 5, 10, 0, 9, 1
    ActorSetGPosition 4, 11, 0, 9, 1
    ActorNew 12, 9, 1, 251, 313, 0
    FadeEx 3, 16, 0, 4
    FadeExWait
    VMSleep 16
    MEPlay SEQ_ME_OTAMARO
    MEWait
    VMSleep 8
    FadeEx 3, 0, 16, 4
    FadeExWait
    ActorSetGPosition 1, 13, 0, 10, 2
    ActorSetGPosition 2, 14, 0, 5, 2
    ActorSetGPosition 3, 8, 0, 7, 1
    ActorSetGPosition 5, 8, 0, 12, 0
    ActorSetGPosition 4, 6, 0, 11, 0
    ActorDelete 251
    FadeEx 3, 16, 0, 4
    FadeExWait
    VMSleep 32
    ActorCommandExec 0, OpelucidCity9_Movement_TympoleChoir_BackersM_2
    VMSleep 3
    ActorCommandExec 255, OpelucidCity9_Movement_TympoleChoir_Player
    ActorCommandWait
    VMReturn

OpelucidCity9_Npc_PokemonCryA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 535, 0
    // "Pi pi kiii!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_PiPiKiii, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity9_Npc_PokemonCryB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 535, 0
    // "Pun purin?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_PunPurin, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity9_Npc_PokemonCryC:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 535, 0
    // "Waah weeeen!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_WaahWeeeen, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity9_Npc_PokemonCryD:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 535, 0
    // "Riiiibbbit. ♪"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_Riiiibbbit, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity9_Npc_PokemonCryE:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 535, 0
    // "Croooak!!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity9_Text_Croooak, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

OpelucidCity9_Movement_TympoleChoir_BackersM_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

OpelucidCity9_Movement_TympoleChoir_Player:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

OpelucidCity9_Movement_TympoleChoir_BackersM_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
