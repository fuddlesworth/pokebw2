#ifndef POKEBW2_FIELD_GIMMICK_GIMMICK_SPECIAL_POKEMON_GIMMICK_H
#define POKEBW2_FIELD_GIMMICK_GIMMICK_SPECIAL_POKEMON_GIMMICK_H

#include "types.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// sp_poke_gimmick.c, overlay 129, which the ROM names: the field gimmick of the special Pokémon's zones (53 and 614),
// which script plugin 16 drives. Its sound effects are Keldeo's form change (SEQ_SE_SW_KERTIO_FORM_*)

typedef struct SpecialPokemonGimmickCurve SpecialPokemonGimmickCurve;

// Which NPC the event of sp_poke_event.c's SpecialPokemonEvent_CreateAppear replaces with the zone's own definition of
// it
typedef struct {
    u16 actorId;
    u16 uid;
} SpecialPokemonGimmickNpc;

// The work block 1 of all four gimmicks, 0x30 bytes. The jump event of sp_poke_event.c keeps its path in it
typedef struct {
    FieldExpObjSystem *system;
    Field *field;
    s32 mode;
    VecFx32 start;
    VecFx32 end;
    fx32 height;
    u16 frames;
    u16 frame;
    union {
        SpecialPokemonGimmickCurve *curve;
        SpecialPokemonGimmickNpc *npc;
    } data;
} SpecialPokemonGimmickWork;

// The gimmicks' callbacks, which overlay 36 loads: initialize, finish and update, each taking the field
void SpecialPokemonGimmickA_Init(Field *field);
void SpecialPokemonGimmickA_End(Field *field);
void SpecialPokemonGimmickA_Update(Field *field);
void SpecialPokemonGimmickB_Init(Field *field);
void SpecialPokemonGimmickB_End(Field *field);
void SpecialPokemonGimmickB_Update(Field *field);
void SpecialPokemonGimmickC_Init(Field *field);
void SpecialPokemonGimmickC_End(Field *field);
void SpecialPokemonGimmickC_Update(Field *field);
void SpecialPokemonGimmickD_Init(Field *field);
void SpecialPokemonGimmickD_End(Field *field);
void SpecialPokemonGimmickD_Update(Field *field);

void SpecialPokemonGimmick_StartChase(Field *field, u16 actorId);
BOOL SpecialPokemonGimmick_IsChaseDone(Field *field);
void SpecialPokemonGimmick_DropActor(Field *field);
GameEvent *SpecialPokemonGimmick_CallFormEvent(GameSystem *gsys);
void SpecialPokemonGimmick_HideActor2(GameSystem *gsys);

#endif // POKEBW2_FIELD_GIMMICK_GIMMICK_SPECIAL_POKEMON_GIMMICK_H
