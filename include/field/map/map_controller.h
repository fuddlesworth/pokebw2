#ifndef POKEBW2_FIELD_MAP_MAP_CONTROLLER_H
#define POKEBW2_FIELD_MAP_MAP_CONTROLLER_H

// Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// The kinds of controller, a FieldMapControlVTable's typeId
enum {
    FIELD_MAP_CONTROL_TYPE_GRID,
    FIELD_MAP_CONTROL_TYPE_NO_GRID,
    FIELD_MAP_CONTROL_TYPE_HYBRID,
};

// What a kind of map's controller does: its type, making, updating and freeing it, and where its player is
struct FieldMapControlVTable {
    u32 typeId;
    void (*create)(Field *field, VecFx32 *pos, u16 dir);
    void (*update)(Field *field, VecFx32 *pos);
    void (*free)(Field *field);
    VecFx32 *(*getPosition)(Field *field);
};

// The three kinds of controller, which fieldmap.c's table of map kinds lists: fieldmap_ctrl_grid.c's, and
// fieldmap_ctrl_nogrid_work.c's for the rail and the hybrid maps
extern const FieldMapControlVTable FIELD_MAP_CONTROL_GRID;
extern const FieldMapControlVTable FIELD_MAP_CONTROL_NO_GRID;
extern const FieldMapControlVTable FIELD_MAP_CONTROL_HYBRID;

// The field's controller: a FieldMapControlGrid, FieldMapControlNoGrid or FieldMapControlHybrid, by the kind of map
void *Field_GetController(Field *field);
void Field_SetController(Field *field, void *controller);
u32 Field_GetControllerTypeID(Field *field);
// Sets whether the grid map's controller stops updating
void FieldMapControlGrid_SetUpdateDisable(Field *field, BOOL disable);

#endif // POKEBW2_FIELD_MAP_MAP_CONTROLLER_H
