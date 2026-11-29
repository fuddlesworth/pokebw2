#ifndef POKEBW2_DEMO_DEMO_3D_DEMO_3D_COMMAND_H
#define POKEBW2_DEMO_DEMO_3D_DEMO_3D_COMMAND_H

// The 3D demos' commands (overlay 293): sound, brightness, lights, messages and pictures. The ROM has no name for
// this file; demo3d_cmd.c is a guess

#include "types.h"
#include "demo/demo_3d/demo_3d_command_system.h"
#include "demo/demo_3d/demo_3d_data.h"
#include "demo/demo_3d/demo_3d_engine.h"

typedef void (*Demo3DCommandFunction)(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);

extern Demo3DCommandFunction gDemo3DCommandFuncs[DEMO3D_COMMAND_COUNT + 1];

#endif // POKEBW2_DEMO_DEMO_3D_DEMO_3D_COMMAND_H
