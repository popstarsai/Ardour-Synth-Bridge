#ifndef ASB_MINIMAL_URID_H
#define ASB_MINIMAL_URID_H
#include <stdint.h>
typedef uint32_t LV2_URID;
typedef struct { LV2_URID (*map)(void*, const char*); void* handle; } LV2_URID_Map;
#endif
