#ifndef POKEBW2_DEMO_DEMO_3D_DEMO_3D_EXP_H
#define POKEBW2_DEMO_DEMO_3D_DEMO_3D_EXP_H

// A 3D demo's own additions (overlay 293). Only the Royal Unova's cruise has any: the ship's place on a map on the
// lower screen ("demo3d_exp_c_cruiser.c")

#include "types.h"
#include "demo/demo_3d/demo_3d_engine.h"
#include "demo/demo_3d/demo_3d_graphic.h"
#include "gfl/heap/heap.h"

typedef struct Demo3DExp Demo3DExp;

typedef struct {
    void (*init)(Demo3DExp *exp);
    void (*main)(Demo3DExp *exp);
    void (*exit)(Demo3DExp *exp);
} Demo3DExpFuncs;

struct Demo3DExp {
    HeapID heapId;
    Demo3DGraphic *graphic;
    Demo3DEngine *engine;
    const Demo3DExpFuncs *funcs;
    void *work;
    // Whether a key ends the demo
    BOOL skippable;
};

extern const Demo3DExpFuncs gDemo3DExpCCruiserFuncs;

#endif // POKEBW2_DEMO_DEMO_3D_DEMO_3D_EXP_H
