#include "asm/field_script.inc"
#include "text/script/chargestone_cave_3.h"

    ScriptEntry ChargestoneCave3_Npc_Bianca
    ScriptEntry ChargestoneCave3_Npc_PokefanNugget
    ScriptEntry ChargestoneCave3_Npc_YoungsterNugget
    ScriptEntry ChargestoneCave3_Event_NuggetMan
    ScriptEntriesEnd

ChargestoneCave3_Npc_Bianca:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Bianca: Know what?\nI'm here at Professor Juniper's request![f000]븁\u0000\nI'm researching a Pokémon\ncalled Tynamo![f000]븁\u0000\nBut there aren't very many,\nand they don't seem very strong..."
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave3_Text_BiancaKnowWhatIm, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ChargestoneCave3_Npc_PokefanNugget:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_CHARGESTONE_CAVE_3_TALKED_TO_NUGGET_MAN
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0051
    VMCall ChargestoneCave3_Event_NuggetMan
    VMJump L_0067

L_0051:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "That's a Nugget![f000]븁\u0000\nHow'd it get so golden without\ndeep-frying? Trade secret!"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave3_Text_ThatsNuggetHowdGet, 2, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0067:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ChargestoneCave3_Npc_YoungsterNugget:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_CHARGESTONE_CAVE_3_TALKED_TO_NUGGET_MAN
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_008E
    VMCall ChargestoneCave3_Event_NuggetMan
    VMJump L_00A4

L_008E:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Nuggetaboutit!"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave3_Text_Nuggetaboutit, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_00A4:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ChargestoneCave3_Event_NuggetMan:
    SEPlay SEQ_SE_MESSAGE
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_00C5
    VMJump L_00D3

L_00C5:
    ActorCommandExec 2, ChargestoneCave3_Movement_NuggetMan_PokefanM_1
    VMJump L_00F4

L_00D3:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_00E6
    VMJump L_00F4

L_00E6:
    ActorCommandExec 2, ChargestoneCave3_Movement_NuggetMan_PokefanM_2
    VMJump L_00F4

L_00F4:
    ActorCommandWait
    // "Hi! I'm the Nugget man.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave3_Text_HiImNuggetMan, 2, 5, 0
    MessageWindowCloseAll
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0117
    VMJump L_0125

L_0117:
    ActorCommandExec 1, ChargestoneCave3_Movement_NuggetMan_PokefanM_1
    VMJump L_0146

L_0125:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_0138
    VMJump L_0146

L_0138:
    ActorCommandExec 1, ChargestoneCave3_Movement_NuggetMan_PokefanM_2
    VMJump L_0146

L_0146:
    ActorCommandWait
    // "And I'm the Nugget boy![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave3_Text_ImNuggetBoy, 1, 3, 0
    MessageWindowCloseAll
    // "Glad you showed up!\nI want to give you this.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave3_Text_GladShowedUpWant, 2, 5, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 92
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "I want to give you this, too.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave3_Text_WantGiveToo, 1, 3, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 581
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "That's a Nugget![f000]븁\u0000\nHow'd it get so golden without\ndeep-frying? Trade secret!"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave3_Text_ThatsNuggetHowdGet, 2, 5, 0
    ABKeyWait
    MessageWindowCloseAll
    // "Nuggetaboutit!"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave3_Text_Nuggetaboutit, 1, 3, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_CHARGESTONE_CAVE_3_TALKED_TO_NUGGET_MAN
    VMReturn

ChargestoneCave3_Movement_NuggetMan_PokefanM_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

ChargestoneCave3_Movement_NuggetMan_PokefanM_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
