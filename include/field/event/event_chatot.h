#ifndef POKEBW2_FIELD_EVENT_EVENT_CHATOT_H
#define POKEBW2_FIELD_EVENT_EVENT_CHATOT_H

#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_event.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"

struct ChatotEventWork {
    ChatotVoice *chatter;
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    FieldPlayer *player;
    PartyPkm *pkm;
    MessageData *messageData;
    FieldMessageBG *messageBGSystem;
    FieldMessageWindow *talkWindow;
    ListMenuUI *yesNumber;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    BmpWindow *window;
    WaitIcon *waitIcon;
    CellActorUnit *unit;
    CellActor *sprite;
    u32 chars;
    u32 palette;
    u32 cellAnims;
    u8 animFrame;
    s8 animOffset;
    u8 partyIndex;
    u8 pad4F;
    u32 voice;
    // Set by the microphone's callback once the recording is done
    u32 recorded;
};

GameEvent *EventChatotRecord_Create(GameSystem *gsys, Field *field, u8 partyIndex);
GameEventReturnCode EventChatotRecord_Main(GameEvent *event, u32 *state, void *data);
void EventChatotRecord_OnRecorded(u32 result, u32 *done);
void EventChatotRecord_PauseActors(ChatotEventWork *work);
void EventChatotRecord_ResumeActors(ChatotEventWork *work);
void EventChatotRecord_CreatePokemonIcon(ChatotEventWork *work);
void EventChatotRecord_DeletePokemonIcon(ChatotEventWork *work);
u32 EventChatotRecord_HopPokemonIcon(ChatotEventWork *work);
void EventChatotRecord_SetupWindow(ChatotEventWork *work);
void EventChatotRecord_Cleanup(ChatotEventWork *work);

#endif // POKEBW2_FIELD_EVENT_EVENT_CHATOT_H
