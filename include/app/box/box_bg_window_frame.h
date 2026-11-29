#ifndef POKEBW2_APP_BOX_BOX_BG_WINDOW_FRAME_H
#define POKEBW2_APP_BOX_BOX_BG_WINDOW_FRAME_H

#include "types.h"
#include "struct_decls.h"

// The PC box's sliding frames, over bgwinfrm.c. The ROM doesn't name this file; box2_bgwfrm.c is a guess. None of
// these functions has a name yet

void Box2Frame_Init(Box2SystemWork *syswk);
void Box2Frame_Delete(Box2AppWork *app);
void Box2Frame_PutPartyLeft(BGWindowFrame *frames);
void Box2Frame_PutPartyRight(BGWindowFrame *frames);
void Box2Frame_PutPartyLeftBelow(BGWindowFrame *frames);
void Box2Frame_PutPartyRightBelow(BGWindowFrame *frames);
void Box2Frame_SlidePartyUp(BGWindowFrame *frames);
void Box2Frame_SlidePartyDown(BGWindowFrame *frames);
void Box2Frame_SlidePartyRight(BGWindowFrame *frames);
void Box2Frame_SlidePartyLeft(BGWindowFrame *frames);
BOOL Box2Frame_PartyMoveStep(Box2SystemWork *syswk);
BOOL Box2Frame_IsPartyAtRight(BGWindowFrame *frames);
BOOL Box2Frame_IsPartyAtLeft(BGWindowFrame *frames);
BOOL Box2Frame_IsPartyUp(BGWindowFrame *frames);
void Box2Frame_ShowMenu(BGWindowFrame *frames);
void Box2Frame_HideMenu(BGWindowFrame *frames);
void Box2Frame_SlideMenuIn(BGWindowFrame *frames);
void Box2Frame_SlideMenuOut(BGWindowFrame *frames);
BOOL Box2Frame_MenuMoveStep(BGWindowFrame *frames);
BOOL Box2Frame_IsMenuOnScreen(BGWindowFrame *frames);
BOOL Box2Frame_IsMenuIn(BGWindowFrame *frames);
void Box2Frame_PutMessage(BGWindowFrame *frames);
void Box2Frame_ShowPartyButton(Box2AppWork *app);
void Box2Frame_HidePartyButton(Box2AppWork *app);
void Box2Frame_ShowBoxListButton(Box2AppWork *app);
void Box2Frame_HideBoxListButton(Box2AppWork *app);
void Box2Frame_SlideMarkingIn(BGWindowFrame *frames);
void Box2Frame_SlideMarkingOut(BGWindowFrame *frames);
BOOL Box2Frame_MarkingMoveStep(Box2SystemWork *syswk);
void Box2Frame_SlideBoxListIn(BGWindowFrame *frames);
void Box2Frame_SlideBoxListOut(BGWindowFrame *frames);
BOOL Box2Frame_IsBoxListIn(BGWindowFrame *frames);

#endif // POKEBW2_APP_BOX_BOX_BG_WINDOW_FRAME_H
