#ifndef POKEBW2_FIELD_EVENT_EVENT_FISHING_H
#define POKEBW2_FIELD_EVENT_EVENT_FISHING_H

#include "nitro/fx.h"
#include "system/game/game_event.h"

struct FishingEventWork {
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    EncounterSystem *encounterSystem;
    GameRecords *records;
    MMSystem *actorSystem;
    FieldPlayer *player;
    FieldActor *actor;
    s16 gridX;
    s16 gridY;
    s16 gridZ;
    u16 pad26;
    u32 playerExState;
    // The emotion bubble of a bite, and the line in the water
    FieldEffectTask *bubble;
    FieldEffectTask *line;
    VecFx32 playerPosition;
    VecFx32 fishingPosition;
    u8 padding4c[12];
    u8 faceDirection;
    u8 isPhenomenon;
    u8 noFishing;
    u8 hideReflection;
    s32 timer;
    u32 elapsed;
    BattleSetup *battleSetup;
};

GameEvent *EventFieldFishing_Create(Field *field, GameSystem *gsys);
GameEventReturnCode EventFieldFishing_Callback(GameEvent *event, u32 *state, void *data);

// What Fishing_WaitBite returns: still waiting, A pressed, or the time up
enum {
    FISHING_WAIT_NONE,
    FISHING_WAIT_PRESSED,
    FISHING_WAIT_TIMEOUT,
};

u32 Fishing_StepCounter(FishingEventWork *work, u32 value);
u32 Fishing_WaitBite(FishingEventWork *work, u32 value);
void Fishing_ShowBite(FishingEventWork *work);
void Fishing_DeleteBubble(FishingEventWork *work);
void Fishing_StartLine(FishingEventWork *work);
void Fishing_DeleteLine(FishingEventWork *work);

#endif // POKEBW2_FIELD_EVENT_EVENT_FISHING_H
