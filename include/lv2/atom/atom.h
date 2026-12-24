#ifndef ASB_MINIMAL_ATOM_H
#define ASB_MINIMAL_ATOM_H
#include <stdint.h>
typedef struct { uint32_t size; uint32_t type; } LV2_Atom;
typedef struct { uint32_t unit; uint32_t pad; } LV2_Atom_Sequence_Body;
typedef struct { LV2_Atom atom; LV2_Atom_Sequence_Body body; } LV2_Atom_Sequence;
typedef struct { int64_t time; LV2_Atom body; } LV2_Atom_Event;
#endif
