#include "types.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "musical/musical_event.h"
#include "musical/musical_program.h"
#include "musical/musical_stage_system.h"

// The item of a prop slot with no prop: the programs' data writes it for an empty slot
// (tools/data/musical_program_data.py's NO_PROP), and the prop table has 250 entries, so it is no prop. 0x1fe, which
// the prop loop excludes too, is the other such value, and no program's data in the ROM holds it.
#define MUSICAL_PROGRAM_PROP_NONE 0x1FF

// A performer of the program, other than the players
typedef struct {
    u16 species;
    // The trainer class shown for the performer
    u8 trainerClass;
    // The message of the performer's name
    u8 name;
    // The third byte of the performer's personality
    u8 personalityByte2;
    u8 form;
    // When the performer uses a hand prop, MusicalPokemon.handPropUse
    u16 handPropUse;
    // The photos the player must have taken before the performer appears
    u16 minShots;
    // The two bytes that put the props at 12: the data has them as 0xaa, and no code reads them
    u16 paddingA;
    struct {
        u16 itemId;
        u8 slot;
        // The byte that completes the record's four: the data has it as 0xaa, and no code reads it
        u8 padding3;
    } equips[8];
} MusicalNpc;

// The program's data, which overlay 210 loads
typedef struct {
    // The built-in program this one is made on, whose stage the photo shows
    u8 baseProgramId;
    // The points the audience has for each kind of prop
    u8 points[4];
    // The points the program shares out among the kinds of prop at random, by fives
    u8 bonus;
    // The program's list of props to give away
    u8 propList;
    // Bytes 7 to 11 of the data, which no code reads: all four programs have 0xaa, 0, 0, 1, 1
    u8 unk7[5];
    MusicalNpc npcs[6];
} MusicalProgramData;

struct MusicalProgram {
    u8 points[4];
    // The points of each prop of a kind, the kind's points shared out among the props worn
    u8 propPoints[4];
    // The performers, as indexes in the data
    u8 npcs[3];
    MusicalProgramData *data;
};

