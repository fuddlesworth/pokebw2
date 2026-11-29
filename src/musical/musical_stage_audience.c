// The ROM names this file sta_act_audience.c.
#include "types.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "musical/musical_program.h"
#include "musical/musical_stage_acting.h"
#include "musical/musical_stage_audience.h"
#include "musical/musical_stage_light.h"
#include "musical/musical_stage_pokemon.h"
#include "musical/musical_stage_system.h"
#include "nitro/fx.h"

// Overlay 209's sta_act_audience.c: the audience, a 12 by 5 grid of spectators in BGs 4 and 6 of the touch screen.
// Each is a fan of one Pokémon, shared out by the points of the program, and has four looks: right, a little right,
// a little left and left

enum {
    STAGE_AUDIENCE_LOOK_LEFT,
    STAGE_AUDIENCE_LOOK_LEFT_A_LITTLE,
    STAGE_AUDIENCE_LOOK_RIGHT_A_LITTLE,
    STAGE_AUDIENCE_LOOK_RIGHT,
};

static void StageAudience_InitGraphic(StaActAudience *sys);
static void StageAudience_TermGraphic(StaActAudience *sys);
static void StageAudience_InitMembers(StaActAudience *sys, MusicalStageParam *param);
static void StageAudience_TermMembers(StaActAudience *sys);
static void StageAudience_UpdateMembers(StaActAudience *sys);
static void StageAudience_UpdateMember(StaActAudience *sys, StageAudienceMember *member);
static void StageAudience_DrawMember(StaActAudience *sys, StageAudienceMember *member, u8 look);
static void StageAudience_SetCheerTargets(StaActAudience *sys);
static void StageAudience_ClearTargets(StaActAudience *sys);

// The last column of a spectator's four, which StageAudience_DrawMember counts back from to mirror one. The
// read is folded, so no code refers to the table, but only a referenced static lies in the section of
// STAGE_AUDIENCE_CHARS, as the original's does
static const u16 STAGE_AUDIENCE_LAST_COLUMN[] = { 3 };

// The first character of each type's spectator
static const u16 STAGE_AUDIENCE_CHARS[] = { 0x10, 0x90, 0x08, 0x88 };

StaActAudience *StageAudience_InitSystem(HeapID heapId, StaActing *stage, MusicalStageParam *param) {
    u8 i;
    StaActAudience *sys = GFL_HeapAllocate(heapId, sizeof(StaActAudience), FALSE, "sta_act_audience.c", 115);

    sys->heapId = heapId;
    StageAudience_InitGraphic(sys);
    StageAudience_InitMembers(sys, param);
    sys->stage = stage;
    sys->refresh = FALSE;
    for (i = 0; i < 4; i++) {
        sys->cheer[i] = FALSE;
    }
    sys->lookTarget = STAGE_AUDIENCE_NONE;
    return sys;
}

void StageAudience_TermSystem(StaActAudience *sys) {
    StageAudience_TermMembers(sys);
    StageAudience_TermGraphic(sys);
    GFL_HeapFree(sys);
}

void StageAudience_UpdateSystem(StaActAudience *sys) {
    if (StageActing_GetCurtainOffset(sys->stage) == 0) {
        if (GFL_RandomLCAlt(10) == 0) {
            u8 i;

            for (i = 0; i < 3; i++) {
                u8 look = GFL_RandomLCAlt(4);
                u8 index = GFL_RandomLCAlt(STAGE_AUDIENCE_COUNT);

                StageAudience_DrawMember(sys, &sys->members[index], look);
            }
        }
    } else {
        if (sys->refresh == TRUE) {
            StageAudience_SetCheerTargets(sys);
            sys->refresh = FALSE;
        }
        StageAudience_UpdateMembers(sys);
    }
}

static void StageAudience_InitGraphic(StaActAudience *sys) {
}

static void StageAudience_TermGraphic(StaActAudience *sys) {
}

