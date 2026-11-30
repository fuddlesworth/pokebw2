#include "asm/field_script.inc"
#include "text/script/humilau_city_4.h"

    ScriptEntry HumilauCity4_Init_Flags
    ScriptEntry HumilauCity4_Npc_Backers
    ScriptEntry HumilauCity4_Npc_Lady
    ScriptEntry HumilauCity4_Npc_RichBoyBell
    ScriptEntriesEnd

HumilauCity4_Init_Flags:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0031
    FlagSet EVENT_FLAG_HUMILAU_CITY_4_HIDE_BACKERS
    FlagReset EVENT_FLAG_HUMILAU_CITY_4_HIDE_LADY
    FlagReset EVENT_FLAG_HUMILAU_CITY_4_HIDE_RICH_BOY_BELL

L_0031:
    VMHalt

HumilauCity4_Npc_Backers:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Somehow, customers don't come\nto this place.[f000]븁\u0000\nOh! I have an idea!\nYou're a Trainer, aren't you?[f000]븁\u0000\nDo your best and become\nthe Champion![f000]븁\u0000\nThen, I can advertise this place\nas a room that the Champion visited!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity4_Text_SomehowCustomersDontCome, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity4_Npc_Lady:
    ActorsPauseAll
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007E
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You're a wonderful person.\nYou can do things for others.[f000]븁\u0000\nIf such a person rings the bell,\nthe sound should reach here..."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity4_Text_YoureWonderfulPersonCan, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0092

L_007E:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "To choose this place for our honeymoon.\nThat's the man I chose!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity4_Text_ChoosePlaceOurHoneymoon, 0, 0
    LastKeyWait
    ActorMessageClose

L_0092:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity4_Npc_RichBoyBell:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0112
    // "If the sound of the bell at the\nCelestial Tower on Route 7 reaches[f000]븀\u0000\nthis room, we can be happy![f000]븁\u0000\nI heard such a rumor.\nCan I ask you a favor?[f000]븀\u0000\nWill you ring the bell for my wife?"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity4_Text_IfSoundBellCelestial, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FE
    // "You're so nice![f000]븁\u0000\nIt would be great if this world\nwas full of people like you!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity4_Text_YoureNiceWouldGreat, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE, 1
    FlagReset EVENT_FLAG_CELESTIAL_TOWER_2_HIDE_WAITRESS_JAN
    FlagReset EVENT_FLAG_CELESTIAL_TOWER_3_HIDE_NURSERY_AIDE_ILSE
    FlagReset EVENT_FLAG_CELESTIAL_TOWER_4_HIDE_CLERK_LANA
    FlagReset EVENT_FLAG_CELESTIAL_TOWER_5_HIDE_MAID_TAMMY
    VMJump L_010C

L_00FE:
    // "Oh, come on. Please ring the bell\nto make us happy!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity4_Text_OhComePleaseRing, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_010C:
    VMJump L_01C5

L_0112:
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_LE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0149
    // "I wonder if the sound of the bell on\nRoute 7 will reach here."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity4_Text_WonderIfSoundBell, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_01C5

L_0149:
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01A4
    // "Oh, you! As for the sound of the bell,\nI don't think I've heard it yet...[f000]븁\u0000\n...[f000]븁\u0000\nWhat? Did they say such things\nat the Celestial Tower...?[f000]븀\u0000\nWell, putting that aside...[f000]븁\u0000\nHere! This is a thank-you gift!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity4_Text_OhSoundBellDont, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 28
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "I wish for their happiness..."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity4_Text_WishTheirHappiness, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE, 7
    VMJump L_01C5

L_01A4:
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01C5
    // "I wish for their happiness..."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity4_Text_WishTheirHappiness, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_01C5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