MusicalProgram *MusicalProgram_Create(HeapID heapId, Ov210Work *ov210, u16 shots) {
    MusicalProgram *program;
    u8 i;
    u8 left;
    u8 add;
    u8 a;
    u8 b;
    u8 temp;

    program = GFL_HeapAllocate(heapId, sizeof(MusicalProgram), FALSE, "musical_program.c", 100);
    program->data = ov210->programData;
    for (i = 0; i < 4; i++) {
        program->points[i] = 0;
        program->propPoints[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        program->points[i] = program->data->points[i];
    }
    left = program->data->bonus / 5;
    while (left != 0) {
        add = GFL_RandomMTRange(3) + 1;
        if (add > left) {
            add = left;
        }
        program->points[GFL_RandomMTRange(4)] += add * 5;
        left -= add;
    }
    {
        u8 candidates[6] = { 0 };
        u8 count = 0;

        for (i = 0; i < 6; i++) {
            if (program->data->npcs[i].minShots <= shots) {
                candidates[count] = i;
                count++;
            }
        }
        if (count < 3) {
            candidates[0] = 0;
            candidates[1] = 1;
            candidates[2] = 2;
            count = 3;
        }
        for (i = 0; i < 30; i++) {
            a = GFL_RandomMTRange(count);
            b = GFL_RandomMTRange(count);
            temp = candidates[a];
            candidates[a] = candidates[b];
            candidates[b] = temp;
        }
        for (i = 0; i < 3; i++) {
            program->npcs[i] = candidates[i];
        }
    }
    return program;
}

void MusicalProgram_Free(MusicalProgram *program) {
    GFL_HeapFree(program);
}

// Shares out each kind's points among the props of that kind on the stage, and gives the Pokémon their points
void MusicalProgram_CalculationPoints(HeapID heapId, MusicalProgram *program, MusicalStageParam *stage) {
    void *items = MusicalItemData_Init(heapId);
    u8 i;
    u8 j;
    u8 totals[4];
    u8 counts[4][4];

    for (j = 0; j < 4; j++) {
        for (i = 0; i < 4; i++) {
            counts[i][j] = 0;
        }
        totals[j] = 0;
    }
    for (i = 0; i < 4; i++) {
        MusicalPokemon *pokemon = stage->pokes[i];
        u8 slot;

        for (slot = 0; slot < 9; slot++) {
            if (pokemon->equips[slot].itemId != MUSICAL_ITEM_NONE) {
                u8 kind = MusicalItemData_GetKind(items, pokemon->equips[slot].itemId);

                counts[i][kind]++;
                totals[kind]++;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        program->propPoints[i] = program->points[i] / totals[i];
    }
    for (i = 0; i < 4; i++) {
        MusicalPokemon *pokemon = stage->pokes[i];

        for (j = 0; j < 4; j++) {
            u8 value = program->propPoints[j] * counts[i][j];

            pokemon->points += value;
            pokemon->kindPoints[j] = value;
        }
    }
    MusicalItemData_Free(items);
}

u8 MusicalProgram_GetKindPoints(MusicalProgram *program, u8 kind) {
    return program->points[kind];
}

u32 MusicalProgram_PackPoints(MusicalProgram *program) {
    return program->points[0] + (program->points[1] << 8) + (program->points[2] << 16) + (program->points[3] << 24);
}

void MusicalProgram_UnpackPoints(MusicalProgram *program, u32 value) {
    program->points[0] = value;
    program->points[1] = (value & 0xff00) >> 8;
    program->points[2] = (value & 0xff0000) >> 16;
    program->points[3] = (value & 0xff000000) >> 24;
}

u32 MusicalProgram_PackNpcs(MusicalProgram *program) {
    return program->npcs[0] + (program->npcs[1] << 8) + (program->npcs[2] << 16);
}

void MusicalProgram_UnpackNpcs(MusicalProgram *program, u32 value) {
    program->npcs[0] = value;
    program->npcs[1] = (value & 0xff00) >> 8;
    program->npcs[2] = (value & 0xff0000) >> 16;
}

// The kind of prop with the most points
u8 MusicalProgram_GetTopKind(MusicalProgram *program) {
    u8 i;
    u8 max = 0;
    u8 best = 0;

    for (i = 0; i < 4; i++) {
        if (max < program->points[i]) {
            max = program->points[i];
            best = i;
        }
    }
    return best;
}

// Puts a performer of the program on the stage
void MusicalProgram_PutNpcOnStage(MusicalProgram *program, MusicalStageParam *stage, u8 pos, u8 cpu, HeapID heapId) {
    MusicalNpc *npc = &program->data->npcs[program->npcs[cpu]];
    u8 i;

    MusicalStageParam_CreateNpcPokemon(stage, pos, npc->species, npc->form,
                                       npc->trainerClass + (npc->name << 8) + (npc->personalityByte2 << 16) +
                                           (npc->form << 24),
                                       npc->handPropUse, heapId);
    for (i = 0; i < 8; i++) {
        if (npc->equips[i].itemId != 0x1fe && npc->equips[i].itemId != MUSICAL_PROGRAM_PROP_NONE) {
            MusicalStageParam_SetEquip(stage, pos, npc->equips[i].slot, npc->equips[i].itemId, 0, i);
        }
    }
}

u8 MusicalProgram_GetBaseProgramId(MusicalProgram *program) {
    return program->data->baseProgramId;
}

u8 MusicalProgram_GetPropList(MusicalProgram *program) {
    return program->data->propList;
}

u8 MusicalProgram_GetNpcTrainerClass(MusicalProgram *program, u8 cpu) {
    return program->data->npcs[program->npcs[cpu]].trainerClass;
}

u8 MusicalProgram_GetNpcNameMessage(MusicalProgram *program, u8 cpu) {
    return program->data->npcs[program->npcs[cpu]].name;
}

u8 MusicalProgram_GetPropPoints(MusicalProgram *program, u8 kind) {
    return program->propPoints[kind];
}