static void StageAudience_InitMembers(StaActAudience *sys, MusicalStageParam *param) {
    u8 y;
    u8 i;
    u8 j;
    u8 n;
    u8 sum;
    u16 total = 0;
    u8 points[4];
    u8 shares[4] = { 0, 0, 0, 0 };
    u8 types[STAGE_AUDIENCE_COUNT];

    sum = 0;
    for (i = 0; i < 4; i++) {
        points[i] = MusicalProgram_GetKindPoints(param->program, i);
        total += points[i];
    }
    for (i = 0; i < 4; i++) {
        shares[i] = points[i] * STAGE_AUDIENCE_COUNT / total;
        sum += shares[i];
    }
    for (; sum < STAGE_AUDIENCE_COUNT; sum++) {
        shares[GFL_RandomLCAlt(4)]++;
    }
    n = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < shares[i]; j++) {
            types[n] = i;
            n++;
        }
    }
    for (j = 0; j < 3; j++) {
        for (i = 0; i < STAGE_AUDIENCE_COUNT; i++) {
            u8 k = GFL_RandomLCAlt(STAGE_AUDIENCE_COUNT);
            u8 type = types[i];

            types[i] = types[k];
            types[k] = type;
        }
    }
    for (y = 0; y < 5; y++) {
        for (i = 0; i < 12; i++) {
            u8 index = i + y * 12;

            sys->members[index].x = i + 2;
            sys->members[index].y = y;
            sys->members[index].type = types[index];
            sys->members[index].timer = GFL_RandomLCAlt(60) + 1;
            sys->members[index].target = STAGE_AUDIENCE_NONE;
            if (i < 2) {
                StageAudience_DrawMember(sys, &sys->members[index], STAGE_AUDIENCE_LOOK_RIGHT);
            } else if (i < 4) {
                StageAudience_DrawMember(sys, &sys->members[index], STAGE_AUDIENCE_LOOK_RIGHT_A_LITTLE);
            } else if (i < 6) {
                StageAudience_DrawMember(sys, &sys->members[index], STAGE_AUDIENCE_LOOK_LEFT_A_LITTLE);
            } else {
                StageAudience_DrawMember(sys, &sys->members[index], STAGE_AUDIENCE_LOOK_LEFT);
            }
        }
    }
}

static void StageAudience_TermMembers(StaActAudience *sys) {
}

static void StageAudience_UpdateMembers(StaActAudience *sys) {
    u8 i;

    for (i = 0; i < STAGE_AUDIENCE_COUNT; i++) {
        StageAudience_UpdateMember(sys, &sys->members[i]);
    }
}

static void StageAudience_UpdateMember(StaActAudience *sys, StageAudienceMember *member) {
    if (member->timer != 0) {
        member->timer--;
    }
    if (member->timer == 0) {
        if (member->target == STAGE_AUDIENCE_NONE && sys->lookTarget == STAGE_AUDIENCE_NONE) {
            member->hidden = 0xffff;
            if (member->x < 2) {
                StageAudience_DrawMember(sys, member, STAGE_AUDIENCE_LOOK_RIGHT);
            } else if (member->x < 4) {
                StageAudience_DrawMember(sys, member, STAGE_AUDIENCE_LOOK_RIGHT_A_LITTLE);
            } else if (member->x < 6) {
                StageAudience_DrawMember(sys, member, STAGE_AUDIENCE_LOOK_LEFT_A_LITTLE);
            } else {
                StageAudience_DrawMember(sys, member, STAGE_AUDIENCE_LOOK_LEFT);
            }
        } else {
            u16 memberX;
            s16 dx;
            VecFx32 pos;

            StageActing_GetScrollOffset(sys->stage);
            memberX = (member->x * 32 - 64) * 4 / 3;
            if (member->target != STAGE_AUDIENCE_NONE) {
                StaActPokeSys *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);

                StagePokemon_GetPosition(pokemonSystem, StageActing_GetPokemon(sys->stage, member->target), &pos);
            } else {
                StaActLightSys *lightSystem = StageActing_GetLightSystem(sys->stage);

                StageLight_GetPosition(lightSystem, StageActing_GetLight(sys->stage, sys->lookTarget), &pos);
            }
            dx = FX_FX32_TO_F32(pos.x) - memberX;
            if (dx < -64) {
                StageAudience_DrawMember(sys, member, STAGE_AUDIENCE_LOOK_LEFT);
            } else if (dx > 64) {
                StageAudience_DrawMember(sys, member, STAGE_AUDIENCE_LOOK_RIGHT);
            } else if (dx < 0) {
                StageAudience_DrawMember(sys, member, STAGE_AUDIENCE_LOOK_LEFT_A_LITTLE);
            } else {
                StageAudience_DrawMember(sys, member, STAGE_AUDIENCE_LOOK_RIGHT_A_LITTLE);
            }
        }
        member->timer = GFL_RandomLCAlt(60) + 1;
    }
}

