#include "asm/field_script.inc"
#include "text/script/nimbasa_city_4.h"

    ScriptEntry NimbasaCity4_Npc_Lady
    ScriptEntry NimbasaCity4_Npc_Youngster
    ScriptEntry NimbasaCity4_Npc_NurseryAide
    ScriptEntry NimbasaCity4_Npc_Hiker
    ScriptEntry NimbasaCity4_Npc_BackersF
    ScriptEntry NimbasaCity4_Npc_BackersM
    ScriptEntry NimbasaCity4_Npc_Man
    ScriptEntry NimbasaCity4_Npc_Dancer
    ScriptEntriesEnd

NimbasaCity4_Npc_Lady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_0x00dc
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_004D
    // "Professional athletes look so attractive\nduring a game!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_ProfessionalAthletesLookAttractive, 0, 0
    VMJump L_0057

L_004D:
    // "We can tell how good these professionals\nare just by watching them practice."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_WeCanTellHow, 0, 0

L_0057:
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity4_Npc_Youngster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkCmpConst EVENT_WORK_NIMBASA_CITY_SETUP_STATE, 3
    VMJumpIf CMP_EQ, L_007C
    VMJump L_008C

L_007C:
    // "I want to be a person who is good at\nfootball and Pokémon battles!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_WantPersonWhoGood, 0, 0
    VMJump L_00B9

L_008C:
    WorkCmpConst EVENT_WORK_NIMBASA_CITY_SETUP_STATE, 1
    VMJumpIf CMP_EQ, L_009F
    VMJump L_00AF

L_009F:
    // "I want to be a person who is good at\nbaseball and Pokémon battles!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_WantPersonWhoGood_2, 0, 0
    VMJump L_00B9

L_00AF:
    // "I want to be a person who is good at\nsoccer and Pokémon battles!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_WantPersonWhoGood_3, 0, 0

L_00B9:
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity4_Npc_NurseryAide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "On the field, they play games in earnest!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_FieldTheyPlayGames, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity4_Npc_Hiker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Just one ball can make people and\nPokémon smile.[f000]븁\u0000\nSports are wonderful things!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_JustOneBallCan, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity4_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Eeeee! Turn this waaaaay!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_EeeeeTurnWaaaaay, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity4_Npc_BackersM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There!\nThere, turn like that!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_ThereThereTurnLike, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity4_Npc_Man:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Following a ball right and left\nmakes me feel woozy."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_FollowingBallRightLeft, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity4_Npc_Dancer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Yahooooooo!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity4_Text_Yahooooooo, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
