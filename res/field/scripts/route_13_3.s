#include "asm/field_script.inc"
#include "text/script/route_13_3.h"

    ScriptEntry Route13_3_Npc_Roughneck
    ScriptEntry Route13_3_Npc_PokemonCry
    ScriptEntry Route13_3_Npc_PokeBalls
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

Route13_3_Npc_Roughneck:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm really annoyed by what\nTeam Plasma said in the past.[f000]븁\u0000\nSo, I live with Pokémon\nwithout putting them in Poké Balls![f000]븁\u0000\nBut Panpour doesn't\nlisten to me at all..."
    ParentActorMessage MSGFILE_SCRIPT, Route133_Text_ImReallyAnnoyedBy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route13_3_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 515, 0
    // "Chatttteeeer!!"
    ParentActorMessage MSGFILE_SCRIPT, Route133_Text_Chatttteeeer, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route13_3_Npc_PokeBalls:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The creation of Poké Balls made it\npossible for everyone to be with Pokémon.[f000]븁\u0000\nYes, everyone..."
    ParentActorMessage MSGFILE_SCRIPT, Route133_Text_CreationPokeBallsMade, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