static void StageAudience_DrawMember(StaActAudience *sys, StageAudienceMember *member, u8 look) {
    u16 base;
    BOOL flip = FALSE;
    u8 x;
    u8 y;
    u8 col;

    switch (look) {
    case STAGE_AUDIENCE_LOOK_RIGHT:
        flip = TRUE;
        base = STAGE_AUDIENCE_CHARS[member->type] + (flip << 10);
        break;
    case STAGE_AUDIENCE_LOOK_RIGHT_A_LITTLE:
        flip = TRUE;
        base = STAGE_AUDIENCE_CHARS[member->type] + 0x404;
        break;
    case STAGE_AUDIENCE_LOOK_LEFT_A_LITTLE:
        base = STAGE_AUDIENCE_CHARS[member->type] + 4;
        break;
    case STAGE_AUDIENCE_LOOK_LEFT:
        base = STAGE_AUDIENCE_CHARS[member->type];
        break;
    }
    for (y = 0; y < 4; y++) {
        for (x = 0; x < 4; x++) {
            if (flip == TRUE) {
                col = STAGE_AUDIENCE_LAST_COLUMN[0] - x + member->x * 4;
            } else {
                col = x + member->x * 4;
            }
            GFL_BGSystemFillScriptArea(4, base + x + y * 32, col, y + member->y * 4 + 2, 1, 1, 0);
            GFL_BGSystemFillScriptArea(6, base + x + y * 32, col, y + member->y * 4 + 5, 1, 1, 0);
        }
    }
    GFL_BGSystemQueueScriptLoad(4);
    GFL_BGSystemQueueScriptLoad(6);
}

static void StageAudience_SetCheerTargets(StaActAudience *sys) {
    u8 count = 0;
    u8 i;
    u8 targets[4] = { 0, 0, 0, 0 };

    for (i = 0; i < 4; i++) {
        if (sys->cheer[i] == TRUE) {
            targets[count] = i;
            count++;
        }
    }
    if (count == 0) {
        StageAudience_ClearTargets(sys);
        return;
    }
    for (i = 0; i < STAGE_AUDIENCE_COUNT; i++) {
        sys->members[i].timer = GFL_RandomLCAlt(60) + 1;
        sys->members[i].target = targets[GFL_RandomLCAlt(count)];
    }
}

static void StageAudience_ClearTargets(StaActAudience *sys) {
    u8 i;

    for (i = 0; i < STAGE_AUDIENCE_COUNT; i++) {
        sys->members[i].timer = GFL_RandomLCAlt(60) + 1;
        sys->members[i].target = STAGE_AUDIENCE_NONE;
    }
}

void StageAudience_SetCheerPokemon(StaActAudience *sys, u8 pos, BOOL cheer) {
    sys->cheer[pos] = cheer;
    sys->refresh = TRUE;
}

void StageAudience_SetLookLight(StaActAudience *sys, u8 light) {
    sys->lookTarget = light;
    sys->refresh = TRUE;
}

void StageAudience_SetScrollOffset(StaActAudience *sys, int scroll) {
    u16 bgX = scroll * 128 / 256 + 64;

    GFL_BGSystemMoveBG(4, BG_MOVE_SET_X, bgX);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_X, bgX);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_X, bgX);
}
